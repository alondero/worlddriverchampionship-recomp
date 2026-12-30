"""Recovered functions have one identity in the registry, player and generator."""

import re
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from gen_syms_toml import load_decompilation_replacements, without_replaced_owners  # noqa: E402

# Registered by hand in src/register_overlays.cpp, before the shared list.
SEPARATE = {"scene_setup_depth_buckets", "camera_setup_projection"}


class NativeFunctionTests(unittest.TestCase):
    def setUp(self):
        text = (ROOT / "src/native_functions.h").read_text(encoding="utf-8")
        self.entries = re.findall(r"X\(0x([0-9A-F]{8}), (\w+)\)", text)
        registry = tomllib.loads((ROOT / "decompilation.toml").read_text(encoding="utf-8"))
        self.replacements = {entry["symbol"]: entry for entry in registry["replacement"]}

    def test_player_registers_exactly_the_registry(self):
        for address, name in self.entries:
            self.assertEqual(self.replacements[name]["address"], int(address, 16))
        addresses, names = zip(*self.entries)
        self.assertEqual(list(addresses), sorted(set(addresses)))
        self.assertEqual(set(names) | SEPARATE, set(self.replacements))

    def test_recovered_functions_are_named_for_what_they_do(self):
        self.assertFalse([name for name in self.replacements if re.search(r"8[0-9A-Fa-f]{7}", name)])

    def test_registry_source_defines_the_entry(self):
        for symbol, entry in self.replacements.items():
            with self.subTest(symbol=symbol):
                source = (ROOT / entry["source"]).read_text(encoding="utf-8")
                self.assertRegex(source, rf'void {symbol}\(uint8_t\* ?\w*, recomp_context\* ?\w*\) {{')

    def test_oracle_builds_the_sources_it_vouches_for(self):
        # tests/extract_recovered_reference.py leaves these out of its fixture test.
        cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        built = set(re.search(r"set\(WDC_ORACLE_SOURCES ([^)]*)\)", cmake)[1].split())
        named = {entry["source"] for entry in self.replacements.values() if "wdc_rom_oracle" in entry["verification"]}
        self.assertEqual(named, built)

    def test_recovered_functions_carry_no_reviewed_patches(self):
        config = tomllib.loads((ROOT / "rom-symbols.toml").read_text(encoding="utf-8"))
        for kind in ("hooks", "instructions"):
            self.assertFalse({patch["func"] for patch in config.get(kind, ())} & set(self.replacements), kind)

    def test_generator_rejects_a_patch_on_a_recovered_function(self):
        kept = {"func": "func_80000001", "vram": 0x80000004}
        self.assertEqual(without_replaced_owners([kept], {"func_80000002"}, "vram"), [kept])
        with self.assertRaisesRegex(ValueError, "0x80000004.*func_80000001"):
            without_replaced_owners([kept], {"func_80000001"}, "vram")

    def test_generator_names_the_malformed_replacement(self):
        good = '[[replacement]]\nsymbol = "first"\naddress = 0x80000400\n'
        cases = {
            'address = 0x80000404': "replacement 2 has no symbol",
            'symbol = "second"': r"replacement 2 \(second\) has no integer address",
            'symbol = "second"\naddress = "0x80000404"': r"replacement 2 \(second\) has no integer address",
            'symbol = "second"\naddress = 0x80000400': "second and first have the same address 0x80000400",
        }
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "registry.toml"
            path.write_text(good, encoding="utf-8")
            self.assertEqual(load_decompilation_replacements(path), {0x80000400: "first"})
            for entry, message in cases.items():
                with self.subTest(entry=entry), self.assertRaisesRegex(SystemExit, message):
                    path.write_text(f"{good}[[replacement]]\n{entry}\n", encoding="utf-8")
                    load_decompilation_replacements(path)


if __name__ == "__main__":
    unittest.main()
