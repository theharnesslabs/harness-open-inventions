# 3. Bloom

A sculptural planter that shows when its plant needs water. Prove sensing, calibration and keeping water away from electronics.

**Status:** Concept | **Level:** Intermediate | **Wave:** 2 | **Battery:** no | **Parts:** $49.5-$64.5

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Size | About 160 mm wide x 170 mm tall |
| Fits | 110-120 mm nursery pot |
| Display | 1.54-inch e-paper, 200 x 200 |
| Sensors | Soil moisture, air temperature, humidity |
| Power | USB-C |
| Check interval | 30 minutes |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| [Waveshare ESP32-S3-ePaper-1.54, no battery](https://docs.waveshare.com/ESP32-S3-ePaper-1.54) | 1 | $20-$23 |
| [Adafruit STEMMA soil sensor (4026)](https://www.adafruit.com/product/4026) | 1 | $7.5 |
| 4-pin JST-PH cable | 1 | $2 |
| Warm LED and resistor | 1 | $1 |
| Nursery pot and drip tray | 1 | $5 |
| PETG, TPU gasket, inserts | 1 | $14-$26 |

## Printed parts

- `outer_planter`
- `inner_liner`
- `electronics_pod`
- `pod_gasket`
- `cable_plug`
- `light_diffuser`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| `nursery_pot_diameter_mm` | 115, range 90-140 |
| `liner_wall_mm` | 2.4, minimum 2.0 |
| `pod_height_above_overflow_mm` | 20, minimum 15 |
| `surface_pattern` | plain / ripple / facet |

## Firmware and software requirements

- **BLOOM-F1:** Take ten soil readings and use the median.
- **BLOOM-F2:** Guide the owner through dry and wet calibration, and store both values.
- **BLOOM-F3:** Show Happy, Soon and Water me. Require three matching readings to change state.
- **BLOOM-F4:** Refresh e-paper only when the state or displayed values change.
- **BLOOM-F5:** Keep the LED off at night using owner-set hours.
- **BLOOM-F6:** Report a disconnected or stuck sensor instead of showing a false state.

## Automated checks

Claude Code must build and run these.

- **BLOOM-A1:** State logic is tested with recorded and simulated readings, including noise and disconnection.
- **BLOOM-A2:** Calibration rejects reversed or nearly equal values.
- **BLOOM-A3:** CAD check fails if the pod sits below the minimum height.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| BLOOM-T1 | Liner | No moisture on paper after 48 hours full |
| BLOOM-T2 | Pod | Tissue stays dry after 10 normal waterings |
| BLOOM-T3 | Accuracy | Agrees with a finger check on 27 of 30 days |
| BLOOM-T4 | False alerts | No more than 1 in 30 days |
| BLOOM-T5 | Night use | Dim enough for a bedroom, and can be turned off |

## Build sequence

1. Calibrate the sensor in the actual potting mix.
2. Print the liner, fill it and test for 48 hours.
3. Seal it if needed and repeat.
4. Test the pod with tissue inside.
5. Install electronics, then the plant.
6. Log 30 days against a daily finger check.

## Safety

- Electronics stay above the highest possible water level.
- Use the nursery pot for edible plants, so soil does not touch printed plastic.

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

- Automatic watering
- Plant identification
- Multi-plant dashboard
