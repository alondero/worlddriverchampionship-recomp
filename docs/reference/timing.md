# Timing reference

What drives the game's clock, and which logic follows seconds and which follows
counts. Read this before changing a rate, or anything called once per sample,
frame or retrace. `src/race_timebase.h` names the addresses.
[Rendering](../rendering.md#races-at-the-displays-rate) covers drawing above 30 fps.

## Four units

| Unit | Is | Stock rate | Begins |
| --- | --- | --- | --- |
| Input sample | one reading of the pads, stamped with the seconds it stands for | 60 Hz in menus, 30 Hz in a race | the input worker, `input_worker_thread_entry` |
| Simulation step | the race's response to one sample it took while not held | one per sample | `race_simulate_sample`, counted at `race_steps` |
| Render frame | one run of `race_run_frame` (race) or `menu_run_frame` (menus) | at most 30 Hz | the game thread's dispatcher |
| Presentation slot | a retrace at which a finished picture can appear | 60 Hz, every second one used | `framebuffer_swap` |

Seconds belong to samples. A sample is worth 1/60 or 1/30 second because the
worker was started that way, not because that much time was measured. A frame
takes every sample that waits, so a late frame runs more steps, not longer ones.

The port keeps the first two units at every frame rate. The setting changes only how often
the last two happen. The stock rate stays the unit in this page and in the source.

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

## Pictures between two samples

At a display's rate the race frame draws when a picture is due, not when a sample has come:

1. `race_display::next_picture` gives the number of samples to take, mostly none, and how much of
   the last one the picture shows, above 0 and up to 1.
2. For each sample the frame waits until it is there, remembers where everything is, and
   does step 4 above. The order within a sample is the ROM's.
3. Track animations advance to the picture's moment.
4. The race is placed for the picture, drawn, presented when it is due, and restored.
5. If it took a sample, the frame does what follows a drawing: sounds, results, the end.

Everything runs on the game thread, on the game's own RDRAM. While the race is placed, no
other thread reads the fields that change: the worker fills only its ring, and the graphics
task is done before they are put back.

The clock follows the samples' average arrival, so uneven retraces do not reach the screen.
With none waiting for a while, as in a stall, it starts over at the next sample.
Pictures are due a fixed time after the earliest moment they can be begun, which is the
longest recent time that one took to prepare, up to one picture.

## Start and end of the worker

`input_worker_start` sets the ring, the step, the divider and all eight snapshots,
and then starts the thread. The ROM starts it before the snapshots; see
[startup ordering](runtime.md#input-worker-startup-ordering). The step never changes while
a worker runs. `input_worker_end` takes both of the worker's locks before it destroys the
thread, so the worker is never stopped within a sample.

## When time is lost

With eight samples waiting, the worker skips the new one without stamping it. The
clock then stands still, so the next sample is again worth one step. A stall
loses one step of game time for each skipped sample, and nothing catches up: in a race,
all but the first 8/30 second of a stall is lost.

## What follows seconds

These use the sample's length:

- race and lap clocks, the countdown, the ending's movement;
- the cars' physics, four quarter steps for a player and one whole step for others;
- distances, speeds, the Doppler effect, track and texture animations;
- the camera's flights and timed keys, the menu's car preview;
- repeats of a held stick in the menus.

## What counts samples

These would change speed at another sample rate, which is why a race has just the one:

| Logic | Counts | Source |
| --- | --- | --- |
| Wheel rotation | 1/60 s of turning a sample | `game_wheels.cpp` |
| Brake light | stays 3 samples | `game_input.cpp` |
| Chase camera's direction | a quarter of the way a sample | `game_camera_follow.cpp` |
| Wrong-way sign | waits 32 samples, then flashes | `game_race_hud.cpp` |
| Driver controls | steering, gear changes, brakes, and the engine's revs in neutral and while the clutch slips, by the sample | `game_drivetrain.cpp`, `game_engine.cpp` |
| Brake glow | heats and cools by the sample | `game_car_motion.cpp` |
| Smoke | puffs live 32 samples, and drift and grow by the sample | `game_tire_marks.cpp` |
| Tire marks | a piece every 6 samples | `game_tire_marks.cpp` |
| Computer drivers | plans, steering in for 110, catching up after 900, stuck check every 128, tries of 120, 0.1 m of lane a sample, no torque every 32nd | `game_drivers.cpp` |
| Fades | a level a sample | `game_race_frame.cpp` |
| Gearbox choice at the start | blinks by the sample | `game_race_frame.cpp` |
| Replay views | 600 samples a chosen view, 480 a view where the track has no cameras; the stick turns the camera 0.5 rad a sample | `game_replay_controls.cpp`, `game_scene_camera.cpp` |
| Slow motion | 0 to 6 samples left out after each one | `game_replay_controls.cpp` |
| Replay and ghost recordings | one input a sample | `game_replay_controls.cpp` |
| Result pages | scrolling and page times | `game_race_results.cpp` |

## What counts something else

| Counts | Logic |
| --- | --- |
| Pictures, with `counts_picture` the first of a sample | sound requests with their volumes and pitches, the time between two plays of a course sound, the flash of a target speed, the pause menu's and race texts' blinking, the age that hides old tire marks; in the menus, of every second sample: credits pages and their song, fades, the title page's wait for a demo |
| Pictures, scaled with `picture_samples` | the rev needle's movement, the part of the last picture that motion blur keeps |
| Pictures, all of them | frames that clear the whole picture, one for each buffer |
| Worker rounds | rumble pulses and their length ([rumble effects](system.md#rumble-effects)) |
| Events | gear shifts, gates and laps, contacts, the choice of nearby walls |

New code that counts pictures must ask `src/game_framerate.h` too.

## Checks

- `wdc_startup_rom` checks the step, the divider and the order of the start.
- `wdc_rom_oracle` and `wdc_recovered_rom` compare the worker, the frames and the
  swap with the original functions, including the order of their calls.
- `wdc_framerate_rom` checks the swap's waits and what the menus count.
- `wdc_race_clock` runs rates from 31 to 1000 Hz against a simulated worker: 30 samples a
  second, even pictures, and no change of speed on a slow computer.
- `wdc_race_motion` checks where a race is shown between two samples and that it is the
  same afterwards, word for word.
- `wdc_frame_rates` needs no ROM. It runs the race frame at nine rates and compares every step
  with the original one: the countdown, both cars, recordings, ghosts and the rev needle.
- `tools/compare_race_traces.py` compares two runs of the player step by step
  ([how](../runtime-verification.md#compare-frame-rates)).
- `scenarios/race-pause-exit.json` drives, pauses, resumes, pauses again and leaves
  for the menu. It fails if the race steps while held or does not go on after.
