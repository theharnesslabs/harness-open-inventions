#pragma once
// What an owner may set in orbit_config.h, and the schema that checks it. No hardware here.
#include <cstdint>
#include <cstring>
#include <string>

enum class Slot : uint8_t { None, Primary, Next, Previous };

constexpr int kModes = 3;      // Music, Light, AI, in swipe order
constexpr int kBuzzSteps = 4;  // effects played one after another; 0 ends the pattern
constexpr int kMaxZones = 8;

struct ModeStyle {
  uint32_t color;  // 0xRRGGBB
  uint8_t buzz[kBuzzSteps];
};

// One touch zone, beside one landmark on the printed collar.
struct Zone {
  int center_deg;  // clockwise from the top of the screen
  int width_deg;   // 0 = this row is unused
  Slot slot;
};

// These defaults are used until src/orbit_config.h exists. config.example.h explains each one.
struct Settings {
  const char* device_name = "Orbit";
  int screen_percent = 70;
  bool reverse_knob = false;
  uint8_t refused_buzz[kBuzzSteps] = {47};
  ModeStyle modes[kModes] = {{0x20C0FF, {1}}, {0xFFB020, {10}}, {0xB070FF, {7, 7, 7}}};
  Zone zones[kMaxZones] = {{0, 70, Slot::Primary}, {90, 70, Slot::Next}, {270, 70, Slot::Previous}};
};

// The schema: every number has a name and a range.
struct Rule {
  const char* field;
  long min, max;
};
constexpr Rule kNameRule{"device_name length", 1, 18};  // longer does not fit in the advert
constexpr Rule kScreenRule{"screen_percent", 5, 100};
constexpr Rule kColorRule{"color", 1, 0xFFFFFF};
constexpr Rule kBuzzRule{"buzz effect", 1, 123};  // effects in the DRV2605 library
constexpr Rule kCenterRule{"center_deg", 0, 359};
constexpr Rule kWidthRule{"width_deg", 15, 180};  // narrower is hard to hit by feel
constexpr Rule kSlotRule{"slot", 1, 3};

// Returns "" when the settings are usable, otherwise the first problem in plain words.
inline std::string validate(const Settings& s) {
  std::string error;
  auto fail = [&](const std::string& text) {
    if (error.empty()) error = text;
  };
  auto check = [&](const std::string& where, const Rule& r, long v) {
    if (v < r.min || v > r.max)
      fail(where + r.field + " is " + std::to_string(v) + ", allowed " + std::to_string(r.min) +
           " to " + std::to_string(r.max));
  };
  auto checkBuzz = [&](const std::string& where, const uint8_t* buzz) {
    check(where, kBuzzRule, buzz[0]);
    for (int i = 1; i < kBuzzSteps; i++) {
      if (buzz[i]) check(where, kBuzzRule, buzz[i]);
      if (buzz[i] && !buzz[i - 1]) fail(where + "buzz has a gap: put the zeros last");
    }
  };

  check("", kNameRule, s.device_name ? long(std::strlen(s.device_name)) : 0);
  check("", kScreenRule, s.screen_percent);
  checkBuzz("refused_buzz: ", s.refused_buzz);

  for (int i = 0; i < kModes; i++) {
    const std::string where = "mode " + std::to_string(i + 1) + ": ";
    check(where, kColorRule, long(s.modes[i].color));
    checkBuzz(where, s.modes[i].buzz);
    for (int j = 0; j < i; j++) {
      if (s.modes[i].color == s.modes[j].color) fail(where + "color is already used");
      if (!std::memcmp(s.modes[i].buzz, s.modes[j].buzz, kBuzzSteps))
        fail(where + "buzz is already used");
    }
  }

  int used = 0;
  for (int i = 0; i < kMaxZones; i++) {
    const Zone& a = s.zones[i];
    if (a.width_deg == 0) continue;
    used++;
    const std::string where = "zone " + std::to_string(i + 1) + ": ";
    check(where, kCenterRule, a.center_deg);
    check(where, kWidthRule, a.width_deg);
    check(where, kSlotRule, long(a.slot));
    for (int j = 0; j < i; j++) {
      const Zone& b = s.zones[j];
      if (b.width_deg == 0) continue;
      int apart = a.center_deg > b.center_deg ? a.center_deg - b.center_deg
                                              : b.center_deg - a.center_deg;
      if (apart > 180) apart = 360 - apart;
      if (2 * apart < a.width_deg + b.width_deg) fail(where + "overlaps another zone");
    }
  }
  if (!used) fail("zones: at least one is needed");
  return error;
}
