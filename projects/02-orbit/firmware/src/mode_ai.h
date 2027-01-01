#pragma once
// AI: scroll, open, accept and reject, carried out by the companion app.
// The dial never records, and never holds an AI key.
#include "mode.h"

struct AiMode : Mode {
  const char* name() const override { return "AI"; }
  bool needsApp() const override { return true; }
  bool turn(int clicks, Outbox& out) const override { return out.app(Action::AiScroll, clicks); }
  bool press(Slot slot, Outbox& out) const override {
    switch (slot) {
      case Slot::Primary: return out.app(Action::AiOpen);
      case Slot::Next: return out.app(Action::AiAccept);
      case Slot::Previous: return out.app(Action::AiReject);
      default: return false;
    }
  }
};
