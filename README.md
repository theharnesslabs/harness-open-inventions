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

## Make one yours

You need [uv](https://docs.astral.sh/uv/). It installs everything else.

```sh
make setup
make cad PROJECT=10-refit LIST=1              # what you can change
make cad PROJECT=10-refit SET="gap_mm=18"     # files to print, in build/10-refit
make firmware PROJECT=02-orbit                # test and build a project's firmware
```

[Recreate it, change it, share it](docs/09-recreate-and-remix.md) explains each step. You can also change settings on the [project pages](https://harnesslabs.io/projects.html) and copy the command from there.

## What's in each project

| File | What it holds |
| --- | --- |
| `REQUIREMENTS.md` | What it must do, its parts, and how to test it |
| `CONCEPTS.md` | Three ideas from Tinker AI, and which one was chosen |
| `FACTS.json` | Board sizes and pins, each with the page and the words they came from |
| `UNKNOWNS.md` | What nobody has measured or confirmed yet |
| `cad/` | The parts, as programs you can change |
| `firmware/` | The program for the board, with tests |
| `guide/` | The press release, recommended colors, wiring plan, drawings and build steps |
| `runs/` | A record of every Tinker AI run, failures included: cost, checks, and who decided what |

## Who made what

Tinker AI made the designs and firmware. The files marked `claude-code` in `runs/` came from Claude Code, which also wrote the tools and ran the checks. A person chose the direction. Tinker AI's own engine isn't in this repository.

## Help

Print a part and tell us how it went, even if it didn't fit. Someone with a printer can settle questions no computer check can. [CONTRIBUTING.md](CONTRIBUTING.md) says how, and [the proof standard](docs/04-proof-standard.md) says how a project earns Printed, Assembled or Verified.

Read [SAFETY.md](SAFETY.md) before you build. Code is Apache-2.0, hardware designs are CERN-OHL-P-2.0, and guides and images are CC BY 4.0: see [LICENSING.md](LICENSING.md).
