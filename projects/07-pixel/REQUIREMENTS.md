# 7. Open Handheld

A handheld game console with replaceable controls and faceplates. Prove performance, ergonomics and safe battery use.

**Status:** Concept | **Level:** Advanced | **Wave:** 4 | **Battery:** yes | **Parts:** $60-$85

> **Name:** Pixel is a Google phone line. Publish as Open Handheld until a name is cleared.

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Size | About 150 x 70 x 22 mm |
| Display | 2.8-inch SPI LCD, 320 x 240 |
| Controls | D-pad, 4 face, 2 shoulder, Start, Select |
| Sound | Speaker with volume control |
| Storage | microSD |
| Power | Protected 2,000 mAh battery, USB-C |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| ESP32-S3 board, 16 MB flash, 8 MB PSRAM | 1 | $12-$15 |
| 2.8-inch SPI LCD, 320 x 240 | 1 | $12-$15 |
| MAX98357A amplifier and speaker | 1 | $8 |
| Tactile switches and silicone pads | 1 | $5 |
| Charger and 5 V board with power sharing | 1 | $8-$15 |
| Protected 2,000 mAh battery | 1 | $10-$13 |
| Prototype board, wire, screws, filament | 1 | $5-$14 |

## Printed parts

- `front_shell`
- `back_shell`
- `faceplate`
- `dpad`
- `face_buttons`
- `shoulder_buttons`
- `battery_bay`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| `grip_depth_mm` | 22, range 20-30 |
| `button_height_mm` | 1.5, range 1.0-2.5 |
| `faceplate_style` | plain / split / retro |
| `handedness` | right / left |

## Firmware and software requirements

- **PIXEL-F1:** Scan controls at 200 Hz with debouncing.
- **PIXEL-F2:** Hold 30 frames a second with partial screen updates.
- **PIXEL-F3:** Provide a small game API: draw, input, sound, save.
- **PIXEL-F4:** Ship three original games: runner, puzzle, maze.
- **PIXEL-F5:** Save safely on low battery.
- **PIXEL-F6:** Include no commercial games, emulated ROMs or links to them.

## Automated checks

Claude Code must build and run these.

- **PIXEL-A1:** Games run in a desktop simulator and in CI.
- **PIXEL-A2:** Frame-time budget is checked in the simulator and reported on device.
- **PIXEL-A3:** A license check covers every game asset.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| PIXEL-T1 | Frame rate | 30 fps for 99% of 10 minutes |
| PIXEL-T2 | Button delay | Under 80 ms |
| PIXEL-T3 | Battery | 4 hours at medium brightness |
| PIXEL-T4 | Charging heat | Battery under 45 C |
| PIXEL-T5 | Faceplate swap | Under 2 minutes |
| PIXEL-T6 | Button life | 20,000 presses |

## Build sequence

1. Build on a breadboard.
2. Test the controls with five people.
3. Run one game at full speed on USB.
4. Solder the prototype board and fit the shell.
5. Check polarity, then add charger and battery.
6. Monitor temperature through a full cycle.

## Safety

- Check battery polarity with a meter before connecting.
- Never charge unattended during testing.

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

- Custom circuit board
- Wireless multiplayer
- Game editor on the website
