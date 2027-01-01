# Brief for Tinker AI: EchoNote

Design EchoNote: a pocket voice journal: hold, speak, release.

**Purpose:** Prove audio quality, privacy and battery life.

**For:** intermediate makers who will print, assemble and customize it themselves.

## Design to these targets

- Size: About 60 x 45 x 16 mm, set after measuring
- Display: 1.54-inch e-paper, 200 x 200
- Audio: 16 kHz, 16-bit, mono WAV
- Storage: microSD, FAT32
- Controls: Push-to-record and power buttons
- Power: Protected 3.7 V battery, USB-C charging

## Use these parts unless you can justify a better choice

- 1 x Waveshare ESP32-S3-ePaper-1.54, battery version
- 1 x 32 GB microSD card
- 1 x Tactile button and recording LED
- 1 x PETG, TPU, M2 screws

## It must be customizable

- board_length_mm
- board_width_mm
- battery_thickness_mm
- mic_hole_pattern
- clip

## Safety limits

- Tell owners that recording others may need consent.
- Use a protected battery and check polarity first.

## How to work

1. List what is missing or unconfirmed before designing.
2. Ask one question at a time, only when the answer changes the design.
3. Offer up to three concepts and wait for a choice.
4. Produce editable CAD, a parts list, firmware and a beginner build guide.
5. Run every check in `docs/07-tinker-ai-requirements.md` and report failures.

`REQUIREMENTS.md` has the full requirements and overrides this brief if they differ.
