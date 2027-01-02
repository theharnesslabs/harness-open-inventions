// The console around the games: mask start screen, menu, pause, volume, safe saves.
#pragma once
#include "games.h"

namespace hh {

enum class Screen : uint8_t { Title, Menu, Play, Pause, Empty };

class Console {
 public:
  Canvas canvas;
  Synth synth;
  Vault vault;
  FrameMeter meter;  // reset when a game starts, shown on the pause screen
  Runner runner;
  Puzzle puzzle;
  Maze maze;
  Game* games[GAMES] = {&runner, &puzzle, &maze};
  Api api{canvas, synth, vault.rec};
  Screen screen = Screen::Menu;
  int game = 0;
  bool saveOk = true;

  explicit Console(Store& s) : vault(s) {}

  void begin(uint8_t mask, uint32_t seed) {  // the mask is read once, at power-on
    vault.load();
    synth.volume = vault.rec.volume;
    api.seed = seed ? seed : 1;
    canvas.invalidate();
    screen = mask >= 1 && mask <= GAMES ? Screen::Title : Screen::Menu;
    game = screen == Screen::Title ? mask - 1 : 0;
  }

  void tick(Input in, uint32_t nowMs, Power power) {  // once per frame
    if (power != power_) {
      power_ = power;
      if (power == Power::Low || power == Power::Critical) saveNow(nowMs);
      if (power == Power::Critical) screen = Screen::Empty;  // no game and no writes after this
      if (power == Power::Ok && screen == Screen::Empty) screen = Screen::Menu;
    }
    api.in = in;
    if (screen == Screen::Empty) return drawEmpty();

    if (api.pressed(BTN_L)) setVolume(-1);
    if (api.pressed(BTN_R)) setVolume(+1);
    const bool go = api.pressed(BTN_A | BTN_START);
    switch (screen) {
      case Screen::Title:
        if (go) play();
        else if (api.pressed(BTN_B | BTN_SELECT)) screen = Screen::Menu;
        break;
      case Screen::Menu:
        if (api.pressed(BTN_UP)) game = (game + GAMES - 1) % GAMES;
        if (api.pressed(BTN_DOWN)) game = (game + 1) % GAMES;
        if (go) play();
        break;
      case Screen::Play:
        if (api.pressed(BTN_START | BTN_SELECT)) {
          saveNow(nowMs);
          screen = api.pressed(BTN_START) ? Screen::Pause : Screen::Menu;
        }
        break;
      case Screen::Pause:
        if (api.pressed(BTN_START)) screen = Screen::Play;
        else if (api.pressed(BTN_SELECT)) screen = Screen::Menu;
        break;
      case Screen::Empty: break;
    }
    if (screen == Screen::Play) {
      // The press that started the game isn't a move in it.
      api.in.pressed = fresh_ ? 0 : in.pressed & ~(BTN_START | BTN_SELECT);
      fresh_ = false;
      games[game]->frame(api);
    } else {
      drawMenus();
    }
    if (power == Power::Low) {
      canvas.rect(0, 222, W, 18, CORAL);
      canvas.center(226, saveOk ? "LOW BATTERY - SAVED" : "LOW BATTERY - SAVE FAILED", INK);
    }
    if (api.dirty && nowMs - lastTry_ >= 10000) flushSave(nowMs);  // spares the flash
  }

 private:
  Power power_ = Power::Unknown;
  uint32_t lastTry_ = 0;
  bool fresh_ = false;

  void play() {
    api.slot = game;
    games[game]->start(api);
    meter.reset();
    fresh_ = true;
    screen = Screen::Play;
  }
  void setVolume(int by) {
    int v = vault.rec.volume + by;
    if (v < 0 || v > MAX_VOLUME) return;
    synth.volume = vault.rec.volume = v;
    api.dirty = true;
    api.beep(880, 40);
  }
  void saveNow(uint32_t nowMs) {
    if (screen == Screen::Play || screen == Screen::Pause) games[game]->persist(api);
    flushSave(nowMs);
  }
  void flushSave(uint32_t nowMs) {
    if (!api.dirty) return;
    lastTry_ = nowMs;
    saveOk = vault.save();
    api.dirty = !saveOk;
  }
  void drawEmpty() {
    canvas.clear();
    canvas.center(80, "BATTERY EMPTY", CORAL, 4);
    canvas.center(130, saveOk ? "YOUR GAME IS SAVED" : "THE LAST SAVE FAILED", INK);
    canvas.center(150, "SWITCH OFF AND CHARGE", INK);
  }
  void drawMenus() {
    char t[48];
    canvas.clear();
    if (screen == Screen::Title) {
      canvas.center(70, games[game]->name(), AMBER, 8);
      canvas.center(140, "A: PLAY   B: ALL GAMES", INK);
    } else if (screen == Screen::Menu) {
      canvas.center(20, "OPEN HANDHELD", TEAL, 4);
      for (int i = 0; i < GAMES; i++) {
        if (i == game) canvas.rect(60, 72 + i * 36, 200, 28, SLATE);
        canvas.center(78 + i * 36, games[i]->name(), i == game ? AMBER : INK, 3);
      }
    } else {
      canvas.center(50, "PAUSED", AMBER, 6);
      canvas.center(100, "START: GO ON   SELECT: MENU", INK);
      unsigned p = meter.onTimePermille();
      snprintf(t, sizeof t, "ON TIME %u.%u%%  WORST %u MS", p / 10, p % 10, (unsigned)(meter.worstUs / 1000));
      canvas.center(130, t, TEAL);
    }
    snprintf(t, sizeof t, "L - VOLUME %d - R%s", vault.rec.volume, saveOk ? "" : "   SAVE FAILED");
    canvas.center(200, t, INK);
  }
};

}  // namespace hh
