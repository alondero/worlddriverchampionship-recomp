"""Decompilation registry, measurement, and generated-report checks."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import tomllib
import unittest

from tools.build_decompilation_progress import (
    ROOT,
    ReportError,
    build_report,
    load_definition,
    replacement_symbol_list,
)

CONFIG = ROOT / "decompilation.toml"
SYMS = ROOT / "worlddriverchampionship.syms.toml"
RECOMP_CONFIG = ROOT / "worlddriverchampionship.us.toml"
REPORT = ROOT / "docs" / "decompilation-progress" / "index.html"
EXPECTED_REPLACEMENTS = [
    "scene_setup_depth_buckets",
    "camera_setup_projection",
    # The entries the player registers, in address order.
    *re.findall(r"X\(0x[0-9A-F]{8}, (\w+)\)",
                (ROOT / "src" / "native_functions.h").read_text(encoding="utf-8")),
]
HAS_GENERATED_INPUTS = SYMS.is_file() and RECOMP_CONFIG.is_file()


class RegistryTests(unittest.TestCase):
    def test_registry_is_valid_and_lists_current_complete_replacements(self):
        definition = load_definition(CONFIG)
        self.assertEqual(definition["schema_version"], 1)
        self.assertEqual(replacement_symbol_list(CONFIG), EXPECTED_REPLACEMENTS)
        for entry in definition["replacement"]:
            with self.subTest(symbol=entry["symbol"]):
                self.assertTrue((ROOT / entry["source"]).is_file())
                self.assertTrue((ROOT / entry["documentation"]).is_file())
                self.assertIn(entry["status"], {"behavioral", "matching"})

    def test_generation_script_consumes_registry_symbols(self):
        sys.path.insert(0, str(ROOT / "scripts"))
        self.addCleanup(lambda: sys.path.remove(str(ROOT / "scripts")))
        import gen_syms_toml

        self.assertEqual(list(gen_syms_toml.load_decompilation_replacements(CONFIG).values()), EXPECTED_REPLACEMENTS)

    def test_invalid_status_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "bad.toml"
            path.write_text(
                CONFIG.read_text(encoding="utf-8").replace('status = "behavioral"', 'status = "partial"', 1),
                encoding="utf-8",
            )
            with self.assertRaisesRegex(ReportError, "status must be one of"):
                load_definition(path)

    def test_checked_in_report_is_self_contained(self):
        html = REPORT.read_text(encoding="utf-8")
        self.assertIn("const REPORT = ", html)
        self.assertNotIn("<script src=", html)
        self.assertNotIn('<link rel="stylesheet"', html)
        self.assertIn("Input digest ", html)

    def test_multiple_sections_and_validation_rules(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "docs").mkdir()
            (root / "docs" / "decompilation.md").write_text("# fixture\n", encoding="utf-8")
            (root / "symbols.toml").write_text(
                """[[section]]
name = ".text"
rom = 0x1000
vram = 0x80000400
size = 0x100
functions = [
    { name = "one", vram = 0x80000400, size = 0x40 },
]

[[section]]
name = ".overlay"
rom = 0x2000
vram = 0x80000400
size = 0x100
functions = [
    { name = "two", vram = 0x80000400, size = 0x40 },
]
""",
                encoding="utf-8",
            )
            (root / "recompile.toml").write_text("[patches]\nstubs = []\nignored = []\n", encoding="utf-8")
            (root / "decompilation.toml").write_text(
                """schema_version = 1
[project]
name = "Fixture"
target = "Fixture target"
method = "Fixture method"
symbols = "symbols.toml"
recompile_config = "recompile.toml"
documentation = "docs/decompilation.md"
[report]
output = "docs/progress/index.html"
title = "Fixture progress"
[[replacement]]
symbol = "one"
address = 0x80000400
label = "One"
unit = "fixture"
status = "behavioral"
source = "one.c"
documentation = "docs/decompilation.md"
verification = "fixture oracle"

[[replacement]]
symbol = "two"
address = 0x80000400
label = "Two"
unit = "fixture"
status = "behavioral"
source = "two.c"
documentation = "docs/decompilation.md"
verification = "fixture oracle"
""",
                encoding="utf-8",
            )
            (root / "one.c").write_text("void one(void) {}\n", encoding="utf-8")
            (root / "two.c").write_text("void two(void) {}\n", encoding="utf-8")
            report, output, _documentation, project_root = build_report(root / "decompilation.toml")
            self.assertEqual(len(report["sections"]), 2)
            self.assertEqual(report["totals"]["sourceBytes"], 0x80)
            self.assertEqual(report["totals"]["uniqueCodeBytes"], 0x80)
            self.assertEqual(output, (root / "docs" / "progress" / "index.html").resolve())
            self.assertEqual(project_root, root.resolve())

            bad = root / "bad.toml"
            bad.write_text(
                (root / "decompilation.toml").read_text(encoding="utf-8").replace(
                    'source = "one.c"', 'source = "missing.c"', 1
                ),
                encoding="utf-8",
            )
            with self.assertRaisesRegex(ReportError, "replacement source does not exist"):
                build_report(bad)

            outside = root / "outside.toml"
            outside.write_text(
                (root / "decompilation.toml").read_text(encoding="utf-8").replace(
                    'symbols = "symbols.toml"', 'symbols = "../symbols.toml"', 1
                ),
                encoding="utf-8",
            )
            with self.assertRaisesRegex(ReportError, "escapes the decompilation project"):
                build_report(outside)

            (root / "duplicate-symbols.toml").write_text(
                (root / "symbols.toml").read_text(encoding="utf-8").replace(
                    'name = ".overlay"', 'name = ".text"', 1
                ),
                encoding="utf-8",
            )
            duplicate = root / "duplicate.toml"
            duplicate.write_text(
                (root / "decompilation.toml").read_text(encoding="utf-8").replace(
                    'symbols = "symbols.toml"', 'symbols = "duplicate-symbols.toml"', 1
                ),
                encoding="utf-8",
            )
            with self.assertRaisesRegex(ReportError, "duplicate section name"):
                build_report(duplicate)


@unittest.skipUnless(HAS_GENERATED_INPUTS, "generated syms/config TOML require a local ROM")
class GeneratedReportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report, cls.output, cls.documentation, cls.root = build_report(CONFIG)

    def test_generation_ignores_replaced_original_bodies(self):
        config = tomllib.loads(RECOMP_CONFIG.read_text(encoding="utf-8"))
        ignored = set(config["patches"]["ignored"])
        stubs = set(config["patches"]["stubs"])
        for name in EXPECTED_REPLACEMENTS:
            with self.subTest(symbol=name):
                self.assertIn(name, ignored)
                self.assertNotIn(name, stubs)

    def test_memory_and_weight_cover_unique_code_without_double_counting(self):
        totals = self.report["totals"]
        self.assertEqual(totals["sourceFunctions"], len(EXPECTED_REPLACEMENTS))
        self.assertEqual(totals["matchingFunctions"], 0)
        memory_total = sum(segment["size"] for segment in self.report["memory"])
        self.assertEqual(memory_total, totals["sectionBytes"])
        self.assertAlmostEqual(
            sum(function["weight"] for function in self.report["functions"]),
            totals["uniqueCodeBytes"],
            places=2,
        )
        state_sizes = {}
        for segment in self.report["memory"]:
            state_sizes[segment["state"]] = state_sizes.get(segment["state"], 0) + segment["size"]
        self.assertEqual(state_sizes["source"], totals["sourceBytes"])

    def test_generated_report_is_current(self):
        result = subprocess.run(
            [sys.executable, "-B", "tools/build_decompilation_progress.py", "--check"],
            cwd=ROOT,
            text=True,
            capture_output=True,
            check=False,
        )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main()
