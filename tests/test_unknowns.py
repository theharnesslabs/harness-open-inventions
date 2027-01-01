"""UNKNOWNS.md lists what isn't known, stays current and keeps people's notes."""
from __future__ import annotations

import subprocess
import sys

import pytest

from tests.conftest import Copy
from tools.repo import ROOT, project_dirs, read_json
from tools.unknowns import missing_details, unconfirmed_parameters


@pytest.mark.req("PR-6")
def test_every_unconfirmed_size_and_unsourced_part_is_listed() -> None:
    for folder in project_dirs():
        p, text = read_json(folder / "project.json"), (folder / "UNKNOWNS.md").read_text("utf-8")
        for x in unconfirmed_parameters(p):
            assert f"`{x['name']}`" in text
        for part in p["parts"]:
            assert (part["name"] in text) == (not part.get("source"))


@pytest.mark.req("PR-6")
def test_out_of_date_is_reported_and_notes_are_kept(repo: Copy) -> None:
    path = repo.refit / "UNKNOWNS.md"
    path.write_text(path.read_text("utf-8").replace("- None yet.", "- Ask about the drawer."), "utf-8")
    repo.edit(lambda d: d["parameters"][0].update(default_or_rule="changed", critical=True))
    assert any("out of date" in p for p in repo.problems(refreshed=False))
    assert not any("out of date" in p for p in repo.problems())
    assert "Ask about the drawer." in path.read_text("utf-8")


@pytest.mark.req("WEB-12", "WEB-13")
def test_settings_say_what_they_still_need() -> None:
    assert missing_details({"name": "a", "default_or_rule": "x | y"}) == ["type", "help", "choices"]
    assert missing_details({"name": "a", "default_or_rule": "empty"}) == ["type", "help"]
    assert missing_details({"name": "a", "default_or_rule": "2", "type": "number", "help": "h", "unit": "mm", "minimum": 1, "maximum": 3}) == []


@pytest.mark.req("QA-3")
@pytest.mark.parametrize("command", ["tinker", "firmware", "site"])
def test_commands_that_arent_built_say_so_and_fail(command: str) -> None:
    r = subprocess.run([sys.executable, "-m", "tools.not_built", command], cwd=ROOT, capture_output=True, text=True, check=False)  # noqa: S603
    assert r.returncode == 2 and "isn't built yet" in r.stderr


def test_a_size_the_cad_calls_unconfirmed_stays_listed() -> None:
    x = {"name": "gap_mm", "default_or_rule": "3", "unit": "mm", "critical": True, "help": "UNCONFIRMED: measure the gap"}
    assert unconfirmed_parameters({"parameters": [x, x | {"name": "style", "critical": False}]}) == [x]
