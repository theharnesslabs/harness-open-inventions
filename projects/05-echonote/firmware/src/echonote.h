// EchoNote logic. No hardware here, so every rule can be tested on a computer.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace echonote {

// ---------- Note files ----------
// Plain note (.wav):  44-byte WAV header, then sound.
// Sealed note (.enw): 16-byte seal, then the same WAV bytes encrypted with AES-CTR.

constexpr uint32_t SAMPLE_RATE = 16000;
constexpr uint32_t BYTES_PER_SECOND = SAMPLE_RATE * 2;  // 16-bit mono
constexpr uint32_t WAV_HEADER = 44;
constexpr uint32_t SEAL_BYTES = 16;
constexpr uint32_t MIN_NOTE_BYTES = BYTES_PER_SECOND * 3 / 10;  // shorter is a pocket bump

inline void putLittle(uint8_t* p, uint32_t value, int bytes) {
  for (int i = 0; i < bytes; i++) p[i] = uint8_t(value >> (8 * i));
}

inline void makeWavHeader(uint8_t* h, uint32_t audioBytes) {
  memcpy(h, "RIFF", 4);
  putLittle(h + 4, WAV_HEADER - 8 + audioBytes, 4);
  memcpy(h + 8, "WAVEfmt ", 8);
  putLittle(h + 16, 16, 4);
  putLittle(h + 20, 1, 2);  // PCM
  putLittle(h + 22, 1, 2);  // mono
  putLittle(h + 24, SAMPLE_RATE, 4);
  putLittle(h + 28, BYTES_PER_SECOND, 4);
  putLittle(h + 32, 2, 2);
  putLittle(h + 34, 16, 2);
  memcpy(h + 36, "data", 4);
  putLittle(h + 40, audioBytes, 4);
}

// The seal is public: a marker and a number that must never repeat under one key.
inline void makeSeal(uint8_t* seal, uint64_t noteNumber) {
  memcpy(seal, "ECHONOT1", 8);
  for (int i = 0; i < 8; i++) seal[8 + i] = uint8_t(noteNumber >> (8 * i));
}
inline bool sealOk(const uint8_t* seal) { return memcmp(seal, "ECHONOT1", 8) == 0; }

// AES-CTR counter: note number, then block number, so no two blocks share one.
inline void counterBlock(const uint8_t* seal, uint64_t block, uint8_t* out) {
  memcpy(out, seal + 8, 8);
  for (int i = 0; i < 8; i++) out[15 - i] = uint8_t(block >> (8 * i));
}

struct NoteFile {
  virtual ~NoteFile() = default;
  virtual bool writeAt(uint32_t pos, const uint8_t* data, size_t n) = 0;
  virtual bool flush() = 0;  // true once the bytes would survive a power cut
  virtual uint32_t size() = 0;
};

struct Cipher {
  virtual ~Cipher() = default;
  virtual void seal(uint8_t* out) = 0;
  virtual void apply(uint32_t wavPos, uint8_t* data, size_t n) = 0;  // locks and unlocks
};

// Rewriting a sealed header reuses its keystream. Only the sizes change, and the
// file length already shows those.
inline bool writeHeader(NoteFile& f, Cipher* c, uint32_t audioBytes) {
  uint8_t h[WAV_HEADER];
  makeWavHeader(h, audioBytes);
  if (c) c->apply(0, h, sizeof h);
  return f.writeAt(c ? SEAL_BYTES : 0, h, sizeof h);
}

// Once a second: save the sound first, then the header. So the header never
// promises sound that isn't on the card.
class NoteWriter {
 public:
  NoteWriter(NoteFile& f, Cipher* c) : file_(f), cipher_(c) {}

  bool begin() {
    uint8_t seal[SEAL_BYTES];
    if (cipher_) {
      cipher_->seal(seal);
      if (!file_.writeAt(0, seal, sizeof seal)) return false;
    }
    return writeHeader(file_, cipher_, 0) && file_.flush();
  }

  bool append(const uint8_t* pcm, size_t n) {
    uint8_t part[512];
    while (n) {
      const size_t k = std::min(n, sizeof part);
      memcpy(part, pcm, k);
      if (cipher_) cipher_->apply(WAV_HEADER + audio_, part, k);
      if (!file_.writeAt((cipher_ ? SEAL_BYTES : 0) + WAV_HEADER + audio_, part, k)) return false;
      audio_ += k;
      pcm += k;
      n -= k;
    }
    return audio_ - saved_ < BYTES_PER_SECOND || checkpoint();
  }

  bool checkpoint() {
    if (!file_.flush() || !writeHeader(file_, cipher_, audio_) || !file_.flush()) return false;
    saved_ = audio_;
    return true;
  }

  uint32_t audioBytes() const { return audio_; }

 private:
  NoteFile& file_;
  Cipher* cipher_;
  uint32_t audio_ = 0, saved_ = 0;
};

// After a power cut, rebuild the header from the file length. Safe to repeat.
enum class Recovery { Repaired, Empty, Failed };
inline Recovery recover(NoteFile& f, Cipher* c) {
  const uint32_t start = WAV_HEADER + (c ? SEAL_BYTES : 0);
  if (f.size() < start + 2) return Recovery::Empty;
  const uint32_t audio = (f.size() - start) & ~1u;
  return writeHeader(f, c, audio) && f.flush() ? Recovery::Repaired : Recovery::Failed;
}

// ---------- Names and dates ----------

struct Clock { int year, month, day, hour, minute, second; };

inline bool clockOk(const Clock& c) {
  static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (c.year < 2024 || c.year > 2099 || c.month < 1 || c.month > 12) return false;
  const int last = days[c.month - 1] + (c.month == 2 && c.year % 4 == 0);
  return c.day >= 1 && c.day <= last && c.hour >= 0 && c.hour < 24 && c.minute >= 0 &&
         c.minute < 60 && c.second >= 0 && c.second < 60;
}

// USB serial command: T2027-01-01 09:30:00
inline bool parseClock(const char* text, Clock& c) {
  return sscanf(text, "T%d-%d-%d %d:%d:%d", &c.year, &c.month, &c.day, &c.hour, &c.minute,
                &c.second) == 6 && clockOk(c);
}

// PCF85063 time registers: second, minute, hour, day, weekday, month, year.
inline bool decodeRtc(const uint8_t* r, Clock& c) {
  if (r[0] & 0x80) return false;  // the chip lost power, so its time is wrong
  const uint8_t mask[] = {0x7F, 0x7F, 0x3F, 0x3F, 0x07, 0x1F, 0xFF};
  int v[7];
  for (int i = 0; i < 7; i++) {
    const int b = r[i] & mask[i];
    if ((b & 15) > 9 || (b >> 4) > 9) return false;
    v[i] = (b >> 4) * 10 + (b & 15);
  }
  c = Clock{2000 + v[6], v[5], v[3], v[2], v[1], v[0]};
  return clockOk(c);
}
inline void encodeRtc(const Clock& c, uint8_t* r) {
  const int v[] = {c.second, c.minute, c.hour, c.day, 0, c.month, c.year - 2000};
  for (int i = 0; i < 7; i++) r[i] = uint8_t((v[i] / 10) << 4 | v[i] % 10);
}

inline bool endsWith(const std::string& s, const std::string& end) {
  return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0;
}
inline bool isSealed(const std::string& name) { return endsWith(name, ".enw"); }
inline bool isNote(const std::string& name) { return isSealed(name) || endsWith(name, ".wav"); }

// Never reuses a taken name. Undated names sort before dated ones.
inline std::string freeName(const Clock* c, uint32_t number, bool sealed,
                            const std::function<bool(const std::string&)>& taken) {
  const std::string ext = sealed ? ".enw" : ".wav";
  char stem[80] = "0000-undated";
  if (c) {
    snprintf(stem, sizeof stem, "%04d-%02d-%02d_%02d-%02d-%02d", c->year, c->month, c->day,
             c->hour, c->minute, c->second);
    if (!taken(stem + ext)) return stem + ext;
  }
  for (;; number++) {
    char tail[16];
    snprintf(tail, sizeof tail, "_%05u", unsigned(number));
    if (!taken(std::string(stem) + tail + ext)) return std::string(stem) + tail + ext;
  }
}

inline std::string newest(const std::vector<std::string>& names) {
  return names.empty() ? "" : *std::max_element(names.begin(), names.end());
}

// ---------- What the screen says ----------

inline std::string whenText(const std::string& name) {
  if (name.empty()) return "No notes yet";
  if (name.size() < 19 || name.compare(0, 4, "0000") == 0) return "Date not set";
  return name.substr(0, 10) + " " + name.substr(11, 2) + ":" + name.substr(14, 2);
}
inline std::string lengthText(uint32_t fileBytes, bool sealed) {
  const uint32_t start = WAV_HEADER + (sealed ? SEAL_BYTES : 0);
  const unsigned s = fileBytes > start ? (fileBytes - start) / BYTES_PER_SECOND : 0;
  char text[24];
  snprintf(text, sizeof text, "%u:%02u", s / 60, s % 60);
  return text;
}
// A rough lithium curve. -1 means unknown: no divider set, or an impossible voltage.
inline int batteryPercent(uint32_t pinMv, uint32_t dividerX100) {
  static const int curve[][2] = {{3300, 0},  {3600, 10}, {3700, 25}, {3800, 50},
                                 {3900, 65}, {4000, 80}, {4200, 100}};
  const int mv = int(uint64_t(pinMv) * dividerX100 / 100);
  if (mv < 2500 || mv > 4400) return -1;
  if (mv <= curve[0][0]) return 0;
  for (int i = 1; i < 7; i++)
    if (mv <= curve[i][0])
      return curve[i - 1][1] + (mv - curve[i - 1][0]) * (curve[i][1] - curve[i - 1][1]) /
                                   (curve[i][0] - curve[i - 1][0]);
  return 100;
}

// ---------- Light and microphone ----------

struct CaptureHw {
  virtual ~CaptureHw() = default;
  virtual bool light(bool on) = 0;  // true if the light pin really changed
  virtual bool mic(bool on) = 0;    // true if the microphone really changed
};

// The only code that may touch either one. No light, no microphone.
class CaptureGate {
 public:
  explicit CaptureGate(CaptureHw& hw) : hw_(hw) {}
  bool start() {
    if (on_) return false;
    if (!hw_.light(true)) {
      hw_.light(false);
      return false;
    }
    on_ = true;
    if (hw_.mic(true)) return true;
    stop();
    return false;
  }
  bool stop() {
    if (!on_) return true;
    if (!hw_.mic(false)) return false;  // still listening, so the light stays on
    hw_.light(false);
    on_ = false;
    return true;
  }

 private:
  CaptureHw& hw_;
  bool on_ = false;
};

constexpr uint32_t DEBOUNCE_MS = 30;

inline uint32_t maxNoteMs(int minutes) { return uint32_t(std::max(1, std::min(minutes, 60))) * 60000; }

// Hold to record. Starts on the first contact; only the release is debounced.
class Recorder {
 public:
  enum class Event { None, Started, Stopped, Refused };
  Recorder(CaptureHw& hw, uint32_t maxMs) : gate_(hw), maxMs_(maxMs) {}

  Event tick(uint32_t now, bool down, bool canSave) {
    if (down) lastDown_ = now;
    const bool released = !down && now - lastDown_ >= DEBOUNCE_MS;
    if (state_ == State::Idle) {
      if (released) ready_ = true;  // a button stuck at start-up never records
      if (!down || !ready_) return Event::None;
      ready_ = false;
      if (!canSave) return Event::Refused;
      startedAt_ = now;
      failed_ = false;
      hasNote_ = gate_.start();
      state_ = hasNote_ ? State::Recording : State::Stopping;
      return hasNote_ ? Event::Started : Event::Refused;
    }
    if (state_ == State::Recording) {
      if (!released && !failed_ && now - startedAt_ < maxMs_) return Event::None;
      state_ = State::Stopping;
    }
    if (!gate_.stop()) return Event::None;  // try again next tick
    state_ = State::Idle;
    return hasNote_ ? Event::Stopped : Event::None;
  }

  void fail() { failed_ = true; }  // the card stopped accepting sound
  bool recording() const { return state_ == State::Recording; }
  bool idle() const { return state_ == State::Idle; }

 private:
  enum class State { Idle, Recording, Stopping };
  CaptureGate gate_;
  uint32_t maxMs_, lastDown_ = 0, startedAt_ = 0;
  State state_ = State::Idle;
  bool ready_ = false, failed_ = false, hasNote_ = false;
};

// ---------- Side buttons ----------

constexpr uint32_t HOLD_MS = 2000, CONFIRM_MS = 12000;
enum class Action { None, Sync, AskDelete, Delete, Cancel };

// Click: Sync. Hold: ask to delete. Hold again: delete. Click while asked: cancel.
class SideButton {
 public:
  Action tick(uint32_t now, bool down, bool recording) {
    if (recording) {  // recording cancels everything until the button is let go
      const bool asked = asked_;
      ready_ = down_ = asked_ = false;
      return asked ? Action::Cancel : Action::None;
    }
    if (!ready_) {
      ready_ = !down;
      return Action::None;
    }
    if (down && !down_) {
      down_ = true;
      held_ = false;
      since_ = now;
    } else if (down && !held_ && now - since_ >= HOLD_MS) {
      held_ = true;
      const bool confirmed = asked_ && since_ - askedAt_ <= CONFIRM_MS;
      asked_ = !confirmed;
      askedAt_ = now;
      return confirmed ? Action::Delete : Action::AskDelete;
    } else if (!down && down_) {
      down_ = false;
      const uint32_t length = now - since_;
      if (held_ || length < DEBOUNCE_MS || length >= HOLD_MS) return Action::None;
      if (!asked_) return Action::Sync;
      asked_ = false;
      return Action::Cancel;
    } else if (!down && asked_ && now - askedAt_ > CONFIRM_MS) {
      asked_ = false;
      return Action::Cancel;
    }
    return Action::None;
  }

 private:
  bool ready_ = false, down_ = false, held_ = false, asked_ = false;
  uint32_t since_ = 0, askedAt_ = 0;
};

// Power: true once after a 2-second hold. The press that turned it on doesn't count.
class HoldButton {
 public:
  bool tick(uint32_t now, bool down) {
    if (!down) {
      ready_ = true;
      since_ = now;
    }
    if (!ready_ || !down || now - since_ < HOLD_MS) return false;
    ready_ = false;
    return true;
  }

 private:
  bool ready_ = false;
  uint32_t since_ = 0;
};

// ---------- Delete and Sync ----------

// Note: the recording. Sent: the server has it. Gone: the server must still delete it.
enum class Kind { Note, Sent, Gone };
struct Shelf {
  virtual ~Shelf() = default;
  virtual bool has(Kind, const std::string& name) = 0;
  virtual bool mark(Kind, const std::string& name) = 0;
  virtual bool remove(Kind, const std::string& name) = 0;
  virtual std::vector<std::string> list(Kind) = 0;
};

// Write the server request first, so a power cut can't lose it.
inline bool deleteNote(Shelf& shelf, const std::string& name) {
  return !name.empty() && shelf.mark(Kind::Gone, name) && shelf.remove(Kind::Note, name);
}
// At start-up, finish any delete a power cut interrupted.
inline void finishDeletes(Shelf& shelf) {
  for (const auto& name : shelf.list(Kind::Gone))
    if (shelf.has(Kind::Note, name)) shelf.remove(Kind::Note, name);
}

inline bool syncConfigured(const std::string& ssid, const std::string& url, const std::string& ca) {
  const auto filled = [](const std::string& s) { return !s.empty() && s.compare(0, 5, "YOUR_") != 0; };
  return filled(ssid) && filled(ca) && url.compare(0, 8, "https://") == 0 && url.size() > 8;
}

// Every network call needs a SyncPermit, and only handleSync can make one.
struct Net;
struct SyncReport { bool ran = false, online = false; int sent = 0, deleted = 0, failed = 0; };
class SyncPermit {
  SyncPermit() {}
  friend SyncReport handleSync(Action, Shelf&, Net&, const std::function<bool()>&);
};

struct Net {  // put and del return an HTTP status, or below 0 for a lost connection
  virtual ~Net() = default;
  virtual bool connect(const SyncPermit&) = 0;
  virtual int put(const SyncPermit&, const std::string& name) = 0;
  virtual int del(const SyncPermit&, const std::string& name) = 0;
  virtual void off() = 0;
};

inline SyncReport handleSync(Action action, Shelf& shelf, Net& net, const std::function<bool()>& stop) {
  SyncReport r;
  if (action != Action::Sync) return r;
  const SyncPermit permit;
  r.ran = true;
  r.online = net.connect(permit);
  bool alive = r.online;
  if (alive) {
    for (const auto& name : shelf.list(Kind::Gone)) {
      if (!alive || stop()) break;
      const int code = net.del(permit, name);
      alive = code >= 0;
      const bool gone = (code >= 200 && code < 300) || code == 404 || code == 410;
      if (gone && !shelf.has(Kind::Note, name)) {
        shelf.remove(Kind::Sent, name);
        shelf.remove(Kind::Gone, name);
        r.deleted++;
      } else {
        r.failed++;
      }
    }
    for (const auto& name : shelf.list(Kind::Note)) {
      if (!alive || stop()) break;
      if (shelf.has(Kind::Sent, name) || shelf.has(Kind::Gone, name)) continue;
      const int code = net.put(permit, name);
      alive = code >= 0;
      if (code >= 200 && code < 300 && shelf.mark(Kind::Sent, name)) r.sent++;
      else r.failed++;
    }
  }
  net.off();
  return r;
}

}  // namespace echonote
