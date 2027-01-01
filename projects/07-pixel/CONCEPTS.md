# Concepts: Open Handheld

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Switchback

The D-pad and face buttons live in two matching cartridges that trade sides, so one console suits either hand and a worn control comes out by itself.

- **What you remember:** You slide out the controls and swap them left for right. That makes handedness a physical choice and lets you repair one control cluster without rebuilding the console.
- **Form:** A square-shouldered center block holds the screen, with a rounded cartridge on each side and a visible step at each joint. Cartridges print flat with chunky side rails, and each holds its own switches, silicone pads and small piece of prototype board. The faceplate covers the rail stops and locks both cartridges with two screws, while the shoulder buttons stay in the main shell.
- **Make it yours:** handedness sets the starting layout, and swapping the cartridges changes it later without a reprint. Each cartridge turns half a circle when it changes sides, so an ID contact tells the firmware to remap its directions and buttons. faceplate_style changes the center frame: plain is one calm sheet, split shows the joints, and retro adds stepped ribs.
- **Cost:** Two small keyed connectors, extra prototype board and two cartridge bodies beyond a plain build. Expect more print time, more soldering and a few dollars in added parts; exact figures need a parts choice and a slice.
- **Risk:** Loose rails or worn connectors could cause wobble and missed presses. Width is also tight: a typical 2.8-inch module may leave only about 30 mm per cartridge. Swaps must be done with the power off, and the battery must stay behind a separate closed wall.

## 2. Heavy Hand

One side is a deep grip that holds the battery, and the other is a slim wing for quick thumbs.

- **What you remember:** The lopsided, comma-shaped outline tells your hands where to go. The full grip gives you a steady hold and keeps the battery in its own walled room, away from the charger and processor.
- **Form:** A rounded palm grip flows into a flatter screen body and ends in a slim, clipped wing. The shells print open side down, with fine ridges on the grip for traction and smooth surfaces around the controls. The battery bay has a screwed door, a strain-relief path for the wires and clearance on every side of the cell.
- **Make it yours:** handedness mirrors the whole body, including the battery grip and control layout, before printing. grip_depth_mm changes its character from a lean 20 mm handle to a full 30 mm palm-filler. Faceplates follow the curve in plain, split or retro styles and swap without opening the battery bay.
- **Cost:** No special electronics beyond the plain version. The curved grip needs more filament, more print time and probably some support; changing hands means reprinting both shells and the faceplate.
- **Risk:** The weight could tire one hand, so the five-person control test should include a weighted mockup. The chosen battery may not fit at the 20 mm setting, so CAD must reject any depth without safe clearance. The closed bay could also trap charging heat, which needs a supervised temperature test.

## 3. Game Masks (the surprise)

The faceplate is the game menu: fit the maze mask, switch on, and the maze game starts.

- **What you remember:** Each game has a face you can see and feel. Small pegs behind the mask press two hidden switches, so the console knows which game to open and the faceplate does a real job.
- **Form:** A plain core carries the screen and controls, while each mask extends slightly past its edge to change the outline: rising steps for runner, stacked notches for puzzle and a broken-wall border for maze. Masks print face down with raised texture, and their code pegs print as part of the back. Hooks at one edge and two screws at the other hold the mask, with the battery and wiring sealed behind the front shell.
- **Make it yours:** faceplate_style sets the plain, split or retro construction, and an added game_code setting chooses the pegs. Two switches give four states: three games and an open menu when no mask is fitted. The menu can also open any game with any mask, and makers can assign a code to their own game.
- **Cost:** Two extra tactile switches, a little wiring and up to two more input pins. One mask is close to a plain faceplate in print time; the full set adds two more faceplate prints.
- **Risk:** A warped mask or short peg could select the wrong game, so the start screen should name the game and offer the menu. Peg height needs a small test print and firm stops to protect the switches. Mask edges must stay clear of the shoulder buttons, USB-C port, card slot and speaker.

## Missing or unconfirmed

- Exact ESP32-S3 board: size, free pins and which pins flash and PSRAM use. The display, microSD, sound, 12 button contacts and battery sensing may need a button matrix or expander. This sets the wiring and board space.
- Exact LCD module: outline, active area, mounting holes, controller, backlight current and safe SPI speed. A 320 x 240, 16-bit picture at 30 fps needs about 37 Mbit/s before overhead, so partial updates matter. The outline also decides how much width is left for thumbs.
- Where the microSD socket lives: on the LCD module, on the ESP32-S3 board or on a separate part. No socket is listed, and the answer sets the card slot position and bus sharing.
- Battery size, connector, wire polarity, maximum charge current and protection details. The bay needs measured clearance, with no pressure points or screw tips near the cell.
- Charger board: size, charge current, heat, USB-C position, 5 V output and true power sharing during play. Its heat and port position affect the layout and the 45 C battery limit.
- Power use at medium brightness. A 2,000 mAh cell holds about 7.4 Wh at 3.7 V, so four hours allows under 1.85 W on average, before conversion losses and reserve.
- How firmware senses low battery, and how much warning it gets for a safe save. No sensing part is listed.
- Volume control type: a knob, a wheel or a button combination. This changes the openings, pins and parts. Speaker size and power are also unconfirmed.
- Switch height, travel and force, plus silicone pad thickness. These set the button stack and the real effect of button_height_mm.
- What handedness must do: swap the D-pad and face buttons, mirror the grip, or both. Each concept below states its assumption.
- Whether the 22 mm depth is the whole body or only the grips. grip_depth_mm reaches 30, which exceeds the target envelope.
- The text of docs/03-engineering-standards.md and docs/07-tinker-ai-requirements.md was not supplied. CAD-1 to CAD-8, the shared fasteners and the full check list still need review.
- The maker's printer bed size, nozzle and filament. A 150 mm shell should suit many desktop beds, but tolerances and heat resistance depend on the setup.
