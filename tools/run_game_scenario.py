"""Run a bounded controller scenario against a built WDC player and local USA ROM."""
import argparse
import concurrent.futures
import contextlib
import hashlib
import json
import math
import os
from pathlib import Path, PurePosixPath, PureWindowsPath
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))  # also when imported as tools.*
import compare_race_traces
import png


ROOT = Path(__file__).resolve().parents[1]
ROM_NAME = "World Driver Championship (USA).z64"
ROM_SHA256 = "e8e3734c5d2453c3a4bc940862545e2b84bdd65299e432548276fd71bccdfd97"
MAX_BUDGET = 360000
BUTTONS = dict(
    A=0x8000, B=0x4000, Z=0x2000, START=0x1000,
    D_UP=0x0800, D_DOWN=0x0400, D_LEFT=0x0200, D_RIGHT=0x0100,
    L=0x20, R=0x10, C_UP=8, C_DOWN=4, C_LEFT=2, C_RIGHT=1,
)
UNTIL = dict(results=1, menu=2, race=3)  # Until in src/game_scenario.cpp
COUNTS = ("menu_ticks", "graphics_tasks", "presentations")
# What src/scenario_host.cpp does for the mouse, the keyboard and the settings page.
HOST_VERBS = ("type", "backspace", "enter", "orbit", "zoom", "headlights", "brakes", "rev", "showroom", "race", "photo", "replay")
RACE_IDENTITY = ("course", "layout", "car", "mode", "laps")
RACE_EXACT = (*RACE_IDENTITY, "pauses", "held_samples", "held_changes", "watched_cars", "changed_steps", "weather")
# Measured values that may have a least and a most: min_<name> and max_<name>.
RUN_RANGES = ("steps_per_second", "fps", "least_resolution", "peak_resolution")
RACE_RANGES = ("panel_pictures", "mirror_pictures", "peak_gear", "map_points", "peak_speed", "peak_drift",
               "least_view_angle", "peak_view_angle", "distance", "rival_distance", "start_sample", "launch_time", "launch_speed",
               "peak_wall_impact", "rumble_low", "rumble_high", "rumble_left", "rumble_right", "wheel_force", "held_feedback", "sparks", "wall_hits", "car_hits", "exhaust_pops", "spray", "rain_drops", "mod_cars", "mod_props", "mark_strips", "mark_pieces", "hottest_brake", "rival_displacement", "second_view_nodes", "total_ms", "best_lap_ms", "rival_total_ms", "path", "rival_path", "early_path", "rival_early_path", "repeated_steps")
DISTANCE_PERIOD_MINIMA = ("min_samples", "min_frame_arena_gap", "min_secondary_frame_arena_gap")


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"))


def write_json(path, value):
    path.write_text(json.dumps(value, indent=2, allow_nan=False) + "\n", encoding="utf-8")


def fields(value, allowed, label):
    if not isinstance(value, dict) or value.keys() - set(allowed):
        raise ValueError(f"{label} must be an object with keys from {', '.join(allowed)}")


def integer(value, minimum, maximum, label):
    if type(value) is not int or not minimum <= value <= maximum:
        raise ValueError(f"{label} must be an integer from {minimum} to {maximum}")
    return value


def number(value, minimum, maximum, label):
    if type(value) not in (int, float) or not minimum <= value <= maximum or not math.isfinite(value):
        raise ValueError(f"{label} must be a finite number from {minimum} to {maximum}")
    return value


def limits(names):
    return [f"{end}_{name}" for name in names for end in ("min", "max")]


def check_limits(entry, names):
    for key in limits(names):
        if key in entry:
            number(entry[key], -1e9, 1e9, key)


def check_settings(settings):
    if not isinstance(settings, dict) or any(
        not re.fullmatch(r"[a-zA-Z0-9_-]+\.json", name) or not isinstance(value, dict)
        for name, value in settings.items()
    ):
        raise ValueError("settings must map JSON basenames to configuration objects")


def validate(scenario):
    fields(scenario, ("schema", "name", "warp", "warp_at", "start", "max_vis", "input",
                      "draw_distance_at", "drs_target_ms", "speed", "settings", "texture_packs", "test_car", "compare", "variants", "routes", "agree", "look", "order", "then", "same", "host", "verify_ghosts", "race_ghost", "expect"), "scenario")
    if "drs_target_ms" in scenario:
        number(scenario["drs_target_ms"], 0.01, 1000, "drs_target_ms")
    integer(scenario.get("speed", 1), 1, 32, "speed")
    integer(scenario.get("schema"), 1, 1, "schema")
    name = scenario.get("name")
    if not isinstance(name, str) or not re.fullmatch(r"[a-zA-Z0-9_-]{1,64}", name):
        raise ValueError("name must be 1–64 letters, digits, hyphens or underscores")
    start = scenario.get("start", "race")
    if start not in ("boot", "menu", "race"):
        raise ValueError("start must be boot, menu or race")
    max_vis = integer(scenario.get("max_vis", 1800), 1, MAX_BUDGET, "max_vis")
    for key in ("warp", "warp_at"):
        if key in scenario and (not isinstance(scenario[key], str) or not scenario[key]):
            raise ValueError(f"{key} must be a nonempty string accepted by WDC's warp parser")

    runs = scenario.get("input")
    if not isinstance(runs, list) or not runs:
        raise ValueError("input must be a nonempty list of controller runs")
    driven = any(isinstance(run, dict) and {"drive", "until"} & run.keys() for run in runs)
    several = any(isinstance(run, dict) and "port" in run for run in runs)
    lines = [f"WDC_SCENARIO_{4 if several else 3 if driven else 1} {start} {max_vis}"]
    totals = [0] * 4  # of each port; the first one's end is the scenario's
    for run in runs:
        fields(run, ("port", "polls", "buttons", "stick", "drive", "until"), "input run")
        port = integer(run.get("port", 0), 0, 3, "port")
        count = integer(run.get("polls"), 1, max_vis, "input polls")
        keys = run.get("buttons", [])
        if (not isinstance(keys, list) or any(not isinstance(key, str) or key not in BUTTONS for key in keys)
                or len(keys) != len(set(keys))):
            raise ValueError("buttons must be distinct N64 button names from " + ", ".join(BUTTONS))
        axes = run.get("stick", [0, 0])
        if not isinstance(axes, list) or len(axes) != 2:
            raise ValueError("stick must be [x, y]")
        x, y = (number(axis, -1, 1, "stick axis") for axis in axes)
        until = run.get("until")
        if type(run.get("drive", False)) is not bool or (until is not None and until not in UNTIL):
            raise ValueError("drive must be true or false, and until one of " + ", ".join(UNTIL))
        lines.append((f"{port} " if several else "") + f"{count} {sum(BUTTONS[key] for key in keys)} {x} {y}"
                     + (f" {int(run.get('drive', False))} {UNTIL.get(until, 0)}" if driven or several else ""))
        totals[port] += count
    polls = totals[0]
    if polls == 0 or polls < max(totals):
        raise ValueError("port 0 needs input for as long as any other port")
    if polls >= max_vis:
        raise ValueError("max_vis must allow time for input polls and the final dispatcher update")
    if "draw_distance_at" in scenario:
        if driven or several:
            raise ValueError("draw_distance_at cannot be used with drive, until or port")
        change = scenario["draw_distance_at"]
        fields(change, ("after_polls", "value"), "draw_distance_at")
        after = integer(change.get("after_polls"), 1, polls - 1, "after_polls")
        distance = integer(change.get("value"), 1, 16, "draw distance")
        if 8 < distance < 16:
            raise ValueError("draw distance must be 1 through 8, or 16 for Unlimited")
        lines[0] = f"WDC_SCENARIO_2 {start} {max_vis} {after} {distance}"

    host = scenario.get("host", [])
    if not isinstance(host, list) or (host and scenario.get("then")):
        raise ValueError("host must be a list, and cannot be used with then")
    for event in host:
        fields(event, ("at", "do"), "host")
        integer(event.get("at"), 1, polls, "at of a host entry")
        if not isinstance(event.get("do"), str) or not re.fullmatch(r"[ -~]{1,200}", event["do"]) or event["do"].split()[:1] not in [[verb] for verb in HOST_VERBS]:
            raise ValueError("do must be one line that starts with one of " + ", ".join(HOST_VERBS))
    if [event["at"] for event in host] != sorted(event["at"] for event in host):
        raise ValueError("host entries must be in order")

    if type(scenario.get("verify_ghosts", False)) is not bool or (scenario.get("verify_ghosts") and "variants" in scenario):
        raise ValueError("verify_ghosts must be true or false, and cannot be used with variants")

    settings = scenario.get("settings", {})
    check_settings(settings)

    packs = scenario.get("texture_packs", {})
    if not isinstance(packs, dict):
        raise ValueError("texture_packs must map pack names to textures")
    for name, textures in packs.items():
        if not re.fullmatch(r"[a-zA-Z0-9_-]{1,64}", name) or not isinstance(textures, dict) or not textures:
            raise ValueError("a texture pack needs a plain name and at least one texture")
        for texture, color in textures.items():
            if not re.fullmatch(r"[0-9a-f]{16}", texture) or not isinstance(color, list) or len(color) != 3:
                raise ValueError("a pack's textures map a 16-digit hash to [red, green, blue]")
            for channel in color:
                integer(channel, 0, 255, "texture color")

    for car in scenario.get("test_car", []):
        integer(car, 0, 34, "test_car")

    if "compare" in scenario:
        compare = scenario["compare"]
        fields(compare, ("settings", "region", "min_changed", "max_changed"), "compare")
        check_settings(compare.get("settings"))
        region = compare.get("region", [0, 0, 1, 1])
        if not isinstance(region, list) or len(region) != 4:
            raise ValueError("compare region must be [left, top, right, bottom]")
        left, top, right, bottom = (number(edge, 0, 1, "compare region edge") for edge in region)
        if left >= right or top >= bottom or not {"min_changed", "max_changed"} & compare.keys():
            raise ValueError("compare needs a region with an area, and min_changed or max_changed")
        for key in ("min_changed", "max_changed"):
            if key in compare:
                number(compare[key], 0, 1, key)

    variants = scenario.get("variants", {})
    if not isinstance(variants, dict) or any(not re.fullmatch(r"[a-zA-Z0-9_-]{1,32}", name) for name in variants):
        raise ValueError("variants must map plain names to settings")
    for changes in variants.values():
        check_settings(changes)
    orders = scenario.get("order", [])
    if not isinstance(orders, list) or (orders and not variants) or (variants and "compare" in scenario):
        raise ValueError("order needs variants, which cannot be used with compare")
    for order in orders:
        fields(order, ("measure", "rising", "by"), "order")
        number(order.get("by"), 0, 1e9, "by")
        rising = order.get("rising")
        if (order.get("measure") not in RACE_RANGES or not isinstance(rising, list) or len(rising) < 2
                or any(not isinstance(name, str) or name not in variants for name in rising)):
            raise ValueError("order needs a measure of a race and two or more variants, the least first")

    routes = scenario.get("routes", {})
    if (not isinstance(routes, dict) or any(not re.fullmatch(r"[a-zA-Z0-9_-]{1,32}", name) for name in routes)
            or (routes and (len(variants) < 2 or orders or "warp" in scenario))):
        raise ValueError("routes must map plain names to routes, and need two or more variants without warp or order")
    for route in routes.values():
        fields(route, ("warp", "settings"), "route")
        if not isinstance(route.get("warp"), str) or not route["warp"]:
            raise ValueError("a route needs a warp")
        check_settings(route.get("settings", {}))
    if type(scenario.get("agree", False)) is not bool or (scenario.get("agree") and len(variants) < 2):
        raise ValueError("agree must be true or false, and needs two or more variants")
    if "look" in scenario:
        look = scenario["look"]
        fields(look, ("luminance", "min_entropy", "similarity"), "look")
        if not look or not variants or ("similarity" in look and len(variants) < 2):
            raise ValueError("look needs a measure and variants, and similarity two of them")
        for key, most in (("luminance", 1), ("similarity", 1)):
            if key in look:
                if not isinstance(look[key], list) or len(look[key]) != 2:
                    raise ValueError(f"{key} must be [least, most]")
                for value in look[key]:
                    number(value, 0, most, key)
        number(look.get("min_entropy", 0), 0, 8, "min_entropy")

    later = scenario.get("then", [])
    if not isinstance(later, list) or (later and {"variants", "compare"} & scenario.keys()):
        raise ValueError("then must be a list of sessions, and cannot be used with variants or compare")
    for session in later:
        fields(session, ("warp", "warp_at", "start", "input", "settings", "race_ghost", "expect"), "then")
        if type(session.get("race_ghost", False)) is not bool or ("race_ghost" in session and "warp" in session):
            raise ValueError("race_ghost must be true or false, and cannot be used with warp")
        validate(next_session(scenario, session))
    pairs = scenario.get("same", [])
    if not isinstance(pairs, list) or any(not isinstance(pair, list) or len(pair) != 2 for pair in pairs):
        raise ValueError("same must be a list of pairs of measures")
    for measured in (one for pair in pairs for one in pair):
        fields(measured, ("session", "race", "measure"), "same")
        integer(measured.get("session"), 1, 1 + len(later), "session")
        integer(measured.get("race"), 1, 100, "race")
        if measured.get("measure") not in RACE_RANGES:
            raise ValueError("same needs measures of a race: " + ", ".join(RACE_RANGES))

    expect = scenario.get("expect")
    fields(expect, ("max_menu_ticks", *(f"min_{key}" for key in COUNTS), *limits(RUN_RANGES), "races", "files", "pictures", "log_contains", "log_excludes", "log_in_order"),
           "expect")
    check_limits(expect, RUN_RANGES)
    if not expect:
        raise ValueError("expect must assert at least one game outcome")
    if "max_menu_ticks" in expect:
        integer(expect["max_menu_ticks"], 1, 2**32 - 1, "max_menu_ticks")
    for key in COUNTS:
        if f"min_{key}" in expect:
            integer(expect[f"min_{key}"], 1, 2**32 - 1, f"min_{key}")
    if "races" in expect:
        if not isinstance(expect["races"], list):
            raise ValueError("races must be an ordered list")
        for entry in expect["races"]:
            fields(entry, (*RACE_EXACT, "min_samples", "min_displacement",
                        "min_held_frames", "min_resumed_samples",
                        "min_peak_visibility_list_count", "min_peak_visibility_filled_slots",
                        "min_frame_arena_gap", "min_secondary_frame_arena_gap",
                        *limits(RACE_RANGES), "draw_distance_periods"), "race expectation")
            check_limits(entry, RACE_RANGES)
            if not entry:
                raise ValueError("each expected race must have at least one assertion")
            for key in (*RACE_EXACT, "min_samples", "min_held_frames", "min_resumed_samples",
                            "min_peak_visibility_list_count", "min_peak_visibility_filled_slots",
                            "min_frame_arena_gap", "min_secondary_frame_arena_gap"):
                if key in entry:
                    integer(entry[key], 0, 2**32 - 1, key)
            if "min_displacement" in entry:
                number(entry["min_displacement"], 0, 1e20, "min_displacement")
            if "draw_distance_periods" in entry:
                periods = entry["draw_distance_periods"]
                if not isinstance(periods, list) or not periods or "draw_distance_at" not in scenario:
                    raise ValueError("draw_distance_periods requires an ordered list and draw_distance_at")
                for period in periods:
                    fields(period, ("scale", *DISTANCE_PERIOD_MINIMA), "draw distance period")
                    scale = integer(period.get("scale"), 1, 64, "draw distance scale")
                    if 8 < scale < 64:
                        raise ValueError("draw distance scale must be 1 through 8, or 64 for Unlimited")
                    for key in DISTANCE_PERIOD_MINIMA:
                        if key in period:
                            integer(period[key], 0, 2**32 - 1, key)
    for pattern, count in expect.get("files", {}).items():
        # The same on every system: neither kind of path may leave the folder.
        if any(path.anchor or ".." in path.parts for path in (PurePosixPath(pattern), PureWindowsPath(pattern))):
            raise ValueError("files must lie in the user data folder")
        integer(count, 0, 10000, "number of files")
    if "pictures" in expect:
        pictures = expect["pictures"]
        fields(pictures, ("count", "min_changed"), "pictures")
        integer(pictures.get("count"), 1, 100, "count of pictures")
        number(pictures.get("min_changed", 0), 0, 1, "min_changed of pictures")
    for key in ("log_contains", "log_excludes", "log_in_order"):
        if key in expect and (not isinstance(expect[key], list) or not expect[key]
                              or any(not isinstance(marker, str) or not marker for marker in expect[key])):
            raise ValueError(f"{key} must be a nonempty list of nonempty strings")
    return "\n".join(lines) + "\n", polls


def evaluate(expected, native, polls, log):
    errors = []
    if type(native) is not dict or native.get("schema") != 1 or native.get("input_polls") != polls:
        return ["Missing or invalid native result, or replay did not consume every input poll"]

    def minimum(observed, key, threshold, label):
        value = observed.get(key)
        if type(value) not in (int, float) or not threshold <= value < float("inf"):
            errors.append(f"{label}: expected at least {threshold}, observed {value}")

    def maximum(observed, key, threshold, label):
        value = observed.get(key)
        if type(value) not in (int, float) or not float("-inf") < value <= threshold:
            errors.append(f"{label}: expected at most {threshold}, observed {value}")

    def check_distance_periods(wanted, observed, label):
        if not isinstance(observed, list) or len(observed) != len(wanted):
            errors.append(f"{label}: expected {len(wanted)} draw distance periods, observed {observed}")
            return
        for index, (expected_period, period) in enumerate(zip(wanted, observed), 1):
            period_label = f"{label} draw distance period {index}"
            if not isinstance(period, dict) or period.get("scale") != expected_period["scale"]:
                errors.append(f"{period_label}: expected scale {expected_period['scale']}, observed {period}")
                continue
            for key in DISTANCE_PERIOD_MINIMA:
                if key in expected_period:
                    minimum(period, key[4:], expected_period[key], f"{period_label} {key[4:]}")

    for key in COUNTS:
        if f"min_{key}" in expected:
            minimum(native, key, expected[f"min_{key}"], key)
    if "max_menu_ticks" in expected:
        maximum(native, "menu_ticks", expected["max_menu_ticks"], "menu_ticks")
    for key in RUN_RANGES:
        if f"min_{key}" in expected:
            minimum(native, key, expected[f"min_{key}"], key)
        if f"max_{key}" in expected:
            maximum(native, key, expected[f"max_{key}"], key)
    if "races" in expected:
        races = native.get("races")
        if not isinstance(races, list) or len(races) != len(expected["races"]):
            errors.append(f"Expected {len(expected['races'])} race visits, observed {races}")
        else:
            for index, (wanted, observed) in enumerate(zip(expected["races"], races), 1):
                if not isinstance(observed, dict):
                    errors.append(f"Race {index} was malformed: {observed}")
                    continue
                for key, value in wanted.items():
                    if key.startswith("min_"):
                        minimum(observed, key[4:], value, f"Race {index} {key[4:]}")
                    elif key.startswith("max_"):
                        maximum(observed, key[4:], value, f"Race {index} {key[4:]}")
                    elif key == "draw_distance_periods":
                        check_distance_periods(value, observed.get(key), f"Race {index}")
                    elif observed.get(key) != value:
                        errors.append(f"Race {index} {key}: expected {value}, observed {observed.get(key)}")
    for marker in expected.get("log_contains", []):
        if marker not in log:
            errors.append(f"Missing player log marker {marker!r}")
    for marker in expected.get("log_excludes", []):
        if marker in log:
            errors.append(f"Unwanted player log marker {marker!r}")
    cursor = 0
    for marker in expected.get("log_in_order", []):
        match = log.find(marker, cursor)
        if match == -1:
            errors.append(f"Missing ordered player log marker {marker!r} after offset {cursor}")
            break
        cursor = match + len(marker)
    return errors


def file_hash(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def window_capture(pid):
    """The command that writes the player's window to window.png."""
    if os.name == "nt":
        return ["powershell.exe", "-NoProfile", "-File", str(ROOT / "tools" / "capture-window.ps1"),
                "-ProcessId", str(pid), "-Output", "window.png"]
    # The whole X screen, which must hold only this player: see own_screen.
    # Always color, and the same bytes for the same picture.
    return ["import", "-window", "root", "-define", "png:exclude-chunks=date,time", "PNG24:window.png"]


@contextlib.contextmanager
def own_screen(size, env):
    """`env` for a player that has a virtual X screen of `size` to itself, or `env` as it is without a size."""
    if not size:
        yield env
        return
    reader, writer = os.pipe()
    server = subprocess.Popen(["Xvfb", "-displayfd", str(writer), "-screen", "0", size + "x24", "-nolisten", "tcp"],
                              pass_fds=(writer,), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    os.close(writer)
    try:
        with os.fdopen(reader) as number:
            display = number.readline().strip()
        if not display:
            raise OSError("Xvfb did not start")
        yield env | {"DISPLAY": ":" + display}
    finally:
        server.terminate()
        server.wait()


def settled_capture(command, work, output, deadline, env=None, pause=1.0, equal=3, tries=40):
    """Captures until `equal` ones in a row are the same: the game stands still by now, but a
    slow graphics card may still owe pictures. Keeps the last one. What is wrong."""
    seen, alike = None, 0
    for _ in range(tries):
        try:
            result = subprocess.run(command, cwd=work, env=env, stdout=output, stderr=subprocess.STDOUT,
                                    timeout=min(10, max(0.01, deadline - time.monotonic())))
        except subprocess.TimeoutExpired:
            return ["Window capture exceeded its timeout"]
        if result.returncode or not (work / "window.png").is_file():
            return ["Window capture failed. See player.log"]
        now = (work / "window.png").read_bytes()
        alike = alike + 1 if now == seen else 1
        seen = now
        if alike == equal:
            return []
        time.sleep(pause)
    return ["The picture never settled for a capture"]


def launch_with_capture(command, work, env, output, timeout):
    deadline = time.monotonic() + timeout
    errors = []
    with subprocess.Popen(command, cwd=work, env=env, stdout=output, stderr=subprocess.STDOUT) as player:
        try:
            while player.poll() is None and not (work / "scenario-native.json").is_file():
                if time.monotonic() >= deadline:
                    raise subprocess.TimeoutExpired(command, timeout)
                time.sleep(0.05)
            if player.poll() is None:
                errors += settled_capture(window_capture(player.pid), work, output, deadline, env)
                (work / "capture.done").touch()
            elif player.returncode == 0:
                errors.append("Player exited before the window could be captured")
            return player.wait(timeout=max(0.01, deadline - time.monotonic())), errors
        finally:
            if player.poll() is None:
                player.kill()


def verify_ghosts(args, profile):
    """Every ghost of a run must be true, and no copy with another time may pass. What is wrong."""
    program = args.verifier.resolve(strict=True)

    def verdict(file):
        return subprocess.run([program, "--rom", args.rom.resolve(), file], cwd=profile, capture_output=True, text=True, timeout=args.timeout)

    errors = []
    ghosts = sorted((profile / "ghosts").glob("*.wdcghost"))
    for ghost in ghosts:
        result = verdict(ghost)
        if result.returncode != 0 or "verified: " not in result.stdout:
            errors.append(f"{ghost.name} was not verified ({result.returncode}): {result.stdout}{result.stderr}")
        content = ghost.read_bytes()
        last = content.index(b",", content.index(b'"total_ms":')) - 1
        changed = bytearray(content)
        changed[last] = ord("1") if changed[last] != ord("1") else ord("2")
        # As it is, and with a checksum that fits, so that only the race can tell.
        for name, file, code in (("changed", bytes(changed), 2),
                                 ("forged", bytes(changed[:-32]) + hashlib.sha256(changed[:-32]).digest(), 1)):
            copy = profile.parent / f"{name}.wdcghost"
            copy.write_bytes(file)
            result = verdict(copy)
            if result.returncode != code:
                errors.append(f"A {name} {ghost.name} gave {result.returncode} instead of {code}: {result.stdout}{result.stderr}")
    return errors if ghosts else ["There is no ghost to verify"]


def check_pictures(expected, folder):
    """Photo mode's exports in their order: PNG files with something on them, each another than the last."""
    files = sorted(folder.glob("*.png"), key=lambda file: (file.stat().st_mtime_ns, file.name))
    if len(files) != expected["count"]:
        return [f"Expected {expected['count']} pictures, found {len(files)}"]
    errors, last = [], None
    for file in files:
        try:
            width, height, channels, pixels = png.read(file)
        except (ValueError, zlib.error, struct.error) as error:
            errors.append(f"{file.name}: {error}")
            continue
        colors = {pixels[at:at + channels] for at in range(0, len(pixels), channels * 97)}
        if width < 64 or height < 64 or len(colors) < 64:
            errors.append(f"{file.name} is {width}x{height} with {len(colors)} colors, so nothing is on it")
        if last:
            share = png.changed_share(last, file)
            if share < expected.get("min_changed", 0):
                errors.append(f"Only {share:.2%} of {file.name} differs from {last.name}, expected at least {expected['min_changed']:.2%}")
        last = file
    return errors


def play(args, scenario, script, polls, work, capture, data=None):
    """One run of the player in `work`, from a copy of the user data in `data`. Its errors, and what a report says of the run."""
    player, rom = args.exe.resolve(strict=True), args.rom.resolve(strict=True)
    profile = work / "build/user-data"
    ghost = None
    if scenario.get("race_ghost"):  # with nothing but the ghost file
        ghost = next((data / "ghosts").glob("*.wdcghost"), None)
        if not ghost:
            return ["There is no ghost to race"], {"races": None}
        data = None
    if data:
        shutil.copytree(data, profile)
    else:
        profile.mkdir(parents=True)
    write_json(work / "scenario.json", scenario)
    (work / "input.txt").write_text(script, encoding="ascii")
    # Without a rate the player keeps 30 fps, so a run does not depend on the monitor.
    settings = ({} if data else {"graphics.json": {"version": 2}}) | scenario.get("settings", {})
    for name, value in settings.items():
        write_json(profile / name, value)
    for name, textures in scenario.get("texture_packs", {}).items():
        folder = profile / "texture-packs" / name
        folder.mkdir(parents=True)
        for texture, color in textures.items():
            png.write(folder / f"{texture}.png", 4, 4, 3, bytes(color) * 16)
    if scenario.get("test_car"):
        import mod_sdk
        cars = [text for car in scenario["test_car"] for text in ("--car", str(car))]
        if mod_sdk.main(["make-test-car", str(profile / "mods" / "test-car"), *cars]):
            raise ValueError("the test car could not be made")
    managed = {"WDC_SCENARIO_INPUT": "input.txt", "WDC_RENDER_STATS": "1", "WDC_AUDIO_STATS": "1"}
    if scenario.get("host"):
        (work / "host.txt").write_text("".join(f"{event['at']} {event['do']}\n" for event in scenario["host"]), encoding="ascii")
        managed["WDC_SCENARIO_HOST"] = "host.txt"
    if capture:
        managed["WDC_SCENARIO_CAPTURE"] = "1"
    if args.trace:
        managed["WDC_SCENARIO_TRACE"] = "."
    if args.dump_textures:
        managed["WDC_DUMP_TEXTURES"] = "1"
    if args.display_hz:
        managed["WDC_DISPLAY_HZ"] = args.display_hz
    for field, key in (("warp", "WDC_WARP"), ("warp_at", "WDC_WARP_AT"), ("drs_target_ms", "WDC_TEST_DRS_TARGET_MS"), ("speed", "WDC_TEST_SPEED")):
        if field in scenario:
            managed[key] = str(scenario[field])
    # The fresh CWD isolates user data. Clear inherited WDC overrides so
    # unrelated checkpoints, captures and debug rates cannot affect this run.
    env = {key: value for key, value in os.environ.items() if not key.upper().startswith("WDC_")}
    env.update(managed)
    command = [str(player), str(rom)] + (["--race-ghost", str(ghost)] if ghost else [])
    facts = dict(command=command, environment=managed, returncode=None)
    errors = []
    log_path = work / "player.log"
    try:
        with log_path.open("wb") as output, own_screen(args.screen, env) as env:
            if capture:
                code, capture_errors = launch_with_capture(command, work, env, output, args.timeout)
                errors.extend(capture_errors)
            else:
                code = subprocess.run(command, cwd=work, env=env, stdout=output,
                                      stderr=subprocess.STDOUT, timeout=args.timeout).returncode
        facts["returncode"] = code
        if code:
            errors.append(f"Player exited {code}. See player.log")
        else:
            native = read_json(work / "scenario-native.json")
            facts["races"] = native.get("races") if isinstance(native, dict) else None
            errors.extend(evaluate(scenario["expect"], native, polls, log_path.read_text(errors="replace")))
            for pattern, count in scenario["expect"].get("files", {}).items():
                found = len(list(profile.glob(pattern)))
                if found != count:
                    errors.append(f"{pattern}: expected {count} files, found {found}")
            if "pictures" in scenario["expect"]:
                errors.extend(check_pictures(scenario["expect"]["pictures"], profile / "screenshots"))
            if scenario.get("verify_ghosts"):
                errors.extend(verify_ghosts(args, profile))
    except subprocess.TimeoutExpired:
        errors.append(f"Player exceeded the {args.timeout:g}s wall-clock timeout")
    except (OSError, ValueError) as error:
        errors.append(str(error))
    return errors, facts


def next_session(scenario, session):
    """A later run of the player on the same user data. Settings that it does not name stay as they are."""
    same = {key: scenario[key] for key in ("schema", "name", "max_vis", "speed") if key in scenario}
    return same | {"settings": {}} | session


def play_on(args, scenario, work):
    """The sessions after the first, each in its own folder with the user data that the last one left."""
    errors, played, data = [], [], work / "build/user-data"
    for number, session in enumerate(scenario["then"], 2):
        following = next_session(scenario, session)
        script, polls = validate(following)
        folder = work / f"session-{number}"
        folder.mkdir()
        found, facts = play(args, following, script, polls, folder, args.capture, data)
        played.append(facts)
        errors += [f"Session {number}: {error}" for error in found]
        if errors:
            break
        data = folder / "build/user-data"
    return errors, played


def check_same(pairs, sessions):
    """`sessions` holds the races of each session."""
    errors = []
    for pair in pairs:
        values = []
        for one in pair:
            races = sessions[one["session"] - 1]
            values.append(races[one["race"] - 1].get(one["measure"]) if len(races) >= one["race"] else None)
        if values[0] is None or values[0] != values[1]:
            errors.append("Not the same: " + " and ".join(
                f"{one['measure']} of race {one['race']} in session {one['session']} ({value})" for one, value in zip(pair, values)))
    return errors


def with_settings(scenario, changes):
    """The same run, once, with these settings on top of its own."""
    other = {key: value for key, value in scenario.items() if key not in ("compare", "variants", "routes", "agree", "look", "order")}
    other["settings"] = {name: dict(value) for name, value in scenario.get("settings", {}).items()}
    for name, value in changes.items():
        other["settings"][name] = {"version": 2} | other["settings"].get(name, {}) | value
    return other


def check_order(orders, races):
    """`races` holds the first race of each variant. Every step up must be at least `by`."""
    errors = []
    for order in orders:
        measured = [(name, races[name].get(order["measure"])) for name in order["rising"]]
        for (low, least), (high, most) in zip(measured, measured[1:]):
            if not all(type(value) in (int, float) for value in (least, most)) or not most - least >= order["by"]:
                errors.append(f"{order['measure']}: {high} ({most}) must be at least {order['by']} over {low} ({least})")
    return errors


def compared(scenario):
    """The same run with the settings of `compare`, asserting only that it gets to its end."""
    other = with_settings(scenario, scenario["compare"]["settings"])
    other["expect"] = {"min_presentations": 1}
    return other


def play_variants(args, scenario, script, polls, work):
    """Every variant must meet `expect` on every route, and then `order`, `agree` and `look` between them."""
    routes = scenario.get("routes") or {"": {}}
    runs = {f"{route}-{name}" if route else name: (route, name) for route in routes for name in scenario["variants"]}
    look = scenario.get("look", {})

    def one(run):
        route, name = runs[run]
        folder = work / run
        folder.mkdir()
        where = with_settings(scenario, routes[route].get("settings", {}))
        if "warp" in routes[route]:
            where["warp"] = routes[route]["warp"]
        return play(args, with_settings(where, scenario["variants"][name]), script, polls, folder, args.capture or bool(look))

    args.trace = args.trace or scenario.get("agree", False)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        played = dict(zip(runs, pool.map(one, runs)))
    errors = [f"{name}: {error}" for name, (found, _) in played.items() for error in found]
    races = {name: facts["races"][0] for name, (_, facts) in played.items() if facts.get("races")}
    if not errors:
        errors = check_order(scenario.get("order", []), races) if len(races) == len(played) else ["A variant ran no race"]
    for route in routes if not errors else ():
        folders = {name: work / run for run, (on, name) in runs.items() if on == route}
        found = check_agree(folders) if scenario.get("agree") else []
        if look:
            seen, wrong = check_look(look, folders)
            found += wrong
            for name, facts in seen.items():
                played[folders[name].name][1]["look"] = facts
        errors += [f"{route}: {error}" if route else error for error in found]
    return errors, {"variants": {name: facts for name, (_, facts) in played.items()}}


def check_agree(folders, least=60):
    """The steps of the race must be the same in every folder as in the first."""
    (first, start), *others = folders.items()
    errors, steps = [], compare_race_traces.read(start)
    for name, folder in others:
        common, differs = compare_race_traces.compare(steps, compare_race_traces.read(folder))
        errors += [f"{part} of {name} differs from {first} from step {at[1]} of race {at[0] + 1}" for part, at in differs.items()]
        if len(common) < least:
            errors.append(f"Only {len(common)} steps of {name} can be compared with {first}, expected at least {least}")
    return errors


def check_look(look, folders):
    """Measures of each folder's capture, and what is wrong with them. Similarity is to the first."""
    errors, seen, first = [], {}, None
    for name, folder in folders.items():
        grey = png.grey(folder / "window.png")
        facts = seen[name] = {"luminance": png.luminance(grey), "entropy": png.entropy(grey)}
        if first is None:
            first = grey
        elif "similarity" in look:
            facts["similarity"] = png.similarity(first, grey)
        for key in ("luminance", "similarity"):
            if key in look and key in facts and not look[key][0] <= facts[key] <= look[key][1]:
                errors.append(f"{key} of {name} is {facts[key]:.3f}, expected {look[key][0]} to {look[key][1]}")
        if facts["entropy"] < look.get("min_entropy", 0):
            errors.append(f"entropy of {name} is {facts['entropy']:.2f} bits, expected at least {look['min_entropy']}")
    return seen, errors


def check_change(compare, first, second):
    share = png.changed_share(first, second, compare.get("region", (0, 0, 1, 1)))
    errors = []
    if share < compare.get("min_changed", 0):
        errors.append(f"Only {share:.2%} of the region changed, expected at least {compare['min_changed']:.2%}")
    if share > compare.get("max_changed", 1):
        errors.append(f"{share:.2%} of the region changed, expected at most {compare['max_changed']:.2%}")
    return share, errors


def run(args):
    scenario = read_json(args.scenario)
    if args.slow > 1 and isinstance(scenario, dict) and type(scenario.get("max_vis", 1800)) is int:
        scenario["max_vis"] = min(MAX_BUDGET, scenario.get("max_vis", 1800) * args.slow)
    script, polls = validate(scenario)
    if file_hash(args.rom.resolve(strict=True)) != ROM_SHA256:
        raise ValueError(f"Expected the verified USA big-endian ROM at {args.rom}")
    player_hash = file_hash(args.exe.resolve(strict=True))
    number(args.timeout, 1, 900, "timeout")
    compare = scenario.get("compare")
    if (compare or "look" in scenario) and not can_capture(args.screen):
        raise ValueError("compare and look need captures: " + CAPTURE_NEEDS)

    args.artifacts_dir.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix=scenario["name"] + "-", dir=args.artifacts_dir.resolve()))
    print(f"Scenario evidence in {work}", flush=True)
    variants = scenario.get("variants")
    if variants:
        errors, facts = play_variants(args, scenario, script, polls, work)
    else:
        errors, facts = play(args, scenario, script, polls, work, args.capture or bool(compare))
    if scenario.get("then") and not errors:
        errors, facts["then"] = play_on(args, scenario, work)
        if not errors:
            errors = check_same(scenario.get("same", []), [facts["races"]] + [later["races"] for later in facts["then"]])
    report = dict(schema=1, player_sha256=player_hash, rom_sha256=ROM_SHA256,
                  timeout_seconds=args.timeout, result="failed") | facts
    if compare and not errors:
        other = work / "compare"
        other.mkdir()
        other_errors, report["compare"] = play(args, compared(scenario), script, polls, other, True)
        errors.extend("Compared run: " + error for error in other_errors)
        if not errors:
            report["compare"]["changed_share"], errors = check_change(compare, work / "window.png", other / "window.png")

    report["errors"] = errors
    if not errors:
        report["result"] = "passed"
    write_json(work / "scenario-result.json", report)
    for error in errors:
        print(error, file=sys.stderr)
    print(f"{scenario['name']}: {report['result']}")
    return int(bool(errors))


CAPTURE_NEEDS = "a Windows desktop, or ImageMagick's import and an X display or --screen"


def can_capture(screen=None):
    return os.name == "nt" or bool(shutil.which("import") and (screen or os.environ.get("DISPLAY")))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scenario", type=Path)
    executable = "worlddriverchampionship_modern" + (".exe" if os.name == "nt" else "")
    parser.add_argument("--exe", type=Path, default=ROOT / "build" / executable)
    parser.add_argument("--verifier", type=Path, default=ROOT / "build-headless" / ("wdc_verify_ghost" + (".exe" if os.name == "nt" else "")),
                        help="the program that checks the ghosts of a run (verify_ghosts)")
    parser.add_argument("--rom", type=Path, default=ROOT / ROM_NAME)
    parser.add_argument("--artifacts-dir", type=Path, default=ROOT / "artifacts" / "scenarios")
    parser.add_argument("--timeout", type=float, default=60, help="wall-clock backstop in seconds")
    parser.add_argument("--trace", action="store_true",
                        help="record every race step and picture for tools/compare_race_traces.py")
    parser.add_argument("--display-hz", metavar="RATE",
                        help="pictures a second in races, such as 144 or 60000/1001, instead of the setting")
    parser.add_argument("--capture", action="store_true", help="capture the player window after replay (Windows desktop, or ImageMagick under xvfb-run)")
    parser.add_argument("--dump-textures", action="store_true",
                        help="save every texture the run draws, for tools/texture_pack.py")
    parser.add_argument("--jobs", type=int, default=1, metavar="COUNT",
                        help="play this many of a scenario's variants at the same time")
    parser.add_argument("--slow", type=int, default=1, metavar="TIMES",
                        help="multiply the scenario's VI budget, for a software renderer")
    parser.add_argument("--screen", metavar="WIDTHxHEIGHT",
                        help="give each player a virtual X screen of this size to itself (needs Xvfb; default with --jobs: 1280x720)")
    args = parser.parse_args()
    if args.screen and not re.fullmatch(r"[1-9]\d{2,3}x[1-9]\d{2,3}", args.screen):
        parser.error("--screen must be a size such as 1280x720")
    if args.jobs > 1 and os.name != "nt" and not args.screen:
        args.screen = "1280x720"  # on one screen they would hide each other from the captures
    if args.screen and (os.name == "nt" or not shutil.which("Xvfb")):
        parser.error("--screen, and --jobs on Linux, need Xvfb")
    if args.capture and not can_capture(args.screen):
        parser.error("--capture needs " + CAPTURE_NEEDS)
    try:
        return run(args)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
