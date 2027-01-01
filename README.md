# Harness Open Inventions

Ten open-source inventions from [Harness Labs](https://harnesslabs.io), designed with Tinker AI, that anyone can build, customize, recreate and share.

Claude Code builds and runs the system. Tinker AI designs the inventions. People build and test them.

**Nothing here has been built or physically tested yet.** Every project starts as `Concept` and earns each later status with published evidence.

## The ten projects

| # | Project | Level | Wave | Parts estimate | Requirements |
| --- | --- | --- | --- | --- | --- |
| 1 | Tinker Pocket Pet | Intermediate | 1 | $45-$55 | [Read](projects/01-tinker/REQUIREMENTS.md) |
| 2 | Orbit | Beginner | 2 | $65-$80 | [Read](projects/02-orbit/REQUIREMENTS.md) |
| 3 | Bloom | Intermediate | 2 | $50-$64 | [Read](projects/03-bloom/REQUIREMENTS.md) |
| 4 | Forma | Intermediate | 3 | $45-$70 | [Read](projects/04-forma/REQUIREMENTS.md) |
| 5 | EchoNote | Intermediate | 3 | $35-$50 | [Read](projects/05-echonote/REQUIREMENTS.md) |
| 6 | Desktop Rover | Advanced | 4 | $90-$130 | [Read](projects/06-atlas/REQUIREMENTS.md) |
| 7 | Open Handheld | Advanced | 4 | $60-$85 | [Read](projects/07-pixel/REQUIREMENTS.md) |
| 8 | Tempo | Beginner | 2 | $65-$85 | [Read](projects/08-tempo/REQUIREMENTS.md) |
| 9 | Link | Intermediate | 4 | $90-$140 | [Read](projects/09-link/REQUIREMENTS.md) |
| 10 | ReFit | Beginner | 1 | $25-$40 | [Read](projects/10-refit/REQUIREMENTS.md) |

Estimates cover one prototype. They exclude the printer, tools, shipping, tax and failed prints.

## Start developing

1. Put these files at the root of a new, empty Git repository.
2. Open the repository in Claude Code. It reads `CLAUDE.md` automatically.
3. Paste the Milestone 0 prompt from `docs/05-build-plan.md`.
4. Review and merge each milestone before starting the next.

## What is in this package

| File | Purpose |
| --- | --- |
| `CLAUDE.md` | Working rules for Claude Code |
| `docs/01-product-requirements.md` | Goals, users, scope and launch criteria |
| `docs/02-website-requirements.md` | Pages, customizer, community and accessibility |
| `docs/03-engineering-standards.md` | Repo layout, CAD, firmware and testing |
| `docs/04-proof-standard.md` | How a project earns Printed, Assembled or Verified |
| `docs/05-build-plan.md` | Milestones, with a prompt for each |
| `docs/06-open-decisions.md` | Choices that need the owner |
| `docs/07-tinker-ai-requirements.md` | What Tinker AI must do, and how Claude Code uses it |
| `projects/*/REQUIREMENTS.md` | Requirements for each invention |
| `projects/*/TINKER_BRIEF.md` | The starting brief given to Tinker AI |
| `projects/*/project.json` | The same facts as data for the website |
| `schemas/` | Validation rules for project and proof data |

See `LICENSING.md`, `CONTRIBUTING.md` and `SAFETY.md` before publishing.
