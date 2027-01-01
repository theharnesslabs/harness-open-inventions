// Bloom: reads the hardware, asks the logic in bloom.h, and draws.
#include <Adafruit_seesaw.h>
#include <Arduino.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <GxEPD2_BW.h>
#include <Preferences.h>
#include <SPI.h>
#include <Wire.h>

// Not named config.h: a library on the include path already has a file with that name.
#if __has_include("bloom_config.h")
#include "bloom_config.h"
#endif
#include "bloom.h"
#include "board.h"

// Used for anything bloom_config.h leaves out. config.example.h explains each one.
#ifndef NIGHT_START_HOUR
#define NIGHT_START_HOUR 21
#endif
#ifndef NIGHT_END_HOUR
#define NIGHT_END_HOUR 7
#endif
#ifndef SOON_BELOW
#define SOON_BELOW 45
#endif
#ifndef WATER_BELOW
#define WATER_BELOW 25
#endif
#ifndef HYSTERESIS
#define HYSTERESIS 5
#endif
#ifndef LED_PERCENT
#define LED_PERCENT 20
#endif

static_assert(NIGHT_START_HOUR >= 0 && NIGHT_START_HOUR < 24 && NIGHT_END_HOUR >= 0 && NIGHT_END_HOUR < 24, "Night hours are 0-23");
static_assert(WATER_BELOW > 0 && WATER_BELOW + HYSTERESIS <= SOON_BELOW && SOON_BELOW + HYSTERESIS <= 100, "Check the soil limits");
static_assert(HYSTERESIS >= 0 && LED_PERCENT >= 0 && LED_PERCENT <= 100, "Check HYSTERESIS and LED_PERCENT");

// UNCONFIRMED panel driver: if the screen stays blank or garbled, try another 200x200 class.
using Panel = GxEPD2_154_D67;
static GxEPD2_BW<Panel, Panel::HEIGHT> screen(Panel(PIN_EPD_CS, PIN_EPD_DC, PIN_EPD_RST, PIN_EPD_BUSY));
static Adafruit_seesaw soil(&Wire);
static Preferences store;
static bloom::Planter planter;
static bloom::Button button;
static bloom::RedrawGate gate;
static bool soilReady = false;

static uint32_t nowSeconds() { return esp_timer_get_time() / 1000000; }

static void setLed(bool on) {
  if (PIN_LED >= 0) ledcWrite(0, on ? 1023 * LED_PERCENT / 100 : 0);
}

static void loadStored() {
  bloom::Settings s;
  s.soonBelow = SOON_BELOW;
  s.waterBelow = WATER_BELOW;
  s.hysteresis = HYSTERESIS;
  s.nightStart = store.getUChar("nightStart", NIGHT_START_HOUR) % 24;
  s.nightEnd = store.getUChar("nightEnd", NIGHT_END_HOUR) % 24;
  s.light = store.getBool("light", true);
  bloom::Calibration c;
  if (store.getBytesLength("cal") == sizeof c) store.getBytes("cal", &c, sizeof c);
  planter = bloom::Planter(s, c);
}

static void saveChanges() {
  bool ok = true;
  if (planter.takeCalibrationChange()) {
    bloom::Calibration c = planter.calibration();
    ok = store.putBytes("cal", &c, sizeof c) == sizeof c;  // one write, so dry and wet always match
    Serial.printf("Calibration: dry %u, wet %u\n", c.dry, c.wet);
  }
  if (planter.takeSettingsChange()) {
    const bloom::Settings& s = planter.settings();
    ok = store.putUChar("nightStart", s.nightStart) && store.putUChar("nightEnd", s.nightEnd) &&
         store.putBool("light", s.light) && ok;
  }
  if (!ok) Serial.println("Could not store that. It will be lost when power is removed.");
}

static bloom::Burst readSoil() {
  if (!soilReady) soilReady = soil.begin(ADDR_SOIL);  // also finds a sensor plugged in later
  bloom::Burst b;
  while (!b.done()) {
    b.add(soilReady ? soil.touchRead(0) : 65535);  // 65535 is the library's failed read
    if (soilReady) delay(20);
  }
  if (!b.ok()) soilReady = false;
  // Paste these rows into the test to replay your own plant.
  Serial.printf("LOG %lu", (unsigned long)nowSeconds());
  for (int i = 0; b.ok() && i < bloom::kReadings; i++) Serial.printf(",%u", b.reading(i));
  Serial.println(b.ok() ? "" : ",failed");
  return b;
}

static bool airCommand(uint16_t c) {
  Wire.beginTransmission(ADDR_AIR);
  Wire.write(c >> 8);
  Wire.write(c & 0xFF);
  return Wire.endTransmission() == 0;
}

static bloom::Air readAir() {
  uint8_t d[6] = {};
  airCommand(0x3517);  // wake
  delay(1);
  bool ok = airCommand(0x7866);  // measure, temperature first
  delay(15);
  ok = ok && Wire.requestFrom(ADDR_AIR, 6) == 6;
  for (int i = 0; ok && i < 6; i++) d[i] = Wire.read();
  airCommand(0xB098);  // sleep
  return ok ? bloom::decodeAir(d) : bloom::Air{};
}

static void draw(const bloom::View& v) {
  screen.setFullWindow();
  screen.firstPage();
  do {
    screen.fillScreen(GxEPD_WHITE);
    screen.setTextColor(GxEPD_BLACK);
    screen.setFont(&FreeSansBold18pt7b);
    screen.setCursor(6, 42);
    screen.print(v.title);
    screen.setFont(&FreeSans9pt7b);
    for (int i = 0; i < 4; i++) {
      screen.setCursor(6, 76 + i * 24);
      screen.print(v.line[i]);
    }
    if (v.puddle) {
      screen.fillRoundRect(24, 170, 130, 18, 9, GxEPD_BLACK);
      screen.fillRoundRect(52, 162, 70, 32, 15, GxEPD_BLACK);
      screen.fillCircle(172, 180, 6, GxEPD_BLACK);
    }
  } while (screen.nextPage());
  screen.hibernate();
}

// Takes the loop's time: a later one would make this loop's elapsed times negative.
static void readSerial(uint32_t now) {
  static char line[32];
  static size_t length = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') {
      if (length < sizeof line) line[length++] = c;  // a full buffer marks the line as too long
      continue;
    }
    bool fits = length < sizeof line;
    if (fits) line[length] = 0;
    length = 0;
    if (fits && planter.onCommand(bloom::parseCommand(line), now)) Serial.println("OK");
    else Serial.println("Use: time 21:30 | night 21 7 | light on | light off | check | cal | next | cancel");
  }
}

void setup() {
  if (PIN_LED >= 0) {
    ledcSetup(0, 5000, 10);
    ledcWrite(0, 0);
    ledcAttachPin(PIN_LED, 0);
  }
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);  // never wait for a computer that isn't there
#endif
  if (!store.begin("bloom")) Serial.println("Storage failed: using defaults.");
  loadStored();

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setTimeOut(50);

  pinMode(PIN_EPD_POWER, OUTPUT);
  digitalWrite(PIN_EPD_POWER, EPD_POWER_ON_LEVEL);
  delay(20);
  SPI.begin(PIN_EPD_SCLK, -1, PIN_EPD_MOSI, PIN_EPD_CS);
  screen.init(0, true, 10, false);
  screen.setRotation(0);
}

void loop() {
  uint32_t now = nowSeconds();
  planter.onButton(button.update(digitalRead(PIN_BUTTON) == LOW, millis()), now);
  readSerial(now);
  planter.tick(now);
  if (planter.sampleDue(now)) {
    if (!planter.calibrating()) planter.onAir(readAir());
    planter.onSample(readSoil(), now);
  }
  saveChanges();
  setLed(planter.ledOn(now));
  bloom::View v = planter.view();
  if (gate.changed(v)) draw(v);
  delay(10);
}
