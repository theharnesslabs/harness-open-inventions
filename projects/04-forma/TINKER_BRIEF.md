# Brief for Tinker AI: Forma

Design Forma: a modular desk lamp that holds any pose and uses cool, low-voltage light.

**Purpose:** Prove hinges, wear, load and heat.

**For:** intermediate makers who will print, assemble and customize it themselves.

## Design to these targets

- Reach: About 350 mm in two sections
- Light: 5 V LED, 5 W maximum
- Controls: Turn to dim, press for on and off
- Joints: Three adjustable friction hinges
- Power: USB-C, 5 V
- Head weight: Under 120 g

## Use these parts unless you can justify a better choice

- 1 x 5 V high-CRI LED strip
- 1 x Aluminum channel and diffuser
- 1 x Small ESP32 board
- 1 x Logic-level MOSFET board
- 1 x Rotary encoder with switch
- 3 x M5 bolts, lock nuts, nylon washers
- 1 x Steel base weight, about 1 kg
- 1 x USB-C input board, silicone wire, filament

## It must be customizable

- arm_length_mm
- arm_count
- bolt_diameter_mm
- head_length_mm
- base_diameter_mm

## Safety limits

- No mains voltage in the product.
- LEDs must be mounted to aluminum, never directly to plastic.
- Lamp head in ABS or ASA.

## How to work

1. List what is missing or unconfirmed before designing.
2. Ask one question at a time, only when the answer changes the design.
3. Offer up to three concepts and wait for a choice.
4. Produce editable CAD, a parts list, firmware and a beginner build guide.
5. Run every check in `docs/07-tinker-ai-requirements.md` and report failures.

`REQUIREMENTS.md` has the full requirements and overrides this brief if they differ.
