# Timing reference

What drives the game's clock, and which logic follows seconds and which follows
counts. Read this before changing a rate, or anything called once per sample,
frame or retrace. `src/race_timebase.h` names the addresses.
[Rendering](../rendering.md) covers drawing and the options above 30 fps.

## Four units

| Unit | Is | Stock rate | Begins |
| --- | --- | --- | --- |
| Input sample | one reading of the pads, stamped with the seconds it stands for | 60 Hz in menus, 30 Hz in a race | the input worker, `func_8002C500` |
| Simulation step | the race's response to one sample it took while not held | one per sample | `func_8000A5A0`, counted at `8007E530` |
| Render frame | one run of `func_8000C560` (race) or `func_8004E950` (menus) | at most 30 Hz | the game thread's dispatcher |
| Presentation slot | a retrace at which a finished picture can appear | 60 Hz, every second one used | `func_800013DC` |

Seconds belong to samples. A sample is worth 1/60 or 1/30 second because the
worker was started that way, not because that much time was measured. A frame
takes every sample that waits, so a late frame runs more steps, not longer ones.

## From a retrace to a picture

1. The VI thread sends `wake_retrace` to the worker at every retrace.
2. The worker leaves out as many of them as its divider says (0 or 1), then stamps
   and fills the next of eight snapshots, calls the sample callback, and only
   then counts it as waiting. It holds the ring's lock meanwhile.
3. The frame waits until a sample waits, one retrace at a time.
4. It takes samples until none is left. For each, the race looks at the pause and
   replay controls, runs the countdown, the pause menu and the result texts, and,
   unless held, one step. The screen's fade moves for every sample, held or not.
5. Track animations advance once, by the sum of the steps' seconds.
6. It draws, submits one graphics task, and swaps. The swap waits for the display
   processor, wakes the worker with `wake_read_early` so that the pads are already being
   read when the retrace comes, waits for a retrace, hands over the picture, and
   waits for another.

The two waits of step 6 and the divider each hold a race at 30 fps on their own.

## Start and end of the worker

`func_8002CB0C` sets the ring, the step, the divider and all eight snapshots,
and then starts the thread. The ROM starts it before the snapshots; see
[startup ordering](runtime.md#input-worker-startup-ordering). The step never changes while
a worker runs. `func_8002CD34` takes both of the worker's locks before it destroys the
thread, so the worker is never stopped within a sample.

## When time is lost

With eight samples waiting, the worker skips the new one without stamping it. The
clock then stands still, so the next sample is again worth one step. A stall
loses one step of game time for each skipped sample, and nothing catches up: in a race,
all but the first 8/30 second of a stall is lost.

## What follows seconds

These use the sample's length and keep their speed at any sample rate, apart
from the integrator's error:

- race and lap clocks, the countdown, the ending's movement;
- the cars' physics, four quarter steps for a player and one whole step for others (see
  [below](#two-steps-for-each-stock-sample) for native 60 fps);
- distances, speeds, the Doppler effect, track and texture animations;
- the camera's flights and timed keys, the menu's car preview;
- repeats of a held stick in the menus.

## Two steps for each stock sample

Native 60 fps takes two race steps for each stock sample. `race_steps` tells them apart:
an even count is the first, an odd one the second. Together they do the work of one stock
sample in the stock order, so every car goes exactly where it goes at 30 fps when the
controls match:

| Step | Work |
| --- | --- |
| First | notes the cars' places, race clocks, driver controls, nearby walls, two physics steps; the computer drivers and their cars' whole step |
| Second | two physics steps, car contacts, speed, gates, distance, places, laps |
| Both | cameras, wheels, the cars' poses for the picture |

The physics steps are the stock 1/120 s, not 1/240 s. A smaller step rounds and
integrates differently, and the difference grows over a lap. Clocks and speeds use the
stock sample's seconds for the same reason. The countdown lets the cars go at the start of
the same stock sample.

A computer's car takes its one stock step of 1/30 s in the first. The picture then shows it
half way between its old place and the new one, and at the new one after the second.

## What counts samples

At another sample rate these change speed unless they are corrected. Native 60 fps
corrects them, with `src/game_framerate.cpp`:

| Logic | Counts | Source | At native 60 fps |
| --- | --- | --- | --- |
| Wheel rotation | 1/60 s of turning a sample | `game_wheels.cpp` | corrected |
| Brake light | stays 3 samples | `game_input.cpp` | corrected |
| Chase camera's direction | a quarter of the way a sample | `game_camera_follow.cpp` | corrected |
| Wrong-way sign | waits 32 samples, then flashes | `game_race_hud.cpp` | corrected |
| Driver controls | steering, gear changes, brakes, and the engine's revs in neutral and while the clutch slips, by the sample | `game_drivetrain.cpp`, `game_engine.cpp` | corrected: every second sample |
| Brake glow | heats and cools by the sample | `game_car_motion.cpp` | corrected: every second sample |
| Smoke | puffs live 32 samples, and drift and grow by the sample | `game_tire_marks.cpp` | corrected: every second sample |
| Tire marks | a piece every 6 samples | `game_tire_marks.cpp` | corrected: every second sample |
| Computer drivers | plans, steering in for 110, catching up after 900, stuck check every 128, tries of 120, 0.1 m of lane a sample, no torque every 32nd | `game_drivers.cpp` | corrected: every second sample |
| Fades | a level a sample | `game_race_frame.cpp` | corrected: every second sample |
| Gearbox choice at the start | blinks by the sample | `game_race_frame.cpp` | corrected: every second sample |
| Replay views | 600 samples a chosen view, 480 a view where the track has no cameras; the stick turns the camera 0.5 rad a sample | `game_replay_controls.cpp`, `game_scene_camera.cpp` | corrected |
| Slow motion | 0 to 6 samples left out after each one | `game_replay_controls.cpp` | same speed, in steps half as long |
| Replay and ghost recordings | one input a stock sample | `game_replay_controls.cpp` | corrected: the first step records or plays, the second repeats it, so either rate plays a recording of the other |
| Result pages | scrolling and page times | `game_race_results.cpp` | corrected: every second sample |

Demo scenes stay at 30 Hz with the option on, because their recordings need it.

The menus always take 60 samples a second, so their sample counts are not affected.

## What counts something else

| Counts | Logic |
| --- | --- |
| Pictures, corrected at native 60 fps with `counts_frame` | rev needle's movement, the flash of a target speed, credits pages and their song, frames that clear the whole picture, the pause menu's blinking answer, the title page's wait for a demo, the time between two plays of a course sound |
| Worker rounds | rumble pulses and their length ([rumble effects](system.md#rumble-effects)) |
| Events | gear shifts, gates and laps, contacts, the choice of nearby walls |

At native 60 fps rumble counts every second round. The frames that clear the whole
picture stay one for each buffer.

## Checks

- `wdc_startup_rom` checks the step, the divider and the order of the start.
- `wdc_rom_oracle` and `wdc_recovered_rom` compare the worker, the frames and the
  swap with the original functions, including the order of their calls.
- `wdc_framerate_rom` checks the corrections and the swap's waits.
- `wdc_native_60` needs no ROM. It compares the two steps of a stock sample with one
  stock step: the countdown, a computer's car, recordings, ghosts and the rev needle.
- `scenarios/race-pause-exit.json` drives, pauses, resumes, pauses again and leaves
  for the menu. It fails if the race steps while held or does not go on after.
