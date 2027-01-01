# 8. Tempo

A focus timer you set by turning, with vibration and fading light. Show one proven design remixed into another, and design for accessibility.

**Status:** Concept | **Level:** Beginner | **Wave:** 2 | **Battery:** no | **Parts:** $65-$85

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Size | About 90 mm wide x 60 mm tall |
| Input | Turn for 1-90 minutes, tap to start or pause |
| Output | Round display, vibration, light ring |
| Connection | None needed |
| Power | USB-C |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| [Waveshare ESP32-S3-Knob-Touch-LCD-1.8](https://www.cnx-software.com/2025/06/25/battery-powered-knob-display-board-pairs-esp32-s3-and-esp32-wireless-socs-features-audio-dac-for-audio-visualization/?amp=1) | 1 | $47-$53 |
| 5 V addressable LED ring | 1 | $8-$10 |
| Small ESP32 board for the light | 1 | $5-$7 |
| Filament, weight, inserts | 1 | $5-$15 |

## Printed parts

- collar (imported from Orbit)
- `tall_base`
- `diffuser`
- `raised_marks`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| `diffuser_mm` | 1.2, range 0.8-1.6 |
| `ring_outer_diameter_mm` | measure |
| `mark_height_mm` | 1.0 |
| `base_style` | plain / ribbed |

## Firmware and software requirements

- **TEMPO-F1:** Import rotation, touch and vibration from the shared library used by Orbit.
- **TEMPO-F2:** Pulse once per minute while setting, stronger every 5 minutes.
- **TEMPO-F3:** Show time left with a shrinking arc and large digits.
- **TEMPO-F4:** Dim the light with the time remaining.
- **TEMPO-F5:** End with vibration and light; sound is off by default.
- **TEMPO-F6:** Offer vibration off, low, medium and high.

## Automated checks

Claude Code must build and run these.

- **TEMPO-A1:** Timer drift is tested in simulated time.
- **TEMPO-A2:** A test confirms time left is shown without relying on color.
- **TEMPO-A3:** CI reports the share of code and parts reused from Orbit.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| TEMPO-T1 | Accuracy | Within 1 s over 60 minutes |
| TEMPO-T2 | Setting speed | 25 minutes set in under 3 s |
| TEMPO-T3 | Eyes-free | 8 of 10 people set 15 minutes by touch |
| TEMPO-T4 | Color-blind use | Time left is clear without color |
| TEMPO-T5 | Reuse | At least half of Orbit's parts and code |

## Build sequence

1. Run the timer on finished Orbit hardware.
2. Test with five people.
3. Print three diffuser thicknesses.
4. Print the base and reuse the collar.
5. Link the light wirelessly.
6. Test with low-vision and low-grip users.

## Safety

- Limit LED ring current in firmware and with a fuse or limiter.

## Files to deliver

- CAD source and exports for every printed part
- Firmware source, example config and one-command flashing
- Wiring diagram and a cited pin table
- Illustrated build guide for a first-time maker
- "Recreate it" guide covering critical dimensions and safe substitutions
- Physical test procedures and a blank proof record
- `UNKNOWNS.md` listing every unconfirmed value
- Tinker AI run records showing who made each file

## Not in the first version

- Calendar sync
- Session history
- Shared team timer
