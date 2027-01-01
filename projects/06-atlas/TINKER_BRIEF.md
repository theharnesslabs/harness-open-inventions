# Brief for Tinker AI: Desktop Rover

Design Desktop Rover: a miniature rover that avoids obstacles, stops at table edges and shows its mood.

**Purpose:** Combine motors, sensing and navigation in one safe robot.

**For:** advanced makers who will print, assemble and customize it themselves.

## Design to these targets

- Size: About 140 x 120 x 90 mm
- Drive: Two wheels and a rear caster
- Top speed: 0.3 m/s, limited in software
- Obstacle sensing: 8 x 8 depth grid, 2 cm to 4 m, 63-degree diagonal view
- Edge sensing: Two downward sensors
- Power: Five NiMH AA cells

## Use these parts unless you can justify a better choice

- 1 x ESP32-S3 development board
- 2 x N20 6 V gear motors with encoders
- 1 x TB6612 motor driver
- 1 x VL53L5CX depth sensor breakout
- 2 x Reflective edge sensors
- 1 x Motion sensor
- 1 x Small OLED and buzzer
- 1 x 5 V regulator, holder, switch, fuse
- 1 x AA cells, caster, tires, filament

## It must be customizable

- wheel_diameter_mm
- track_width_mm
- motor_length_mm
- sensor_height_mm
- top_shell_style

## Safety limits

- Test first on the floor.
- Fit a fuse next to the battery holder.
- List surfaces the sensors cannot handle.

## How to work

1. List what is missing or unconfirmed before designing.
2. Ask one question at a time, only when the answer changes the design.
3. Offer up to three concepts and wait for a choice.
4. Produce editable CAD, a parts list, firmware and a beginner build guide.
5. Run every check in `docs/07-tinker-ai-requirements.md` and report failures.

`REQUIREMENTS.md` has the full requirements and overrides this brief if they differ.
