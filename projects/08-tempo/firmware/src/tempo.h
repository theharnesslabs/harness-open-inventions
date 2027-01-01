#pragma once
// The timer itself: what turning and tapping do, what to show, what to feel, how bright the tide is.
#include <array>
#include <cstdio>
#include "inputs.h"
#include "light.h"
#include "tempo_settings.h"

// Up to four DRV2605 effects played in a row; 0 ends the list. The same format as Orbit's.
using Buzz = std::array<uint8_t, 4>;

// Effect numbers from the DRV2605 effect library. To change how a level feels, edit its row.
struct Feel {
  const char* notice;  // 11 letters fit on the screen
  uint8_t minute, five, tap, end;
};
constexpr Feel kFeels[4] = {
    {"Buzz off", 0, 0, 0, 0},
    {"Buzz low", 6, 3, 9, 50},
    {"Buzz medium", 5, 2, 8, 49},
    {"Buzz high", 4, 1, 7, 47},
};

enum class Phase { Setting, Running, Paused, Done };
enum class Pulse { None, Minute, Five, Start, Pause, End };  // later ones replace earlier ones

// One picture. It says everything in words, digits and arc length, and holds no color.
struct View {
  std::string word, big, small;
  int arc_tenths = 0;  // tenths of a degree, clockwise from the top; the full circle is 90 minutes
  bool operator==(const View& o) const {
    return word == o.word && big == o.big && small == o.small && arc_tenths == o.arc_tenths;
  }
};

class Tempo {
 public:
  static constexpr uint32_t kMinute = 60000;
  static constexpr uint32_t kAwake = 30000;   // the light waits this long for you to start
  static constexpr uint32_t kSwell = 3000;    // one slow swell of light, and one buzz, at the end
  static constexpr int kSwells = 10;

  explicit Tempo(const Settings& s) : s_(s), error_(validate(s)) {
    if (!error_.empty()) return;
    minutes_ = s.start_minutes;
    left_ms_ = minutes_ * kMinute;
    setVibration(s.vibration);
  }

  const std::string& error() const { return error_; }  // "" = settings are fine
  Phase phase() const { return phase_; }
  int minutes() const { return minutes_; }
  int vibration() const { return vibration_; }
  void setVibration(int level) { vibration_ = level < 0 ? 0 : level > 3 ? 3 : level; }

  // One click is one minute. Ignored while running, so a knock can't change your session.
  void turn(int clicks, uint32_t now) {
    tick(now);
    if (!clicks || !error_.empty() || phase_ == Phase::Running) return;
    if (phase_ == Phase::Paused) minutes_ = int((left_ms_ + kMinute - 1) / kMinute);
    phase_ = Phase::Setting;
    wake(now);
    if (s_.reverse_knob) clicks = -clicks;
    for (const int step = clicks > 0 ? 1 : -1; clicks; clicks -= step) {
      if (minutes_ + step < 1 || minutes_ + step > kMaxMinutes) break;  // no pulse: nothing changed
      minutes_ += step;
      buzz(minutes_ % 5 ? Pulse::Minute : Pulse::Five);
    }
    left_ms_ = minutes_ * kMinute;
  }

  // Tap starts, pauses, resumes, and ends the alert. Swipe right or left for more or less vibration.
  void gesture(Gesture g, uint32_t now) {
    tick(now);
    if (!error_.empty() || g == Gesture::None) return;
    wake(now);
    if (g != Gesture::Tap) {
      setVibration(vibration_ + (g == Gesture::SwipeRight ? 1 : -1));
      notice_ = true;
      noticed_ = now;
      buzz(Pulse::Five);  // a sample of the new level
      return;
    }
    notice_ = false;
    if (phase_ == Phase::Running) {
      left_ms_ = leftMs(now);
      phase_ = Phase::Paused;
      buzz(Pulse::Pause);
    } else if (phase_ == Phase::Done) {
      phase_ = Phase::Setting;
      left_ms_ = minutes_ * kMinute;
      pending_ = Pulse::None;
    } else {
      phase_ = Phase::Running;
      since_ = now;
      buzz(Pulse::Start);
    }
  }

  void tick(uint32_t now) {
    if (awake_ && now - touched_ >= kAwake) awake_ = false;
    if (notice_ && now - noticed_ >= 1500) notice_ = false;
    if (phase_ == Phase::Running && leftMs(now) == 0) {
      phase_ = Phase::Done;
      left_ms_ = 0;
      since_ = now;
      swells_ = kSwells;
      buzz(Pulse::End);
    }
    while (phase_ == Phase::Done && swells_ && now - since_ >= kSwell) {
      since_ += kSwell;
      if (--swells_) buzz(Pulse::End);
    }
  }

  // Worked out from the start time, never by counting ticks, so a slow loop can't add drift.
  uint32_t leftMs(uint32_t now) const {
    if (phase_ != Phase::Running) return left_ms_;
    const uint32_t ran = now - since_;  // stays right when the clock wraps
    return ran >= left_ms_ ? 0 : left_ms_ - ran;
  }

  // True once for each vibration to play. If you turn faster than the motor can play,
  // minute pulses merge; a five-minute pulse waits its turn instead.
  bool takeBuzz(uint32_t now, Buzz& out) {
    if (pending_ == Pulse::None || now - played_ < hold_) return false;
    const Pulse p = pending_;
    pending_ = Pulse::None;
    const Feel& f = kFeels[vibration_];
    if (vibration_ == 0) return false;
    played_ = now;
    hold_ = p == Pulse::Minute ? 60 : p == Pulse::End ? 600 : 200;
    switch (p) {
      case Pulse::Minute: out = {f.minute}; break;
      case Pulse::Five: out = {f.five, f.five}; break;
      case Pulse::Start: out = {f.tap}; break;
      case Pulse::Pause: out = {f.tap, f.tap}; break;
      default: out = {f.end, f.end, f.end}; break;
    }
    return true;
  }

  // 0 (dark) to kFull. Each equal share of the session halves the light the same number of
  // times, which should make the glow sink down the tapered wall at a steady speed.
  int light(uint32_t now) const {
    if (!error_.empty()) return 0;
    if (phase_ == Phase::Setting) return awake_ ? kFull : 0;
    if (phase_ == Phase::Done) {
      if (!swells_) return 0;
      const int t = int((now - since_) % kSwell), half = kSwell / 2;
      return kFull / 10 + (t < half ? t : int(kSwell) - t) * (kFull - kFull / 10) / half;
    }
    const double share = double(leftMs(now)) / (minutes_ * kMinute);
    return int(kFull * std::exp2(s_.tide_halvings * (share - 1)));
  }

  View view(uint32_t now) const {
    if (!error_.empty()) return {"Check", "!", "config", 0};
    static const char* const words[] = {"Turn or tap", "Focus", "Paused", "Time's up"};
    View v;
    v.word = notice_ ? kFeels[vibration_].notice : words[int(phase_)];
    const uint32_t ms = leftMs(now);
    v.arc_tenths = int((uint64_t(ms) * 3600 + kMaxMinutes * kMinute - 1) / (kMaxMinutes * kMinute));
    const int seconds = int((ms + 999) / 1000);
    if (phase_ == Phase::Setting) {
      v.big = std::to_string(minutes_);
      v.small = minutes_ == 1 ? "minute" : "minutes";
    } else if (seconds < 60) {
      v.big = std::to_string(seconds);
      v.small = "seconds";
    } else {
      char text[24];
      snprintf(text, sizeof text, "min %02d s", seconds % 60);
      v.big = std::to_string(seconds / 60);
      v.small = text;
    }
    return v;
  }

 private:
  void buzz(Pulse p) {
    if (p > pending_) pending_ = p;
  }
  void wake(uint32_t now) {
    awake_ = true;
    touched_ = now;
  }

  const Settings& s_;
  const std::string error_;
  Phase phase_ = Phase::Setting;
  Pulse pending_ = Pulse::None;
  int minutes_ = 1, vibration_ = 0, swells_ = 0;
  bool awake_ = false, notice_ = false;
  uint32_t left_ms_ = kMinute, since_ = 0, touched_ = 0, noticed_ = 0, played_ = 0, hold_ = 0;
};
