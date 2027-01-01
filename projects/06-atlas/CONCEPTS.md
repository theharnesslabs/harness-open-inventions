# Concepts: Desktop Rover

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Side-Eye

It looks where it is about to go, so you can read its next move before the wheels turn.

- **What you remember:** One wide eye sits under a huge, expressive brow. It glances toward the clearest side, pauses, then turns. The pupil shrinks as obstacles get close, so the face explains the sensor readings.
- **Form:** A forward-leaning wedge with a deep brow gives it a curious, hunched outline. The OLED sits in the brow's shade, above the depth sensor, whose view stays clear. The shell prints upright with a self-supporting slope under the brow, and the brow is a separate snap-in piece.
- **Make it yours:** A new brow_angle setting makes it gentle, doubtful or stern. top_shell_style then gives the body a plain, rounded or rugged skin.
- **Cost:** No extra electronics beyond the required Start button. It adds one small brow print and some firmware work to match the glance to the turn.
- **Risk:** A small OLED may be hard to read across a room, and the brow could block the depth sensor if set too low. CAD must limit the brow angle to protect the view. An edge stop must never wait for a glance to finish.

## 2. Belly-Up

Flip it onto its back and the rover becomes its own repair stand.

- **What you remember:** Two bold roof rails hold it steady upside down with both wheels in the air. That gives you a safe place to check motor direction, swap cells and reach the fuse. The motion sensor notices the flip, stops the motors and puts on a sleepy face.
- **Form:** A low body sits between two broad, flat-topped rails, like a tiny upturned sled. The rails stand above the OLED and controls to protect them. The chassis prints flat with raised labels and wire channels, and a belly hatch opens to the battery tray and fuse.
- **Make it yours:** A new rail_profile setting changes the outline from smooth runners to chunky roll bars or stepped bridges. All three keep the same flat resting points.
- **Cost:** No extra electronics beyond the required Start button. Expect more filament than a plain shell for the rails, plus four screws if they print separately.
- **Risk:** The rails add height and weight, which could break the 90 mm target or make it tip forward when braking. A wrong flip reading could also allow motion. Flipping must always stop the motors, and a wheel test must need a fresh, held Start press.

## 3. Pocket Meadow (the surprise)

It is a little hill of springy grass that roams your desk and bows when it stops.

- **What you remember:** Soft, weighted stalks lean as it speeds up and whip forward when it brakes. You can see a stop from any side, even when the screen faces away. Small, slow wiggles make the grass shiver for a nervous mood.
- **Form:** A smooth mound carries a crest of tall TPU stalks, with the OLED face tucked into the front slope. Stalks print flat in strips, then slide into slots, so a damaged row is easy to replace. They stay within the 90 mm height and clear of the wheels and depth sensor.
- **Make it yours:** A new stalk_style setting grows fine grass, fat reeds or round-headed mushrooms. Stalk thickness changes the temper from jittery to dreamy.
- **Cost:** No extra electronics beyond the required Start button, and it uses the same TPU as the tires. It adds several slow TPU strips and a few test stalks to tune the bend.
- **Risk:** TPU may be too stiff or too damped to sway clearly at this low speed, so print one test strip first. Swaying could also disturb the motion sensor, which needs a rigid chassis mount. Mood wiggles must be speed-limited, blocked near edges and cut off at once by an edge stop.

## Missing or unconfirmed

- Motor length, shaft size, gear ratio, encoder counts and stall current. These set the clamp, the top speed, and whether the TB6612 has enough current margin. Measure the real motors.
- Exact boards: ESP32-S3, depth sensor, motion sensor, OLED, motor driver and edge sensors. Mounting holes, voltages and safe pins are unconfirmed, and no facts are cited yet.
- Regulator type. Five NiMH cells are 6 V nominal, higher when fresh and near 5 V when low. A basic 5 V regulator may drop out, so a buck-boost type may be needed.
- Battery holder layout. Five AA cells side by side take roughly 75 x 55 mm, over half the chassis length. Their weight also decides the balance over the wheels and caster.
- Stopping distance. At 0.3 m/s, a 100 ms response alone uses 30 mm, before braking. The edge sensors must lead the wheels by more than that plus the measured braking distance.
- Rear and side edge cover. Two front sensors cannot see a drop behind the rover or beside a swinging tail. Should it only retrace ground it has just crossed, or may we add rear sensors?
- Table surfaces. Black, glossy, glass and patterned tops may fool reflective edge sensors. We need sample surfaces, sensor range and ride height to set thresholds and write the exclusion list.
- The depth sensor's usable view at 55 mm height. Its lower rows may see the table, and low, clear, black or shiny objects may be missed.
- Start button. It is required but not in the parts list. Confirm a separate momentary button or a suitable button on the chosen board.
- Fuse rating and wire gauge. Both depend on measured running and stall current.
- Runtime. The 45-minute target needs the cell capacity and a measured average current.
