import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import check_guest_names  # noqa: E402


def kinds(source: str, name: str = "game_example.cpp") -> list[str]:
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / name
        path.write_text(source, encoding="utf-8")
        return [kind for _, kind, _ in check_guest_names.findings(path)]


class GuestNameTests(unittest.TestCase):
    def test_the_sources_name_every_address_and_offset(self) -> None:
        problems = check_guest_names.registry_findings(ROOT) + check_guest_names.unknown_findings(ROOT)
        for path in sorted((ROOT / "src").glob("*.*")):
            if path.suffix in {".cpp", ".h"} and path.name not in check_guest_names.GENERATED:
                problems += [f"{path.name}:{line}: {kind}: {what}" for line, kind, what in check_guest_names.findings(path)]
        self.assertEqual(problems, [])

    def test_finds_functions_and_addresses(self) -> None:
        self.assertEqual(kinds("frame.call(func_80012345);"), ["function"])
        self.assertEqual(kinds("const gpr at = address(0x800ABE40);"), ["address"])
        self.assertEqual(kinds("// the table at 0x800ABE40"), ["address"])
        self.assertEqual(kinds("constexpr uint32_t color = 0x8000001F; // RGBA, not an address"), [])
        self.assertEqual(kinds("inline constexpr Block scenes{0x800ABE40};", "guest_globals.h"), [])

    def test_finds_numbers_in_place_of_fields(self) -> None:
        for access in ("MEM_W(0x2E0, scene)", "MEM_W(0, scene)", "load_float(rdram, up, 8)", "store_float(rdram, up, row + 4, x)",
                       "MEM_W(i * 0x38, table)", "MEM_W(on ? 0x4 : level, scene)", "ADD32(car, 0x44)", "LD(8, at)"):
            with self.subTest(access=access):
                self.assertEqual(kinds(f"x = {access};"), ["offset"])

    def test_finds_numbers_behind_parentheses_and_casts(self) -> None:
        for offset in ("(base) + 0x10", "(a) + (b) + 0x20", "(0)", "((0))", "(0x10)", "int32_t(0x10)", "gpr(0)", "static_cast<int>(0x10)",
                       "0x10u + (a)", "(a + b) * 0x38", "i * (0x38)", "(a + b) * (c + d) + 0x10", "(on ? 0x10 : level)", "(a + (b + 0x10))"):
            with self.subTest(offset=offset):
                self.assertEqual(kinds(f"x = MEM_W({offset}, scene);"), ["offset"])
        for offset in ("(Scene::car)", "(a) + (b)", "(a + b) * (c + d)", "(i + 1) * 4", "int32_t(Scene::car)", "(place) + (i * 8)", "field(0x10)"):
            with self.subTest(offset=offset):
                self.assertEqual(kinds(f"x = MEM_W({offset}, scene);"), [])

    def test_accepts_names_arrays_and_steps(self) -> None:
        for access in ("MEM_W(Scene::car, scene)", "AT_W(pointer)", "MEM_W(i * 4, table)", "MEM_W(place + i * 8, table)",
                       "load_float(rdram, up, Vec3::z)", "load_float(rdram, up)", "ADD32(car, Car::position)"):
            with self.subTest(access=access):
                self.assertEqual(kinds(f"x = {access};"), [])
        self.assertEqual(kinds("at = ADD32(at, 4);"), [])

    def test_finds_numbers_given_to_a_helper_that_reads_fields(self) -> None:
        source = "const auto view = [&](int field) { return MEM_W(field, scene); };\nx = view({});\n"
        self.assertEqual(kinds(source.replace("{});", "0x74);")), ["offset"])
        self.assertEqual(kinds(source.replace("{});", "Scene::view_kind);")), [])


if __name__ == "__main__":
    unittest.main()
