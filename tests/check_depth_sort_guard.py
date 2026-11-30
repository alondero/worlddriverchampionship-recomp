"""Require deliberate rejection of malformed depth-sort scene addresses."""
import subprocess
import sys

for address in ("00000000", "a0000400", "807ffff4", "80200001"):
    result = subprocess.run([*sys.argv[1:], "--invalid-scene", address],
                            capture_output=True, text=True, timeout=5)
    if result.returncode != 73 or f"invalid native guest range: {address} + 64" not in result.stderr:
        raise SystemExit(f"Scene {address} was not rejected by the range check: {result}")
