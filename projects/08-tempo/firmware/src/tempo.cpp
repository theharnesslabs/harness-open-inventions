// The dial. Reads the knob and screen, asks tempo.h what to do, then draws, buzzes and tells the light.
#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Preferences.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_now.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <atomic>
#include "board.h"
#include "tempo.h"

const Settings g_settings = ownerSettings();
Tempo g_tempo(g_settings);
Touch g_touch;
Preferences g_saved;
Arduino_Canvas* g_canvas = nullptr;
bool g_radio = false;
std::atomic<int> g_clicks{0};

void sampleKnob(void*) {
  static Knob knob;
  g_clicks += knob.sample(digitalRead(PIN_KNOB_CW), digitalRead(PIN_KNOB_CCW));
}

// --- I2C: touch and vibration ---
Read readTouch(int& x, int& y) {
  uint8_t b[5];
  Wire.beginTransmission(I2C_TOUCH);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return Read::Failed;
  if (Wire.requestFrom(I2C_TOUCH, 5) != 5) return Read::Failed;
  for (uint8_t& v : b) v = Wire.read();
  return decodeTouch(b, x, y);
}

bool writeHaptic(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(I2C_HAPTIC);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

void play(const Buzz& buzz) {
  writeHaptic(0x0C, 0);  // stop what is playing
  for (size_t i = 0; i < buzz.size(); i++) writeHaptic(0x04 + i, buzz[i]);
  writeHaptic(0x0C, 1);  // go
}

// --- Screen ---
void startScreen() {
  auto* bus = new Arduino_ESP32QSPI(PIN_LCD_CS, PIN_LCD_SCK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2,
                                    PIN_LCD_D3);
  // If the picture is wrong, compare the library's ST77916 start-up list with Waveshare's demo.
  auto* panel = new Arduino_ST77916(bus, PIN_LCD_RESET, 0, true, kScreen, kScreen);
  auto* canvas = new Arduino_Canvas(kScreen, kScreen, panel);
  if (!canvas->begin()) {
    Serial.println("Screen did not start. Check PSRAM and the display pins.");
    return;
  }
  g_canvas = canvas;
  pinMode(PIN_LCD_BACKLIGHT, OUTPUT);
  analogWrite(PIN_LCD_BACKLIGHT, constrain(g_settings.screen_percent, 5, 100) * 255 / 100);
}

void drawText(const std::string& text, int middle_y, int size) {
  const int width = int(text.size()) * 6 * size - size;  // the built-in font is 6 x 8
  g_canvas->setTextSize(size);
  g_canvas->setCursor((kScreen - width) / 2, middle_y - 4 * size);
  g_canvas->print(text.c_str());
}

void draw(const View& v) {
  if (!g_canvas) return;
  constexpr int c = kScreen / 2, outer = 178, inner = 150;
  const uint32_t rgb = g_settings.arc_color;
  const uint16_t arc = g_canvas->color565(rgb >> 16, rgb >> 8, rgb);
  const uint16_t gray = g_canvas->color565(128, 128, 128);
  g_canvas->fillScreen(0);
  // Hollow track = time gone, solid arc = time left. A dot marks every 15 minutes.
  g_canvas->drawCircle(c, c, outer, gray);
  g_canvas->drawCircle(c, c, inner, gray);
  for (int i = 0; i < kMaxMinutes / 15; i++) {
    const float a = i * 15 * 2 * PI / kMaxMinutes;
    g_canvas->fillCircle(c + lround(164 * sinf(a)), c - lround(164 * cosf(a)), 4, gray);
  }
  if (v.arc_tenths > 0)
    g_canvas->fillArc(c, c, outer, inner, 270, 270 + v.arc_tenths / 10.0f, arc);
  g_canvas->setTextColor(0xFFFF);
  drawText(v.word, 84, 3);
  drawText(v.big, 176, 16);
  drawText(v.small, 262, 4);
  g_canvas->flush();
}

// --- Radio to the light: short ESP-NOW broadcasts. It joins no Wi-Fi network. ---
const uint8_t kEveryone[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

void startRadio() {
  if (g_settings.light_pair == 0 || !g_tempo.error().empty()) return;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, kEveryone, 6);
  peer.ifidx = WIFI_IF_STA;
  g_radio = esp_now_init() == ESP_OK && esp_now_add_peer(&peer) == ESP_OK;
  if (!g_radio) Serial.println("Radio did not start. The timer still works.");
}

void tellLight(uint32_t now) {
  static uint32_t sent_at = 0;
  static int sent = -1;
  const int level = g_tempo.light(now);
  if (!g_radio || now - sent_at < (level == sent ? 900u : 100u)) return;
  sent_at = now;
  sent = level;
  const LightPacket packet = encodeLight(g_settings.light_pair, level);
  esp_now_send(kEveryone, packet.data(), packet.size());  // a lost one is replaced by the next
}

void setup() {
  Serial.begin(115200);
  if (!g_tempo.error().empty()) Serial.printf("tempo_config.h: %s\n", g_tempo.error().c_str());

  pinMode(PIN_KNOB_CW, INPUT_PULLUP);
  pinMode(PIN_KNOB_CCW, INPUT_PULLUP);
  esp_timer_create_args_t args = {};
  args.callback = sampleKnob;
  args.name = "knob";
  esp_timer_handle_t timer;
  if (esp_timer_create(&args, &timer) == ESP_OK) esp_timer_start_periodic(timer, 1000);

  if (PIN_TOUCH_RESET >= 0) {
    pinMode(PIN_TOUCH_RESET, OUTPUT);
    digitalWrite(PIN_TOUCH_RESET, LOW);
    delay(10);
    digitalWrite(PIN_TOUCH_RESET, HIGH);
    delay(50);
  }
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);
  // Wake the DRV2605 and pick effect library 1. That suits an ERM motor; the motor type is UNCONFIRMED.
  if (!writeHaptic(0x01, 0) || !writeHaptic(0x03, 1)) Serial.println("No vibration driver found.");

  g_saved.begin("tempo");
  g_tempo.setVibration(g_saved.getInt("vibration", g_tempo.vibration()));
  startScreen();
  startRadio();
}

void loop() {
  static uint32_t touched_at = 0;
  static int saved = g_tempo.vibration();
  static View shown;
  const uint32_t now = millis();

  g_tempo.turn(g_clicks.exchange(0), now);
  if (now - touched_at >= 10) {
    touched_at = now;
    int x = 0, y = 0;
    const Read read = readTouch(x, y);
    g_tempo.gesture(g_touch.update(read, x, y, now), now);
  }
  g_tempo.tick(now);

  Buzz buzz;
  if (g_tempo.takeBuzz(now, buzz)) play(buzz);
  tellLight(now);
  if (g_tempo.vibration() != saved) g_saved.putInt("vibration", saved = g_tempo.vibration());

  const View view = g_tempo.view(now);
  if (!(view == shown)) draw(shown = view);
  delay(1);
}
