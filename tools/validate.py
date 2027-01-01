"""Checks every project, run and proof record: the schemas, and the rules a schema can't express.

It reads files and runs nothing it finds in them (WEB-30). It can check that evidence is present and consistent. Whether a
photo really shows what it claims is a maintainer's job (PRF-5).
"""
from __future__ import annotations

import re
import subprocess
from datetime import date
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator, FormatChecker

from tools.repo import ROOT, project_dirs, read_json, sha256
from tools.unknowns import page

STATUSES = ["concept", "printed", "assembled", "verified"]
PHOTO, VIDEO = {".jpg", ".jpeg", ".png", ".webp", ".heic"}, {".mp4", ".mov", ".webm"}
DESIGN_FOLDERS = ("cad", "firmware", "guide")
GENERATED = {".stl", ".3mf", ".step", ".stp"}
SECRETS = re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----|\b(?:sk-[A-Za-z0-9_-]{20,}|gh[pousr]_[A-Za-z0-9]{30,}|AKIA[0-9A-Z]{16}|AIza[\w-]{35})\b")
TEXT = {".py", ".json", ".md", ".toml", ".yml", ".yaml", ".txt", ".h", ".c", ".cpp", ".ino", ".ini", ".ts", ".js", ".html", ".css", ".astro", ".csv", ""}


def schema_errors(data: Any, schema: dict[str, Any]) -> list[str]:
    found = Draft202012Validator(schema, format_checker=FormatChecker()).iter_errors(data)
    return [f"{'/'.join(map(str, e.absolute_path)) or 'top level'}: {e.message[:200]}" for e in sorted(found, key=lambda e: e.json_path)]


def inside(folder: Path, name: str) -> Path | None:
    """The file `name` refers to, only if it is really there and doesn't point outside the folder."""
    path = (folder / name).resolve()
    return path if path.is_relative_to(folder.resolve()) and path.is_file() else None


def local(f: Path) -> bool:
    """Build output and a maker's own settings. Git ignores them too, so they're never shared."""
    return f.name == ".gitkeep" or bool({"__pycache__", ".pio"} & set(f.parts)) or f.name.endswith("config.h")


class Checker:
    def __init__(self, root: Path = ROOT) -> None:
        self.root, self.problems = root, list[str]()
        self.schema = {n: read_json(root / "schemas" / f"{n}.schema.json") for n in ("project", "proof", "run")}

    def say(self, path: Path, text: str) -> None:
        self.problems.append(f"{path.relative_to(self.root)}: {text}")

    def load(self, path: Path, kind: str) -> dict[str, Any] | None:
        try:
            data = read_json(path)
        except (OSError, ValueError) as e:
            self.say(path, f"can't be read: {e}")
            return None
        errors = schema_errors(data, self.schema[kind])
        for text in errors:
            self.say(path, text)
        return None if errors else data

    # ------------------------------------------------------------------------------------------------ one project
    def project(self, folder: Path) -> dict[str, Any] | None:
        path = folder / "project.json"
        for name in ("REQUIREMENTS.md", "TINKER_BRIEF.md", "UNKNOWNS.md"):
            if not (folder / name).is_file():
                self.say(folder, f"{name} is missing")
        p = self.load(path, "project")
        if p is None:
            return None
        if p["id"] != folder.name:
            self.say(path, f"id {p['id']} doesn't match its folder")
        for what, ids in (("requirement", [r["id"] for r in p["requirements"]]), ("physical test", [t["id"] for t in p["physical_tests"]]),
                          ("parameter", [x["name"] for x in p["parameters"]]), ("printed part", p["printed_parts"])):
            for twice in sorted({i for i in ids if ids.count(i) > 1}):
                self.say(path, f"{what} {twice} is listed twice")
        for part in p["parts"]:
            if part["estimate_low_usd"] > part["estimate_high_usd"]:
                self.say(path, f"{part['name']}: the low estimate is above the high one")
            if ("source" in part) != ("checked" in part):
                self.say(path, f"{part['name']}: a source and the date it was checked go together")
            if date.fromisoformat(part.get("checked", "2000-01-01")) > date.today():
                self.say(path, f"{part['name']}: checked on a date in the future")
        for x in p["parameters"]:
            if x.get("minimum", 0) > x.get("maximum", float("inf")):
                self.say(path, f"{x['name']}: the minimum is above the maximum")
        self.same_facts(folder, p)
        proofs = self.proofs(folder, p)
        self.results(path, p, proofs)
        self.status(path, p, [d for _, d in proofs])
        self.runs(folder, p)
        return p

    def same_facts(self, folder: Path, p: dict[str, Any]) -> None:
        """REQUIREMENTS.md repeats facts for readers. project.json is the source of truth, so they may not drift apart."""
        path = folder / "REQUIREMENTS.md"
        text = path.read_text("utf-8").replace("`", "") if path.is_file() else ""
        wanted = [f"**{r['id']}:** {r['text']}" for r in p["requirements"]]
        wanted += [f"| {t['id']} | {t['name']} | {t['pass_mark']} |" for t in p["physical_tests"]]
        wanted += [f"| {s['name']} | {s['target']} |" for s in p["specification"]]
        wanted += [f"- {s}" for s in p["safety"]] + [f"- {n}" for n in p["printed_parts"]]
        wanted += [f"**Status:** {p['status'].title()} |", f"**Level:** {p['level']} |", f"**Battery:** {p['battery']} |"]
        for w in (w.replace("`", "") for w in wanted):
            if w not in text:
                self.say(path, f"doesn't match project.json: expected “{w}”")
        unknowns = folder / "UNKNOWNS.md"
        if unknowns.is_file():
            now = unknowns.read_text("utf-8")
            try:
                fresh = page(p, now, (folder / "FACTS.json").exists()) == now
            except ValueError:
                fresh = False
            if not fresh:
                self.say(unknowns, "is out of date: run `make unknowns`")

    # ------------------------------------------------------------------------------------------------ evidence
    def proofs(self, folder: Path, p: dict[str, Any]) -> list[tuple[Path, dict[str, Any]]]:
        """Real records, by people, for this exact version. Examples and older versions never count (PRF-1, PRF-4)."""
        good = []
        for path in sorted((folder / "proof").rglob("*.json")):
            d = self.load(path, "proof")
            if d is None:
                continue
            before = len(self.problems)
            if d["project_id"] != p["id"]:
                self.say(path, f"is for {d['project_id']}")
            if date.fromisoformat(d["date"]) > date.today():
                self.say(path, "is dated in the future")
            known = {t["id"] for t in p["physical_tests"]}
            for t in d["tests"]:
                if t["id"] not in known:
                    self.say(path, f"reports {t['id']}, which isn't a test of this project")
            if not d["is_example"]:
                for e in d["evidence"]:
                    if not e.startswith("https://") and inside(path.parent, e) is None:
                        self.say(path, f"evidence {e} isn't beside the record")
            if len(self.problems) == before and not d["is_example"] and d["project_version"] == p["version"]:
                good.append((path, d))
        return good

    def results(self, path: Path, p: dict[str, Any], proofs: list[tuple[Path, dict[str, Any]]]) -> None:
        by_path = {q.relative_to(path.parent).as_posix(): d for q, d in proofs}
        for t in p["physical_tests"]:
            if t["result"] == "not_tested":
                continue
            record = by_path.get(t.get("proof", ""))
            if record is None:
                self.say(path, f"{t['id']} says {t['result']}, but its proof isn't a valid record for this version (LC-2)")
            elif not any(r["id"] == t["id"] and r["result"] == t["result"] for r in record["tests"]):
                self.say(path, f"{t['id']} says {t['result']}, but its proof record doesn't")

    def status(self, path: Path, p: dict[str, Any], proofs: list[dict[str, Any]]) -> None:
        """docs/04-proof-standard.md. Each status also needs the ones before it."""
        def has(d: dict[str, Any], kinds: set[str]) -> bool:
            return any(Path(e).suffix.lower() in kinds for e in d["evidence"])
        printed = any(d["measurements"] and has(d, PHOTO) for d in proofs)
        assembled = any("actual_cost_usd" in d and has(d, VIDEO) for d in proofs)
        passes = {t["id"]: sum(any(r["id"] == t["id"] and r["result"] == "passed" for r in d["tests"]) for d in proofs) for t in p["physical_tests"]}
        verified = all(n >= 2 for n in passes.values()) and all(t["result"] == "passed" for t in p["physical_tests"])
        level = STATUSES.index(p["status"])
        for need, ok, what in ((1, printed, "a record with photos and planned against measured sizes"),
                               (2, assembled, "a build record with the actual cost and a video"),
                               (3, verified, "every physical test passed on two separately printed copies")):
            if level >= need and not ok:
                self.say(path, f"status is {p['status']}, but there's no proof of {STATUSES[need]}: it needs {what}")

    # ------------------------------------------------------------------------------------------------ who made what
    def runs(self, folder: Path, p: dict[str, Any]) -> None:
        """Every design file is credited in a run record, with the fingerprint it has now."""
        credited: dict[str, set[str]] = {}
        ids: set[str] = set()
        for path in sorted((folder / "runs").rglob("*.json")):
            r = self.load(path, "run")
            if r is None:
                continue
            if r["project_id"] != p["id"]:
                self.say(path, f"is for {r['project_id']}")
            if r["run_id"] in ids:
                self.say(path, f"run {r['run_id']} is recorded twice")
            ids.add(r["run_id"])
            if inside(self.root, r["brief_file"]) is None:
                self.say(path, f"brief {r['brief_file']} isn't here")
            if r["outcome"] == "accepted" and any(c["result"] == "failed" for c in r["checks"]):
                self.say(path, "is accepted with a failed check (TAI-19)")
            if r["is_example"]:
                continue
            for f in r["files"]:
                credited.setdefault(f["path"], set()).add(f["sha256"])
        for name in DESIGN_FOLDERS:
            for f in sorted((folder / name).rglob("*")):
                where = f.relative_to(self.root).as_posix()
                if f.is_file() and not local(f) and sha256(f) not in credited.get(where, set()):
                    self.say(f, "isn't credited in a run record with its current contents: record who made it")

    # ------------------------------------------------------------------------------------------------ the repository
    def readme(self, projects: list[dict[str, Any]]) -> None:
        path = self.root / "README.md"
        rows = {int(m[1]): [c.strip() for c in m[2].split("|")]
                for m in re.finditer(r"^\| (\d+) \| (.+?) \|$", path.read_text("utf-8"), re.M)}
        for p in projects:
            row = rows.get(int(p["id"][:2]))
            if row is None:
                self.say(path, f"{p['id']} isn't in the table")
                continue
            if row[:3] != [p["public_title"], p["level"], str(p["wave"])]:
                self.say(path, f"{p['id']} row doesn't match project.json")
            shown = [float(n) for n in re.findall(r"[\d.]+", row[3])]
            true = [sum(x[k] for x in p["parts"]) for k in ("estimate_low_usd", "estimate_high_usd")]
            if len(shown) != 2 or any(abs(a - b) > 0.5 for a, b in zip(shown, true, strict=True)):
                self.say(path, f"{p['id']} parts estimate is {row[3]}, but its parts add up to ${true[0]:g}-${true[1]:g}")

    def files(self, paths: list[Path]) -> None:
        for f in paths:
            if f.suffix.lower() in GENERATED:
                self.say(f, "is a generated file: it belongs in a release, not in Git")
            if f.name == ".env" or f.name.startswith("secrets."):
                self.say(f, "may hold secrets and mustn't be committed")
            if f.suffix.lower() in TEXT and SECRETS.search(f.read_text("utf-8", errors="ignore")):
                self.say(f, "looks like it holds a key")

    def run(self) -> list[str]:
        projects = [p for d in project_dirs(self.root) if (p := self.project(d))]
        for key in ("id", "slug"):
            values = [p[key] for p in projects]
            for twice in sorted({v for v in values if values.count(v) > 1}):
                self.problems.append(f"projects: {key} {twice} is used twice")
        self.readme(projects)
        for kind in ("proof", "run"):
            self.load(self.root / "templates" / f"{kind}.example.json", kind)
        return self.problems


def tracked(root: Path) -> list[Path]:
    out = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"], cwd=root, capture_output=True, text=True, check=True).stdout  # noqa: S607
    return [f for n in out.split("\0") if n and (f := root / n).is_file()]


def main() -> int:
    c = Checker()
    c.files(tracked(ROOT))
    problems = c.run()
    for p in problems:
        print(f"  {p}")
    n = len(project_dirs())
    print(f"{len(problems)} problem(s) found." if problems else f"All good: {n} projects and every run and proof record.")
    return 1 if problems else 0


if __name__ == "__main__":
    raise SystemExit(main())
