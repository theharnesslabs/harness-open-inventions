// Tests for echonote.h. Time, card, microphone and network are all simulated.
#include "echonote.h"

#include <map>
#include <random>
#include <set>
#include <type_traits>

using namespace echonote;

static int failures = 0;
static void report(const char* id, bool ok, const char* text) {
  printf("%s %s %s%s\n", ok ? "PASS" : "FAIL", id, ok ? "" : "not true: ", text);
  failures += !ok;
}

// ---------- Simulated parts ----------

// Unflushed growth is lost in a power cut. Overwritten bytes stay, even half done.
struct SimFile : NoteFile {
  std::vector<uint8_t> bytes;
  size_t durable = 0;
  long budget = -1;  // bytes until the power fails; -1 means never
  bool writeAt(uint32_t pos, const uint8_t* d, size_t n) override {
    for (size_t i = 0; i < n; i++) {
      if (budget == 0) return false;
      if (budget > 0) budget--;
      if (pos + i >= bytes.size()) bytes.resize(pos + i + 1);
      bytes[pos + i] = d[i];
    }
    return true;
  }
  bool flush() override {
    if (budget == 0) return false;
    durable = bytes.size();
    return true;
  }
  uint32_t size() override { return uint32_t(bytes.size()); }
  void powerCut() { bytes.resize(durable); budget = -1; }
};

// Stands in for AES: it shows the positions are right, not that AES is.
struct ToyCipher : Cipher {
  void seal(uint8_t* out) override { makeSeal(out, 7); }
  void apply(uint32_t pos, uint8_t* d, size_t n) override {
    for (size_t i = 0; i < n; i++) d[i] ^= uint8_t(((pos + i) * 2654435761u) >> 13);
  }
};

static std::vector<uint8_t> speech(size_t n) {
  std::vector<uint8_t> v(n);
  for (size_t i = 0; i < n; i++) v[i] = uint8_t(i * 31 + i / 251);
  return v;
}

// Reads the WAV by its published layout, apart from the code under test.
// Returns the sound length, or -1 if the file is broken.
static long checkWav(std::vector<uint8_t> f, Cipher* c, const std::vector<uint8_t>& pcm) {
  if (c) {
    if (f.size() < 16 || memcmp(f.data(), "ECHONOT1", 8)) return -1;
    f.erase(f.begin(), f.begin() + 16);
    c->apply(0, f.data(), f.size());
  }
  const auto le = [&](int at, int n) { uint32_t v = 0; while (n--) v = v << 8 | f[at + n]; return v; };
  if (f.size() < 44 || memcmp(&f[0], "RIFF", 4) || memcmp(&f[8], "WAVEfmt ", 8) || memcmp(&f[36], "data", 4)) return -1;
  if (le(16, 4) != 16 || le(20, 2) != 1 || le(22, 2) != 1 || le(24, 4) != 16000 || le(28, 4) != 32000 ||
      le(32, 2) != 2 || le(34, 2) != 16) return -1;
  const uint32_t n = le(40, 4);
  if (le(4, 4) != n + 36 || n % 2 || n + 44 > f.size() || n > pcm.size()) return -1;
  return memcmp(&f[44], pcm.data(), n) ? -1 : long(n);
}

struct FakeCapture : CaptureHw {
  bool lit = false, listening = false, orderOk = true;
  bool lightWorks = true, micStarts = true, micStops = true;
  int micStartCount = 0;
  bool light(bool on) override {
    if (!on && listening) orderOk = false;
    lit = on && lightWorks;
    return lit == on;
  }
  bool mic(bool on) override {
    if (!lit) orderOk = false;
    if (on) { micStartCount++; listening = true; return micStarts; }  // may fail half started
    if (!micStops) return false;
    listening = false;
    return true;
  }
};

struct FakeShelf : Shelf {
  std::map<Kind, std::set<std::string>> files;
  bool canMark = true, canRemove = true;
  bool has(Kind k, const std::string& n) override { return files[k].count(n) > 0; }
  bool mark(Kind k, const std::string& n) override { if (canMark) files[k].insert(n); return canMark; }
  bool remove(Kind k, const std::string& n) override { return canRemove && files[k].erase(n); }
  std::vector<std::string> list(Kind k) override { return {files[k].begin(), files[k].end()}; }
};

struct FakeNet : Net {
  int packets = 0, code = 200, dropAfter = 1000;
  bool wifi = true, radio = false;
  std::vector<std::string> puts, dels;
  bool connect(const SyncPermit&) override { packets++; radio = true; return wifi; }
  int answer() { packets++; return dropAfter-- > 0 ? code : -1; }
  int put(const SyncPermit&, const std::string& n) override { puts.push_back(n); return answer(); }
  int del(const SyncPermit&, const std::string& n) override { dels.push_back(n); return answer(); }
  void off() override { radio = false; }
};

static bool never() { return false; }
using Event = Recorder::Event;

// ---------- Tests ----------

static void testPowerCuts() {
  std::mt19937 rng(1);
  const auto pcm = speech(BYTES_PER_SECOND * 3 + 700);
  ToyCipher toy;
  bool ok = true, sawEmpty = false, sawLong = false, recoveryCut = false;
  for (int run = 0; run < 1200; run++) {
    Cipher* c = run % 2 ? &toy : nullptr;
    SimFile f;
    f.budget = run < 200 ? long(rng() % 400) : long(rng() % (pcm.size() + 400));
    NoteWriter w(f, c);
    size_t fed = 0;
    bool alive = w.begin();
    while (alive && fed < pcm.size()) {
      const size_t k = std::min<size_t>(1 + rng() % 2048, pcm.size() - fed);
      alive = w.append(&pcm[fed], k);
      if (alive) fed += k;
    }
    f.powerCut();
    f.budget = long(rng() % 60);  // the power may fail again during the repair
    recoveryCut |= recover(f, c) == Recovery::Failed;
    f.powerCut();
    const Recovery r = recover(f, c);
    if (r == Recovery::Empty) {
      ok &= fed <= BYTES_PER_SECOND + 2048;
      sawEmpty = true;
    } else {
      const long kept = checkWav(f.bytes, c, pcm);
      ok &= r == Recovery::Repaired && kept >= 0 && size_t(kept) + BYTES_PER_SECOND + 2048 >= fed;
      sawLong |= kept > long(BYTES_PER_SECOND);
    }
  }
  report("ECHONOTE-A1", ok && sawEmpty && sawLong && recoveryCut,
         "1200 random power cuts, some during repair: each note is valid and loses about 1 s at most");
}

static void testSavedFiles() {
  const auto pcm = speech(BYTES_PER_SECOND * 2 + 500);
  SimFile f;
  NoteWriter w(f, nullptr);
  bool ok = w.begin() && w.append(pcm.data(), pcm.size());
  ok &= checkWav(f.bytes, nullptr, pcm) == long(pcm.size());  // valid before it is closed
  ok &= w.append(pcm.data(), 2) && w.checkpoint() && f.size() == 44 + pcm.size() + 2;
  f.budget = 0;
  ok &= !w.append(pcm.data(), 2);  // a dead card is reported

  const Clock c{2027, 1, 1, 9, 30, 5};
  std::set<std::string> used;
  const auto taken = [&](const std::string& n) { return used.count(n) > 0; };
  ok &= freeName(&c, 1, false, taken) == "2027-01-01_09-30-05.wav";
  for (int i = 0; i < 20; i++) ok &= used.insert(freeName(i % 2 ? &c : nullptr, 1, true, taken)).second;
  ok &= newest({"0000-undated_00009.wav", "2027-01-01_09-30-05.wav", "2026-12-31_23-59-59.wav"}) == "2027-01-01_09-30-05.wav";
  ok &= isNote("a.wav") && !isNote("a.wav.part");

  Clock d{};
  uint8_t r[7];
  encodeRtc(c, r);
  ok &= decodeRtc(r, d) && d.year == 2027 && d.day == 1 && d.hour == 9 && d.minute == 30 && d.second == 5;
  r[0] |= 0x80;
  ok &= !decodeRtc(r, d);
  const uint8_t garbage[7] = {0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  ok &= !decodeRtc(garbage, d);
  ok &= parseClock("T2028-02-29 23:59:59", d) && !parseClock("T2027-02-29 10:00:00", d) && !parseClock("hello", d);
  report("ECHONOTE-F3", ok, "notes get unique dated names, stay valid while recording, and bad dates are refused");
}

static void testCaptureOrder() {
  std::mt19937 rng(2);
  FakeCapture hw;
  Recorder rec(hw, 3000);
  bool ok = true, down = false;
  uint32_t now = 0;
  for (int i = 0; i < 60000; i++) {
    now += 5;
    if (rng() % 40 == 0) down = !down;
    if (rng() % 50 == 0) {
      hw.lightWorks = rng() % 4;
      hw.micStarts = rng() % 4;
      hw.micStops = rng() % 4;
    }
    if (rng() % 500 == 0) rec.fail();
    rec.tick(now, down, rng() % 10);
    ok &= hw.orderOk && (!hw.listening || hw.lit);
  }
  hw.micStops = true;
  for (int i = 0; i < 20; i++) rec.tick(now += 5, false, true);
  ok &= hw.micStartCount > 100 && !hw.listening && !hw.lit && rec.idle();
  report("ECHONOTE-A3", ok, "60000 random steps with faults: the microphone never runs without the light");

  FakeCapture dark;
  dark.lightWorks = false;
  CaptureGate gate(dark);
  ok = !gate.start() && dark.micStartCount == 0;
  FakeCapture stuck;
  CaptureGate gate2(stuck);
  ok &= gate2.start();
  stuck.micStops = false;
  ok &= !gate2.stop() && stuck.lit;
  stuck.micStops = true;
  ok &= gate2.stop() && !stuck.lit && stuck.orderOk;
  report("ECHONOTE-F2", ok, "no light means no microphone, and a microphone that won't stop keeps the light on");
}

static void testPress() {
  FakeCapture hw;
  Recorder rec(hw, maxNoteMs(1));
  bool ok = true;
  uint32_t now = 1000;
  for (; now < 2000; now += 5) ok &= rec.tick(now, true, true) == Event::None;  // stuck at start-up
  for (; now < 2100; now += 5) rec.tick(now, false, true);
  ok &= rec.tick(now, true, true) == Event::Started && hw.listening;  // same tick as the press
  ok &= rec.tick(now += 5, false, true) == Event::None && hw.listening;  // contact bounce
  ok &= rec.tick(now += 5, true, true) == Event::None;
  ok &= rec.tick(now += 29, false, true) == Event::None && rec.tick(now += 1, false, true) == Event::Stopped;
  rec.tick(now += 50, false, true);
  ok &= rec.tick(now += 5, true, true) == Event::Started;
  ok &= rec.tick(now += 59999, true, true) == Event::None && rec.tick(now += 1, true, true) == Event::Stopped;
  for (int i = 0; i < 100; i++) ok &= rec.tick(now += 5, true, true) == Event::None;  // time limit: let go first
  rec.tick(now += 50, false, true);
  ok &= rec.tick(now += 5, true, false) == Event::Refused && !hw.listening;  // no card
  ok &= maxNoteMs(0) == 60000 && maxNoteMs(999) == 3600000;
  report("ECHONOTE-F1", ok, "logic asks for the microphone in the same 5 ms step as the press (hardware delay not measured)");
}

static void testScreenText() {
  bool ok = whenText("2027-01-01_09-30-05.enw") == "2027-01-01 09:30" && whenText("") == "No notes yet";
  ok &= whenText("0000-undated_00012.wav") == "Date not set";
  ok &= lengthText(44 + 83 * BYTES_PER_SECOND, false) == "1:23" && lengthText(60 + 83 * BYTES_PER_SECOND, true) == "1:23";
  ok &= lengthText(10, true) == "0:00";
  ok &= batteryPercent(2100, 200) == 100 && batteryPercent(1900, 200) == 50 && batteryPercent(1500, 200) == 0;
  ok &= batteryPercent(1900, 0) == -1 && batteryPercent(0, 200) == -1 && batteryPercent(3000, 200) == -1;
  for (int mv = 1300; mv < 2200; mv++) ok &= batteryPercent(mv, 200) <= batteryPercent(mv + 1, 200);
  report("ECHONOTE-F4", ok, "time, length and battery text are right, and unknown values are not guessed");
}

static void testNetwork() {
  static_assert(!std::is_default_constructible<SyncPermit>::value, "only handleSync may make a permit");
  std::mt19937 rng(3);
  FakeShelf shelf;
  FakeNet net;
  SideButton side;
  uint32_t now = 0;
  int asked = 0, deleted = 0, made = 0;
  const auto step = [&](bool down, bool recording, uint32_t ms) {
    for (uint32_t t = 0; t < ms; t += 10) {
      const Action a = side.tick(now += 10, down, recording);
      asked += a == Action::AskDelete;
      if (a == Action::Delete) deleted += deleteNote(shelf, newest(shelf.list(Kind::Note)));
      handleSync(a, shelf, net, never);
    }
  };
  const auto wander = [&](int steps) {  // everything except a click
    for (int i = 0; i < steps; i++) {
      const int what = rng() % 4;
      if (what == 0) step(true, false, 2100 + rng() % 3000);
      if (what == 1) step(true, false, 20);
      if (what == 2) { shelf.mark(Kind::Note, "n" + std::to_string(made++) + ".wav"); step(rng() % 2, true, 500); }
      if (what == 3) finishDeletes(shelf);
      step(false, false, 50 + rng() % 15000);
    }
  };
  wander(1500);
  bool ok = net.packets == 0 && asked > 50 && deleted > 20 && made > 100;
  step(true, false, 100);
  step(false, false, 50);
  ok &= net.packets > 0 && !net.puts.empty() && !net.radio;  // proves the counter can see traffic
  const int after = net.packets;
  wander(500);
  ok &= net.packets == after;
  report("ECHONOTE-A2", ok, "2000 random steps without a Sync click send 0 packets, and one click sends some");

  FakeShelf two;
  two.files[Kind::Note] = {"a.wav", "b.wav", "c.wav"};
  two.files[Kind::Sent] = {"a.wav"};
  FakeNet weak;
  weak.dropAfter = 1;
  const SyncReport r = handleSync(Action::Sync, two, weak, never);
  ok = r.sent == 1 && r.failed == 1 && weak.puts.size() == 2 && !weak.radio && !two.has(Kind::Sent, "c.wav");
  FakeNet none;
  none.wifi = false;
  ok &= !handleSync(Action::Sync, two, none, never).online && none.puts.empty() && !none.radio;
  FakeNet halted;
  handleSync(Action::Sync, two, halted, [] { return true; });
  ok &= halted.puts.empty() && !halted.radio;
  ok &= syncConfigured("home", "https://a", "pem") && !syncConfigured("home", "http://a", "pem");
  ok &= !syncConfigured("YOUR_WIFI_NAME", "https://a", "pem") && !syncConfigured("home", "https://a", "");
  report("ECHONOTE-F5", ok, "Sync skips sent notes, turns the radio off after every outcome, and needs https");
}

static void testDelete() {
  FakeShelf shelf;
  FakeNet net;
  const std::string a = "a.wav";
  shelf.files[Kind::Note] = shelf.files[Kind::Sent] = {a, "b.wav"};
  shelf.canMark = false;
  bool ok = !deleteNote(shelf, a) && shelf.has(Kind::Note, a);  // can't save the request: keep the note
  shelf.canMark = true;
  shelf.canRemove = false;  // power cut between the two steps
  ok &= !deleteNote(shelf, a) && shelf.has(Kind::Gone, a);
  shelf.canRemove = true;
  finishDeletes(shelf);
  ok &= !shelf.has(Kind::Note, a) && shelf.has(Kind::Note, "b.wav") && !deleteNote(shelf, "");
  for (const int code : {-1, 500, 401}) {  // the request stays until the server agrees
    net.code = code;
    handleSync(Action::Sync, shelf, net, never);
    ok &= shelf.has(Kind::Gone, a);
  }
  net.code = 404;
  ok &= handleSync(Action::Sync, shelf, net, never).deleted == 1;
  ok &= net.dels == std::vector<std::string>(4, a) && !shelf.has(Kind::Gone, a) && !shelf.has(Kind::Sent, a);

  SideButton late;  // the second hold must come in time
  late.tick(0, false, false);
  late.tick(10, true, false);
  ok &= late.tick(2010, true, false) == Action::AskDelete;
  late.tick(2020, false, false);
  ok &= late.tick(20000, false, false) == Action::Cancel;
  late.tick(20010, true, false);
  ok &= late.tick(22010, true, false) == Action::AskDelete;
  report("ECHONOTE-F7", ok, "delete needs two holds, survives a power cut, and asks the server until it agrees");
}

static void testSealing() {
  ToyCipher toy;
  const auto pcm = speech(5000);
  SimFile f;
  NoteWriter w(f, &toy);
  bool ok = w.begin() && w.append(pcm.data(), pcm.size()) && w.checkpoint();
  const std::string raw(f.bytes.begin(), f.bytes.end());
  ok &= raw.find("RIFF") == std::string::npos && raw.find(std::string(pcm.begin() + 100, pcm.begin() + 116)) == std::string::npos;
  ok &= checkWav(f.bytes, &toy, pcm) == long(pcm.size());
  std::set<std::string> counters;
  for (uint64_t number : {1ull, 2ull, 256ull, 1ull << 32})
    for (uint64_t block = 0; block < 1000; block++) {
      uint8_t seal[SEAL_BYTES], out[16];
      makeSeal(seal, number);
      counterBlock(seal, block, out);
      ok &= sealOk(seal) && counters.insert(std::string((char*)out, 16)).second;
    }
  report("ECHONOTE-F6", ok, "every byte after the seal goes through the cipher, and counters never repeat (AES itself not tested)");
}

static void testPower() {
  HoldButton b;
  bool ok = !b.tick(0, true) && !b.tick(5000, true) && !b.tick(5010, false);
  ok &= !b.tick(5020, true) && !b.tick(7009, true) && b.tick(7010, true) && !b.tick(9500, true);
  report("CONTROLS-POWER", ok, "power off needs a fresh 2-second hold");
}

int main() {
  testPowerCuts();
  testSavedFiles();
  testCaptureOrder();
  testPress();
  testScreenText();
  testNetwork();
  testDelete();
  testSealing();
  testPower();
  return failures ? 1 : 0;
}
