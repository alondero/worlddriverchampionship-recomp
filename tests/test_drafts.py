"""The draft record describes the checked-in drafts and stays out of the player."""

import re
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/decomp"))
from drafts import RECORD, all_definitions, judge, read_record, verified  # noqa: E402
from signatures import FPR, SP, registers  # noqa: E402

BODY = 'extern "C" void func_80000001(uint8_t* rdram, recomp_context* ctx) {\n    ctx->r2 = %d;\n}\n'


class DraftTests(unittest.TestCase):
    def test_record_covers_every_draft_and_none_failed(self):
        current, record = all_definitions(), read_record()
        self.assertEqual(set(record), set(current))
        stale = [symbol for symbol, entry in record.items() if entry[-1] != current[symbol]]
        self.assertFalse(stale, "run tools/decomp/drafts.py --verify")
        self.assertFalse([symbol for symbol, entry in record.items() if entry[0] == "failed"])

    def test_recovered_functions_have_no_draft(self):
        registry = tomllib.loads((ROOT / "decompilation.toml").read_text(encoding="utf-8"))
        self.assertFalse({entry["symbol"] for entry in registry["replacement"]} & set(all_definitions()))

    def test_player_does_not_build_drafts(self):
        self.assertNotIn("src/drafts", (ROOT / "CMakeLists.txt").read_text(encoding="utf-8"))
        native = (ROOT / "src/native_functions.h").read_text(encoding="utf-8")
        self.assertFalse(set(re.findall(r"func_[0-9A-F]{8}", native)) & set(all_definitions()))

    def test_an_edit_drops_the_verdict(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            source = directory / "code.cpp"
            source.write_text(BODY % 1, encoding="utf-8")
            digest = all_definitions(directory)["func_80000001"]
            (directory / RECORD.name).write_text(f"func_80000001 verified 40 3 3 {digest}\n", encoding="utf-8")
            self.assertEqual(verified(directory), {"func_80000001"})
            source.write_text(BODY % 2, encoding="utf-8")
            self.assertEqual(verified(directory), set())

    def test_a_pass_needs_trials_and_coverage(self):
        self.assertEqual(judge("PASS", 40, 80, 100), "verified")
        self.assertEqual(judge("PASS", 40, 79, 100), "partial")
        self.assertEqual(judge("THIN", 19, 100, 100), "partial")
        self.assertEqual(judge("FAIL", 400, 100, 100), "failed")


class SignatureTests(unittest.TestCase):
    def test_register_effects(self):
        self.assertEqual(registers(0x8FA40010), ({SP}, {4}))  # lw a0, 0x10(sp)
        self.assertEqual(registers(0xAFA40010), ({SP, 4}, set()))  # sw a0, 0x10(sp)
        self.assertEqual(registers(0x00851021), ({4, 5}, {2}))  # addu v0, a0, a1
        self.assertEqual(registers(0x460C7000), ({FPR + 14, FPR + 12}, {FPR}))  # add.s f0, f14, f12
        self.assertEqual(registers(0x00000000), (set(), set()))  # nop


if __name__ == "__main__":
    unittest.main()
