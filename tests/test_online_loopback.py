"""Online races between whole players on this computer (docs/reference/netplay.md).

Each player is the headless build in its own process, with UDP on 127.0.0.1 and a
network that is made slow and lossy on purpose. All of them drive a race of one lap
by themselves and must agree on every settled step and on the results.

Needs the ROM and a headless build: WDC_HEADLESS_PLAYER, or build-headless. Skipped
without them. WDC_ONLINE_KEEP=DIRECTORY keeps what the players wrote.
"""
import json
import os
import shutil
import socket
import subprocess
import tempfile
import time
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ROM = Path(os.environ.get("WDC_ROM", ROOT / "World Driver Championship (USA).z64"))
NAME = "worlddriverchampionship_modern" + (".exe" if os.name == "nt" else "")
PLAYER = Path(os.environ.get("WDC_HEADLESS_PLAYER", ROOT / "build-headless" / NAME))
CONDITIONS = "delay=50,jitter=10,loss=5"
RACE = "track=1,laps=1"
# The whole game runs this many times as fast, the network with it: 50 ms of the race's
# time are then 12.5 ms. A lap takes the autopilot three to four minutes of that time.
SPEED = int(os.environ.get("WDC_ONLINE_SPEED", "4"))
SECONDS = 60 + 420 / SPEED
# What the players must agree on. `own`, and the costs, are each one's own.
SHARED = ("name", "car", "place", "bits", "best_lap_bits", "finished", "left", "laps")


def free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        return probe.getsockname()[1]


def settled_steps(path):
    """The checksum of each tick that no late input can change any more."""
    steps = {}
    for line in path.read_text().splitlines():
        tick, checksum = line.split()
        steps[int(tick)] = checksum
    return steps


@unittest.skipUnless(ROM.is_file() and PLAYER.is_file(), "needs the ROM and a headless build")
class OnlineLoopback(unittest.TestCase):
    def race(self, players, conditions=CONDITIONS, host_options="", leaves=None):
        """Runs a race and returns each player's results and settled steps.
        The player `leaves` is stopped in the middle of the race."""
        keep = os.environ.get("WDC_ONLINE_KEEP")
        folder = Path(keep) / f"{self._testMethodName}" if keep else Path(tempfile.mkdtemp(prefix="wdc-online-"))
        shutil.rmtree(folder, ignore_errors=True)
        folder.mkdir(parents=True)
        if not keep:
            self.addCleanup(shutil.rmtree, folder, ignore_errors=True)
        port = free_port()
        processes, logs = [], []
        try:
            for number in range(players):
                own = folder / str(number)
                (own / "data").mkdir(parents=True)
                (own / "trace").mkdir()
                role = f"host,port={port},players={players},{RACE}{host_options}" if number == 0 else f"join=127.0.0.1:{port}"
                environment = {name: value for name, value in os.environ.items() if not name.startswith("WDC_")}
                environment |= {
                    "WDC_NET": f"{role},name=Player {number + 1},car={number * 3}",
                    "WDC_NET_TEST": f"drive,quit,trace={own / 'trace'}",
                    "WDC_NET_CONDITIONS": conditions,
                    "WDC_TEST_SPEED": str(SPEED),
                }
                logs.append(open(own / "log", "wb"))
                processes.append(subprocess.Popen([str(PLAYER), "--rom", str(ROM), "--data", str(own / "data")],
                    env=environment, stdout=logs[-1], stderr=subprocess.STDOUT))
            deadline = time.monotonic() + SECONDS
            if leaves is not None:
                steps = folder / str(leaves) / "trace" / "steps.txt"
                while time.monotonic() < deadline and not (steps.is_file() and steps.stat().st_size > 30000):
                    self.assertIsNone(processes[leaves].poll(), "a player stopped before the race was under way")
                    time.sleep(0.5)
                processes[leaves].kill()
            for number, process in enumerate(processes):
                if number == leaves:
                    continue
                try:
                    code = process.wait(max(deadline - time.monotonic(), 1))
                except subprocess.TimeoutExpired:
                    self.fail(f"player {number + 1} did not finish: {self.tail(folder / str(number) / 'log')}")
                self.assertEqual(code, 0, f"player {number + 1}: {self.tail(folder / str(number) / 'log')}")
        finally:
            for process in processes:
                if process.poll() is None:
                    process.kill()
                process.wait()
            for log in logs:
                log.close()
        stayed = [number for number in range(players) if number != leaves]
        return ([json.loads((folder / str(number) / "trace" / "online.json").read_text()) for number in stayed],
                [settled_steps(folder / str(number) / "trace" / "steps.txt") for number in stayed])

    @staticmethod
    def tail(log):
        lines = [line for line in log.read_text(errors="replace").splitlines() if "wdc:net" in line or "rror" in line]
        return " | ".join(lines[-8:])

    def check_agreement(self, results, steps):
        standings = [[{key: racer[key] for key in SHARED} for racer in result["racers"]] for result in results]
        for result, standing, settled in zip(results, standings, steps):
            self.assertFalse(result["alone"], "a player lost the others")
            self.assertEqual(result["over"], results[0]["over"])
            self.assertEqual(standing, standings[0])
            self.assertTrue(set(range(1, result["over"] + 1)) <= settled.keys(), "ticks of the race are missing")
            for tick in settled.keys() & steps[0].keys():
                self.assertEqual(settled[tick], steps[0][tick], f"tick {tick} differs")
        return standings[0]

    def check_race(self, players, cars, options=""):
        results, steps = self.race(players, host_options=options)
        standing = self.check_agreement(results, steps)
        self.assertEqual(len(standing), cars)
        self.assertEqual(sorted(racer["place"] for racer in standing), list(range(cars)))
        self.assertTrue(any(racer["finished"] for racer in standing[:players]))
        self.assertEqual({racer["name"] for racer in standing[:players]}, {f"Player {number + 1}" for number in range(players)})
        # Seats go in the order of arrival, so only the host's car is known.
        self.assertEqual(results[0]["own"], 0)
        self.assertEqual(sorted(result["own"] for result in results), list(range(players)))
        # With this much delay nobody can have guessed every input.
        self.assertTrue(all(result["corrections"] > 0 for result in results))

    def test_two_players(self):
        """And six computer drivers, which nobody sends."""
        self.check_race(2, 8)

    def test_four_players(self):
        self.check_race(4, 4, ",computers=0")

    def test_rain(self):
        """The host's weather changes the grip of everybody's tires."""
        self.check_race(2, 8, ",weather=7")

    def test_player_leaves(self):
        """The computer takes over the car of a player who vanishes, everywhere at the same tick."""
        results, steps = self.race(3, leaves=1)
        standing = self.check_agreement(results, steps)
        self.assertEqual([racer["name"] for racer in standing if racer["left"]], ["Player 2"])


if __name__ == "__main__":
    unittest.main()
