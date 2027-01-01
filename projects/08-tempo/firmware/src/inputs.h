#pragma once
// Turns raw pins, touch bytes and link flags into events. No hardware here.
#include <cstdint>
#include <cstdlib>

// The ring is a two-way switch, not a quadrature encoder: each click is a pulse on
// one of two contacts. Call sample() every 1 ms, from a timer, so drawing can't lose clicks.
class Knob {
 public:
  // true = pin reads high (idle). Returns +1 clockwise, -1 anticlockwise, or 0.
  int sample(bool cw_high, bool ccw_high) { return cw_.click(cw_high) - ccw_.click(ccw_high); }

 private:
  struct Contact {
    static constexpr uint8_t kSettle = 2;  // equal samples needed to believe a level
    bool last = false, armed = false;      // not armed until seen idle: a stuck pin never counts
    uint8_t same = 0;
    int click(bool high) {
      if (high != last) same = 0;
      last = high;
      if (same < kSettle) same++;
      if (same < kSettle) return 0;
      const bool clicked = armed && !high;
      armed = high;
      return clicked;
    }
  };
  Contact cw_, ccw_;
};

constexpr int kScreen = 360;
enum class Read { Failed, Up, Down };
enum class Gesture { None, Tap, SwipeLeft, SwipeRight };

// Five bytes from CST816 register 0x02: finger count, X high, X low, Y high, Y low.
inline Read decodeTouch(const uint8_t b[5], int& x, int& y) {
  if (b[0] == 0) return Read::Up;
  if (b[0] != 1) return Read::Failed;  // an idle bus reads 0xFF
  const int nx = (b[1] & 0x0F) << 8 | b[2], ny = (b[3] & 0x0F) << 8 | b[4];
  if (nx >= kScreen || ny >= kScreen) return Read::Failed;
  x = nx;
  y = ny;
  return Read::Down;
}

// Call every 10 ms. A gesture is reported when the finger lifts.
class Touch {
 public:
  Gesture update(Read read, int x, int y, uint32_t now) {
    if (read == Read::Failed) {
      if (down_ && ++failed_ >= 5) down_ = false;  // lost the chip: forget it, don't guess a tap
      return Gesture::None;
    }
    failed_ = 0;
    if (read == Read::Down) {
      if (!down_) {
        down_ = true;
        x0_ = x;
        y0_ = y;
        start_ = now;
      }
      x_ = x;
      y_ = y;
      return Gesture::None;
    }
    if (!down_) return Gesture::None;
    down_ = false;
    const int dx = x_ - x0_, dy = y_ - y0_;
    const uint32_t held = now - start_;
    if (std::abs(dx) <= 20 && std::abs(dy) <= 20 && held <= 500) return Gesture::Tap;
    if (std::abs(dx) >= 80 && std::abs(dx) > 2 * std::abs(dy) && held <= 800)
      return dx < 0 ? Gesture::SwipeLeft : Gesture::SwipeRight;
    return Gesture::None;
  }
  int x() const { return x0_; }
  int y() const { return y0_; }

 private:
  bool down_ = false;
  int failed_ = 0, x0_ = 0, y0_ = 0, x_ = 0, y_ = 0;
  uint32_t start_ = 0;
};

// Keeps the dial findable so a waking computer can reconnect. It never gives up.
enum class LinkStep { None, Advertise, Drop };
class Reconnect {
 public:
  LinkStep tick(uint32_t now, bool connected, bool secure, bool advertising) {
    if (connected != was_connected_) {
      was_connected_ = connected;
      since_ = now;
      tried_ = false;
    }
    if (connected) {
      // A stranger that connects but never pairs must not block the owner's computer.
      if (secure || now - since_ < 60000) return LinkStep::None;
      since_ = now;
      return LinkStep::Drop;
    }
    if (advertising || (tried_ && now - last_try_ < 500)) return LinkStep::None;
    tried_ = true;
    last_try_ = now;
    return LinkStep::Advertise;
  }

 private:
  bool was_connected_ = false, tried_ = false;
  uint32_t since_ = 0, last_try_ = 0;
};
