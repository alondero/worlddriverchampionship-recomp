#!/usr/bin/env python3
"""Apply a dependency patch series to a pinned submodule deterministically.

The build scripts have to survive repeated runs. Git's reverse-applicability
probe cannot recognise a patch that is already applied when a later patch of the
same series rewrote the hunk context it matched: patch 0016 replaces the
clipping call that patch 0014 added, so `git apply --reverse --check` fails for
0014 even though its changes are present. That probe reported a conflict and
stopped the build.

This tool therefore owns the paths a series writes. Before applying a series it
restores those paths to the submodule's pinned index state, removes the files
the series creates, and then applies every patch in order. The resulting tree is
always exactly the pinned commit plus the series, so a second run reproduces the
first. Local edits to paths the series does not touch are preserved.

`--platform` applies every series that patches/series.txt lists for one
platform; the build scripts use only that form. `--submodule` with repeated
`--patch` applies one explicit series and exists for diagnosis and tests.
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = Path("patches") / "series.txt"
PLATFORMS = ("windows", "linux")

DIFF_HEADER_RE = re.compile(r"^diff --git (?P<rest>.+)$")
QUOTED_PATH_RE = re.compile(r'"((?:[^"\\]|\\.)*)"')
ESCAPE_RE = re.compile(r"\\([0-7]{3}|.)")


def unescape_git_path(text: str) -> str:
    """Decode the C-style escapes git uses for quoted paths."""
    def replace(match: re.Match[str]) -> str:
        sequence = match.group(1)
        if len(sequence) == 3 and sequence.isdigit():
            return chr(int(sequence, 8))
        return {"n": "\n", "t": "\t", "r": "\r", '"': '"', "\\": "\\"}.get(sequence, sequence)
    return ESCAPE_RE.sub(replace, text)


def strip_path_prefix(path: str) -> str:
    """Return the repository-relative path of a diff path token."""
    path = path.strip()
    if len(path) >= 2 and path.startswith('"') and path.endswith('"'):
        path = unescape_git_path(path[1:-1])
    for prefix in ("a/", "b/"):
        if path.startswith(prefix):
            return path[len(prefix):]
    return path


def diff_header_paths(line: str) -> tuple[str, str] | None:
    """Return the (old, new) paths of a `diff --git` header.

    Git quotes a path that contains spaces or other unusual characters, so the
    header is split on the quoted form first and only then on whitespace.
    """
    match = DIFF_HEADER_RE.match(line)
    if not match:
        return None
    rest = match.group("rest")
    if rest.startswith('"'):
        quoted = QUOTED_PATH_RE.findall(rest)
        if len(quoted) == 2:
            return strip_path_prefix(f'"{quoted[0]}"'), strip_path_prefix(f'"{quoted[1]}"')
        return None
    parts = rest.split(" ", 1)
    if len(parts) != 2:
        return None
    return strip_path_prefix(parts[0]), strip_path_prefix(parts[1])


def parse_series(patch_paths: list[Path]) -> tuple[list[str], list[str]]:
    """Return the paths a series writes and the files it creates.

    Both lists are relative to the submodule root and keep series order. The
    target path comes from the `---`/`+++` headers, which stay correct for
    renames and for paths that contain spaces.
    """
    owned: list[str] = []
    created: list[str] = []
    for patch in patch_paths:
        old_path: str | None = None
        new_path: str | None = None
        for line in patch.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith("diff --git "):
                old_path = None
                new_path = None
                continue
            if line.startswith("--- "):
                old_path = strip_path_prefix(line[4:])
            elif line.startswith("+++ "):
                new_path = strip_path_prefix(line[4:])
                target = new_path if new_path != "/dev/null" else old_path
                if not target or target == "/dev/null":
                    continue
                if target not in owned:
                    owned.append(target)
                if old_path == "/dev/null" and target not in created:
                    created.append(target)
    return owned, created


class SeriesError(ValueError):
    """patches/series.txt is malformed or disagrees with patches/."""


@dataclass(frozen=True)
class Entry:
    directory: str
    patch: Path
    platforms: tuple[str, ...]


def load_manifest(root: Path = ROOT) -> list[Entry]:
    """Parse series.txt and check that it lists every patch file exactly once."""
    manifest = root / MANIFEST
    entries: list[Entry] = []
    directories: set[str] = set()
    directory: str | None = None
    for number, raw in enumerate(manifest.read_text(encoding="utf-8").splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        where = f"{manifest.name}:{number}"
        if line.startswith("["):
            if not line.endswith("]"):
                raise SeriesError(f"{where}: malformed directory header {line!r}")
            directory = line[1:-1].strip()
            if directory in directories:
                raise SeriesError(f"{where}: [{directory}] already has a series")
            directories.add(directory)
            continue
        if directory is None:
            raise SeriesError(f"{where}: patch listed before any [directory]")
        name, *platforms = line.split()
        unknown = sorted(set(platforms) - set(PLATFORMS))
        if unknown:
            raise SeriesError(f"{where}: unknown platform {', '.join(unknown)}")
        entries.append(Entry(directory, root / "patches" / name, tuple(platforms or PLATFORMS)))

    listed = [entry.patch.name for entry in entries]
    duplicates = sorted({name for name in listed if listed.count(name) > 1})
    on_disk = {path.name for path in (root / "patches").glob("*.patch")}
    unlisted = sorted(on_disk - set(listed))
    missing = sorted(set(listed) - on_disk)
    if duplicates or unlisted or missing:
        raise SeriesError(f"{manifest.name} does not match patches/: duplicates={duplicates}, "
                          f"unlisted={unlisted}, missing={missing}")
    return entries


def series_for(platform: str, root: Path = ROOT) -> dict[str, list[Path]]:
    """Return {directory: patch paths in order} for one platform."""
    if platform not in PLATFORMS:
        raise SeriesError(f"unknown platform {platform}")
    series: dict[str, list[Path]] = {}
    for entry in load_manifest(root):
        if platform in entry.platforms:
            series.setdefault(entry.directory, []).append(entry.patch)
    return series


def run_git(submodule: Path, *args: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        ["git", "-C", str(submodule), *args], capture_output=True, text=True
    )


def restore(submodule: Path, owned: list[str], created: list[str]) -> tuple[list[str], list[str]]:
    """Restore the paths a series owns to the submodule's pinned state."""
    listed = run_git(submodule, "ls-files", "-z")
    if listed.returncode != 0:
        raise RuntimeError(f"cannot list {submodule}: {listed.stderr.strip()}")
    tracked = {entry for entry in listed.stdout.split("\0") if entry}

    # Every path a series writes is restored to the pinned index state, whether
    # the series modifies it or creates it. A created path that the pinned tree
    # already tracks keeps its tracked copy, so the submodule stays free of
    # deletions.
    reset = [path for path in owned if path in tracked]
    removed = [path for path in created if path not in tracked and (submodule / path).exists()]
    if reset:
        result = run_git(submodule, "checkout", "--", *reset)
        if result.returncode != 0:
            raise RuntimeError(f"cannot restore {submodule}: {result.stderr.strip()}")
    for path in removed:
        target = submodule / path
        if target.is_file():
            target.unlink()
        elif target.is_dir():
            raise RuntimeError(f"patch created a directory: {path}")
    return reset, removed


def apply_series(submodule: Path, patch_paths: list[Path]) -> None:
    for patch in patch_paths:
        result = run_git(submodule, "apply", "--ignore-whitespace", str(patch))
        if result.returncode != 0:
            detail = result.stderr.strip() or result.stdout.strip()
            raise RuntimeError(f"patch does not apply: {patch}\n{detail}")


def run_series(submodule: Path, patch_paths: list[Path]) -> int:
    """Apply one ordered series to one submodule; return a process exit code."""
    # Git resolves a patch path against the submodule directory, so the series
    # is resolved once here instead of in every caller.
    patch_paths = [patch.resolve() for patch in patch_paths]
    probe = run_git(submodule, "rev-parse", "--git-dir")
    if probe.returncode != 0:
        print(f"ERROR: not a git repository: {submodule}", file=sys.stderr)
        return 2
    missing = [patch for patch in patch_paths if not patch.is_file()]
    if missing:
        for patch in missing:
            print(f"ERROR: missing patch file: {patch}", file=sys.stderr)
        return 2

    owned, created = parse_series(patch_paths)
    try:
        reset, removed = restore(submodule, owned, created)
        apply_series(submodule, patch_paths)
    except RuntimeError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1

    for path in reset:
        print(f"restored {submodule}/{path}")
    for path in removed:
        print(f"removed {submodule}/{path}")
    for patch in patch_paths:
        print(f"applied {patch}")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Apply dependency patch series.")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--platform", choices=PLATFORMS,
                      help="apply every series patches/series.txt lists for this platform")
    mode.add_argument("--submodule", type=Path,
                      help="apply one explicit series to this submodule worktree")
    parser.add_argument("--patch", action="append", type=Path,
                        help="patch file for --submodule, repeated in application order")
    parser.add_argument("--root", type=Path, default=ROOT,
                        help="checkout whose patches/series.txt and submodules are used")
    args = parser.parse_args(argv)

    if args.submodule is not None:
        if not args.patch:
            parser.error("--submodule needs at least one --patch")
        return run_series(args.submodule, args.patch)
    if args.patch:
        parser.error("--patch is only used with --submodule")

    root: Path = args.root.resolve()
    try:
        series = series_for(args.platform, root)
    except (SeriesError, OSError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 2
    for directory, patches in series.items():
        status = run_series(root / directory, patches)
        if status != 0:
            return status
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
