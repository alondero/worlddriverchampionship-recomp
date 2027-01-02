import contextlib
import io
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import unittest

from tools import mod_sdk, mod_sdk_car

ROOT = Path(__file__).resolve().parents[1]


def run(*arguments) -> tuple[int, str]:
    shown = io.StringIO()
    with contextlib.redirect_stdout(shown), contextlib.redirect_stderr(shown):
        result = mod_sdk.main([str(a) for a in arguments])
    return result, shown.getvalue()


class ModSdkTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        cls.root = Path(folder.name)
        cls.mod = cls.root / "test-car"
        cls.assert_made = run("make-test-car", cls.mod, "--car", 3)

    def check(self, description, files=()):
        folder = Path(tempfile.mkdtemp(dir=self.root))
        for name, data in dict(files).items():
            (folder / name).parent.mkdir(parents=True, exist_ok=True)
            (folder / name).write_bytes(data)
        whole = {"schema": 1, "id": "a", "name": "A", "version": "1"} | description
        (folder / "mod.json").write_text(json.dumps(whole), encoding="utf-8")
        return mod_sdk.validate(folder)

    def test_test_car_is_a_good_mod(self):
        self.assertEqual(self.assert_made[0], 0, self.assert_made[1])
        report = mod_sdk.validate(self.mod)
        self.assertEqual((report.errors, report.warnings), ([], []))
        model = report.models[self.mod / "car.glb"]
        self.assertEqual({name for name, *_ in model.nodes}, set(mod_sdk.PARTS))
        self.assertGreater(model.triangles, 100_000)
        self.assertAlmostEqual(model.low[1], 0, places=2)  # it stands on the ground
        self.assertTrue(3.8 < model.high[2] - model.low[2] < 4.8 and 1.8 < model.high[0] - model.low[0] < 2.1)
        self.assertEqual(json.loads((self.mod / "mod.json").read_text())["provides"], {"cars": {"3": "car.glb"}})
        self.assertEqual(run("make-test-car", self.mod)[0], 1)  # nothing is written over

    def test_test_car_has_the_same_sides(self):
        """Every part that is there twice is the mirror of the other."""
        nodes = mod_sdk_car.parts_of_car()
        for left in ("headlight_l", "taillight_l", "wheel_fl", "wheel_rl", "caliper_fl", "caliper_rl"):
            right = left[:-1] + "r"
            self.assertEqual(nodes[left][0][0], -nodes[right][0][0])
            for material, surface in nodes[left][2].items():
                self.assertEqual(len(surface.triangles), len(nodes[right][2][material].triangles))
        display = nodes["cockpit_interior"][2]["display"]
        self.assertLess(display.corners[0][5], 0)  # towards the driver
        for _, _, materials in nodes.values():
            self.assertLessEqual(materials.keys(), mod_sdk_car.MATERIALS.keys())
            for surface in materials.values():
                for corner in surface.corners: self.assertAlmostEqual(mod_sdk_car.dot(corner[3:6], corner[3:6]), 1, places=4)

    def test_game_loads_the_test_car(self):
        loader = os.environ.get("WDC_ASSET_MOD_TESTS")
        if not loader: self.skipTest("WDC_ASSET_MOD_TESTS does not name the built wdc_asset_mod_tests")
        seen = json.loads(subprocess.run([loader, self.mod / "car.glb"], check=True, capture_output=True, text=True).stdout)
        self.assertTrue(seen["complete"])
        self.assertEqual((seen["notes"], seen["nodes"], seen["images"]), ([], 15, 3))
        self.assertAlmostEqual(seen["low"][2], 0, places=2)

    def test_damaged_models(self):
        whole = (self.mod / "car.glb").read_bytes()
        for name, data in {"cut": whole[:-5000], "short": whole[:30], "empty": b"", "text": b"{}", "list": b"[1]"}.items():
            with self.subTest(name):
                self.assertTrue(self.check({"provides": {"cars": {"0": "a.glb"}}}, {"a.glb": data}).errors)
        text = json.loads(whole[20:20 + struct.unpack_from("<I", whole, 12)[0]])
        for change, words in ((lambda d: d["accessors"][0].update(count=10 ** 8), "past the end"), (lambda d: d.update(extensionsRequired=["KHR_draco_mesh_compression"]), "compress"),
                              (lambda d: d["accessors"][0].update(byteOffset=-4), "past the end"), (lambda d: d["buffers"][0].update(uri="away.bin"), "missing"), (lambda d: d["buffers"][0].update(uri="../a.bin"), "outside")):
            damaged = json.loads(json.dumps(text))
            change(damaged)
            packed = json.dumps(damaged).encode()
            packed += b" " * (-len(packed) % 4)
            rest = whole[20 + struct.unpack_from("<I", whole, 12)[0]:]
            data = struct.pack("<4sII", b"glTF", 2, 20 + len(packed) + len(rest)) + struct.pack("<I4s", len(packed), b"JSON") + packed + rest
            errors = self.check({"provides": {"cars": {"0": "a.glb"}}}, {"a.glb": data}).errors
            self.assertTrue(any(words in error for error in errors), (words, errors))

    def test_description(self):
        self.assertEqual(self.check({"provides": {"camera": {"fov_offset": 5}}}).errors, [])
        for wrong in ({"schema": 2}, {"schema": True}, {"id": "A b"}, {"id": ".a"}, {"name": ""}, {"version": "one"}, {"version": "1.2.3.4"}, {"game": ">>1"}, {"dependencies": {"b": 1}},
                      {"provides": []}, {"provides": {"cars": {"35": "a.glb"}}}, {"provides": {"cars": {"0": 5}}}, {"provides": {"props": {"1": {"4": "a.glb"}}}},
                      {"provides": {"props": {"13": {}}}}, {"provides": {"textures": ["../x"]}}, {"provides": {"audio": ["/etc"]}}, {"provides": {"liveries": [{"car": 1}]}},
                      {"provides": {"tunings": [{"name": "x", "setup": {"turbo": 1}}]}}, {"provides": {"tunings": [{"name": "x", "setup": {"ride_height": 99}}]}}, {"provides": {"hud": {"hud": 9}}}):
            with self.subTest(wrong): self.assertTrue(self.check(wrong).errors)
        self.assertTrue(self.check({"provides": {"weather": {}, "camera": {"zoom": 1}}, "extra": 1}).warnings[2:])

    @unittest.skipIf(os.name == "nt", "links need rights on Windows")
    def test_links_are_refused(self):
        folder = self.root / "link"
        run("new", folder)
        (folder / "car.glb").symlink_to(self.mod / "car.glb")
        description = json.loads((folder / "mod.json").read_text())
        (folder / "mod.json").write_text(json.dumps(description | {"provides": {"cars": {"0": "car.glb"}}}))
        self.assertIn("link", run("validate", folder)[1])

    def test_new(self):
        folder = self.root / "My Mod!"
        self.assertEqual(run("new", folder, "--author", "Someone")[0], 0)
        report = mod_sdk.validate(folder)
        self.assertEqual(report.errors, [])
        self.assertEqual(json.loads((folder / "mod.json").read_text())["id"], "my-mod")

    def test_same_limits_as_the_game(self):
        manager = (ROOT / "src/mod_manager.cpp").read_text(encoding="utf-8")
        for name, table in (("camera_options", mod_sdk.CAMERA), ("hud_options", mod_sdk.HUD)):
            block = re.search(rf"{name}\[\] = {{(.*?)\n}};", manager, re.S)[1]
            self.assertEqual({key: (int(low), int(high)) for key, low, high in re.findall(r'{"(\w+)", (-?\d+), (-?\d+)}', block)}, table)
        tuning = (ROOT / "src/game_tuning.cpp").read_text(encoding="utf-8").replace("gear_range,", re.search(r"gear_range = (\d+)", (ROOT / "src/game_tuning.cpp").read_text())[1] + ",")
        self.assertEqual({key: (int(low), int(high)) for key, low, high in re.findall(r'{"(\w+)", (-?\d+), (-?\d+), ', tuning)}, mod_sdk.SETUP)
        loader = (ROOT / "src/asset_mesh_loader.cpp").read_text(encoding="utf-8")
        names = re.search(r"CarPart> names\[\] = {(.*?)};", loader, re.S)[1]
        self.assertEqual(re.findall(r'{"(\w+)"', names), list(mod_sdk.PARTS))
        self.assertEqual(tuple(re.findall(r'"(\w+)"', re.search(r"supported_extensions{(.*?)}", loader, re.S)[1])), mod_sdk.EXTENSIONS)
        limits = (ROOT / "src/asset_mesh_loader.h").read_text(encoding="utf-8").replace("'", "")
        for name, value in (("vertices", mod_sdk.MOST_VERTICES), ("indices", mod_sdk.MOST_INDICES), ("image_side", mod_sdk.MOST_PIXELS), ("images", mod_sdk.MOST_IMAGES), ("nodes", mod_sdk.MOST_NODES)):
            self.assertIn(f"size_t {name} = {value};", limits)

    def test_reads_the_game(self):
        if not (ROOT / "World Driver Championship (USA).z64").exists(): self.skipTest("no ROM")
        rom = mod_sdk.Rom()
        car = rom.car(0)
        self.assertTrue(3.5 < car["length"] < 5 and car["hubs"][0][0] > 0 > car["hubs"][2][0] and car["hubs"][0][1] > 0)
        props = rom.props(1)
        self.assertEqual((len(props), len({prop["shape"] for prop in props})), (185, 112))


if __name__ == "__main__":
    unittest.main()
