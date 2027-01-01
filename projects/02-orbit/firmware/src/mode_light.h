#pragma once
// Light: brightness and scenes, carried out by the companion app.
#include "mode.h"

struct LightMode : Mode {
  const char* name() const override { return "Light"; }
  bool needsApp() const override { return true; }
  bool turn(int clicks, Outbox& out) const override { return out.app(Action::LightLevel, clicks); }
  bool press(Slot slot, Outbox& out) const override {
    switch (slot) {
      case Slot::Primary: return out.app(Action::LightToggle);
      case Slot::Next: return out.app(Action::LightNextScene);
      case Slot::Previous: return out.app(Action::LightPreviousScene);
      default: return false;
    }
  }
};
