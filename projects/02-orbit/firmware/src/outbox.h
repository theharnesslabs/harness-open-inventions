#pragma once
// Everything the dial sends passes through here. Nothing waits for a lost link:
// what you did while offline is dropped, so the volume never jumps on reconnect.
#include <algorithm>
#include "companion.h"

// Bluetooth, as the logic sees it. Tests use a fake one.
struct Link {
  virtual ~Link() = default;
  virtual bool ready() const = 0;  // connected and encrypted
  virtual bool sendKey(uint16_t usage) = 0;  // 0 = released
  virtual bool sendApp(const Packet& packet) = 0;
};

// HID consumer page usages.
constexpr uint16_t kKeyNext = 0xB5, kKeyPrevious = 0xB6, kKeyPlayPause = 0xCD;
constexpr uint16_t kKeyVolumeUp = 0xE9, kKeyVolumeDown = 0xEA;

enum class AppState { Absent, Ready, Failed, NoAnswer };

class Outbox {
 public:
  explicit Outbox(Link& link) : link_(link) {}

  bool volume(int clicks) {
    if (!link_.ready()) return false;
    volume_ = limit(volume_ + clicks);
    return true;
  }
  bool key(uint16_t usage) {
    if (!link_.ready() || key_) return false;
    key_ = usage;
    return true;
  }
  bool app(Action action, int clicks = 0) {
    if (!link_.ready() || state_ == AppState::Absent) return false;
    if (!isTurn(action)) {
      if (tap_ != Action::None) return false;
      tap_ = action;
      return true;
    }
    if (turn_ != action) turned_ = 0;
    turn_ = action;
    turned_ = limit(turned_ + clicks);
    return true;
  }

  void tick(uint32_t now) {
    if (!link_.ready()) {  // the computer releases keys itself when the link drops
      down_ = failing_ = false;
      volume_ = 0;
      key_ = 0;
      forgetApp();
      return;
    }
    if (now - key_at_ >= 8) tickKeys(now);
    if (state_ == AppState::Absent) return;
    if (now - heard_at_ >= 6000) return forgetApp();
    if (waiting_ && now - waiting_since_ >= 1000) {
      waiting_ = false;
      state_ = AppState::NoAnswer;
    }
    if (now - app_at_ >= 50) tickApp(now);
  }

  void heard(const uint8_t* data, size_t length, uint32_t now) {
    if (!link_.ready() || length != 4 || data[0] != kProtocol) return;
    if (data[2] >= uint8_t(Result::Count) || (data[3] > 100 && data[3] != kLevelUnknown)) return;
    heard_at_ = now;
    level_ = data[3];
    if (state_ == AppState::Absent) state_ = AppState::Ready;
    if (Result(data[2]) == Result::Hello || !waiting_) return;
    waiting_since_ = now;  // an answer to an earlier message still shows progress
    if (data[1] != sequence_) return;
    waiting_ = false;
    state_ = Result(data[2]) == Result::Done ? AppState::Ready : AppState::Failed;
  }

  AppState appState() const { return state_; }
  int level() const { return level_; }

 private:
  static int limit(int v) { return std::max(-kMaxTurn, std::min(kMaxTurn, v)); }

  void tickKeys(uint32_t now) {
    if (down_) {  // always release, and keep trying until it is sent
      if (link_.sendKey(0)) {
        down_ = false;
        key_at_ = now;
      }
      return;
    }
    const uint16_t usage =
        key_ ? key_ : volume_ > 0 ? kKeyVolumeUp : volume_ < 0 ? kKeyVolumeDown : uint16_t(0);
    if (!usage) return;
    if (link_.sendKey(usage)) {
      down_ = true;
      failing_ = false;
      key_at_ = now;
      if (key_) key_ = 0;
      else volume_ -= volume_ > 0 ? 1 : -1;
    } else if (!failing_) {
      failing_ = true;
      failing_since_ = now;
    } else if (now - failing_since_ >= 500) {  // too old to be what the user wants now
      failing_ = false;
      key_ = 0;
      volume_ = 0;
    }
  }

  void tickApp(uint32_t now) {
    Action action = Action::None;
    int value = 0;
    if (turned_) {
      action = turn_;
      value = turned_;
      turned_ = 0;
    } else if (tap_ != Action::None) {
      action = tap_;
      tap_ = Action::None;
    } else {
      return;
    }
    sequence_++;
    app_at_ = now;
    if (!waiting_) waiting_since_ = now;
    waiting_ = true;  // a failed send shows as "No answer"; it is not repeated
    link_.sendApp({kProtocol, sequence_, uint8_t(action), uint8_t(int8_t(value))});
  }

  void forgetApp() {
    state_ = AppState::Absent;
    waiting_ = false;
    tap_ = turn_ = Action::None;
    turned_ = 0;
    level_ = kLevelUnknown;
  }

  Link& link_;
  int volume_ = 0, turned_ = 0, level_ = kLevelUnknown;
  uint16_t key_ = 0;
  Action tap_ = Action::None, turn_ = Action::None;
  AppState state_ = AppState::Absent;
  bool down_ = false, failing_ = false, waiting_ = false;
  uint8_t sequence_ = 0;
  uint32_t key_at_ = 0, failing_since_ = 0, app_at_ = 0, waiting_since_ = 0, heard_at_ = 0;
};
