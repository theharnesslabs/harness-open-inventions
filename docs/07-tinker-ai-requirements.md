# Tinker AI requirements

Tinker AI is Harness Labs' design system. It turns a plain-language brief into editable, checked design files, and keeps a record of how it got there.

The ten projects are both its first public work and its test suite.

## Current state

Checked January 1, 2027, using only public pages:

- [Harness Studio](https://harnesslabs.io/studio) is in private preview behind sign-in. Its features could not be inspected.
- [Mission Control](https://harnesslabs.io/mission-control.html) is a browser prototype and says no AI or hardware is connected.
- No public Tinker AI API, command line or documentation was found.

Do not assume an API exists. Milestone 1 establishes the facts.

## Who does what

| Role | Responsible for |
| --- | --- |
| Tinker AI | Questions, concepts, parameters, CAD source, parts list, firmware draft, build guide and design checks |
| Claude Code | Building and running Tinker, integration, tests, website and pull requests |
| Person | Approvals, measurements, purchases, printing, assembly and physical tests |

## Audit

- TAI-1: List every Tinker and Studio feature, and mark it working, simulated or missing. Cite the code.
- TAI-2: Run the ReFit brief through the current system and save the true output, including failure.
- TAI-3: Write a gap report comparing the system with this document, with effort and risk for each gap.

## Workflow

- TAI-4: Follow the site's six stages: Discover, Invent, Engineer, Make, Assemble and Share.
- TAI-5: Read a `TINKER_BRIEF.md` and `project.json`. Ask no more than one question at a time, and only when the answer changes the design.
- TAI-6: Offer up to three concepts with trade-offs. Wait for a person's choice before detailed design.
- TAI-7: Write parametric CAD source, not only a mesh.
- TAI-8: Generate parts data from cited sources. Mark anything unconfirmed.
- TAI-9: Draft firmware using the shared libraries and a cited pin table.
- TAI-10: Write a build guide from the actual parts and assembly order.
- TAI-11: Revise a design from measured results, and explain each changed value.
- TAI-12: Remix an existing project while keeping its history and credit.

## Checks Tinker must pass before showing a result

- TAI-13: Geometry is a valid solid and fits the 250 mm limit.
- TAI-14: Walls, holes and clearances meet the chosen material's minimums.
- TAI-15: Parts do not collide in the assembled model.
- TAI-16: Every part in the list is used, and every used part is listed.
- TAI-17: Firmware compiles for the stated board.
- TAI-18: Safety rules in `SAFETY.md` are applied. Unsupported requests are refused with a reason.
- TAI-19: Failed checks are shown plainly. Tinker never reports a pass it did not run.

## System

- TAI-20: Provide one engine with three entry points: a command line for Claude Code, a typed library for the Studio, and a local MCP server for AI tools. Build the command line first.
- TAI-21: Keep the model provider behind an adapter, so it can be changed without rewriting Tinker.
- TAI-22: Run generated code in a sandbox with no network, no secrets and limits on time and memory.
- TAI-23: Save a run record for every attempt, including failures, that matches `schemas/run.schema.json`.
- TAI-24: Stop at a configurable spending limit and record the cost of each run.
- TAI-25: Never buy, print, publish or send user data without a person's approval.
- TAI-26: Use no user's private design for training or examples without opt-in consent.

## Command line

These commands define the intended interface. They do not exist until built.

```text
tinker run --project 10-refit --stage engineer
tinker check --project 10-refit
tinker revise --project 10-refit --proof proof/<record>.json
tinker remix --from 02-orbit --to 08-tempo
tinker report --project 10-refit
```

## When Tinker falls short

1. Record the failed run.
2. Add the failure as a test case.
3. Improve Tinker and run it again.
4. After three failed improvements, ask the owner whether to allow a manual workaround.
5. Label that work `claude-code` or `human`, and keep the gap open.

## Provenance

Each design file is credited to `tinker-ai`, `claude-code` or `human`. Mixed files list every contributor. The website reports the count of files by contributor and the number of human changes. It may say "Designed with Tinker AI" only when Tinker produced the accepted CAD source and parts list.

## Scorecard across the ten projects

| Measure | Why it matters |
| --- | --- |
| Share of accepted design files made by Tinker | Shows how much it really does |
| Human changes per project | Should fall over time |
| Prints before a part fits | Tests geometry and fit |
| Failed checks caught before printing | Shows the checks are useful |
| Cost and time per accepted design | Shows it is practical |
| Same brief, three runs | Shows results are repeatable |

Use the same briefs and measures if you compare Tinker with another product. Publish all results, and check that product's terms first.
