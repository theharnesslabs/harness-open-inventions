# 5. EchoNote

A pocket voice journal: hold, speak, release. Prove audio quality, privacy and battery life.

**Status:** Concept | **Level:** Intermediate | **Wave:** 3 | **Battery:** yes | **Parts:** $35-$50

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Size | About 60 x 45 x 16 mm, set after measuring |
| Display | 1.54-inch e-paper, 200 x 200 |
| Audio | 16 kHz, 16-bit, mono WAV |
| Storage | microSD, FAT32 |
| Controls | Push-to-record and power buttons |
| Power | Protected 3.7 V battery, USB-C charging |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| [Waveshare ESP32-S3-ePaper-1.54, battery version](https://docs.waveshare.com/ESP32-S3-ePaper-1.54) | 1 | $23-$28 |
| 32 GB microSD card | 1 | $6-$8 |
| Tactile button and recording LED | 1 | $2 |
| PETG, TPU, M2 screws | 1 | $4-$12 |

## Printed parts

- `front_shell`
- `back_shell`
- `record_button`
- `light_pipe`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| `board_length_mm` | measure |
| `board_width_mm` | measure |
| `battery_thickness_mm` | measure, plus 1.0 clearance |
| `mic_hole_pattern` | single / slot / grid |
| `clip` | yes / no |

## Firmware and software requirements

- **ECHONOTE-F1:** Begin capture within 250 ms of the press.
- **ECHONOTE-F2:** Turn the recording light on before the microphone starts and off after it stops. No setting may disable it.
- **ECHONOTE-F3:** Save dated WAV files and keep them valid after sudden power loss.
- **ECHONOTE-F4:** Show last note time, length and battery level.
- **ECHONOTE-F5:** Send nothing over the network unless the owner presses Sync.
- **ECHONOTE-F6:** Encrypt notes at rest before the project is labeled Assembled or higher.
- **ECHONOTE-F7:** Delete removes the local file and requests server deletion.

## Automated checks

Claude Code must build and run these.

- **ECHONOTE-A1:** File recovery is tested by cutting writes at random points.
- **ECHONOTE-A2:** A network test fails if any packet is sent without Sync.
- **ECHONOTE-A3:** LED and microphone order is enforced by a unit test.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| ECHONOTE-T1 | Capture | First word present in 50 of 50 notes |
| ECHONOTE-T2 | Transcription | 95% of words correct in a quiet room |
| ECHONOTE-T3 | Battery | 7 days at 10 minutes a day |
| ECHONOTE-T4 | Power loss | No earlier notes lost |
| ECHONOTE-T5 | Privacy | No traffic in a router log without Sync |
| ECHONOTE-T6 | Delete | Gone from device and server |

## Build sequence

1. Record five notes on the bare board.
2. Compare three microphone openings.
3. Finish firmware on USB power.
4. Print shells and test the button without looking.
5. Add the battery and measure life.
6. Add sync, deletion and encryption.

## Safety

- Tell owners that recording others may need consent.
- Use a protected battery and check polarity first.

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

- On-device transcription
- Mobile app
- Speaker identification
