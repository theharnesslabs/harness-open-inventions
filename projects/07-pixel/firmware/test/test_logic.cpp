// Desktop simulator and tests. Time is simulated.
// Run: g++ -std=c++17 -O1 -Isrc test/test_logic.cpp -o sim && ./sim
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <string>
#include "console.h"
using namespace hh;

static int failures = 0;
struct Test {
  const char *id, *shown;
  std::string why;
  void check(bool ok, const char* what) { if (!ok) why += std::string(why.empty() ? "" : "; ") + what; }
  ~Test() {
    printf("%s %s %s\n", why.empty() ? "PASS" : "FAIL", id, why.empty() ? shown : why.c_str());
    failures += !why.empty();
  }
};

struct MemStore : Store {
  uint8_t data[4][64] = {};
  bool card = false;
  int tornAt = -1, writes = 0;  // tornAt: power dies after this many bytes
  bool read(int s, void* d, size_t n) override { if (s > 1 && !card) return false; memcpy(d, data[s], n); return true; }
  bool write(int s, const void* d, size_t n) override {
    writes++;
    if (s > 1 && !card) return false;
    if (tornAt >= 0) { memcpy(data[s], d, tornAt); return false; }
    memcpy(data[s], d, n);
    return true;
  }
};

struct Sim {  // the device loop, with a modeled clock and a pretend LCD
  std::unique_ptr<Console> con;
  Console& c;
  Buttons buttons;
  Pacer pacer;
  uint8_t panel[H][W];
  uint32_t us = 0;
  uint16_t raw = 0;
  Sim(Store& s, int mask, uint32_t seed = 7) : con(new Console(s)), c(*con) {
    memset(panel, 0xEE, sizeof panel);
    c.begin(mask, seed);
  }
  void pass(uint32_t ms) { while (ms--) { us += 1000; if (us / 1000 % SCAN_MS == 0) buttons.scan(raw); } }
  void frame(uint16_t now = 0, Power p = Power::Unknown) {
    raw = now;
    do pass(1); while (!pacer.due(us));
    c.tick(buttons.take(), us / 1000, p);
    FlushStats f = c.canvas.flush([&](int x, int y, int w) {
      for (int r = y; r < y + TILE; r++) memcpy(&panel[r][x], &c.canvas.px[r][x], w);
    });
    pass((modelFrameUs(f) + 999) / 1000);
    c.meter.record(us - pacer.slot, pacer.skipped);
  }
  void tap(uint16_t b, Power p = Power::Unknown) { for (int i = 0; i < 6; i++) frame(i < 3 ? b : 0, p); }
};

static int mazeStep(const Maze& m) {  // direction of the shortest way out, or -1
  int dist[Maze::GH][Maze::GW] = {}, q[Maze::GW * Maze::GH], head = 0, tail = 0;
  q[tail++] = (Maze::GH - 2) * Maze::GW + Maze::GW - 2;
  dist[Maze::GH - 2][Maze::GW - 2] = 1;
  while (head < tail) {
    int x = q[head] % Maze::GW, y = q[head++] / Maze::GW;
    for (int d = 0; d < 4; d++) {
      int nx = x + Maze::DX[d], ny = y + Maze::DY[d];
      if (m.wall[ny][nx] || dist[ny][nx]) continue;
      dist[ny][nx] = dist[y][x] + 1;
      if (nx == m.x && ny == m.y) return d ^ 1;
      q[tail++] = ny * Maze::GW + nx;
    }
  }
  return -1;
}

static uint16_t bot(Console& c, int f) {  // plays fairly, through the buttons
  static uint16_t tap = 0;
  if (c.game == 0) {
    const Runner& r = c.runner;
    int front = Runner::LEFT + Runner::WIDE - 1;
    bool jump = r.ground(front + 2 * r.speed) < 0;
    for (int d = 1; d <= 5 * r.speed; d++) jump |= r.ground(front + d) > r.feet;
    return r.standing && !r.over && jump ? BTN_A : 0;
  }
  if (f % 4 == 0) {
    if (c.game == 1) {
      const Puzzle& p = c.puzzle;
      int want = 0;
      while (want < p.rows - 1 && p.pos[want] == Puzzle::GOAL) want++;
      tap = p.win ? 0 : want < p.row ? BTN_UP : want > p.row ? BTN_DOWN : BTN_RIGHT;
    } else {
      int d = mazeStep(c.maze);
      tap = d < 0 ? 0 : 1u << d;
    }
  }
  return f % 4 < 2 ? tap : 0;
}

static void testControls() {
  Test t{"PIXEL-F1", "200 Hz scan; bounce ignored, 15 ms press seen, quick taps kept, modeled worst delay under 80 ms", ""};
  Buttons b;
  t.check(1000 / SCAN_MS == 200, "scan rate isn't 200 Hz");
  for (int i = 0; i < 50; i++) b.scan(i % 3 ? BTN_A : 0);
  b.scan(0);
  t.check(b.take().pressed == 0, "bounce counted as a press");
  for (int i = 0; i < DEBOUNCE_SCANS; i++) { t.check(b.take().pressed == 0, "press came early"); b.scan(BTN_A | BTN_L); }
  Input in = b.take();
  t.check(in.pressed == (BTN_A | BTN_L) && in.held == in.pressed, "press of two buttons missed");
  for (int i = 0; i < 20; i++) b.scan(BTN_A | BTN_L);
  t.check(b.take().pressed == 0, "held button pressed again");
  for (int i = 0; i < 3; i++) b.scan(0);
  for (int i = 0; i < 3; i++) b.scan(BTN_B);
  for (int i = 0; i < 3; i++) b.scan(0);
  in = b.take();
  t.check(in.pressed == BTN_B && in.held == 0, "tap between frames lost");
  FlushStats busiest;  // debounce, then wait for a frame, then the heaviest frame the limit allows
  busiest.us = FLUSH_US;
  busiest.drawn = 2 * W * H;
  t.check(DEBOUNCE_SCANS * SCAN_MS * 1000 + FRAME_US + modelFrameUs(busiest) < 80000, "modeled delay reaches 80 ms");
}

static void testPartialUpdates() {
  Test t{"PIXEL-F2", "only changed tiles are sent; busy frames stop at the limit and no tile starves", ""};
  auto c = std::make_unique<Canvas>();
  int count[TY][TX] = {};
  auto send = [&](int x, int y, int w) { for (int i = x; i < x + w; i += TILE) count[y / TILE][i / TILE]++; };
  c->invalidate();
  c->clear();
  FlushStats f = c->flush(send);
  t.check(f.pending && f.tiles < TX * TY && f.us <= FLUSH_US, "full screen wasn't split");
  f = c->flush(send);
  t.check(!f.pending, "full screen took over two frames");
  t.check(c->flush(send).tiles == 0, "unchanged screen was sent again");
  c->rect(100, 100, 1, 1, INK);
  t.check(c->flush(send).tiles == 1, "one pixel should send one tile");
  c->rect(-50, -50, 60, 60, INK);
  c->rect(310, 230, 500, 500, INK);
  c->rect(400, 10, 5, 5, INK);
  t.check(c->flush(send).tiles == 2, "clipping is wrong");
  memset(count, 0, sizeof count);
  for (int i = 0; i < 4; i++) {
    c->clear(i % 2 ? AMBER : TEAL);
    t.check(c->flush(send).us <= FLUSH_US, "send limit exceeded");
  }
  for (auto& row : count) for (int n : row) t.check(n > 0, "a tile starved");
}

static void testApi() {
  Test t{"PIXEL-F3", "draw clips, input reads, sound starts silent, ends and obeys volume, save round-trips and rejects oversize", ""};
  MemStore s;
  Console* c = new Console(s);
  Api& a = c->api;
  int16_t out[2 * 2205];
  auto peak = [&] { int p = 0; c->synth.render(out, 2205); for (int v : out) p = std::max(p, std::abs(v)); return p; };
  a.draw.text(-5, 236, "EDGE?", INK);
  a.in = {BTN_A, BTN_B};
  t.check(a.held(BTN_A) && a.pressed(BTN_B) && !a.pressed(BTN_A), "input is wrong");
  t.check(peak() == 0, "made sound before any beep");
  a.beep(440, 50);
  int p = peak();
  t.check(p > 0 && p <= AUDIO_PEAK, "beep missing or too loud");
  t.check(peak() == 0, "beep didn't end");
  c->synth.volume = 0;
  a.beep(440, 50);
  t.check(peak() == 0, "volume 0 isn't silent");
  c->synth.volume = 255;
  a.beep(0, 65535);
  t.check(peak() <= AUDIO_PEAK, "bad volume got past the limit");
  char big[BLOB + 1] = "0123456789abcdef", back[BLOB] = {};
  t.check(!a.save(big, sizeof big) && !a.load(big, sizeof big) && !a.dirty, "oversize save accepted");
  t.check(a.save(big, BLOB) && a.dirty && a.load(back, BLOB) && !memcmp(big, back, BLOB), "save lost data");
  a.slot = 1;
  a.load(back, BLOB);
  t.check(back[0] == 0, "one game can read another's save");
  delete c;
}

static void testGames() {
  Test t{"PIXEL-F4", "mask opens runner, puzzle or maze, no mask opens the menu; 300 mazes have a way out", ""};
  MemStore s;
  const char* names[] = {"RUNNER", "PUZZLE", "MAZE"};
  t.check(maskCode(0) == 0 && maskCode(MASK_0 | BTN_A) == 1 && maskCode(MASK_1) == 2 && maskCode(MASK_0 | MASK_1) == 3, "mask code wrong");
  for (int m = 1; m <= 3; m++) {
    Sim sim(s, m);
    sim.frame();
    t.check(sim.c.screen == Screen::Title && !strcmp(sim.c.games[sim.c.game]->name(), names[m - 1]), "mask opened the wrong game");
    sim.tap(BTN_B);
    t.check(sim.c.screen == Screen::Menu, "title can't reach the menu");
  }
  Sim sim(s, 0);
  sim.frame();
  t.check(sim.c.screen == Screen::Menu, "no mask should open the menu");
  sim.tap(BTN_DOWN);
  sim.tap(BTN_START);
  t.check(sim.c.screen == Screen::Play && sim.c.game == 1, "menu can't start another game");
  Maze m;
  for (m.level = 1; m.level <= 300; m.level++) { m.build(); t.check(mazeStep(m) >= 0, "maze without a way out"); }
  Sim idle(s, 1);
  idle.tap(BTN_A);
  for (int i = 0; i < 2000; i++) idle.frame();
  t.check(idle.c.runner.over, "runner can't be lost");
}

static void testSimulator() {
  Test run{"PIXEL-A1", "a bot plays 3 simulated minutes of each game through the real buttons and flush code", ""};
  Test time{"PIXEL-A2", "modeled frame time is on budget in 99% of frames for each game; overload is caught; report is right", ""};
  for (int g = 0; g < GAMES; g++) {
    MemStore s;
    Sim sim(s, g + 1);
    sim.tap(BTN_A);
    run.check(sim.c.screen == Screen::Play, "game didn't start");
    for (int f = 0; f < 5400; f++) sim.frame(bot(sim.c, f));
    if (g == 0) run.check(!sim.c.runner.over && sim.c.runner.score() > 300, "runner bot crashed");
    if (g == 1) run.check(sim.c.puzzle.level > 10, "puzzles weren't solved");
    if (g == 2) run.check(sim.c.maze.level > 5, "mazes weren't solved");
    const FrameMeter m = sim.c.meter;
    time.check(m.total >= 5400 && m.pass(), "a game misses 30 fps in the model");
    time.check(m.worstUs <= FRAME_US, "a modeled frame ran over budget");
    printf("  %s: %u frames, %u late, worst %u us (model, not measured)\n", sim.c.games[g]->name(), (unsigned)m.total,
           (unsigned)m.late, (unsigned)m.worstUs);
    sim.tap(BTN_START);
    sim.frame();
    run.check(sim.c.screen == Screen::Pause && !memcmp(sim.panel, sim.c.canvas.px, sizeof sim.panel), "LCD doesn't match the picture");
    run.check(s.writes > 0, "progress wasn't saved");
  }
  auto c = std::make_unique<Canvas>();
  c->invalidate();
  c->clear();
  time.check(modelFrameUs(c->flush([](int, int, int) {}, 1 << 30)) > FRAME_US, "model misses an unsplit full screen");
  FrameMeter m;
  time.check(!m.pass(), "no frames counted as a pass");
  for (int i = 0; i < 99; i++) m.record(20000);
  m.record(FRAME_US + 1);
  time.check(m.pass() && m.late == 1 && m.worstUs == FRAME_US + 1, "99% should pass");
  m.record(20000, 1);
  time.check(!m.pass() && m.late == 2, "skipped frame not counted");
  Pacer p;
  p.begin(0xFFFFFF00u);
  time.check(p.due(0xFFFFFF00u) && !p.due(50) && p.due(0xFFFFFF00u + FRAME_US) && !p.skipped, "pacer breaks when micros() wraps");
  time.check(p.due(0xFFFFFF00u + 4 * FRAME_US) && p.skipped == 2, "pacer hides skipped frames");
}

static void testSaves() {
  Test t{"PIXEL-F5", "torn writes keep the last save; low battery saves, empty stops play and writes; bad readings never hide it", ""};
  for (int cut = 0; cut < 64; cut++) {
    MemStore s;
    Vault v(s), after(s);
    t.check(!after.load() && after.rec.volume == 3, "empty store should give defaults");
    for (int i = 1; i <= 2; i++) { v.rec.blob[0][0] = i; t.check(v.save(), "save failed"); }
    s.tornAt = cut;
    v.rec.blob[0][0] = 3;
    t.check(!v.save() && !v.save(), "torn write reported as saved");
    t.check(after.load() && after.rec.blob[0][0] == 2, "torn write lost the last save");
    s.tornAt = -1;
    t.check(v.save() && after.load() && after.rec.blob[0][0] == 3, "no recovery after a torn write");
  }
  MemStore card;
  card.card = true;
  Vault a(card), b(card);
  a.rec.volume = 9;
  a.save();
  memset(card.data, 0xFF, 128);
  t.check(b.load() && b.rec.volume == 9, "card copy not used when flash is blank");
  card.data[3][9] ^= 1;
  t.check(!b.load() && b.rec.volume == 3, "damaged save accepted");

  BatteryGuard g;
  auto feed = [&](int mv, int n) { while (n--) g.sample(mv); return g.state; };
  t.check(feed(0, 9) == Power::Unknown && feed(3900, 1) == Power::Ok, "start state wrong");
  t.check(feed(3400, 2) == Power::Ok && feed(3400, 1) == Power::Low, "dip filter wrong");
  t.check(feed(0, 20) == Power::Low && feed(9999, 9) == Power::Low, "lost sensor hid a low battery");
  t.check(feed(3550, 9) == Power::Low && feed(3200, 3) == Power::Critical, "critical missed");
  t.check(feed(3600, 50) == Power::Critical && feed(3700, 3) == Power::Ok, "recovery wrong");
  t.check(feed(0, 5) == Power::Unknown, "lost sensor still shown as ok");
  for (int i = 0; i < 3; i++) g.sample(i % 2 ? 3290 : 3490);
  t.check(g.state == Power::Low, "noise around critical hid a low battery");

  MemStore s;
  Sim sim(s, 1);
  sim.tap(BTN_A);
  for (int f = 0; f < 100; f++) sim.frame(bot(sim.c, f));
  t.check(s.writes == 0, "wrote with nothing to save");
  sim.frame(0, Power::Low);
  t.check(s.writes > 0 && sim.c.screen == Screen::Play, "low battery didn't save, or stopped play");
  Vault saved(s);
  t.check(saved.load() && saved.rec.blob[0][0] > 0, "runner score missing after low battery");
  for (int f = 0; f < 100; f++) sim.frame(bot(sim.c, f), Power::Low);
  sim.frame(0, Power::Critical);
  int writes = s.writes, dist = sim.c.runner.dist;
  for (int f = 0; f < 60; f++) sim.tap(f % 2 ? BTN_R : BTN_START, Power::Critical);
  t.check(sim.c.screen == Screen::Empty && s.writes == writes && sim.c.runner.dist == dist, "kept playing or writing on an empty battery");
  sim.frame(0, Power::Ok);
  t.check(sim.c.screen == Screen::Menu, "no way back after charging");
}

static void testLicenses() {
  const size_t n = sizeof ASSETS / sizeof ASSETS[0];
  Test only{"PIXEL-F6", "the asset list holds the font and the three built-in games, nothing else", ""};
  only.check(n == GAMES + 1, "unexpected asset listed");
  Test t{"PIXEL-A3", "font and every game have an allowed license and a source; missing or unknown ones fail", ""};
  MemStore s;
  auto c = std::make_unique<Console>(s);
  t.check(licensed(ASSETS, n, "FONT"), "font has no license");
  for (Game* g : c->games) t.check(licensed(ASSETS, n, g->name()), "a game has no license");
  const Asset bad[] = {{"A", "", "x"}, {"B", "UNKNOWN", "x"}, {"C", "MIT", ""}, {"D", nullptr, "x"}};
  for (const char* id : {"A", "B", "C", "D", "E"}) t.check(!licensed(bad, 4, id), "bad license accepted");
}

int main() {
  testControls();
  testPartialUpdates();
  testApi();
  testGames();
  testSimulator();
  testSaves();
  testLicenses();
  return failures ? 1 : 0;
}
