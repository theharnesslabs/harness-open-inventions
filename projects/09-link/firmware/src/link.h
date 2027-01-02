// Link's logic: finding blocks, running rules and teaching. No hardware here.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>

#include "board.h"

namespace tinker {

using Say = std::function<void(const std::string&)>;

constexpr uint8_t FIRST_ADDR = 0x08, LAST_ADDR = 0x77;  // the rest are reserved by I2C
constexpr uint32_t SCAN_MS = 1000, POLL_MS = 20;
constexpr size_t MAX_LINE = 2000;

// All lights share this budget. The full-white figure is an estimate (60 mA at
// 5 V, boosted from 3.3 V), not a measurement. The USB limiter is still needed.
constexpr int LIGHT_BUDGET_MA = 150, PIXEL_FULL_MA = 110;

inline std::string hex(int addr) {
  char text[8];
  snprintf(text, sizeof text, "0x%02X", static_cast<unsigned>(addr & 0xFF));
  return text;
}

// ---------- The published registry ----------

enum class Kind : uint8_t { Button, Knob, Light, Temperature, Distance };

struct Entry {
  const char* name;
  Kind kind;
  uint8_t first, last;  // addresses this type may use
  uint8_t idCmd[2];     // bytes that ask "what are you?"
  uint8_t idCmdLen;
  uint16_t id;          // the two-byte answer, high byte first
  int32_t teachStep;    // change that counts when teaching; 0 = not a taught sensor
  const char* unit;
};

// To add a block: add a line. A new Kind also needs a case in Chain::read().
// IDs are UNCONFIRMED: check them against your boards.
constexpr Entry REGISTRY[] = {
    {"button", Kind::Button, board::BUTTON_FIRST, board::BUTTON_LAST, {0x00, 0x02}, 2, 4980, 0, "keys"},
    {"knob", Kind::Knob, board::KNOB_FIRST, board::KNOB_LAST, {0x00, 0x02}, 2, 4991, 0, "clicks"},
    {"light", Kind::Light, board::LIGHT_FIRST, board::LIGHT_LAST, {0x00, 0x02}, 2, 5766, 0, "percent"},
    {"temperature", Kind::Temperature, board::TEMPERATURE_FIRST, board::TEMPERATURE_LAST, {0x07, 0}, 1, 0x0400, 150, "0.01 C"},
    {"distance", Kind::Distance, board::DISTANCE, board::DISTANCE, {0x01, 0x0F}, 2, 0xEBAA, 0, "mm"},
};
constexpr int TYPES = sizeof(REGISTRY) / sizeof(REGISTRY[0]);

// The registry's schema. Returns "" if every entry follows it.
inline std::string checkRegistry(const Entry* list, int n) {
  for (int i = 0; i < n; ++i) {
    const Entry& e = list[i];
    std::string name = e.name ? e.name : "";
    if (name.empty() || name.size() > 16) return "name must be 1 to 16 characters";
    for (char c : name)
      if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return name + ": use a-z, 0-9 and - only";
    if (e.first < FIRST_ADDR || e.last > LAST_ADDR || e.first > e.last) return name + ": bad address range";
    if (e.idCmdLen < 1 || e.idCmdLen > 2) return name + ": ID question must be 1 or 2 bytes";
    if (e.id == 0 || e.id == 0xFFFF) return name + ": ID can't be what an empty bus reads";
    if (!e.unit || !*e.unit || e.teachStep < 0) return name + ": bad unit or teach step";
    for (int j = 0; j < i; ++j) {
      if (name == list[j].name) return name + ": name is used twice";
      if (e.first <= list[j].last && list[j].first <= e.last) return name + ": addresses overlap " + list[j].name;
    }
  }
  return "";
}

inline std::string registryJson() {
  std::string out = "{\"version\":1,\"blocks\":[";
  for (const Entry& e : REGISTRY) {
    std::string ask = std::to_string(e.idCmd[0]);
    if (e.idCmdLen == 2) ask += "," + std::to_string(e.idCmd[1]);
    if (&e != REGISTRY) out += ",";
    out += std::string("{\"name\":\"") + e.name + "\",\"first\":" + std::to_string(e.first) + ",\"last\":" +
           std::to_string(e.last) + ",\"id_command\":[" + ask + "],\"id\":" + std::to_string(e.id) + ",\"unit\":\"" +
           e.unit + "\"}";
  }
  return out + "]}";
}

inline int typeAt(int addr) {
  for (int t = 0; t < TYPES; ++t)
    if (addr >= REGISTRY[t].first && addr <= REGISTRY[t].last) return t;
  return -1;
}

inline int typeNamed(const std::string& name) {
  for (int t = 0; t < TYPES; ++t)
    if (name == REGISTRY[t].name) return t;
  return -1;
}

// ---------- The chain of blocks ----------

enum class Ack { Yes, No, Fault };  // Fault = the wires themselves are stuck

struct Bus {
  virtual ~Bus() = default;
  virtual Ack probe(uint8_t addr) = 0;
  virtual bool write(uint8_t addr, const uint8_t* data, size_t n) = 0;
  virtual bool ask(uint8_t addr, const uint8_t* cmd, size_t n, uint8_t* out, size_t m) = 0;
};

enum class State : uint8_t { Empty, Online, Clash, Unknown };

struct Block {
  State state = State::Empty;
  int type = -1;       // index in REGISTRY
  bool valid = false;  // value is fresh (input) or shown (light)
  uint8_t bad = 0;     // failed reads in a row
  int32_t value = 0;   // keys down as bits, clicks, 0.01 C, or light byte
};

struct Settings {
  int pixels;
  int lightPin;  // -1 = never drive a light
  bool lively;
};

// Percent to LED byte, scaled so all lights together stay in the budget.
inline uint8_t lightByte(int level, int pixels, int lights) {
  if (level <= 0 || pixels <= 0 || lights <= 0) return 0;
  if (level > 100) level = 100;
  int full = pixels * lights * PIXEL_FULL_MA;
  int top = full > LIGHT_BUDGET_MA ? 255 * LIGHT_BUDGET_MA / full : 255;
  int out = top * level / 100;
  return static_cast<uint8_t>(out ? out : (top ? 1 : 0));
}

class Chain {
 public:
  Chain(Bus& bus, Say say, Settings set) : bus_(bus), say_(say), set_(set) {}

  const Block& at(int addr) const { return blocks_[addr & 127]; }
  bool fault() const { return fault_; }

  // Can rules and teaching rely on this block right now?
  bool usable(int addr) const {
    const Block& b = at(addr);
    if (b.state != State::Online) return false;
    return REGISTRY[b.type].kind == Kind::Light ? set_.lightPin >= 0 : b.valid;
  }

  int firstUsable(Kind kind) const {
    for (int a = FIRST_ADDR; a <= LAST_ADDR; ++a)
      if (usable(a) && REGISTRY[at(a).type].kind == kind) return a;
    return 0;
  }

  void scan() {
    bool changed[128] = {};
    for (uint8_t a = FIRST_ADDR; a <= LAST_ADDR; ++a) {
      Block& b = blocks_[a];
      Ack ack = bus_.probe(a);
      if (ack == Ack::Fault || (ack == Ack::No && b.state != State::Empty)) ack = bus_.probe(a);  // forgive one glitch
      if (ack == Ack::Fault) {
        if (!fault_) say_("The cables are stuck. Unplug the last block or cable you added.");
        fault_ = true;
        for (Block& each : blocks_) each = Block{};
        return;
      }
      if (ack == Ack::No) {
        if (b.state != State::Empty) say_(hex(a) + " " + label(b) + " removed");
        b = Block{};
        continue;
      }
      Block now = identify(a, b.state);
      if (now.state != b.state || now.type != b.type) {
        b = now;
        changed[a] = true;
      }
      if (b.state == State::Online) configure(a);  // every scan, in case it was swapped
    }
    if (fault_) say_("The cables work again.");
    fault_ = false;
    // Said last, so "free address" advice knows about the whole chain.
    for (int a = FIRST_ADDR; a <= LAST_ADDR; ++a)
      if (changed[a]) say_(describe(a));
  }

  void poll() {
    for (int a = FIRST_ADDR; a <= LAST_ADDR; ++a) {
      Block& b = blocks_[a];
      if (b.state != State::Online) continue;
      Kind kind = REGISTRY[b.type].kind;
      if (kind == Kind::Light || kind == Kind::Distance) continue;
      int32_t value = 0;
      if (read(static_cast<uint8_t>(a), kind, value)) {
        b.value = value;
        b.valid = true;
        b.bad = 0;
      } else if (b.bad < 3 && ++b.bad == 3) {
        b.valid = false;  // unplugged between scans
      }
    }
  }

  void show(const uint8_t (&level)[128]) {
    if (set_.lightPin < 0) return;
    int lights = 0;
    for (int a = FIRST_ADDR; a <= LAST_ADDR; ++a) lights += isLight(a);
    for (int a = FIRST_ADDR; a <= LAST_ADDR; ++a) {
      if (!isLight(a)) continue;
      Block& b = blocks_[a];
      uint8_t want = lightByte(level[a], set_.pixels, lights);
      if (b.valid && b.value == want) continue;
      uint8_t data[4 + 3 * 8] = {0x0E, 0x04, 0, 0};  // LED buffer, from offset 0
      size_t n = 4 + 3 * static_cast<size_t>(set_.pixels);
      for (size_t i = 4; i < n; ++i) data[i] = want;
      const uint8_t latch[] = {0x0E, 0x05};
      uint8_t addr = static_cast<uint8_t>(a);
      b.value = want;
      b.valid = bus_.write(addr, data, n) && bus_.write(addr, latch, 2);
    }
  }

  std::string describe(int a) const {
    const Block& b = at(a);
    std::string text = hex(a) + " " + label(b);
    if (b.state == State::Unknown) return text + ". It's ignored, and your other blocks still work.";
    if (b.state == State::Online) {
      if (REGISTRY[b.type].kind == Kind::Distance) return text + " found, but this version can't read it";
      if (REGISTRY[b.type].kind == Kind::Light && set_.lightPin < 0) return text + " found, but LIGHT_DATA isn't set in board.h";
      return text + " ready";
    }
    int home = typeAt(a);
    std::string free = nextFree(home);
    if (b.type != home) free += " or " + nextFree(b.type);
    return hex(a) + " address clash. Two blocks may share it, or one has the wrong address. Unplug one, "
           "set its address jumpers to a free address (" + free + "), then plug it back in.";
  }

  void list() const {
    if (fault_) return say_("The cables are stuck. Unplug the last block or cable you added.");
    int n = 0;
    for (int a = FIRST_ADDR; a <= LAST_ADDR; ++a)
      if (at(a).state != State::Empty) say_(describe(a)), ++n;
    if (!n) say_("No blocks found.");
  }

  // Identical blocks on one address answer as one. Only a person's count shows it.
  void checkCount(int have) const {
    if (fault_) return list();
    int seen = 0;
    for (const Block& b : blocks_) seen += b.state != State::Empty;
    if (have == seen) return say_("Good: every block has its own address.");
    if (have < seen) return say_(std::to_string(seen) + " addresses answer. Type list to see them.");
    std::string text = "You have " + std::to_string(have) + " blocks, but " + std::to_string(seen) +
                       " answered. A cable is loose, or matching blocks share an address. Unplug one at a time: "
                       "if list doesn't change, that block is sharing. Set its jumpers to a free address:";
    for (int t = 0; t < TYPES; ++t) text += " " + nextFree(t);
    say_(text);
  }

 private:
  static std::string label(const Block& b) {
    if (b.state == State::Clash) return "clashing blocks";
    return b.type < 0 ? "unknown block" : REGISTRY[b.type].name;
  }

  bool isLight(int a) const { return at(a).state == State::Online && REGISTRY[at(a).type].kind == Kind::Light; }

  std::string nextFree(int type) const {
    const Entry& e = REGISTRY[type];
    for (int a = e.first; a <= e.last; ++a)
      if (at(a).state == State::Empty) return std::string(e.name) + " " + hex(a);
    return std::string(e.name) + " none left";
  }

  Block identify(uint8_t a, State was) {
    Block b;
    b.state = State::Unknown;
    int home = typeAt(a);
    if (home < 0) return b;  // outside the registry: never send it anything
    const Entry& e = REGISTRY[home];
    uint16_t id = 0;
    bool answered = false;
    for (int tries = 0; tries < 2 && !(answered && id == e.id); ++tries) {
      uint8_t r[2];
      if (!bus_.ask(a, e.idCmd, e.idCmdLen, r, 2)) continue;
      answered = true;
      id = static_cast<uint16_t>(r[0] << 8 | r[1]);
    }
    if (!answered) return b;
    if (id == e.id) {
      b.state = State::Online;
      b.type = home;
      return b;
    }
    // When two blocks answer at once, a 0 from either one wins, so the ID reads
    // as both IDs ANDed together. A known block whose ID went bad also counts.
    bool clash = was == State::Online || was == State::Clash;
    b.type = home;
    for (int i = 0; i < TYPES; ++i) {
      const Entry& x = REGISTRY[i];
      if (!sameQuestion(x, e)) continue;
      if (x.id == id) b.type = i, clash = true;  // right block, wrong address
      for (int j = 0; j < i; ++j)
        if (sameQuestion(REGISTRY[j], e) && (x.id & REGISTRY[j].id) == id) clash = true;
    }
    if (clash) b.state = State::Clash;
    else b.type = -1;
    return b;
  }

  static bool sameQuestion(const Entry& x, const Entry& y) {
    return x.idCmdLen == y.idCmdLen && x.idCmd[0] == y.idCmd[0] && (x.idCmdLen < 2 || x.idCmd[1] == y.idCmd[1]);
  }

  void configure(uint8_t a) {
    Kind kind = REGISTRY[blocks_[a].type].kind;
    if (kind == Kind::Button) {
      const uint32_t mask = 0xFu << board::BUTTON_KEY_1;
      for (uint8_t reg : {0x03, 0x0B, 0x05}) {  // input, pull resistor on, pull up
        const uint8_t cmd[] = {0x01, reg, static_cast<uint8_t>(mask >> 24), static_cast<uint8_t>(mask >> 16),
                               static_cast<uint8_t>(mask >> 8), static_cast<uint8_t>(mask)};
        bus_.write(a, cmd, sizeof cmd);
      }
    } else if (kind == Kind::Light && set_.lightPin >= 0) {
      const uint8_t pin[] = {0x0E, 0x01, static_cast<uint8_t>(set_.lightPin)};
      const uint8_t length[] = {0x0E, 0x03, 0, static_cast<uint8_t>(set_.pixels * 3)};
      bus_.write(a, pin, sizeof pin);
      bus_.write(a, length, sizeof length);
      blocks_[a].valid = false;  // show() sends the level again
    }
  }

  bool read(uint8_t a, Kind kind, int32_t& value) {
    uint8_t r[4];
    if (kind == Kind::Temperature) {
      const uint8_t cmd[] = {0x05};
      if (!bus_.ask(a, cmd, 1, r, 2)) return false;
      int32_t raw = (r[0] & 0x1F) << 8 | r[1];  // 13-bit signed, 1/16 C
      if (raw & 0x1000) raw -= 0x2000;
      value = raw * 100 / 16;
      return value >= -4000 && value <= 12500;
    }
    const uint8_t keys[] = {0x01, 0x04}, turns[] = {0x11, 0x30};
    if (!bus_.ask(a, kind == Kind::Button ? keys : turns, 2, r, 4)) return false;
    uint32_t raw = uint32_t(r[0]) << 24 | uint32_t(r[1]) << 16 | uint32_t(r[2]) << 8 | r[3];
    // Polling every 20 ms is slower than key bounce, so no extra debounce.
    value = kind == Kind::Button ? static_cast<int32_t>((~raw >> board::BUTTON_KEY_1) & 0xF) : static_cast<int32_t>(raw);
    return true;
  }

  Bus& bus_;
  Say say_;
  Settings set_;
  Block blocks_[128];
  bool fault_ = false;
};

// ---------- When/then rules ----------

// Tap switches the light on or off. The others light it only while they're true.
enum class When : uint8_t { Tap, Hold, Above, Below };
constexpr const char* WHEN_NAMES[] = {"tap", "hold", "above", "below"};

struct Rule {
  int inType = -1;
  uint8_t inAddr = 0, key = 0;  // key counts from 0 here, from 1 in JSON
  When when = When::Tap;
  int32_t value = 0;  // for above and below, in the block's registry unit
  int outType = -1;
  uint8_t outAddr = 0, level = 0;  // level is percent
};

constexpr int MAX_RULES = 8;
struct RuleSet {
  Rule rule[MAX_RULES];
  int n = 0;
};

inline std::string rulesJson(const RuleSet& set) {
  std::string out = "{\"version\":1,\"rules\":[";
  for (int i = 0; i < set.n; ++i) {
    const Rule& r = set.rule[i];
    bool keyed = r.when == When::Tap || r.when == When::Hold;
    out += std::string(i ? "," : "") + "{\"when\":{\"block\":\"" + REGISTRY[r.inType].name + "\",\"addr\":" +
           std::to_string(r.inAddr) + (keyed ? ",\"key\":" : ",\"value\":") + std::to_string(keyed ? r.key + 1 : r.value) +
           ",\"is\":\"" + WHEN_NAMES[static_cast<int>(r.when)] + "\"},\"then\":{\"block\":\"" + REGISTRY[r.outType].name +
           "\",\"addr\":" + std::to_string(r.outAddr) + ",\"level\":" + std::to_string(r.level) + "}}";
  }
  return out + "]}";
}

// A small, strict JSON reader: objects, short strings and whole numbers.
class Reader {
 public:
  explicit Reader(const std::string& s) : p_(s.c_str()) {}
  bool eat(char c) {
    skip();
    if (*p_ != c) return false;
    ++p_;
    return true;
  }
  bool text(std::string& out) {
    if (!eat('"')) return false;
    out.clear();
    while (*p_ && *p_ != '"') {
      if (*p_ == '\\' || out.size() >= 24) return false;
      out += *p_++;
    }
    return eat('"');
  }
  bool number(int32_t& out) {
    skip();
    if (*p_ != '-' && (*p_ < '0' || *p_ > '9')) return false;
    char* end = nullptr;
    long v = strtol(p_, &end, 10);
    if (end == p_ || v < -1000000 || v > 1000000) return false;
    p_ = end;
    out = static_cast<int32_t>(v);
    return true;
  }
  template <class F>
  bool object(F field) {
    if (!eat('{')) return false;
    if (eat('}')) return true;
    std::string name;
    do {
      if (!text(name) || !eat(':') || !field(name)) return false;
    } while (eat(','));
    return eat('}');
  }
  bool done() {
    skip();
    return !*p_;
  }

 private:
  void skip() {
    while (*p_ == ' ' || *p_ == '\t' || *p_ == '\n' || *p_ == '\r') ++p_;
  }
  const char* p_;
};

// Returns "" and fills `out`, or says what's wrong and leaves `out` alone.
inline std::string parseRules(const std::string& json, RuleSet& out) {
  Reader in(json);
  RuleSet set;
  std::string why;
  int32_t version = 0;

  auto readRule = [&]() -> bool {
    constexpr int32_t NONE = INT32_MIN;
    std::string input, output, is;
    int32_t inAddr = NONE, outAddr = NONE, key = 1, value = NONE, level = NONE;
    bool ok = in.object([&](const std::string& part) -> bool {
      if (part == "when")
        return in.object([&](const std::string& f) -> bool {
          if (f == "block") return in.text(input);
          if (f == "addr") return in.number(inAddr);
          if (f == "key") return in.number(key);
          if (f == "value") return in.number(value);
          return f == "is" && in.text(is);
        });
      return part == "then" && in.object([&](const std::string& f) -> bool {
        if (f == "block") return in.text(output);
        if (f == "addr") return in.number(outAddr);
        return f == "level" && in.number(level);
      });
    });
    if (!ok) return false;

    Rule r;
    r.inType = typeNamed(input);
    r.outType = typeNamed(output);
    int when = 0;
    while (when < 4 && is != WHEN_NAMES[when]) ++when;
    bool button = r.inType >= 0 && REGISTRY[r.inType].kind == Kind::Button;
    if (r.inType < 0 || REGISTRY[r.inType].kind == Kind::Light) why = "\"when\" needs an input block";
    else if (typeAt(inAddr) != r.inType) why = "\"when\" has an address that block can't use";
    else if (when == 4 || button != (when < 2)) why = "\"is\" must be tap or hold for a button, above or below for others";
    else if (button && (key < 1 || key > 4)) why = "\"key\" must be 1 to 4";
    else if (!button && value == NONE) why = "above and below need a \"value\"";
    else if (r.outType < 0 || REGISTRY[r.outType].kind != Kind::Light) why = "\"then\" needs a light";
    else if (typeAt(outAddr) != r.outType) why = "\"then\" has an address a light can't use";
    else if (level < 1 || level > 100) why = "\"level\" must be 1 to 100";
    else if (set.n == MAX_RULES) why = "there's room for 8 rules";
    if (!why.empty()) return false;
    r.inAddr = static_cast<uint8_t>(inAddr);
    r.outAddr = static_cast<uint8_t>(outAddr);
    r.key = static_cast<uint8_t>(button ? key - 1 : 0);
    r.when = static_cast<When>(when);
    r.value = button ? 0 : value;
    r.level = static_cast<uint8_t>(level);
    set.rule[set.n++] = r;
    return true;
  };

  bool sawRules = false;
  bool ok = in.object([&](const std::string& part) -> bool {
    if (part == "version") return in.number(version);
    if (part != "rules" || sawRules || !in.eat('[')) return false;
    sawRules = true;
    if (in.eat(']')) return true;
    do {
      if (!readRule()) return false;
    } while (in.eat(','));
    return in.eat(']');
  });
  if (!why.empty()) return why;
  if (!ok || !in.done() || !sawRules) return "that isn't a complete rules list";
  if (version != 1) return "\"version\" must be 1";
  out = set;
  return "";
}

class Runner {
 public:
  // Sets the level each light should have. A missing input means off.
  void run(const Chain& chain, const RuleSet& rules, uint8_t (&level)[128]) {
    for (int i = 0; i < rules.n; ++i) {
      const Rule& r = rules.rule[i];
      Live& s = live_[i];
      if (!chain.usable(r.inAddr) || chain.at(r.inAddr).type != r.inType) {
        s = Live{};
        continue;
      }
      int32_t v = chain.at(r.inAddr).value;
      int32_t gap = s.on ? REGISTRY[r.inType].teachStep / 5 : 0;  // stops flicker at the edge
      bool down = v >> r.key & 1;
      switch (r.when) {
        case When::Tap:
          if (s.seen && down && !s.down) s.on = !s.on;
          break;
        case When::Hold: s.on = down; break;
        case When::Above: s.on = v > r.value - gap; break;
        case When::Below: s.on = v < r.value + gap; break;
      }
      s.down = down;
      s.seen = true;  // a key already held when plugged in isn't a tap
      if (s.on && r.level > level[r.outAddr]) level[r.outAddr] = r.level;
    }
  }

 private:
  struct Live {
    bool seen = false, down = false, on = false;
  };
  Live live_[MAX_RULES];
};

// ---------- Show Me: teaching by acting out the rule ----------

// One flip per press of the paddle, once it has been steady for 50 ms.
class Paddle {
 public:
  bool flipped(bool down, uint32_t now) {
    if (down != raw_) raw_ = down, since_ = now;
    if (raw_ == steady_ || now - since_ < 50) return false;
    steady_ = raw_;
    return steady_;
  }

 private:
  bool raw_ = true, steady_ = true;  // must be seen released first
  uint32_t since_ = 0;
};

constexpr uint32_t HOLD_MS = 700, SETTLE_MS = 2000, REPLAY_MS = 2200, TEACH_TIMEOUT_MS = 60000;

class Teacher {
 public:
  enum class Step : uint8_t { Idle, When, Then, Replay, Ready };

  Teacher(Say say, bool lively) : say_(say), lively_(lively) {}
  Step step() const { return step_; }
  uint8_t light() const { return draft_.outAddr; }
  void stop(const std::string& why) {
    if (step_ != Step::Idle) say_(why + " Nothing was saved.");
    step_ = Step::Idle;
  }

  // What the light shows while teaching.
  uint8_t level(uint32_t now) const {
    uint32_t t = now - since_;
    if (step_ == Step::Idle || (step_ == Step::Replay && t < 700)) return 0;
    if (step_ != Step::When) return draft_.level;
    if (lively_) return t / 500 % 2 ? 0 : 30;  // one slow blink a second
    t %= 3000;
    return static_cast<uint8_t>((t < 1500 ? t : 3000 - t) / 75);
  }

  // Returns true when `rules` changed.
  bool update(const Chain& chain, bool flip, uint32_t now, RuleSet& rules) {
    if (step_ == Step::Idle) {
      if (flip) begin(chain, now);
      return false;
    }
    if (!chain.usable(draft_.outAddr) || !chain.usable(knob_) || (step_ != Step::When && !chain.usable(draft_.inAddr))) {
      stop("A block was unplugged.");
      return false;
    }
    if (now - touched_ >= TEACH_TIMEOUT_MS) {
      stop("Teaching timed out.");
      return false;
    }
    uint32_t at = static_cast<uint32_t>(chain.at(knob_).value);
    int32_t turn = static_cast<int32_t>(at - knobAt_);
    knobAt_ = at;
    if (step_ == Step::When) {
      if (flip) stop("Teaching cancelled.");
      else watch(chain, now);
      return false;
    }
    if (turn) {
      turn = turn > 20 ? 20 : turn < -20 ? -20 : turn;
      int next = draft_.level + 5 * turn;
      draft_.level = static_cast<uint8_t>(next < 0 ? 0 : next > 100 ? 100 : next);
      step_ = Step::Then;
      moved_ = true;
      touched_ = now;
    }
    if (step_ == Step::Then) {
      if (flip && !moved_) say_("Turn the knob first.");
      else if (moved_ && (flip || now - touched_ >= SETTLE_MS)) go(Step::Replay, now, "Watch the light: " + describe());
    } else if (step_ == Step::Replay) {
      if (now - since_ >= REPLAY_MS) go(Step::Ready, now, "Flip the paddle to save, or turn the knob to change it.");
    } else if (flip) {
      step_ = Step::Idle;
      return remember(rules);
    }
    return false;
  }

 private:
  struct Watch {
    bool seen = false, moving = false;
    int32_t start = 0;
    uint32_t since = 0;
    uint8_t key = 0;
  };

  void go(Step step, uint32_t now, const std::string& text) {
    step_ = step;
    since_ = touched_ = now;
    say_(text);
  }

  void begin(const Chain& chain, uint32_t now) {
    int light = chain.firstUsable(Kind::Light);
    knob_ = chain.firstUsable(Kind::Knob);
    bool input = false;
    for (int a = FIRST_ADDR; a <= LAST_ADDR; ++a) input |= chain.usable(a) && teachable(chain.at(a));
    if (!light || !knob_ || !input)
      return say_(std::string("To teach, first add a working ") +
                  (!light ? "light" : !knob_ ? "knob" : "button or temperature") + " block.");
    draft_ = Rule{};
    draft_.outAddr = static_cast<uint8_t>(light);
    draft_.outType = chain.at(light).type;
    knobAt_ = static_cast<uint32_t>(chain.at(knob_).value);
    moved_ = false;
    for (Watch& w : watch_) w = Watch{};
    go(Step::When, now, "Show me the 'when': tap or hold a button, or warm or cool the sensor.");
  }

  static bool teachable(const Block& b) {
    return REGISTRY[b.type].kind == Kind::Button || REGISTRY[b.type].teachStep > 0;
  }

  void watch(const Chain& chain, uint32_t now) {
    for (int a = FIRST_ADDR; a <= LAST_ADDR; ++a) {
      Watch& w = watch_[a];
      if (!chain.usable(a) || !teachable(chain.at(a))) {
        w = Watch{};
        continue;
      }
      const Block& b = chain.at(a);
      int32_t step = REGISTRY[b.type].teachStep;
      if (!w.seen) {
        w.seen = true;
        w.start = b.value;
      } else if (step) {  // a sensor: needs a clear change that lasts
        int32_t d = b.value - w.start;
        bool big = d >= step || d <= -step;
        if (big && !w.moving) w.since = now;
        w.moving = big;
        if (big && now - w.since >= 500)
          return learn(chain, a, d > 0 ? When::Above : When::Below, 0, w.start + (d > 0 ? step : -step) / 2, now);
      } else if (w.moving) {
        if (!(b.value >> w.key & 1))
          return learn(chain, a, now - w.since < HOLD_MS ? When::Tap : When::Hold, w.key, 0, now);
      } else {
        int32_t pressed = b.value & ~w.start;
        w.start = b.value;
        if (!pressed) continue;
        w.moving = true;
        w.since = now;
        for (w.key = 0; !(pressed >> w.key & 1);) ++w.key;
      }
    }
  }

  void learn(const Chain& chain, int addr, When when, uint8_t key, int32_t value, uint32_t now) {
    draft_.inAddr = static_cast<uint8_t>(addr);
    draft_.inType = chain.at(addr).type;
    draft_.when = when;
    draft_.key = key;
    draft_.value = value;
    go(Step::Then, now, "Got it. Now turn the knob until the light looks right.");
  }

  std::string describe() const {
    std::string text = std::string(REGISTRY[draft_.inType].name) + " " + hex(draft_.inAddr);
    bool keyed = draft_.when == When::Tap || draft_.when == When::Hold;
    if (keyed) text += " key " + std::to_string(draft_.key + 1);
    text += std::string(" ") + WHEN_NAMES[static_cast<int>(draft_.when)];
    if (!keyed) text += " " + std::to_string(draft_.value) + " x " + REGISTRY[draft_.inType].unit;
    return text + " -> light " + hex(draft_.outAddr) + " at " + std::to_string(draft_.level) + "%";
  }

  // The same 'when' and light replaces the old rule. Light at 0 forgets it.
  bool remember(RuleSet& rules) {
    int i = 0;
    for (; i < rules.n; ++i) {
      const Rule& r = rules.rule[i];
      if (r.inAddr == draft_.inAddr && r.when == draft_.when && r.key == draft_.key && r.outAddr == draft_.outAddr) break;
    }
    if (!draft_.level) {
      if (i == rules.n) return say_("The light was at 0, so there's nothing to save."), false;
      rules.rule[i] = rules.rule[--rules.n];
      return say_("Forgotten: " + describe()), true;
    }
    if (i == MAX_RULES) return say_("All 8 rules are used. Type clear, or teach one again with the light at 0."), false;
    rules.rule[i] = draft_;
    if (i == rules.n) ++rules.n;
    return say_("Learned: " + describe()), true;
  }

  Say say_;
  bool lively_, moved_ = false;
  Step step_ = Step::Idle;
  Rule draft_;
  Watch watch_[128];
  int knob_ = 0;
  uint32_t knobAt_ = 0, since_ = 0, touched_ = 0;
};

// ---------- The brain: everything together ----------

class Brain {
 public:
  Brain(Bus& bus, Say say, Settings set) : say_(say), chain_(bus, say, set), teacher_(say, set.lively) {}

  const Chain& chain() const { return chain_; }
  const RuleSet& rules() const { return rules_; }
  Teacher::Step step() const { return teacher_.step(); }

  // Call often. Returns true when the rules changed and should be saved.
  bool tick(uint32_t now, bool paddleDown) {
    if (!started_ || now - lastScan_ >= SCAN_MS) {
      lastScan_ = now;
      chain_.scan();
    }
    if (started_ && now - lastPoll_ < POLL_MS) return false;
    started_ = true;
    lastPoll_ = now;
    chain_.poll();
    bool changed = teacher_.update(chain_, paddle_.flipped(paddleDown, now), now, rules_);
    if (changed) runner_ = Runner{};
    uint8_t level[128] = {};
    if (teacher_.step() != Teacher::Step::Idle) level[teacher_.light()] = teacher_.level(now);
    else runner_.run(chain_, rules_, level);
    chain_.show(level);
    return changed;
  }

  bool load(const std::string& json) {
    RuleSet fresh;
    std::string why = parseRules(json, fresh);
    if (!why.empty()) return say_("Rules not loaded: " + why + "."), false;
    replace(fresh);
    say_(std::to_string(rules_.n) + " rules loaded.");
    return true;
  }

  // One typed line. Returns true when the rules changed and should be saved.
  bool command(const std::string& line) {
    if (line.size() > MAX_LINE) return say_("That line is too long."), false;
    if (line == "list") return chain_.list(), false;
    if (line == "rules") return say_(rulesJson(rules_)), false;
    if (line == "registry") return say_(registryJson()), false;
    if (line.compare(0, 5, "load ") == 0) return load(line.substr(5));
    if (line == "clear") {
      replace(RuleSet{});
      say_("All rules cleared.");
      return true;
    }
    if (line.compare(0, 6, "count ") == 0) {
      int n = atoi(line.c_str() + 6);
      if (n > 0) return chain_.checkCount(n), false;
    }
    say_("Commands: list, count <blocks you have, without the brain>, rules, load <rules JSON>, clear, registry");
    return false;
  }

 private:
  void replace(const RuleSet& fresh) {
    teacher_.stop("The rules were replaced.");
    rules_ = fresh;
    runner_ = Runner{};
  }

  Say say_;
  Chain chain_;
  Teacher teacher_;
  Paddle paddle_;
  Runner runner_;
  RuleSet rules_;
  bool started_ = false;
  uint32_t lastScan_ = 0, lastPoll_ = 0;
};

}  // namespace tinker
