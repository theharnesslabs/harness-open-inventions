#pragma once
// The messages between the dial and a companion app, and the app's side of them.
// A desktop app can include this file, or copy the four-byte format.
//   dial -> app (notify): version, sequence, action, value (signed)
//   app -> dial (write):  version, sequence, result, level (0-100, or 255 = unknown)
// The app writes a Hello at least every 2 s. AI keys stay in the app, never on the dial.
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>

constexpr char kAppService[] = "6f1d0001-5b0c-4c4e-9d1e-0b17d1a10001";
constexpr char kAppActions[] = "6f1d0002-5b0c-4c4e-9d1e-0b17d1a10001";  // notify
constexpr char kAppReplies[] = "6f1d0003-5b0c-4c4e-9d1e-0b17d1a10001";  // write

constexpr uint8_t kProtocol = 1;
constexpr int kMaxTurn = 20;  // most clicks in one message
constexpr uint8_t kLevelUnknown = 255;

enum class Action : uint8_t {
  None, LightLevel, LightToggle, LightNextScene, LightPreviousScene,
  AiScroll, AiOpen, AiAccept, AiReject, Count
};
enum class Result : uint8_t { Hello, Done, Failed, Count };
using Packet = std::array<uint8_t, 4>;

inline bool isTurn(Action a) { return a == Action::LightLevel || a == Action::AiScroll; }

class CompanionApp {
 public:
  using Perform = std::function<bool(Action, int)>;  // returns false if it could not be done
  explicit CompanionApp(Perform perform) : perform_(std::move(perform)) {}

  uint8_t level = kLevelUnknown;  // shown on the dial; the app keeps it current

  Packet hello() const { return {kProtocol, 0, uint8_t(Result::Hello), level}; }

  // Handles one notification. Returns false, and does nothing, if it is malformed.
  bool onNotify(const uint8_t* data, size_t length, Packet& reply) {
    if (length != 4 || data[0] != kProtocol) return false;
    if (data[2] == 0 || data[2] >= uint8_t(Action::Count)) return false;
    const Action action = Action(data[2]);
    const int value = int8_t(data[3]);
    if (isTurn(action) ? (value == 0 || value > kMaxTurn || value < -kMaxTurn) : value != 0)
      return false;
    const bool done = perform_(action, value);
    reply = {kProtocol, data[1], uint8_t(done ? Result::Done : Result::Failed), level};
    return true;
  }

 private:
  Perform perform_;
};
