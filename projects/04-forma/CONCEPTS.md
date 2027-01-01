# Concepts: Forma

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Deck

It's a lamp with joints like shuffled decks of cards, where many thin leaves share the work of holding a pose.

- **What you remember:** Three fat, striped knuckles. The interleaved leaves add rubbing faces, so each joint should need less bolt force to hold the same load.
- **Form:** Slim, plain arms run between big round hinges, like beads on a stick. Each hinge half is a set of loose leaves, keyed to its arm and clamped by one M5 bolt. Leaves print flat with no supports, and two filament colors make the stripes show.
- **Make it yours:** leaf_count runs from a lean three-leaf joint to a chunky nine-leaf one. It changes the silhouette and the holding force, and the CAD sets the matching bolt length.
- **Cost:** No new kinds of parts, but longer M5 bolts and perhaps extra nylon washers. Expect many more small flat prints and slower assembly than a plain two-plate hinge.
- **Risk:** Uneven leaves may bind, or leave one pair doing all the work. Dust and wear could also loosen the stack. Print one joint first and run the 5,000-cycle test before making the rest.

## 2. Fishbone

It's a lamp with an open skeleton, where the ribs carry the wire and you can see and fix every bit of it.

- **What you remember:** A bright wire weaves along a bare spine and makes a neat loop at each joint. You can spot a pinch or a worn section at a glance, then lift the wire out without taking the arms apart.
- **Form:** Each arm is a deep, stiff spine with short swept ribs, like a fish skeleton. Small hooks in the ribs hold the low-voltage silicone wire, and smooth horns guide the joint loops. The arms print on their sides, so layers run along the length, and three broad friction discs use the M5 bolts.
- **Make it yours:** rib_sweep_deg changes the mood from an upright ladder to a fast, swept feather. Wire color does the rest. Hook size and minimum bend radius stay locked to the chosen wire.
- **Cost:** No added electronics or fasteners, just a little more wire for the loops. The arms may use less plastic than solid ones, but the many short edges will print slower for their weight.
- **Risk:** An open spine can twist or creep, so the head may droop sideways. Exposed wire can also snag. The spine needs real depth, and the 24-hour hang test must pass before the ribs are finalized.

## 3. Hush (the surprise)

It's a desk lamp that folds its face against its own arm and becomes a soft lantern.

- **What you remember:** Fold the head back and the upper arm glows. One light does two jobs: a direct beam for work and a gentle, glare-free glow for the evening, with no extra LEDs or sensors.
- **Form:** The upper arm is a long, shallow shell with a thin, ribbed window that spreads light. The ASA head folds alongside it, with a hard stop that keeps an open air gap. The window prints flat in pale, heat-tolerant filament, and the LED strip stays mounted to its aluminum channel in both poses.
- **Make it yours:** glow_pattern changes the window from calm vertical reeds to ripples or scattered seeds. The pattern is made by wall thickness, so it shows when the lantern is lit. The window length follows the head, and the CAD flags arms too short to cover it.
- **Cost:** No extra electronics. It needs pale filament for the upper arm, slower thin-wall printing and a few test tiles to tune the glow.
- **Risk:** Folding could trap heat, and the wide arm adds weight far from the base. The 4-hour heat test must pass at full brightness both open and folded, because the lamp can't sense its pose. If it fails, widen the air gap or lower the power cap for both poses.

## Missing or unconfirmed

- LED strip: watts per metre, usable length, cut points and voltage are unconfirmed. These set the heat, the brightness and the power cap.
- Power budget: the 5 W cap covers total draw, so the LED gets less than 5 W. We need the ESP32 board's measured draw.
- Aluminum channel: width, height, weight per metre and mounting method are unknown. It has to fit a 160 mm head and keep the whole head under 120 g.
- Steel weight: exact mass, shape, diameter and thickness are unknown. They set the base pocket, the minimum base diameter and the tipping margin.
- Arm range: long arms raise the tipping load quickly. At 220 mm each, the base may need to grow beyond 160 mm to keep the 1.5 margin.
- Reach: is 350 mm measured from the base hinge to the head hinge, or to the far end of the head? The second adds load to every joint.
- One-arm version: three hinges fit a two-arm lamp. With arm_count at 1, should it have two hinges?
- Hinge friction: no measured values exist for the chosen filament, nylon washers or M5 clamp force. The wear coupon must come before the final hinge size.
- Electronics: the exact ESP32, MOSFET, encoder and USB-C boards are not named, and no pin table is cited. The MOSFET board must switch fully from 3.3 V logic and work above 1 kHz. The USB-C board must request 5 V correctly from a C-to-C cable.
- Wire: gauge, outer diameter and flex life are unknown. They set the joint loops, bend radius and voltage drop.
- Power-up behavior: the light must stay off after a watchdog reset. Should it also stay off when power is plugged back in, or return to the last state?
- Maker's printer: bed size is unknown, and so is whether it can print ABS or ASA safely, with an enclosure and ventilation. Arm material is also open, because slow creep affects the sag test.
