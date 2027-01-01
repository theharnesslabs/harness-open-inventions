# Concepts: EchoNote

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Dog-Ear

It's a tiny notebook page with a folded corner: press the corner to speak, and let go to save the thought.

- **What you remember:** The folded corner is the record button. Your thumb can find its raised diagonal edge in a pocket, and its glowing crease shows when you are recording.
- **Form:** A slim slab with one corner cut away and filled by a raised triangular flap. The flap is a separate TPU record_button with a built-in hinge, pressing a tactile switch below. The PETG shells print flat, and a clear PETG light_pipe forms the crease; fine page lines along the sides add grip.
- **Make it yours:** A proposed corner_fold setting changes the flap from a crisp, shallow crease to a big, curled page. An optional clip on the back holds it to a real notebook.
- **Cost:** No extra electronics beyond the listed switch and LED. It adds a small TPU print, a filament change and a few hinge test pieces compared with a plain button.
- **Risk:** The hinge may feel mushy, tear or press itself in a tight pocket. A raised guard beside the flap and a firm stop under it should help, but the switch must fit clear of the board and battery.

## 2. Ridge Light

It's a pocket-sized mountain range whose whole skyline lights up when it is listening, so everyone nearby can tell.

- **What you remember:** The glowing skyline makes recording public, not secret. It can be seen from the front, back and above, and it reminds the owner to ask for consent.
- **Form:** A rectangular body rises into a low, uneven ridge along the top edge. A clear PETG light_pipe is clamped between the two shells and spreads light from one LED along the peaks. The record_button sits in a deep thumb valley on the side, so you can find it without looking.
- **Make it yours:** A proposed skyline setting swaps the ridge for rolling hills, city roofs or a trace of your own voice. Every choice keeps a minimum lit area, and none can turn the light off.
- **Cost:** One larger clear print and more fitting work than a small light dot. The single LED stays, though a brighter one may cost some battery life.
- **Risk:** One LED may leave a bright spot and dim ends, or look weak in sunlight. The ridge also adds height, so it may push past the 60 mm target once the board is measured.

## 3. Shy Ear (the surprise)

It's a recorder with an ear that physically opens while you hold it and closes when you let go.

- **What you remember:** The microphone openings disappear behind a sliding shutter at rest. You can see and feel whether the ear is open, which makes the privacy state easy to understand.
- **Form:** One side swells into a rounded ear shape, with a sliding thumb pad on its rim. The PETG record_button carries a thin, perforated shutter on a printed TPU return spring; its holes line up with the shell before the switch closes. A light_pipe outlines the ear, and firmware always turns it on before the microphone starts and off after it stops.
- **Make it yours:** The mic_hole_pattern setting changes its expression: single is a pupil, slot is a set of gills, and grid is a field of dots that blink open. The clip stays optional.
- **Cost:** No extra electronics, but a small TPU spring and more sliding-fit test prints than a plain button. It is the hardest of the three to tune.
- **Risk:** The slide could click or scrape into the recording, clog with lint, or delay the first word. The shutter is a visible privacy cue, not soundproofing or an electrical cutoff, and the guide must say so. It also depends most on where the microphone sits.

## Missing or unconfirmed

- First question, because it can change every layout: where is the microphone on your board, and which way does it face? Please measure from two board edges. Nothing in the brief confirms this.
- Measured board length, width and thickness, plus the positions of the screen, USB-C port, microSD slot, buttons, battery connector and mounting holes.
- Battery size, capacity, connector, polarity and proof of a protection circuit. The parts list has no separate battery line, so confirm whether the battery version includes one. The cell, its 1.0 mm clearance and the board may not fit in 16 mm.
- A cited pin table showing free pins for the record button and LED, including which pins can wake the board from sleep.
- Wake-up time and sleep current. Capture must start within 250 ms, yet the battery must last 7 days at 10 minutes a day. These two targets may pull against each other.
- How the owner triggers Sync and Delete with only record and power buttons. Delete needs a confirmation step that is hard to trigger by accident.
- What server receives synced notes, who runs it, and how it confirms a deletion. A delete request also needs a plan for when the device is offline.
- Where the encryption key lives, and how encrypted notes stay recoverable after power loss while still opening as valid WAV files.
- How the clock is set and kept without network traffic. Dated files depend on it.
- LED type, size, brightness and current. The recording light must be easy to see in daylight without draining the battery too fast.
- Whether the board's existing buttons can be reached through the shell, and whether one can serve as the power button.
- The contents of docs/03-engineering-standards.md and docs/07-tinker-ai-requirements.md. They were not included, so CAD-1 to CAD-8 and the required checks are still unread.
- The maker's printer bed, nozzle size and ability to print TPU. These set the smallest holes, hinge thickness and light-pipe detail.
