"""Eight cars that are all driven by people's controls, in the real game (src/game_netplay.cpp).

Nothing goes over a network. Each car has its own inputs, one for each tick, as a
session would hand them over. The player repeats the last ticks after every tick and
compares the memory of the game, as docs/reference/netplay.md says.

Needs the ROM and a headless build: WDC_HEADLESS_PLAYER, or build-headless.
"""
import json
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

from tests.test_online_loopback import PLAYER, ROM


@unittest.skipUnless(ROM.is_file() and PLAYER.is_file(), "needs the ROM and a headless build")
class EightDrivers(unittest.TestCase):
    def drive(self, race, repeat):
        with tempfile.TemporaryDirectory(prefix="wdc-eight-") as folder:
            folder = Path(folder)
            (folder / "trace").mkdir()
            environment = {name: value for name, value in os.environ.items() if not name.startswith("WDC_")}
            environment |= {"WDC_NET": f"alone,{race}", "WDC_NET_TEST": f"cars=8,repeat={repeat},quit,trace={folder / 'trace'}", "WDC_TEST_SPEED": "16"}
            with open(folder / "log", "wb") as log:
                code = subprocess.run([str(PLAYER), "--rom", str(ROM), "--data", str(folder / "data")],
                    env=environment, stdout=log, stderr=subprocess.STDOUT, timeout=240).returncode
            problems = [line for line in (folder / "log").read_text(errors="replace").splitlines() if "[wdc:net]" in line]
            self.assertEqual(code, 0, problems[:20])
            return json.loads((folder / "trace" / "online.json").read_text())

    def test_a_race_of_eight(self):
        result = self.drive("track=1,laps=1", 5)
        # Nothing was written outside the eight cars, and every repeated tick came out the same.
        self.assertEqual(result["mismatches"], 0)
        racers = result["racers"]
        self.assertEqual(len(racers), 8)
        self.assertEqual(sorted(racer["place"] for racer in racers), list(range(8)))
        for racer in racers:
            with self.subTest(racer["name"]):
                self.assertGreater(racer["fastest"], 40)            # m/s
                self.assertLess(racer["steered"][0], -20)           # stick units, both ways
                self.assertGreater(racer["steered"][1], 20)
                self.assertTrue(racer["finished"])
                self.assertEqual(racer["laps"], 1)
                self.assertGreater(racer["best_lap"], 60)
        # Cars touch on the way: one alone cannot.
        self.assertGreaterEqual(sum(racer["contact"] > 0 for racer in racers), 2)
        self.assertEqual(len({racer["bits"] for racer in racers}), 8, "everybody has a time of his own")

    def test_cars_that_do_not_collide(self):
        result = self.drive("track=1,laps=1,contact=0", 3)
        self.assertEqual(result["mismatches"], 0)
        self.assertEqual([racer["contact"] for racer in result["racers"]], [0] * 8)


if __name__ == "__main__":
    unittest.main()
