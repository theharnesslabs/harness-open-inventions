// Forma lamp logic. No hardware here: forma.cpp feeds it time and pin levels.
#pragma once

#include <cmath>
#include <cstdint>

namespace forma {

// --- PWM -------------------------------------------------------------------
constexpr uint32_t kPwmHz = 5000;
constexpr uint8_t kPwmBits = 13;  // the ESP32-C3 maximum at 5 kHz in Espressif's example
constexpr uint32_t kPwmPeriod = 1u << kPwmBits;
// Arduino core 2.x turns an all-ones duty into 2^bits, which the C3 forbids at
// maximum resolution. Stopping one lower avoids it.
constexpr uint32_t kDutyCeiling = kPwmPeriod - 2;

// --- Feel ------------------------------------------------------------------
constexpr int kSteps = 30;  // one full turn of a 30-detent knob
constexpr int kDefaultStep = 12;
constexpr float kDimmestLevel = 0.10f;  // perceived brightness of step 1
constexpr uint32_t kFadeInMs = 500;
constexpr uint32_t kFadeOutMs = 250;
constexpr uint32_t kDimGlideMs = 100;  // smooths each knob click
constexpr uint32_t kDebounceMs = 20;
constexpr uint32_t kSaveAfterMs = 2000;  // wait for the knob to rest, to spare the flash

// --- Power cap -------------------------------------------------------------
constexpr float kHardLimitWatts = 5.0f;
constexpr float kPowerMargin = 0.9f;  // room for supply voltage and meter error

struct Power {
  float stripFullWatts;    // strip at 100% duty, measured
  float electronicsWatts;  // everything else
  float limitWatts;        // whole lamp; values above 5 act as 5
};

// Highest duty that keeps average total draw under the limit.
// Missing or nonsense numbers give 0: no measurement, no light.
inline uint32_t maxDuty(const Power& p) {
  auto usable = [](float w) { return std::isfinite(w) && w > 0.0f; };
  if (!usable(p.stripFullWatts) || !usable(p.electronicsWatts) || !usable(p.limitWatts)) return 0;
  const float limit = p.limitWatts < kHardLimitWatts ? p.limitWatts : kHardLimitWatts;
  const float forStrip = limit * kPowerMargin - p.electronicsWatts;
  if (forStrip <= 0.0f) return 0;
  const float share = forStrip / p.stripFullWatts;
  if (share >= 1.0f) return kDutyCeiling;
  const uint32_t duty = static_cast<uint32_t>(share * kPwmPeriod);  // rounds down
  return duty < kDutyCeiling ? duty : kDutyCeiling;
}

// --- Brightness curve ------------------------------------------------------
// CIE 1931 lightness: perceived level 0..1 to light output 0..1, so clicks look even.
inline float curve(float level) {
  if (!(level > 0.0f)) return 0.0f;  // also catches NaN
  if (level >= 1.0f) return 1.0f;
  const float l = level * 100.0f;
  if (l <= 8.0f) return l / 903.3f;
  const float t = (l + 16.0f) / 116.0f;
  return t * t * t;
}

inline uint32_t dutyFor(float level, uint32_t cap) {
  return static_cast<uint32_t>(curve(level) * cap);
}

inline float levelForStep(int step) {
  return kDimmestLevel + (1.0f - kDimmestLevel) * (step - 1) / (kSteps - 1);
}

// --- Glide: a timed move between two levels --------------------------------
class Glide {
 public:
  void to(float target, uint32_t now, uint32_t ms) {
    from_ = update(now);
    to_ = target;
    start_ = now;
    ms_ = ms;
  }
  float update(uint32_t now) {
    const uint32_t elapsed = now - start_;
    if (elapsed >= ms_) {
      ms_ = 0;  // finished for good, so it can't replay when millis() wraps
      return to_;
    }
    return from_ + (to_ - from_) * elapsed / ms_;
  }
  uint32_t remaining(uint32_t now) const {
    const uint32_t elapsed = now - start_;
    return elapsed >= ms_ ? 0 : ms_ - elapsed;
  }

 private:
  float from_ = 0, to_ = 0;
  uint32_t start_ = 0, ms_ = 0;
};

// --- Knob: quadrature decoder ----------------------------------------------
// Contact bounce goes back and forth by one edge and cancels out.
class Knob {
 public:
  explicit Knob(int edgesPerDetent) : edges_(edgesPerDetent > 0 ? edgesPerDetent : 1) {}
  void begin(bool a, bool b) {
    last_ = position(a, b);
    sum_ = 0;
  }
  // Returns +1 or -1 for each completed click, otherwise 0.
  int update(bool a, bool b) {
    const int pos = position(a, b);
    const int delta = (pos - last_) & 3;
    last_ = pos;
    if (delta == 1) ++sum_;
    if (delta == 3) --sum_;
    // delta 2 means an edge was missed. Direction is unknown, so ignore it.
    if (sum_ >= edges_) { sum_ = 0; return 1; }
    if (sum_ <= -edges_) { sum_ = 0; return -1; }
    return 0;
  }

 private:
  static int position(bool a, bool b) { return a ? (b ? 2 : 3) : (b ? 1 : 0); }
  int edges_, last_ = 0, sum_ = 0;
};

// --- Button ----------------------------------------------------------------
// Starts as "held", so a switch stuck or pressed at boot does nothing until released.
class Button {
 public:
  bool update(bool raw, uint32_t now) {  // true once per press
    if (raw != raw_) {
      raw_ = raw;
      changed_ = now;
    }
    if (raw_ == stable_ || now - changed_ < kDebounceMs) return false;
    stable_ = raw_;
    return stable_;
  }

 private:
  bool raw_ = true, stable_ = true;
  uint32_t changed_ = 0;
};

// --- Lamp ------------------------------------------------------------------
class Lamp {
 public:
  Lamp(const Power& power, int edgesPerDetent) : cap_(maxDuty(power)), knob_(edgesPerDetent) {}

  // Every boot starts dark, whatever caused it: power-up, crash or watchdog.
  // savedStep is whatever storage returned; anything out of range is replaced.
  void begin(int savedStep, bool a, bool b) {
    on_ = false;
    glide_ = Glide();
    button_ = Button();
    knob_.begin(a, b);
    step_ = savedStep >= 1 && savedStep <= kSteps ? savedStep : kDefaultStep;
    saved_ = step_;
  }

  // Call about every millisecond. Returns the PWM duty to output.
  uint32_t tick(uint32_t now, bool a, bool b, bool pressed) {
    const int click = knob_.update(a, b);
    if (button_.update(pressed, now)) {
      on_ = !on_;
      glide_.to(on_ ? levelForStep(step_) : 0.0f, now, on_ ? kFadeInMs : kFadeOutMs);
    }
    if (on_ && click != 0) turn(click, now);  // the knob does nothing while off
    return dutyFor(glide_.update(now), cap_);
  }

  // Returns a step to store, once, after the knob has rested. Otherwise 0.
  int takeSave(uint32_t now) {
    if (step_ == saved_ || now - turnedAt_ < kSaveAfterMs) return 0;
    saved_ = step_;
    return step_;
  }

  bool on() const { return on_; }
  int step() const { return step_; }
  uint32_t cap() const { return cap_; }

 private:
  void turn(int click, uint32_t now) {
    const int next = step_ + click;
    if (next < 1 || next > kSteps) return;  // the dimmest step is still on
    step_ = next;
    turnedAt_ = now;
    // Turning during the fade-in keeps the fade's end time.
    const uint32_t left = glide_.remaining(now);
    glide_.to(levelForStep(step_), now, left > kDimGlideMs ? left : kDimGlideMs);
  }

  uint32_t cap_;
  Knob knob_;
  Button button_;
  Glide glide_;
  bool on_ = false;
  int step_ = kDefaultStep, saved_ = kDefaultStep;
  uint32_t turnedAt_ = 0;
};

}  // namespace forma
