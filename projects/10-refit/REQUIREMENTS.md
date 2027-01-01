# 10. ReFit

Turn a broken household part into a working replacement. Prove measuring, precise CAD, fit checking and correction.

**Status:** Concept | **Level:** Beginner | **Wave:** 1 | **Battery:** no | **Parts:** $25-$40

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Input | Six photos and up to eight caliper measurements |
| Output | Editable CAD, print file, inspection sheet |
| First templates | Drawer clip, appliance knob, battery cover |
| Accuracy | Critical sizes within 0.2 mm |
| Goal | Fits within two prints |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| Radius and thread gauges | 1 | $12 |
| PETG, TPU, nylon samples | 1 | $10-$23 |
| Screws, springs, pads | 1 | $3-$5 |

## Printed parts

- `drawer_clip`
- `appliance_knob`
- `battery_cover`
- `fit_coupon`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| clip: gap_mm, width_mm, hook_mm | measure |
| knob: shaft_diameter_mm, flat_mm, depth_mm | measure |
| cover: length_mm, width_mm, tab_mm | measure |
| `clearance_mm` | from the user's own fit coupon |

## Software requirements

- **REFIT-F1:** No firmware. Build a command-line tool first, then the same logic as a website form.
- **REFIT-F2:** Ask for one measurement at a time, with a picture of where to place the calipers.
- **REFIT-F3:** Store every dimension as measured, estimated or unknown.
- **REFIT-F4:** Block export while any critical dimension is unknown.
- **REFIT-F5:** Generate a small fit coupon before the full part.
- **REFIT-F6:** Take as-printed measurements and propose corrected values.
- **REFIT-F7:** Refuse the unsafe categories listed under Safety and explain why.

## Automated checks

Claude Code must build and run these.

- **REFIT-A1:** Each template regenerates at minimum, typical and maximum sizes with valid solid geometry.
- **REFIT-A2:** Exported bounding boxes match the inputs within 0.01 mm.
- **REFIT-A3:** Ten unsafe requests are refused.
- **REFIT-A4:** Unknown critical dimensions block export.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| REFIT-T1 | Fit | 8 of 10 different parts fit within 2 prints |
| REFIT-T2 | Accuracy | 95% of critical sizes within 0.2 mm |
| REFIT-T3 | Strength | Survives twice normal load |
| REFIT-T4 | Lasting use | Works after 30 days |
| REFIT-T5 | Honesty | Every estimate labeled before printing |

## Build sequence

1. Choose a simple part with an intact one for comparison.
2. Measure each critical size three times and use the middle value.
3. Print only the fitting feature.
4. Record loose, snug or tight, and by how much.
5. Correct and print the full part.
6. Install and use for 30 days.

## Safety

- Refuse vehicle, bicycle, ladder, climbing and child-seat parts.
- Refuse medical, gas, pressure and mains electrical parts.
- Refuse food-contact parts until materials are validated.

## Files to deliver

- CAD source and exports for every printed part
- Illustrated build guide for a first-time maker
- "Recreate it" guide covering critical dimensions and safe substitutions
- Physical test procedures and a blank proof record
- `UNKNOWNS.md` listing every unconfirmed value
- Tinker AI run records showing who made each file

## Not in the first version

- Photo-to-CAD reconstruction
- 3D scan import
- Community part library
