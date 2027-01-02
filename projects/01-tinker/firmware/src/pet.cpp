// Tinker Pocket Pet, Arduino side: read the hardware, ask pet.h what to do, draw.
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <Wire.h>
#include <driver/i2s.h>
#include <esp_wifi.h>

#include <atomic>

#include "board.h"
#include "face_happy.h"
#include "face_idle.h"
#include "face_listening.h"
#include "face_offline.h"
#include "face_thinking.h"
#include "pet.h"
#if __has_include("pet_config.h")  // the toolchain already has a config.h
#include "pet_config.h"
#else  // no settings yet: no network, same values as config.example.h
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define SERVER_URL ""
#define SERVER_CA ""
#define NAME_TEXT ""
#define SPEAKER_VOLUME 70
#define SCREEN_BRIGHTNESS 128
#endif

// ---- Screen ----
#ifdef BOARD_V1
// SH8601 takes the same window and brightness commands as CO5300, but needs its own start-up.
class Panel : public Arduino_CO5300 {
 public:
  using Arduino_CO5300::Arduino_CO5300;

 protected:
  void tftInit() override {
    _bus->sendCommand(0x11);  // wake
    delay(120);
    _bus->beginWrite();
    _bus->writeC8D8(0x3A, 0x55);  // 16-bit color
    _bus->writeC8D8(0x53, 0x20);  // brightness control on
    _bus->endWrite();
    _bus->sendCommand(0x29);  // display on
    delay(10);
  }
};
#else
using Panel = Arduino_CO5300;
#endif

Arduino_DataBus* bus =
    new Arduino_ESP32QSPI(PIN_LCD_CS, PIN_LCD_SCLK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3);
// Braces make the compiler reject a library version whose arguments are in another order.
Arduino_GFX* gfx = new Panel{bus, GFX_NOT_DEFINED, 0, pet::SCREEN_W, pet::SCREEN_H, LCD_COL_OFFSET, 0, 0, 0};

constexpr int COLS = 23, ROWS = 16, SQUARE = 16, FACE_Y = 96, CAPTION_Y = FACE_Y + ROWS * SQUARE;

uint16_t colorOf(char c) {
  switch (c) {
    case 'W': return 0xFFFF;
    case 'C': return 0x05FF;
    case 'P': return 0xFBB6;
    case 'R': return 0xF800;
    case 'Y': return 0xFFE0;
    case 'G': return 0x7BEF;
    default: return 0x0000;
  }
}

const char* const* artFor(pet::Face f) {
  switch (f) {
    case pet::Face::Listening: return FACE_LISTENING;
    case pet::Face::Thinking: return FACE_THINKING;
    case pet::Face::Happy: return FACE_HAPPY;
    case pet::Face::Offline: return FACE_OFFLINE;
    default: return FACE_IDLE;
  }
}

// Size 4 and even positions, because these panels draw in pairs of pixels.
void centered(const char* text, int y) {
  char line[16];
  snprintf(line, sizeof line, "%s", text);
  gfx->setTextSize(4);
  gfx->setTextColor(0xFFFF);
  gfx->setCursor((pet::SCREEN_W - static_cast<int>(strlen(line)) * 24) / 2 & ~1, y);
  gfx->print(line);
}

void draw(const pet::Pet& p, uint32_t now) {
  static int barShown = -1;
  const int bar = p.recording() ? 2 : p.offline() ? 1 : 0;
  if (bar != barShown) {  // first, so REC is lit before the microphone starts
    barShown = bar;
    gfx->fillRect(0, 0, pet::SCREEN_W, FACE_Y, 0);
    if (bar == 2) gfx->fillRect(64, 24, 240, 56, 0xF800);
    if (bar) centered(bar == 2 ? "REC" : "no Wi-Fi", 36);
  }

  static char shown[ROWS][COLS];
  const char* const* art = artFor(p.face());
  const int shift = p.wobble(now);
  auto want = [&](int x, int y) { return x - shift < 0 || x - shift >= COLS ? '.' : art[y][x - shift]; };
  for (int y = 0; y < ROWS; y++) {
    for (int x = 0; x < COLS;) {
      const char c = want(x, y);
      int end = x;
      while (end < COLS && want(end, y) == c && shown[y][end] != c) shown[y][end++] = c;
      if (end > x) gfx->fillRect(x * SQUARE, FACE_Y + y * SQUARE, (end - x) * SQUARE, SQUARE, colorOf(c));
      x = end > x ? end : x + 1;
    }
  }

  static const char* captionShown = nullptr;
  const char* caption = p.caption()[0] ? p.caption() : NAME_TEXT;
  if (!captionShown || strcmp(caption, captionShown)) {
    captionShown = caption;
    gfx->fillRect(0, CAPTION_Y, pet::SCREEN_W, pet::SCREEN_H - CAPTION_Y, 0);
    centered(caption, CAPTION_Y + 24);
  }
}

// ---- I2C chips ----
bool writeReg(uint8_t addr, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool readRegs(uint8_t addr, uint8_t reg, uint8_t* out, uint8_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(addr, n) != n) return false;
  return Wire.readBytes(out, n) == n;
}

void resetThroughExpander() {  // TCA9554: 0x01 is output level, 0x03 is direction (0 = output)
  uint8_t mask = 0, level, dir;
  if (EXIO_LCD_RST >= 0) mask |= 1 << (EXIO_LCD_RST & 7);
  if (EXIO_TOUCH_RST >= 0) mask |= 1 << (EXIO_TOUCH_RST & 7);
  if (!mask || !readRegs(ADDR_EXPANDER, 0x01, &level, 1) || !readRegs(ADDR_EXPANDER, 0x03, &dir, 1)) return;
  writeReg(ADDR_EXPANDER, 0x01, level & ~mask);
  writeReg(ADDR_EXPANDER, 0x03, dir & ~mask);
  delay(20);
  writeReg(ADDR_EXPANDER, 0x01, level | mask);
  delay(150);
}

bool imuBegin() {  // QMI8658: check its ID, auto-increment, +-8 g at about 125 Hz, accelerometer only
  uint8_t id = 0;
  return readRegs(ADDR_IMU, 0x00, &id, 1) && id == 0x05 && writeReg(ADDR_IMU, 0x02, 0x40) &&
         writeReg(ADDR_IMU, 0x03, 0x26) && writeReg(ADDR_IMU, 0x08, 0x01);
}

// ---- Audio ----
constexpr size_t REC_BYTES = pet::WAV_HEADER + pet::MAX_RECORD_MS / 1000 * pet::SAMPLE_RATE * 2;
constexpr size_t REPLY_BYTES = 4096 + 20 * pet::SAMPLE_RATE * 2;
pet::Recorder recorder;
uint8_t *recBuf = nullptr, *replyBuf = nullptr;

bool pawDown() { return digitalRead(PIN_PAW) == LOW; }

void audioStop() {
  if (PIN_AMP >= 0) digitalWrite(PIN_AMP, LOW);
  i2s_stop(I2S_NUM_0);
  int16_t scrap[160];
  size_t got = 0;
  do {  // throw away sound still waiting in the driver
    i2s_read(I2S_NUM_0, scrap, sizeof scrap, &got, 0);
  } while (got);
  i2s_zero_dma_buffer(I2S_NUM_0);
}

void audioStart(bool microphone) {
  writeReg(ADDR_CODEC, 0x17, microphone ? 0xC8 : 0x00);  // microphone level, zero while speaking
  i2s_start(I2S_NUM_0);
  if (PIN_AMP >= 0 && !microphone) digitalWrite(PIN_AMP, HIGH);
}

bool audioBegin() {
  if (PIN_I2S_DIN < 0 || PIN_I2S_DOUT < 0) return false;
  if (PIN_AMP >= 0) {
    pinMode(PIN_AMP, OUTPUT);
    digitalWrite(PIN_AMP, LOW);
  }
  // ES8311 as I2S slave: 16 kHz, 16-bit, 4.096 MHz master clock. Check against the datasheet.
  if (!writeReg(ADDR_CODEC, 0x00, 0x1F)) return false;
  delay(20);
  const uint8_t level = constrain(SPEAKER_VOLUME, 0, 100) * 191 / 100;  // 191 is 0 dB
  const uint8_t regs[][2] = {
      {0x00, 0x00}, {0x00, 0x80}, {0x01, 0x3F}, {0x02, 0x00}, {0x03, 0x10}, {0x04, 0x10}, {0x05, 0x00},
      {0x06, 0x03}, {0x07, 0x00}, {0x08, 0xFF}, {0x09, 0x0C}, {0x0A, 0x0C}, {0x0D, 0x01}, {0x0E, 0x02},
      {0x12, 0x00}, {0x13, 0x10}, {0x14, 0x1A}, {0x16, 0x04}, {0x17, 0x00}, {0x1C, 0x6A}, {0x37, 0x08},
      {0x32, level}};
  for (auto& r : regs)
    if (!writeReg(ADDR_CODEC, r[0], r[1])) return false;

  i2s_config_t cfg = {};
  cfg.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX);
  cfg.sample_rate = pet::SAMPLE_RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 8;
  cfg.dma_buf_len = 256;
  cfg.tx_desc_auto_clear = true;
  cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) return false;
  i2s_stop(I2S_NUM_0);  // the driver starts itself; nothing may listen until the paw is held
  i2s_pin_config_t pins = {};
  pins.mck_io_num = PIN_I2S_MCLK;
  pins.bck_io_num = PIN_I2S_BCLK;
  pins.ws_io_num = PIN_I2S_WS;
  pins.data_out_num = PIN_I2S_DOUT;
  pins.data_in_num = PIN_I2S_DIN;
  const bool ok = i2s_set_pin(I2S_NUM_0, &pins) == ESP_OK;
  audioStop();
  recBuf = static_cast<uint8_t*>(ps_malloc(REC_BYTES));
  replyBuf = static_cast<uint8_t*>(ps_malloc(REPLY_BYTES));
  if (!ok || !recBuf || !replyBuf) return false;
  recorder.use(recBuf, REC_BYTES);
  return true;
}

// ---- Server, in its own task so the face never freezes ----
struct HttpServer : pet::Server {
  int post(const uint8_t* wav, size_t len, uint8_t* reply, size_t cap, size_t& got) override {
    HTTPClient http;
    http.setConnectTimeout(3000);
    http.setTimeout(12000);
    if (!(pet::isHttps(SERVER_URL) ? http.begin(SERVER_URL, SERVER_CA) : http.begin(SERVER_URL))) return 0;
    http.addHeader("Content-Type", "audio/wav");
    int status = http.POST(const_cast<uint8_t*>(wav), len);
    const int size = http.getSize();
    if (status == 200 && size > 0 && static_cast<size_t>(size) <= cap) {
      WiFiClient* in = http.getStreamPtr();
      const uint32_t start = millis();
      while (in && got < static_cast<size_t>(size) && millis() - start < 8000) {
        const int n = in->available() ? in->read(reply + got, size - got) : 0;
        if (n > 0) got += n;
        else if (!in->connected()) break;
        else delay(2);
      }
      if (got < static_cast<size_t>(size)) status = 0;  // cut off
    }
    http.end();
    return status;
  }
};

TaskHandle_t netTask = nullptr;
bool netBusy = false;  // used by loop() only
std::atomic<bool> netDone{false};
size_t uploadLen = 0;
pet::Answer result;
pet::Pcm reply;

void netLoop(void*) {
  HttpServer server;
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    result = pet::ask(server, recBuf, uploadLen, replyBuf, REPLY_BYTES, reply);
    netDone = true;
  }
}

// ---- Main ----
pet::Pet buddy;
bool imuOk = false, useNet = false, playing = false;
size_t played = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PAW, INPUT_PULLUP);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.setTimeOut(20);
  resetThroughExpander();
  const bool screenOk = gfx->begin();
  gfx->setTextWrap(false);
  gfx->fillScreen(0);
  bus->beginWrite();
  bus->writeC8D8(0x51, SCREEN_BRIGHTNESS);
  bus->endWrite();

  imuOk = imuBegin();
  useNet = WIFI_SSID[0] && pet::urlAllowed(SERVER_URL, SERVER_CA[0]);
  // No screen means no recording indicator, so no voice either.
  const bool canTalk = useNet && screenOk && audioBegin() &&
                       xTaskCreate(netLoop, "net", 12288, nullptr, 1, &netTask) == pdPASS;
  if (useNet) {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    esp_wifi_set_inactive_time(WIFI_IF_STA, 3);  // notice a lost router in 3 s instead of 6 s
  }
  buddy.setup(useNet, canTalk);
  Serial.printf("screen %d, motion %d, network %d, voice %d\n", screenOk, imuOk, useNet, canTalk);
}

void pumpAudio() {
  size_t moved = 0;
  if (buddy.recording()) {
    int16_t chunk[160];
    do {
      i2s_read(I2S_NUM_0, chunk, sizeof chunk, &moved, 0);
      recorder.add(chunk, moved / 2, pawDown());
    } while (moved);
  } else if (playing) {
    const size_t total = reply.samples * 2;
    while (played < total) {
      i2s_write(I2S_NUM_0, reply.data + played, total - played, &moved, 0);
      if (!moved) break;
      played += moved;
    }
  }
}

pet::Inputs readInputs(uint32_t now) {
  pet::Inputs in;
  in.paw = pawDown();
  uint8_t raw[6];
  in.touch = readRegs(ADDR_TOUCH, 0x02, raw, 5) && pet::touched(raw);  // a sleeping touch chip does not answer
  in.imuOk = imuOk && readRegs(ADDR_IMU, 0x35, raw, 6);
  if (in.imuOk) {
    in.x = pet::accelG(raw);
    in.y = pet::accelG(raw + 2);
    in.z = pet::accelG(raw + 4);
  }
  in.wifi = useNet && WiFi.status() == WL_CONNECTED;
  in.netBusy = netBusy;
  static uint32_t lastUp = 0;
  if (in.wifi) lastUp = now;
  if (useNet && now - lastUp > 15000) {
    lastUp = now;
    WiFi.reconnect();
  }
  return in;
}

void loop() {
  pumpAudio();
  const uint32_t now = millis();
  static uint32_t last = 0;
  if (now - last < 10) {
    delay(1);
    return;
  }
  last = now;

  if (netBusy && netDone) {
    netBusy = false;
    recorder.wipe();
    if (buddy.answer(result, reply.samples, now)) {
      played = 0;
      playing = true;
      audioStart(false);
    } else {
      memset(replyBuf, 0, REPLY_BYTES);
    }
  }

  const pet::Action act = buddy.tick(readInputs(now), now);
  if (playing && !buddy.speaking()) {
    playing = false;
    audioStop();
    memset(replyBuf, 0, REPLY_BYTES);
  }
  if (act == pet::Action::Send || act == pet::Action::Drop) audioStop();  // before REC goes out
  draw(buddy, now);
  if (act == pet::Action::StartRecording) audioStart(true);  // after REC is lit
  if (act == pet::Action::Drop) recorder.wipe();
  if (act == pet::Action::Send) {
    uploadLen = recorder.finish();
    netDone = false;
    netBusy = true;
    xTaskNotifyGive(netTask);
  }
}
