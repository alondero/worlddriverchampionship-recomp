"""Every build path reads the dependency patch series from patches/series.txt.

A patch name written into a build script would be a second list that can drift
from the manifest, so the scripts may only name a platform.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPTS = (ROOT / "build.ps1", ROOT / "build.sh")
PATCH_REFERENCE_RE = re.compile(r"\b\d{4}-[A-Za-z0-9._-]+\.patch\b")


class BuildScriptSeriesTest(unittest.TestCase):
    def test_build_scripts_name_no_patch_files(self) -> None:
        for script in SCRIPTS:
            text = script.read_text(encoding="utf-8")
            self.assertEqual(PATCH_REFERENCE_RE.findall(text), [], script.name)

    def test_build_scripts_apply_the_manifest_by_platform(self) -> None:
        powershell = (ROOT / "build.ps1").read_text(encoding="utf-8")
        bash = (ROOT / "build.sh").read_text(encoding="utf-8")
        self.assertRegex(powershell, r"scripts/patch_series\.py'\)\s+'--platform'\s+'windows'")
        self.assertRegex(bash, r'scripts/patch_series\.py"\s+--platform\s+"\$patch_platform"')


if __name__ == "__main__":
    unittest.main()
