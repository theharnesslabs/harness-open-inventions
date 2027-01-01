# Concepts: Tinker Pocket Pet

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Hold My Paw

You hold its little paw to talk, and when you let go, it stops listening.

- **What you remember:** The side button is a paw that sticks out of the body. It makes the privacy rule physical: holding hands means recording, letting go means stopped. An on-screen indicator stays lit the whole time.
- **Form:** A plump body with one paw breaking the outline. The paw is the button_cap, printed flat as one piece with a long, springy arm, and a hard stop in the inner_frame takes the force before the board's button does. Round, square and creature shells slide on from behind and snap in place, while four screws join the faceplate and frame at the corners, outside the battery area, with their tips in closed bosses.
- **Make it yours:** Add a paw_style setting: mitten, claw, flipper or robot grip. It changes who you are holding hands with. shell_style sets the body, and name_text goes on a raised wristband.
- **Cost:** No extra bought parts. Expect one small extra print, plus a few test paws to tune the spring. It should be the closest of the three to a plain case in print time.
- **Risk:** A pocket could squeeze the paw and start a recording. The bumper needs raised guards around it, and firmware needs a maximum recording time. The arm could also crack or feel mushy, and an awkward button position would need a longer linkage.

## 2. Glowmane

Its mane lights up with its mood, using only light borrowed from the screen.

- **What you remember:** A ruffled collar catches light from the screen's outer pixels. It carries the recording signal to the edge of the body, so people beside you have a better chance of seeing it. The normal on-screen indicator stays on too.
- **Form:** A sunburst outline with short, rounded ruffles around the face. The front_faceplate prints face-down in clear or pale PETG, with a thin lip over the screen's edge and glass_gap_mm keeping it off the glass. Darker round, square or creature shells snap on behind it, and corner screws end in closed bosses away from the battery.
- **Make it yours:** Add a mane_style setting: petals, spikes, scallops or a smooth halo. The same pet can look gentle, fierce or calm. Each replaceable face can have its own edge color, and name_text can be a thin, glowing line in the lower lip.
- **Cost:** No added lights or wiring. It needs a small amount of clear or pale filament, a slower faceplate print and a few light-test strips. The lip also gives up a narrow band of screen and edge touch.
- **Risk:** The glow may be too weak in daylight or fade before it reaches the ruffle tips. A lip that sags could press on the glass or cause false touches. Bright edge pixels also add heat and may wear unevenly, so the glow should be brief and dim when idle.

## 3. Hermit (the surprise)

Like a hermit crab, it pops out of its shell, turns around and goes back in to hide.

- **What you remember:** One reversible body gives you two states. Face out, it is awake and ready. Face in, the shell shields the screen and covers the talk button, and you see a sleeping face on its back.
- **Form:** The inner_frame and faceplate form a slim cartridge that fits the shell either way around. Matching side grooves meet springy shell tabs, and only one side of the shell has a button opening, so turning the body around covers the button_cap. The sleeping face prints as shallow relief on a smooth outer back, while four corner screws sit in closed bosses clear of the battery and a TPU bumper softens the shell's rim.
- **Make it yours:** shell_style changes the home it lives in: a round pebble, a square hut or a creature's burrow. Add a sleep_face setting for peaceful, grumpy or dreaming. name_text sits under the closed eyes, so the name shows when it hides.
- **Cost:** No extra bought parts. It needs more fit-test prints than a plain case, and likely more print time for the double-sided body. Extra clearance will also use some of the 20 mm depth.
- **Risk:** This is the hardest fit. Tabs will wear faster because people will flip it often, beyond the 200-swap target. USB, sound openings and the button must work with the reversed body, heat may build up, and the glass needs a recessed rim so it never rubs. Hiding blocks the button but does not cut power, so the guide must say so.

## Missing or unconfirmed

- Ask first: which board revision is in hand, V1 or V2? This sets the measurements, the display and touch drivers, and the first faceplate print.
- Measured board size. 45.2 x 37.6 mm is unconfirmed. We also need total thickness, glass outline, corner radius, active screen area and tallest part on the back.
- Exact positions of the USB-C port, buttons, microphone, speaker and battery connector. These fix every opening, and they could rule out a concept.
- Which onboard button firmware can read as press-and-hold, and whether it has a power or boot role. Its travel and side are also unknown.
- Whether the speaker comes with the board, how big it is, and how much air space it needs.
- Battery length, width, thickness, lead exit, connector polarity and swelling allowance. The 20 mm depth target can't be confirmed without them.
- M2.5 insert diameter and length, plus screw length. These decide boss size and how far each screw tip stays from the pouch.
- Board heat in use, especially while charging or inside a closed shell. The surface target is under 40 C after 1 hour in a 25 C room.
- How it will be carried: loose in a pocket, on a lanyard or on a clip. This changes the button guard and the loop.
- Printer nozzle size, and whether the maker can print TPU. The bumper and flexible parts depend on it.
- A cited pin table for both board versions. No cited facts were supplied, so no pins are assumed here.
- The text of docs/03-engineering-standards.md and docs/07-tinker-ai-requirements.md. Neither was included, so CAD-1 to CAD-8 and the full check list are not yet confirmed against these concepts.
- The voice server's audio format and reply method. This affects firmware and the 3-second reply target, not the basic shape.
