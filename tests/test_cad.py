"""Anyone can rebuild and customize the parts, and a wrong setting is explained."""
from __future__ import annotations

import json
from pathlib import Path

import pytest

from tools import cad
from tools.repo import project_dirs

PROGRAM = '''import cadquery as cq
PARAMS = {"gap_mm": {"value": 20, "min": 10, "max": 40, "unit": "mm", "description": "Opening"},
          "style": {"value": "plain", "choices": ["plain", "ridged"], "unit": "", "description": "Surface"}}
def parts(p):
    return {"clip": cq.Workplane("XY").box(p["gap_mm"] + 10, 30, 4, centered=(True, True, False))}
'''


@pytest.mark.req("CAD-3")
def test_settings_change_the_files_that_are_saved(tmp_path: Path) -> None:
    (tmp_path / "clip.py").write_text(PROGRAM)
    made = cad.build(tmp_path / "clip.py", {"gap_mm": "30"}, tmp_path / "out")
    assert made["parts"]["clip"]["size_mm"] == [40, 30, 4] and made["settings"] == {"gap_mm": 30, "style": "plain"}
    assert sorted(f.name for f in (tmp_path / "out").iterdir()) == ["clip.3mf", "clip.step", "clip.stl"]
    assert all(f.stat().st_size > 500 for f in (tmp_path / "out").iterdir())


@pytest.mark.parametrize("name,text,says", [("gap_mm", "90", "from 10 to 40 mm"), ("gap_mm", "wide", "is a number"), ("style", "wavy", "plain, ridged")])
def test_a_wrong_setting_says_what_works(name: str, text: str, says: str) -> None:
    params = {"gap_mm": {"value": 20, "min": 10, "max": 40, "unit": "mm"}, "style": {"value": "plain", "choices": ["plain", "ridged"], "unit": ""}}
    with pytest.raises(cad.BadSetting, match=says):
        cad.choose(params, {name: text})


PROGRAMS = [f for p in project_dirs() for f in sorted((p / "cad").glob("*.py"))]


@pytest.mark.parametrize("path", PROGRAMS, ids=lambda p: f"{p.parents[1].name}/{p.stem}")
@pytest.mark.req("CAD-4")
def test_every_committed_part_builds_and_matches_its_project(path: Path, tmp_path: Path) -> None:
    made = cad.build(path, {}, tmp_path)
    listed = [x.split(" (")[0] for x in json.loads((path.parents[1] / "project.json").read_text(encoding="utf-8"))["printed_parts"]]
    assert set(made["parts"]) <= set(listed)
    assert all(max(part["size_mm"]) <= 250 for part in made["parts"].values())


def test_a_setting_can_be_for_one_part_or_for_all() -> None:
    given = {"width_mm": "20", "cover.width_mm": "40"}
    assert cad.mine(given, "clip") == {"width_mm": "20"} and cad.mine(given, "cover") == {"width_mm": "40"}
