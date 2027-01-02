// Open Handheld, Arduino side: reads the pins, calls the console, sends the picture.
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Preferences.h>
#include <driver/i2s.h>
#include <driver/sdmmc_host.h>
#include <esp_vfs_fat.h>

#include "board.h"
#include "console.h"
#if __has_include("handheld_config.h")
#include "handheld_config.h"  // your copy of config.example.h
#endif
#ifndef BATTERY_DIVIDER
#define BATTERY_DIVIDER 2.0f
#endif
#ifndef REPORT_SECONDS
#define REPORT_SECONDS 10
#endif

static_assert(sizeof(BUTTON_PINS) == hh::INPUT_COUNT, "one pin for each hh::Btn bit");

// Saves go to internal flash, and to the microSD card too if one was there at power-on.
class DeviceStore : public hh::Store {
 public:
  void begin() {
    flash_ = prefs_.begin("handheld");
    card_ = mountCard();
    Serial.printf("saves: flash %s, card %s\n", flash_ ? "ok" : "FAILED", card_ ? "ok" : "none");
  }
  bool read(int slot, void* data, size_t n) override {
    if (slot < 2) return flash_ && prefs_.getBytesLength(KEYS[slot]) == n && prefs_.getBytes(KEYS[slot], data, n) == n;
    if (!card_) return false;
    FILE* f = fopen(FILES[slot - 2], "rb");
    if (!f) return false;
    bool ok = fread(data, 1, n, f) == n;
    fclose(f);
    return ok;
  }
  bool write(int slot, const void* data, size_t n) override {
    if (slot < 2) return flash_ && prefs_.putBytes(KEYS[slot], data, n) == n;
    if (!card_) return false;
    FILE* f = fopen(FILES[slot - 2], "wb");
    bool ok = f && fwrite(data, 1, n, f) == n;
    if (f && fclose(f)) ok = false;
    return card_ = ok;  // card pulled out: stop using it until restart
  }

 private:
  static bool mountCard() {
    if (SD_CLK < 0 || SD_CMD < 0 || SD_D0 < 0) return false;
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.flags = SDMMC_HOST_FLAG_1BIT;
    sdmmc_slot_config_t pins = SDMMC_SLOT_CONFIG_DEFAULT();
    pins.width = 1;
    pins.clk = (gpio_num_t)SD_CLK;
    pins.cmd = (gpio_num_t)SD_CMD;
    pins.d0 = (gpio_num_t)SD_D0;
    pins.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
    esp_vfs_fat_sdmmc_mount_config_t options = {};
    options.format_if_mount_failed = false;  // never erase an owner's card
    options.max_files = 2;
    sdmmc_card_t* card = nullptr;
    return esp_vfs_fat_sdmmc_mount("/sdcard", &host, &pins, &options, &card) == ESP_OK;
  }
  static constexpr const char* KEYS[2] = {"save0", "save1"};
  static constexpr const char* FILES[2] = {"/sdcard/ohh0.sav", "/sdcard/ohh1.sav"};
  Preferences prefs_;
  bool flash_ = false, card_ = false;
};

static DeviceStore store;
static hh::Console console(store);
static hh::Buttons buttons;
static hh::BatteryGuard battery;
static hh::Pacer pacer;
static portMUX_TYPE buttonLock = portMUX_INITIALIZER_UNLOCKED;
static std::atomic<uint32_t> scans{0};
static Arduino_GFX* gfx = nullptr;

static void scanTask(void*) {  // 200 Hz, on the core that doesn't draw
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    uint16_t raw = 0;
    for (int i = 0; i < hh::INPUT_COUNT; i++)
      if (BUTTON_PINS[i] >= 0 && digitalRead(BUTTON_PINS[i]) == LOW) raw |= 1u << i;
    portENTER_CRITICAL(&buttonLock);
    buttons.scan(raw);
    portEXIT_CRITICAL(&buttonLock);
    scans++;
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(hh::SCAN_MS));
  }
}

static hh::Input takeInput() {
  portENTER_CRITICAL(&buttonLock);
  hh::Input in = buttons.take();
  portEXIT_CRITICAL(&buttonLock);
  return in;
}

static void audioTask(void*) {
  static int16_t block[128 * 2];
  for (;;) {
    size_t sent = 0;
    console.synth.render(block, 128);
    i2s_write(I2S_NUM_0, block, sizeof block, &sent, portMAX_DELAY);
  }
}

static bool startAudio() {
  if (AMP_BCLK < 0 || AMP_LRC < 0 || AMP_DIN < 0) return false;
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = hh::AUDIO_RATE;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 4;
  cfg.dma_buf_len = 128;
  cfg.tx_desc_auto_clear = true;  // silence, not a stuck buzz, if we fall behind
  i2s_pin_config_t pins = {};
  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = AMP_BCLK;
  pins.ws_io_num = AMP_LRC;
  pins.data_out_num = AMP_DIN;
  pins.data_in_num = I2S_PIN_NO_CHANGE;
  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) return false;
  if (i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) return false;
  return xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 8, nullptr, 0) == pdPASS;
}

static void sendStrip(int x, int y, int w) {
  static uint16_t strip[hh::W * hh::TILE];
  uint16_t* out = strip;
  for (int row = y; row < y + hh::TILE; row++)
    for (int col = x; col < x + w; col++) *out++ = hh::PALETTE[console.canvas.px[row][col]];
  gfx->draw16bitRGBBitmap(x, y, strip, w, hh::TILE);
}

static void everySecond() {
  static uint32_t last = 0, seconds = 0;
  if (millis() - last < 1000) return;
  last = millis();
  if (BATTERY_ADC >= 0) battery.sample(analogReadMilliVolts(BATTERY_ADC) * BATTERY_DIVIDER);
  if (++seconds % REPORT_SECONDS) return;
  const hh::FrameMeter& m = console.meter;
  Serial.printf("frames %u late %u on-time %u/1000 worst %u us %s, scans %u Hz\n", (unsigned)m.total, (unsigned)m.late,
                (unsigned)m.onTimePermille(), (unsigned)m.worstUs, m.pass() ? "PASS" : "FAIL",
                (unsigned)(scans.exchange(0) / REPORT_SECONDS));
}

void setup() {
  Serial.begin(115200);
  for (int8_t pin : BUTTON_PINS) if (pin >= 0) pinMode(pin, INPUT_PULLUP);

  auto* bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCK, LCD_MOSI, GFX_NOT_DEFINED);
  gfx = new Arduino_ILI9341(bus, LCD_RST, 1 /* landscape */);
  if (!gfx->begin(hh::SPI_MHZ * 1000000)) Serial.println("LCD start FAILED: check the wiring");
  if (LCD_LED >= 0) { pinMode(LCD_LED, OUTPUT); digitalWrite(LCD_LED, HIGH); }

  store.begin();
  xTaskCreatePinnedToCore(scanTask, "scan", 3072, nullptr, 10, nullptr, 0);
  delay(100);  // let the mask switches settle
  console.begin(hh::maskCode(takeInput().held), esp_random());
  if (!startAudio()) Serial.println("no sound");
  pacer.begin(micros());
}

void loop() {
  if (!pacer.due(micros())) { delay(1); return; }
  console.tick(takeInput(), millis(), battery.state);
  console.canvas.flush(sendStrip);
  console.meter.record(micros() - pacer.slot, pacer.skipped);
  everySecond();
}
