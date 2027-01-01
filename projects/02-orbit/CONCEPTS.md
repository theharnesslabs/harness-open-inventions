# Concepts: Orbit

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Shoreline

It's a dial you can find your way around with your fingertips, without looking.

- **What you remember:** A raised shoreline runs around the fixed collar, with a different bump or dip beside each touch zone. Your finger finds play, next or previous while your eyes stay on your work.
- **Form:** A low, round wedge with a softly wavy rim, like a pebble with a coast. The rim stays below the turning ring, so fingers can still grip it. The steel drops into the base from above, onto a solid floor, and the screwed-down collar traps it; the collar prints flat with its landmarks facing up.
- **Make it yours:** `rim_landmarks` sets the shape and position of each bump: calm waves, sharp peaks or your own layout. The firmware reads matching touch zones from the config file. `base_style` adds smooth or fluted sides.
- **Cost:** No extra parts. The collar takes slightly longer to print than a plain one, and matching the touch zones adds a little firmware work.
- **Risk:** The landmarks may sit too far from the glass to guide a finger well. If the still part of the case is very short, there may be little room for a rim. Print a collar alone first to check reach and ring clearance.

## 2. Strata

It's a dial that shows you how it was built, layer by layer.

- **What you remember:** The base steps up like a contour map, with numbered terraces that match the build steps. Narrow windows show the steel inside, so a beginner can see what goes where and check that the weight is in place.
- **Form:** A terraced hill, sliced at an angle to hold the screen. Each terrace follows the print layers, so the lines look deliberate. The steel loads from above onto a solid floor, the windows are much smaller than the steel, and the screwed-down collar locks it in.
- **Make it yours:** `terrace_count` changes the character: a few bold steps look like a monument, many fine ones look like a map. `base_style` keeps the terrace edges smooth or cuts flutes across them.
- **Cost:** No extra parts. Expect a modest rise in print time for the extra walls and window edges. A filament color change is optional.
- **Risk:** The front of the base is very shallow, so the lower terraces may be cramped and the numbers hard to read. Windows could also weaken a thin wall, so they belong at the taller back and sides. Loose washers may rattle without a snug pocket.

## 3. Comet (the surprise)

It's a dial with a tail, and the tail tames the cable.

- **What you remember:** The round base sweeps back into a curved tail that swallows the USB-C cable. It guides the cable away from your hand, takes the strain off the plug and gives the base a longer footprint to resist twisting.
- **Form:** A tilted round head flows into a low, tapering tail, about 80 mm wide but deeper front to back. The cable presses into a channel under the tail, and the TPU ring follows the whole outline for grip. The base prints flat side down in one piece; the steel loads from above onto a solid floor and is trapped by the screwed-down collar.
- **Make it yours:** `tail_sweep_deg` curls the tail left, right or straight back to suit your desk and cable. A short, straight tail feels calm; a long curl feels fast. `base_style` can run flutes down the tail like streaks.
- **Cost:** No extra parts. It uses the most PETG and TPU of the three, and has the longest print because of the larger base.
- **Risk:** The cable's plug or bend may not fit the channel, so measure the real cable first. The long base could lift at the tail tip while printing, and it takes more desk space. If 80 mm is also a depth limit, this concept doesn't fit the brief.

## Missing or unconfirmed

- Which part of the board's case turns and which stays still. The collar may only grip the still part. This decides the collar's shape in all three concepts.
- True case diameter and height. 66 mm and 22 mm are defaults to confirm with calipers.
- How the still part can be held: screw holes, a lip or a smooth wall. This decides between screws and a clamp.
- USB-C position, plug size and bend direction. Also confirm whether plug orientation matters on this board, because a right-angle plug may only fit one way.
- Board weight. A 60 mm steel disc weighs about 22 g per mm of thickness, so 6 mm gives about 133 g. We need the board and print weights to know how much steel reaches 250 g.
- Whether the height target can flex. At 15 degrees, a 66 x 22 mm case is already about 38 mm tall, leaving about 7 mm for the floor and steel at the front. At 25 degrees the case alone is about 48 mm, over the 45 mm target.
- Steel choice: one disc or a washer stack, with real diameter, thickness and edge finish. This sets the pocket depth and how we stop rattles.
- Bluetooth range with steel under the board. The antenna position is unconfirmed, and nearby steel can weaken the signal.
- Vibration strength, and whether the ring has its own clicks. A heavy base may dull the buzz.
- Pin table. No cited facts exist yet, so encoder, touch, screen and vibration pins are all unconfirmed.
- Whether the builder has a soldering iron to fit heat-set inserts. If not, captive nuts would suit a first build better.
- Whether 80 mm limits only the width or also the front-to-back depth. Comet needs extra depth.
