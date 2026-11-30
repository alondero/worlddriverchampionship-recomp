"""Benchmark the regular Release player on a fixed eight-car Arcade replay."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import random
import statistics
import subprocess
import sys
import time
import uuid


WARP = "2:0:arcade:3"
ROM_SHA = "e8e3734c5d2453c3a4bc940862545e2b84bdd65299e432548276fd71bccdfd97"
INPUT = "WDC_SCENARIO_1 checkpoint 12000\n5000 32768 0 0\n"
LIMITS = {"bank_cpu_ms": 1.0, "display_p95_pct": 10.0, "device_gpu_p99_pct": 3.0}
WINDOWS = os.name == "nt"


def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def save(path, data):
    path.write_text(json.dumps(data, indent=2, allow_nan=False) + "\n", encoding="utf-8")


def load(path):
    return json.loads(path.read_text(encoding="utf-8"))


def percentile(values, q):
    if not values or any(not math.isfinite(value) or value < 0 for value in values):
        raise ValueError("Missing or invalid timing observations")
    return sorted(values)[math.ceil(q * len(values)) - 1]


def present_summary(path, window):
    start, end, hz = window_bounds(window)
    swaps, deliveries = [], []
    queue_gpu = {field: [] for field in ("MsGPUTime", "MsGPUBusy", "MsGPUWait")}
    chains, modes = set(), set()
    with path.open(newline="", encoding="utf-8-sig") as source:
        for row in csv.DictReader(source):
            if int(row["ProcessID"]) != window["pid"] or row["PresentRuntime"] != "DXGI":
                continue
            submit = int(row["TimeInQPC"])
            display = row["MsUntilDisplayed"]
            if display != "NA":
                shown = submit + round(float(display) * hz / 1000)
                if start <= shown < end:
                    deliveries.append(shown)
                    chains.add(row["SwapChainAddress"])
                    modes.add(row["PresentMode"])
            if start <= submit < end:
                swaps.append(submit)
                chains.add(row["SwapChainAddress"])
                for field, values in queue_gpu.items():
                    if row[field] != "NA":
                        values.append(float(row[field]))
    if len(chains) != 1 or len(deliveries) < 2 or len(set(deliveries)) != len(deliveries):
        raise ValueError("Expected unique display completions from a single DXGI swap chain")
    deliveries.sort()
    intervals = [(b - a) * 1000 / hz for a, b in zip(deliveries, deliveries[1:])]
    return {
        "api_presents": len(swaps),
        "displayed_frames": len(deliveries),
        "present_modes": sorted(modes),
        "display_p95_ms": percentile(intervals, .95),
        "display_p99_ms": percentile(intervals, .99),
        "etw_gpu_p99_ms": percentile(queue_gpu["MsGPUTime"], .99),
        "etw_gpu_busy_p99_ms": percentile(queue_gpu["MsGPUBusy"], .99),
        "etw_gpu_wait_p99_ms": percentile(queue_gpu["MsGPUWait"], .99),
        "etw_gpu_observations": len(queue_gpu["MsGPUTime"]),
    }


def window_bounds(window):
    # Schema 1 captures used QPC-specific keys. Schema 2 also supports Linux.
    keys = ("begin", "end", "clock_hz") if "clock" in window else ("begin_qpc", "end_qpc", "qpc_hz")
    return tuple(window[key] for key in keys)


def pixmap_summary(path, window):
    if window["clock"] != "monotonic":
        raise ValueError("Expected the X11 Present monotonic clock")
    start, end, _ = window_bounds(window)
    shown = [stamp for stamp in load(path)["completed_us"] if start <= stamp * 1000 < end]
    intervals = [(b - a) / 1e3 for a, b in zip(shown, shown[1:])]
    if len(shown) < 2 or len(set(shown)) != len(shown):
        raise ValueError("Missing or duplicate X11 pixmap completions in the timed window")
    if not window["api_presents"]:
        raise ValueError("No successful RT64 presents in the timed window")
    return {"api_presents": window["api_presents"], "pixmap_completions": len(shown),
            "display_p95_ms": percentile(intervals, .95), "display_p99_ms": percentile(intervals, .99)}


def summarize(path, rate, policy, resolution):
    window = load(path / "race-benchmark.json")
    launch = load(path / "build" / "user-data" / "last-launch.json")
    graphics = launch["graphics"]
    if (window["samples"] != 900 or window["end_sample"] - window["first_sample"] != 900
            or window["warmup_seconds"] < 10 or not window["groups"]
            or window["end_poll"] <= window["first_poll"]):
        raise ValueError("Expected a 10-second warmup and exactly 900 measured samples")
    if (graphics["rate"] != rate or graphics["resolution"] != resolution
            or graphics["interpolate_races"] != bool(rate) or launch["pid"] != window["pid"]):
        raise ValueError("Player launch settings do not match the benchmark")
    threads = window["threads"]
    if (not any(entry["id"] == window["game_thread"] for entry in threads)
            or not any(entry["name"] == "Gfx Thread" for entry in threads)):
        raise ValueError("Missing CPU accounting for the game or graphics thread")
    draws, groups = window["intermediate_draws"], window["interpolated_groups"]
    if (rate and (not draws or not groups)) or (not rate and (draws or groups)):
        raise ValueError("Observed draws do not match configured presentation mode")
    capture, restore = window["capture"], window["restore"]
    if capture["calls"] != groups or restore["calls"] != draws:
        raise ValueError("Owned-image phase counts do not match interpolation")
    if any(phase["tracked_calls"] != (phase["calls"] if policy == "dirty" else 0)
           for phase in (capture, restore)):
        raise ValueError("Render bank did not retain the requested policy")
    work = window["workloads"]
    start, end, hz = window_bounds(window)
    if any(not start <= stamp < end or device <= 0
           for stamp, device, _ in work):
        raise ValueError("Invalid RT64 device timestamps")
    seconds = (end - start) / hz
    presentation = (pixmap_summary(path / "xpresent.json", window) if window.get("clock") == "monotonic"
                    else present_summary(path / "present.csv", window))
    return {
        "revision": launch["revision"], "rate": rate, "policy": policy,
        "resolution": resolution, "seconds": seconds,
        "samples": window["samples"], "first_sample": window["first_sample"],
        "first_poll": window["first_poll"], "end_poll": window["end_poll"],
        "groups": window["groups"], "interpolated_groups": groups, "intermediate_draws": draws,
        "explicit_admissions": window["explicit_admissions"], "retrace_admissions": window["retrace_admissions"],
        "bank_cpu_ms_per_group": (capture["cpu_ms"] + restore["cpu_ms"]) / groups if groups else None,
        "bank_wall_ms_per_group": (capture["wall_ms"] + restore["wall_ms"]) / groups if groups else None,
        "bank_bytes_per_group": (capture["copied_bytes"] + restore["copied_bytes"]) / groups if groups else None,
        "device_gpu_p99_ms": percentile([device for _, device, _ in work], .99),
        "device_gpu_observations": len(work),
        "workload_fence_p99_ms": percentile([fence for _, _, fence in work], .99),
        "game_graphics_fence_wall_ms": window["graphics_fence"]["wall_ms"],
        "game_graphics_fence_cpu_ms": window["graphics_fence"]["cpu_ms"],
        **presentation,
    }


def environment():
    return {name: value for name, value in os.environ.items() if not name.upper().startswith("WDC_")}


def profile(path, rate, resolution):
    config = path / "build" / "user-data"
    config.mkdir(parents=True)
    save(config / "graphics.json", {
        "version": 2, "rate": rate, "resolution": resolution, "interpolate_races": bool(rate),
    })


def seed(args, slot):
    path = args.output / "seed"
    profile(path, 0, 1)
    script = path / "input.txt"
    script.write_text(INPUT, encoding="ascii")
    env = dict(environment(), WDC_WARP=WARP, WDC_RACE_BENCHMARK="full",
               WDC_SCENARIO_INPUT=str(script), WDC_STATE_SAVE=str(slot), WDC_STATE_SAVE_DELAY="110")
    if not WINDOWS:
        env["SDL_VIDEODRIVER"] = "x11"
    with (path / "player.log").open("wb") as log:
        result = subprocess.run([args.exe, args.rom], cwd=path, env=env,
                                stdout=log, stderr=subprocess.STDOUT, timeout=args.timeout)
    if result.returncode or not slot.is_file():
        raise RuntimeError(f"Checkpoint creation failed. See {path / 'player.log'}")


def collect_xpresent(path, game, timeout):
    from xpresent import observe

    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline and game.poll() is None:
        result = subprocess.run(["xdotool", "search", "--onlyvisible", "--pid", str(game.pid)],
                                capture_output=True, text=True, timeout=3)
        windows = result.stdout.split()
        if len(windows) == 1:
            modes, completed, _ = observe(int(windows[0]), deadline - time.monotonic(), 0, None,
                                          finished=lambda: game.poll() is not None)
            save(path / "xpresent.json", {"completed_us": completed, "modes": modes})
            game.wait(timeout=1)
            return
        time.sleep(0.1)
    raise RuntimeError(f"No visible X11 player window. See {path / 'player.log'}")


def collect_presentmon(args, path, game):
    session = f"wdc-{uuid.uuid4()}"
    with (path / "present.log").open("wb") as log:
        trace = subprocess.Popen([
            args.presentmon, "--session_name", session, "--process_id", str(game.pid),
            "--qpc_time", "--no_console_stats", "--no_track_input", "--output_file", path / "present.csv",
        ], cwd=path, stdout=log, stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            game.wait(timeout=args.timeout)
        finally:
            try:
                if trace.poll() is None:
                    # Stop the named ETW session and let the recorder close its CSV.
                    subprocess.run([args.presentmon, "--session_name", session, "--terminate_existing_session"],
                                   stdout=log, stderr=subprocess.STDOUT, timeout=10,
                                   creationflags=subprocess.CREATE_NO_WINDOW, check=True)
                trace.wait(timeout=10)
            finally:
                if trace.poll() is None:
                    trace.kill()
                    trace.wait(timeout=10)
        if trace.returncode:
            raise RuntimeError(f"PresentMon failed. See {path / 'present.log'}")


def run(args, label, rate, policy, resolution=1):
    path = args.output / label
    profile(path, rate, resolution)
    script = path / "input.txt"
    script.write_text(INPUT, encoding="ascii")
    env = dict(environment(), WDC_WARP=WARP, WDC_RACE_BENCHMARK=policy,
               WDC_STATE_LOAD=str(args.output / "arcade.wstate"), WDC_STATE_LOAD_DELAY="110",
               WDC_SCENARIO_INPUT=str(script))
    if not WINDOWS:
        env["SDL_VIDEODRIVER"] = "x11"
    with (path / "player.log").open("wb") as game_log:
        with subprocess.Popen([args.exe, args.rom], cwd=path, env=env,
                              stdout=game_log, stderr=subprocess.STDOUT) as game:
            try:
                if WINDOWS:
                    collect_presentmon(args, path, game)
                else:
                    collect_xpresent(path, game, args.timeout)
            finally:
                if game.poll() is None:
                    game.kill()
        if game.returncode:
            raise RuntimeError(f"Player failed. See {path / 'player.log'}")
    result = summarize(path, rate, policy, resolution)
    save(path / "summary.json", result)
    delivered = (f"{result['displayed_frames']} displayed" if WINDOWS
                 else f"{result['pixmap_completions']} X11 pixmaps")
    print(f"{label}  {result['seconds']:.2f}s  {result['intermediate_draws']} extra draws  "
          f"{result['api_presents']} presents  {delivered}  "
          f"p95 display {result['display_p95_ms']:.2f} ms  p99 GPU {result['device_gpu_p99_ms']:.3f} ms",
          flush=True)
    return result


def differences(a, b):
    return {
        "bank_cpu_ms": a["bank_cpu_ms_per_group"] - b["bank_cpu_ms_per_group"],
        "display_p95_pct": 100 * (1 - b["display_p95_ms"] / a["display_p95_ms"]),
        "device_gpu_p99_pct": 100 * (b["device_gpu_p99_ms"] / a["device_gpu_p99_ms"] - 1),
    }


def compare_pairs(pairs):
    diffs = [differences(a, b) for a, b in pairs]
    rng = random.Random(105)
    resampled = [rng.choices(diffs, k=len(diffs)) for _ in range(10000)]
    summary = {}
    for key in LIMITS:
        means = sorted(statistics.mean(row[key] for row in pair) for pair in resampled)
        summary[key] = {"mean": statistics.mean(row[key] for row in diffs),
                        "ci95": [means[249], means[9749]]}
    passes = (summary["bank_cpu_ms"]["mean"] >= LIMITS["bank_cpu_ms"]
              and summary["bank_cpu_ms"]["ci95"][0] > 0
              and summary["display_p95_pct"]["mean"] >= LIMITS["display_p95_pct"]
              and summary["display_p95_pct"]["ci95"][0] > 0
              and summary["device_gpu_p99_pct"]["mean"] <= LIMITS["device_gpu_p99_pct"])
    return {"pair_differences": diffs, "estimates": summary, "timing_gate_passed": passes}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("exe", "rom", "output"):
        parser.add_argument(f"--{name}", type=lambda value: Path(value).resolve(), required=True)
    parser.add_argument("--presentmon", type=lambda value: Path(value).resolve(), required=WINDOWS)
    phases = ("aa", "ab", "sweep") if WINDOWS else ("baseline", "sweep")
    parser.add_argument("--phase", choices=phases, default=phases[0])
    parser.add_argument("--timeout", type=int, default=120)
    args = parser.parse_args()
    if not WINDOWS and not sys.platform.startswith("linux"):
        parser.error("Expected Windows D3D12 or Linux X11/Vulkan")
    if sha(args.rom) != ROM_SHA:
        parser.error("Expected the USA ROM recorded in rom-analysis.toml")
    slot = args.output / "arcade.wstate"
    inputs = {"exe_sha256": sha(args.exe), "rom_sha256": ROM_SHA, "controller_input": INPUT, "warp": WARP}
    if WINDOWS:
        host = subprocess.check_output([
            "powershell.exe", "-NoProfile", "-Command",
            "@{cpu=@(Get-CimInstance Win32_Processor | Select-Object -ExpandProperty Name);"
            "gpu=@(Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion,"
            "CurrentRefreshRate,CurrentHorizontalResolution,CurrentVerticalResolution);"
            "os=(Get-CimInstance Win32_OperatingSystem).Version} | ConvertTo-Json -Compress -Depth 4",
        ], text=True)
        inputs.update(api="D3D12", host=json.loads(host), presentmon_sha256=sha(args.presentmon))
    else:
        inputs.update(api="Vulkan", host=list(os.uname()), display=os.environ.get("DISPLAY"))
    if args.phase in ("aa", "baseline"):
        args.output.mkdir(parents=True)
        seed(args, slot)
        save(args.output / "manifest.json", {**inputs, "checkpoint_sha256": sha(slot)})
        if args.phase == "baseline":
            save(args.output / "baseline.json", {
                "original": [run(args, "original", 0, "full")],
                "interpolated": [run(args, "interpolated", 120, "full")], "repeatable": False,
            })
            return
        original = [run(args, f"original-{i}", 0, "full") for i in range(1, 3)]
        trials = [run(args, f"aa-{i}", 120, "full") for i in range(1, 5)]
        variation = [differences(a, b) for a, b in zip(trials[::2], trials[1::2])]
        repeatable = all(abs(row[key]) < margin for row in variation for key, margin in LIMITS.items())
        save(args.output / "aa.json", {"original": original, "interpolated": trials,
                                      "pair_differences": variation, "repeatable": repeatable})
        print(f"A/A repeatability gate: {'pass' if repeatable else 'fail'}")
        return
    manifest = load(args.output / "manifest.json")
    if manifest != {**inputs, "checkpoint_sha256": sha(slot)}:
        parser.error("The executable, ROM, checkpoint, replay and trace collector must match the A/A suite")
    baseline = load(args.output / ("aa.json" if WINDOWS else "baseline.json"))
    if args.phase == "sweep":
        sweep = {str(rate): [reference, *(run(args, f"sweep-{rate}-{scale}", rate, "full", scale)
                    for scale in (2, 4))] for rate, reference in [
                        (0, baseline["original"][0]), (120, baseline["interpolated"][0])]}
        save(args.output / "sweep.json", sweep)
        return
    if not baseline["repeatable"]:
        parser.error("A/A variation exceeded a qualification threshold")
    pairs = []
    for index in range(1, 9):
        order = ("full", "dirty") if index % 2 else ("dirty", "full")
        results = {policy: run(args, f"ab-{index}-{policy}", 120, policy) for policy in order}
        pairs.append((results["full"], results["dirty"]))
    save(args.output / "ab.json", compare_pairs(pairs))


if __name__ == "__main__":
    main()
