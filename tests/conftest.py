"""A copy of the real data that a test can break."""
from __future__ import annotations

import json
import shutil
from collections.abc import Callable
from pathlib import Path
from typing import Any

import pytest

from tools.repo import ROOT, read_json
from tools.unknowns import main as refresh
from tools.validate import Checker

Change = Callable[[dict[str, Any]], object]


class Copy:
    def __init__(self, root: Path) -> None:
        self.root, self.refit = root, root / "projects" / "10-refit"

    def edit(self, change: Change, project: str = "10-refit") -> None:
        path = self.root / "projects" / project / "project.json"
        data = read_json(path)
        change(data)
        path.write_text(json.dumps(data), "utf-8")

    def record(self, kind: str, where: str, **changes: Any) -> Path:
        data = read_json(ROOT / "templates" / f"{kind}.example.json") | {"is_example": False} | changes
        path = self.refit / where
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(data), "utf-8")
        return path

    def proof(self, name: str = "a", *, evidence: tuple[str, ...] = ("photo.jpg",), **changes: Any) -> Path:
        path = self.record("proof", f"proof/{name}/record.json", evidence=list(evidence), **changes)
        for e in evidence:
            (path.parent / e).write_bytes(b"test data")
        return path

    def set_status(self, status: str) -> None:
        self.edit(lambda d: d.update(status=status))
        req = self.refit / "REQUIREMENTS.md"
        req.write_text(req.read_text("utf-8").replace("**Status:** Concept", f"**Status:** {status.title()}"), "utf-8")

    def problems(self, *, refreshed: bool = True) -> list[str]:
        if refreshed:
            refresh(self.root)
        return Checker(self.root).run()


@pytest.fixture()
def repo(tmp_path: Path) -> Copy:
    for name in ("projects", "schemas", "templates"):
        shutil.copytree(ROOT / name, tmp_path / name)
    shutil.copy(ROOT / "README.md", tmp_path)
    return Copy(tmp_path)
