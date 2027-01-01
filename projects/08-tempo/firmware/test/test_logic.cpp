// Tests of the headers in simulated time. Prints PASS or FAIL for each requirement.
#include <cstdio>
#include <cstdlib>
#include "tempo.h"
#define ownerSettings exampleSettings
#include "config.example.h"
#undef ownerSettings

static std::string g_why;
static int g_failed = 0;
#define CHECK(c) \
  do { \
    if (!(c) && g_why.empty()) g_why = "line " + std::to_string(__LINE__) + ": " #c; \
  } while (0)

void test(const char* id, const char* shown, void (*run)()) {
  g_why.clear();
  run();
  if (!g_why.empty()) g_failed++;
  printf("%s %s %s\n", g_why.empty() ? "PASS" : "FAIL", id, g_why.empty() ? shown : g_why.c_str());
}

Settings with(int minutes, int vibration = 2) {
  Settings s;
  s.start_minutes = minutes;
  s.vibration = vibration;
  return s;
}

// Runs a whole session with uneven loops of 0.2-40 ms. Returns how late it ended, in ms.
double lateMs(int minutes, uint32_t boot, uint64_t pause_every_us) {
  const Settings s = with(minutes);
  Tempo t(s);
  uint64_t us = 0, ran = 0, next_pause = pause_every_us;
  const uint64_t goal = minutes * 60000000ull;
  uint32_t random = 1;
  auto now = [&] { return uint32_t(boot + us / 1000); };
  t.gesture(Gesture::Tap, now());
  while (t.phase() != Phase::Done && ran < goal + 10000000) {
    random = random * 1103515245u + 12345u;
    const uint32_t step = 200 + (random >> 16) % 39800;
    us += step;
    ran += step;
    t.tick(now());
    if (pause_every_us && ran >= next_pause && t.phase() == Phase::Running) {
      next_pause += pause_every_us;
      t.gesture(Gesture::Tap, now());
      us += 7654321;
      t.gesture(Gesture::Tap, now());
    }
  }
  return (double(ran) - double(goal)) / 1000;
}

void testDrift() {
  for (int minutes : {1, 60, 90}) {
    for (uint32_t boot : {0u, 0xFFFFFFFFu - 30000u}) {  // the second one wraps the clock
      const double late = lateMs(minutes, boot, 0);
      CHECK(late > -1.1 && late < 41.1);
    }
  }
  CHECK(std::fabs(lateMs(60, 5, 60000000)) < 105);  // 59 pauses, each rounded to 1 ms
  const Settings s = with(60);
  Tempo t(s);
  t.gesture(Gesture::Tap, 1000);
  t.tick(1000 + 1800000);  // one call in half an hour loses nothing
  CHECK(t.leftMs(1000 + 1800000) == 1800000);
}

// Reads the time back from the words on the screen alone.
int readSeconds(const View& v) {
  int seconds = 0;
  if (v.small == "seconds") return std::atoi(v.big.c_str());
  if (std::sscanf(v.small.c_str(), "min %d s", &seconds) != 1) return -1;
  return std::atoi(v.big.c_str()) * 60 + seconds;
}

void testWithoutColor() {
  const Settings s = with(90);
  Tempo t(s);
  t.gesture(Gesture::Tap, 0);
  int last_arc = 3601;
  for (int left = 5400; left >= 0; left--) {
    const uint32_t now = (5400 - left) * 1000;
    t.tick(now);
    const View v = t.view(now);
    CHECK(readSeconds(v) == left);
    CHECK(v.arc_tenths < last_arc || left % 3);  // at least one step shorter every 3 s
    CHECK(v.arc_tenths <= last_arc);
    CHECK(std::abs(v.arc_tenths - left * 3600 / 5400) <= 1);
    last_arc = v.arc_tenths;
  }
  CHECK(last_arc == 0);
  // Brightness alone separates the arc from the background, and a color that can't is refused.
  CHECK(contrastOnBlack(0xFFFFFF) > 20.9 && contrastOnBlack(0) < 1.01);
  CHECK(contrastOnBlack(s.arc_color) >= 4.5);
  Settings dark;
  dark.arc_color = 0x0000FF;
  CHECK(!validate(dark).empty());
  // Setting, running and paused differ in words.
  const Settings p = with(25);
  Tempo u(p);
  const std::string a = u.view(0).word;
  u.gesture(Gesture::Tap, 0);
  const std::string b = u.view(0).word;
  u.gesture(Gesture::Tap, 10);
  CHECK(a != b && b != u.view(10).word && a != u.view(10).word);
}

void testInputs() {
  const Settings s = with(25);
  Tempo t(s);
  Knob knob;
  auto click = [&](bool cw) {
    int n = 0;
    for (int i = 0; i < 20; i++) n += knob.sample(!(cw && i >= 10), !(!cw && i >= 10));
    return n;
  };
  t.turn(click(true), 0);
  t.turn(click(true), 20);
  t.turn(click(false), 40);
  CHECK(t.minutes() == 26);
  Touch touch;
  auto feed = [&](uint8_t fingers, uint32_t now) {
    const uint8_t b[5] = {fingers, 0, 180, 0, 180};
    int x = 0, y = 0;
    const Read r = decodeTouch(b, x, y);
    t.gesture(touch.update(r, x, y, now), now);
  };
  feed(1, 100);
  for (int i = 0; i < 6; i++) feed(0xFF, 110 + i * 10);  // the chip drops off the bus
  feed(0, 200);
  CHECK(t.phase() == Phase::Setting);
  feed(1, 300);
  feed(0, 400);
  CHECK(t.phase() == Phase::Running);
  t.turn(5, 500);  // a knock while running
  CHECK(t.minutes() == 26 && t.phase() == Phase::Running);
  t.gesture(Gesture::Tap, 60500);
  t.turn(-1, 60600);  // 24:59.9 left counts as 25, then one less
  CHECK(t.phase() == Phase::Setting && t.minutes() == 24);
}

// Turns one click every gap ms and counts the pulses.
void spin(Tempo& t, int clicks, uint32_t gap, int& pulses, int& strong) {
  pulses = strong = 0;
  Buzz b;
  const uint32_t total = std::abs(clicks) * gap;
  for (uint32_t now = 1000; now < 1000 + total + 1000; now++) {
    if (now < 1000 + total && (now - 1000) % gap == 0) t.turn(clicks > 0 ? 1 : -1, now);
    if (!t.takeBuzz(now, b)) continue;
    pulses++;
    if (b[1]) strong++;
  }
}

void testSettingPulses() {
  int pulses, strong;
  const Settings one = with(1);
  Tempo t(one);
  spin(t, 24, 120, pulses, strong);  // 1 to 25 minutes in 2.9 s
  CHECK(t.minutes() == 25 && pulses == 24 && strong == 5);
  spin(t, -24, 120, pulses, strong);
  CHECK(t.minutes() == 1 && pulses == 24 && strong == 4);
  spin(t, -3, 120, pulses, strong);  // at the limit nothing changes, so nothing is felt
  CHECK(t.minutes() == 1 && pulses == 0);
  spin(t, 24, 45, pulses, strong);  // very fast: minutes may merge, fives may not
  CHECK(t.minutes() == 25 && strong == 5);
  t.turn(1000, 9000);
  CHECK(t.minutes() == 90);
  t.turn(-1000, 9001);
  CHECK(t.minutes() == 1);
}

void testScreenFits() {
  const Settings s = with(90);
  for (int level = 0; level < 4; level++) CHECK(std::string(kFeels[level].notice).size() <= 11);
  Tempo t(s);
  CHECK(t.view(0).big == "90" && t.view(0).arc_tenths == 3600);
  t.gesture(Gesture::Tap, 0);
  for (uint32_t now = 0; now <= 5400000; now += 500) {
    t.tick(now);
    const View v = t.view(now);
    CHECK(v.big.size() <= 2 && v.small.size() <= 8 && v.word.size() <= 11);
  }
  CHECK(t.view(5400000).word == "Time's up" && t.view(5400000).arc_tenths == 0);
  const Settings bad = with(0);
  Tempo broken(bad);
  broken.turn(5, 0);
  broken.gesture(Gesture::Tap, 0);
  CHECK(broken.view(0).word == "Check" && broken.phase() == Phase::Setting && broken.light(0) == 0);
}

void testTide() {
  const Settings s = with(32);
  Tempo t(s);
  CHECK(t.light(0) == 0);  // dark at power-up
  t.gesture(Gesture::Tap, 0);
  CHECK(t.light(0) == kFull);
  int last = kFull + 1;
  for (uint32_t now = 0; now < 32 * 60000; now += 60000) {
    CHECK(t.light(now) < last && t.light(now) > 0);
    last = t.light(now);
  }
  CHECK(std::abs(t.light(16 * 60000) - kFull / 8) <= 1);  // 3 of 6 halvings at half time
  t.gesture(Gesture::Tap, 16 * 60000);
  CHECK(t.light(40 * 60000) == t.light(16 * 60000));  // paused: the tide holds
  const Settings idle = with(25);
  Tempo u(idle);
  u.turn(1, 0);
  u.tick(29999);
  CHECK(u.light(29999) == kFull);
  u.tick(30000);
  CHECK(u.light(30000) == 0);  // not started: it goes dark again
}

void testLink() {
  LightPacket p = encodeLight(513, 9999);
  CHECK(decodeLight(p.data(), 6, 513) == 9999);
  CHECK(decodeLight(p.data(), 6, 514) == -1 && decodeLight(p.data(), 5, 513) == -1);
  CHECK(decodeLight(nullptr, 6, 513) == -1);
  const LightPacket zero = encodeLight(0, 5);
  CHECK(decodeLight(zero.data(), 6, 0) == -1);
  p[4] = 0xFF;
  CHECK(decodeLight(p.data(), 6, 513) == -1);
  Fade f;
  f.heard(kFull, 0);
  CHECK(f.tick(100) == 1000);
  CHECK(f.tick(2999) == kFull);
  CHECK(f.tick(3000) == kFull - 10);  // the dial was unplugged: 1 ms of fading so far
  CHECK(f.tick(3500) == kFull / 2 - 10);
  CHECK(f.tick(4100) == 0);
  f.heard(5000, 5000);
  CHECK(f.tick(6000) == 5000);  // and it comes back
}

void testCurrent() {
  for (int leds : {1, 12, 24, 60}) {
    for (uint32_t color : {0xFFFFFFu, 0xFFB060u, 0x0000FFu}) {
      for (int limit : {100, 300, 500}) {
        Settings s;
        s.ring_leds = leds;
        s.light_color = color;
        s.ring_limit_ma = limit;
        double last = 1e9;
        for (int level : {99999, kFull, 5000, kFull / 64, 0}) {
          double ma = leds;  // 1 mA each at rest
          for (const Rgb& c : ringColors(s, level)) ma += (c.r + c.g + c.b) / 255.0 * 20;
          CHECK(ma <= limit + 1e-6);  // the tiny margin is only for adding decimals in this test
          CHECK(ma <= last + 1e-6);
          CHECK(level == 0 ? ma == leds : level < 5000 || ma > leds);
          last = ma;
        }
      }
    }
  }
  double sum = 0;
  for (const Rgb& c : ringColors(Settings(), kFull / 64)) sum += c.r + c.g + c.b;
  CHECK(sum > 0);  // low tide still glows with the default settings
  Settings bad;
  bad.ring_limit_ma = 2000;
  CHECK(ringColors(bad, kFull).empty());
  bad = Settings();
  bad.ring_leds = -5;
  CHECK(ringColors(bad, kFull).empty());
}

void testEnd() {
  for (int vibration : {0, 2}) {
    const Settings s = with(1, vibration);
    Tempo t(s);
    t.gesture(Gesture::Tap, 0);
    Buzz b;
    t.takeBuzz(0, b);
    int buzzes = 0, high = 0, low = kFull;
    for (uint32_t now = 1; now < 200000; now++) {
      t.tick(now);
      const bool buzzed = t.takeBuzz(now, b);
      if (now < 60000) CHECK(!buzzed && t.phase() == Phase::Running);
      if (buzzed) buzzes++;
      if (now < 60000 || now >= 90000) continue;
      high = std::max(high, t.light(now));
      low = std::min(low, t.light(now));
    }
    CHECK(buzzes == (vibration ? 10 : 0));
    CHECK(high == kFull && low == kFull / 10);  // the light swells even with vibration off
    CHECK(t.light(200000) == 0 && t.phase() == Phase::Done);
    t.gesture(Gesture::Tap, 200000);
    CHECK(t.phase() == Phase::Setting && t.view(200000).big == "1");
  }
}

// Strength in percent of the effects we use, kept apart from the code on purpose.
int strength(const Buzz& b) {
  int sum = 0;
  for (uint8_t e : b) {
    if (!e) break;
    if (e == 1 || e == 4 || e == 7 || e == 47) sum += 100;
    else if (e == 2 || e == 5 || e == 8 || e == 49) sum += 60;
    else if (e == 50) sum += 40;
    else if (e == 3 || e == 6 || e == 9) sum += 30;
    else CHECK(!"unknown effect");
  }
  return sum;
}

void testVibrationLevels() {
  int last_minute = 0, last_five = 0;
  for (int level = 0; level < 4; level++) {
    const Settings s = with(3, level);
    Tempo t(s);
    Buzz minute{}, five{};
    t.turn(1, 1000);
    CHECK(t.takeBuzz(1000, minute) == (level > 0));
    t.turn(1, 2000);
    CHECK(t.takeBuzz(2000, five) == (level > 0));
    if (level == 0) continue;
    CHECK(strength(five) > strength(minute));
    CHECK(strength(minute) > last_minute && strength(five) > last_five);
    last_minute = strength(minute);
    last_five = strength(five);
  }
  const Settings s = with(25, 2);
  Tempo t(s);
  t.gesture(Gesture::SwipeRight, 0);
  CHECK(t.vibration() == 3 && t.view(0).word == "Buzz high");
  t.gesture(Gesture::SwipeRight, 10);
  CHECK(t.vibration() == 3);
  for (int i = 0; i < 5; i++) t.gesture(Gesture::SwipeLeft, 20 + i);
  CHECK(t.vibration() == 0 && t.phase() == Phase::Setting);
  t.tick(2000);
  CHECK(t.view(2000).word == "Turn or tap");
  t.setVibration(99);  // a damaged saved value
  CHECK(t.vibration() == 3);
}

int main() {
  test("TEMPO-A1", "1, 60 and 90 minute sessions end within 42 ms in simulated time; 59 pauses add under 105 ms", testDrift);
  test("TEMPO-A2", "every second from 90:00 to 0 reads back from text alone, the arc shrinks, and dark arc colors are refused", testWithoutColor);
  test("TEMPO-F1", "Orbit's unchanged Knob and Touch drive the timer, and a lost touch chip never taps (vibration not shared)", testInputs);
  test("TEMPO-F2", "one pulse per minute, a stronger one at every 5, none at the 1 and 90 minute limits", testSettingPulses);
  test("TEMPO-F3", "digits and arc run from 90 minutes to zero and the text stays within its space", testScreenFits);
  test("TEMPO-F4", "the light falls every minute, holds when paused and goes dark when idle", testTide);
  test("TEMPO-F4", "bad or foreign light messages are ignored and a lost dial fades to dark", testLink);
  test("TEMPO-F4", "estimated ring current stays within the limit for 1-60 LEDs; unsafe settings give no light", testCurrent);
  test("TEMPO-F5", "the end gives 10 buzzes and slow swells of light, then rests; light works with vibration off", testEnd);
  test("TEMPO-F6", "off is silent, low, medium and high get stronger, and swipes stop at each end", testVibrationLevels);
  const std::string example = validate(exampleSettings());
  if (!example.empty()) {
    printf("config.example.h is not valid: %s\n", example.c_str());
    g_failed++;
  }
  return g_failed ? 1 : 0;
}
