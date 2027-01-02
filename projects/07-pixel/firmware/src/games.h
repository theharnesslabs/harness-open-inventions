// Three original games. All shapes, sounds and levels are made by this code.
// To add one: copy a class, add it to Console in console.h and list it in ASSETS.
#pragma once
#include "engine.h"

namespace hh {

// ---- Licenses: every game and asset must be listed, or the tests fail ----
struct Asset { const char *id, *license, *source; };
constexpr Asset ASSETS[] = {
    {"FONT", "CC0-1.0", "drawn for this project in engine.h"},
    {"RUNNER", "CC0-1.0", "code-drawn in games.h"},
    {"PUZZLE", "CC0-1.0", "code-drawn in games.h"},
    {"MAZE", "CC0-1.0", "code-drawn in games.h"},
};
inline bool licensed(const Asset* list, size_t n, const char* id) {
  for (size_t i = 0; i < n; i++) {
    const Asset& a = list[i];
    if (strcmp(a.id, id)) continue;
    return a.license && a.source && *a.source && (!strcmp(a.license, "CC0-1.0") || !strcmp(a.license, "MIT"));
  }
  return false;
}

// ---- Runner: jump up rising steps and over gaps ----
class Runner : public Game {
 public:
  static constexpr int COL = 40, COLS = 10, LEFT = 60, WIDE = 12, PIT = -99, BASE = 220;
  int h[COLS], scroll, feet, vel, dist, cool, level, speed;  // feet and vel in 1/16 px
  bool standing, over;
  uint16_t best = 0;

  const char* name() const override { return "RUNNER"; }
  int ground(int x) const { return h[(x + scroll) / COL] * 16; }
  int score() const { return dist / COL; }

  void start(Api& a) override {
    a.load(&best, sizeof best);
    level = 32;
    for (int& c : h) c = level;
    scroll = vel = dist = cool = 0;
    speed = 3;
    feet = level * 16;
    standing = true;
    over = false;
  }
  void persist(Api& a) override {
    if (score() > best) best = score() > 65535 ? 65535 : score();
    a.save(&best, sizeof best);
  }
  void frame(Api& a) override {
    if (!over) move(a);
    else if (a.pressed(BTN_A)) start(a);
    draw(a.draw);
  }

 private:
  int nextColumn(Api& a) {  // at least three flat columns follow each event
    if (cool > 0) { cool--; return level; }
    cool = 3 + a.rnd(3);
    int kind = a.rnd(3);
    if (kind == 0) return PIT;
    level += (kind == 1 && level < 96) || level == 16 ? 16 : -16;
    return level;
  }
  void move(Api& a) {
    if (standing && a.pressed(BTN_A | BTN_UP)) { standing = false; vel = 128; a.beep(620, 50); }
    if (!standing) {
      vel -= 10;
      feet += vel;
      int g = under();
      if (vel <= 0 && feet <= g) { feet = g; vel = 0; standing = true; }
    }
    speed = dist > 8000 ? 5 : dist > 3000 ? 4 : 3;
    scroll += speed;
    dist += speed;
    if (scroll >= COL) {
      scroll -= COL;
      memmove(h, h + 1, sizeof h - sizeof h[0]);
      h[COLS - 1] = nextColumn(a);
    }
    int g = under();
    if (vel <= 0 && g > feet && g - feet <= 64) { feet = g; vel = 0; standing = true; }  // 4 px of mercy
    if (feet != g) standing = false;  // walked off an edge
    if (g - feet > 64 || feet < -640) { over = true; a.beep(150, 300); persist(a); }
  }
  int under() const { int l = ground(LEFT), r = ground(LEFT + WIDE - 1); return l > r ? l : r; }
  void draw(Canvas& c) const {
    c.clear();
    for (int i = 0; i < COLS; i++) {
      if (h[i] == PIT) continue;
      int x = i * COL - scroll, y = BASE - h[i];
      c.rect(x, y, COL, H - y, SLATE);
      c.rect(x, y, COL, 3, TEAL);
      c.rect(x, y, 2, 8, TEAL);  // notch, so flat ground still shows speed
    }
    int y = BASE - feet / 16 - 16;
    c.rect(LEFT, y, WIDE, 16, over ? CORAL : AMBER);
    c.rect(LEFT + 7, y + 3, 3, 4, NIGHT);
    char t[40];
    snprintf(t, sizeof t, "%d  BEST %d", score(), (int)best);
    c.text(8, 8, t, INK);
    if (over) c.center(50, "A: RUN AGAIN", INK, 3);
  }
};

// ---- Puzzle: line up every notch. Sliding a bar drags the one below the other way ----
class Puzzle : public Game {
 public:
  static constexpr int CELLS = 7, GOAL = 3, MAX_ROWS = 6;
  int pos[MAX_ROWS], rows, row, moves, win;
  uint16_t level = 1;

  const char* name() const override { return "PUZZLE"; }
  bool solved() const {
    for (int i = 0; i < rows; i++) if (pos[i] != GOAL) return false;
    return true;
  }
  void start(Api& a) override {
    a.load(&level, sizeof level);
    if (level < 1 || level > 999) level = 1;
    deal(a);
  }
  void persist(Api& a) override { a.save(&level, sizeof level); }
  void frame(Api& a) override {
    if (win > 0) {
      if (--win == 0) deal(a);
    } else {
      if (a.pressed(BTN_UP) && row > 0) row--;
      if (a.pressed(BTN_DOWN) && row < rows - 1) row++;
      int d = (a.pressed(BTN_RIGHT) ? 1 : 0) - (a.pressed(BTN_LEFT) ? 1 : 0);
      if (d) { slide(row, d); moves++; a.beep(300 + 60 * pos[row], 30); }
      if (d && solved()) {
        win = 30;
        if (level < 999) level++;
        persist(a);
        a.beep(1200, 200);
      }
    }
    draw(a.draw);
  }

 private:
  void slide(int r, int d) {
    pos[r] = (pos[r] + d + CELLS) % CELLS;
    if (r + 1 < rows) pos[r + 1] = (pos[r + 1] - d + CELLS) % CELLS;
  }
  void deal(Api& a) {  // scrambled only by legal moves, so always solvable
    rows = level + 2 > MAX_ROWS ? MAX_ROWS : level + 2;
    row = moves = win = 0;
    for (int& p : pos) p = GOAL;
    for (int i = 0; i < rows; i++) slide(i, a.rnd(CELLS));
    if (solved()) slide(0, 1);
  }
  void draw(Canvas& c) const {
    c.clear();
    c.rect(48 + GOAL * 32, 36, 32, rows * 28 + 12, win ? AMBER : DIM);
    for (int i = 0; i < rows; i++) {
      int y = 42 + i * 28;
      uint8_t col = win ? TEAL : i == row ? AMBER : SLATE;
      c.rect(48, y, pos[i] * 32, 24, col);
      c.rect(48 + (pos[i] + 1) * 32, y, (CELLS - 1 - pos[i]) * 32, 24, col);
    }
    char t[40];
    snprintf(t, sizeof t, win ? "LINED UP IN %d" : "LEVEL %d  MOVES %d", win ? moves : (int)level, moves);
    c.text(8, 8, t, INK);
    c.center(224, "EACH BAR DRAGS THE NEXT ONE BACK", SLATE);
  }
};

// ---- Maze: explore by lamplight. One hammer per level breaks one wall ----
class Maze : public Game {
 public:
  static constexpr int GW = 19, GH = 13, CELL = 16;
  static constexpr int DX[4] = {0, 0, -1, 1}, DY[4] = {-1, 1, 0, 0};  // up, down, left, right
  bool wall[GH][GW], seen[GH][GW], hammer;
  int x, y, face, wait;
  uint16_t level = 1;

  const char* name() const override { return "MAZE"; }
  void start(Api& a) override {
    a.load(&level, sizeof level);
    if (level < 1 || level > 999) level = 1;
    build();
  }
  void persist(Api& a) override { a.save(&level, sizeof level); }

  void build() {  // the level number is the seed: same level, same maze
    memset(wall, 1, sizeof wall);
    memset(seen, 0, sizeof seen);
    uint32_t r = level * 2654435761u | 1;
    int stack[(GW / 2) * (GH / 2)], top = 0;
    stack[0] = GW + 1;
    wall[1][1] = false;
    while (top >= 0) {
      int cx = stack[top] % GW, cy = stack[top] / GW, open[4], n = 0;
      for (int d = 0; d < 4; d++) {
        int nx = cx + 2 * DX[d], ny = cy + 2 * DY[d];
        if (inside(nx, ny) && wall[ny][nx]) open[n++] = d;
      }
      if (!n) { top--; continue; }
      int d = open[shuffle(r) % n];
      wall[cy + DY[d]][cx + DX[d]] = wall[cy + 2 * DY[d]][cx + 2 * DX[d]] = false;
      stack[++top] = (cy + 2 * DY[d]) * GW + cx + 2 * DX[d];
    }
    x = y = 1;
    face = 3;
    wait = 0;
    hammer = true;
    look();
  }
  void frame(Api& a) override {
    if (wait > 0) wait--;
    if (a.pressed(BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)) wait = 0;
    for (int d = 0; d < 4; d++) {
      if (!a.held(1u << d)) continue;
      face = d;
      if (!wait && !wall[y + DY[d]][x + DX[d]]) { x += DX[d]; y += DY[d]; wait = 5; look(); }
      break;
    }
    int bx = x + DX[face], by = y + DY[face];
    if (a.pressed(BTN_A) && hammer && inside(bx, by) && wall[by][bx]) {
      wall[by][bx] = hammer = false;
      a.beep(200, 120);
    }
    if (x == GW - 2 && y == GH - 2) {
      if (level < 999) level++;
      persist(a);
      a.beep(1000, 200);
      build();
    }
    draw(a.draw);
  }

 private:
  static bool inside(int cx, int cy) { return cx > 0 && cy > 0 && cx < GW - 1 && cy < GH - 1; }
  void look() {
    for (int cy = y - 2; cy <= y + 2; cy++)
      for (int cx = x - 2; cx <= x + 2; cx++)
        if (cx >= 0 && cy >= 0 && cx < GW && cy < GH) seen[cy][cx] = true;
  }
  void draw(Canvas& c) const {
    c.clear();
    auto cell = [&](int cx, int cy, int inset, uint8_t col) {
      c.rect(8 + cx * CELL + inset, 28 + cy * CELL + inset, CELL - 2 * inset, CELL - 2 * inset, col);
    };
    for (int cy = 0; cy < GH; cy++)
      for (int cx = 0; cx < GW; cx++)
        if (seen[cy][cx]) cell(cx, cy, 0, wall[cy][cx] ? TEAL : DIM);
    cell(GW - 2, GH - 2, 3, CORAL);
    cell(x, y, 2, AMBER);
    cell(x, y, 6, NIGHT);
    c.rect(14 + x * CELL + DX[face] * 5, 34 + y * CELL + DY[face] * 5, 4, 4, INK);
    char t[40];
    snprintf(t, sizeof t, "LEVEL %d  %s", (int)level, hammer ? "A: BREAK A WALL" : "HAMMER USED");
    c.text(8, 8, t, INK);
  }
};

}  // namespace hh
