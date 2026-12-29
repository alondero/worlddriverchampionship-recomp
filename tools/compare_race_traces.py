"""Compare the race of two traced scenario runs, step by step.

Run the same scenario twice with WDC_SCENARIO_TRACE, for example at the original frame
rate and at 144. Every step's checksums must agree: the frame rate may change what is
drawn, never what happens. The first two seconds are left out: loading decides how
many steps the first picture takes, and the camera settles by the picture. docs/runtime-verification.md has the commands.
"""
import argparse
from pathlib import Path


def read(path):
    """The checksums of each step, by the race of the run and the step in it."""
    steps, race, last = {}, 0, None
    for line in Path(path, "steps.txt").read_text(encoding="ascii").splitlines():
        step, *parts = line.split()
        if last is not None and int(step) < last:
            race += 1
        last = int(step)
        steps[race, last] = dict(part.split("=") for part in parts)
    return steps


def compare(first, second, start=60):
    """Returns the steps in both runs from `start` on and, for each part, the first that differs."""
    common = sorted(at for at in first.keys() & second.keys() if at[1] >= start)
    differs = {}
    for at in common:
        for name, value in first[at].items():
            if second[at].get(name) != value:
                differs.setdefault(name, at)
    return common, differs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("first", type=Path)
    parser.add_argument("second", type=Path)
    parser.add_argument("--min-steps", type=int, default=300, help="fail with fewer steps in common")
    args = parser.parse_args()
    common, differs = compare(read(args.first), read(args.second))
    for name, (race, step) in differs.items():
        print(f"{name} differs from step {step} of race {race + 1}")
    if len(common) < args.min_steps:
        print(f"only {len(common)} steps in common")
    if differs or len(common) < args.min_steps:
        return 1
    print(f"{len(common)} steps are the same")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
