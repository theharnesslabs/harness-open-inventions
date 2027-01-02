// Everything Pocket Pet decides. No hardware and no Arduino here, so test/test_logic.cpp can run it.
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace pet {

// ---- Settings worth tuning ----
constexpr uint32_t SAMPLE_RATE = 16000;    // 16-bit mono, both directions
constexpr uint32_t PAW_PRESS_MS = 30;      // a press must be this steady; a release counts at once
constexpr uint32_t MIN_RECORD_MS = 300;    // shorter squeezes are thrown away
constexpr uint32_t MAX_RECORD_MS = 15000;  // a paw squeezed in a pocket stops here and is thrown away
constexpr uint32_t THINK_MS = 20000;       // give up on the server
constexpr uint32_t HAPPY_MS = 2000;
constexpr uint32_t LINK_GRACE_MS = 500;    // the radio needs 3 s or more to notice a loss, so keep this short
constexpr float STILL_G = 0.08f, LIFT_G = 0.15f;
constexpr uint32_t STILL_MS = 1000, LIFT_MS = 120;
constexpr float SHAKE_G = 0.8f, SHAKE_REARM_G = 0.4f;
constexpr int SHAKE_PEAKS = 4;
constexpr uint32_t SHAKE_WINDOW_MS = 800;
constexpr int SCREEN_W = 368, SCREEN_H = 448;

// ---- Face state machine ----
enum class Face : uint8_t { Idle, Listening, Thinking, Happy, Offline };
enum class Event : uint8_t {
  PawHeld, PawReleased, RecordingDropped, ReplyReady, ReplyFailed,
  Petted, Shaken, PickedUp, WifiLost, WifiBack, MoodOver
};

inline bool isReaction(Event e) {
  return e == Event::Petted || e == Event::Shaken || e == Event::PickedUp;
}

inline Face nextFace(Face f, Event e) {
  if (e == Event::WifiLost) return Face::Offline;
  switch (f) {
    case Face::Idle:
      if (e == Event::PawHeld) return Face::Listening;
      return isReaction(e) ? Face::Happy : f;
    case Face::Listening:
      if (e == Event::PawReleased) return Face::Thinking;
      return e == Event::RecordingDropped ? Face::Idle : f;
    case Face::Thinking:
      if (e == Event::ReplyReady) return Face::Happy;
      return e == Event::ReplyFailed ? Face::Idle : f;
    case Face::Happy:
      if (e == Event::PawHeld) return Face::Listening;
      return e == Event::MoodOver ? Face::Idle : f;
    case Face::Offline:
      if (e == Event::WifiBack) return Face::Idle;
      return isReaction(e) ? Face::Happy : f;
  }
  return f;
}

// ---- Inputs ----
class Paw {
 public:
  // True while held. Ignores a paw already down at power-on until it is let go once.
  bool update(bool down, uint32_t now) {
    if (!down) {
      armed_ = true;
      timing_ = false;
      return held_ = false;
    }
    if (!armed_) return false;
    if (!timing_) {
      timing_ = true;
      since_ = now;
    }
    if (now - since_ >= PAW_PRESS_MS) held_ = true;
    return held_;
  }

 private:
  bool armed_ = false, timing_ = false, held_ = false;
  uint32_t since_ = 0;
};

class Link {
 public:
  // True once Wi-Fi has been down for longer than a blip.
  bool update(bool up, uint32_t now) {
    if (up) return down_ = false;
    if (!down_) {
      down_ = true;
      since_ = now;
    }
    return now - since_ >= LINK_GRACE_MS;
  }

 private:
  bool down_ = false;
  uint32_t since_ = 0;
};

enum class Move : uint8_t { None, Shake, PickUp };

class Motion {
 public:
  // x, y, z in g. ok is false when the sensor could not be read.
  Move update(bool ok, float x, float y, float z, uint32_t now) {
    if (!ok) {
      *this = Motion();
      return Move::None;
    }
    if (shaken(std::fabs(std::sqrt(x * x + y * y + z * z) - 1.0f), now)) return Move::Shake;
    return lifted(x, y, z, now) ? Move::PickUp : Move::None;
  }

 private:
  bool shaken(float force, uint32_t now) {
    if (force < SHAKE_REARM_G) low_ = true;
    if (!low_ || force < SHAKE_G) return false;
    low_ = false;
    if (peaks_ == 0 || now - firstPeak_ > SHAKE_WINDOW_MS) {
      peaks_ = 0;
      firstPeak_ = now;
    }
    if (++peaks_ < SHAKE_PEAKS) return false;
    peaks_ = 0;
    return true;
  }

  // Lying still for a while, then a change that lasts longer than a bump.
  bool lifted(float x, float y, float z, uint32_t now) {
    const float dx = x - x_, dy = y - y_, dz = z - z_;
    const float moved = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (!resting_) {
      if (!seen_ || moved > STILL_G) rest(x, y, z, now);
      else if (now - stillSince_ >= STILL_MS) resting_ = true;
      return false;
    }
    if (moved < LIFT_G) {
      lifting_ = false;
      return false;
    }
    if (!lifting_) {
      lifting_ = true;
      liftSince_ = now;
    }
    if (now - liftSince_ < LIFT_MS) return false;
    rest(x, y, z, now);
    return true;
  }

  void rest(float x, float y, float z, uint32_t now) {
    x_ = x; y_ = y; z_ = z;
    stillSince_ = now;
    seen_ = true;
    resting_ = lifting_ = false;
  }

  bool low_ = true, seen_ = false, resting_ = false, lifting_ = false;
  int peaks_ = 0;
  float x_ = 0, y_ = 0, z_ = 0;
  uint32_t firstPeak_ = 0, stillSince_ = 0, liftSince_ = 0;
};

// Five bytes from touch register 0x02: count, x high, x low, y high, y low. Same layout on both chips.
inline bool touched(const uint8_t r[5]) {
  const int count = r[0] & 0x0F;
  const int x = (r[1] & 0x0F) << 8 | r[2], y = (r[3] & 0x0F) << 8 | r[4];
  return count >= 1 && count <= 2 && x < SCREEN_W && y < SCREEN_H;
}

inline float accelG(const uint8_t r[2]) {  // little endian, +-8 g range
  return static_cast<int16_t>(r[0] | r[1] << 8) / 4096.0f;
}

// ---- Audio ----
constexpr size_t WAV_HEADER = 44;

struct Pcm {
  const uint8_t* data = nullptr;
  uint32_t samples = 0;
};

inline uint32_t readLe(const uint8_t* p, int bytes) {
  uint32_t v = 0;
  for (int i = 0; i < bytes; i++) v |= static_cast<uint32_t>(p[i]) << (8 * i);
  return v;
}

inline void writeLe(uint8_t* p, uint32_t v, int bytes) {
  for (int i = 0; i < bytes; i++) p[i] = static_cast<uint8_t>(v >> (8 * i));
}

// Accepts only complete 16 kHz, 16-bit, mono PCM. Anything else would play as noise.
inline bool parseWav(const uint8_t* d, size_t n, Pcm& out) {
  if (n < 12 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return false;
  bool format = false;
  for (size_t p = 12; p + 8 <= n;) {
    const uint8_t* body = d + p + 8;
    const uint32_t len = readLe(d + p + 4, 4);
    if (len > n - p - 8) return false;
    if (!memcmp(d + p, "fmt ", 4)) {
      format = len >= 16 && readLe(body, 2) == 1 && readLe(body + 2, 2) == 1 &&
               readLe(body + 4, 4) == SAMPLE_RATE && readLe(body + 14, 2) == 16;
      if (!format) return false;
    } else if (!memcmp(d + p, "data", 4)) {
      if (!format || len == 0 || len % 2) return false;
      out.data = body;
      out.samples = len / 2;
      return true;
    }
    p += 8 + static_cast<size_t>(len) + (len & 1);
  }
  return false;
}

// Holds one recording in RAM, with room for its WAV header. Nothing is ever written to storage.
class Recorder {
 public:
  void use(uint8_t* buf, size_t size) { buf_ = buf; size_ = size; used_ = WAV_HEADER; }
  void add(const int16_t* s, size_t count, bool pawDown) {
    if (!pawDown || !buf_) return;
    const size_t room = (size_ - used_) / 2;
    if (count > room) count = room;
    memcpy(buf_ + used_, s, count * 2);
    used_ += count * 2;
  }
  size_t samples() const { return (used_ - WAV_HEADER) / 2; }
  size_t finish() {  // returns the WAV length
    const uint32_t len = static_cast<uint32_t>(used_ - WAV_HEADER);
    memcpy(buf_, "RIFF", 4);
    writeLe(buf_ + 4, 36 + len, 4);
    memcpy(buf_ + 8, "WAVEfmt ", 8);
    writeLe(buf_ + 16, 16, 4);
    writeLe(buf_ + 20, 1, 2);
    writeLe(buf_ + 22, 1, 2);
    writeLe(buf_ + 24, SAMPLE_RATE, 4);
    writeLe(buf_ + 28, SAMPLE_RATE * 2, 4);
    writeLe(buf_ + 32, 2, 2);
    writeLe(buf_ + 34, 16, 2);
    memcpy(buf_ + 36, "data", 4);
    writeLe(buf_ + 40, len, 4);
    return used_;
  }
  void wipe() {
    if (buf_) memset(buf_, 0, used_);
    used_ = WAV_HEADER;
  }

 private:
  uint8_t* buf_ = nullptr;
  size_t size_ = WAV_HEADER, used_ = WAV_HEADER;
};

// ---- Server ----
struct Server {
  virtual ~Server() = default;
  // Returns the HTTP status, or 0 or less when there was no complete answer.
  virtual int post(const uint8_t* wav, size_t len, uint8_t* reply, size_t cap, size_t& got) = 0;
};

enum class Answer : uint8_t { Ok, Unreachable, Refused, BadAudio };

inline Answer ask(Server& s, const uint8_t* wav, size_t len, uint8_t* reply, size_t cap, Pcm& out) {
  size_t got = 0;
  out = Pcm();
  const int status = s.post(wav, len, reply, cap, got);
  if (status <= 0) return Answer::Unreachable;
  if (status != 200) return Answer::Refused;
  return got <= cap && parseWav(reply, got, out) ? Answer::Ok : Answer::BadAudio;
}

inline bool isHttps(const char* url) { return !strncmp(url, "https://", 8) && url[8]; }

// https needs a certificate, because without one the server's identity is not checked.
inline bool urlAllowed(const char* url, bool haveCert) {
  return isHttps(url) ? haveCert : !strncmp(url, "http://", 7) && url[7];
}

// ---- The pet ----
struct Inputs {
  bool paw = false, touch = false;
  bool imuOk = false;
  float x = 0, y = 0, z = 0;
  bool wifi = false;
  bool netBusy = false;  // the last upload has not returned yet
};

enum class Action : uint8_t { None, StartRecording, Send, Drop };

class Pet {
 public:
  void setup(bool useNet, bool canTalk) { useNet_ = useNet; canTalk_ = canTalk; }

  Action tick(const Inputs& in, uint32_t now) {
    Action act = Action::None;

    const bool offline = useNet_ && link_.update(in.wifi, now);
    if (offline && !offline_) {
      if (recording()) act = Action::Drop;
      fire(Event::WifiLost, now, "offline");
    } else if (!offline && offline_) {
      fire(Event::WifiBack, now, "");
    }
    offline_ = offline;

    const bool held = paw_.update(in.paw, now);
    const uint32_t age = now - since_;
    if (recording()) {
      if (age >= MAX_RECORD_MS || (!held && age < MIN_RECORD_MS)) {
        act = Action::Drop;
        fire(Event::RecordingDropped, now, held ? "too long" : "hold my paw");
      } else if (!held) {
        act = Action::Send;
        fire(Event::PawReleased, now, "thinking");
      }
    } else if (held && !wasHeld_ && !offline) {
      const bool free = face_ == Face::Idle || face_ == Face::Happy;
      if (free && useNet_ && canTalk_ && in.wifi && !in.netBusy) {
        act = Action::StartRecording;
        fire(Event::PawHeld, now, "let go to send");
      } else {
        fire(Event::Petted, now, "purr");  // just holding hands
      }
    }
    wasHeld_ = held;

    if (in.touch && !wasTouched_) fire(Event::Petted, now, "purr");
    wasTouched_ = in.touch;
    const Move move = motion_.update(in.imuOk, in.x, in.y, in.z, now);
    if (move == Move::Shake) fire(Event::Shaken, now, "whoa!");
    if (move == Move::PickUp) fire(Event::PickedUp, now, "hello!");

    if (face_ == Face::Thinking && now - since_ >= THINK_MS) fire(Event::ReplyFailed, now, "no answer");
    if (face_ == Face::Happy && now - since_ >= moodMs_) fire(Event::MoodOver, now, "");
    if (offline_ && face_ == Face::Idle) fire(Event::WifiLost, now, "offline");
    return act;
  }

  // Call when the server is done. True means play it; false means wipe it.
  bool answer(Answer a, uint32_t samples, uint32_t now) {
    if (face_ != Face::Thinking) return false;  // too late, or Wi-Fi was lost
    if (a != Answer::Ok) {
      fire(Event::ReplyFailed, now, "no answer");
      return false;
    }
    fire(Event::ReplyReady, now, "");
    speaking_ = true;
    moodMs_ = samples / (SAMPLE_RATE / 1000) + 300;
    return true;
  }

  Face face() const { return face_; }
  bool recording() const { return face_ == Face::Listening; }
  bool speaking() const { return speaking_; }
  bool offline() const { return offline_; }
  const char* caption() const { return caption_; }
  int wobble(uint32_t now) const {  // squares to shift the face while dizzy
    if (face_ != Face::Happy || last_ != Event::Shaken) return 0;
    return (now - since_) / 150 % 2 ? 1 : -1;
  }

 private:
  void fire(Event e, uint32_t now, const char* caption) {
    const Face next = nextFace(face_, e);
    const bool again = face_ == Face::Happy && isReaction(e) && !speaking_;
    if (next == face_ && !again) return;
    face_ = next;
    last_ = e;
    since_ = now;
    caption_ = caption;
    speaking_ = false;
    moodMs_ = HAPPY_MS;
  }

  Face face_ = Face::Idle;
  Event last_ = Event::MoodOver;
  bool useNet_ = false, canTalk_ = false;
  bool offline_ = false, speaking_ = false, wasHeld_ = false, wasTouched_ = false;
  uint32_t since_ = 0, moodMs_ = HAPPY_MS;
  const char* caption_ = "";
  Paw paw_;
  Link link_;
  Motion motion_;
};

}  // namespace pet
