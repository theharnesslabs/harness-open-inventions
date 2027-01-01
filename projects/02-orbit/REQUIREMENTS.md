# 2. Orbit

A weighted desktop dial for music, lighting and AI apps. Be the easiest first electronics build, and useful every day.

**Status:** Concept | **Level:** Beginner | **Wave:** 2 | **Battery:** no | **Parts:** $65-$80

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Size | About 80 mm wide x 45 mm tall |
| Display | 1.8-inch round touch LCD, 360 x 360 |
| Input | Rotate, tap, swipe |
| Feedback | Vibration and animation |
| Connection | Bluetooth LE HID |
| Weight | 250 g or more |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| [Waveshare ESP32-S3-Knob-Touch-LCD-1.8, no battery](https://www.cnx-software.com/2025/06/25/battery-powered-knob-display-board-pairs-esp32-s3-and-esp32-wireless-socs-features-audio-dac-for-audio-visualization/?amp=1) | 1 | $47-$53 |
| Steel disc or washers | 1 | $6 |
| Right-angle USB-C cable | 1 | $7 |
| PETG, TPU foot, inserts | 1 | $5-$14 |

## Printed parts

- `collar`
- `tilted_base`
- `tpu_ring`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| `case_diameter_mm` | 66 (confirm by measuring) |
| `case_height_mm` | 22 (confirm by measuring) |
| `ring_clearance_mm` | 0.4 |
| `tilt_deg` | 15, range 0-25 |
| `weight_pocket_diameter_mm` | 60 |
| `base_style` | smooth / fluted |

## Firmware and software requirements

- **ORBIT-F1:** Pair as a Bluetooth LE media controller: volume, play, pause, next, previous.
- **ORBIT-F2:** Offer Music, Light and AI modes, changed by swiping. Each mode is a separate module.
- **ORBIT-F3:** Give each mode its own color and vibration pattern, read from a config file.
- **ORBIT-F4:** Reconnect automatically after the computer wakes.
- **ORBIT-F5:** Music mode must work with no companion app.
- **ORBIT-F6:** Do not depend on native USB HID. It is unconfirmed on this board.

## Automated checks

Claude Code must build and run these.

- **ORBIT-A1:** Encoder decoding is unit tested, including fast turns and direction changes.
- **ORBIT-A2:** Mode config is validated against a schema.
- **ORBIT-A3:** The companion app's actions are tested with a fake Bluetooth device.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| ORBIT-T1 | Stability | No movement in 50 fast turns on a smooth desk |
| ORBIT-T2 | Response | Volume changes within 100 ms |
| ORBIT-T3 | Reconnection | Within 5 s of wake, 19 of 20 times |
| ORBIT-T4 | First-time build | Beginner finishes in under 60 minutes without help |
| ORBIT-T5 | Daily use | Five workdays with no restart |

## Build sequence

1. Test rotation, touch, vibration and Bluetooth on the bare board.
2. Measure the case and mark which part turns.
3. Print the collar and check the ring spins freely.
4. Print the base, add weight and fit the TPU ring.
5. Use Music mode for a full workday.
6. Add Light and AI modes.

## Safety

- Secure the steel weight so it cannot fall out when the device is lifted.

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

- Native USB HID
- Smart home hub support
- Per-app profiles
