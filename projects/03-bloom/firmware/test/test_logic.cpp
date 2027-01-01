// Tests for src/bloom.h. Time is simulated. Prints PASS or FAIL for each requirement.
#include <functional>
#include <vector>

#include "bloom.h"
using namespace bloom;

static int failures = 0;
static int badLine = 0;
#define EXPECT(c) do { if (!(c) && !badLine) badLine = __LINE__; } while (0)

static void test(const char* id, const char* shown, const std::function<void()>& body) {
  badLine = 0;
  body();
  if (badLine) { failures++; printf("FAIL %s line %d, while testing: %s\n", id, badLine, shown); }
  else printf("PASS %s %s\n", id, shown);
}

static uint32_t seed = 12345;
static int noise(int size) {  // repeatable, -size to +size
  seed = seed * 1664525u + 1013904223u;
  return int((seed >> 16) % (2 * size + 1)) - size;
}

using Soil = std::function<uint16_t()>;
static Burst take(const Soil& soil) { Burst b; while (!b.done()) b.add(soil()); return b; }
static Soil level(int raw) { return [raw] { return uint16_t(raw + noise(3)); }; }
static Soil frozen(int raw) { return [raw] { return uint16_t(raw); }; }
static uint16_t unplugged() { return 65535; }

const Calibration kCal{400, 1000};  // 1% is 6 counts

struct Sim {
  Planter p;
  uint32_t now = 0;
  RedrawGate gate;
  int draws = 0;
  std::vector<State> history{State::None};
  explicit Sim(Calibration c = kCal) : p(Settings{}, c) { p.onAir({true, 21.2f, 46}); }
  void look() {
    if (gate.changed(p.view())) draws++;
    if (p.state() != history.back()) history.push_back(p.state());
  }
  void run(uint32_t seconds, const Soil& soil) {
    for (uint32_t end = now + seconds; now < end; now += 10) {
      p.tick(now);
      if (p.sampleDue(now)) p.onSample(take(soil), now);
      look();
    }
  }
  void calStep(const Soil& soil) {
    p.onButton(Press::Short, now);
    EXPECT(p.sampleDue(now));
    p.onSample(take(soil), now);
  }
  bool title(const char* t) { return !strcmp(p.view().title, t); }
  bool says(int i, const char* t) { return strstr(p.view().line[i], t) != nullptr; }
  bool command(const char* c) { return p.onCommand(parseCommand(c), now); }
};

// SYNTHETIC, not from a real sensor: a dry-down, one glitch and a watering.
// Replace with LOG rows from your own plant, and with the state you saw by finger check.
struct Row { uint16_t r[kReadings]; State expected; };
const Row kTrace[] = {
    {{702, 699, 701, 704, 700, 698, 703, 700, 701, 699}, State::None},
    {{700, 701, 699, 2400, 698, 702, 700, 703, 699, 701}, State::None},
    {{701, 698, 700, 702, 699, 700, 703, 701, 700, 698}, State::Happy},
    {{455, 460, 452, 458, 455, 457, 451, 459, 456, 454}, State::Happy},  // glitch
    {{690, 693, 688, 691, 692, 689, 690, 694, 691, 690}, State::Happy},
    {{530, 528, 533, 531, 529, 530, 532, 527, 531, 530}, State::Happy},
    {{528, 530, 526, 529, 531, 527, 528, 530, 529, 526}, State::Happy},
    {{525, 527, 524, 526, 528, 523, 525, 527, 526, 524}, State::WaterMe},
    {{940, 951, 946, 938, 949, 944, 950, 942, 947, 945}, State::WaterMe},
    {{938, 941, 936, 940, 943, 939, 937, 942, 940, 938}, State::WaterMe},
    {{935, 938, 933, 937, 936, 934, 939, 935, 937, 936}, State::Happy},
};

int main() {
  test("BLOOM-F1", "ten good readings are needed, and the median ignores outliers", [] {
    Burst b;
    for (int v : {500, 510, 2400, 505, 100, 503, 507, 65535, 501, 509, 0}) b.add(v);
    EXPECT(!b.done() && !b.ok());  // only nine good so far
    b.add(504);
    EXPECT(b.ok() && b.median() == 504);  // middle pair is 504 and 505
    b.add(2000);
    EXPECT(b.median() == 504);
    Burst bad;
    for (int i = 0; i < 9; i++) bad.add(500);
    for (int i = 0; i < 5; i++) { EXPECT(!bad.done()); bad.add(65535); }
    EXPECT(bad.done() && !bad.ok());
  });

  test("BLOOM-F2", "guided dry and wet steps give both values to store; failure, cancel and timeout keep the old ones", [] {
    Sim s{Calibration{}};
    s.run(200, level(700));
    EXPECT(s.title("Calibrate") && s.p.state() == State::None);
    s.p.onButton(Press::Long, s.now);
    EXPECT(s.title("Dry step") && !s.p.sampleDue(s.now + 5000));
    s.calStep(frozen(410));
    EXPECT(s.title("Wet step"));
    s.calStep(unplugged);
    EXPECT(s.title("Wet step") && s.says(3, "no sensor") && !s.p.takeCalibrationChange());
    s.calStep(frozen(980));
    EXPECT(!s.p.calibrating() && s.p.takeCalibrationChange() && !s.p.takeCalibrationChange());
    EXPECT(s.p.calibration().dry == 410 && s.p.calibration().wet == 980);
    s.p.onButton(Press::Long, s.now);
    s.calStep(frozen(600));
    s.p.onButton(Press::Long, s.now);  // cancel
    EXPECT(!s.p.calibrating());
    EXPECT(s.command("cal"));
    s.p.tick(s.now + kCalTimeoutS - 1);
    EXPECT(s.p.calibrating());
    s.p.tick(s.now + kCalTimeoutS);
    EXPECT(!s.p.calibrating() && !s.p.takeCalibrationChange() && s.p.calibration().dry == 410);

    Button b;  // held at power-up, bounce, short, long
    EXPECT(b.update(true, 5000) == Press::None && b.update(false, 5010) == Press::None);
    EXPECT(b.update(false, 5100) == Press::None);
    b.update(true, 6000); b.update(false, 6010);
    EXPECT(b.update(false, 6100) == Press::None);
    b.update(true, 7000); b.update(true, 7100); b.update(false, 7200);
    EXPECT(b.update(false, 7300) == Press::Short);
    b.update(true, 8000);
    EXPECT(b.update(true, 10999) == Press::None && b.update(true, 11000) == Press::Long);
    EXPECT(b.update(true, 15000) == Press::None);
    b.update(false, 15100);
    EXPECT(b.update(false, 15200) == Press::None);
  });

  test("BLOOM-F3", "Happy, Soon and Water me change only after three matching checks in a row", [] {
    Settings set;
    EXPECT(classify(45, State::Happy, set) == State::Happy && classify(44, State::Happy, set) == State::Soon);
    EXPECT(classify(49, State::Soon, set) == State::Soon && classify(50, State::Soon, set) == State::Happy);
    EXPECT(classify(25, State::Soon, set) == State::Soon && classify(24, State::Soon, set) == State::WaterMe);
    EXPECT(classify(29, State::WaterMe, set) == State::WaterMe && classify(30, State::WaterMe, set) == State::Soon);
    Sim s;
    auto feed = [&](int raw) { s.p.onSample(take(level(raw)), s.now += 60); return s.p.state(); };
    EXPECT(feed(880) == State::None && feed(880) == State::None && feed(880) == State::Happy && s.title("Happy"));
    EXPECT(feed(600) == State::Happy && feed(600) == State::Happy && feed(880) == State::Happy);
    EXPECT(feed(600) == State::Happy && feed(480) == State::Happy && feed(600) == State::Happy);
    EXPECT(feed(600) == State::Happy && feed(600) == State::Soon && s.title("Soon"));
    EXPECT(feed(480) == State::Soon && feed(480) == State::Soon && feed(480) == State::WaterMe && s.title("Water me"));
  });

  test("BLOOM-F4", "a steady day draws nothing new; a changed value draws once", [] {
    Sim s;
    s.run(200, level(880));
    EXPECT(s.draws == 2);  // Checking, then Happy
    s.run(86400, level(880));
    EXPECT(s.draws == 2);
    s.p.onSample(take(level(480)), s.now);  // one odd check isn't shown
    s.look();
    s.p.onAir({true, 21.3f, 46.5f});  // rounds to the same text
    s.run(600, level(880));
    EXPECT(s.draws == 2);
    s.p.onAir({true, 24.0f, 46});
    s.run(600, level(880));
    EXPECT(s.draws == 3);
  });

  test("BLOOM-F5", "light is off in owner-set night hours, when turned off, and when the time is unknown", [] {
    EXPECT(isNight(21, 21, 7) && isNight(23, 21, 7) && isNight(0, 21, 7) && isNight(6, 21, 7));
    EXPECT(!isNight(7, 21, 7) && !isNight(20, 21, 7));
    EXPECT(isNight(1, 1, 5) && !isNight(5, 1, 5) && !isNight(0, 1, 5) && !isNight(12, 8, 8));
    Sim s;
    s.run(600, level(450));
    EXPECT(s.p.state() == State::WaterMe && !s.p.ledOn(s.now) && s.says(2, "set clock"));
    EXPECT(s.command("time 20:59") && s.p.ledOn(s.now) && s.p.ledOn(s.now + 59));
    EXPECT(!s.p.ledOn(s.now + 60));                                // 21:00
    EXPECT(!s.p.ledOn(s.now + 60 + 36000 - 1) && s.p.ledOn(s.now + 60 + 36000));  // 07:00
    EXPECT(!s.p.ledOn(s.now + 60 + 86400));                        // next night
    EXPECT(s.command("night 22 6") && s.p.takeSettingsChange() && s.p.ledOn(s.now + 60));
    s.p.onButton(Press::Short, s.now);
    EXPECT(!s.p.ledOn(s.now) && s.p.takeSettingsChange() && s.says(2, "Light off"));
    EXPECT(s.command("light on") && s.p.ledOn(s.now));
    s.run(2400, level(900));
    EXPECT(s.p.state() == State::Happy && !s.p.ledOn(s.now));
    for (const char* bad : {"", "time 24:00", "time 12:60", "time -1:00", "time 210:30", "time 9", "night 21", "night 21 24", "night 1 2 3", "light", "next"})
      EXPECT(!s.command(bad));
  });

  test("BLOOM-F6", "unplugged and frozen sensors replace the state and light, then need three good checks; corrupt air data is refused", [] {
    Sim s;
    s.command("time 12:00");
    s.run(600, level(450));
    EXPECT(s.p.ledOn(s.now));
    s.p.onSample(take(unplugged), s.now);
    EXPECT(s.title("No sensor") && s.p.state() == State::None && !s.p.ledOn(s.now));
    s.p.onSample(take(level(450)), s.now);
    s.p.onSample(take(level(450)), s.now);
    EXPECT(s.title("Checking"));
    s.p.onSample(take(level(450)), s.now);
    EXPECT(s.title("Water me"));

    Sim f;
    f.run(2 * 3600, frozen(880));
    EXPECT(f.title("Happy"));
    f.run(2 * 3600, frozen(880));
    EXPECT(f.p.fault() == Fault::Stuck && f.title("Stuck") && f.p.state() == State::None);
    f.run(2400, level(880));
    EXPECT(f.title("Happy"));

    const uint8_t good[] = {0xBE, 0xEF, 0x92, 0xBE, 0xEF, 0x92}, flipped[] = {0xBE, 0xEE, 0x92, 0xBE, 0xEF, 0x92};
    const uint8_t zeros[6] = {}, ones[] = {255, 255, 255, 255, 255, 255};
    Air a = decodeAir(good);
    EXPECT(a.ok && std::fabs(a.celsius - 85.52f) < 0.05f && std::fabs(a.humidity - 74.58f) < 0.05f);
    EXPECT(!decodeAir(flipped).ok && !decodeAir(zeros).ok && !decodeAir(ones).ok);
    f.p.onAir({});
    EXPECT(f.says(1, "no data"));
  });

  test("BLOOM-A1", "simulated ten-day dry-down with noise, spikes and an unplugged hour, plus a synthetic trace (no real recording yet)", [] {
    Sim s;
    uint32_t start = s.now;
    Soil drying = [&] {
      if (noise(50) == 0) return uint16_t(65535);
      if (noise(50) == 0) return uint16_t(2400);
      return uint16_t(950 - (s.now - start) * 500.0 / (10 * 86400) + noise(8));
    };
    for (int day = 0; day < 10; day++) {
      s.run(86400, drying);
      s.p.onSample(take(level(s.p.state() == State::WaterMe ? 900 : 450)), s.now);  // one bad check
      s.look();
    }
    EXPECT((s.history == std::vector<State>{State::None, State::Happy, State::Soon, State::WaterMe}));
    s.run(3600, unplugged);
    EXPECT(s.p.fault() == Fault::Disconnected && s.history.back() == State::None);
    s.run(600, level(930));
    EXPECT(s.p.fault() == Fault::None && s.p.state() == State::Happy);

    Planter p(Settings{}, kCal);
    uint32_t t = 0;
    for (const Row& row : kTrace) {
      int i = 0;
      p.onSample(take([&] { return row.r[i++]; }), t += kCheckS);
      EXPECT(p.state() == row.expected);
    }
  });

  test("BLOOM-A2", "reversed, nearly equal and corrupt calibrations are rejected and never replace a good one", [] {
    EXPECT(checkCalibration({1000, 400}) == CalError::Reversed);
    EXPECT(checkCalibration({500, 500}) == CalError::TooClose);
    EXPECT(checkCalibration({500, 599}) == CalError::TooClose && checkCalibration({599, 500}) == CalError::TooClose);
    EXPECT(checkCalibration({500, 600}) == CalError::None && checkCalibration({600, 500}) == CalError::Reversed);
    EXPECT(checkCalibration({0, 65535}) == CalError::BadValue && checkCalibration({}) != CalError::None);
    Sim s;
    for (auto& wrong : {std::pair<int, int>{900, 420}, {700, 750}}) {
      s.p.onButton(Press::Long, s.now);
      s.calStep(frozen(wrong.first));
      s.calStep(frozen(wrong.second));
      EXPECT(s.title("Dry step") && s.says(3, wrong.first == 900 ? "reversed" : "similar"));
      EXPECT(!s.p.takeCalibrationChange() && s.p.calibration().dry == 400 && s.p.calibration().wet == 1000);
      EXPECT(s.command("cancel"));
    }
    Sim corrupt{Calibration{0, 65535}};
    corrupt.run(600, level(450));
    EXPECT(corrupt.title("Calibrate") && corrupt.p.state() == State::None);
  });

  return failures ? 1 : 0;
}
