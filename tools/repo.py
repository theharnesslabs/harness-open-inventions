"""Where things are, and how to read them."""
from __future__ import annotations

import json
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]


def read_json(path: Path) -> Any:
    return json.loads(path.read_text(encoding="utf-8"))


def project_dirs(root: Path = ROOT) -> list[Path]:
    return sorted(p for p in (root / "projects").iterdir() if p.is_dir())
