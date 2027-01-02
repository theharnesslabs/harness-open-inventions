// Link's brain: the Arduino side. All decisions are in link.h.
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>

#if __has_include("config.h")
#include "config.h"  // your copy of config.example.h
#endif
#ifndef TEACH_MOOD
#define TEACH_MOOD "calm"
#endif
#ifndef LIGHT_PIXELS
#define LIGHT_PIXELS 4
#endif
#include "board.h"
#include "link.h"

static_assert(LIGHT_PIXELS >= 1 && LIGHT_PIXELS <= 8, "LIGHT_PIXELS must be 1 to 8");

struct WireBus : tinker::Bus {
  bool ready = false;

  tinker::Ack probe(uint8_t addr) override {
    if (!ready) return tinker::Ack::Fault;
    Wire.beginTransmission(addr);
    uint8_t result = Wire.endTransmission();
    if (result == 0) return tinker::Ack::Yes;
    return result == 5 ? tinker::Ack::Fault : tinker::Ack::No;  // 5 = timeout
  }

  bool write(uint8_t addr, const uint8_t* data, size_t n) override {
    Wire.beginTransmission(addr);
    Wire.write(data, n);
    bool ok = Wire.endTransmission() == 0;
    delayMicroseconds(300);  // the blocks' small chips need a moment
    return ok;
  }

  bool ask(uint8_t addr, const uint8_t* cmd, size_t n, uint8_t* out, size_t m) override {
    if (!write(addr, cmd, n)) return false;
    delayMicroseconds(300);
    if (Wire.requestFrom(static_cast<int>(addr), static_cast<int>(m)) != m) return false;
    for (size_t i = 0; i < m; ++i) out[i] = static_cast<uint8_t>(Wire.read());
    return true;
  }
};

static void say(const std::string& text) { Serial.println(text.c_str()); }

static WireBus bus;
static tinker::Brain brain(bus, say, {LIGHT_PIXELS, board::LIGHT_DATA, strcmp(TEACH_MOOD, "lively") == 0});
static Preferences prefs;
static std::string line;

static void save() {
  std::string json = tinker::rulesJson(brain.rules());
  if (prefs.putString("rules", json.c_str()) != json.size()) say("Couldn't save. These rules last until power-off.");
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(20);  // don't stall when no computer is listening
#endif
  pinMode(board::TEACH_PADDLE, INPUT_PULLUP);
  if (board::I2C_SDA >= 0 && board::I2C_SCL >= 0) {
    bus.ready = Wire.begin(board::I2C_SDA, board::I2C_SCL, 100000);
    Wire.setTimeOut(20);
  }
  prefs.begin("link", false);
  if (prefs.isKey("rules")) brain.load(prefs.getString("rules").c_str());
  say("Link is ready. Type help for commands.");
}

void loop() {
  bool changed = brain.tick(millis(), digitalRead(board::TEACH_PADDLE) == LOW);
  while (Serial.available()) {
    char c = static_cast<char>(Serial.read());
    if (c == '\r') continue;
    if (c != '\n') {
      if (line.size() <= tinker::MAX_LINE) line += c;  // one extra marks it too long
      continue;
    }
    if (brain.command(line)) changed = true;
    line.clear();
  }
  if (changed) save();
}
