"""Test and build a project's firmware. Needs no account or AI. The first build downloads the board tools (about 2 GB).

make firmware PROJECT=02-orbit           run the logic tests, then build for every board
make firmware PROJECT=02-orbit TESTS=1   only the logic tests, which need nothing but a C++ compiler
make firmware PROJECT=02-orbit UPLOAD=1  build, then load it onto the board on your USB port

To change a setting, copy firmware/config.example.h to the name its first lines give, and edit the copy. Git ignores it.
Nobody has run this firmware on a real board until a proof record says so. Check board.h against your own board first.
"""
from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from tools.repo import ROOT, project_dirs

PLATFORMIO = ["uvx", "--python", "3.12", "--from", "platformio==6.1.18", "--with", "pip", "pio"]


def logic_tests(firmware: Path) -> tuple[bool, str]:
    """Compile the hardware-free code for this computer and run its tests. Each prints PASS and the requirement it shows."""
    compiler = next((c for c in ("c++", "clang++", "g++") if shutil.which(c)), None)
    if compiler is None:
        return False, "Install a C++ compiler first: Xcode command line tools on a Mac, build-essential on Linux."
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "logic"
        built = subprocess.run([compiler, "-std=c++17", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", f"-I{firmware / 'src'}", f"-I{firmware}",  # noqa: S603
                                str(firmware / "test" / "test_logic.cpp"), "-o", str(out)], capture_output=True, text=True, check=False)
        if built.returncode:
            return False, built.stderr
        ran = subprocess.run([str(out)], capture_output=True, text=True, timeout=60, check=False)  # noqa: S603
        passed = re.search(r"(?m)^PASS ", ran.stdout) is not None and re.search(r"(?m)^FAIL", ran.stdout) is None
        return ran.returncode == 0 and passed, (ran.stdout + ran.stderr).strip()


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(prog="make firmware")
    ap.add_argument("project")
    ap.add_argument("--tests", action="store_true")
    ap.add_argument("--upload", action="store_true")
    a = ap.parse_args(argv)
    have = [p.name for p in project_dirs() if (p / "firmware" / "platformio.ini").is_file()]
    if a.project not in have:
        print(f"make firmware needs PROJECT= one of: {', '.join(have) or 'none has firmware yet'}", file=sys.stderr)
        return 2
    firmware = ROOT / "projects" / a.project / "firmware"
    ok, said = logic_tests(firmware)
    print(said)
    if not ok:
        print("The logic tests failed, so nothing was built.", file=sys.stderr)
        return 1
    if a.tests:
        return 0
    if shutil.which("uvx") is None:
        print("Install uv first: https://docs.astral.sh/uv/", file=sys.stderr)
        return 1
    return subprocess.run([*PLATFORMIO, "run", "-d", str(firmware), *(["-t", "upload"] if a.upload else [])], check=False).returncode  # noqa: S603


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
