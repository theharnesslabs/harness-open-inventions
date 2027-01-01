"""make firmware says what failed, and never counts a silent test program as a pass."""
from __future__ import annotations

from pathlib import Path

import pytest

from tools import firmware


@pytest.mark.parametrize(("body", "ok"), [
    ('std::puts("PASS X-F1 it works");', True),
    ('std::puts("PASS X-F1 it works"); std::puts("FAIL X-F2 it does not");', False),
    ("", False),
    ("return 1;", False),
])
def test_logic_tests(tmp_path: Path, body: str, ok: bool) -> None:
    (tmp_path / "src").mkdir()
    (tmp_path / "test").mkdir()
    (tmp_path / "test" / "test_logic.cpp").write_text(f"#include <cstdio>\nint main() {{ {body} return 0; }}\n")
    assert firmware.logic_tests(tmp_path)[0] is ok


def test_a_project_without_firmware_is_refused(capsys: pytest.CaptureFixture[str]) -> None:
    assert firmware.main(["10-refit"]) == 2
    assert "needs PROJECT=" in capsys.readouterr().err
