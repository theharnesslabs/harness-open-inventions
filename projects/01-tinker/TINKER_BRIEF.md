# Brief for Tinker AI: Tinker Pocket Pet

Design Tinker Pocket Pet: a pocket-sized AI companion with an animated face and swappable shells.

**Purpose:** Show that Harness can design a small enclosure around a real board, and give it a personality.

**For:** intermediate makers who will print, assemble and customize it themselves.

## Design to these targets

- Size: About 60 x 50 x 20 mm, set after measuring the board
- Display: 1.8-inch touch AMOLED, 368 x 448
- Input: Touch, motion, microphone, one side button
- Output: Animated face, speaker
- Power: USB-C first; protected 3.7 V battery as an add-on

## Use these parts unless you can justify a better choice

- 1 x Waveshare ESP32-S3-Touch-AMOLED-1.8
- 1 x Protected 3.7 V battery, MX1.25 connector (add-on)
- 4 x M2.5 inserts and screws
- 1 x PETG, TPU, lanyard or clip

## It must be customizable

- board_length_mm
- board_width_mm
- glass_gap_mm
- wall_mm
- shell_style
- name_text

## Safety limits

- No audio is kept by default.
- No screw tips or ribs may face the battery pouch.

## How to work

1. List what is missing or unconfirmed before designing.
2. Ask one question at a time, only when the answer changes the design.
3. Offer up to three concepts and wait for a choice.
4. Produce editable CAD, a parts list, firmware and a beginner build guide.
5. Run every check in `docs/07-tinker-ai-requirements.md` and report failures.

`REQUIREMENTS.md` has the full requirements and overrides this brief if they differ.
