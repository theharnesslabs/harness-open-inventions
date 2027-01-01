// Bloom: all behavior that needs no hardware. Times are in seconds since start.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace bloom {

constexpr int kReadings = 10;      // good readings in one check
constexpr int kMaxAttempts = 14;   // give up after this many tries
constexpr uint16_t kRawMin = 100;  // the product page says about 200 (dry) to 2000 (wet)
constexpr uint16_t kRawMax = 2500;
constexpr int kMatches = 3;            // matching checks needed to change state
constexpr uint32_t kCheckS = 30 * 60;  // normal check interval
constexpr uint32_t kConfirmS = 60;     // interval while a change is being confirmed
constexpr uint32_t kStuckS = 3 * 3600; // a live sensor should jitter within this time
constexpr int kStuckBursts = 6;
constexpr int kMinSpan = 100;  // smallest useful wet minus dry. Tune for your mix.
constexpr uint32_t kCalTimeoutS = 2 * 3600;

struct Settings {
  int soonBelow = 45;  // percent
  int waterBelow = 25;
  int hysteresis = 5;
  int nightStart = 21;  // hour, 0-23. Equal start and end means no night hours.
  int nightEnd = 7;
  bool light = true;
};

// ---- Soil readings ----

// Collects ten good readings. Failed or impossible ones are retried, never averaged in.
class Burst {
 public:
  void add(uint16_t raw) {
    if (done()) return;
    attempts_++;
    if (raw >= kRawMin && raw <= kRawMax) good_[count_++] = raw;
  }
  bool done() const { return ok() || attempts_ == kMaxAttempts; }
  bool ok() const { return count_ == kReadings; }
  uint16_t reading(int i) const { return good_[i]; }
  uint16_t median() const {
    if (!ok()) return 0;
    uint16_t s[kReadings];
    std::copy(good_, good_ + kReadings, s);
    std::sort(s, s + kReadings);
    return (s[kReadings / 2 - 1] + s[kReadings / 2]) / 2;
  }
  bool flat() const {  // every reading identical
    return ok() && std::all_of(good_, good_ + kReadings, [this](uint16_t v) { return v == good_[0]; });
  }

 private:
  uint16_t good_[kReadings] = {};
  int count_ = 0, attempts_ = 0;
};

// ---- Calibration ----

struct Calibration {
  uint16_t dry = 0, wet = 0;
};

enum class CalError { None, NoSensor, TooClose, Reversed, BadValue };

inline CalError checkCalibration(const Calibration& c) {
  int span = int(c.wet) - int(c.dry);
  if (std::abs(span) < kMinSpan) return CalError::TooClose;
  if (span < 0) return CalError::Reversed;
  if (c.dry < kRawMin || c.wet > kRawMax) return CalError::BadValue;
  return CalError::None;
}

// Only call with a calibration that passed checkCalibration.
inline int percent(uint16_t raw, const Calibration& c) {
  int p = (int(raw) - c.dry) * 100 / (int(c.wet) - c.dry);
  return std::max(0, std::min(100, p));
}

enum class CalStep { Idle, Dry, Wet };

class Calibrator {
 public:
  CalStep step() const { return step_; }
  CalError error() const { return error_; }
  bool active() const { return step_ != CalStep::Idle; }
  void start(uint32_t now) { step_ = CalStep::Dry; error_ = CalError::None; touched_ = now; }
  void cancel() { step_ = CalStep::Idle; }
  void tick(uint32_t now) {
    if (active() && now - touched_ >= kCalTimeoutS) cancel();
  }
  // Returns true when both values are good. A rejected pair goes back to the dry step.
  bool capture(const Burst& b, uint32_t now, Calibration& out) {
    if (!active()) return false;
    touched_ = now;
    error_ = b.ok() ? CalError::None : CalError::NoSensor;
    if (!b.ok()) return false;
    if (step_ == CalStep::Dry) {
      dry_ = b.median();
      step_ = CalStep::Wet;
      return false;
    }
    Calibration c{dry_, b.median()};
    error_ = checkCalibration(c);
    step_ = error_ == CalError::None ? CalStep::Idle : CalStep::Dry;
    if (error_ != CalError::None) return false;
    out = c;
    return true;
  }

 private:
  CalStep step_ = CalStep::Idle;
  CalError error_ = CalError::None;
  uint16_t dry_ = 0;
  uint32_t touched_ = 0;
};

// ---- Plant state and sensor faults ----

enum class State { None, Happy, Soon, WaterMe };  // None: not known yet
enum class Fault { None, Disconnected, Stuck };

// Leaving a drier state takes a few percent extra, so the edge doesn't flicker.
inline State classify(int pct, State current, const Settings& s) {
  int water = s.waterBelow + (current == State::WaterMe ? s.hysteresis : 0);
  int soon = s.soonBelow + (current == State::Soon || current == State::WaterMe ? s.hysteresis : 0);
  return pct < water ? State::WaterMe : pct < soon ? State::Soon : State::Happy;
}

class Monitor {
 public:
  State state() const { return state_; }
  Fault fault() const { return fault_; }
  int shownPercent() const { return shown_; }
  bool confirming() const { return matches_ > 0; }

  void restart() { state_ = State::None; matches_ = 0; }

  void update(const Burst& b, const Calibration& cal, const Settings& s, uint32_t now) {
    fault_ = findFault(b, now);
    if (fault_ != Fault::None || checkCalibration(cal) != CalError::None) return restart();

    int pct = percent(b.median(), cal);
    State target = classify(pct, state_, s);
    if (target != state_) {
      matches_ = target == candidate_ && matches_ > 0 ? matches_ + 1 : 1;
      candidate_ = target;
      if (matches_ < kMatches) return;  // keep showing the old state and its value
      state_ = target;
    }
    matches_ = 0;
    shown_ = (pct + 2) / 5 * 5;  // 5% steps: finer would only redraw noise
  }

 private:
  Fault findFault(const Burst& b, uint32_t now) {
    if (!b.ok()) {
      flatBursts_ = 0;
      return Fault::Disconnected;
    }
    if (!b.flat()) {
      flatBursts_ = 0;
    } else if (flatBursts_ > 0 && b.median() == flatValue_) {
      flatBursts_++;
    } else {
      flatBursts_ = 1;
      flatValue_ = b.median();
      flatSince_ = now;
    }
    return flatBursts_ >= kStuckBursts && now - flatSince_ >= kStuckS ? Fault::Stuck : Fault::None;
  }

  State state_ = State::None, candidate_ = State::None;
  Fault fault_ = Fault::None;
  int matches_ = 0, shown_ = 0, flatBursts_ = 0;
  uint16_t flatValue_ = 0;
  uint32_t flatSince_ = 0;
};

// ---- Air sensor (SHTC3 data format) ----

struct Air {
  bool ok = false;
  float celsius = 0, humidity = 0;
};

inline uint8_t crc8(const uint8_t* d, int n) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < n; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++) crc = crc & 0x80 ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}

inline Air decodeAir(const uint8_t d[6]) {  // temperature, CRC, humidity, CRC
  Air a;
  if (crc8(d, 2) != d[2] || crc8(d + 3, 2) != d[5]) return a;
  a.ok = true;
  a.celsius = -45 + 175 * ((d[0] << 8 | d[1]) / 65536.0f);
  a.humidity = 100 * ((d[3] << 8 | d[4]) / 65536.0f);
  return a;
}

// ---- Clock and night hours ----

class Clock {
 public:
  bool known() const { return known_; }
  void set(int hour, int minute, uint32_t now) {
    known_ = true;
    base_ = hour * 60 + minute;
    setAt_ = now;
  }
  int hour(uint32_t now) const { return (base_ + (now - setAt_) / 60) / 60 % 24; }

 private:
  bool known_ = false;
  uint32_t base_ = 0, setAt_ = 0;
};

inline bool isNight(int hour, int start, int end) {
  return start <= end ? hour >= start && hour < end : hour >= start || hour < end;
}

// ---- Button and serial commands ----

enum class Press { None, Short, Long };

class Button {  // debounced. Long fires while still held.
 public:
  Press update(bool down, uint32_t ms) {
    if (down != last_) { last_ = down; changed_ = ms; }
    if (ms - changed_ < 40) return Press::None;
    if (!down) {
      bool isShort = armed_ && held_;
      armed_ = true;  // a button stuck down from power-up does nothing
      held_ = false;
      return isShort ? Press::Short : Press::None;
    }
    if (!armed_) return Press::None;
    held_ = true;
    if (ms - changed_ < 3000) return Press::None;
    armed_ = false;  // wait for release
    return Press::Long;
  }

 private:
  bool last_ = true, armed_ = false, held_ = false;
  uint32_t changed_ = 0;
};

enum class Cmd { Bad, Calibrate, Next, Cancel, Check, Time, Night, LightOn, LightOff };
struct Command {
  Cmd type = Cmd::Bad;
  int a = 0, b = 0;
};

inline Command parseCommand(const char* s) {
  auto within = [](int v, int top) { return v >= 0 && v <= top; };
  int a, b;
  char extra;
  if (sscanf(s, "time %2d:%2d %c", &a, &b, &extra) == 2 && within(a, 23) && within(b, 59)) return {Cmd::Time, a, b};
  if (sscanf(s, "night %2d %2d %c", &a, &b, &extra) == 2 && within(a, 23) && within(b, 23)) return {Cmd::Night, a, b};
  const struct { const char* word; Cmd type; } words[] = {
      {"cal", Cmd::Calibrate}, {"next", Cmd::Next}, {"cancel", Cmd::Cancel}, {"check", Cmd::Check},
      {"light on", Cmd::LightOn}, {"light off", Cmd::LightOff}};
  for (auto& w : words)
    if (!strcmp(s, w.word)) return {w.type, 0, 0};
  return {};
}

// ---- Screen contents ----

struct View {
  char title[12] = "";
  char line[4][28] = {};
  bool puddle = false;
  bool operator==(const View& o) const {
    for (int i = 0; i < 4; i++)
      if (strcmp(line[i], o.line[i])) return false;
    return !strcmp(title, o.title) && puddle == o.puddle;
  }
};

class RedrawGate {  // true only when something on the screen would differ
 public:
  bool changed(const View& v) {
    if (drawn_ && v == last_) return false;
    last_ = v;
    return drawn_ = true;
  }

 private:
  bool drawn_ = false;
  View last_;
};

// ---- The planter: ties it all together ----

class Planter {
 public:
  Planter(const Settings& s = {}, const Calibration& c = {}) : settings_(s), cal_(c) {}

  const Settings& settings() const { return settings_; }
  const Calibration& calibration() const { return cal_; }
  State state() const { return monitor_.state(); }
  Fault fault() const { return monitor_.fault(); }
  bool calibrating() const { return guide_.active(); }
  // Each returns true once after a change that must be stored.
  bool takeCalibrationChange() { bool d = calChanged_; calChanged_ = false; return d; }
  bool takeSettingsChange() { bool d = setChanged_; setChanged_ = false; return d; }

  void onButton(Press p, uint32_t now) {
    if (p == Press::Short) {
      if (calibrating()) capture_ = true;
      else setLight(!settings_.light);
    } else if (p == Press::Long) {
      if (calibrating()) leaveCalibration(now);
      else startCalibration(now);
    }
  }

  bool onCommand(const Command& c, uint32_t now) {  // false: not understood or not possible now
    switch (c.type) {
      case Cmd::Calibrate: startCalibration(now); return true;
      case Cmd::Next: if (calibrating()) capture_ = true; return calibrating();
      case Cmd::Cancel: if (!calibrating()) return false; leaveCalibration(now); return true;
      case Cmd::Check: if (calibrating()) return false; nextCheck_ = now; return true;
      case Cmd::Time: clock_.set(c.a, c.b, now); return true;
      case Cmd::Night: settings_.nightStart = c.a; settings_.nightEnd = c.b; setChanged_ = true; return true;
      case Cmd::LightOn: setLight(true); return true;
      case Cmd::LightOff: setLight(false); return true;
      default: return false;
    }
  }

  void tick(uint32_t now) {
    if (!calibrating()) return;
    guide_.tick(now);
    if (!calibrating()) leaveCalibration(now);
  }

  bool sampleDue(uint32_t now) const { return calibrating() ? capture_ : now >= nextCheck_; }

  void onSample(const Burst& b, uint32_t now) {
    if (calibrating()) {
      capture_ = false;
      if (guide_.capture(b, now, cal_)) {
        calChanged_ = true;
        leaveCalibration(now);
      }
      return;
    }
    monitor_.update(b, cal_, settings_, now);
    bool soon = monitor_.confirming() || fault() == Fault::Disconnected;
    nextCheck_ = now + (soon ? kConfirmS : kCheckS);
  }

  void onAir(const Air& a) { air_ = a; }

  // An unknown time counts as night: the light never guesses.
  bool ledOn(uint32_t now) const {
    return settings_.light && !calibrating() && state() == State::WaterMe && clock_.known() &&
           !isNight(clock_.hour(now), settings_.nightStart, settings_.nightEnd);
  }

  View view() const {
    if (calibrating()) return calibrationView();
    if (fault() == Fault::Disconnected) return make("No sensor", "Check the soil cable.", "Retrying each minute.");
    if (fault() == Fault::Stuck) return make("Stuck", "Soil reading is frozen.", "Unplug USB, then retry.");
    if (checkCalibration(cal_) != CalError::None) return make("Calibrate", "Hold BOOT for 3 s", "to set dry and wet.");
    if (state() == State::None) return make("Checking", "Takes about 2 minutes.");

    View v = make(state() == State::Happy ? "Happy" : state() == State::Soon ? "Soon" : "Water me");
    snprintf(v.line[0], sizeof v.line[0], "Soil %d%%", monitor_.shownPercent());
    if (air_.ok)
      snprintf(v.line[1], sizeof v.line[1], "Air %d C, %d%% RH", int(std::lround(air_.celsius)),
               int(std::lround(air_.humidity / 5)) * 5);
    else
      snprintf(v.line[1], sizeof v.line[1], "Air sensor: no data");
    if (!settings_.light) snprintf(v.line[2], sizeof v.line[2], "Light off");
    else if (!clock_.known()) snprintf(v.line[2], sizeof v.line[2], "Light off: set clock");
    v.puddle = state() == State::WaterMe;
    return v;
  }

 private:
  static View make(const char* title, const char* a = "", const char* b = "", const char* c = "", const char* d = "") {
    View v;
    snprintf(v.title, sizeof v.title, "%s", title);
    const char* text[] = {a, b, c, d};
    for (int i = 0; i < 4; i++) snprintf(v.line[i], sizeof v.line[i], "%s", text[i]);
    return v;
  }

  View calibrationView() const {
    const char* note = "Hold BOOT to cancel";
    switch (guide_.error()) {
      case CalError::NoSensor: note = "Failed: no sensor"; break;
      case CalError::TooClose: note = "Failed: too similar"; break;
      case CalError::Reversed: note = "Failed: reversed"; break;
      case CalError::BadValue: note = "Failed: bad reading"; break;
      default: break;
    }
    if (guide_.step() == CalStep::Dry) return make("Dry step", "1. Sensor in dry mix", "2. Press BOOT", "", note);
    return make("Wet step", "1. Soak the same mix", "2. Wait 10 minutes", "3. Press BOOT", note);
  }

  void startCalibration(uint32_t now) { guide_.start(now); capture_ = false; }
  void leaveCalibration(uint32_t now) {  // the sensor was moved, so start the state again
    guide_.cancel();
    capture_ = false;
    monitor_.restart();
    nextCheck_ = now;
  }
  void setLight(bool on) { settings_.light = on; setChanged_ = true; }

  Settings settings_;
  Calibration cal_;
  Calibrator guide_;
  Monitor monitor_;
  Clock clock_;
  Air air_;
  uint32_t nextCheck_ = 0;
  bool capture_ = false, calChanged_ = false, setChanged_ = false;
};

}  // namespace bloom
