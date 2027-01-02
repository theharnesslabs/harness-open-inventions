// Logic tests. Time is simulated, one tick per millisecond.
#include "forma.h"

#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace forma;

static const char* why = nullptr;  // first failure in the current test
static int failures = 0;

#define CHECK(cond, message) \
  do { if (!(cond) && !why) why = message; } while (0)

static void report(const char* id, const char* shown) {
  std::printf("%s %s %s\n", why ? "FAIL" : "PASS", id, why ? why : shown);
  if (why) ++failures;
  why = nullptr;
}

static const Power kStrip8W{8.0f, 0.5f, 5.0f};

// A lamp on a simulated bench.
struct Bench {
  Lamp lamp;
  uint32_t now;
  int phase = 0;  // quadrature position
  bool pressed = false;
  uint32_t duty = 0, peak = 0;
  int saves = 0, savedStep = 0;

  explicit Bench(int saved, uint32_t start = 1000, Power p = kStrip8W) : lamp(p, 2), now(start) {
    lamp.begin(saved, a(), b());
  }
  bool a() const { return (phase & 3) >= 2; }
  bool b() const { return (phase & 3) == 1 || (phase & 3) == 2; }
  void run(uint32_t ms) {
    while (ms--) {
      ++now;
      duty = lamp.tick(now, a(), b(), pressed);
      if (duty > peak) peak = duty;
      if (int s = lamp.takeSave(now)) { ++saves; savedStep = s; }
    }
  }
  void turn(int clicks) {
    const int dir = clicks > 0 ? 1 : -1;
    for (int i = 0; i < clicks * dir * 2; ++i) { phase += dir; run(5); }
  }
  // The first 30 ms let the lamp see the switch released, which it requires after boot.
  void press() { run(30); pressed = true; run(40); pressed = false; run(40); }
};

static void testCurveAndCap() {
  CHECK(curve(0) == 0 && curve(1) == 1, "curve ends are not 0 and 1");
  CHECK(std::fabs(curve(0.5f) - 0.1842f) < 0.001f, "half level is not 18.4% light");
  CHECK(curve(-1) == 0 && curve(2) == 1 && curve(NAN) == 0, "curve accepts bad input");
  for (int i = 1; i <= 1000; ++i)
    CHECK(curve(i / 1000.0f) > curve((i - 1) / 1000.0f), "curve is not rising");

  const uint32_t cap = maxDuty(kStrip8W);  // (4.5 - 0.5) / 8 = half
  CHECK(cap >= 4090 && cap <= 4096, "8 W strip is not capped at half duty");
  CHECK(maxDuty({2.0f, 0.5f, 5.0f}) == kPwmPeriod - 2, "small strip should reach the ceiling");
  const float inf = std::numeric_limits<float>::infinity();
  for (float bad : {0.0f, -1.0f, NAN, inf}) {
    CHECK(maxDuty({bad, 0.5f, 5.0f}) == 0, "bad strip watts gives light");
    CHECK(maxDuty({8.0f, bad, 5.0f}) == 0, "bad electronics watts gives light");
    CHECK(maxDuty({8.0f, 0.5f, bad}) == 0, "bad limit gives light");
  }
  CHECK(maxDuty({8.0f, 6.0f, 5.0f}) == 0, "electronics over budget still gives light");
  report("FORMA-A1", "curve values, edges and bad input; cap arithmetic and bad settings");
}

static void testSmoothPwm() {
  CHECK(kPwmHz > 1000, "PWM is not above 1 kHz");
  CHECK(kPwmHz * static_cast<uint64_t>(kPwmPeriod) <= 80000000u, "timer can't reach this");
  const uint32_t cap = maxDuty({30.0f, 0.5f, 5.0f});  // the coarsest likely case
  for (int s = 1; s <= kSteps; ++s)
    CHECK(dutyFor(levelForStep(s), cap) > (s > 1 ? dutyFor(levelForStep(s - 1), cap) : 0),
          "two knob steps look the same");

  Bench t(15);
  t.press();
  t.run(600);
  const uint32_t before = t.duty;
  ++t.phase; t.run(5);
  ++t.phase;
  uint32_t last = t.duty;
  for (int i = 0; i < 150; ++i) {
    t.run(1);
    CHECK(t.duty >= last && t.duty - last <= 5, "a click jumps instead of gliding");
    last = t.duty;
  }
  CHECK(t.lamp.step() == 16 && t.duty > before, "one click is not one step");
  t.turn(-60);
  t.run(200);
  CHECK(t.lamp.step() == 1 && t.duty > 0, "dimming should stop at the lowest lit step");
  for (int i = 0; i < 50; ++i) { t.phase ^= 1; t.run(1); }
  CHECK(t.lamp.step() == 1, "contact bounce or a broken wire moved the brightness");
  t.turn(60);
  t.run(200);
  CHECK(t.lamp.step() == kSteps && t.duty == t.lamp.cap(), "does not stop at full");

  Knob four(4);
  four.begin(false, false);
  CHECK(four.update(false, true) + four.update(true, true) + four.update(true, false) == 0 &&
        four.update(false, false) == 1, "4-edge encoder miscounts");
  report("FORMA-F1", "5 kHz setting, distinct steps, gliding clicks, bounce ignored");
}

static void testMemory() {
  Bench t(10);
  t.press();
  t.turn(5);
  t.run(1500);
  CHECK(t.saves == 0, "saved before the knob rested");
  t.run(1000);
  CHECK(t.saves == 1 && t.savedStep == 15, "did not save step 15 once");
  t.run(10000);
  t.press();
  t.press();
  t.run(5000);
  CHECK(t.saves == 1, "saved again without a change");

  Bench again(t.savedStep);
  again.press();
  again.run(600);
  CHECK(again.lamp.step() == 15 && again.duty == t.duty, "brightness differs after restart");
  again.press();
  again.run(300);
  again.turn(4);
  CHECK(again.duty == 0 && again.lamp.step() == 15, "knob acts while off");

  for (int bad : {0, -3, kSteps + 1, 255})
    CHECK(Bench(bad).lamp.step() == kDefaultStep, "bad stored value was used");
  report("FORMA-F2", "saves once after 2 s, restores it, rejects bad stored values");
}

static void testFadeIn() {
  for (uint32_t start : {1000u, 0xFFFFFF00u}) {  // the second wraps millis() mid-fade
    Bench t(kSteps, start);
    t.run(30);
    t.pressed = true;
    int guard = 0;
    while (!t.lamp.on() && ++guard < 100) t.run(1);
    CHECK(t.lamp.on(), "press did not turn it on");
    const uint32_t full = t.lamp.cap();
    uint32_t last = t.duty;
    CHECK(last == 0, "fade does not start dark");
    for (int ms = 1; ms <= 500; ++ms) {
      t.run(1);
      CHECK(t.duty >= last && t.duty - last <= full / 100, "fade is not smooth");
      if (ms == 250) CHECK(t.duty > full / 10 && t.duty < full / 2, "odd halfway value");
      if (ms == 499) CHECK(t.duty < full, "fade ends early");
      last = t.duty;
    }
    CHECK(t.duty == full, "fade is not done at 500 ms");
    t.run(1000);
    CHECK(t.lamp.on() && t.duty == full, "holding the button changed the light");
  }
  Glide g;
  g.to(1.0f, 100, 500);
  g.update(700);
  CHECK(g.update(150) == 1.0f, "a finished fade replays after millis() wraps");
  report("FORMA-F3", "reaches the target at 500 ms, smoothly, also across a clock wrap");
}

static void testPowerCap() {
  for (float strip = 0.5f; strip <= 40.0f; strip += 0.5f) {
    for (float limit : {3.0f, 5.0f, 9.0f}) {
      Bench t(kSteps, 1000, {strip, 0.5f, limit});
      t.press();
      t.turn(5);
      t.run(700);
      const float allowed = limit < 5.0f ? limit : 5.0f;
      const float share = t.peak / 8192.0f;
      CHECK(t.peak > 0, "valid settings give no light");
      CHECK(strip * 1.1f * share + 0.5f <= allowed, "total draw can pass the limit");
    }
  }
  report("FORMA-F4", "calculated average stays within 5 W for 0.5-40 W strips, even 10% over");
}

static void testDarkStart() {
  Bench t(kSteps);
  t.press();
  t.run(600);
  CHECK(t.duty > 0, "lamp was not on before the reset");
  t.lamp.begin(kSteps, t.a(), t.b());  // reset while lit
  t.peak = 0;
  t.run(5000);
  CHECK(t.peak == 0 && !t.lamp.on(), "light came back by itself");

  Bench held(kSteps);
  held.pressed = true;  // switch stuck or held during the reset
  held.run(5000);
  held.turn(3);
  CHECK(held.peak == 0, "held switch lit the lamp at boot");
  held.pressed = false;
  held.run(40);
  CHECK(held.peak == 0, "releasing the switch lit the lamp");
  held.press();
  held.run(600);
  CHECK(held.duty > 0, "a fresh press does not work after boot");
  report("FORMA-F5", "restart logic stays dark until a fresh press, even with the switch held");
}

int main() {
  testCurveAndCap();
  testSmoothPwm();
  testMemory();
  testFadeIn();
  testPowerCap();
  testDarkStart();
  return failures ? 1 : 0;
}
