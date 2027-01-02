// EchoNote, Arduino side. One task records; loop() draws, syncs and deletes.
// So a slow screen or server never delays the record button.
#include <Arduino.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <GxEPD2_BW.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <bootloader_random.h>
#include <driver/gpio.h>
#include <driver/i2s.h>
#include <driver/sdmmc_host.h>
#include <dirent.h>
#include <esp_sleep.h>
#include <esp_vfs_fat.h>
#include <fcntl.h>
#include <mbedtls/aes.h>
#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <memory>

#include "board.h"
#include "echonote.h"
#if __has_include("echonote_config.h")  // the ESP32 core has its own config.h
#include "echonote_config.h"
#else  // no settings yet: records encrypted notes, and Sync says it isn't set up
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define SERVER_URL ""
#define SERVER_TOKEN ""
#define SERVER_CA ""
#define ENCRYPT_NOTES 1
#define MAX_NOTE_MINUTES 10
#define MIC_GAIN 4
#define BATTERY_DIVIDER_X100 0
#endif

using namespace echonote;

static std::atomic<bool> cardOk{false}, recordingNow{false}, uiBusy{true};
static std::atomic<uint32_t> lastActivity{0};
static bool keyOk = false;
static uint8_t noteKey[32];
static Preferences prefs;

enum class News : uint8_t { Saved, Refused, Failed };
struct Message { News news; char name[48]; };
static QueueHandle_t messages;

// ---------- Card ----------

static std::string pathOf(Kind k, const std::string& name) {
  return std::string(k == Kind::Note ? "/sdcard/notes/" : k == Kind::Sent ? "/sdcard/sent/" : "/sdcard/gone/") + name;
}
static std::string fullPath(const std::string& name) { return pathOf(Kind::Note, name); }
static bool exists(const std::string& path) { struct stat s; return stat(path.c_str(), &s) == 0; }

// Plain file calls, because they report a failed write or flush.
class CardFile : public NoteFile {
 public:
  CardFile(const std::string& path, int flags) : fd_(open(path.c_str(), flags, 0666)) {}
  ~CardFile() override { if (fd_ >= 0) close(fd_); }
  bool ok() const { return fd_ >= 0; }
  bool writeAt(uint32_t pos, const uint8_t* d, size_t n) override {
    return lseek(fd_, pos, SEEK_SET) == off_t(pos) && write(fd_, d, n) == ssize_t(n);
  }
  bool readAt(uint32_t pos, uint8_t* d, size_t n) {
    return lseek(fd_, pos, SEEK_SET) == off_t(pos) && read(fd_, d, n) == ssize_t(n);
  }
  bool flush() override { return fsync(fd_) == 0; }
  uint32_t size() override {
    const off_t end = lseek(fd_, 0, SEEK_END);
    return end < 0 ? 0 : uint32_t(end);
  }

 private:
  int fd_;
};

class AesCipher : public Cipher {
 public:
  explicit AesCipher(const uint8_t* seal) {
    memcpy(seal_, seal, SEAL_BYTES);
    mbedtls_aes_init(&aes_);
    mbedtls_aes_setkey_enc(&aes_, noteKey, 256);
  }
  ~AesCipher() override { mbedtls_aes_free(&aes_); }
  void seal(uint8_t* out) override { memcpy(out, seal_, SEAL_BYTES); }
  void apply(uint32_t pos, uint8_t* data, size_t n) override {
    uint8_t counter[16], stream[16] = {0}, skip[16] = {0};
    size_t used = 0;
    counterBlock(seal_, pos / 16, counter);
    if (pos % 16) mbedtls_aes_crypt_ctr(&aes_, pos % 16, &used, counter, stream, skip, skip);
    mbedtls_aes_crypt_ctr(&aes_, n, &used, counter, stream, data, data);
  }

 private:
  mbedtls_aes_context aes_;
  uint8_t seal_[SEAL_BYTES];
};

static std::vector<std::string> filesIn(Kind k, bool (*wanted)(const std::string&)) {
  std::vector<std::string> names;
  std::string dir = pathOf(k, "");
  dir.pop_back();  // no slash at the end
  DIR* d = opendir(dir.c_str());
  if (!d) return names;
  while (const dirent* entry = readdir(d))
    if (wanted(entry->d_name)) names.push_back(entry->d_name);
  closedir(d);
  return names;
}
static bool isPart(const std::string& name) { return endsWith(name, ".part"); }

class Card : public Shelf {
 public:
  bool has(Kind k, const std::string& n) override { return exists(pathOf(k, n)); }
  bool mark(Kind k, const std::string& n) override {
    CardFile f(pathOf(k, n), O_WRONLY | O_CREAT);
    return f.ok() && f.flush();
  }
  bool remove(Kind k, const std::string& n) override { return unlink(pathOf(k, n).c_str()) == 0; }
  std::vector<std::string> list(Kind k) override { return filesIn(k, isNote); }
};
static Card card;

// Repairs notes that a power cut left as .part. Finished notes are never opened.
static void recoverParts() {
  for (const auto& part : filesIn(Kind::Note, isPart)) {
    const std::string name = part.substr(0, part.size() - 5);
    Recovery result;
    {
      CardFile f(fullPath(part), O_RDWR);
      if (!f.ok()) continue;
      std::unique_ptr<AesCipher> cipher;
      if (isSealed(name)) {
        uint8_t seal[SEAL_BYTES] = {0};
        const bool sealRead = f.readAt(0, seal, sizeof seal);
        if (!keyOk || (f.size() >= SEAL_BYTES && !(sealRead && sealOk(seal)))) continue;
        cipher.reset(new AesCipher(seal));
      }
      result = recover(f, cipher.get());
    }
    if (result == Recovery::Repaired) rename(fullPath(part).c_str(), fullPath(name).c_str());
    if (result == Recovery::Empty) unlink(fullPath(part).c_str());
  }
}

static bool mountCard() {
  static sdmmc_card_t* mounted = nullptr;
  if (mounted) esp_vfs_fat_sdcard_unmount("/sdcard", mounted);
  mounted = nullptr;
  sdmmc_host_t host = SDMMC_HOST_DEFAULT();
  host.flags = SDMMC_HOST_FLAG_1BIT;
  sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
  slot.width = 1;
  slot.clk = gpio_num_t(PIN_SD_CLK);
  slot.cmd = gpio_num_t(PIN_SD_CMD);
  slot.d0 = gpio_num_t(PIN_SD_D0);
  slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
  esp_vfs_fat_sdmmc_mount_config_t options = {};
  options.format_if_mount_failed = false;  // never erase a card
  options.max_files = 5;
  if (esp_vfs_fat_sdmmc_mount("/sdcard", &host, &slot, &options, &mounted) != ESP_OK) {
    mounted = nullptr;
    return false;
  }
  for (const char* dir : {"/sdcard/notes", "/sdcard/sent", "/sdcard/gone"})
    if (!exists(dir) && mkdir(dir, 0777) != 0) return false;
  finishDeletes(card);
  recoverParts();
  return true;
}

// Made on the board and kept in its flash. Someone with the board can copy it
// unless you also turn on ESP32 flash encryption.
static bool loadKey() {
  if (prefs.getBytes("key", noteKey, sizeof noteKey) == sizeof noteKey) return true;
  bootloader_random_enable();  // real randomness while the radio is off
  esp_fill_random(noteKey, sizeof noteKey);
  bootloader_random_disable();
  return prefs.putBytes("key", noteKey, sizeof noteKey) == sizeof noteKey;
}

// ---------- Clock, codec, microphone ----------

static bool i2cWrite(int addr, uint8_t reg, const uint8_t* data, size_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(data, n);
  return Wire.endTransmission() == 0;
}
static bool readClock(Clock& c) {
  uint8_t r[7];
  Wire.beginTransmission(ADDR_RTC);
  Wire.write(0x04);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADDR_RTC, 7) != 7) return false;
  for (uint8_t& b : r) b = Wire.read();
  return decodeRtc(r, c);
}

// UNCONFIRMED: ES8311 values for 16 kHz with a 4.096 MHz clock, written from
// memory of Espressif's driver. Check them against it before trusting a recording.
static const uint8_t CODEC_ON[][2] = {
    {0x00, 0x00}, {0x00, 0x80}, {0x01, 0x3F}, {0x02, 0x00}, {0x03, 0x10}, {0x04, 0x10},
    {0x05, 0x00}, {0x06, 0x03}, {0x07, 0x00}, {0x08, 0xFF}, {0x09, 0x0C}, {0x0A, 0x0C},
    {0x0D, 0x01}, {0x0E, 0x02}, {0x14, 0x1A}, {0x16, MIC_GAIN & 7}, {0x17, 0xC8}, {0x1C, 0x6A}};
static const uint8_t CODEC_OFF[][2] = {{0x17, 0x00}, {0x0E, 0xFF}, {0x14, 0x00}, {0x0D, 0xFA}, {0x01, 0x00}};

class BoardCapture : public CaptureHw {
 public:
  bool light(bool on) override {
    digitalWrite(PIN_RECORD_LED, on);
    return digitalRead(PIN_RECORD_LED) == int(on);  // catches a shorted pin, not a dead LED
  }
  bool mic(bool on) override {
    if (!on) {
      for (const auto& r : CODEC_OFF) i2cWrite(ADDR_CODEC, r[0], &r[1], 1);
      if (installed_ && i2s_driver_uninstall(I2S_NUM_0) != ESP_OK) return false;
      installed_ = false;
      return true;
    }
    i2s_config_t c = {};
    c.mode = i2s_mode_t(I2S_MODE_MASTER | I2S_MODE_RX);
    c.sample_rate = SAMPLE_RATE;
    c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    c.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
    c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    c.dma_buf_count = 32;  // one second of sound, to ride out a slow card
    c.dma_buf_len = 512;
    c.mclk_multiple = I2S_MCLK_MULTIPLE_256;
    i2s_pin_config_t p = {};
    p.mck_io_num = PIN_I2S_MCLK;
    p.bck_io_num = PIN_I2S_SCLK;
    p.ws_io_num = PIN_I2S_LRCK;
    p.data_out_num = I2S_PIN_NO_CHANGE;
    p.data_in_num = PIN_I2S_FROM_MIC;
    installed_ = i2s_driver_install(I2S_NUM_0, &c, 0, nullptr) == ESP_OK;
    if (!installed_ || i2s_set_pin(I2S_NUM_0, &p) != ESP_OK) return false;
    const uint8_t reset = 0x1F;
    if (!i2cWrite(ADDR_CODEC, 0x00, &reset, 1)) return false;
    delay(20);
    for (const auto& r : CODEC_ON)
      if (!i2cWrite(ADDR_CODEC, r[0], &r[1], 1)) return false;
    return true;
  }

 private:
  bool installed_ = false;
};

// ---------- Recording task ----------

struct OpenNote {
  std::string name;
  std::unique_ptr<AesCipher> cipher;
  std::unique_ptr<CardFile> file;
  std::unique_ptr<NoteWriter> writer;
};
static std::unique_ptr<OpenNote> note;

static void tell(News news, const std::string& name = "") {
  Message m = {news, {0}};
  strlcpy(m.name, name.c_str(), sizeof m.name);
  xQueueSend(messages, &m, 0);
}

// Runs after the microphone starts. The sound waits in memory meanwhile.
static bool openNote() {
  const uint32_t number = prefs.getUInt("number", 0) + 1;  // never repeats under one key
  if (prefs.putUInt("number", number) != sizeof number) return false;
  Clock now;
  const bool dated = readClock(now);
  note.reset(new OpenNote);
  note->name = freeName(dated ? &now : nullptr, number, ENCRYPT_NOTES, [](const std::string& n) {
    return card.has(Kind::Note, n) || card.has(Kind::Note, n + ".part") || card.has(Kind::Sent, n) ||
           card.has(Kind::Gone, n);
  });
  if (ENCRYPT_NOTES) {
    uint8_t seal[SEAL_BYTES];
    makeSeal(seal, number);
    note->cipher.reset(new AesCipher(seal));
  }
  note->file.reset(new CardFile(fullPath(note->name) + ".part", O_RDWR | O_CREAT | O_EXCL));
  note->writer.reset(new NoteWriter(*note->file, note->cipher.get()));
  return note->file->ok() && note->writer->begin();
}

static void closeNote(uint32_t heldMs) {
  if (!note) return tell(News::Failed);
  const uint32_t bytes = note->writer->audioBytes();
  const bool saved = note->file->ok() && note->writer->checkpoint();
  const std::string name = note->name, path = fullPath(name);
  note.reset();  // closes the file
  Serial.printf("Held %u ms, saved %u ms of sound\n", unsigned(heldMs), unsigned(bytes / (BYTES_PER_SECOND / 1000)));
  if (saved && bytes < MIN_NOTE_BYTES) {
    unlink((path + ".part").c_str());
  } else if (saved && rename((path + ".part").c_str(), path.c_str()) == 0) {
    tell(News::Saved, name);
  } else {
    cardOk = false;  // the .part file is repaired when the card mounts again
    tell(News::Failed);
  }
}

static void recordTask(void*) {
  static BoardCapture hw;
  static Recorder recorder(hw, maxNoteMs(MAX_NOTE_MINUTES));
  static uint8_t pcm[2048];
  uint32_t pressedAt = 0;
  bool heard = false;
  for (;;) {
    if (recorder.recording()) {
      size_t got = 0;
      do {
        if (i2s_read(I2S_NUM_0, pcm, sizeof pcm, &got, 0) != ESP_OK) got = 0;
        if (got && !heard) Serial.printf("First sound read %u ms after the press\n", unsigned(millis() - pressedAt));
        heard = heard || got;
        if (got && !(note && note->writer->append(pcm, got))) {
          recorder.fail();
          break;
        }
      } while (got == sizeof pcm);
    }
    const uint32_t now = millis();
    const bool down = digitalRead(PIN_RECORD) == LOW;
    const auto event = recorder.tick(now, down, cardOk && (keyOk || !ENCRYPT_NOTES));
    recordingNow = !recorder.idle();
    if (down || !recorder.idle() || digitalRead(PIN_SIDE) == LOW) lastActivity = now;
    if (event == Recorder::Event::Started) {
      pressedAt = now;
      heard = false;
      if (!openNote()) recorder.fail();
    }
    if (event == Recorder::Event::Stopped) closeNote(now - pressedAt);
    if (event == Recorder::Event::Refused) tell(News::Refused);

    // Sleeping in this task means a press can't fall between the check and the sleep.
    if (recorder.idle() && !uiBusy && millis() - lastActivity > 30000) {
      Serial.flush();
      esp_light_sleep_start();  // either button wakes it; USB serial drops
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

// ---------- Sync ----------

// Unlocks a note while it is being sent. Stops if the owner starts recording.
class NoteStream : public Stream {
 public:
  explicit NoteStream(const std::string& name) : file_(fullPath(name), O_RDONLY) {
    uint8_t seal[SEAL_BYTES];
    if (!file_.ok()) return;
    if (isSealed(name)) {
      if (!keyOk || !file_.readAt(0, seal, sizeof seal) || !sealOk(seal)) return;
      cipher_.reset(new AesCipher(seal));
      start_ = SEAL_BYTES;
    }
    size_ = file_.size() - start_;
  }
  uint32_t size() const { return size_; }
  int available() override { return recordingNow ? -1 : int(std::min<uint32_t>(size_ - pos_, 1024)); }
  size_t readBytes(char* out, size_t n) override {
    n = std::min<size_t>(n, size_ - pos_);
    if (!file_.readAt(start_ + pos_, (uint8_t*)out, n)) return 0;
    if (cipher_) cipher_->apply(pos_, (uint8_t*)out, n);
    pos_ += n;
    return n;
  }
  int read() override { char c; return readBytes(&c, 1) == 1 ? uint8_t(c) : -1; }
  int peek() override { return -1; }
  size_t write(uint8_t) override { return 0; }

 private:
  CardFile file_;
  std::unique_ptr<AesCipher> cipher_;
  uint32_t start_ = 0, size_ = 0, pos_ = 0;
};

class HomeServer : public Net {
 public:
  bool connect(const SyncPermit&) override {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    for (const uint32_t t = millis(); millis() - t < 15000 && !recordingNow; delay(50))
      if (WiFi.status() == WL_CONNECTED) return true;
    return false;
  }
  int put(const SyncPermit&, const std::string& name) override {
    NoteStream body(name);
    if (!body.size()) return 400;  // unreadable here; skip it and try the next note
    return send("PUT", name, &body);
  }
  int del(const SyncPermit&, const std::string& name) override { return send("DELETE", name, nullptr); }
  void off() override {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }

 private:
  int send(const char* verb, const std::string& name, NoteStream* body) {
    WiFiClientSecure tls;
    tls.setCACert(SERVER_CA);
    HTTPClient http;
    const std::string url = std::string(SERVER_URL) + "/" + name.substr(0, name.size() - 4) + ".wav";
    if (!http.begin(tls, url.c_str())) return -1;
    http.addHeader("Authorization", "Bearer " SERVER_TOKEN);
    if (body) http.addHeader("Content-Type", "audio/wav");
    const int code = body ? http.sendRequest(verb, body, body->size()) : http.sendRequest(verb);
    http.end();
    return code;
  }
};

// ---------- Screen and main loop ----------

// UNCONFIRMED: this driver is for a common 200 x 200 panel. Check the vendor's example.
static GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(
    GxEPD2_154_D67(PIN_EPD_CS, PIN_EPD_DC, PIN_EPD_RST, PIN_EPD_BUSY));
static std::string lastName;

// A notebook page with a folded corner, like the case.
static void draw(const char* notice) {
  uint32_t pinMv = 0;
  for (int i = 0; i < 8; i++) pinMv += analogReadMilliVolts(PIN_BATTERY);
  pinMv /= 8;
  const int percent = batteryPercent(pinMv, BATTERY_DIVIDER_X100);
  Serial.printf("%s. Battery pin: %u mV\n", notice, unsigned(pinMv));
  uint32_t bytes = 0;
  if (cardOk && !lastName.empty()) {
    CardFile f(fullPath(lastName), O_RDONLY);
    if (f.ok()) bytes = f.size();
  }
  const std::string lines[] = {notice, whenText(lastName), "Length " + lengthText(bytes, isSealed(lastName)),
                               percent < 0 ? "Battery: not set" : "Battery " + std::to_string(percent) + "%"};
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.fillTriangle(164, 0, 164, 35, 199, 35, GxEPD_BLACK);
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(6, 24);
    display.print("EchoNote");
    for (int i = 0; i < 4; i++) {
      display.setCursor(6, 62 + i * 34);
      display.print(lines[i].c_str());
      display.drawFastHLine(6, 69 + i * 34, 188, GxEPD_BLACK);
    }
    display.setFont();
    display.setCursor(6, 184);
    display.print("Ask before recording others");
  } while (display.nextPage());
  display.hibernate();
}

static void act(Action action) {
  if (action == Action::AskDelete) draw(lastName.empty() ? "Nothing to delete" : "Hold to delete");
  if (action == Action::Cancel) draw("Note kept");
  if (action == Action::Delete && cardOk) {
    const bool done = deleteNote(card, lastName);
    if (done) lastName = newest(card.list(Kind::Note));
    draw(done ? "Deleted here" : "Delete failed");
  }
  if (action == Action::Sync) {
    if (!cardOk) return draw("Check the card");
    if (!syncConfigured(WIFI_SSID, SERVER_URL, SERVER_CA)) return draw("Sync not set up");
    static HomeServer server;
    const SyncReport r = handleSync(action, card, server, [] { return bool(recordingNow); });
    Serial.printf("Sync: %d sent, %d deleted, %d failed\n", r.sent, r.deleted, r.failed);
    draw(!r.online ? "No Wi-Fi" : r.failed ? "Sync incomplete" : "Synced");
  }
}

static void hear(const Message& m) {
  const bool cardFault = !cardOk;
  if (cardFault) {
    cardOk = mountCard();
    if (cardOk) lastName = newest(card.list(Kind::Note));
  }
  if (m.news == News::Saved) {
    lastName = m.name;
    draw("Note saved");
  } else {
    draw(cardFault ? (cardOk ? "Card is back" : "Check the card") : "Mic or light fault");
  }
}

static void powerOff() {
  draw("Off");
  while (digitalRead(PIN_POWER) == LOW) delay(10);
  if (BATTERY_HOLD_ON >= 0) digitalWrite(PIN_BATTERY_HOLD, !BATTERY_HOLD_ON);
  const gpio_num_t pin = gpio_num_t(PIN_POWER);
  if (esp_sleep_is_valid_wakeup_gpio(pin)) esp_sleep_enable_ext0_wakeup(pin, 0);
  esp_deep_sleep_start();
}

void setup() {
  pinMode(PIN_RECORD_LED, OUTPUT);
  digitalWrite(PIN_RECORD_LED, LOW);
  const int outputs[][2] = {{BATTERY_HOLD_ON < 0 ? -1 : PIN_BATTERY_HOLD, BATTERY_HOLD_ON},
                            {PIN_AUDIO_POWER, AUDIO_POWER_ON}, {PIN_EPD_POWER, EPD_POWER_ON}};
  for (const auto& o : outputs) {
    if (o[0] < 0) continue;
    pinMode(o[0], OUTPUT);
    digitalWrite(o[0], o[1]);
    gpio_sleep_sel_dis(gpio_num_t(o[0]));  // hold the level during light sleep
  }
  gpio_sleep_sel_dis(gpio_num_t(PIN_RECORD_LED));
  for (const int pin : {PIN_RECORD, PIN_SIDE}) {
    pinMode(pin, INPUT_PULLUP);
    gpio_sleep_sel_dis(gpio_num_t(pin));
    gpio_wakeup_enable(gpio_num_t(pin), GPIO_INTR_LOW_LEVEL);
  }
  if (PIN_POWER >= 0) pinMode(PIN_POWER, INPUT_PULLUP);
  esp_sleep_enable_gpio_wakeup();

  Serial.begin(115200);
  Serial.setTimeout(50);
  prefs.begin("echonote");
  keyOk = loadKey();
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.setTimeOut(20);
  cardOk = mountCard();
  if (cardOk) lastName = newest(card.list(Kind::Note));
  messages = xQueueCreate(8, sizeof(Message));
  lastActivity = millis();
  xTaskCreatePinnedToCore(recordTask, "record", 8192, nullptr, 5, nullptr, 1);

  SPI.begin(PIN_EPD_SCLK, -1, PIN_EPD_SDI, PIN_EPD_CS);
  display.init(0);
  draw(cardOk ? "Hold the corner" : "Check the card");
  uiBusy = false;
}

void loop() {
  static SideButton side;
  static HoldButton power;
  const Action action = side.tick(millis(), digitalRead(PIN_SIDE) == LOW, recordingNow);
  Message m;
  uiBusy = true;
  if (action != Action::None) act(action);
  if (xQueueReceive(messages, &m, 0) == pdTRUE) hear(m);
  if (Serial.available()) {
    lastActivity = millis();
    Clock c;
    uint8_t r[7];
    const bool valid = parseClock(Serial.readStringUntil('\n').c_str(), c);
    if (valid) encodeRtc(c, r);
    Serial.println(valid && i2cWrite(ADDR_RTC, 0x04, r, 7) ? "Clock set" : "Clock not set");
  }
  if (PIN_POWER >= 0 && !recordingNow && power.tick(millis(), digitalRead(PIN_POWER) == LOW)) powerOff();
  uiBusy = false;
  delay(10);
}
