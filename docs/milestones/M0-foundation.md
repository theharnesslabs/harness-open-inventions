# Milestone 0: Foundation

Done January 1, 2027. All of it was made by Claude Code. No invention was designed, and nothing physical was made or tested.

## Requirements covered

| ID | How |
| --- | --- |
| LC-1 | All ten `project.json` files validate. Facts repeated in `README.md` and `REQUIREMENTS.md` must match them. |
| LC-2, PRF-1 to PRF-4 | A status or a passed test needs a person's record for that exact version, with its evidence files. |
| PR-6 | `UNKNOWNS.md` for each project, generated from its data and checked for staleness. |
| PR-7, TAI-23 | Every file in `cad/`, `firmware/` and `guide/` must be credited in a run record that matches its current contents. |
| TAI-19 | A run can't be accepted with a failed check. |
| WEB-30 | Submitted records are read, never run, and can't point outside their folder. |
| QA-2 | Tests name their requirement IDs. |
| QA-1 | In part: validation, lint, types and unit tests run on pull requests. CAD tests and firmware builds join with their milestones. |

## Open

- The pull request checks haven't run on GitHub, because the repository hasn't been published.
- `make tinker`, `make cad`, `make firmware` and `make site` say they aren't built and fail.
- License texts wait for D-1 to D-4.
- A program can check that evidence is present and consistent. A maintainer must check that it's true (PRF-5) and that a Verified copy came from outside Harness Labs (PRF-6).

## Work only a person can do

- Decide D-1 to D-12 in `docs/06-open-decisions.md`.
- Buy the boards and measure the sizes marked `HUMAN REQUIRED` in each `UNKNOWNS.md`.
