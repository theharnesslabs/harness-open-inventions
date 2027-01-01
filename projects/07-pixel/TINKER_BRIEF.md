# Brief for Tinker AI: Open Handheld

Design Open Handheld: a handheld game console with replaceable controls and faceplates.

**Purpose:** Prove performance, ergonomics and safe battery use.

**For:** advanced makers who will print, assemble and customize it themselves.

## Design to these targets

- Size: About 150 x 70 x 22 mm
- Display: 2.8-inch SPI LCD, 320 x 240
- Controls: D-pad, 4 face, 2 shoulder, Start, Select
- Sound: Speaker with volume control
- Storage: microSD
- Power: Protected 2,000 mAh battery, USB-C

## Use these parts unless you can justify a better choice

- 1 x ESP32-S3 board, 16 MB flash, 8 MB PSRAM
- 1 x 2.8-inch SPI LCD, 320 x 240
- 1 x MAX98357A amplifier and speaker
- 1 x Tactile switches and silicone pads
- 1 x Charger and 5 V board with power sharing
- 1 x Protected 2,000 mAh battery
- 1 x Prototype board, wire, screws, filament

## It must be customizable

- grip_depth_mm
- button_height_mm
- faceplate_style
- handedness

## Safety limits

- Check battery polarity with a meter before connecting.
- Never charge unattended during testing.

## How to work

1. List what is missing or unconfirmed before designing.
2. Ask one question at a time, only when the answer changes the design.
3. Offer up to three concepts and wait for a choice.
4. Produce editable CAD, a parts list, firmware and a beginner build guide.
5. Run every check in `docs/07-tinker-ai-requirements.md` and report failures.

`REQUIREMENTS.md` has the full requirements and overrides this brief if they differ.
