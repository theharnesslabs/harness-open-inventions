# Brief for Tinker AI: Bloom

Design Bloom: a sculptural planter that shows when its plant needs water.

**Purpose:** Prove sensing, calibration and keeping water away from electronics.

**For:** intermediate makers who will print, assemble and customize it themselves.

## Design to these targets

- Size: About 160 mm wide x 170 mm tall
- Fits: 110-120 mm nursery pot
- Display: 1.54-inch e-paper, 200 x 200
- Sensors: Soil moisture, air temperature, humidity
- Power: USB-C
- Check interval: 30 minutes

## Use these parts unless you can justify a better choice

- 1 x Waveshare ESP32-S3-ePaper-1.54, no battery
- 1 x Adafruit STEMMA soil sensor (4026)
- 1 x 4-pin JST-PH cable
- 1 x Warm LED and resistor
- 1 x Nursery pot and drip tray
- 1 x PETG, TPU gasket, inserts

## It must be customizable

- nursery_pot_diameter_mm
- liner_wall_mm
- pod_height_above_overflow_mm
- surface_pattern

## Safety limits

- Electronics stay above the highest possible water level.
- Use the nursery pot for edible plants, so soil does not touch printed plastic.

## How to work

1. List what is missing or unconfirmed before designing.
2. Ask one question at a time, only when the answer changes the design.
3. Offer up to three concepts and wait for a choice.
4. Produce editable CAD, a parts list, firmware and a beginner build guide.
5. Run every check in `docs/07-tinker-ai-requirements.md` and report failures.

`REQUIREMENTS.md` has the full requirements and overrides this brief if they differ.
