# 9. Link

Snap-together blocks for inventing new gadgets. Publish a standard that outside makers can build on.

**Status:** Concept | **Level:** Intermediate | **Wave:** 4 | **Battery:** no | **Parts:** $90-$140

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Block size | 40 x 40 x 18 mm grid |
| First set | Brain, button, knob, light, sensor |
| Joining | Sealed magnets align; cables carry power and data |
| Electrical | 3.3 V I2C, 4-pin JST-SH |
| Power | USB-C into the brain only |
| Current limit | 500 mA for the chain |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| ESP32-S3 board with Qwiic or STEMMA QT | 1 | $13-$18 |
| I2C button board | 1 | $5-$8 |
| I2C rotary encoder board | 1 | $6-$10 |
| I2C light board | 1 | $6-$12 |
| I2C temperature or distance sensor | 1 | $8-$15 |
| JST-SH cables | 6 | $8 |
| Small neodymium magnets | 20 | $9 |
| USB current limiter, filament, screws | 1 | $35-$60 |

## Printed parts

- `block_shell`
- `top_brain`
- `top_button`
- `top_knob`
- `top_light`
- `top_sensor`
- `base_plate`
- `blank_block`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| `grid_mm` | 40, fixed by the standard |
| `block_height_mm` | 18, multiples of 6 allowed |
| `magnet_diameter_mm` | measure |
| `magnet_cover_mm` | 0.8, minimum 0.8 |
| `top_style` | blank / custom |

## Firmware and software requirements

- **LINK-F1:** Scan for blocks every second and identify type by a published registry.
- **LINK-F2:** Add and remove blocks without a restart.
- **LINK-F3:** Run simple when/then rules stored as JSON.
- **LINK-F4:** Detect address clashes and explain the fix.
- **LINK-F5:** Ignore unknown blocks safely and show their address.

## Automated checks

Claude Code must build and run these.

- **LINK-A1:** Registry entries are validated by schema.
- **LINK-A2:** Hot-plug, clash and unknown-block cases run against a simulated bus.
- **LINK-A3:** CAD check fails if magnet cover is under 0.8 mm.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| LINK-T1 | Joining | 1,000 joins, no cracked shell |
| LINK-T2 | Magnets | None loose after ten 1 m drops and a firm pull |
| LINK-T3 | Recognition | Within 2 s |
| LINK-T4 | Overload | A short cuts power with no damage |
| LINK-T5 | First invention | Beginner succeeds in 20 minutes |
| LINK-T6 | Remix | Outside maker builds a compatible block |

## Build sequence

1. Test all boards together on the bench.
2. Tune magnets and grid with two empty shells.
3. Seal magnets and run pull and drop tests.
4. Assemble five blocks.
5. Watch three beginners use it.
6. Publish the standard and blank block.

## Safety

- Swallowed magnets can be fatal. Show this warning at the top of the project page.
- Magnets must be fully enclosed in plastic.
- Not for young children. Review 16 CFR Part 1262 and toy rules before any sale.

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

- Magnetic electrical contacts
- Battery block
- Visual rule editor
