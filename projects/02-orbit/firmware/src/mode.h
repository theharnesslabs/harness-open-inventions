#pragma once
// What a mode is. To add one: copy mode_light.h, list it in orbit.h, raise kModes
// in settings.h and give it a style row in orbit_config.h.
#include "outbox.h"
#include "settings.h"

struct Mode {
  virtual ~Mode() = default;
  virtual const char* name() const = 0;
  virtual bool needsApp() const = 0;
  // Both return false if the action could not be taken.
  virtual bool turn(int clicks, Outbox& out) const = 0;
  virtual bool press(Slot slot, Outbox& out) const = 0;
};
