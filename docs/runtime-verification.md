# Runtime verification

Use a built player and a verified local USA ROM to exercise the affected
route. Each scenario launches the ordinary executable with an isolated
profile, drives controller 1, and checks the game's reported outcome.

## Run a scenario

1. Build the current worktree using [Building](../BUILDING.md). For C++-only
   changes in an already generated checkout, rebuild with
   `cmake --build build --target worlddriverchampionship_modern`.
2. Run the nearest scenario or make one for the behavior under test.

   ```sh
   python -B tools/run_game_scenario.py scenarios/practice-drive.json
   python -B tools/run_game_scenario.py scenarios/race-physics.json
   python -B tools/run_game_scenario.py scenarios/menu-to-practice.json
   python -B tools/run_game_scenario.py scenarios/race-transition.json
   python -B tools/run_game_scenario.py scenarios/race-pause-exit.json
   python -B tools/run_game_scenario.py scenarios/warp-exit-restart.json
   python -B tools/run_game_scenario.py scenarios/track10-draw-unlimited.json
   python -B tools/run_game_scenario.py scenarios/les-gets-live-draw-distance.json
   python -B tools/run_game_scenario.py scenarios/new-zealand-arcade-unlimited.json
   python -B tools/run_game_scenario.py scenarios/lisbon-full-detail.json
   python -B tools/run_game_scenario.py scenarios/photo-mode-and-replay-rewind.json
   python -B tools/run_game_scenario.py scenarios/render3d-sweep.json --jobs 2
   python -B tools/run_game_scenario.py scenarios/render3d-views.json --jobs 2
   python -B tools/run_game_scenario.py scenarios/render3d-texture-pack.json --capture
   ```

   Practice Drive waits at the start, holds A, releases it, and asserts that
   the Hawaii practice race simulates and the player moves. Race Physics
   accelerates, steers both ways, brakes and holds full lock. Compare
   the reported `displacement` with the baseline's, 289.12. It repeats to about
   0.01, because input polls and simulation samples can shift by one. Track 10 Draw
   Unlimited exercises the bounded Unlimited draw-distance regression route.
   New Zealand Arcade Unlimited checks race loading and simulation with a
   full grid and the enlarged primary draw arena.
   Lisbon Full Detail drives with Unlimited and full detail and checks the
   enlarged packet arenas.
   Menu to Practice
   drives a normal boot, car selection, and the Quick Race menus into Hawaii
   Practice Laps. Race Transition enters a second layout in Arcade mode and
   observes the 90 Hz presentation target. Warp Exit Restart
   exits a warped Hawaii Arcade race through the pause menu, starts another
   race from the Arcade menu, and checks that both visits present at 90 Hz.
   Render3d Sweep drives five courses with the Classic and the Modern renderer. The race's steps must be the same, and
   the pictures must have light, detail and a likeness to each other. It needs captures.
   Race Pause Exit drives a practice race, pauses, resumes, drives on, pauses
   again and leaves for the menu. It checks that no step runs while the race is
   held and that they go on afterwards.
   Les Gets Live Draw Distance applies 8× through the desktop settings path
   while driving and checks simulation progress and both packet arenas before
   and after the change. Use `--rom PATH` for a local dump
   outside this checkout and `--exe PATH` for a non-default build. Windowed
   scenarios require a graphics session.
3. Inspect the printed directory under `artifacts/scenarios/`. It contains the
   scenario, compiled input, player log, the [desktop launch record](debugging.md#last-desktop-launch) under
   `build/user-data`, native observations, and pass/fail
   report with executable and ROM SHA-256 hashes. A missing result, mismatch,
   crash, or timeout fails the run. For a behavior change, run the same route on
   the baseline and the changed build when that comparison establishes the fix.
   Report the command, the observed outcome and the evidence directory.

On Windows, or on Linux with an X display and ImageMagick's `import`, add `--capture` to save `window.png` from the spawned player's
window after replay. Inspect the image for the intended state and GPU output.
The game stands still after the last poll, and the capture waits
until the picture no longer changes, so two runs show the same step. Without a screen, add `--screen 1280x720`, which needs Xvfb. Without a graphics
card too, add `--slow 6` or more, which multiplies the VI budget for the software renderer, and
set `SDL_AUDIODRIVER=dummy` if there is no sound device.

## Compare frame rates

A race must take the same steps at every frame rate. Run it twice with a trace and compare:

```sh
python -B tools/run_game_scenario.py scenarios/race-physics.json --trace
python -B tools/run_game_scenario.py scenarios/race-physics.json --trace --display-hz 144
python -B tools/compare_race_traces.py FIRST_EVIDENCE_DIRECTORY SECOND_EVIDENCE_DIRECTORY
```

`--trace` makes the player write `steps.txt` with checksums of the pads, random numbers,
clocks and every car's place and physics after each step, and `pictures.txt` with the time
that each picture was due and where it showed the first car and camera. `--display-hz` takes a
number or a ratio such as `60000/1001` in place of the setting. Without it and without a rate in the
scenario, the runner uses the original 30 fps, not the player's default. The comparison
names the first step that differs. The replay begins at a fixed step of the race, so the
speed of the computer does not matter. A `-DWDC_HEADLESS=ON` build draws at any rate without
a GPU.

The two rates can only agree with each other. For the original's behaviour, run the
ROM-backed tests as well.

## Online races

Players without a screen race each other on one computer. Build the player with `-DWDC_HEADLESS=ON` in `build-headless`, then:

```bash
python -B -m unittest tests.test_online_eight_drivers tests.test_online_loopback
```

Both take about four minutes and are skipped without that build or the ROM. `WDC_HEADLESS_PLAYER` names another player,
`WDC_ONLINE_KEEP` a directory that keeps the logs, and `WDC_ONLINE_SPEED` how many times as fast the game runs, normally 4.

To set up a race by hand, give every player its own `--data` directory and these variables:

| Variable | Value |
|---|---|
| `WDC_NET` | `host`, `join=ADDRESS:PORT` or `alone`, then any of `name=`, `port=`, `car=0..34`, `manual=0/1`, and for the host `track=1..58`, `laps=`, `weather=0..6`, `contact=0/1`, `computers=0/1`. With `players=N` the host starts when N are ready; those who join are ready at once. Overrides and saves the choices in `online.json` |
| `WDC_NET_CONDITIONS` | `delay=MS,jitter=MS,loss=PERCENT` for everything this player sends |
| `WDC_NET_TEST` | `drive` lets the autopilot drive. `quit` ends the player after the results: exit code 0, or 5 if a repeated step differed. `trace=DIRECTORY` writes `steps.txt`, a checksum for each settled tick, and `online.json`, the results and costs. `cars=N` with `alone` races N people's cars without a network. `repeat=N` goes back N ticks after each and [compares](reference/netplay.md#what-a-step-may-depend-on) |

Set `WDC_TEST_SPEED` the same for all players. The delays count in the game's time.

## Write a scenario

Copy the closest [checked-in scenario](../scenarios) and give it an assertion
that would fail if the intended behavior were missing.

- `start` selects the first input boundary. Use `race` for a ready race,
  `menu` for the ordinary menu dispatcher, or `boot` to include startup
  prompts. Omit `warp` to drive game menus through their normal route.
  `warp` and `warp_at` accept the [developer warp syntax](configuration.md#developer-race-warps).
- Each `input` row applies for the specified number of controller `polls`.
  `buttons` takes N64 names such as `A`, `B`, `START` and `D_DOWN`.
  `stick` takes normalized `[x, y]` in `[-1, 1]`, with positive Y up.
  Missing controls are neutral. Use a neutral row between presses and a final
  neutral row to observe the response. Polls follow the game's controller
  worker cadence, so the same route can need different timing at another
  simulation rate. `max_vis` bounds the game run. `--timeout` bounds wall time.
  `"drive": true` lets an autopilot drive every human player's car, and `until` ends a row before its polls are
  over, at the `results`, the `menu` or a `race`. Both follow the simulation, so a lap repeats exactly.
- `speed` runs the game's clock up to 32 times as fast, through `WDC_TEST_SPEED`. A `WDC_HEADLESS` build,
  given with `--exe`, keeps up at 16; it shows no pictures.
- `then` lists later sessions. Each starts the player again on the user data that the last one left, with its own
  `warp`, `start`, `input`, `settings` and `expect`. `same` lists pairs of `session`, `race` and `measure`, from 1,
  whose values must be equal. With `race_ghost` instead of `warp`, a session starts on empty user data and races the
  ghost file of the one before.
- `verify_ghosts` runs [`wdc_verify_ghost`](reference/leaderboard.md#verification) on every ghost of the first session, and
  on copies with a changed time, which must fail. `--verifier` names another program.
- `settings` seeds JSON files in the fresh profile under `build/user-data`.
  Copy only the settings needed to reproduce the feature. Use the same fixture
  for both sides of a comparison.
- `draw_distance_at` schedules one desktop settings change during a race.
  Set `after_polls` to the number of completed controller reads and `value`
  to 1–8 or 16 for Unlimited. Leave time for simulation and rendering after it.
- `expect.races` asserts the ordered list of race visits. An entry can match
  `course`, `layout`, `car`, `mode` and `laps` against native guest fields.
  The internal course and layout pair can be read from the run report. Warp
  indices refer to the separate 1-based selector and can be checked using the
  loader marker in `expect.log_contains`.
- `min_samples` asserts simulation advancement during a race visit.
  `pauses` is the exact number of times the race was held, and `held_samples` the
  exact number of steps in frames that ran held, normally 0. `min_held_frames` shows
  that a pause lasted. `min_resumed_samples` counts the steps after the first pause
  ended. A confirms in the pause menu, so do not hold it there.
  `min_displacement` asserts peak displacement from its first
  observed position, in guest world units, for a single human player.
  `min_peak_visibility_list_count` asserts the largest visible-section list
  count observed during the visit. `min_peak_visibility_filled_slots` asserts
  the largest number of entries still nonzero after the ROM's frustum culling.
  `min_frame_arena_gap` asserts the smallest observed byte gap between the
  race frame arena's ascending command cursor and descending matrix/packet
  cursor. `min_secondary_frame_arena_gap` does the same for the secondary
  packet arena. These observations are one frame behind the renderer and are
  intended for draw-distance regression scenarios.
  `draw_distance_periods` checks the exact ordered list of distances observed
  in a visit with a scripted setting change. Its `scale` is 1–8 or 64 for
  Unlimited, and each period can require its own samples and arena headroom.
  `min_menu_ticks`, `min_graphics_tasks` and `min_presentations` cover the
  whole run. Presentations count admissions to RT64. Use
  `pictures.txt` for timing and inspect captures for pixel correctness.
- An input run may name its `port`, 0 to 3; without one it is port 0. Each port plays its own
  runs one after the other, and only ports with runs have a controller. Port 0's end is the
  scenario's. With `drive` on port 0 alone every human player is driven.
- Measured values take a least and a most, `min_NAME` and `max_NAME`. For a race visit:
  `panel_pictures` and `mirror_pictures` with the port's panel or a mirror shown, `map_points`,
  `peak_gear`, `peak_speed` (m/s), `peak_drift` (radians between where the car points and
  where it moves), `least_view_angle` and `peak_view_angle` (degrees, half the view's
  height), `distance` and `rival_distance` (metres along the course; the best rival's), and
  `start_sample`, the step in which the cars were let go, and `launch_time`, the seconds for the first
  150 m, `launch_speed` (m/s) there, and `peak_wall_impact` (m/s), the hardest hit against a wall,
  `rival_displacement`, like `displacement` for the second car, `second_view_nodes`, the most things
  that the second player's view drew, `total_ms` and `best_lap_ms` of a finished race, `rival_total_ms` of the second car, and `path` and `rival_path`,
  a checksum of every place where the first and second car were, `rumble_low`, `rumble_high`, `rumble_left`, `rumble_right` and `wheel_force`,
  the strongest feedback for player 1 (0 to 1), and `held_feedback`, the strongest in a pause, `sparks`, `wall_hits`, `car_hits`, `exhaust_pops`, `spray`, `rain_drops` (the most in one view), `mod_cars` and `mod_props` (models of mods, the most in one view), `mark_strips`, `mark_pieces`
  and `hottest_brake` (degrees Celsius) of the [effects](reference/renderer.md#sparks-spray-flames-and-tire-marks), and `early_path` and `rival_early_path`
  for the first 20 seconds only, which do not depend on the step in which the input ends. For the run: `fps`, `steps_per_second`,
  `least_resolution` and `peak_resolution` of dynamic resolution. In a replay, `repeated_steps` counts the steps that ran again after
  going back. Exact numbers are `changed_steps`, those of them that came out otherwise, `watched_cars`, the cars that the view followed,
  and `held_changes`, the looks at a held race whose cars or cameras had changed. `weather` is the exact number of a visit's weather.
- `texture_packs` maps the name of a [texture pack](configuration.md#texture-packs) to its
  textures, each a hash and the one color that replaces it. `--dump-textures` saves what a run draws.
- `test_car` lists [car numbers](modding.md#numbers-of-cars-and-props) that get the model of `tools/mod_sdk.py make-test-car`, as a mod.
- `compare` runs the scenario a second time with other `settings` and compares the two captures:
  `min_changed` and `max_changed` bound the share of pixels of `region` (left, top, right, bottom,
  each 0 to 1) that differ. Keep the car still, as captures of a moving one never match.
- `variants` maps names to `settings` and plays the scenario once with each, and `expect` holds for all.
  `order`, if given, compares their first races: each of `rising` must have a `measure` at least `by` above the one
  before it. `--jobs 3` plays three at a time. On Linux each then has a virtual screen of its own, for
  which Xvfb must be there; `--screen 640x360` sets its size.
- `routes` maps names to a `warp` and, if needed, `settings`, in place of the scenario's own `warp`, and plays every
  variant on each. `agree` asks for the same race steps from all variants of a route. `look` measures each capture:
  mean `luminance` from 0 to 1, `min_entropy` in bits, and `similarity` (SSIM) to the first variant's, which is low for
  another course and 1 for the same picture.
- `drs_target_ms` gives dynamic resolution this many milliseconds for a picture, through
  `WDC_TEST_DRS_TARGET_MS`, to force it down.
- `host` lists what the port takes from a mouse, a keyboard or its settings: `{"at": polls, "do": "orbit 2 -0.6"}`.
  `do` is `type TEXT`, `backspace`, `enter`, `orbit YAW PITCH` (radians), `zoom STEPS`, `headlights`, `brakes`, `rev 0|1`,
  `showroom`, which logs the view of the car, or `race COURSE CAR MODE LAPS`, which starts a race as the Race tab does.
  `photo` takes `open`, `close`, `mode`, `car`, `hud`, `save`, `turn YAW PITCH` (degrees), `zoom STEPS`, `move RIGHT AHEAD RISE`
  and `look CONTROL STEPS`. `replay` takes `watch`, which plays the race so far, and `play`, `step`, `back`, `car`, `seek SAMPLE`,
  `speed INDEX` and `tell`, which logs where it is.
- `expect.max_menu_ticks` bounds the time in the menus.
- `expect.files` maps patterns such as `ghosts/*.wdcghost` to the number of such files in the user data.
- `expect.pictures` is the `count` of photo mode's pictures, and the least share of pixels, `min_changed`, in which each
  differs from the one before. It needs a build that draws.
- `expect.log_excludes` lists markers that must not be in the log.
- `expect.log_in_order` checks markers in sequence. Use repeated markers to
  verify that the same setting took effect again after a transition.

For a manual route or a host settings change, launch with
`./play.ps1 -Warp '1:0:practice'` on Windows. Omit `-Warp` for a normal boot.
Use [controls](controllers.md), [development checkpoints](debugging.md#development-save-states),
and `./tools/capture-window.ps1 -ProcessId PID -Output build/window.png` to
inspect the exact window. The scripted controller operates at the SDK input
boundary, so verify host remapping, physical devices, SDL settings, or rumble
through their own paths. Keep captures and checkpoints in ignored directories.

See the [peer study](reference/runtime-verification-research.md) for the
Lamborghini, AeroGauge, GT64 and THPS64Host workflows that informed this one.
