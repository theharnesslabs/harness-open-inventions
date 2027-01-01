"""Build a project's printed parts from its CAD programs. Needs no account, AI or internet.

make cad PROJECT=10-refit                              every part at its default settings
make cad PROJECT=10-refit SET="gap_mm=18 style=ridged" your own settings
make cad PROJECT=10-refit SET="drawer_clip.width_mm=14" a setting for one part only
make cad PROJECT=10-refit ONLY=drawer_clip             build one part
make cad PROJECT=10-refit LIST=1                       what you can change

The files land in build/<project>/: one STL, STEP and 3MF for each part, and settings.json with what they were built from.
The programs are code from this repository, and they run with your permissions. Read one before you build a stranger's remix.
"""
from __future__ import annotations

import argparse
import contextlib
import io
import json
import runpy
import sys
from collections.abc import Callable
from pathlib import Path
from typing import Any

from tools.repo import ROOT, project_dirs, sha256

Values = dict[str, Any]


class BadSetting(ValueError):
    """Says what to change."""


def load(path: Path) -> dict[str, Any]:
    return runpy.run_path(str(path), run_name="part")


def quiet(make: Callable[[Values], dict[str, Any]], values: Values) -> dict[str, Any]:
    """Tinker's programs print measurements while it designs. They'd only confuse someone who wants a part."""
    with contextlib.redirect_stdout(io.StringIO()):
        return make(values)


def choose(params: dict[str, Any], given: dict[str, str]) -> Values:
    """Defaults, with the settings someone typed checked against each range or list of choices."""
    out: Values = {k: s["value"] for k, s in params.items()}
    for name, text in given.items():
        if name not in params:
            continue
        spec = params[name]
        if isinstance(spec["value"], bool):
            if text.lower() not in ("true", "false"):
                raise BadSetting(f"{name} is true or false, not {text}.")
            out[name] = text.lower() == "true"
        elif isinstance(spec["value"], str):
            if spec.get("choices") and text not in spec["choices"]:
                raise BadSetting(f"{name} is one of {', '.join(spec['choices'])}, not {text}.")
            if len(text) > 24:
                raise BadSetting(f"{name} can have at most 24 characters.")
            out[name] = text
        else:
            try:
                number = float(text)
            except ValueError:
                raise BadSetting(f"{name} is a number, not {text}.") from None
            if not spec["min"] <= number <= spec["max"]:
                raise BadSetting(f"{name} goes from {spec['min']:g} to {spec['max']:g} {spec['unit']}, so {number:g} won't work.")
            out[name] = round(number) if spec.get("integer") else number
    return out


def build(path: Path, given: dict[str, str], out: Path) -> dict[str, Any]:
    """Build one program's parts and save them. Returns what was made."""
    import cadquery as cq

    program = load(path)
    values = choose(program["PARAMS"], given)
    parts = {name: cq.Workplane(obj=shape) if isinstance(shape, cq.Shape) else shape for name, shape in quiet(program["parts"], dict(values)).items()}
    made: dict[str, Any] = {}
    out.mkdir(parents=True, exist_ok=True)
    for name, part in parts.items():
        solids = part.solids().vals()
        if len(solids) != 1 or not solids[0].isValid():
            raise BadSetting(f"{name} doesn't come out as one solid piece with these settings. Try values closer to the defaults.")
        for kind in ("stl", "step", "3mf"):
            cq.exporters.export(part, str(out / f"{name}.{kind}"), tolerance=0.05, angularTolerance=0.2)
        box = solids[0].BoundingBox()
        made[name] = {"size_mm": [round(box.xlen, 2), round(box.ylen, 2), round(box.zlen, 2)], "volume_mm3": round(solids[0].Volume(), 1)}
    return {"program": path.name, "program_sha256": sha256(path), "settings": values, "parts": made}


def mine(given: dict[str, str], program: str) -> dict[str, str]:
    """The settings for one program: `width_mm` goes to every part that has it, `drawer_clip.width_mm` to one, and wins."""
    shared = {k: v for k, v in given.items() if "." not in k}
    return shared | {k.split(".", 1)[1]: v for k, v in given.items() if k.startswith(f"{program}.")}


def describe(path: Path) -> None:
    print(f"\n{path.stem}")
    for name, s in load(path)["PARAMS"].items():
        allowed = "text"
        if isinstance(s["value"], bool):
            allowed = "true | false"
        elif s.get("choices"):
            allowed = " | ".join(s["choices"])
        elif "min" in s:
            allowed = f"{s['min']:g} to {s['max']:g} {s.get('unit', '')}"
        print(f"  {name} = {s['value']}   ({allowed.strip()})\n      {s['description']}")


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("project")
    ap.add_argument("--set", nargs="*", default=[], metavar="NAME=VALUE")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--only", nargs="*", default=[], metavar="PROGRAM")
    a = ap.parse_args(argv)
    known = {p.name: p for p in project_dirs()}
    if a.project not in known:
        print(f"make cad needs PROJECT= one of: {', '.join(known)}", file=sys.stderr)
        return 2
    programs = sorted((known[a.project] / "cad").glob("*.py"))
    if not programs:
        print(f"{a.project} has no CAD yet. Nothing was made.", file=sys.stderr)
        return 2
    try:
        given = dict(x.split("=", 1) for x in a.set)
    except ValueError:
        print('Write settings as SET="name=value name=value".', file=sys.stderr)
        return 2
    if a.list:
        for path in programs:
            describe(path)
        return 0
    missing = set(a.only) - {path.stem for path in programs}
    if missing:
        print(f"{a.project} has no {', '.join(sorted(missing))}. It has {', '.join(path.stem for path in programs)}.", file=sys.stderr)
        return 2
    programs = [path for path in programs if not a.only or path.stem in a.only]
    unknown = set(given) - {name for path in programs for k in load(path)["PARAMS"] for name in (k, f"{path.stem}.{k}")}
    if unknown:
        print(f"{a.project} has no setting called {', '.join(sorted(unknown))}. LIST=1 shows what you can change.", file=sys.stderr)
        return 2
    out = ROOT / "build" / a.project
    try:
        made = [build(path, mine(given, path.stem), out) for path in programs]
    except BadSetting as e:
        print(e, file=sys.stderr)
        return 1
    (out / "settings.json").write_text(json.dumps(made, indent=2) + "\n", encoding="utf-8")
    for m in made:
        for name, part in m["parts"].items():
            print(f"{name}: {' x '.join(f'{v:g}' for v in part['size_mm'])} mm")
    print(f"Saved in {out.relative_to(ROOT)}. Measure your hardware before you print: these sizes aren't physically tested.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
