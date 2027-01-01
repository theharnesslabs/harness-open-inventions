# Brief for Tinker AI: Tempo

Design Tempo: a focus timer you set by turning, with vibration and fading light.

**Purpose:** Show one proven design remixed into another, and design for accessibility.

**For:** beginner makers who will print, assemble and customize it themselves.

## Design to these targets

- Size: About 90 mm wide x 60 mm tall
- Input: Turn for 1-90 minutes, tap to start or pause
- Output: Round display, vibration, light ring
- Connection: None needed
- Power: USB-C

## Use these parts unless you can justify a better choice

- 1 x Waveshare ESP32-S3-Knob-Touch-LCD-1.8
- 1 x 5 V addressable LED ring
- 1 x Small ESP32 board for the light
- 1 x Filament, weight, inserts

## It must be customizable

- diffuser_mm
- ring_outer_diameter_mm
- mark_height_mm
- base_style

## Safety limits

- Limit LED ring current in firmware and with a fuse or limiter.

## How to work

1. List what is missing or unconfirmed before designing.
2. Ask one question at a time, only when the answer changes the design.
3. Offer up to three concepts and wait for a choice.
4. Produce editable CAD, a parts list, firmware and a beginner build guide.
5. Run every check in `docs/07-tinker-ai-requirements.md` and report failures.

`REQUIREMENTS.md` has the full requirements and overrides this brief if they differ.
