"""The data checks catch what they promise to catch. Every record made here is test data in a temporary folder."""
from __future__ import annotations

from pathlib import Path
from typing import Any

import pytest

from tests.conftest import Copy
from tools.repo import sha256
from tools.validate import Checker

req = pytest.mark.req


def said(problems: list[str], words: str) -> bool:
    return any(words in p for p in problems)


@req("LC-1")
def test_all_ten_projects_are_valid(repo: Copy) -> None:
    assert repo.problems(refreshed=False) == []
    assert len(list((repo.root / "projects").iterdir())) == 10


@req("LC-1")
@pytest.mark.parametrize(("change", "words"), [
    (lambda d: d.update(status="finished"), "'finished' is not one of"),
    (lambda d: d.pop("safety"), "'safety' is a required property"),
    (lambda d: d.update(surprise=1), "surprise"),
    (lambda d: d.update(id="10-other"), "doesn't match its folder"),
    (lambda d: d["requirements"].append(d["requirements"][0]), "REFIT-F1 is listed twice"),
    (lambda d: d["parts"][0].update(estimate_low_usd=99), "low estimate is above"),
    (lambda d: d["parts"][0].update(checked="2026-01-01"), "go together"),
    (lambda d: d["parts"][0].update(source="https://example.com", checked="2999-01-01"), "in the future"),
    (lambda d: d["parts"][0].update(source="https://example.com", checked="soon"), "is not a 'date'"),
    (lambda d: d["parameters"][0].update(minimum=5, maximum=1), "minimum is above"),
    (lambda d: d["parts"].pop(), "parts add up to"),
    (lambda d: d.update(slug="orbit"), "slug orbit is used twice"),
    (lambda d: d["physical_tests"][0].update(pass_mark="1 of 10"), "doesn't match project.json"),
])
def test_bad_project_data_is_reported(repo: Copy, change: Any, words: str) -> None:
    repo.edit(change)
    assert said(repo.problems(), words)


@req("LC-1", "QA-4")
def test_broken_json_is_reported_not_a_crash(repo: Copy) -> None:
    (repo.refit / "project.json").write_text("{", "utf-8")
    assert said(Checker(repo.root).run(), "can't be read")


@req("LC-2", "QA-3")
@pytest.mark.parametrize("status", ["printed", "assembled", "verified"])
def test_no_status_without_proof(repo: Copy, status: str) -> None:
    repo.set_status(status)
    assert said(repo.problems(), "there's no proof of printed")


@req("PRF-1", "PRF-2", "PRF-4")
@pytest.mark.parametrize("bad", [
    {"is_example": True}, {"project_version": "0.0.9"}, {"tester": {"name": "Tinker", "is_human": False}}, {"measurements": []}, {"date": "2999-01-01"},
])
def test_a_record_that_doesnt_count_doesnt_raise_the_status(repo: Copy, bad: dict[str, Any]) -> None:
    repo.proof(**bad)
    repo.set_status("printed")
    assert said(repo.problems(), "there's no proof of printed")


@req("LC-2")
def test_each_status_needs_its_own_evidence(repo: Copy) -> None:
    repo.proof()
    repo.set_status("printed")
    assert repo.problems() == []
    repo.edit(lambda d: d.update(status="assembled"))
    assert said(repo.problems(), "no proof of assembled")


@req("LC-2", "PRF-3")
def test_verified_needs_every_test_passed_on_two_copies(repo: Copy) -> None:
    tests = [{"id": f"REFIT-T{i}", "result": "passed", "observed": "test data"} for i in range(1, 6)]
    full: dict[str, Any] = {"tests": tests, "actual_cost_usd": 30, "evidence": ("photo.jpg", "clip.mp4")}
    repo.proof("a", **full)
    repo.edit(lambda d: [t.update(result="passed", proof="proof/a/record.json") for t in d["physical_tests"]])
    repo.set_status("verified")
    assert said(repo.problems(), "no proof of verified")
    repo.proof("b", **full)
    assert repo.problems() == []


@req("LC-2")
def test_a_result_must_match_its_proof(repo: Copy) -> None:
    repo.proof(tests=[{"id": "REFIT-T1", "result": "failed", "observed": "test data"}])
    repo.edit(lambda d: d["physical_tests"][0].update(result="passed", proof="proof/a/record.json"))
    assert said(repo.problems(), "but its proof record doesn't")
    repo.edit(lambda d: d["physical_tests"][0].update(result="failed"))
    assert repo.problems() == []


@req("WEB-30")
def test_evidence_cant_point_outside_its_folder(repo: Copy) -> None:
    repo.record("proof", "proof/a/record.json", evidence=["../../project.json"])
    assert said(repo.problems(), "isn't beside the record")


@req("TAI-23", "PR-7")
def test_every_design_file_is_credited_with_its_current_contents(repo: Copy) -> None:
    part = repo.refit / "cad" / "fit_coupon.py"
    part.write_text("one = 1\n", "utf-8")
    assert said(repo.problems(), "isn't credited")
    repo.record("run", "runs/r1.json", run_id="r1", files=[{"path": "projects/10-refit/cad/fit_coupon.py", "sha256": sha256(part), "made_by": ["claude-code"]}])
    assert repo.problems() == []
    part.write_text("one = 2\n", "utf-8")
    assert said(repo.problems(), "isn't credited")
    part.write_text("one = 1\n", "utf-8")
    for name in (".pio/build/a.bin", "src/orbit_config.h"):  # build output and a maker's own settings stay on their computer
        f = repo.refit / "firmware" / name
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_text("x", "utf-8")
    assert repo.problems() == []


@req("TAI-19")
def test_a_failed_check_cant_be_accepted(repo: Copy) -> None:
    repo.record("run", "runs/r1.json", outcome="accepted", checks=[{"requirement_id": "TAI-13", "result": "failed", "detail": "test data"}])
    assert said(repo.problems(), "accepted with a failed check")


@req("REL-1")
def test_secrets_and_generated_files_are_caught(repo: Copy) -> None:
    names: dict[str, bytes] = {"a.stl": b"", ".env": b"", "notes.md": b"key sk-" + b"a" * 30, "fine.md": b"hello"}
    paths: list[Path] = []
    for n, data in names.items():
        paths.append(repo.root / n)
        paths[-1].write_bytes(data)
    c = Checker(repo.root)
    c.files(paths)
    assert len(c.problems) == 3 and not said(c.problems, "fine.md")
