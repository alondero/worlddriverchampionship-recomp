# Renderer experiments

What is left of the prototype that first drew races above 30 fps. The port has its own
implementation now ([rendering](../../docs/rendering.md#races-at-the-displays-rate)); compare
its races with
[`tools/compare_race_traces.py`](../../docs/runtime-verification.md#compare-frame-rates).
The [prototype PR](https://github.com/alondero/worlddriverchampionship-recomp/pull/61) records the
original experiments, controls and measurements.

These tools stay for RT64, BOSS and presentation work. The builders make disposable copies
of pinned sources under `build/` and never touch a player build.

| File | Purpose |
| --- | --- |
| `xpresent.py` | Counts the presents of an X11 window and samples a crop for changes |
| `compare_captures.py`, `capture_present.py` | Compare a region of two runs' captured frames |
| `present_audit.py`, `present_latency.py`, `swap_timing.py` | Check and summarize recorded swaps |
| `rt64_profile.py`, `worker_profile.py`, `worker_samples.h` | RT64 phase timers and a sampled graphics worker |
| `fast_hash.py`, `fast_hash_build.py`, `test_fast_hash.py` | Texture hashing experiments |
| `benchmark_boss_avx2.py` | BOSS replay with other compiler flags |
| `test_context.py`, `test_pose.py`, `test_async_log.py` | Checks of the guest context copy, pose math and log |

On X11, run the observer on the same display as the game and provide its window ID.

```sh
python3 tools/render_split_prototype/xpresent.py "$window" --warmup 2 --seconds 10 --crop 280 180 280 128
```

Pixmap completions count presents. The optional crop samples moving scenery
asynchronously and reports changes per elapsed sampling second. For native
Gamescope WSI, preserve the session environment and use WAYLAND_DEBUG=client
to collect wp_presentation_feedback.presented timestamps and discarded
events for the game surface. Exclude startup and report the observation
window, interval percentiles, resolution and track.
