// Logic tests on a simulated bus with simulated time. No hardware, no sleeping.
#include <cstdio>
#include <string>
#include <vector>

#include "link.h"

using namespace tinker;
using Step = Teacher::Step;

static int failures = 0;
struct Req {
  const char *id, *shown;
  std::string why;
  void check(bool ok, const char* what, int line) {
    if (!ok && why.empty()) why = std::string(what) + " (line " + std::to_string(line) + ")";
  }
  ~Req() {
    printf("%s %s %s\n", why.empty() ? "PASS" : "FAIL", id, why.empty() ? shown : why.c_str());
    failures += !why.empty();
  }
};
#define CHECK(x) req.check((x), #x, __LINE__)

constexpr uint16_t BUTTON = 4980, KNOB = 4991, LIGHT = 5766, WARMTH = 0x0400;

// A pretend block. It behaves like the real chip as far as this draft knows it.
struct Dev {
  int addr;
  uint16_t id;
  uint32_t keys = 0;
  int32_t clicks = 0;
  int centi = 2000;
  bool pulled = false, sized = false;
  int buffer = 0, shown = -1, writes = 0, otherAsks = 0;
  Dev(int a, uint16_t i) : addr(a), id(i) {}

  uint32_t answer(const uint8_t* c, size_t n) {
    bool temp = id == WARMTH;
    if (temp ? (n == 1 && c[0] == 7) : (n == 2 && c[0] == 0 && c[1] == 2)) return uint32_t(id) << 16;
    ++otherAsks;
    if (temp) return uint32_t((centi * 16 / 100) & 0x1FFF) << 16;
    if (c[0] == 1) return pulled ? ~(keys << 4) : 0;  // no pull-ups: every key looks pressed
    return static_cast<uint32_t>(clicks);
  }
  void take(const uint8_t* d, size_t n) {
    ++writes;
    if (d[0] == 0x01 && d[1] == 0x05) pulled = true;
    if (d[0] != 0x0E) return;
    if (d[1] == 0x03) sized = true;
    if (d[1] == 0x04 && sized && n > 4) buffer = d[4];
    if (d[1] == 0x05 && sized) shown = buffer;
  }
};

struct SimBus : Bus {
  std::vector<Dev*> devs;
  bool stuck = false;
  int scans = 0;
  Ack probe(uint8_t a) override {
    scans += a == FIRST_ADDR;
    if (stuck) return Ack::Fault;
    for (Dev* d : devs)
      if (d->addr == a) return Ack::Yes;
    return Ack::No;
  }
  bool write(uint8_t a, const uint8_t* data, size_t n) override {
    bool ok = false;
    for (Dev* d : devs)
      if (!stuck && d->addr == a) d->take(data, n), ok = true;
    return ok;
  }
  // Blocks that share an address answer together, and any 0 bit wins.
  bool ask(uint8_t a, const uint8_t* cmd, size_t n, uint8_t* out, size_t m) override {
    uint32_t all = 0xFFFFFFFF;
    bool ok = false;
    for (Dev* d : devs)
      if (!stuck && d->addr == a) all &= d->answer(cmd, n), ok = true;
    for (size_t i = 0; i < m; ++i) out[i] = static_cast<uint8_t>(all >> (24 - 8 * i));
    return ok;
  }
  void plug(Dev& d) { devs.push_back(&d); }
  void unplug(Dev& d) {
    for (size_t i = 0; i < devs.size(); ++i)
      if (devs[i] == &d) devs.erase(devs.begin() + static_cast<long>(i)), --i;
    d.pulled = d.sized = false;  // it lost power
    d.shown = d.buffer = d.clicks = 0;
  }
};

struct Rig {
  SimBus bus;
  std::vector<std::string> log;
  Brain brain;
  uint32_t now = 0xFFFFF000;  // the clock rolls over 4 s into every test
  bool paddle = false;
  int saves = 0;
  Dev button{0x30, BUTTON}, knob{0x36, KNOB}, light{0x60, LIGHT}, warmth{0x18, WARMTH};

  explicit Rig(int lightPin = 15) : brain(bus, [this](const std::string& s) { log.push_back(s); }, Settings{4, lightPin, false}) {
    for (Dev* d : {&button, &knob, &light, &warmth}) bus.plug(*d);
  }
  void run(int ms) {
    for (int t = 0; t < ms; t += 5, now += 5) saves += brain.tick(now, paddle);
  }
  void flip() {
    paddle = true;
    run(100);
    paddle = false;
    run(100);
  }
  void press(int ms) {
    button.keys = 1;
    run(ms);
    button.keys = 0;
    run(100);
  }
  State state(int a) const { return brain.chain().at(a).state; }
  bool said(const std::string& part) const {
    for (const std::string& s : log)
      if (s.find(part) != std::string::npos) return true;
    return false;
  }
};

static const char* TAP_RULE =
    "{\"version\":1,\"rules\":[{\"when\":{\"block\":\"button\",\"addr\":48,\"key\":1,\"is\":\"tap\"},"
    "\"then\":{\"block\":\"light\",\"addr\":96,\"level\":40}}]}";
static const int LIT = lightByte(40, 4, 1);

static std::string swapped(std::string text, const std::string& from, const std::string& to) {
  size_t at = text.find(from);
  return at == std::string::npos ? "test typo" : text.replace(at, from.size(), to);
}

static void testScan() {
  Req req{"LINK-F1", "scans once a second and names each block from the registry", ""};
  Rig r;
  r.run(5);
  CHECK(r.brain.chain().at(0x30).type == typeNamed("button"));
  CHECK(r.brain.chain().at(0x36).type == typeNamed("knob"));
  CHECK(r.brain.chain().at(0x60).type == typeNamed("light"));
  CHECK(r.brain.chain().at(0x18).type == typeNamed("temperature"));
  int before = r.bus.scans;
  r.run(10000);
  CHECK(r.bus.scans - before == 10);
  Dev second{0x3D, KNOB};
  r.bus.plug(second);
  r.run(1005);
  CHECK(r.state(0x3D) == State::Online);
  r.warmth.centi = -500;
  r.run(50);
  CHECK(r.brain.chain().at(0x18).value == -500);
}

static void testHotPlug() {
  Req req{"LINK-F2", "blocks leave and return without a restart, and rules carry on", ""};
  Rig r;
  CHECK(r.brain.load(TAP_RULE));
  r.button.keys = 1;  // held while starting: not a tap
  r.run(200);
  CHECK(r.light.shown == 0);
  r.button.keys = 0;
  r.run(100);
  r.press(100);
  CHECK(r.light.shown == LIT);
  r.bus.unplug(r.light);
  r.run(1100);
  CHECK(r.state(0x60) == State::Empty && r.said("0x60 light removed"));
  r.bus.plug(r.light);
  r.run(1100);
  CHECK(r.state(0x60) == State::Online && r.light.shown == LIT);
  // Swapped out and back between two scans: it must be set up again.
  r.bus.unplug(r.light);
  r.bus.plug(r.light);
  r.run(1100);
  CHECK(r.light.shown == LIT);
  r.bus.unplug(r.button);  // input gone: the light goes off within 0.1 s
  r.run(100);
  CHECK(r.light.shown == 0);
  r.bus.plug(r.button);
  r.run(1100);
  CHECK(r.light.shown == 0);
  r.press(100);
  CHECK(r.light.shown == LIT);
}

static void testRules() {
  Req req{"LINK-F3", "JSON rules load, run, save and can be taught; bad JSON changes nothing", ""};
  const std::string good = TAP_RULE;
  RuleSet set;
  CHECK(parseRules(good, set).empty() && set.n == 1);
  RuleSet again;
  CHECK(parseRules(rulesJson(set), again).empty() && rulesJson(again) == rulesJson(set));
  const std::string bad[] = {
      "", "{}", "[]", good + "x", good.substr(0, good.size() - 1), swapped(good, "40", "101"), swapped(good, "40", "0"),
      swapped(good, "40", "4.5"), swapped(good, "40", "99999999999999999999"), swapped(good, "48", "54"),
      swapped(good, "96", "300"), swapped(good, "\"key\":1", "\"key\":5"), swapped(good, "tap", "above"),
      swapped(good, "\"button\"", "\"toaster\""), swapped(good, "level", "heat"), swapped(good, "\"version\":1", "\"version\":2")};
  for (const std::string& text : bad) CHECK(!parseRules(text, set).empty() && set.n == 1);
  std::string one = good.substr(good.find("{\"when"), good.size() - good.find("{\"when") - 2), nine = one;
  for (int i = 0; i < 8; ++i) nine += "," + one;
  CHECK(!parseRules("{\"version\":1,\"rules\":[" + nine + "]}", set).empty());

  {  // tap switches, hold follows
    Rig r;
    r.brain.load(good);
    r.run(100);
    r.press(1500);
    CHECK(r.light.shown == LIT);
    r.press(100);
    CHECK(r.light.shown == 0);
    r.brain.load(swapped(good, "tap", "hold"));
    r.button.keys = 1;
    r.run(100);
    CHECK(r.light.shown == LIT);
    r.button.keys = 0;
    r.run(100);
    CHECK(r.light.shown == 0);
  }
  {  // above, with a gap so it doesn't flicker at the edge
    Rig r;
    CHECK(r.brain.load("{\"version\":1,\"rules\":[{\"when\":{\"block\":\"temperature\",\"addr\":24,\"is\":\"above\","
                       "\"value\":2500},\"then\":{\"block\":\"light\",\"addr\":96,\"level\":40}}]}"));
    const int steps[][2] = {{2000, 0}, {2490, 0}, {2600, LIT}, {2480, LIT}, {2400, 0}, {2490, 0}};
    for (auto& s : steps) {
      r.warmth.centi = s[0];
      r.run(50);
      CHECK(r.light.shown == s[1]);
    }
  }
  {  // teach: flip, tap, turn, watch, flip
    Rig r;
    r.run(100);
    r.flip();
    CHECK(r.brain.step() == Step::When);
    r.press(200);
    CHECK(r.brain.step() == Step::Then);
    r.flip();
    CHECK(r.said("Turn the knob first"));
    r.knob.clicks += 8;
    r.run(100);
    CHECK(r.light.shown == LIT);
    r.run(2100);
    CHECK(r.brain.step() == Step::Replay && r.light.shown == 0);
    r.run(2500);
    CHECK(r.brain.step() == Step::Ready && r.light.shown == LIT);
    CHECK(r.brain.rules().n == 0 && r.saves == 0);  // nothing saved before the second flip
    r.flip();
    CHECK(r.saves == 1 && rulesJson(r.brain.rules()) == rulesJson(again));
    r.press(100);
    CHECK(r.light.shown == LIT);
    r.flip();  // the same 'when' with the light at 0 forgets the rule
    r.press(200);
    r.knob.clicks += 1;
    r.run(100);
    r.knob.clicks -= 1;
    r.run(5000);
    r.flip();
    CHECK(r.brain.rules().n == 0 && r.saves == 2);
  }
  {  // teach by holding, and by warming the sensor
    Rig r;
    r.run(100);
    r.flip();
    r.press(1000);
    r.knob.clicks -= 3;
    r.knob.clicks += 100;
    r.run(5000);
    r.flip();
    CHECK(r.brain.rules().n == 1 && r.brain.rules().rule[0].when == When::Hold && r.brain.rules().rule[0].level == 100);
    r.flip();
    r.warmth.centi = 2200;  // a blip is not a 'when'
    r.run(200);
    r.warmth.centi = 2000;
    r.run(1000);
    CHECK(r.brain.step() == Step::When);
    r.warmth.centi = 2200;
    r.run(700);
    r.knob.clicks += 2;
    r.run(5000);
    r.flip();
    CHECK(r.brain.rules().n == 2 && r.brain.rules().rule[1].when == When::Above && r.brain.rules().rule[1].value == 2075);
  }
  {  // cancelled, unplugged, timed out, or no light: nothing is saved
    Rig r;
    r.run(100);
    r.flip();
    r.flip();
    CHECK(r.brain.step() == Step::Idle);
    r.flip();
    r.press(200);
    r.bus.unplug(r.knob);
    r.run(100);
    CHECK(r.brain.step() == Step::Idle && r.said("unplugged"));
    r.bus.plug(r.knob);
    r.run(1100);
    r.flip();
    r.run(61000);
    CHECK(r.brain.step() == Step::Idle && r.said("timed out"));
    r.bus.unplug(r.light);
    r.run(1100);
    r.flip();
    CHECK(r.brain.step() == Step::Idle && r.said("first add a working light"));
    CHECK(r.brain.rules().n == 0 && r.saves == 0);
  }
  {  // no confirmed light pin: the light is found but never driven
    Rig r(-1);
    r.brain.load(good);
    r.run(100);
    r.press(1100);
    CHECK(r.state(0x60) == State::Online && r.light.writes == 0 && r.said("LIGHT_DATA"));
  }
  for (int lights = 1; lights <= 8; ++lights)
    for (int pixels = 1; pixels <= 8; ++pixels)
      CHECK(lightByte(100, pixels, lights) * pixels * lights * PIXEL_FULL_MA <= 255 * LIGHT_BUDGET_MA);
  CHECK(lightByte(0, 4, 1) == 0 && lightByte(5, 8, 8) > 0 && lightByte(900, 4, 1) == lightByte(100, 4, 1));
}

static void testClash() {
  Req req{"LINK-F4", "clashes between types, and matching pairs by count, give a fix with a free address", ""};
  Rig r;
  Dev other{0x37, KNOB}, wrong{0x36, BUTTON}, twin{0x36, KNOB};
  r.run(100);
  r.bus.plug(other);
  r.bus.plug(wrong);  // a button board jumpered onto the knob's address
  r.run(1100);
  CHECK(r.state(0x36) == State::Clash && r.said("0x36 address clash"));
  CHECK(r.said("knob 0x38 or button 0x31"));  // 0x37 is taken
  CHECK(!r.brain.chain().usable(0x36) && wrong.writes == 0);
  r.bus.unplug(wrong);
  r.run(1100);
  CHECK(r.state(0x36) == State::Online);
  r.bus.plug(twin);  // matching blocks look like one, so the person's count finds them
  r.run(1100);
  CHECK(r.state(0x36) == State::Online);
  r.brain.command("count 5");
  CHECK(r.said("Good: every block"));
  r.brain.command("count 6");
  CHECK(r.said("You have 6 blocks, but 5 answered") && r.said("free address: button 0x31 knob 0x38"));
  r.log.clear();
  r.brain.command("count x");
  CHECK(r.said("Commands:"));
}

static void testUnknown() {
  Req req{"LINK-F5", "unknown blocks are shown by address, never commanded, and don't disturb others", ""};
  Rig r;
  r.brain.load(TAP_RULE);
  Dev stray{0x44, 1234}, odd{0x3A, 1234};
  r.bus.plug(stray);
  r.bus.plug(odd);
  r.run(3000);
  CHECK(r.state(0x44) == State::Unknown && r.said("0x44 unknown block"));
  CHECK(r.state(0x3A) == State::Unknown && r.said("0x3A unknown block"));
  CHECK(stray.writes == 0 && stray.otherAsks == 0);
  CHECK(odd.writes == 0 && odd.otherAsks == 0);  // only asked what it is
  r.press(100);
  CHECK(r.light.shown == LIT);
}

static void testRegistry() {
  Req req{"LINK-A1", "every registry entry follows the schema, and broken entries are refused", ""};
  CHECK(checkRegistry(REGISTRY, TYPES).empty());
  auto refused = [](void (*spoil)(Entry&)) {
    Entry list[2] = {REGISTRY[0], REGISTRY[1]};
    spoil(list[1]);
    return !checkRegistry(list, 2).empty();
  };
  CHECK(!refused([](Entry&) {}));
  CHECK(refused([](Entry& e) { e.name = ""; }));
  CHECK(refused([](Entry& e) { e.name = nullptr; }));
  CHECK(refused([](Entry& e) { e.name = "My \"Knob\""; }));
  CHECK(refused([](Entry& e) { e.name = "button"; }));
  CHECK(refused([](Entry& e) { e.first = 0x07; }));
  CHECK(refused([](Entry& e) { e.last = 0x78; }));
  CHECK(refused([](Entry& e) { e.last = 0x35; }));
  CHECK(refused([](Entry& e) { e.first = 0x35; }));
  CHECK(refused([](Entry& e) { e.idCmdLen = 3; }));
  CHECK(refused([](Entry& e) { e.id = 0xFFFF; }));
  CHECK(refused([](Entry& e) { e.unit = ""; }));
}

static void testBus() {
  Req req{"LINK-A2", "hot-plug, clash, unknown and stuck-cable cases in one simulated session", ""};
  Rig r;
  r.brain.load(TAP_RULE);
  r.bus.devs.clear();
  r.run(1100);
  r.brain.command("list");
  CHECK(r.said("No blocks found"));
  for (Dev* d : {&r.button, &r.knob, &r.light}) {  // hot-plug, one at a time
    r.bus.plug(*d);
    r.run(1100);
    CHECK(r.state(d->addr) == State::Online);
  }
  Dev clash{0x60, BUTTON}, stray{0x50, 99};
  r.bus.plug(clash);
  r.bus.plug(stray);
  r.run(1100);
  CHECK(r.state(0x60) == State::Clash && r.state(0x50) == State::Unknown);
  int sent = clash.writes;
  r.press(1000);
  CHECK(clash.writes == sent);  // nothing is sent to clashing blocks
  r.press(100);
  r.bus.unplug(clash);
  r.bus.unplug(stray);
  r.run(1100);
  CHECK(r.state(0x60) == State::Online && r.state(0x50) == State::Empty);
  r.press(100);
  CHECK(r.light.shown == LIT);

  r.log.clear();
  r.bus.stuck = true;
  r.run(5000);
  CHECK(r.brain.chain().fault() && r.state(0x60) == State::Empty);
  int told = 0;
  for (const std::string& s : r.log) told += s.find("stuck") != std::string::npos;
  CHECK(told == 1);
  r.bus.stuck = false;
  r.run(1100);
  CHECK(!r.brain.chain().fault() && r.state(0x60) == State::Online && r.light.shown == 0);

  Rig cold;  // a clash that was there before power-on
  Dev first{0x60, BUTTON};
  cold.bus.plug(first);
  cold.run(100);
  CHECK(cold.state(0x60) == State::Clash && first.writes == 0);
}

int main() {
  testScan();
  testHotPlug();
  testRules();
  testClash();
  testUnknown();
  testRegistry();
  testBus();
  return failures ? 1 : 0;
}
