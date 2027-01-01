#pragma once
// Music: standard media keys. Needs only Bluetooth, no companion app.
#include "mode.h"

struct MusicMode : Mode {
  const char* name() const override { return "Music"; }
  bool needsApp() const override { return false; }
  bool turn(int clicks, Outbox& out) const override { return out.volume(clicks); }
  bool press(Slot slot, Outbox& out) const override {
    switch (slot) {
      case Slot::Primary: return out.key(kKeyPlayPause);
      case Slot::Next: return out.key(kKeyNext);
      case Slot::Previous: return out.key(kKeyPrevious);
      default: return false;
    }
  }
};
