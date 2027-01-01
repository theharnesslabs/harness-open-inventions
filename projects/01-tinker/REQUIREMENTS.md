# 1. Tinker Pocket Pet

A pocket-sized AI companion with an animated face and swappable shells. Show that Harness can design a small enclosure around a real board, and give it a personality.

**Status:** Concept | **Level:** Intermediate | **Wave:** 1 | **Battery:** optional | **Parts:** $45-$55

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Size | About 60 x 50 x 20 mm, set after measuring the board |
| Display | 1.8-inch touch AMOLED, 368 x 448 |
| Input | Touch, motion, microphone, one side button |
| Output | Animated face, speaker |
| Power | USB-C first; protected 3.7 V battery as an add-on |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| [Waveshare ESP32-S3-Touch-AMOLED-1.8](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8) | 1 | $30 |
| Protected 3.7 V battery, MX1.25 connector (add-on) | 1 | $8 |
| M2.5 inserts and screws | 4 | $2 |
| PETG, TPU, lanyard or clip | 1 | $5-$15 |

## Printed parts

- `inner_frame`
- `front_faceplate`
- `shell_round`
- `shell_square`
- `shell_creature`
- `button_cap`
- `bumper`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| `board_length_mm` | 45.2 (unconfirmed, measure V2 board) |
| `board_width_mm` | 37.6 (unconfirmed, measure V2 board) |
| `glass_gap_mm` | 0.3 |
| `wall_mm` | 2.0 |
| `shell_style` | round / square / creature |
| `name_text` | empty |

## Firmware and software requirements

- **TINKER-F1:** Draw four faces: idle, listening, thinking, happy. Each is a separate asset a user can replace.
- **TINKER-F2:** React to touch, shake and pick-up.
- **TINKER-F3:** Record only while the button is held, and show a recording indicator for the whole time.
- **TINKER-F4:** Send audio to a configurable server URL and play the reply.
- **TINKER-F5:** Work without a server: faces, touch and motion must still run.
- **TINKER-F6:** Show an offline face within 5 seconds of losing Wi-Fi.
- **TINKER-F7:** Support both V1 (SH8601, FT3168) and V2 (CO5300, CST820) boards through a build option.

## Automated checks

Claude Code must build and run these.

- **TINKER-A1:** Face state machine unit tests cover every transition.
- **TINKER-A2:** A mock server test proves the reply flow and the offline fallback.
- **TINKER-A3:** Build succeeds for V1 and V2 targets.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| TINKER-T1 | Faceplate fit | Within 0.2 mm of plan, in 3 prints or fewer |
| TINKER-T2 | Shell swaps | 200 swaps with no cracked tab |
| TINKER-T3 | Voice reply | Starts within 3 s on home Wi-Fi, 9 of 10 times |
| TINKER-T4 | Surface heat | Under 40 C after 1 hour in a 25 C room |
| TINKER-T5 | Drop | Works after three 1 m drops onto wood, without battery |

## Build sequence

1. Measure the board and record every dimension.
2. Print only the faceplate and adjust until the screen seats without force.
3. Flash the faces over USB and check touch.
4. Print the frame and one shell, then assemble on USB power.
5. Add voice and complete the USB tests.
6. Add the battery and repeat the heat and drop tests.

## Safety

- No audio is kept by default.
- No screw tips or ribs may face the battery pouch.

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

- A phone app
- Always-on wake word
- Memory of past conversations
