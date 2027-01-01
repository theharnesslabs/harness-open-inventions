# Instructions for Claude Code

You are building Harness Open Inventions: ten open-source hardware projects and the website that lets people build, customize and share them.

**The ten projects must be designed through Tinker AI, Harness Labs' design system.** You build, run, test and improve Tinker AI. You do not quietly design the projects yourself.

"Tinker AI" means the design system. "Tinker Pocket Pet" means project 1, the gadget.

## Read first

1. `docs/01-product-requirements.md`
2. `docs/03-engineering-standards.md`
3. `docs/07-tinker-ai-requirements.md`
4. The `REQUIREMENTS.md` and `TINKER_BRIEF.md` of the project you are working on
5. `docs/05-build-plan.md` for the current milestone

## Rules that always apply

- **Design through Tinker AI.** Start each design with a Tinker run and save its run record. If Tinker cannot do something, log the gap and improve Tinker first.
- **Label every exception.** If you or a person must write a design file directly, record it as `claude-code` or `human` in the provenance. Never credit Tinker AI for it.
- **Never claim physical results.** You cannot print, measure, solder or test hardware. Mark that work `HUMAN REQUIRED` and write exact instructions for it.
- **Never change a project's `status`** beyond `concept` unless a valid human-submitted proof record supports it.
- **Never invent** a dimension, pin number, price or test result. Use a cited source, or mark the value `unconfirmed` and add it to the project's `UNKNOWNS.md`.
- **`project.json` is the source of truth** for facts shown on the website. Do not copy those facts into page code.
- **Everything customizable is a named parameter** with a default, a range, a unit and a description.
- **No secrets** in the repository, firmware or website bundle.
- **Work on one milestone at a time.** Do not start the next one until the owner approves.
- **Ask before** adding a paid service, a database, analytics, user accounts or a license change.

## Definition of done

- Every requirement ID in scope is implemented or listed as open.
- Tests cite the requirement IDs they cover.
- Type checks, linting, unit tests, schema validation and the site build all pass.
- CAD regenerates from source, with no hand-edited exports.
- The pull request lists what was tested in software and what still needs a person.

## Commands

Create these in Milestone 0 and keep them working:

| Command | Purpose |
| --- | --- |
| `make setup` | Install dependencies |
| `make validate` | Check all project, run and proof data |
| `make tinker PROJECT=10-refit` | Run Tinker AI on a project's brief |
| `make cad PROJECT=10-refit` | Generate STEP, STL and 3MF files |
| `make firmware PROJECT=02-orbit` | Build firmware |
| `make test` | Run all software tests |
| `make site` | Build the website |
