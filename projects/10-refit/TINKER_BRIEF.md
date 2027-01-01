# Brief for Tinker AI: ReFit

Design ReFit: turn a broken household part into a working replacement.

**Purpose:** Prove measuring, precise CAD, fit checking and correction.

**For:** beginner makers who will print, assemble and customize it themselves.

## Design to these targets

- Input: Six photos and up to eight caliper measurements
- Output: Editable CAD, print file, inspection sheet
- First templates: Drawer clip, appliance knob, battery cover
- Accuracy: Critical sizes within 0.2 mm
- Goal: Fits within two prints

## Use these parts unless you can justify a better choice

- 1 x Radius and thread gauges
- 1 x PETG, TPU, nylon samples
- 1 x Screws, springs, pads

## It must be customizable

- clip: gap_mm, width_mm, hook_mm
- knob: shaft_diameter_mm, flat_mm, depth_mm
- cover: length_mm, width_mm, tab_mm
- clearance_mm

## Safety limits

- Refuse vehicle, bicycle, ladder, climbing and child-seat parts.
- Refuse medical, gas, pressure and mains electrical parts.
- Refuse food-contact parts until materials are validated.

## How to work

1. List what is missing or unconfirmed before designing.
2. Ask one question at a time, only when the answer changes the design.
3. Offer up to three concepts and wait for a choice.
4. Produce editable CAD, a parts list, inspection sheets and a beginner build guide.
5. Run every check in `docs/07-tinker-ai-requirements.md` and report failures.

`REQUIREMENTS.md` has the full requirements and overrides this brief if they differ.
