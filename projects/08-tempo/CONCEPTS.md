# Concepts: Tempo

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Eaves

It's a little roofed tower that spills a pool of light onto your desk, and the pool fades as your time runs out.

- **What you remember:** The light lands on the desk, not in your eyes. You can sense time slipping away at the edge of your vision, while the screen's large digits and shrinking arc give the exact answer.
- **Form:** A narrow weighted stem flares into a wide round brim, like a mushroom with a flat top. The LED ring hides under the brim behind a flat printed diffuser, with Orbit's collar and the knob on top. The tall_base prints upside down with a sloped underside to limit supports, and raised_marks on the brim give fingers a fixed front and quarter points.
- **Make it yours:** base_style changes the light itself. Plain casts a smooth pool, while ribbed runs fins under the brim that comb the light into rays.
- **Cost:** No parts beyond the listed set. Expect somewhat more print time than a plain drum because of the wide brim, and the flat diffuser is quick to reprint.
- **Risk:** The pool may look weak on a dark desk or in a bright room. The narrow stem could also tip if someone leans on the brim, so the foot width and weight need early checks.

## 2. Stairwell

It's a spiral staircase for time: 18 steps, five minutes each, and the lights go out step by step as you work.

- **What you remember:** Each stair stands for five minutes. While setting, one strong pulse means one stair, so 15 minutes is three strong pulses. While running, the number of lit stairs shows roughly how much time is left without relying on color.
- **Form:** A round tower wrapped by one rising spiral of 18 broad steps, giving it a lopsided, shell-like outline. Light channels inside carry the ring's glow to a thin diffuser window at each step, and the whole light dims as time passes. The tall_base prints upright, and raised_marks label the 15-minute landings by touch.
- **Make it yours:** base_style changes the climb. Plain gives smooth, quiet treads, while ribbed gives grooved treads that are easier to find and count by finger. mark_height_mm makes the landings subtle or bold.
- **Cost:** No extra electronics. This is likely the slowest print of the three because of the steps and inner light walls, and it needs the most fit testing around the LED ring.
- **Risk:** Light may leak between steps, and the ring's LED count may not divide neatly into 18. People may also expect to set time by pressing a stair, so the guide must say that the knob sets it and the stairs show it.

## 3. Low Tide (the surprise)

It's a glowing wall that drains like the tide, using only dimming light and plastic that gets thicker toward the top.

- **What you remember:** The glow sinks down the wall as the light dims. The thick upper wall goes dark first and the thin lower edge glows last, so you read time by height, with no moving parts. The screen still gives the exact time.
- **Form:** A flared cup shape with a weighted foot, a tall translucent wall and Orbit's collar at the top. The LED ring sits low and shines up behind a diffuser that thickens from bottom to top, staying within 0.8-1.6 mm. It prints upright as one sleeve, with raised_marks as tide lines you can see and feel.
- **Make it yours:** diffuser_mm sets the middle thickness, which changes how quickly the upper glow disappears, with every part of the wall held within 0.8-1.6 mm. base_style switches from a calm, plain wall to ribbed, where slim uprights split the glow into reeds.
- **Cost:** No extra parts. The tall diffuser takes longer than a flat one and needs slow, even printing. Plan on several short test sleeves to match thickness, filament and brightness.
- **Risk:** The sinking edge may be too soft to read, especially in daylight, because eyes adapt and filaments vary. Test a short sleeve first. If the effect is weak, the wall still works as a fading light, but the main idea is lost.

## Missing or unconfirmed

- Orbit's collar CAD, fastener pattern and tolerances. All three concepts reuse the collar unchanged, and the target of reusing half of Orbit's parts and code can't be judged without them.
- Measured size of the knob display board: diameter, depth, mounting points, USB-C position and cable clearance. These set the neck, the cable exit and how much room is left inside 60 mm.
- Knob steps per full turn, and whether it spins endlessly. This decides whether 25 minutes in under 3 seconds needs faster counting on quick turns. If it spins endlessly, raised marks on the base can't show the set time by themselves.
- Vibration strength range on the real board. Minute pulses, stronger 5-minute pulses and low, medium and high levels must all feel different through the housing.
- The exact LED ring: outer and inner diameter, thickness, LED count, which way the LEDs face, and full-white current. ring_outer_diameter_mm must be measured before the light chamber is drawn.
- The power path. Can one USB-C input safely feed the knob board, light board and ring, or is a splitter needed? The fuse or limiter value and the firmware current cap depend on this.
- The exact small ESP32 board, its size, and cited pin tables for both boards. The ring may also need a data level shifter.
- How the two boards link. I assume a direct wireless link with no home network, which fits 'Connection: None needed'. The light's behavior when that link drops also needs a decision.
- The weight's material, size and mass, plus the turning force of the knob. The base must not slide or tip when used with one hand or a weak grip.
- The filament's color and how much light it passes. Diffuser results depend on both, so the three thickness samples should be printed before the form is fixed.
