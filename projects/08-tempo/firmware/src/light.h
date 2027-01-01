#pragma once
// The light: the message from the dial, the fade, and the current limit. No hardware here.
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>
#include "tempo_settings.h"

constexpr int kFull = 10000;  // the brightest level

// Six bytes: 'T', version, pair (high, low), level (high, low).
using LightPacket = std::array<uint8_t, 6>;

inline LightPacket encodeLight(int pair, int level) {
  return {'T', 1, uint8_t(pair >> 8), uint8_t(pair), uint8_t(level >> 8), uint8_t(level)};
}

// Returns the level, or -1 if the message is malformed or meant for another Tempo.
inline int decodeLight(const uint8_t* data, size_t length, int pair) {
  if (!data || length != 6 || data[0] != 'T' || data[1] != 1) return -1;
  if (pair == 0 || (data[2] << 8 | data[3]) != pair) return -1;
  const int level = data[4] << 8 | data[5];
  return level <= kFull ? level : -1;
}

// Glides between levels, and goes dark if the dial stops talking.
class Fade {
 public:
  static constexpr uint32_t kLost = 3000;

  void heard(int level, uint32_t now) {
    if (level < 0 || level > kFull) return;
    target_ = level;
    heard_at_ = now;
    linked_ = true;
  }
  // Returns the level to show now. Dark to full takes one second.
  int tick(uint32_t now) {
    if (linked_ && now - heard_at_ >= kLost) {
      linked_ = false;
      target_ = 0;
    }
    const int step = int(std::min<uint32_t>(now - last_, 1000)) * (kFull / 1000);
    last_ = now;
    level_ += std::max(-step, std::min(step, target_ - level_));
    return level_;
  }

 private:
  int level_ = 0, target_ = 0;
  bool linked_ = false;
  uint32_t heard_at_ = 0, last_ = 0;
};

struct Rgb {
  uint8_t r, g, b;
};

// The color of every LED. The ring's estimated current never passes ring_limit_ma.
// Bad settings give an empty ring.
inline std::vector<Rgb> ringColors(const Settings& s, int level) {
  if (!validate(s).empty()) return {};
  std::vector<Rgb> ring(s.ring_leds, Rgb{0, 0, 0});
  level = std::max(0, std::min(kFull, level));
  const int r = s.light_color >> 16 & 255, g = s.light_color >> 8 & 255, b = s.light_color & 255;
  const double full_ma = s.ring_leds * (r + g + b) / 255.0 * s.led_channel_ma;
  const double budget_ma = s.ring_limit_ma - s.ring_leds * kIdleMa;
  const double scale = std::max(0.0, std::min(1.0, budget_ma / full_ma)) * level / kFull;

  // Carry each rounding loss to the next LED. Low tide then fades smoothly, not in big steps.
  double carry_r = 0, carry_g = 0, carry_b = 0;
  auto next = [scale](int channel, double& carry) {
    carry += channel * scale;
    const uint8_t whole = uint8_t(carry);
    carry -= whole;
    return whole;
  };
  for (Rgb& led : ring) led = {next(r, carry_r), next(g, carry_g), next(b, carry_b)};
  return ring;
}
