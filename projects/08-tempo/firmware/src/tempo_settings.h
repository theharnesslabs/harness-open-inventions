#pragma once
// What an owner may set, and the ranges that are allowed. config.example.h explains each one.
#include <cmath>
#include <cstdint>
#include <string>

struct Settings {
  // The dial
  int start_minutes = 25;
  int vibration = 2;  // 0 off, 1 low, 2 medium, 3 high
  int screen_percent = 70;
  bool reverse_knob = false;
  uint32_t arc_color = 0xFFD060;  // 0xRRGGBB
  // The light
  int light_pair = 1;  // the same number on both boards; 0 = radio off
  uint32_t light_color = 0xFFB060;
  int tide_halvings = 6;
  int ring_leds = 24;
  int led_channel_ma = 20;
  int ring_limit_ma = 300;
};

constexpr int kMaxMinutes = 90;
constexpr int kIdleMa = 1;          // per LED when dark: an assumption, check your LED's datasheet
constexpr int kRingCeilingMa = 500;  // no setting can go above this

// WCAG contrast of a color on black, 1 to 21. Uses brightness only, so it holds without color vision.
inline double contrastOnBlack(uint32_t rgb) {
  auto linear = [](int v) {
    const double c = v / 255.0;
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
  };
  return (0.2126 * linear(rgb >> 16 & 255) + 0.7152 * linear(rgb >> 8 & 255) +
          0.0722 * linear(rgb & 255) + 0.05) / 0.05;
}

// Returns "" when the settings are usable, otherwise the first problem in plain words.
inline std::string validate(const Settings& s) {
  std::string error;
  auto check = [&](const char* name, long v, long low, long high) {
    if (error.empty() && (v < low || v > high))
      error = std::string(name) + " is " + std::to_string(v) + ", allowed " + std::to_string(low) +
              " to " + std::to_string(high);
  };
  check("start_minutes", s.start_minutes, 1, kMaxMinutes);
  check("vibration", s.vibration, 0, 3);
  check("screen_percent", s.screen_percent, 5, 100);
  check("arc_color", long(s.arc_color), 1, 0xFFFFFF);
  check("light_pair", s.light_pair, 0, 65535);
  check("light_color", long(s.light_color), 1, 0xFFFFFF);
  check("tide_halvings", s.tide_halvings, 2, 8);
  check("ring_leds", s.ring_leds, 1, 60);
  check("led_channel_ma", s.led_channel_ma, 5, 60);
  check("ring_limit_ma", s.ring_limit_ma, 100, kRingCeilingMa);
  if (error.empty() && contrastOnBlack(s.arc_color) < 4.5)
    error = "arc_color is too dark to see without color vision";
  return error;
}

#if __has_include("tempo_config.h")
#include "tempo_config.h"
#else
inline Settings ownerSettings() { return {}; }
#endif
