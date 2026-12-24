"""Translate the ROM for the tests that run original bodies around a port change.

RecompiledFuncs has no body for a function with recovered source. This keeps one
for every source that tests/oracle/oracle.cpp verifies: such a source does what the
ROM does, so the ROM's body can stand in for it. Sources that change behavior for the
port stay out, and a test links those itself. Nothing here reaches the player.
"""
import sys
import tomllib
from pathlib import Path

from extract_recovered_reference import translate
from native_entries import verified


def main():
    root, recompiler, destination = (Path(arg).resolve() for arg in sys.argv[1:])
    analysis = tomllib.loads((root / "rom-analysis.toml").read_text(encoding="utf-8"))["rom"]
    entries = verified(root)
    missing = entries - translate(root, recompiler, analysis, destination, entries, {}).keys()
    if missing:
        raise SystemExit(f"No translated body for {sorted(missing)}")
    (destination / "complete").touch()


if __name__ == "__main__":
    main()
