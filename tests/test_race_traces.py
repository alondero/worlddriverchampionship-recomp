"""Two races count as the same only if every shared step has the same checksums."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from compare_race_traces import compare, read


def trace(steps, race=1, **changed):
    return "".join(f"{step} pads={step:x} poses={changed.get(f'at{step}', step * race):x}\n" for step in steps)


class RaceTraceTests(unittest.TestCase):
    def write(self, name, text):
        directory = Path(self.directory.name, name)
        directory.mkdir()
        (directory / "steps.txt").write_text(text, encoding="ascii")
        return directory

    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)

    def test_first_difference_of_each_part_is_named(self):
        first = read(self.write("a", trace(range(200))))
        second = read(self.write("b", trace(range(198), at150=1, at170=1)))
        common, differs = compare(first, second)
        self.assertEqual((common[0], common[-1], len(common)), ((0, 60), (0, 197), 138))
        self.assertEqual(differs, {"poses": (0, 150)})

    def test_steps_of_a_second_race_are_kept_apart(self):
        both = read(self.write("a", trace(range(100)) + trace(range(80), race=2)))
        self.assertEqual(len(both), 180)
        self.assertEqual(both[1, 70]["poses"], "8c")

    def test_a_short_or_different_race_fails(self):
        script = str(ROOT / "tools/compare_race_traces.py")
        long, short = self.write("long", trace(range(500))), self.write("short", trace(range(100)))
        other = self.write("other", trace(range(500), at400=1))
        for against, code in ((long, 0), (short, 1), (other, 1)):
            result = subprocess.run([sys.executable, "-B", script, str(long), str(against)], capture_output=True, text=True)
            self.assertEqual(result.returncode != 0, bool(code), result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main()
