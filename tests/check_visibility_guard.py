"""Require the section walk to refuse a broken link before it reads through it."""
import subprocess
import sys

for case in ("ahead-null", "ahead-odd", "ahead-outside", "behind-null", "behind-odd", "behind-outside"):
    result = subprocess.run([*sys.argv[1:], case], capture_output=True, text=True, timeout=10)
    if result.returncode != 73 or "invalid native guest range" not in result.stderr:
        raise SystemExit(f"Broken link {case} was not refused: {result}")
