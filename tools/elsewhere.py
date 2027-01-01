"""Two commands in CLAUDE.md run outside this repository. They say where, and fail: a pass would be a false one."""
from __future__ import annotations

import sys

WHERE = {
    "tinker": "Tinker AI designed these projects, but its engine isn't part of this repository. Every run is recorded in projects/*/runs. "
              "To change a design, use make cad with your own settings, edit the CAD program, or ask Tinker at https://harnesslabs.io.",
    "site": "The website is built in another repository. The project pages are at https://harnesslabs.io/projects.html.",
}


def main(argv: list[str]) -> int:
    print(f"{WHERE[argv[0]]} Nothing was made.", file=sys.stderr)
    return 2


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
