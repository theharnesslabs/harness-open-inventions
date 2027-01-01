# Concepts: Link

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Riverbed

The cables run through open channels on top, so your gadget draws its own wiring map.

- **What you remember:** A bright cable flows from block to block like a river. You can trace power and data at a glance, spot a loose link, and keep wires from snagging.
- **Form:** Each block is a low slab with a winding valley cut into its top and a matching mouth at the joining edges. Small printed lips hold the cable, and a side pocket hides the slack. The shell prints base-down with the valley open, and a print pause lets you seal the magnets below the channel behind at least 0.8 mm of plastic.
- **Make it yours:** A new `river_style` setting changes the valley from straight canal to lazy meander to sharp circuit trace. The edge mouths stay fixed, so every style still connects.
- **Cost:** No extra electronic parts. Expect a little more print time than a plain box for the channel walls and lips. Short cables in a contrasting color help, but may cost more than mixed lengths.
- **Risk:** Space is the big threat. The board, two plugs, cable bends and magnets all compete for a 40 mm square. Tight bends could strain the wires, so this needs a cable mock-up first.

## 2. Tide Line

Every block has two sides that swell out and two that dip in, so its shape shows you how it joins.

- **What you remember:** The wavy outline is the instruction. A swell fits a dip, which lines up opposite magnet poles and steers you away from joins that would repel.
- **Form:** Two neighboring sides carry a soft swell, and the two opposite sides carry matching dips. Swells nest inside the next block, so the grid pitch stays 40 mm, though the outline reaches slightly past it. The walls print upright, with one magnet per side sealed during a print pause behind at least 0.8 mm of plastic, and cables pass through notches beside the curves.
- **Make it yours:** A new `tide_texture` setting runs ripples, terraces or smooth dunes across the top, flowing from swell to dip. `top_style` can still be blank or custom, while the edge curve is locked by the standard.
- **Cost:** It uses the listed 20 magnets for the five working blocks. Print time should be close to a plain shell, plus a small fit-test pair. A magnetic blank block needs four extra magnets.
- **Risk:** One magnet fitted backward ruins the match and cannot be removed safely. The build needs a polarity jig and a check before sealing. Poor print tolerance could also make the curves bind or rattle.

## 3. Show Me (the surprise)

You teach your gadget by acting out the rule: flip the brain's paddle, press the button, then turn the knob until the light looks right.

- **What you remember:** The brain wears a big TEACH paddle. Flip it, perform the 'when', set the 'then', and flip it again to save. A beginner can make a first rule without writing code.
- **Form:** The brain has a broad, sail-like paddle that prints already joined on a flexible strip and presses the board's user button. Input tops are scooped to invite a finger or hand, while the light top is a raised, thin-walled lantern. Shells stay on the 40 mm grid, with magnets sealed during a print pause behind at least 0.8 mm of plastic and cables in side notches.
- **Make it yours:** A new `paddle_style` setting turns the brain's sail into a fin, a big key or a leaf. In firmware, a `teach_mood` setting changes the light's replies from calm fades to lively blinks.
- **Cost:** No extra parts if the chosen brain board has a usable button in reach. The paddle adds a small print and some fit tuning. Most of the added work is firmware: recording actions, saving them as JSON rules and replaying them.
- **Risk:** The brain may misread what you meant, especially from a sensor. Version one should record one 'when' and one 'then', replay it, and ask for a second flip to save. The paddle strip may also tire, and the board's button may have a startup role that needs checking.

## Missing or unconfirmed

- Exact boards. No part numbers are given and no cited facts exist yet. I need board outlines, hole positions, connector positions and heights before I can prove anything fits inside 40 x 40 mm.
- Brain board size. Some ESP32-S3 boards are longer than 40 mm, so we need a short one. Its I2C pins, user button and USB-C position also need a cited pin table.
- Sensor choice: temperature or distance. Distance needs a clear window and suits hand gestures. Temperature needs airflow and distance from warm boards.
- Magnet diameter, thickness, pull and polarity marking. Twenty magnets give five blocks four each, or one per side. Polarity must then be keyed, because not every rotation will attract. A working blank block needs four more.
- What 40 x 40 x 18 mm includes. Does a knob or raised top count toward the 18 mm? May a locating bump reach into the next block if the grid pitch stays 40 mm?
- Cable lengths, plug size and safe bend space. Each middle block needs two I2C ports. The cables may take more room than the boards.
- Current limiter type, size, trip point and location. We must also confirm how much 3.3 V current the brain board can supply. It may be less than the 500 mA chain limit.
- I2C addresses, how each board changes its address, and total pull-up strength. Two identical blocks may clash.
- Whether the chosen boards and JST-SH plugs tolerate repeated live plugging. Magnet joins and cable plugging need separate life targets.
- The printer's real wall accuracy and the filament. The 0.8 mm magnet cover is a minimum after printing, not just a CAD number.
- The text of docs/03-engineering-standards.md and docs/07-tinker-ai-requirements.md. I was not given either, so I cannot confirm those checks.
