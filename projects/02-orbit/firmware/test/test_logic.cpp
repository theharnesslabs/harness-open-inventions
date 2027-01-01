// Tests of the logic, with simulated time and a fake Bluetooth link. No hardware is involved.
#include <cstdio>
#include <deque>
#include <vector>
#include "config.example.h"
#include "orbit.h"

static bool any_failed = false;
static std::string why;
#define CHECK(c) \
  do { if (!(c) && why.empty()) why = "line " + std::to_string(__LINE__) + ": " #c; } while (0)

static void report(const char* id, const char* shown) {
  if (why.empty()) std::printf("PASS %s %s\n", id, shown);
  else std::printf("FAIL %s %s\n", id, why.c_str());
  any_failed |= !why.empty();
  why.clear();
}

using Keys = std::vector<uint16_t>;
using Done = std::vector<std::pair<Action, int>>;

// Stands in for the radio, the computer and the companion app.
struct FakeBluetooth : Link {
  bool linked = true, app_running = false, lose_actions = false, app_works = true;
  int refuse_sends = 0;
  Keys reports;
  Done done;
  std::deque<Packet> to_dial;
  CompanionApp app{[this](Action a, int v) {
    if (app_works) done.push_back({a, v});
    return app_works;
  }};
  bool ready() const override { return linked; }
  bool sendKey(uint16_t usage) override {
    if (refuse_sends > 0) return refuse_sends--, false;
    reports.push_back(usage);
    return true;
  }
  bool sendApp(const Packet& p) override {
    Packet reply;
    if (app_running && !lose_actions && app.onNotify(p.data(), p.size(), reply))
      to_dial.push_back(reply);
    return true;
  }
  Keys presses() const {
    Keys k;
    for (uint16_t r : reports) if (r) k.push_back(r);
    return k;
  }
};

struct Rig {
  Settings settings;
  FakeBluetooth bt;
  Orbit orbit;
  Touch touch;
  uint32_t now = 100000;
  explicit Rig(const Settings& s = kSettings) : settings(s), orbit(settings, bt) {}
  void run(int ms) {
    while (ms--) {
      now++;
      if (bt.app_running && now % 2000 == 0) bt.to_dial.push_back(bt.app.hello());
      for (; !bt.to_dial.empty(); bt.to_dial.pop_front())
        if (bt.linked) orbit.heard(bt.to_dial.front().data(), 4, now);
      orbit.tick(now);
    }
  }
  void startApp() {
    bt.app_running = true;
    bt.to_dial.push_back(bt.app.hello());
    run(1);
  }
  void drag(int x0, int y0, int x1, int y1, int ms) {
    touch.update(Read::Down, x0, y0, now);
    run(ms);
    touch.update(Read::Down, x1, y1, now);
    const Gesture g = touch.update(Read::Up, 0, 0, now);
    orbit.gesture(g, touch.x(), touch.y(), now);
  }
  void tap(int x, int y) { drag(x, y, x, y, 60); run(120); }
  void swipeLeft() { drag(260, 180, 100, 185, 150); }
  void swipeRight() { drag(100, 180, 260, 185, 150); }
  bool in(const char* mode) const { return !std::strcmp(orbit.view().mode, mode); }
  bool says(const char* status) const { return !std::strcmp(orbit.view().status, status); }
};

static void testKnob() {
  Knob knob;
  std::vector<int> out;
  auto hold = [&](bool cw, bool ccw, int ms) {
    while (ms--) if (int c = knob.sample(cw, ccw)) out.push_back(c);
  };
  auto click = [&](int dir, int low, int high) {
    hold(dir < 0, dir > 0, low);
    hold(true, true, high);
  };
  hold(false, true, 50);  // held at power-on: not a click
  hold(true, true, 5);
  CHECK(out.empty());
  for (int i = 0; i < 200; i++) click(1, 2, 2);  // 250 clicks a second
  CHECK(out == std::vector<int>(200, 1));
  out.clear();
  for (int i = 0; i < 200; i++) click(-1, 2, 2);
  CHECK(out == std::vector<int>(200, -1));
  out.clear();
  for (int dir : {1, 1, -1, 1, -1, -1}) click(dir, 3, 2);
  CHECK((out == std::vector<int>{1, 1, -1, 1, -1, -1}));
  out.clear();
  hold(false, true, 3);  // reversed before the first contact let go
  hold(false, false, 3);
  hold(true, false, 3);
  hold(true, true, 3);
  CHECK((out == std::vector<int>{1, -1}));
  out.clear();
  for (int i = 0; i < 6; i++) hold(i % 2, true, 1);  // bounce, then a long hold, then bounce
  hold(false, true, 500);
  for (int i = 0; i < 6; i++) hold(i % 2, true, 1);
  hold(true, true, 5);
  CHECK(out == std::vector<int>{1});
  out.clear();
  hold(true, false, 1);  // a 1 ms spike
  hold(true, true, 5);
  CHECK(out.empty());
  report("ORBIT-A1", "fast turns, reversals, overlap, bounce, spikes and a stuck contact decode right");
}

static void testSchema() {
  CHECK(validate(kSettings).empty());
  const Settings d;  // the built-in defaults must match config.example.h
  CHECK(std::string(d.device_name) == kSettings.device_name);
  CHECK(d.screen_percent == kSettings.screen_percent && d.reverse_knob == kSettings.reverse_knob);
  CHECK(!std::memcmp(d.refused_buzz, kSettings.refused_buzz, sizeof d.refused_buzz));
  for (int i = 0; i < kModes; i++)
    CHECK(d.modes[i].color == kSettings.modes[i].color &&
          !std::memcmp(d.modes[i].buzz, kSettings.modes[i].buzz, kBuzzSteps));
  for (int i = 0; i < kMaxZones; i++)
    CHECK(d.zones[i].center_deg == kSettings.zones[i].center_deg &&
          d.zones[i].width_deg == kSettings.zones[i].width_deg &&
          d.zones[i].slot == kSettings.zones[i].slot);
  auto bad = [](void (*change)(Settings&), const char* expected) {
    Settings s = kSettings;
    change(s);
    return validate(s).find(expected) != std::string::npos;
  };
  CHECK(bad([](Settings& s) { s.device_name = nullptr; }, "device_name"));
  CHECK(bad([](Settings& s) { s.device_name = "nineteen characters"; }, "device_name"));
  CHECK(bad([](Settings& s) { s.screen_percent = 101; }, "screen_percent"));
  CHECK(bad([](Settings& s) { s.refused_buzz[0] = 0; }, "refused_buzz"));
  CHECK(bad([](Settings& s) { s.modes[1].color = 0x1000000; }, "mode 2: color"));
  CHECK(bad([](Settings& s) { s.modes[1].color = s.modes[0].color; }, "color is already used"));
  CHECK(bad([](Settings& s) { s.modes[2].buzz[0] = 124; }, "mode 3: buzz effect"));
  CHECK(bad([](Settings& s) { s.modes[0].buzz[2] = 5; }, "gap"));
  CHECK(bad([](Settings& s) { s.modes[1].buzz[0] = s.modes[0].buzz[0]; }, "buzz is already used"));
  CHECK(bad([](Settings& s) { s.zones[0].center_deg = 360; }, "zone 1: center_deg"));
  CHECK(bad([](Settings& s) { s.zones[1].width_deg = -5; }, "zone 2: width_deg"));
  CHECK(bad([](Settings& s) { s.zones[1].slot = Slot::None; }, "slot"));
  CHECK(bad([](Settings& s) { s.zones[1].center_deg = 330; }, "overlaps"));  // across the top
  CHECK(bad([](Settings& s) { for (Zone& z : s.zones) z.width_deg = 0; }, "at least one"));
  Settings broken = kSettings;
  broken.screen_percent = 0;
  Rig r(broken);
  r.orbit.turn(3);
  r.tap(180, 180);
  CHECK(r.bt.reports.empty());
  CHECK(r.says("Check orbit_config.h"));
  report("ORBIT-A2", "the example passes, each bad field is named, and a bad config sends nothing");
}

static void testMusic() {
  Rig r;  // the companion app is not running
  r.orbit.turn(2);
  r.run(1);
  CHECK(r.bt.reports == Keys{kKeyVolumeUp});  // leaves on the next tick
  r.run(100);
  CHECK((r.bt.reports == Keys{kKeyVolumeUp, 0, kKeyVolumeUp, 0}));
  r.bt.reports.clear();
  r.orbit.turn(-1);
  r.run(50);
  r.tap(180, 180);  // middle
  r.tap(180, 20);   // top landmark
  r.tap(340, 180);  // right
  r.tap(20, 180);   // left
  r.tap(180, 340);  // bottom: no landmark there
  CHECK((r.bt.presses() ==
         Keys{kKeyVolumeDown, kKeyPlayPause, kKeyPlayPause, kKeyNext, kKeyPrevious}));
  CHECK(r.bt.reports.back() == 0);
  r.bt.reports.clear();
  for (int i = 0; i < 100; i++) r.orbit.turn(1000);  // a wild spin is limited
  r.run(1000);
  CHECK(r.bt.presses().size() == size_t(kMaxTurn));
  r.bt.reports.clear();
  r.orbit.turn(1);
  r.run(1);
  r.bt.refuse_sends = 20;  // radio busy just when the key should be released
  r.run(100);
  CHECK((r.bt.reports == Keys{kKeyVolumeUp, 0}));
  report("ORBIT-F1", "volume, play/pause, next and previous are pressed and always released (logic only)");

  CHECK(r.says("Ready"));
  r.orbit.turn(1);
  r.run(50);
  CHECK(r.bt.presses().size() == 2);
  CHECK(r.bt.done.empty());
  r.swipeLeft();
  CHECK(r.says("Open companion app"));
  report("ORBIT-F5", "Music works with no companion app; only Light and AI ask for it");
}

static void testModes() {
  Rig r;
  Buzz b{};
  r.run(5000);
  CHECK(!r.orbit.takeBuzz(b));  // nothing vibrates by itself
  CHECK(r.in("Music"));
  r.swipeLeft();
  CHECK(r.in("Light"));
  r.orbit.turn(3);
  r.run(100);
  CHECK(r.bt.reports.empty());  // Light never touches the volume
  r.swipeLeft();
  CHECK(r.in("AI"));
  r.swipeLeft();
  CHECK(r.in("Music"));
  r.swipeRight();
  CHECK(r.in("AI"));
  r.drag(180, 80, 190, 280, 150);   // vertical
  r.drag(260, 180, 100, 180, 2000);  // slow
  r.drag(200, 180, 150, 180, 150);  // short
  CHECK(r.in("AI"));
  Touch t;  // the chip stops answering in mid-touch
  t.update(Read::Down, 180, 180, 0);
  for (int i = 1; i <= 5; i++) t.update(Read::Failed, 0, 0, i * 10);
  CHECK(t.update(Read::Up, 0, 0, 60) == Gesture::None);
  int x = -1, y = -1;
  const uint8_t good[5] = {1, 0x81, 0x04, 0x00, 0x14}, off[5] = {1, 0x0F, 0xFF, 0, 0};
  const uint8_t idle[5] = {255, 255, 255, 255, 255};
  CHECK(decodeTouch(good, x, y) == Read::Down && x == 260 && y == 20);
  CHECK(decodeTouch(off, x, y) == Read::Failed && decodeTouch(idle, x, y) == Read::Failed);
  report("ORBIT-F2", "swipes change mode both ways; other drags and bad touch data do not");

  Settings s = kSettings;
  s.modes[1] = {0x123456, {9, 8, 0, 0}};
  Rig c(s);
  CHECK(c.orbit.view().color == s.modes[0].color);
  c.swipeLeft();
  CHECK(c.orbit.view().color == 0x123456);
  CHECK(c.orbit.takeBuzz(b) && (b == Buzz{9, 8, 0, 0}));
  CHECK(!c.orbit.takeBuzz(b));  // once only
  c.tap(180, 180);              // no app: refused
  CHECK(c.orbit.takeBuzz(b) && b[0] == s.refused_buzz[0]);
  report("ORBIT-F3", "color and vibration follow the config, and nothing vibrates at start");
}

static void testReconnect() {
  Reconnect rc;
  uint32_t now = 0xFFFFF000u;  // the millisecond clock wraps during this test
  CHECK(rc.tick(now, false, false, false) == LinkStep::Advertise);
  CHECK(rc.tick(now += 10, false, false, true) == LinkStep::None);
  CHECK(rc.tick(now += 10, true, true, false) == LinkStep::None);
  CHECK(rc.tick(now += 100000, true, true, false) == LinkStep::None);
  CHECK(rc.tick(now += 1, false, false, false) == LinkStep::Advertise);  // at once
  int tries = 0;
  for (int i = 0; i < 12 * 3600 * 10; i++)  // a night asleep, with every start failing
    tries += rc.tick(now += 100, false, false, false) == LinkStep::Advertise;
  CHECK(tries == 12 * 3600 * 2);
  rc.tick(now += 1, true, false, false);  // connects but never pairs
  CHECK(rc.tick(now += 59999, true, false, false) == LinkStep::None);
  CHECK(rc.tick(now += 1, true, false, false) == LinkStep::Drop);

  Rig r;
  r.orbit.turn(10);
  r.run(1);
  r.bt.linked = false;  // the computer sleeps with clicks still waiting
  r.run(10);
  r.orbit.turn(5);
  r.tap(180, 180);
  CHECK(r.says("Waiting for computer"));
  r.bt.reports.clear();
  r.bt.linked = true;
  r.run(1000);
  CHECK(r.bt.reports.empty());  // nothing old is replayed
  r.orbit.turn(1);
  r.run(20);
  CHECK((r.bt.reports == Keys{kKeyVolumeUp, 0}));
  report("ORBIT-F4", "advertises at once after a drop, never gives up, replays nothing (logic only)");
}

static void testCompanion() {
  Rig r;
  r.startApp();
  r.bt.app.level = 40;
  r.swipeLeft();
  r.orbit.turn(2);
  r.orbit.turn(1);
  r.run(100);
  r.orbit.turn(-4);
  r.run(100);
  r.tap(180, 20);
  r.tap(340, 180);
  r.tap(20, 180);
  CHECK((r.bt.done == Done{{Action::LightLevel, 3}, {Action::LightLevel, -4},
                           {Action::LightToggle, 0}, {Action::LightNextScene, 0},
                           {Action::LightPreviousScene, 0}}));
  CHECK(r.orbit.view().level == 40);
  r.bt.done.clear();
  r.swipeLeft();
  r.orbit.turn(1);
  r.run(100);
  r.tap(180, 180);
  r.tap(340, 180);
  r.tap(20, 180);
  CHECK((r.bt.done == Done{{Action::AiScroll, 1}, {Action::AiOpen, 0}, {Action::AiAccept, 0},
                           {Action::AiReject, 0}}));
  CHECK(r.bt.reports.empty() && r.says("Ready"));

  r.bt.app_works = false;
  r.tap(180, 180);
  CHECK(r.says("App couldn't do it"));
  r.bt.app_works = true;
  r.tap(180, 180);
  CHECK(r.says("Ready"));
  r.bt.lose_actions = true;
  r.tap(180, 180);
  r.run(1100);
  CHECK(r.says("No answer from app"));
  r.bt.lose_actions = false;

  r.bt.done.clear();
  r.bt.app_running = false;  // the app quits; the computer stays connected
  r.run(6100);
  CHECK(r.says("Open companion app"));
  r.tap(340, 180);
  r.startApp();
  r.run(200);
  CHECK(r.bt.done.empty() && r.says("Ready"));  // the old Accept is not sent late
  r.orbit.turn(5);
  r.bt.linked = false;  // the link drops before it is sent
  r.run(50);
  r.bt.linked = true;
  r.startApp();
  r.run(200);
  CHECK(r.bt.done.empty());

  Packet reply;
  const Packet bad[] = {{2, 1, 2, 0}, {1, 1, 0, 0}, {1, 1, 99, 0}, {1, 1, 1, 0},
                        {1, 1, 1, 21}, {1, 1, 1, 0x80}, {1, 1, 2, 1}};
  for (const Packet& p : bad) CHECK(!r.bt.app.onNotify(p.data(), 4, reply));
  const Packet good = {1, 7, 2, 0};
  CHECK(!r.bt.app.onNotify(good.data(), 3, reply) && r.bt.done.empty());
  CHECK(r.bt.app.onNotify(good.data(), 4, reply) && reply[1] == 7 && r.bt.done.size() == 1);

  Rig silent;  // bad replies must not count as an app
  const Packet wrong[] = {{2, 0, 0, 0}, {1, 0, 3, 0}, {1, 0, 0, 101}};
  for (const Packet& p : wrong) silent.orbit.heard(p.data(), 4, silent.now);
  silent.orbit.heard(good.data(), 0, silent.now);
  silent.swipeLeft();
  CHECK(silent.says("Open companion app"));
  report("ORBIT-A3", "all 8 actions, failures, silence, app exit, link loss and bad packets, on a fake link");
}

int main() {
  testKnob();
  testSchema();
  testMusic();
  testModes();
  testReconnect();
  testCompanion();
  return any_failed ? 1 : 0;
}
