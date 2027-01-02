// Logic tests with simulated time and a simulated rover. No hardware, no test library.
#include <cstdio>
#include <string>
#include <vector>

#include "rover.h"
using namespace rover;

int failures = 0;

struct Check {  // one printed line per requirement
  const char* id;
  std::string why;
  void need(bool ok, const std::string& what) {
    if (!ok) why += (why.empty() ? "" : "; ") + what;
  }
  void done(const std::string& shown) {
    if (!why.empty()) failures++;
    printf("%s %s %s\n", why.empty() ? "PASS" : "FAIL", id, (why.empty() ? shown : why).c_str());
  }
};

struct Box { float x, y, w, h; };
struct Map {
  const char* name;
  float w, h, x, y, deg;  // room size and start pose, mm
  std::vector<Box> boxes;
};
const Map kOpen{"open", 4000, 4000, 500, 2000, 0, {}};

Settings tuned() {
  Settings s;
  s.countsPerWheelRev = 1400;
  return s;
}

// The rover body is a 140 x 120 mm rectangle turning about its axle, 45 mm behind the front.
struct Sim {
  Map map;
  Settings s;
  Rover r;
  Inputs in;
  Output out;
  float x, y, th, motorMax = 450, peak = 0, travel = 0;
  float vL = 0, vR = 0, cL = 0, cR = 0;
  bool jamLeft = false, jamRight = false, crossLeft = false, freezeDepth = false, blind = false;
  bool hit = false, drove = false;
  Sectors pending;
  uint32_t scanAt = 0;
  int noise = 0;

  explicit Sim(const Map& m, Settings set = tuned())
      : map(m), s(set), r(set), x(m.x), y(m.y), th(m.deg * 0.0174533f) {
    in.nowMs = 1000;
    in.edgeLeft = in.edgeRight = false;
    in.hardwareReady = true;
    pending = scan();
  }
  bool inBox(const Box& b, float px, float py) const {
    return px > b.x && px < b.x + b.w && py > b.y && py < b.y + b.h;
  }
  float ray(float ox, float oy, float a) const {
    const float dx = cosf(a), dy = sinf(a);
    float best = 1e6f;
    if (dx > 0) best = std::min(best, (map.w - ox) / dx);
    if (dx < 0) best = std::min(best, -ox / dx);
    if (dy > 0) best = std::min(best, (map.h - oy) / dy);
    if (dy < 0) best = std::min(best, -oy / dy);
    for (const Box& b : map.boxes) {
      const float x1 = (b.x - ox) / dx, x2 = (b.x + b.w - ox) / dx;
      const float y1 = (b.y - oy) / dy, y2 = (b.y + b.h - oy) / dy;
      const float in1 = std::max(std::min(x1, x2), std::min(y1, y2));
      const float out1 = std::min(std::max(x1, x2), std::max(y1, y2));
      if (in1 > 0 && in1 <= out1) best = std::min(best, in1);
    }
    return best;
  }
  Sectors scan() {  // full 8 x 8 frame: three rays per column, plus the floor, plus 2% noise
    int16_t mm[64];
    uint8_t st[64];
    const float ox = x + 40 * cosf(th), oy = y + 40 * sinf(th);
    for (int c = 0; c < 8; c++) {
      float wall = 1e6f;
      for (int k = -1; k <= 1 && !blind; k++) {
        const float a = ((3.5f - c) * 5.625f + k * 1.875f) * 0.0174533f;
        wall = std::min(wall, ray(ox, oy, th + a) * cosf(a));
      }
      for (int row = 0; row < 8; row++) {
        float d = wall;
        if (row >= 4) d = std::min(d, s.sensorHeightMm / tanf((row - 3.5f) * 5.625f * 0.0174533f));
        d *= 1 + 0.02f * sinf(noise++ * 1.7f);
        st[row * 8 + c] = d < 4000 ? 5 : 255;
        mm[row * 8 + c] = d < 4000 ? int16_t(d) : 0;
      }
    }
    return reduceGrid(mm, st, s);
  }
  bool contact() const {
    const float c = cosf(th), n = sinf(th);
    for (float bx : {-95.f, 45.f})
      for (float by : {-60.f, 60.f}) {
        const float px = x + bx * c - by * n, py = y + bx * n + by * c;
        if (px < 0 || py < 0 || px > map.w || py > map.h) return true;
        for (const Box& b : map.boxes)
          if (inBox(b, px, py)) return true;
      }
    for (const Box& b : map.boxes)
      for (float px : {b.x, b.x + b.w})
        for (float py : {b.y, b.y + b.h}) {
          const float fx = (px - x) * c + (py - y) * n, fy = (py - y) * c - (px - x) * n;
          if (fx > -95 && fx < 45 && fy > -60 && fy < 60) return true;
        }
    return false;
  }
  void tick(uint32_t ms = 5) {
    const float dt = ms / 1000.0f, lag = std::min(1.0f, dt / 0.08f);
    vL += ((out.enable ? out.left * motorMax : 0) - vL) * lag;
    vR += ((out.enable ? out.right * motorMax : 0) - vR) * lag;
    if (jamLeft) vL = 0;
    if (jamRight) vR = 0;
    const float v = (vL + vR) / 2;
    x += v * cosf(th) * dt;
    y += v * sinf(th) * dt;
    th += (vR - vL) / s.trackWidthMm * dt;
    travel += fabsf(v) * dt;
    peak = std::max(peak, std::max(fabsf(vL), fabsf(vR)));
    hit = hit || contact();
    const float perMm = s.countsPerWheelRev / (3.14159f * s.wheelDiameterMm);
    cL += vL * dt * perMm * (crossLeft ? -1 : 1);
    cR += vR * dt * perMm;
    in.leftCount = int32_t(cL);
    in.rightCount = int32_t(cR);
    in.nowMs += ms;
    if (!freezeDepth && in.nowMs - scanAt >= 65) {  // 15 frames a second, one frame late
      scanAt = in.depthAtMs = in.nowMs;
      in.depth = pending;
      pending = scan();
    }
    out = r.step(in);
    drove = drove || r.state() == State::Drive;
  }
  void run(uint32_t ms) { for (uint32_t t = 0; t < ms; t += 5) tick(); }
  void press() {
    in.startDown = false; run(50);
    in.startDown = true; run(50);
    in.startDown = false;
  }
  bool until(State want, uint32_t ms = 10000) {
    for (uint32_t t = 0; t < ms && r.state() != want; t += 5) tick();
    return r.state() == want;
  }
  bool still() const { return out.left == 0 && out.right == 0; }
  // Milliseconds until both motors are commanded off.
  uint32_t stopTime(uint32_t limit = 2000) {
    const uint32_t t0 = in.nowMs;
    do tick(); while (!still() && in.nowMs - t0 < limit);
    return in.nowMs - t0;
  }
};

bool reach(Sim& sim, State want) {  // through real inputs, never by setting the state
  if (want == State::Wait) { sim.run(100); return sim.r.state() == want; }
  sim.press();
  if (want == State::Fault) {
    if (!sim.until(State::Drive)) return false;
    sim.jamLeft = true;
  }
  return sim.until(want);
}

void testEdge() {
  Check a2{"ATLAS-A2", ""}, f1{"ATLAS-F1", ""}, f2{"ATLAS-F2", ""};
  const State states[] = {State::Wait, State::Glance, State::Turn, State::Center, State::Drive, State::Fault};
  for (State st : states)
    for (int which = 1; which <= 3; which++) {
      const std::string at = "state " + std::to_string(int(st)) + " edge " + std::to_string(which);
      Sim sim(kOpen);
      a2.need(reach(sim, st), at + " not reached");
      if (st == State::Turn || st == State::Center || st == State::Drive) {
        sim.run(50);
        a2.need(sim.r.state() == st && !sim.still(), at + " was not moving first");
      }
      sim.in.edgeLeft = which & 1;
      sim.in.edgeRight = which & 2;
      sim.in.startDown = true;  // Start and the edge together: the edge must win
      sim.tick();
      a2.need(sim.r.state() == State::Edge && sim.still(), at + " did not stop in one step");
      for (int i = 0; i < 200; i++) {
        if (i % 20 == 0) sim.in.startDown = !sim.in.startDown;
        sim.tick();
        f1.need(sim.still() && sim.r.state() == State::Edge, at + " left the edge stop");
      }
      f1.need(!sim.out.enable, at + " driver still on");
      sim.in.edgeLeft = sim.in.edgeRight = sim.in.startDown = sim.jamLeft = false;
      sim.run(1000);
      f1.need(sim.still(), at + " moved by itself after the edge cleared");
      sim.press();
      f1.need(sim.until(State::Drive), at + " would not restart");
    }
  a2.done("left, right and both edges stop all 6 other states in one step, even with Start pressed");

  f1.need(edgeSeen(99, 100, 900) && edgeSeen(901, 100, 900), "out-of-range reading accepted");
  f1.need(!edgeSeen(100, 100, 900) && !edgeSeen(900, 100, 900), "floor reading refused");
  f1.need(edgeSeen(0, 0, 0) && edgeSeen(500, 900, 100), "uncalibrated sensor trusted");
  f1.done("edge stop holds against Start, needs a new press, and bad readings count as edges");

  Sim sim(kOpen);
  f2.need(reach(sim, State::Drive), "never drove");
  sim.run(300);
  sim.in.edgeLeft = true;  // a single 5 ms sample is enough
  const uint32_t took = sim.stopTime();
  sim.in.edgeLeft = false;
  sim.run(100);
  f2.need(took <= 5 && sim.still(), "took " + std::to_string(took) + " ms");
  Watchdog dog(kLateMs);  // the control task hangs just as the edge appears
  dog.feed(1000);
  uint32_t t = 1000;
  while (!dog.expired(t) && t < 2000) t += 20;
  f2.need(t - 1000 <= 100, "backstop too slow");
  f2.done("off command in " + std::to_string(took) + " ms, or " + std::to_string(t - 1000) +
          " ms through the backstop (logic time only)");
}

void testStallAndWatchdog() {
  Check a3{"ATLAS-A3", ""}, f3{"ATLAS-F3", ""};
  for (State st : {State::Drive, State::Turn})
    for (int fault = 0; fault < 3; fault++) {
      const std::string at = "state " + std::to_string(int(st)) + " wheel fault " + std::to_string(fault);
      Sim sim(kOpen);
      f3.need(reach(sim, st), at + " not reached");
      sim.run(100);
      (fault == 0 ? sim.jamLeft : fault == 1 ? sim.jamRight : sim.crossLeft) = true;
      const uint32_t took = sim.stopTime();
      f3.need(took >= 300 && took <= 500, at + " stopped after " + std::to_string(took) + " ms");
      f3.need(sim.r.fault() == Fault::Stall, at + " wrong fault");
      sim.jamLeft = sim.jamRight = false;
      sim.run(2000);
      f3.need(sim.still() && !sim.out.enable, at + " restarted by itself");
    }
  f3.done("jammed or reversed wheels cut power within 0.5 s and stay off until Start");

  Sim brief(kOpen);
  a3.need(reach(brief, State::Drive), "never drove");
  brief.run(300);
  brief.jamLeft = true; brief.run(200); brief.jamLeft = false; brief.run(500);
  a3.need(brief.r.state() == State::Drive, "a 0.2 s drag tripped the stall");
  brief.tick(200);  // control loop hung, then came back
  a3.need(brief.still() && brief.r.fault() == Fault::Late, "late control step ignored");
  brief.run(2000);
  a3.need(brief.still(), "moved again after a hang");

  Sim lost(kOpen);
  a3.need(reach(lost, State::Drive), "never drove");
  lost.freezeDepth = true;
  const uint32_t took = lost.stopTime();
  a3.need(took <= 310 && lost.r.fault() == Fault::Depth, "kept driving with no depth data");

  Watchdog dog(50);
  a3.need(dog.expired(0), "unfed watchdog looked healthy");
  dog.feed(0xFFFFFFF0u);
  a3.need(!dog.expired(0xFFFFFFF0u + 50) && dog.expired(0xFFFFFFF0u + 51), "wrong limit at timer wrap");
  dog.feed(100);
  a3.need(!dog.expired(99), "clock skew tripped it");

  Sim reset(kOpen);  // a fresh start, as after a watchdog reset, with Start held down
  reset.in.startDown = true;
  reset.run(5000);
  a3.need(reset.peak == 0 && !reset.out.enable, "moved after a reset");
  a3.done("stall limits, hung loop, lost depth data, timer wrap and restart all leave motors off");
}

void testSpeed() {
  Check f4{"ATLAS-F4", ""};
  Settings fast = tuned();
  fast.cruiseMmS = 5000;
  Sim sim(kOpen, fast);
  sim.motorMax = 1000;  // a motor that could do 1 m/s
  f4.need(reach(sim, State::Drive), "never drove");
  sim.run(6000);
  f4.need(sim.peak > 200, "never got up to speed");
  f4.need(sim.peak <= 300, "reached " + std::to_string(sim.peak));
  Wheel w;  // pushed downhill at 350 mm/s
  float duty = 1;
  for (int i = 0; i < 100; i++) duty = w.step(270, 350 * 0.005f, 0.005f);
  f4.need(duty == 0, "kept driving above the cap");
  f4.done("peak " + std::to_string(int(sim.peak)) + " mm/s with 5000 requested and a 1000 mm/s motor");
}

void testGrid() {
  Check f5{"ATLAS-F5", ""};
  Settings s = tuned();
  int16_t mm[64];
  uint8_t st[64];
  auto floorOnly = [&] {
    for (int i = 0; i < 64; i++) {
      const int row = i / 8;
      mm[i] = row < 4 ? 0 : int16_t(55 / tanf((row - 3.5f) * 5.625f * 0.0174533f));
      st[i] = row < 4 ? 255 : 5;
    }
  };
  auto put = [&](int row, int col, int d) { mm[row * 8 + col] = int16_t(d); st[row * 8 + col] = 5; };
  auto is = [&](int l, int c, int r, const char* what) {
    const Sectors g = reduceGrid(mm, st, s);
    f5.need(g.left == l && g.center == c && g.right == r, what);
  };
  floorOnly(); is(4000, 4000, 4000, "floor seen as an obstacle");
  put(1, 2, 500); put(2, 0, 700); put(1, 3, 900); put(1, 5, 1200);
  is(500, 900, 1200, "wrong sector or not the nearest");
  s.flipColumns = true; is(1200, 900, 500, "column flip wrong"); s.flipColumns = false;
  floorOnly(); put(7, 4, 60); is(4000, 60, 4000, "low object missed");
  floorOnly(); put(0, 7, -5); is(4000, 4000, 20, "below-range reading not treated as close");
  floorOnly(); put(0, 0, 300); st[0] = 0; is(4000, 4000, 4000, "invalid zone used");
  for (auto& v : st) v = 255;
  is(0, 0, 0, "no data looked clear");
  f5.done("nearest valid zone per side, floor ignored, missing data reads as blocked");
}

void testExplore() {
  Check f6{"ATLAS-F6", ""}, a1{"ATLAS-A1", ""};
  for (int side : {1, -1}) {  // a box ahead, covering one side of the view
    Map m = kOpen;
    m.boxes = {side > 0 ? Box{1500, 1600, 300, 420} : Box{1500, 1980, 300, 420}};
    Sim sim(m);
    sim.in.depth = side > 0 ? Sectors{2000, 300, 300} : Sectors{300, 300, 2000};
    sim.freezeDepth = true;
    sim.in.startDown = false; sim.run(50);
    sim.in.startDown = true;
    for (int i = 0; i < 20 && sim.r.state() != State::Glance; i++) {
      sim.in.depthAtMs = sim.in.nowMs;
      sim.tick();
    }
    f6.need(sim.r.state() == State::Glance && sim.still(), "no glance before turning");
    f6.need(sim.r.eye().gaze == side, "looked the wrong way");
    sim.freezeDepth = false;
    const float before = sim.th;
    f6.need(sim.until(State::Turn), "never turned");
    sim.run(200);
    f6.need((sim.th - before) * side > 0.05f, "turned away from the clearest side");
  }
  Sim boxed({"boxed in", 400, 400, 200, 200, 0, {}});
  boxed.press();
  f6.need(boxed.until(State::Fault, 30000) && boxed.r.fault() == Fault::NoPath, "spun forever when boxed in");
  f6.done("glances, then turns to the clearest side both ways, and gives up when boxed in");

  const std::vector<Map> maps = {
      {"empty room", 2000, 2000, 1000, 1000, 20, {}},
      {"small desk", 1500, 1000, 500, 500, 70, {}},
      {"hall", 3000, 1000, 400, 500, 5, {}},
      {"center block", 2400, 2400, 500, 500, 30, {{1000, 1000, 400, 400}}},
      {"four blocks", 3000, 3000, 1500, 1500, 10,
       {{700, 700, 200, 200}, {2100, 700, 200, 200}, {700, 2100, 200, 200}, {2100, 2100, 200, 200}}},
      {"L room", 2600, 2600, 600, 600, 45, {{1300, 1300, 1300, 1300}}},
      {"table legs", 2600, 2200, 1300, 1100, 33,
       {{600, 500, 40, 40}, {1960, 500, 40, 40}, {600, 1660, 40, 40}, {1960, 1660, 40, 40}}},
      {"slalom", 3600, 1800, 400, 900, 0,
       {{1000, 0, 100, 800}, {1900, 1000, 100, 800}, {2800, 0, 100, 800}}},
      {"dead end", 2800, 1800, 500, 900, 0, {{1400, 300, 900, 100}, {1400, 1400, 900, 100}, {2200, 400, 100, 1000}}},
      {"clutter", 3000, 2400, 400, 400, 60,
       {{900, 300, 150, 90}, {1700, 600, 80, 300}, {600, 1300, 200, 120}, {1500, 1500, 120, 120}, {2300, 1700, 250, 60}}},
  };
  float total = 0;
  for (const Map& base : maps)
    for (int turn = 0; turn < 8; turn++) {  // eight starting headings each
      Map m = base;
      m.deg += turn * 45;
      Sim sim(m);
      sim.press();
      sim.run(120000);
      const std::string at = std::string(m.name) + " heading " + std::to_string(int(m.deg));
      a1.need(!sim.hit, at + " touched a wall");
      a1.need(sim.r.running(), at + " stopped: " + sim.r.label());
      a1.need(sim.travel > 1500, at + " barely moved");
      total += sim.travel;
    }
  Sim blind(maps[0]);  // proves the simulator can see a crash
  blind.blind = true;
  blind.pending = blind.scan();
  blind.press();
  blind.run(30000);
  a1.need(blind.hit, "a blinded rover did not register a crash");
  a1.done("no contact on 10 maps x 8 headings x 2 min, " + std::to_string(int(total / 1000)) +
          " m in all; a blinded rover does crash");
}

void testStart() {
  Check f7{"ATLAS-F7", ""};
  Sim sim(kOpen);
  sim.run(10000);
  f7.need(sim.peak == 0 && !sim.out.enable, "moved without Start");
  sim.in.startDown = true; sim.run(10); sim.in.startDown = false; sim.run(1000);
  f7.need(sim.r.state() == State::Wait, "a 10 ms bounce started it");
  sim.press();
  f7.need(sim.until(State::Drive), "Start did nothing");
  sim.press();
  f7.need(sim.r.state() == State::Wait && sim.still(), "a second press did not stop it");
  Sim unset(kOpen, Settings{});  // encoder counts never measured
  unset.press(); unset.run(1000);
  f7.need(unset.peak == 0 && unset.r.fault() == Fault::Setup, "started without calibration");
  Sim nopins(kOpen);
  nopins.in.hardwareReady = false;
  nopins.press(); nopins.run(1000);
  f7.need(nopins.peak == 0 && nopins.r.fault() == Fault::Setup, "started with pins missing");
  f7.done("still for 10 s, ignores bounce, starts and stops on a press, refuses an unfinished setup");
}

int main() {
  testEdge();
  testStallAndWatchdog();
  testSpeed();
  testGrid();
  testExplore();
  testStart();
  return failures ? 1 : 0;
}
