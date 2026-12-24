"""Require recovered physics to refuse each malformed guest value it is given."""
import subprocess
import sys

program = sys.argv[1]
count = int(subprocess.run([program, "count"], capture_output=True, text=True, timeout=10, check=True).stdout)
for case in range(count):
    result = subprocess.run([program, str(case)], capture_output=True, text=True, timeout=10)
    if result.returncode != 73 or "invalid native guest" not in result.stderr:
        raise SystemExit(f"Case {case} was not refused at the boundary: {result}")
