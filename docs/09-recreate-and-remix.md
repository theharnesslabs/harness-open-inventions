# Recreate it, change it, share it

Everything here is a small program that draws a part. Change a number, run one command, and you have your own version.

**Nothing has been physically tested yet.** Measure your hardware, and print the small test piece first when a project has one.

## Recreate it

You need [uv](https://docs.astral.sh/uv/), which installs the right Python for you, and about 1 GB of free space.

```sh
make setup
make cad PROJECT=10-refit
```

The files land in `build/10-refit/`:

| File | Use it for |
| --- | --- |
| `.3mf` or `.stl` | Open in your slicer and print |
| `.step` | Edit in FreeCAD, Fusion, Onshape or another CAD program |
| `settings.json` | The exact settings these files came from, so you can make the same part again |

## Change a setting

See what you can change, with the range that works for each:

```sh
make cad PROJECT=10-refit LIST=1
```

Then set what you want:

```sh
make cad PROJECT=10-refit SET="clearance_mm=0.25"
```

When a project has several separate parts, put the part's name in front to change just that one, or build it alone:

```sh
make cad PROJECT=10-refit ONLY=drawer_clip SET="drawer_clip.width_mm=14"
```

A description that starts with `UNCONFIRMED` is a size nobody has measured yet. Measure it on your own part and set it before you print.

## Build the firmware

Projects with a screen, sensor or motor have a program for their board in `projects/<project>/firmware/`.

```sh
make firmware PROJECT=02-orbit TESTS=1    # the logic tests, in about a second
make firmware PROJECT=02-orbit            # the tests, then a build for the board
make firmware PROJECT=02-orbit UPLOAD=1   # the same, then onto the board on your USB port
```

The first build downloads about 2 GB of board tools. To change a setting, copy `config.example.h` to the name given at the top of that file, and edit the copy. Git ignores it, so a Wi-Fi password in it stays on your computer.

Before you upload, open `src/board.h`. Every pin there says which page it came from or that it's `UNCONFIRMED`. Check the unconfirmed ones against your own board.

## Change the design

The programs are in `projects/<project>/cad/`. Each has the same three pieces:

- `PARAMS`: the settings, each with a default, range, unit and description.
- `parts(p)`: every printed part, by name, turned the way it prints.
- `assembled(p)`: the same parts where they go in the finished object.

Edit one, run `make cad` again, and look at the result in your slicer or CAD program. These files are programs, so read a stranger's remix before you run it.

## Share your version

1. Say what you changed and why, and which project you started from.
2. Say which sizes you measured and which are still guesses.
3. If you built it, add photos and measurements as `docs/04-proof-standard.md` describes. That's how a project moves from Concept to Printed.
4. Keep the safety limits in the project's `REQUIREMENTS.md`.

`CONTRIBUTING.md` has the full steps.
