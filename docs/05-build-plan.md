# Build plan

Work through the milestones in order. Start Claude Code at the repository root and paste one prompt at a time.

A milestone is finished in software when its exit check passes. Physical testing continues separately and can change the design.

## Milestone 0: Foundation

**Delivers:** Repository, data validation and automated checks

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 0 only.

Set up the repository described in docs/03-engineering-standards.md. Create the make commands in CLAUDE.md, validate all ten project.json files, add CI, and create UNKNOWNS.md for each project from its unconfirmed values. Add official license texts only after I approve docs/06-open-decisions.md. Do not build Tinker AI, CAD, firmware or website pages yet.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** All checks pass on a clean clone.

## Milestone 1: Tinker AI audit

**Delivers:** A factual report on what Tinker AI can do today

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 1 only.

Inspect the Harness Studio and Tinker AI source code I give you access to. Ask me for it if it is missing. Complete the audit in TAI-1 to TAI-3 of docs/07-tinker-ai-requirements.md. Recommend what to keep, change and build. Do not write new engine code until I approve the report.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** The owner has approved the gap report.

## Milestone 2: Tinker AI core

**Delivers:** Tinker can take a brief and produce checked, editable CAD

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 2 only.

Build or extend Tinker AI to meet TAI-4 to TAI-24. Use the fit coupon and drawer clip as the test cases. Keep the model provider behind an adapter.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** Tinker makes a valid fit coupon and drawer clip from the ReFit brief, with complete run records.

## Milestone 3: ReFit, made with Tinker AI

**Delivers:** Fit coupon and three part templates

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 3 only.

Use Tinker AI to create project 10-refit from its TINKER_BRIEF.md and REQUIREMENTS.md. Log every gap and fix Tinker before using a manual workaround. Write the instructions I need to print and measure the first coupon, then stop.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** Software tests pass, provenance is complete and a printable coupon is ready.

## Milestone 4: Website

**Delivers:** Library and project pages for all ten

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 4 only.

Inspect the existing harnesslabs.io code first and summarize its stack and design. Then build WEB-1 to WEB-11, WEB-24 to WEB-32 from docs/02-website-requirements.md, using project.json and run records as the only source of project facts.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** All ten pages show true status, safety text and provenance.

## Milestone 5: Customizer

**Delivers:** Configurable ReFit parts on the website

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 5 only.

Write the customizer spike described in docs/02-website-requirements.md and wait for my decision. After approval, build WEB-12 to WEB-18 for 10-refit only.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** A user can export a valid custom part.

## Milestone 6: Tinker Pocket Pet

**Delivers:** Faceplate, then the USB version

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 6 only.

Use Tinker AI to design the Tinker Pocket Pet faceplate from measured board values. Stop and ask me for the measurements if they are still unconfirmed. Then create the frame, shells and USB firmware. Turn on the website customizer for this project. Leave battery work for a later milestone.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** Faceplate files and firmware build for the board in hand.

## Milestone 7: Community

**Delivers:** Remix and proof submissions

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 7 only.

Build WEB-19 to WEB-23, the GitHub issue forms and the proof review checklist. Test them with one fake remix and one fake proof record, both clearly labeled as test data and removed before release.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** A maintainer can review a submission end to end.

## Milestone 8: Orbit and Tempo

**Delivers:** One platform, two products

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 8 only.

Use Tinker AI to create Orbit first. Move shared rotation, touch, haptics and display code into libs/firmware. Then ask Tinker AI to remix Orbit into Tempo. Turn on the website customizer for Orbit. Report how much was reused and how many human changes were needed.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** Both build, and Music mode works without a companion app.

## Milestone 9: Bloom, Forma, EchoNote

**Delivers:** Sensing, structure and audio

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 9 only.

Use Tinker AI to create these one at a time in the order Bloom, Forma, EchoNote. Open a separate pull request for each and stop for my review between them.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** Software checks pass for each project.

## Milestone 10: Open Handheld, Desktop Rover, Link

**Delivers:** Advanced projects

**Prompt:**

```text
Read CLAUDE.md and the documents it lists. Work on Milestone 10 only.

Use Tinker AI to create these one at a time. Use the public titles unless I have approved final names. For Link, write the block standard for approval before writing firmware.

Finish with a list of requirement IDs completed, tests run, unknowns, and work that needs a person.
```

**Exit check:** Simulators and software checks pass.

## Work only a person can do

- Buy parts and measure the exact boards received
- Print, assemble, solder and check battery polarity
- Run heat, drop, water, wear and motion tests
- Watch first-time builders
- Approve names, licenses, safety wording and releases
