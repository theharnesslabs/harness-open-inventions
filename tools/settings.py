"""Copy each design's settings into project.json, so the website and the CAD can't disagree: `make settings`."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

from tools.cad import load
from tools.repo import project_dirs, read_json


def entry(name: str, spec: dict[str, Any], rule: str) -> dict[str, Any]:
    value, out = spec["value"], {"name": name, "default_or_rule": rule}
    if isinstance(value, bool):
        out["type"] = "boolean"
    elif isinstance(value, str):
        out["type"] = "choice" if spec.get("choices") else "text"
        if spec.get("choices"):
            out["choices"] = spec["choices"]
    else:
        out |= {"type": "number", "unit": spec.get("unit", ""), "minimum": spec["min"], "maximum": spec["max"]}
    return out | {"critical": spec["description"].startswith("UNCONFIRMED"), "help": spec["description"]}


def settings(project: Path) -> list[dict[str, Any]]:
    """Every setting of every program. A name used by several parts gets its part in front, as the brief writes it."""
    programs = {f.stem: load(f)["PARAMS"] for f in sorted((project / "cad").glob("*.py"))}
    out = []
    for stem, params in programs.items():
        for name, spec in params.items():
            value = spec["value"]
            shown = str(value).lower() if isinstance(value, bool) else f"{value:g}" if isinstance(value, float) else str(value)
            out.append(entry(f"{stem}: {name}" if len(programs) > 1 else name, spec, shown))
    return out


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--check", action="store_true", help="change nothing, and fail if something is out of date")
    a = ap.parse_args(argv)
    stale = []
    for project in project_dirs():
        if not list((project / "cad").glob("*.py")):
            continue
        path = project / "project.json"
        data = read_json(path)
        new = settings(project)
        if data["parameters"] != new:
            stale.append(project.name)
            if not a.check:
                path.write_text(json.dumps(data | {"parameters": new}, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"{'Out of date' if a.check else 'Updated'}: {', '.join(stale)}." if stale else "Every project matches its CAD.")
    return 1 if a.check and stale else 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
