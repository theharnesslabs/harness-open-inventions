# 4. Forma

A modular desk lamp that holds any pose and uses cool, low-voltage light. Prove hinges, wear, load and heat.

**Status:** Concept | **Level:** Intermediate | **Wave:** 3 | **Battery:** no | **Parts:** $45-$70

## Target specification

Tinker AI designs this project from `TINKER_BRIEF.md`. Claude Code runs Tinker, tests the output and integrates it. These are design targets, not measured results.

| Item | Target |
| --- | --- |
| Reach | About 350 mm in two sections |
| Light | 5 V LED, 5 W maximum |
| Controls | Turn to dim, press for on and off |
| Joints | Three adjustable friction hinges |
| Power | USB-C, 5 V |
| Head weight | Under 120 g |

## Parts

Quantities are totals. Prices are estimates for the full line. Linked items were checked January 1, 2027.

| Part | Quantity | Estimate |
| --- | --- | --- |
| 5 V high-CRI LED strip | 1 | $10 |
| Aluminum channel and diffuser | 1 | $8 |
| Small ESP32 board | 1 | $7 |
| Logic-level MOSFET board | 1 | $3 |
| Rotary encoder with switch | 1 | $3 |
| M5 bolts, lock nuts, nylon washers | 3 | $5 |
| Steel base weight, about 1 kg | 1 | $6-$12 |
| USB-C input board, silicone wire, filament | 1 | $3-$22 |

## Printed parts

- `base`
- `arm_lower`
- `arm_upper`
- `hinge_half_a`
- `hinge_half_b`
- `lamp_head`
- `control_knob`

Follow CAD-1 to CAD-8 in `docs/03-engineering-standards.md`.

## Customization

Expose these as named parameters. Before building the form, add a type, unit, range and help text for each one in `project.json`.

| Parameter | Default or rule |
| --- | --- |
| `arm_length_mm` | 175 each, range 120-220 |
| `arm_count` | 2, range 1-2 |
| `bolt_diameter_mm` | 5 |
| `head_length_mm` | 160 |
| `base_diameter_mm` | 160, calculated minimum applies |

## Firmware and software requirements

- **FORMA-F1:** Dim smoothly with PWM above 1 kHz.
- **FORMA-F2:** Remember the last brightness.
- **FORMA-F3:** Fade in over 0.5 s.
- **FORMA-F4:** Cap output so total draw stays within 5 W.
- **FORMA-F5:** Start with the light off after a watchdog reset.

## Automated checks

Claude Code must build and run these.

- **FORMA-A1:** Brightness curve and power cap are unit tested.
- **FORMA-A2:** CAD script calculates tipping margin at full reach and fails below 1.5.
- **FORMA-A3:** Hinge parts are exported lying flat.

## Physical tests

`HUMAN REQUIRED`. Claude Code writes the procedure, and a person runs it.

| ID | Test | Pass mark |
| --- | --- | --- |
| FORMA-T1 | Hinge wear | Holds after 5,000 cycles, one retightening allowed |
| FORMA-T2 | Sag | Less than 5 mm in 24 hours |
| FORMA-T3 | Heat | Plastic under 45 C after 4 hours at full brightness in a 25 C room |
| FORMA-T4 | Stability | No tipping at full reach on a 5-degree slope |
| FORMA-T5 | Wiring | No flicker after the hinge test |

## Build sequence

1. Run the LED in its channel for 4 hours and log temperature.
2. Wear-test one hinge before printing the rest.
3. Print arms and hang twice the head weight for 24 hours.
4. Route wire with a loop at each joint.
5. Assemble.
6. Repeat the heat test.

## Safety

- No mains voltage in the product.
- LEDs must be mounted to aluminum, never directly to plastic.
- Lamp head in ABS or ASA.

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

- Color temperature control
- Presence sensing
- Clamp base
