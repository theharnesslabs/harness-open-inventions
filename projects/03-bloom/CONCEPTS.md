# Concepts: Bloom

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Drybed

It looks like a smooth river stone until the plant is thirsty, then glowing cracks appear like parched earth.

- **What you remember:** Hidden cracks light up only for Water me. You can read the message from across the room, while the screen gives the exact state and readings.
- **Form:** A low-shouldered boulder with a broad, heavy outline and the screen set into its upper front. Cracks fan out from the pod as thin channels cut into the inside of the PETG wall, so the outside stays smooth. The body prints upright, with a separate diffuser behind the cracks and a removable, gasketed pod above the overflow.
- **Make it yours:** `crack_spread` runs from one fine fracture to a wide delta. `surface_pattern` still sets the skin to plain, ripple or facet.
- **Cost:** No extra purchased parts. I'd guess 10-20% more body print time than a plain version, plus small test tiles to find the right wall thickness. This is not a slicer result.
- **Risk:** One LED may make a bright spot instead of an even glow. Dark filament could hide it completely, so the cracks must stay close to the pod and a light-colored PETG is the safer choice.

## 2. Lookout

A big flower bud leans up over the rim and keeps watch on the soil for you.

- **What you remember:** The bud is the electronics pod, held high on a printed stem. Its shape makes the safety rule visible: water stays low, electronics stay high.
- **Form:** A simple, rounded planter with one thick stem rising at the back and a hooded bud facing forward, all within about 170 mm. The screen sits in the bud, and a small diffuser under its hood glows when water is needed. The bud prints separately, seals with the TPU gasket and fastens to the stem with screws and inserts, while the sensor cable passes over the liner rim instead of through its wall.
- **Make it yours:** `bud_character` changes the hood from a tight bud to open petals or a plain seed pod. `bud_lean_deg` makes it look alert or sleepy within a safe range.
- **Cost:** No extra purchased parts beyond a few more screws and inserts if needed. I'd guess 15-25% more print time than a plain version, mostly for the stem, hood and supports.
- **Risk:** The bud sits near the watering zone, so splashes are the main worry. It needs a closed top, a downward-facing cable plug and a drip loop. Leaves may cover the screen, and a thin stem could snap at its layer lines.

## 3. Ghost Puddle (the surprise)

When the plant is thirsty, the planter casts a puddle of warm light on the table, showing you the water it wishes it had.

- **What you remember:** The puddle appears beside the planter, not on it. It is a wordless request for water that vanishes when the state changes or night hours begin.
- **Form:** A mushroom-like outline, with a wide upper brow over a narrower base that follows the nursery pot's taper. The sealed pod sits high in the brow, with the screen facing out and the LED shining down through a clear window and a puddle-shaped mask. The brow's underside slopes gently to limit supports, and the shaded space below helps the light stand out.
- **Make it yours:** `puddle_shape` swaps the mask for a round pool, scattered drops or a winding stream. Only the small mask needs reprinting.
- **Cost:** No extra purchased parts. I'd guess 10-20% more print time than a plain version for the brow and mask, plus a few quick mask trials. It also needs clear table space in front.
- **Risk:** The puddle may look blurry, or disappear in daylight or on a dark table. The screen must always carry the full message. The narrower base also needs a tipping check, and the drip tray must not block the light.

## Missing or unconfirmed

- Nursery pot shape: I have a 110-120 mm diameter but no height, rim width, taper or drainage details. These set the liner depth and the room left for the pod.
- Size conflict: a 115 mm pot in a liner leaves roughly 18 mm per side inside a 160 mm body, before the outer wall. A 140 mm pot leaves only about 5 mm. Can the body grow beyond 160 mm for large pots, or should 160 mm stay fixed?
- Highest possible water level: this needs a defined overflow height and opening size. If the overflow clogs, water could rise to the liner rim. The pod should clear that level too, or the overflow must be very hard to block.
- Where overflow goes: is the drip tray inside the planter or under it, and how much water must it hold? Water must never collect around the USB-C plug.
- Board details: outline, thickness, screen position, USB-C position, mounting points, free pins and I2C connection all need cited sources. No cited facts were supplied.
- Air sensing: confirm that the chosen board includes a temperature and humidity sensor. If not, the parts list needs one. Heat from the board may also skew readings, so the pod needs a sheltered vent.
- Soil sensor details: blade length, maximum burial line, supply voltage, connector pin order and cable length. Its upper circuit area must stay above wet soil and the highest water level, and may need a splash cover.
- LED details: current, resistor value, beam angle and a safe GPIO pin. These decide how bright and how sharp any light effect can be.
- Night hours: how does the planter know the time? Wi-Fi, a clock on the board or manual setting would each change setup and behavior after a power cut.
- Plant and placement: is the plant edible, how wide does it spread, and which side faces the room? Leaves could hide the screen or light.
- Printer limits: bed size, nozzle size and PETG color. A 160 mm body needs a bed with some margin, and light effects depend on the filament.
