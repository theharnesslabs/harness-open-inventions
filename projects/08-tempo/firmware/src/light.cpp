// The light in the base. Listens for the dial and sets the LED ring. light.h limits the current.
#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <atomic>
#include "board.h"
#include "light.h"

const Settings g_settings = ownerSettings();
// GRB order and 800 kHz suit most 5 V rings. UNCONFIRMED for yours: no ring model is named.
Adafruit_NeoPixel g_ring(constrain(g_settings.ring_leds, 1, 60), PIN_RING_DATA, NEO_GRB + NEO_KHZ800);
Fade g_fade;
std::atomic<int> g_level{-1};  // newest level from the radio, -1 = nothing new

void onMessage(const uint8_t*, const uint8_t* data, int length) {
  const int level = decodeLight(data, length < 0 ? 0 : length, g_settings.light_pair);
  if (level >= 0) g_level = level;
}

void setup() {
  Serial.begin(115200);
  if (PIN_RING_DATA >= 0) {
    g_ring.begin();
    g_ring.clear();
    g_ring.show();  // dark until the dial asks for light
  }
  const std::string error = validate(g_settings);
  if (!error.empty()) Serial.printf("tempo_config.h: %s\n", error.c_str());
  if (!error.empty() || g_settings.light_pair == 0) return;

  // ESP-NOW only. It joins no Wi-Fi network.
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK || esp_now_register_recv_cb(onMessage) != ESP_OK)
    Serial.println("Radio did not start. The ring stays dark.");
}

void loop() {
  const uint32_t now = millis();
  const int level = g_level.exchange(-1);
  if (level >= 0) g_fade.heard(level, now);
  const std::vector<Rgb> colors = ringColors(g_settings, g_fade.tick(now));
  if (PIN_RING_DATA >= 0) {
    g_ring.clear();
    for (size_t i = 0; i < colors.size(); i++)
      g_ring.setPixelColor(i, colors[i].r, colors[i].g, colors[i].b);
    g_ring.show();
  }
  delay(20);
}
