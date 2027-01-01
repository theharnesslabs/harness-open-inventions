"""Commands promised in CLAUDE.md that a later milestone builds. They fail on purpose: a pass would be a false one."""
from __future__ import annotations

import sys

from tools.repo import project_dirs

BUILT_IN = {"tinker": "Milestone 2", "cad": "Milestone 3", "firmware": "Milestone 6", "site": "Milestone 4"}


def main(argv: list[str]) -> int:
    command, project = argv[0], argv[1] if len(argv) > 1 else None
    known = [p.name for p in project_dirs()]
    if project is not None and project not in known:
        print(f"make {command} needs PROJECT= one of: {', '.join(known)}", file=sys.stderr)
        return 2
    print(f"make {command} isn't built yet. It arrives in {BUILT_IN[command]} (docs/05-build-plan.md). Nothing was made.",
          file=sys.stderr)
    return 2


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
