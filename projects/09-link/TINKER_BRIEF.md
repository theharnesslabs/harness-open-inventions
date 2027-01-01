# Brief for Tinker AI: Link

Design Link: snap-together blocks for inventing new gadgets.

**Purpose:** Publish a standard that outside makers can build on.

**For:** intermediate makers who will print, assemble and customize it themselves.

## Design to these targets

- Block size: 40 x 40 x 18 mm grid
- First set: Brain, button, knob, light, sensor
- Joining: Sealed magnets align; cables carry power and data
- Electrical: 3.3 V I2C, 4-pin JST-SH
- Power: USB-C into the brain only
- Current limit: 500 mA for the chain

## Use these parts unless you can justify a better choice

- 1 x ESP32-S3 board with Qwiic or STEMMA QT
- 1 x I2C button board
- 1 x I2C rotary encoder board
- 1 x I2C light board
- 1 x I2C temperature or distance sensor
- 6 x JST-SH cables
- 20 x Small neodymium magnets
- 1 x USB current limiter, filament, screws

## It must be customizable

- grid_mm
- block_height_mm
- magnet_diameter_mm
- magnet_cover_mm
- top_style

## Safety limits

- Swallowed magnets can be fatal. Show this warning at the top of the project page.
- Magnets must be fully enclosed in plastic.
- Not for young children. Review 16 CFR Part 1262 and toy rules before any sale.

## How to work

1. List what is missing or unconfirmed before designing.
2. Ask one question at a time, only when the answer changes the design.
3. Offer up to three concepts and wait for a choice.
4. Produce editable CAD, a parts list, firmware and a beginner build guide.
5. Run every check in `docs/07-tinker-ai-requirements.md` and report failures.

`REQUIREMENTS.md` has the full requirements and overrides this brief if they differ.
