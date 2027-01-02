// Open Handheld engine: everything that can be decided without hardware.
// Buttons, picture, sound, saves, battery rules and the small game API.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace hh {

// ---- Controls: call scan() every SCAN_MS, take() once per frame ----
enum Btn : uint16_t {  // bit order matches BUTTON_PINS in board.h
  BTN_UP = 1, BTN_DOWN = 2, BTN_LEFT = 4, BTN_RIGHT = 8,
  BTN_A = 16, BTN_B = 32, BTN_X = 64, BTN_Y = 128,
  BTN_L = 256, BTN_R = 512, BTN_START = 1024, BTN_SELECT = 2048,
  MASK_0 = 4096, MASK_1 = 8192,  // hidden switches behind the faceplate
};
constexpr int INPUT_COUNT = 14;
constexpr uint32_t SCAN_MS = 5;    // 200 Hz
constexpr int DEBOUNCE_SCANS = 3;  // 15 ms of agreement

struct Input { uint16_t held = 0, pressed = 0; };

class Buttons {
 public:
  void scan(uint16_t raw) {
    for (int i = 0; i < INPUT_COUNT; i++) {
      uint16_t bit = 1u << i;
      if (((raw ^ held_) & bit) == 0) { count_[i] = 0; continue; }
      if (++count_[i] < DEBOUNCE_SCANS) continue;
      count_[i] = 0;
      held_ ^= bit;
      if (held_ & bit) pressed_ |= bit;  // kept until taken, so quick taps survive
    }
  }
  Input take() { Input in{held_, pressed_}; pressed_ = 0; return in; }

 private:
  uint16_t held_ = 0, pressed_ = 0;
  uint8_t count_[INPUT_COUNT] = {};
};

// Mask code: 0 = no mask (menu), 1 = runner, 2 = puzzle, 3 = maze.
inline uint8_t maskCode(uint16_t held) { return (held & MASK_0 ? 1 : 0) | (held & MASK_1 ? 2 : 0); }

// ---- Frame time ----
constexpr uint32_t FRAME_US = 33333;

struct Pacer {  // wrap-safe with micros()
  uint32_t next = 0, slot = 0, skipped = 0;
  void begin(uint32_t now) { next = now; }
  bool due(uint32_t now) {
    if ((int32_t)(now - next) < 0) return false;
    skipped = (now - next) / FRAME_US;
    slot = next + skipped * FRAME_US;
    next = slot + FRAME_US;
    return true;
  }
};

struct FrameMeter {
  uint32_t total = 0, late = 0, worstUs = 0;
  void reset() { *this = FrameMeter(); }
  void record(uint32_t us, uint32_t skipped = 0) {
    total += 1 + skipped;
    late += skipped + (us > FRAME_US ? 1 : 0);
    if (us > worstUs) worstUs = us;
  }
  uint32_t onTimePermille() const { return total ? (uint64_t)(total - late) * 1000 / total : 0; }
  bool pass() const { return total > 0 && (uint64_t)(total - late) * 100 >= (uint64_t)total * 99; }
};

// ---- Picture: games redraw everything, flush() sends only changed tiles ----
constexpr int W = 320, H = 240, TILE = 16, TX = W / TILE, TY = H / TILE;
enum Color : uint8_t { NIGHT, INK, AMBER, TEAL, SLATE, CORAL, DIM, COLOR_COUNT };
constexpr uint16_t PALETTE[COLOR_COUNT] = {0x0000, 0xFFFF, 0xFD20, 0x2D72, 0x4A8B, 0xFAEB, 0x18E4};

// Cost model. Estimates, not measurements: correct them from the device's serial report.
constexpr int SPI_MHZ = 40;
constexpr int32_t TILE_US = TILE * TILE * 16 / SPI_MHZ + 1;
constexpr int32_t RUN_US = 40;       // window setup for each strip of tiles
constexpr int32_t FLUSH_US = 24000;  // most sending allowed per frame; the rest waits

struct FlushStats { int32_t us = 0; int tiles = 0, runs = 0; uint32_t drawn = 0; bool pending = false; };
inline uint32_t modelFrameUs(const FlushStats& f) { return 2000 + f.drawn / 50 + f.us; }

inline uint16_t glyph(char c) {  // our own 3x5 font, one octal digit per row
  static const uint16_t digits[] = {075557, 026227, 071747, 071317, 055711, 074717, 074757, 071122, 075757, 075717};
  static const uint16_t letters[] = {025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227,
                                     011152, 055655, 044447, 057755, 065555, 025552, 065644, 025563, 065655,
                                     034216, 072222, 055557, 055552, 055775, 055255, 055222, 071247};
  if (c >= '0' && c <= '9') return digits[c - '0'];
  if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
  switch (c) {
    case '-': return 000700;
    case ':': return 002020;
    case '.': return 000002;
    case '%': return 051245;
    default: return 0;
  }
}

class Canvas {
 public:
  uint8_t px[H][W] = {};

  void clear(uint8_t c = NIGHT) { rect(0, 0, W, H, c); }
  void rect(int x, int y, int w, int h, uint8_t c) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > W) w = W - x;
    if (y + h > H) h = H - y;
    if (w <= 0 || h <= 0) return;
    for (int i = 0; i < h; i++) memset(&px[y + i][x], c, w);
    drawn_ += w * h;
  }
  void text(int x, int y, const char* s, uint8_t c, int k = 2) {  // k = pixel size
    for (; *s; s++, x += 4 * k)
      for (int i = 0, g = glyph(*s); i < 15; i++)
        if (g >> (14 - i) & 1) rect(x + i % 3 * k, y + i / 3 * k, k, k, c);
  }
  void center(int y, const char* s, uint8_t c, int k = 2) { text((W - (int)strlen(s) * 4 * k) / 2, y, s, c, k); }

  void invalidate() { memset(sent_, 0xFF, sizeof sent_); }  // resend everything

  // Calls send(x, y, width) for strips TILE pixels high. Stops at the time limit
  // and carries on from the same place next frame, so no tile waits forever.
  template <class Send>
  FlushStats flush(Send send, int32_t limitUs = FLUSH_US) {
    FlushStats s;
    s.drawn = drawn_;
    drawn_ = 0;
    const int start = cursor_, all = TX * TY;
    for (int n = 0; n < all;) {
      int t = (start + n) % all, tx = t % TX, ty = t / TX, run = 0;
      while (tx + run < TX && n + run < all && dirty(tx + run, ty)) run++;
      if (!run) { n++; continue; }
      int room = (limitUs - s.us - RUN_US) / TILE_US;
      if (room < 1) { cursor_ = t; s.pending = true; return s; }
      if (run > room) run = room;
      send(tx * TILE, ty * TILE, run * TILE);
      for (int y = ty * TILE; y < (ty + 1) * TILE; y++) memcpy(&sent_[y][tx * TILE], &px[y][tx * TILE], run * TILE);
      s.us += RUN_US + run * TILE_US;
      s.tiles += run;
      s.runs++;
      n += run;
    }
    cursor_ = 0;
    return s;
  }

 private:
  bool dirty(int tx, int ty) const {
    for (int y = ty * TILE; y < (ty + 1) * TILE; y++)
      if (memcmp(&px[y][tx * TILE], &sent_[y][tx * TILE], TILE)) return true;
    return false;
  }
  uint8_t sent_[H][W] = {};
  uint32_t drawn_ = 0;
  int cursor_ = 0;
};

// ---- Sound: one square-wave voice, silent until a game beeps ----
constexpr int AUDIO_RATE = 22050, MAX_VOLUME = 10;
constexpr int16_t AUDIO_PEAK = 8192;  // a quarter of full scale: the speaker rating is unknown

class Synth {
 public:
  std::atomic<uint8_t> volume{3};
  void beep(uint16_t hz, uint16_t ms) {
    if (hz < 100) hz = 100;
    if (hz > 4000) hz = 4000;
    if (ms > 1000) ms = 1000;
    next_ = (uint32_t)hz << 16 | ms;
  }
  void render(int16_t* stereo, int frames) {
    if (uint32_t n = next_.exchange(0)) {
      step_ = ((uint64_t)(n >> 16) << 32) / AUDIO_RATE;
      left_ = (n & 0xFFFF) * AUDIO_RATE / 1000;
    }
    int v = volume;
    int16_t a = (v > MAX_VOLUME ? MAX_VOLUME : v) * AUDIO_PEAK / MAX_VOLUME;
    for (int i = 0; i < frames; i++) {
      int16_t s = 0;
      if (left_) { left_--; phase_ += step_; s = phase_ >> 31 ? a : -a; }
      stereo[2 * i] = stereo[2 * i + 1] = s;
    }
  }

 private:
  std::atomic<uint32_t> next_{0};
  uint32_t step_ = 0, phase_ = 0, left_ = 0;
};

// ---- Saves: two alternating slots per place, so a torn write never hurts the last good one ----
constexpr int GAMES = 3, BLOB = 16;
struct Record {
  uint32_t magic, seq;
  uint8_t volume, blob[GAMES][BLOB], spare[3];
  uint32_t crc;
};
static_assert(sizeof(Record) == 64, "saved layout must not change by accident");

inline uint32_t crc32(const void* data, size_t n) {
  uint32_t c = ~0u;
  for (auto p = (const uint8_t*)data; n--; p++) {
    c ^= *p;
    for (int i = 0; i < 8; i++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0);
  }
  return ~c;
}

struct Store {  // slots 0-1: internal flash, slots 2-3: microSD
  virtual bool read(int slot, void* data, size_t n) = 0;
  virtual bool write(int slot, const void* data, size_t n) = 0;
  virtual ~Store() = default;
};

class Vault {
 public:
  static constexpr uint32_t MAGIC = 0x31484F4F;  // "OOH1"
  Record rec{};
  explicit Vault(Store& s) : store_(s) { reset(); }
  void reset() { rec = Record{}; rec.magic = MAGIC; rec.volume = 3; }

  bool load() {  // newest valid copy wins; defaults if there is none
    bool found = false;
    reset();
    for (int slot = 0; slot < 4; slot++) {
      Record r{};
      if (!store_.read(slot, &r, sizeof r) || r.magic != MAGIC || r.volume > MAX_VOLUME) continue;
      if (r.crc != crc32(&r, offsetof(Record, crc))) continue;
      if (!found || r.seq > rec.seq) rec = r;
      found = true;
    }
    return found;
  }
  bool save() {  // true if at least one place read back correctly
    Record next = rec, check{};
    next.seq++;
    next.crc = crc32(&next, offsetof(Record, crc));
    bool ok = false;
    for (int bank = 0; bank < 2; bank++) {
      int slot = bank * 2 + (next.seq & 1);
      ok |= store_.write(slot, &next, sizeof next) && store_.read(slot, &check, sizeof check) &&
            !memcmp(&check, &next, sizeof next);
    }
    if (ok) rec = next;  // on failure keep seq, so a retry reuses the bad slot
    return ok;
  }

 private:
  Store& store_;
};

// ---- Battery: call sample() once a second with the cell voltage ----
enum class Power : uint8_t { Unknown, Ok, Low, Critical };
class BatteryGuard {
 public:
  static constexpr int LOW_MV = 3500, CRITICAL_MV = 3300, OK_MV = 3650, NEED = 3;
  Power state = Power::Unknown;
  Power sample(int mv) {
    if (mv < 2500 || mv > 4400) {  // loose wire: never hide a low battery
      if (bad_ < 5 && ++bad_ == 5 && state == Power::Ok) state = Power::Unknown;
      low_ = crit_ = ok_ = 0;
      return state;
    }
    bad_ = 0;
    low_ = mv < LOW_MV ? low_ + 1 : 0;
    crit_ = mv < CRITICAL_MV ? crit_ + 1 : 0;
    ok_ = mv >= OK_MV ? ok_ + 1 : 0;
    if (crit_ >= NEED) state = Power::Critical;
    else if (low_ >= NEED && state != Power::Critical) state = Power::Low;
    else if (ok_ >= NEED || (state == Power::Unknown && mv >= LOW_MV)) state = Power::Ok;
    return state;
  }

 private:
  uint32_t low_ = 0, crit_ = 0, ok_ = 0, bad_ = 0;
};

// ---- Game API: draw, input, sound, save ----
inline uint32_t shuffle(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }

struct Api {
  Canvas& draw;
  Synth& sound;
  Record& rec;
  Input in{};
  int slot = 0;       // which game is running
  bool dirty = false;  // something to save
  uint32_t seed = 1;

  bool held(uint16_t b) const { return (in.held | in.pressed) & b; }
  bool pressed(uint16_t b) const { return in.pressed & b; }
  void beep(uint16_t hz, uint16_t ms) { sound.beep(hz, ms); }
  uint32_t rnd(uint32_t n) { return shuffle(seed) % n; }
  bool load(void* data, size_t n) const {  // all zeros before the first save
    if (n > BLOB) return false;
    memcpy(data, rec.blob[slot], n);
    return true;
  }
  bool save(const void* data, size_t n) {  // the console writes it at a safe moment
    if (n > BLOB) return false;
    if (memcmp(rec.blob[slot], data, n)) { memcpy(rec.blob[slot], data, n); dirty = true; }
    return true;
  }
};

struct Game {
  virtual const char* name() const = 0;
  virtual void start(Api&) = 0;
  virtual void frame(Api&) = 0;    // 30 times a second: read input, move, draw everything
  virtual void persist(Api&) = 0;  // call api.save() with progress so far
  virtual ~Game() = default;
};

}  // namespace hh
