// Desktop Rover "Side-Eye": all decisions, no hardware.
// Call Rover::step() every few milliseconds. It returns motor duty from -1 to 1.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace rover {

constexpr float kSpeedCapMmS = 300;    // ATLAS-F4: duty is cut at this measured speed
constexpr float kMaxTargetMmS = 270;   // highest speed ever asked for, leaves room for overshoot
constexpr float kTurnMmS = 60;         // wheel speed while turning in place
constexpr float kRampMmS2 = 600;
constexpr float kStallS = 0.45f;       // trips early enough to cut power within 0.5 s
constexpr uint32_t kLateMs = 50;       // longest gap between control steps
constexpr uint32_t kDepthStaleMs = 300;
constexpr uint32_t kGlanceMs = 500;
constexpr uint32_t kBrakeMs = 300;     // brake after a stop, then switch the driver off
constexpr int kNearMm = 20, kFarMm = 4000;
constexpr int kTurnAtMm = 350;         // stop and look for another way
constexpr int kClearMm = 420;          // a direction this open counts as clear
constexpr float kScanDeg = 40;         // keep turning until this much is clear, then aim at its middle
constexpr float kGiveUpDeg = 400;

// Time since `then`. Safe when the millisecond counter wraps.
inline uint32_t since(uint32_t now, uint32_t then) {
  const int32_t d = static_cast<int32_t>(now - then);
  return d > 0 ? static_cast<uint32_t>(d) : 0;
}

struct Settings {
  float wheelDiameterMm = 40;    // measured over the tire
  float trackWidthMm = 100;
  float countsPerWheelRev = 0;   // 0 = not measured yet, so the rover refuses to start
  float cruiseMmS = 200;
  float sensorHeightMm = 55;
  bool flipColumns = false, flipRows = false;
  bool valid() const {
    return wheelDiameterMm > 0 && trackWidthMm > 0 && countsPerWheelRev > 0 && cruiseMmS > 0 &&
           sensorHeightMm > 0;
  }
};

// Anything outside the calibrated floor range is an edge: no echo, unplugged, shorted or uncalibrated.
inline bool edgeSeen(int raw, int floorMin, int floorMax) {
  return floorMin >= floorMax || raw < floorMin || raw > floorMax;
}

struct Sectors {
  int left = 0, center = 0, right = 0;  // mm; 0 = unknown, treated as blocked
  int nearest() const { return std::min(left, std::min(center, right)); }
};

// ATLAS-F5. Rows below the horizon see the floor, so a reading there only counts
// when it is clearly nearer than the floor should be.
inline Sectors reduceGrid(const int16_t* mm, const uint8_t* status, const Settings& s) {
  int nearest[3] = {kFarMm, kFarMm, kFarMm}, seen[3] = {0, 0, 0};
  for (int i = 0; i < 64; i++) {
    if (status[i] != 5 && status[i] != 9) continue;  // the sensor's "valid" codes
    const int row = s.flipRows ? 7 - i / 8 : i / 8;  // 0 = top
    const int col = s.flipColumns ? 7 - i % 8 : i % 8;  // 0 = the rover's left
    const int sector = col < 3 ? 0 : col < 5 ? 1 : 2;
    seen[sector]++;
    const int d = std::clamp<int>(mm[i], kNearMm, kFarMm);
    if (row >= 4) {
      const float down = (row - 3.5f) * (45.0f / 8) * 3.14159f / 180;
      if (d > 0.7f * s.sensorHeightMm / std::tan(down)) continue;
    }
    nearest[sector] = std::min(nearest[sector], d);
  }
  // An open view still sees floor. Almost no valid zones means the sensor can't tell.
  for (int k = 0; k < 3; k++)
    if (seen[k] < 3) nearest[k] = 0;
  return {nearest[0], nearest[1], nearest[2]};
}

// Used by an independent timer that cuts the motors if the control task hangs.
class Watchdog {
 public:
  explicit Watchdog(uint32_t limitMs) : limit_(limitMs) {}
  void feed(uint32_t now) { fedAt_ = now; fed_ = true; }
  bool expired(uint32_t now) const { return !fed_ || since(now, fedAt_) > limit_; }
 private:
  uint32_t limit_;
  std::atomic<uint32_t> fedAt_{0};
  std::atomic<bool> fed_{false};
};

// Counts one press per push, and ignores a button already held at power-up.
class Button {
 public:
  bool pressed(bool down, uint32_t now) {
    if (down != raw_ || !started_) { raw_ = down; changedAt_ = now; started_ = true; }
    if (raw_ == stable_ || since(now, changedAt_) < 30) return false;
    stable_ = raw_;
    return stable_;
  }
 private:
  bool raw_ = true, stable_ = true, started_ = false;
  uint32_t changedAt_ = 0;
};

// Speed control, speed limit and stall detection for one wheel.
class Wheel {
 public:
  float step(float wanted, float movedMm, float dt) {
    speed_ += 0.3f * (movedMm / dt - speed_);
    if (wanted == 0) {
      target_ = integral_ = progress_ = stuckS_ = 0;
      return 0;
    }
    wanted = std::clamp(wanted, -kMaxTargetMmS, kMaxTargetMmS);
    target_ += std::clamp(wanted - target_, -kRampMmS2 * dt, kRampMmS2 * dt);
    const float dir = target_ >= 0 ? 1 : -1;
    if (dir != dir_) { dir_ = dir; progress_ = stuckS_ = 0; }
    // Only movement in the commanded direction counts, so crossed wires trip this too.
    progress_ = std::max(0.0f, progress_ + movedMm * dir);
    stuckS_ += dt;
    if (progress_ >= 2) progress_ = stuckS_ = 0;
    if (std::fabs(speed_) >= kSpeedCapMmS) { integral_ = 0; return 0; }
    const float error = target_ - speed_;
    integral_ = std::clamp(integral_ + error * 0.01f * dt, -1.0f, 1.0f);
    return std::clamp(error * 0.002f + integral_, -1.0f, 1.0f);
  }
  bool stalled() const { return stuckS_ >= kStallS; }
 private:
  float speed_ = 0, target_ = 0, integral_ = 0, progress_ = 0, stuckS_ = 0, dir_ = 1;
};

enum class State { Wait, Glance, Turn, Center, Drive, Edge, Fault };
enum class Fault { None, Setup, Depth, Stall, Late, NoPath };

struct Inputs {
  uint32_t nowMs = 0;
  bool edgeLeft = true, edgeRight = true;  // true = no floor seen
  bool startDown = false;
  bool hardwareReady = false;              // every motor, encoder and edge pin is set
  Sectors depth;
  uint32_t depthAtMs = 0;
  int32_t leftCount = 0, rightCount = 0;   // forward counts up
};

struct Output {
  float left = 0, right = 0;  // 0 = brake
  bool enable = false;        // motor driver on
};

struct Eye {
  float gaze;  // +1 = the rover's left
  int pupil;   // radius in pixels
  float lid;   // part of the eye covered
};

class Rover {
 public:
  explicit Rover(const Settings& s) : s_(s) {}

  Output step(const Inputs& in) {
    now_ = in.nowMs;
    const uint32_t gap = first_ ? 0 : since(now_, last_);
    const float dt = std::max<uint32_t>(gap, 1) / 1000.0f;
    const float mmPerCount = s_.valid() ? 3.14159f * s_.wheelDiameterMm / s_.countsPerWheelRev : 0;
    const float movedL = first_ ? 0 : moved(in.leftCount, leftCount_) * mmPerCount;
    const float movedR = first_ ? 0 : moved(in.rightCount, rightCount_) * mmPerCount;
    first_ = false;
    last_ = now_;
    leftCount_ = in.leftCount;
    rightCount_ = in.rightCount;
    if (s_.valid()) yawDeg_ += (movedR - movedL) / s_.trackWidthMm * 57.2958f;  // + = left
    nearest_ = in.depth.nearest();
    const bool pressed = button_.pressed(in.startDown, now_);
    const Fault problem = check(in, gap);

    // ATLAS-F1: the edge check comes first, whatever the state.
    if (in.edgeLeft || in.edgeRight) {
      if (state_ != State::Edge) go(State::Edge, in.depth);
    } else if (running()) {
      if (problem != Fault::None) fail(problem);
      else if (pressed) go(State::Wait, in.depth);
      else explore(in.depth);
    } else if (pressed) {  // ATLAS-F7: the only way out of a stopped state
      if (problem != Fault::None) fail(problem);
      else go(State::Glance, in.depth);
    }

    float wantL = 0, wantR = 0;
    if (state_ == State::Turn || state_ == State::Center) {
      wantR = (state_ == State::Turn ? kTurnMmS : -kTurnMmS) * side_;
      wantL = -wantR;
    } else if (state_ == State::Drive) {
      const float v = std::min(s_.cruiseMmS, std::max(80.0f, (nearest_ - 250) * 0.5f));
      const float trim = std::clamp(yawDeg_ * 2, -20.0f, 20.0f);  // hold the heading
      wantL = v + trim;
      wantR = v - trim;
    }
    Output out;
    out.left = left_.step(wantL, movedL, dt);
    out.right = right_.step(wantR, movedR, dt);
    out.enable = running() || (braking_ && since(now_, stoppedAt_) < kBrakeMs);
    if (!out.enable) braking_ = false;
    return out;
  }

  State state() const { return state_; }
  Fault fault() const { return fault_; }
  bool running() const { return isRunning(state_); }

  // Side-Eye: looks where it will turn, and the pupil shrinks as things get close.
  Eye eye() const {
    Eye e{0, 10, 0.1f};
    if (state_ == State::Glance || state_ == State::Turn) e.gaze = side_;
    if (running()) e.pupil = std::clamp(5 + (nearest_ - 200) * 11 / 1300, 5, 16);
    if (state_ == State::Wait) e.lid = 0.6f;
    if (state_ == State::Edge) e = {0, 4, 0};
    if (state_ == State::Fault) e.lid = 0.4f;
    return e;
  }

  const char* label() const {
    switch (state_) {
      case State::Wait: return "PRESS START";
      case State::Glance: return "HMM...";
      case State::Turn: case State::Center: return "THIS WAY";
      case State::Drive: return "EXPLORING";
      case State::Edge: return "EDGE! MOVE ME BACK";
      case State::Fault: break;
    }
    switch (fault_) {
      case Fault::Setup: return "CHECK SETUP";
      case Fault::Depth: return "CAN'T SEE";
      case Fault::Stall: return "WHEEL STUCK";
      case Fault::Late: return "CONTROL LATE";
      case Fault::NoPath: return "NO WAY OUT";
      case Fault::None: break;
    }
    return "";
  }

 private:
  static bool isRunning(State s) {
    return s == State::Glance || s == State::Turn || s == State::Center || s == State::Drive;
  }
  static float moved(int32_t now, int32_t before) {
    return static_cast<float>(
        static_cast<int32_t>(static_cast<uint32_t>(now) - static_cast<uint32_t>(before)));
  }

  Fault check(const Inputs& in, uint32_t gap) const {
    if (!in.hardwareReady || !s_.valid()) return Fault::Setup;
    if (gap > kLateMs) return Fault::Late;
    if (left_.stalled() || right_.stalled()) return Fault::Stall;
    if (since(now_, in.depthAtMs) > kDepthStaleMs) return Fault::Depth;
    return Fault::None;
  }

  void fail(Fault f) {
    fault_ = f;
    go(State::Fault, {});
  }

  void go(State next, const Sectors& depth) {
    if (isRunning(state_) && !isRunning(next)) { stoppedAt_ = now_; braking_ = true; }
    if (next != State::Fault) fault_ = Fault::None;
    if (next == State::Glance) side_ = depth.left >= depth.right ? 1 : -1;  // ATLAS-F6
    state_ = next;
    enteredAt_ = now_;
    yawDeg_ = clearFrom_ = 0;
  }

  void explore(const Sectors& depth) {
    const float turned = yawDeg_ * side_;
    switch (state_) {
      case State::Glance:
        if (since(now_, enteredAt_) >= kGlanceMs) go(State::Turn, depth);
        break;
      case State::Turn:  // scan past the gap so nothing hides just outside the view
        if (nearest_ < kClearMm) clearFrom_ = turned;
        if (turned - clearFrom_ >= kScanDeg) go(State::Center, depth);
        else if (turned >= kGiveUpDeg) fail(Fault::NoPath);
        break;
      case State::Center:
        if (turned <= -kScanDeg / 2)
          go(nearest_ >= kTurnAtMm ? State::Drive : State::Glance, depth);
        break;
      case State::Drive:
        if (nearest_ < kTurnAtMm) go(State::Glance, depth);
        break;
      default: break;
    }
  }

  Settings s_;
  State state_ = State::Wait;  // also after any reset, including a watchdog reset
  Fault fault_ = Fault::None;
  Button button_;
  Wheel left_, right_;
  bool first_ = true, braking_ = false;
  uint32_t now_ = 0, last_ = 0, enteredAt_ = 0, stoppedAt_ = 0;
  int32_t leftCount_ = 0, rightCount_ = 0;
  float yawDeg_ = 0, clearFrom_ = 0, side_ = 1;
  int nearest_ = 0;
};

}  // namespace rover
