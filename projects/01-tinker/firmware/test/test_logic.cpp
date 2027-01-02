// Tests for src/pet.h and the face files. Time is simulated.
#include "pet.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "face_happy.h"
#include "face_idle.h"
#include "face_listening.h"
#include "face_offline.h"
#include "face_thinking.h"

using namespace pet;

static int failures = 0;
static std::string why;
#define CHECK(c) \
  do { if (!(c) && why.empty()) why = "line " + std::to_string(__LINE__) + ": " #c; } while (0)

static void report(const char* id, const char* shown) {
  printf("%s %s %s\n", why.empty() ? "PASS" : "FAIL", id, why.empty() ? shown : why.c_str());
  if (!why.empty()) failures++;
  why.clear();
}

struct Sim {
  Pet p;
  Inputs in;
  uint32_t now;
  int starts = 0, sends = 0, drops = 0;
  bool leaked = false;
  Sim(bool net = true, bool talk = true, uint32_t t0 = 1000) : now(t0) {
    p.setup(net, talk);
    in.imuOk = true;
    in.z = 1;
    in.wifi = net;
    run(50);
  }
  void run(uint32_t ms) {
    for (uint32_t t = 0; t < ms; t += 10) {
      now += 10;
      const Action a = p.tick(in, now);
      starts += a == Action::StartRecording;
      sends += a == Action::Send;
      drops += a == Action::Drop;
      if (p.recording() && !in.paw) leaked = true;
    }
  }
  void tap() { in.touch = true; run(20); in.touch = false; run(10); }
  void hold(uint32_t ms) { in.paw = true; run(ms); in.paw = false; run(10); }
  bool is(Face f) const { return p.face() == f; }
};

static std::vector<uint8_t> wav(size_t samples) {
  std::vector<uint8_t> b(WAV_HEADER + samples * 2);
  Recorder r;
  r.use(b.data(), b.size());
  const std::vector<int16_t> s(samples, 1234);
  r.add(s.data(), samples, true);
  r.finish();
  return b;
}

static void testFaces() {
  const char* const* all[] = {FACE_IDLE, FACE_LISTENING, FACE_THINKING, FACE_HAPPY, FACE_OFFLINE};
  std::vector<std::string> seen;
  for (auto art : all) {
    std::string joined;
    for (int y = 0; y < 16; y++) {
      CHECK(art[y] && strlen(art[y]) == 23);
      if (art[y]) joined += art[y];
    }
    CHECK(joined.find_first_not_of(".WCPRYG") == std::string::npos);
    for (auto& other : seen) CHECK(other != joined);
    seen.push_back(joined);
  }
  report("TINKER-F1", "five separate face files are complete, legal and all different");
}

static void testReactions() {
  Sim s;
  s.tap();
  CHECK(s.is(Face::Happy));
  s.run(HAPPY_MS + 20);
  CHECK(s.is(Face::Idle));
  const uint8_t good[5] = {1, 0x80, 100, 0x01, 0x00}, none[5] = {0, 0, 100, 0, 100};
  const uint8_t noise[5] = {255, 255, 255, 255, 255}, outside[5] = {1, 0x01, 0x70, 0, 0};  // x = 368
  CHECK(touched(good) && !touched(none) && !touched(noise) && !touched(outside));
  const uint8_t minusOne[2] = {0x00, 0xF0};
  CHECK(accelG(minusOne) == -1.0f);

  s.run(1500);  // lying still
  CHECK(s.is(Face::Idle));
  s.in.z = 1.4f;  // a bump on the desk
  s.run(50);
  s.in.z = 1;
  s.run(300);
  CHECK(s.is(Face::Idle));
  s.in.x = 0.3f;  // lifted and tilted
  s.run(200);
  CHECK(s.is(Face::Happy) && !strcmp(s.p.caption(), "hello!"));

  Sim k;
  for (int i = 0; i < 80; i++) {
    k.in.x = 2.5f * std::sin(i * 0.314f);  // 5 shakes a second
    k.run(10);
  }
  CHECK(k.is(Face::Happy) && !strcmp(k.p.caption(), "whoa!") && k.p.wobble(k.now) != 0);

  Sim broken;
  broken.run(1500);
  broken.in.imuOk = false;
  broken.in.x = 9;
  broken.run(500);
  CHECK(broken.is(Face::Idle));
  report("TINKER-F2", "touch, shake and pick-up react; bumps, bad touch data and a dead sensor do not");
}

static void testRecording() {
  Sim boot(true, true);
  boot.p = Pet();
  boot.p.setup(true, true);
  boot.in.paw = true;  // held since power-on
  boot.run(3000);
  CHECK(boot.starts == 0);

  Sim s;
  s.hold(20);  // contact bounce
  CHECK(s.starts == 0);
  s.hold(1000);
  CHECK(s.starts == 1 && s.sends == 1 && s.is(Face::Thinking));

  Sim brief;
  brief.hold(200);
  CHECK(brief.starts == 1 && brief.drops == 1 && brief.sends == 0 && brief.is(Face::Idle));

  Sim pocket;
  pocket.in.paw = true;
  pocket.run(MAX_RECORD_MS + 30000);
  CHECK(pocket.starts == 1 && pocket.drops == 1 && pocket.sends == 0 && !pocket.p.recording());

  Sim wrap(true, true, 0xFFFFFFFFu - 500);  // the clock rolls over mid-recording
  wrap.hold(1000);
  CHECK(wrap.sends == 1);

  uint8_t buf[WAV_HEADER + 8];
  Recorder r;
  r.use(buf, sizeof buf);
  const int16_t six[6] = {1, 2, 3, 4, 5, 6};
  r.add(six, 2, false);
  CHECK(r.samples() == 0);
  r.add(six, 6, true);
  CHECK(r.samples() == 4);  // never past the end
  r.finish();
  r.wipe();
  for (uint8_t b : buf) CHECK(b == 0);
  CHECK(r.samples() == 0);

  srand(1);
  Sim fuzz;
  for (int i = 0; i < 20000; i++) {
    if (rand() % 20 == 0) fuzz.in.paw = !fuzz.in.paw;
    if (rand() % 30 == 0) fuzz.in.touch = !fuzz.in.touch;
    if (rand() % 200 == 0) fuzz.in.wifi = !fuzz.in.wifi;
    fuzz.in.x = (rand() % 100) / 50.0f;
    fuzz.run(10);
    if (rand() % 50 == 0) fuzz.p.answer(Answer::Ok, 1600, fuzz.now);
  }
  CHECK(fuzz.starts > 20 && !fuzz.leaked);
  CHECK(fuzz.starts == fuzz.sends + fuzz.drops + (fuzz.p.recording() ? 1 : 0));
  report("TINKER-F3", "recording state, which lights REC, never outlives the hold; limits and wiping work");
}

static void testWav() {
  auto b = wav(160);
  Pcm pcm;
  CHECK(parseWav(b.data(), b.size(), pcm) && pcm.samples == 160 && pcm.data == b.data() + 44);
  for (size_t n = 0; n < b.size(); n++) CHECK(!parseWav(b.data(), n, pcm));  // cut off anywhere
  for (int at : {0, 8, 20, 22, 24, 34, 43}) {  // wrong type, rate, channels, bits or length
    auto bad = b;
    bad[at] ^= 0x7F;
    CHECK(!parseWav(bad.data(), bad.size(), pcm));
  }
  CHECK(urlAllowed("http://pet.example/talk", false) && urlAllowed("https://pet.example", true));
  CHECK(!urlAllowed("https://pet.example", false) && !urlAllowed("", true));
  CHECK(!urlAllowed("http://", true) && !urlAllowed("ftp://pet.example", true));
  report("TINKER-F4", "upload WAV is valid, damaged replies are refused and the server URL is checked");
}

static void testNoServer() {
  Sim s(false, false);
  s.run(10000);
  CHECK(s.is(Face::Idle) && !s.p.offline());
  s.hold(1000);
  CHECK(s.starts == 0 && s.is(Face::Happy));  // holding hands still gets a smile
  s.run(4000);
  CHECK(s.is(Face::Idle));
  s.tap();
  CHECK(s.is(Face::Happy));
  s.run(4000);
  s.in.y = 0.5f;
  s.run(200);
  CHECK(s.is(Face::Happy));
  report("TINKER-F5", "with no server set, faces, touch and motion run and nothing records");
}

static void testOfflineTiming() {
  const uint32_t radio = 3500;  // assumed time for the radio to notice the loss
  for (int start = 0; start < 4; start++) {
    Sim s;
    if (start == 1) s.hold(1000);  // thinking
    if (start == 2) {              // speaking a long reply
      s.hold(1000);
      s.p.answer(Answer::Ok, SAMPLE_RATE * 15, s.now);
    }
    if (start == 3) s.in.paw = true;  // still recording
    s.run(radio);
    s.in.wifi = false;
    s.run(5000 - radio - 10);
    CHECK(s.is(Face::Offline) && !s.p.speaking());
    CHECK(start != 3 || (s.drops == 1 && s.sends == 0));
  }
  Sim s;
  s.in.wifi = false;
  s.run(300);
  s.in.wifi = true;
  s.run(1000);
  CHECK(s.is(Face::Idle));  // a blip
  s.in.wifi = false;
  s.run(1000);
  s.tap();
  CHECK(s.is(Face::Happy));
  s.run(HAPPY_MS + 20);
  CHECK(s.is(Face::Offline));
  s.hold(1000);
  CHECK(s.starts == 0 && s.is(Face::Offline));
  s.in.wifi = true;
  s.run(20);
  CHECK(s.is(Face::Idle));
  report("TINKER-F6", "offline face within 5 s from every state, if the radio reports the loss within 3.5 s");
}

static void testTransitions() {
  // Columns: PawHeld PawReleased RecordingDropped ReplyReady ReplyFailed Petted Shaken PickedUp WifiLost
  // WifiBack MoodOver. Letters: Idle Listening Thinking Happy Offline.
  const char* expected[5] = {"LIIIIHHHOII", "LTILLLLLOLL", "TTTHITTTOTT", "LHHHHHHHOHI", "OOOOOHHHOIO"};
  const std::string letters = "ILTHO";
  for (int f = 0; f < 5; f++)
    for (int e = 0; e < 11; e++) {
      const Face got = nextFace(static_cast<Face>(f), static_cast<Event>(e));
      if (letters[static_cast<int>(got)] != expected[f][e] && why.empty())
        why = "face " + std::to_string(f) + ", event " + std::to_string(e);
    }
  report("TINKER-A1", "all 55 pairs of face and event lead to the expected face");
}

struct MockServer : Server {
  int status = 200, calls = 0;
  uint32_t heard = 0;
  std::vector<uint8_t> body;
  int post(const uint8_t* w, size_t len, uint8_t* reply, size_t cap, size_t& got) override {
    calls++;
    Pcm p;
    heard = parseWav(w, len, p) ? p.samples : 0;
    if (status <= 0) return status;
    got = body.size() < cap ? body.size() : cap;
    memcpy(reply, body.data(), got);
    return status;
  }
};

// One whole turn: hold the paw, record, let go, ask the server, hand the answer to the pet.
static bool talk(Sim& s, MockServer& server) {
  std::vector<uint8_t> rec(WAV_HEADER + 32000), reply(WAV_HEADER + 32000);
  Recorder r;
  r.use(rec.data(), rec.size());
  const int16_t sound[160] = {5, 6, 7};
  const int sent = s.sends;
  s.in.paw = true;
  for (int i = 0; i < 50; i++) {
    s.run(10);
    if (s.p.recording()) r.add(sound, 160, s.in.paw);
  }
  s.in.paw = false;
  s.run(10);
  if (s.sends != sent + 1) return false;
  CHECK(s.is(Face::Thinking));
  Pcm pcm;
  const Answer a = ask(server, rec.data(), r.finish(), reply.data(), reply.size(), pcm);
  CHECK(server.heard == r.samples() && r.samples() > 0);
  return s.p.answer(a, pcm.samples, s.now);
}

static void testMockServer() {
  Sim s;
  MockServer server;
  server.body = wav(SAMPLE_RATE / 2);
  CHECK(talk(s, server) && s.p.speaking() && s.is(Face::Happy));
  s.tap();
  s.run(400);
  CHECK(s.p.speaking());  // a touch does not cut the reply short
  s.run(500);
  CHECK(!s.p.speaking() && s.is(Face::Idle));

  auto cut = server.body;
  cut.resize(1000);
  const std::vector<uint8_t> text = {'o', 'o', 'p', 's'};
  const struct { int status; std::vector<uint8_t> body; } bad[] = {
      {0, {}}, {-1, {}}, {500, server.body}, {200, {}}, {200, text}, {200, cut}, {200, wav(20000)}};
  for (auto& b : bad) {
    MockServer m;
    m.status = b.status;
    m.body = b.body;
    CHECK(!talk(s, m) && m.calls == 1);
    CHECK(s.is(Face::Idle) && !strcmp(s.p.caption(), "no answer"));
    s.tap();
    CHECK(s.is(Face::Happy));
    s.run(HAPPY_MS + 20);
  }

  s.hold(1000);  // the server never answers
  s.in.netBusy = true;
  s.run(THINK_MS + 20);
  CHECK(s.is(Face::Idle) && !s.p.answer(Answer::Ok, 1600, s.now));
  const int starts = s.starts;
  s.hold(500);  // the old upload still uses the buffer
  CHECK(s.starts == starts);
  s.in.netBusy = false;
  s.run(HAPPY_MS + 20);

  s.hold(1000);  // Wi-Fi drops while thinking
  s.in.wifi = false;
  s.run(1000);
  CHECK(s.is(Face::Offline) && !s.p.answer(Answer::Ok, 1600, s.now) && s.is(Face::Offline));
  const int calls = server.calls;
  CHECK(!talk(s, server) && server.calls == calls);  // offline: nothing recorded or sent
  s.in.wifi = true;
  s.run(50);
  CHECK(talk(s, server) && s.p.speaking());
  report("TINKER-A2", "mock server (no real HTTP): reply plays, seven bad answers, a timeout and lost Wi-Fi fall back");
}

int main() {
  testFaces();
  testReactions();
  testRecording();
  testWav();
  testNoServer();
  testOfflineTiming();
  testTransitions();
  testMockServer();
  return failures ? 1 : 0;
}
