import copy
import os
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile
import time
import unittest

from tools import png, run_game_scenario as runner


class GameScenarioTest(unittest.TestCase):
    @unittest.skipUnless(shutil.which("Xvfb"), "needs Xvfb")
    def test_players_at_the_same_time_have_screens_of_their_own(self):
        with runner.own_screen("320x240", {"A": "1"}) as first, runner.own_screen("320x240", {}) as second:
            self.assertEqual("1", first["A"])
            self.assertNotEqual(first["DISPLAY"], second["DISPLAY"])
        with runner.own_screen(None, {"DISPLAY": ":7"}) as same:
            self.assertEqual({"DISPLAY": ":7"}, same)

    def test_capture_waits_until_the_picture_stands_still(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            (folder / "draw.py").write_text(
                "from pathlib import Path\n"
                "log = Path('count'); n = int(log.read_text()) + 1 if log.exists() else 1\n"
                "log.write_text(str(n)); Path('window.png').write_text(str(min(n, LAST)))\n".replace("LAST", "4"), encoding="utf-8")
            command = [sys.executable, "draw.py"]
            late = time.monotonic() + 60
            self.assertEqual([], runner.settled_capture(command, folder, subprocess.DEVNULL, late, pause=0))
            self.assertEqual("4", (folder / "window.png").read_text())
            self.assertEqual("6", (folder / "count").read_text())
            (folder / "count").unlink()
            self.assertIn("never settled", runner.settled_capture(command, folder, subprocess.DEVNULL, late, pause=0, tries=4)[0])

    def setUp(self):
        path = Path(__file__).resolve().parents[1] / "scenarios" / "practice-drive.json"
        self.scenario = runner.read_json(path)
        self.script, self.polls = runner.validate(self.scenario)
        self.native = {
            "schema": 1,
            "input_polls": self.polls,
            "graphics_tasks": 100,
            "presentations": 100,
            "races": [{"course": 1, "layout": 0, "car": 0, "mode": 8, "samples": 150, "displacement": 25}],
        }
        self.log = "[wdc:warp] loading track=1 car=0 mode=8 laps=3\n"

    def test_compiles_guest_controls(self):
        self.scenario["input"] = [{"polls": 3, "buttons": ["A", "START"], "stick": [-0.4, 0.2]}]
        script, polls = runner.validate(self.scenario)
        self.assertEqual(polls, 3)
        self.assertEqual(script.splitlines()[1], "3 36864 -0.4 0.2")

    def test_rejects_unrecognized_controls_and_unbounded_input(self):
        for fixture in ({"polls": 1, "buttons": ["X"]}, {"polls": True}, {"polls": self.scenario["max_vis"]},
                        {"polls": 1, "stick": [float("nan"), 0]}):
            with self.subTest(fixture=fixture):
                scenario = dict(self.scenario, input=[fixture])
                with self.assertRaises(ValueError):
                    runner.validate(scenario)

    def test_exit_and_replay_consumption_alone_cannot_pass(self):
        expect = self.scenario["expect"]
        self.assertEqual(runner.evaluate(expect, self.native, self.polls, self.log), [])
        self.assertTrue(runner.evaluate(expect, None, self.polls, self.log))
        self.assertTrue(runner.evaluate(expect, self.native, self.polls + 1, self.log))
        stationary = copy.deepcopy(self.native)
        stationary["races"][0]["displacement"] = 0
        self.assertIn("displacement", runner.evaluate(expect, stationary, self.polls, self.log)[0])
        self.assertTrue(runner.evaluate(expect, self.native, self.polls, ""))

    def test_visibility_peak_expectations_use_native_peak_fields(self):
        scenario = copy.deepcopy(self.scenario)
        scenario["expect"]["races"][0]["min_peak_visibility_list_count"] = 65
        scenario["expect"]["races"][0]["min_peak_visibility_filled_slots"] = 40
        runner.validate(scenario)
        expected = {"races": [{"min_peak_visibility_list_count": 65, "min_peak_visibility_filled_slots": 40}]}
        observed = dict(self.native, races=[{
            "peak_visibility_list_count": 64,
            "peak_visibility_filled_slots": 40,
        }])
        self.assertIn("peak_visibility_list_count", runner.evaluate(expected, observed, self.polls, "")[0])
        observed["races"][0]["peak_visibility_list_count"] = 65
        self.assertEqual(runner.evaluate(expected, observed, self.polls, ""), [])
        observed["races"][0]["peak_visibility_filled_slots"] = 39
        self.assertIn("peak_visibility_filled_slots", runner.evaluate(expected, observed, self.polls, "")[0])

    def test_frame_arena_gap_expectation_uses_native_minimum(self):
        scenario = copy.deepcopy(self.scenario)
        scenario["expect"]["races"][0]["min_frame_arena_gap"] = 65536
        runner.validate(scenario)
        expected = {"races": [{"min_frame_arena_gap": 65536}]}
        observed = dict(self.native, races=[{"frame_arena_gap": 65535}])
        self.assertIn("frame_arena_gap", runner.evaluate(expected, observed, self.polls, "")[0])
        observed["races"][0]["frame_arena_gap"] = 65536
        self.assertEqual(runner.evaluate(expected, observed, self.polls, ""), [])

        scenario["expect"]["races"][0]["min_secondary_frame_arena_gap"] = 32768
        runner.validate(scenario)
        expected = {"races": [{"min_secondary_frame_arena_gap": 32768}]}
        observed = dict(self.native, races=[{"secondary_frame_arena_gap": 32767}])
        self.assertIn("secondary_frame_arena_gap", runner.evaluate(expected, observed, self.polls, "")[0])
        observed["races"][0]["secondary_frame_arena_gap"] = 32768
        self.assertEqual(runner.evaluate(expected, observed, self.polls, ""), [])

    def test_texture_packs_and_comparisons(self):
        good = dict(self.scenario, texture_packs={"test": {"0123456789abcdef": [255, 0, 255]}},
                    settings={"graphics.json": {"version": 2, "samples": 4}},
                    compare={"settings": {"graphics.json": {"texture_packs": False}}, "region": [0, 0, 1, 0.5], "min_changed": 0.1})
        runner.validate(good)
        other = runner.compared(good)
        runner.validate(other)
        self.assertEqual(other["settings"]["graphics.json"], {"version": 2, "samples": 4, "texture_packs": False})
        self.assertEqual(good["settings"]["graphics.json"], {"version": 2, "samples": 4})
        for bad in ({"texture_packs": {"../out": {"0123456789abcdef": [0, 0, 0]}}}, {"texture_packs": {"a": {}}}, {"test_car": [35]},
                    {"texture_packs": {"a": {"short": [0, 0, 0]}}}, {"texture_packs": {"a": {"0123456789abcdef": [0, 0, 256]}}},
                    {"compare": {"settings": {}, "region": [0.5, 0, 0.5, 1], "min_changed": 0}}, {"compare": {"settings": {}}},
                    {"compare": {"settings": {"../x.json": {}}, "min_changed": 0.5}}):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                runner.validate(good | bad)

    def test_variants_are_ordered_by_what_they_measure(self):
        setup = {"car-setups.json": {"version": 1, "cars": {}}}
        good = dict(self.scenario, settings={"graphics.json": {"samples": 4}}, variants={"short": setup, "tall": {}},
                    order=[{"measure": "peak_speed", "rising": ["short", "tall"], "by": 2}])
        runner.validate(good)
        one = runner.with_settings(good, good["variants"]["short"])
        runner.validate(one)
        self.assertEqual(one["settings"], {"graphics.json": {"samples": 4}} | setup)
        self.assertEqual(runner.check_order(good["order"], {"short": {"peak_speed": 50}, "tall": {"peak_speed": 52}}), [])
        for tall in (51.9, 40, None):
            self.assertIn("tall", runner.check_order(good["order"], {"short": {"peak_speed": 50}, "tall": {"peak_speed": tall}})[0])
        for bad in ({"variants": {}}, {"compare": {"settings": {}, "min_changed": 0}}, {"variants": {"../a": {}}},
                    {"order": [{"measure": "peak_speed", "rising": ["short"], "by": 1}]},
                    {"order": [{"measure": "peak_speed", "rising": ["short", "gone"], "by": 1}]},
                    {"order": [{"measure": "samples", "rising": ["short", "tall"], "by": 1}]}):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                runner.validate(good | bad)

    def test_routes_compare_the_steps_and_pictures_of_their_variants(self):
        good = {key: value for key, value in self.scenario.items() if key != "warp"} | {
            "routes": {"day": {"warp": "1:0", "settings": {"graphics.json": {"weather": 1}}}, "night": {"warp": "13:8:arcade"}},
            "variants": {"old": {}, "new": {"graphics.json": {"renderer": 1}}}, "agree": True,
            "look": {"luminance": [0.1, 0.7], "min_entropy": 3, "similarity": [0.2, 1]}}
        runner.validate(good)
        self.assertEqual(runner.with_settings(good, {}).keys() & {"routes", "variants", "agree", "look"}, set())
        for bad in ({"variants": {"old": {}}}, {"warp": "1:0"}, {"routes": {"day": {}}}, {"routes": {"../a": {"warp": "1:0"}}}, {"agree": 1},
                    {"look": {}}, {"look": {"luminance": [0.5]}}, {"look": {"similarity": [0, 2]}}, {"look": {"brightness": 1}}):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                runner.validate(good | bad)

        with tempfile.TemporaryDirectory() as temporary:
            folders = {name: Path(temporary, name) for name in ("old", "new")}
            noise = random.Random(4).randbytes(320 * 160 * 3)
            for folder in folders.values():
                folder.mkdir()
                (folder / "steps.txt").write_text("".join(f"{step} car={step * 3}\n" for step in range(200)))
                runner.png.write(folder / "window.png", 320, 160, 3, noise)
            self.assertEqual(runner.check_agree(folders), [])
            seen, errors = runner.check_look({"similarity": [0.99, 1], "min_entropy": 2}, folders)
            self.assertEqual(errors, [])
            self.assertAlmostEqual(seen["new"]["similarity"], 1)
            runner.png.write(folders["new"] / "window.png", 320, 160, 3, bytes(320 * 160 * 3))
            _, errors = runner.check_look({"similarity": [0.5, 1], "min_entropy": 2, "luminance": [0.1, 0.9]}, folders)
            self.assertEqual([error.split()[0] for error in errors], ["luminance", "similarity", "entropy"])
            (folders["new"] / "steps.txt").write_text("".join(f"{step} car={step * 3 + step // 150}\n" for step in range(200)))
            self.assertIn("step 150", runner.check_agree(folders)[0])
            (folders["new"] / "steps.txt").write_text("60 car=180\n")
            self.assertIn("Only 1 steps", runner.check_agree(folders)[0])

    def test_the_autopilot_drives_until_something_happens(self):
        runs = [{"polls": 100, "drive": True, "until": "results"}, {"polls": 4, "buttons": ["A"]}]
        script, polls = runner.validate(dict(self.scenario, input=runs, speed=16))
        self.assertEqual(polls, 104)
        self.assertEqual(script.splitlines()[1:], ["100 0 0 0 1 1", "4 32768 0 0 0 0"])
        self.assertTrue(script.startswith("WDC_SCENARIO_3 "))
        for bad in ({"speed": 0}, {"speed": 33}, {"input": [dict(runs[0], until="lunch")]}, {"input": [dict(runs[0], drive=1)]},
                    {"input": runs, "draw_distance_at": {"after_polls": 5, "value": 2}}):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                runner.validate(self.scenario | bad)

    def test_host_events_are_known_ordered_and_within_the_input(self):
        self.scenario["host"] = [{"at": 1, "do": "type Todd"}, {"at": self.polls, "do": "race 1 0 3 2"}]
        runner.validate(self.scenario)
        for bad in ([{"at": 0, "do": "enter"}], [{"at": self.polls + 1, "do": "enter"}], [{"at": 1, "do": "shell ls"}],
                    [{"at": 1, "do": "type a\nrace 1 0 3 2"}], [{"at": 5, "do": "enter"}, {"at": 4, "do": "enter"}], "enter"):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                runner.validate({**self.scenario, "host": bad})

    def test_pictures_must_exist_show_something_and_differ(self):
        for bad in ({"count": 0}, {"min_changed": 0.1}, {"count": 1, "min_changed": 2}, {"count": 1, "size": 3}):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                runner.validate({**self.scenario, "expect": {**self.scenario["expect"], "pictures": bad}})
        with tempfile.TemporaryDirectory() as name:
            folder = Path(name)

            def save(number, pixel):
                file = folder / f"{number}.png"
                png.write(file, 128, 128, 3, bytes(value & 255 for y in range(128) for x in range(128) for value in pixel(x, y)))
                os.utime(file, (number, number))
            save(1, lambda x, y: (x * 2, y * 2, x + y))
            save(2, lambda x, y: (255 - x * 2, y * 2, x + y))
            expected = {"count": 2, "min_changed": 0.5}
            self.assertEqual(runner.check_pictures(expected, folder), [])
            self.assertTrue(runner.check_pictures({"count": 1}, folder))
            save(2, lambda x, y: (x * 2, y * 2, x + y))
            self.assertTrue(runner.check_pictures(expected, folder))
            save(2, lambda x, y: (0, 0, 0))
            self.assertTrue(runner.check_pictures({"count": 2}, folder))
            (folder / "2.png").write_bytes(b"not a picture")
            self.assertTrue(runner.check_pictures({"count": 2}, folder))

    def test_menus_can_be_limited_in_time(self):
        expected = {"max_menu_ticks": 300}
        self.assertFalse(runner.evaluate(expected, {**self.native, "menu_ticks": 300}, self.polls, self.log))
        self.assertTrue(runner.evaluate(expected, {**self.native, "menu_ticks": 301}, self.polls, self.log))

    def test_each_port_has_its_own_sequence(self):
        runs = [{"port": 0, "polls": 100, "drive": True}, {"port": 1, "polls": 60, "buttons": ["A"]}, {"port": 1, "polls": 40, "stick": [1, 0]}]
        script, polls = runner.validate(dict(self.scenario, input=runs))
        self.assertEqual(polls, 100)
        self.assertEqual(script.splitlines()[1:], ["0 100 0 0 0 1 0", "1 60 32768 0 0 0 0", "1 40 0 1 0 0 0"])
        self.assertTrue(script.startswith("WDC_SCENARIO_4 "))
        for bad in (runs[1:], runs + [{"port": 1, "polls": 1}], [dict(runs[0], port=4)], [dict(runs[0], port="1")]):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                runner.validate(self.scenario | {"input": bad})

    def test_later_sessions_keep_the_user_data(self):
        later = {"start": self.scenario["start"], "input": self.scenario["input"], "expect": {"files": {"ghosts/*.wdcghost": 1}}}
        pair = [{"session": 1, "race": 1, "measure": "path"}, {"session": 2, "race": 1, "measure": "rival_path"}]
        good = dict(self.scenario, settings={"graphics.json": {"samples": 4}}, then=[later], same=[pair])
        runner.validate(good)
        # Settings are written once, so that a later session starts from what the player saved.
        self.assertEqual(runner.next_session(good, later)["settings"], {})
        self.assertEqual(runner.check_same([pair], [[{"path": 7}], [{"rival_path": 7}]]), [])
        for sessions in ([[{"path": 7}], [{"rival_path": 8}]], [[{"path": 7}], []], [[{}], [{}]]):
            with self.subTest(sessions=sessions):
                self.assertIn("rival_path", runner.check_same([pair], sessions)[0])
        for bad in ({"variants": {"a": {}, "b": {}}}, {"then": [dict(later, speed=2)]}, {"same": [pair[:1]]},
                    {"same": [[pair[0], dict(pair[1], session=3)]]}, {"same": [[pair[0], dict(pair[1], measure="lunch")]]},
                    {"expect": {"files": {"../*": 1}}}, {"expect": {"files": {"/etc/*": 1}}},
                    {"expect": {"files": {"C:/*": 1}}}, {"expect": {"files": {"..\\*": 1}}}):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                runner.validate(good | bad)

    def test_ghosts_can_be_verified_and_raced(self):
        later = {"start": "race", "input": self.scenario["input"], "race_ghost": True, "expect": {"files": {"ghosts/rival-*.wdcghost": 1}}}
        good = dict(self.scenario, verify_ghosts=True, then=[later])
        runner.validate(good)
        self.assertTrue(runner.next_session(good, later)["race_ghost"])
        for bad in ({"verify_ghosts": 1}, {"then": [dict(later, warp="1:0")]}, {"then": [dict(later, race_ghost="x")]}):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                runner.validate(good | bad)

    def test_measured_values_have_a_least_and_a_most(self):
        scenario = copy.deepcopy(self.scenario)
        scenario["expect"].update(min_steps_per_second=27, max_least_resolution=1)
        scenario["expect"]["races"][0].update(max_peak_drift=0.3, min_peak_gear=2, weather=3)
        runner.validate(scenario)
        expected = {"min_steps_per_second": 27, "max_least_resolution": 1,
                    "races": [{"max_peak_drift": 0.3, "min_peak_gear": 2, "weather": 3}]}
        good = dict(self.native, steps_per_second=30, least_resolution=1,
                    races=[{"peak_drift": 0.2, "peak_gear": 2, "weather": 3}])
        self.assertEqual(runner.evaluate(expected, good, self.polls, ""), [])
        for key, value in (("steps_per_second", 20), ("least_resolution", 2), ("least_resolution", None)):
            with self.subTest(key=key, value=value):
                self.assertIn(key, runner.evaluate(expected, dict(good, **{key: value}), self.polls, "")[0])
        for key, value in (("peak_drift", 0.4), ("peak_drift", float("nan")), ("peak_gear", 1), ("weather", 0)):
            with self.subTest(key=key, value=value):
                race = dict(good["races"][0], **{key: value})
                self.assertIn(key, runner.evaluate(expected, dict(good, races=[race]), self.polls, "")[0])
        for bad in ("3", float("inf"), True):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                scenario["expect"]["races"][0]["max_peak_drift"] = bad
                runner.validate(scenario)

    def test_a_pause_must_hold_the_simulation_and_end(self):
        scenario = copy.deepcopy(self.scenario)
        wanted = {"pauses": 2, "held_samples": 0, "min_held_frames": 20, "min_resumed_samples": 60}
        scenario["expect"]["races"][0].update(wanted)
        runner.validate(scenario)
        good = {"pauses": 2, "held_samples": 0, "held_frames": 25, "resumed_samples": 60}
        for change in ({}, {"pauses": 1}, {"held_samples": 1}, {"held_frames": 19}, {"resumed_samples": 59}):
            with self.subTest(change=change):
                observed = dict(self.native, races=[{**good, **change}])
                errors = runner.evaluate({"races": [wanted]}, observed, self.polls, "")
                self.assertEqual(len(errors), len(change), errors)
        scenario["expect"]["races"][0]["pauses"] = "2"
        with self.assertRaises(ValueError):
            runner.validate(scenario)

    def test_race_visits_are_ordered_and_exact(self):
        practice, arcade = {"mode": 8}, {"mode": 3}
        expected = {"races": [practice, arcade]}
        for observed in ([arcade, practice], [practice], [practice, arcade, practice]):
            with self.subTest(observed=observed):
                self.assertTrue(runner.evaluate(expected, dict(self.native, races=observed), self.polls, ""))

    def test_ordered_log_requires_a_new_occurrence_after_the_menu(self):
        expected = {"log_in_order": ["90 Hz", "menu", "90 Hz"]}
        self.assertEqual(runner.evaluate(expected, self.native, self.polls, "90 Hz\nmenu\n90 Hz"), [])
        self.assertIn("Missing ordered", runner.evaluate(expected, self.native, self.polls, "90 Hz\n90 Hz\nmenu")[0])

    def test_live_draw_distance_requires_opt_in_and_observes_both_periods(self):
        scenario = copy.deepcopy(self.scenario)
        scenario["draw_distance_at"] = {"after_polls": 50, "value": 8}
        periods = [{"scale": 1}, {"scale": 8, "min_samples": 50, "min_frame_arena_gap": 16384}]
        scenario["expect"]["races"][0]["draw_distance_periods"] = periods
        script, _ = runner.validate(scenario)
        self.assertTrue(script.splitlines()[0].startswith("WDC_SCENARIO_2 "))
        self.assertTrue(script.splitlines()[0].endswith(" 50 8"))
        scenario["draw_distance_at"]["after_polls"] = self.polls
        with self.assertRaises(ValueError):
            runner.validate(scenario)
        expected = {"races": [{"draw_distance_periods": periods}]}
        race = self.native["races"][0]
        race["draw_distance_periods"] = [{"scale": 1}, {"scale": 8, "samples": 50}]
        self.assertIn("frame_arena_gap", runner.evaluate(expected, self.native, self.polls, "")[0])
        race["draw_distance_periods"][1]["frame_arena_gap"] = 32768
        self.assertEqual(runner.evaluate(expected, self.native, self.polls, ""), [])
        race["draw_distance_periods"].reverse()
        self.assertIn("period 1", runner.evaluate(expected, self.native, self.polls, "")[0])


if __name__ == "__main__":
    unittest.main()
