# 6. Desktop Rover

A miniature rover that avoids obstacles, stops at table edges and shows its mood. Combine motors, sensing and navigation in one safe robot.

**Status:** Concept | **Level:** Advanced | **Wave:** 4 | **Battery:** yes | **Parts:** $90-$130

> **Name:** Atlas is the name of a Boston Dynamics robot. Publish as Desktop Rover until a name is cleared.

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Size | About 140 x 120 x 90 mm |
| Drive | Two wheels and a rear caster |
| Top speed | 0.3 m/s, limited in software |
| Obstacle sensing | 8 x 8 depth grid, 2 cm to 4 m, 63-degree diagonal view |
| Edge sensing | Two downward sensors |
| Power | Five NiMH AA cells |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| ESP32-S3 development board | 1 | $12-$15 |
| N20 6 V gear motors with encoders | 2 | $20-$26 |
| TB6612 motor driver | 1 | $6 |
| [VL53L5CX depth sensor breakout](https://shop.pimoroni.com/en-us/products/vl53l5cx-time-of-flight-tof-sensor-breakout) | 1 | $20-$28 |
| Reflective edge sensors | 2 | $4 |
| Motion sensor | 1 | $5-$8 |
| Small OLED and buzzer | 1 | $6 |
| 5 V regulator, holder, switch, fuse | 1 | $9 |
| AA cells, caster, tires, filament | 1 | $8-$28 |

## Printed parts

- `chassis`
- `motor_clamp`
- `battery_tray`
- `wheel`
- `tire_tpu`
- `sensor_mount`
- `bumper`
- `top_shell`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| `wheel_diameter_mm` | 40, range 32-50 |
| `track_width_mm` | 100 |
| `motor_length_mm` | measure |
| `sensor_height_mm` | 55 |
| `top_shell_style` | plain / rounded / rugged |

## Firmware and software requirements

- **ATLAS-F1:** Edge stop runs at the highest priority and overrides every behavior.
- **ATLAS-F2:** Stop motors within 100 ms of an edge trigger.
- **ATLAS-F3:** Stop motors on watchdog reset or a 0.5 s wheel stall.
- **ATLAS-F4:** Limit speed to 0.3 m/s.
- **ATLAS-F5:** Reduce the depth grid to left, center and right distances.
- **ATLAS-F6:** Explore by turning toward the clearest side.
- **ATLAS-F7:** Do not move after power-up until the user presses Start.

## Automated checks

Claude Code must build and run these.

- **ATLAS-A1:** A simulator runs the explore logic on ten maps with no wall contact.
- **ATLAS-A2:** Edge priority is tested against every other state.
- **ATLAS-A3:** Stall and watchdog logic are unit tested.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| ATLAS-T1 | Straight line | Less than 5 cm drift over 2 m |
| ATLAS-T2 | Table edge | 50 of 50 safe stops on light and dark tables |
| ATLAS-T3 | Obstacles | 20 runs, no more than 1 collision |
| ATLAS-T4 | Runtime | 45 minutes |
| ATLAS-T5 | Stall | Power cut within 0.5 s |

## Build sequence

1. Mount motors with wheels off the ground.
2. Confirm direction, speed and stop.
3. Tune straight-line driving on the floor.
4. Add edge sensing above a cushion.
5. Add obstacle sensing with boxes.
6. Add eyes and sounds.

## Safety

- Test first on the floor.
- Fit a fuse next to the battery holder.
- List surfaces the sensors cannot handle.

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

- Camera vision
- Mapping
- Docking and charging
