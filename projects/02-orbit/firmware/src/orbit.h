#pragma once
// The dial itself: which mode is on, what each input does, and what to show.
#include <array>
#include <cmath>
#include "inputs.h"
#include "mode_ai.h"
#include "mode_light.h"
#include "mode_music.h"

constexpr int kCenterRadius = 90;  // taps closer than this to the middle are Primary
constexpr int kNoZone = -1, kCenterZone = -2;
using Buzz = std::array<uint8_t, kBuzzSteps>;

// Which landmark's zone a tap belongs to.
inline int zoneAt(const Settings& s, int x, int y) {
  const int dx = x - kScreen / 2, dy = y - kScreen / 2;
  if (dx * dx + dy * dy < kCenterRadius * kCenterRadius) return kCenterZone;
  const double angle = std::atan2(double(dx), double(-dy)) * 180.0 / 3.14159265358979;
  for (int i = 0; i < kMaxZones; i++) {
    if (s.zones[i].width_deg == 0) continue;
    const double off = std::fabs(std::remainder(angle - s.zones[i].center_deg, 360.0));
    if (2 * off < s.zones[i].width_deg) return i;
  }
  return kNoZone;
}

// One picture. The screen redraws only when this changes.
struct View {
  uint32_t color = 0xFFFFFF;
  const char* mode = "Orbit";
  const char* status = "";
  int dot_deg = 0;         // follows the ring
  int lit_zone = kNoZone;  // flashes after a tap
  int level = kLevelUnknown;
  bool operator==(const View& o) const {
    return color == o.color && mode == o.mode && status == o.status && dot_deg == o.dot_deg &&
           lit_zone == o.lit_zone && level == o.level;
  }
};

class Orbit {
 public:
  Orbit(const Settings& settings, Link& link)
      : settings_(settings), link_(link), out_(link), error_(validate(settings)) {}

  const std::string& error() const { return error_; }  // "" = settings are fine

  void turn(int clicks) {
    if (!error_.empty() || !clicks) return;
    clicks = std::max(-kMaxTurn, std::min(kMaxTurn, clicks));
    if (settings_.reverse_knob) clicks = -clicks;
    if (mode().turn(clicks, out_)) dot_deg_ = (dot_deg_ + clicks * 12 + 360) % 360;
  }

  void gesture(Gesture g, int x, int y, uint32_t now) {
    if (!error_.empty() || g == Gesture::None) return;
    if (g != Gesture::Tap) {
      current_ = (current_ + (g == Gesture::SwipeLeft ? 1 : kModes - 1)) % kModes;
      lit_zone_ = kNoZone;
      buzz(style().buzz, kBuzzSteps);
      return;
    }
    const int zone = zoneAt(settings_, x, y);
    if (zone == kNoZone) return;
    const Slot slot = zone == kCenterZone ? Slot::Primary : settings_.zones[zone].slot;
    if (mode().press(slot, out_)) {
      lit_zone_ = zone;
      lit_at_ = now;
      buzz(style().buzz, 1);
    } else {
      buzz(settings_.refused_buzz, kBuzzSteps);  // you can feel that nothing happened
    }
  }

  void heard(const uint8_t* data, size_t length, uint32_t now) { out_.heard(data, length, now); }

  void tick(uint32_t now) {
    out_.tick(now);
    if (now - lit_at_ >= 300) lit_zone_ = kNoZone;
  }

  // True once for each vibration to play.
  bool takeBuzz(Buzz& pattern) {
    if (!buzz_[0]) return false;
    pattern = buzz_;
    buzz_ = {};
    return true;
  }

  View view() const {
    View v;
    v.status = "Check orbit_config.h";
    if (!error_.empty()) return v;
    v.color = style().color;
    v.mode = mode().name();
    v.status = status();
    v.dot_deg = dot_deg_;
    v.lit_zone = lit_zone_;
    if (&mode() == &light_) v.level = out_.level();
    return v;
  }

 private:
  const Mode& mode() const { return *modes_[current_]; }
  const ModeStyle& style() const { return settings_.modes[current_]; }
  const char* status() const {
    if (!link_.ready()) return "Waiting for computer";
    if (!mode().needsApp()) return "Ready";
    switch (out_.appState()) {
      case AppState::Absent: return "Open companion app";
      case AppState::Failed: return "App couldn't do it";
      case AppState::NoAnswer: return "No answer from app";
      default: return "Ready";
    }
  }
  void buzz(const uint8_t* steps, int count) {
    buzz_ = {};
    std::copy(steps, steps + count, buzz_.begin());
  }

  const MusicMode music_{};
  const LightMode light_{};
  const AiMode ai_{};
  const Mode* const modes_[kModes] = {&music_, &light_, &ai_};
  const Settings& settings_;
  Link& link_;
  Outbox out_;
  const std::string error_;
  int current_ = 0, dot_deg_ = 0, lit_zone_ = kNoZone;
  uint32_t lit_at_ = 0;
  Buzz buzz_{};
};
