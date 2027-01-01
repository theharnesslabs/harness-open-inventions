# Concepts: ReFit

Made by Tinker AI. A person chooses one before detailed design (TAI-6).

## 1. Keep the Core

Your test print isn't scrap: once it fits, it becomes the heart of the finished part.

- **What you remember:** A small core clicks into a bigger body. The core does the fitting and the body does the holding, so a bad fit means reprinting only the small piece.
- **Form:** Each part has two pieces: a knob hub with the shaft hole, a clip jaw with the hook, or a cover strip with the tab. The core is the fit coupon, and it slides into a keyed pocket in the body, held by a small screw where there is room or a snap where there isn't. Both pieces print flat without supports, with the core turned so its layers run along the hook or tab.
- **Make it yours:** `body_style` switches the body between soft lobes, crisp facets and deep ridges. The proven core stays the same, so you can restyle the part without losing the fit.
- **Cost:** Up to one small screw per part, plus a little extra plastic and print time for the joint. A failed fit costs only a new core, not a whole part.
- **Risk:** The joint adds a second fit to get right, and it could rattle or crack. The battery cover is the hardest case, because a thin cover may not have room for a strong pocket.

## 2. Fit Key

Print a jagged little key, try each step on the real thing, and the one that feels right sets the size of your part.

- **What you remember:** Each step has raised dots you can count by touch. You type in the dot count instead of guessing a clearance, and the finished part carries the same dots so you can reprint it later.
- **Form:** The coupon is a flat key with a stepped edge: a row of shaft holes for knobs, graded jaws for clips or graded tabs for covers. Steps start about 0.1 mm apart, to be adjusted once the printer is known. The final part is one solid piece with a smooth outline and recessed dots on a hidden face, and both prints lie flat.
- **Make it yours:** `fit_feel` offers easy, snug or firm. It picks the clearance around your best step, so the same knob can lift off easily or grip tight.
- **Cost:** No extra hardware. The key uses more plastic and time than a single-size coupon, but one print tries several fits. The final part costs about the same as a plain one.
- **Risk:** Neighboring steps may feel the same on a rough or poorly tuned printer. A small key can also print slightly differently from the full part, so the tool must still ask for as-printed measurements and propose corrections.

## 3. Honest Skin (the surprise)

The part shows what you really know: smooth where you measured, grooved where you guessed.

- **What you remember:** You can feel every guess with your thumb. Grooves point to what to measure next, and when you confirm a size, they vanish from the next version.
- **Form:** Simple, solid clips, knobs and covers wear bands of shallow grooves beside each estimated feature. Grooves cut inward on outside faces only, so fitting surfaces stay clean and overall size doesn't change. A small coupon prints first with the same skin, the inspection sheet uses the same pattern, and any unknown critical size still blocks export.
- **Make it yours:** `guess_pattern` changes the grooves to straight reeds, waves or pebbled dimples. Your mix of measured and estimated sizes makes each part look different, and a fully measured part comes out calm and smooth.
- **Cost:** No extra parts. Grooves add some print time through extra outline moves, and the CAD work is the heaviest of the three because every surface must be linked to a measurement.
- **Risk:** People may read the grooves as decoration or grip, so the sheet needs a clear key. Grooves can also weaken thin covers and clip arms, so those areas need a minimum wall and a printed label instead where grooves won't fit.

## Missing or unconfirmed

- Calipers are not in the parts list, yet every template depends on them. Confirm the maker owns a pair, or add one to the budget.
- The first broken part is not chosen. Its shape, job and intact twin decide which template to prove first.
- The appliance behind the knob is unknown. Gas, pressure, medical and mains electrical parts must be refused, and so must food-contact parts for now. We need a written rule for knobs on mains-powered appliances, plus the shaft type and nearby heat.
- Each template lists only three sizes plus clearance. Knob outer diameter, cover thickness, clip thickness, latch position and corner radii also need a parameter or a labeled estimate.
- No one has said which sizes are critical for each template. That list controls what blocks export and what must land within 0.2 mm.
- It is unclear whether the fit coupon counts as one of the two prints. I assume it does: coupon first, full part second.
- Normal load is not defined for any template, so the twice-load strength test has no target yet.
- The printer, nozzle, bed size and filament are unconfirmed. So is whether the maker can dry and print nylon. I assume PETG first.
- Screw, spring and pad sizes are not listed. They set boss sizes, pockets and minimum wall thickness.
- The job of the six photos is not stated. Photo-to-CAD is out of scope, so I assume they identify the part, guide caliper placement and support the safety check.
- The engineering standards (docs/03) and Tinker checks (docs/07) were not included here. The concepts still need checking against both.
