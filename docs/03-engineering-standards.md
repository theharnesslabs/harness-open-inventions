# Engineering standards

## Repository layout

```
CLAUDE.md
docs/
schemas/
projects/
  10-refit/
    REQUIREMENTS.md     what to build
    project.json        facts used by the website
    UNKNOWNS.md         unconfirmed values
    cad/                Python source for every part
    firmware/           source, config example and tests
    guide/              build steps and images
    runs/               Tinker AI run records
    proof/              one folder per submitted test record
libs/
  cad/                  shared fits, fasteners and shells
  firmware/             shared input, display, haptics and power code
  link-standard/        shared block and connector rules
apps/
  tinker/               Tinker AI engine, command line and adapters
  site/                 website, unless it lives in the existing repo
  companion/            optional desktop app for Orbit
tools/                  validation and release scripts
```

Generated STEP, STL and 3MF files belong in versioned releases, not in Git.

## CAD

- CAD-1: Write parts as parametric Python using CadQuery. Pin the version. (The owner chose CadQuery over build123d on January 1, 2027, because Tinker AI already designs in it.)
- CAD-2: Give every part a function that takes validated parameters and returns a solid.
- CAD-3: Export STEP, STL and 3MF. Use millimeters everywhere.
- CAD-4: Keep each part inside 250 x 250 x 250 mm.
- CAD-5: Test every part at minimum, default and maximum settings for valid geometry, expected size and minimum wall thickness.
- CAD-6: Name and comment each critical dimension, and state whether it was measured or estimated.
- CAD-7: Include the recommended print direction, material, walls and supports.
- CAD-8: Provide a fit coupon. Start with a 0.2 mm gap per side for sliding fits and 0.1 mm for snug fits, then let users enter their own measured values.

## Firmware

- FW-1: Use ESP-IDF or Arduino through PlatformIO. Choose per board based on vendor support, and record why.
- FW-2: Pin library and toolchain versions.
- FW-3: Keep all pin assignments in one board file that cites the vendor's pin table or schematic.
- FW-4: Separate logic from hardware so logic tests run on a normal computer.
- FW-5: Store Wi-Fi details on the device during setup. Commit only an example config.
- FW-6: Never place an AI provider key on the device. Use a server URL the owner can set.
- FW-7: Work offline for every feature that does not require the network.
- FW-8: Show a clear state for low battery, lost connection and sensor failure.
- FW-9: Support flashing over USB with one documented command.

## Testing

- QA-1: Run validation, lint, unit tests, CAD tests and firmware builds on every pull request.
- QA-2: Name the requirement ID in each test.
- QA-3: Mark physical tests `HUMAN REQUIRED`. Never simulate one and report it as physical.
- QA-4: Cover bad input, disconnected parts and power loss, as well as normal use.

## Releases

- REL-1: Version each project separately with semantic versioning.
- REL-2: A change to any critical dimension resets that version to `concept` until it is tested again.
- REL-3: Each release includes source, exports, parts list, guide, licenses, known problems and checksums.
