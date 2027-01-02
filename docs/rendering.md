# Rendering and frame rate

World Driver Championship builds race geometry from fixed-rate input samples.
This page describes how the game schedules simulation, rendering and swaps.
RT64 clipping, aspect and HUD fixes are in the [renderer reference](reference/renderer.md).

**Graphics → Frame rate** chooses how many pictures a second the player draws: the
original 30, as many as the screen shows, or a custom number. A race takes 30 steps a
second at every setting, so its speed, physics, computer drivers and recordings do not
depend on it. See [races at the display's rate](#races-at-the-displays-rate).

All addresses are for the USA ROM (SHA-256
`e8e3734c5d2453c3a4bc940862545e2b84bdd65299e432548276fd71bccdfd97`).
Functions are named as in the generated `RecompiledFuncs/`.

Terms used below:

- **VI**: the video interface, which raises a vertical interrupt about every
  16.7 ms (60 Hz).
- **RSP**: the N64's Reality Signal Processor. **BOSS** is the game's
  combined graphics/audio RSP microcode, which this port runs as translated
  C++ (`src/aspMain.cpp`).
- **DMEM**: the RSP's 4 KiB data memory.
- **RDP**: the rasteriser. BOSS hands it raw command ranges, and RT64 draws them.
- **SIG0**: an RSP status signal bit. The CPU sets it to tell BOSS that a
  triangle sublist is ready.
- **Display list**: the list of drawing commands the CPU builds for each frame.

## One racing frame

### 1. Simulation step (fixed per sample)

The simulation advances by a fixed step per input sample, not by the
renderer's frame time. The **input sampler** sets the step: each sample adds
`(divider + 1) / 60` seconds, so 1/60 s for menus and 1/30 s for racing.
The race loop consumes all available samples before drawing:

- **Input worker.** The thread at `0x800B7620` (entry `0x8002C500`) blocks
  on queue `0x800B7600`. The VI thread posts message 0 to it on every VI,
  and the swap routine posts message 1, while `0x8007FE10` is set. On VI
  messages it counts down a **poll divider** reloaded from `0x8007FE1C`.
  When the countdown runs out, it reads the controllers into the next slot
  of an 8-slot snapshot ring (`0x800B97E8`, stride `0x200`; read index
  `0x8007FE18`, count `0x8007FE14`), calls `input_stamp_snapshot` on that slot,
  and then calls the per-sample callback at `0x8007FE24`, if set. When the
  ring is full, the sample is skipped.
- **Divider.** `input_worker_start(callback, divider)` starts the worker and
  stores both values. Menus call it as `(0, 0)` at `0x8004E128`, so one
  sample per VI. Races call it as `(input_brake_light_callback, 1)` at `0x80037B40`, so
  one sample every second VI, 30 Hz. `tests/test_startup_rom.cpp` checks
  both stores against the translated code.
- **Timestep.** `input_stamp_snapshot` runs once per sample and adds a delta to a
  64-bit time at `0x8007FDF8`. The delta is the fixed pair at
  `0x8007FDF0` / `0x8007FDF4` whenever that pair is non-zero. Otherwise it
  is the `osGetCount` change since the last sample, kept at `0x8007FE08`.
  `input_worker_start` writes the pair: `0x8007FDF0` is 0, and `0x8007FDF4` is
  `0xBEBC2` (781,250 ticks, 1/60 s) plus one more `0xBEBC2` for each divider
  count, so the step is `(divider + 1) * 0xBEBC2`. Once the worker has
  started the pair is always non-zero, and no code path found clears it, so
  stock play always takes the fixed branch. The shared tail subtracts the
  value at `0x8007FE00`, converts the difference to nanoseconds (`x 64 / 3`;
  the counter runs at 46.875 MHz), divides by 1e9 (the float at
  `0x8009AC50`), and stores the result in **seconds** at `+0x1F0` of the
  snapshot slot.
- **Samples per frame.** Both frame paths, `race_run_frame` (racing) and
  `menu_run_frame`, start with "while `0x8007FE14` is zero, wait one VI"
  (`retrace_wait`). `input_take_oldest_sample` then copies one snapshot to
  `0x800B7400`, so the current sample's delta is at `0x800B75F0`. Racing
  loops back from `0x8000C764` while another snapshot is available, applying
  `race_simulate_sample` to each and accumulating their deltas at stack `+0x3C`.
  The menu path similarly drains snapshots at `0x8004EA88..0x8004EA90`.
- `race_simulate_sample` copies that value into `0x8007E768`, whose initial value is
  1/60, before physics (`car_simulate_step`). It copies a quarter of it instead
  when record `+0xAC8` is clear, which suggests four substeps.
- `car_simulate_step` wraps the integrator `car_integrate_and_hit_walls`. The 1/60 constant
  (`0x8009A6D8`) is loaded by the separate wheel animation routine
  `wheels_spin_and_pose`, not the integrator (see the audit below).
- Player records start at `0x800BA7F0`, stride `0x18A0`.

Simulation time follows consumed samples. The drain loop can process multiple
samples per draw. Much of the race's logic counts samples, so its sampling rate is
fixed; the [timing reference](reference/timing.md) has the units and the full list.

### 2. Camera and display lists (CPU)

- **Camera.** `camera_setup_projection` builds view `0x800B2AC0` x projection
  `0x800B2A80` into `0x800B2A40`. `scene_memory_copy_matrix` converts that to a
  fixed-point `Mtx` in a per-frame arena that grows downwards (top pointer
  `0x8007FE70`, counter `0x8007FE78`). The arena pointer is stored at
  `0x8007ED68`.
- **Display-list builders.** Six builders load the camera matrix:
  `0x800094BC`, `0x80010BE4`, `0x80022058`, `0x80022D08`, `0x800238A8` and
  `0x800239FC`. Each emits `04 03F870` (MOVEMEM to DMEM `0x870`), then
  `04 03F830 <model>` and `0A 000830 0870 08B0` (MTXCAT).
- **Write-back and CPU reads.** `model_transform_articulated_points` has BOSS write a combined
  matrix back to RDRAM (`04 83F8B0`). The CPU reads the float view-projection
  matrix at `0x80010B60`, `0x80010FDC`, `0x80022D94`, `0x80022E40` and
  `0x80029E9C`.
- **ZSort.** Racing triangles come from the CPU's ZSort stage, which writes
  triangle sublists that BOSS consumes. They are not re-projected from the
  camera matrix inside BOSS, so a renderer cannot move them to another moment.
- **SP_BREAK handshake.** Queue `0x800B2B40` (512 messages) is registered
  for `OS_EVENT_SP_BREAK` (event 11) at `0x800241A8`. `rsp_end_job_with_signal`
  counts a request at `0x8007ED74`. `rsp_wait_job` polls the queue and,
  if it is empty, blocks until BOSS raises a break. Its six callers
  (`0x800090A0`, `0x800256A0`, `0x80025740`, `0x80025810`, `0x8002780C`,
  `0x80028344`) then run the `cache_transform` functions
  `polygon_bucket_sky` / `polygon_sort_into_buckets`. So the CPU's display-list build waits
  on BOSS progress within the same frame.

### 3. Graphics task (BOSS)

- **Submission.** The frame submitter `frame_submit` submits one BOSS
  graphics task per frame. The `OSTask` builder is at `0x80024F08`, and the
  microcode text is ROM `0x7D380`, size `0xF60` (`aspMain.us.toml`).
- **Execution in the port.** `src/boss_rsp.cpp` runs the task on the graphics
  worker thread, with native code or the translated microcode (see
  [BOSS graphics task](reference/runtime.md#boss-graphics-task)). Like the console's RDP, RT64 works beside it: each
  DP_START..DP_END command range is copied to the RDP thread
  (`src/rdp_worker.h`), which passes it to RT64's raw `processDisplayLists`.
  BOSS waits for that thread before every SP event, before it waits for a scene
  list and at the end of a task, because the game may overwrite textures after
  any of those. A machine with fewer than three logical processors has no RDP
  thread, and the graphics worker does both.
- **SIG0 handshake.** The CPU signals that a triangle sublist is ready. A
  task capture records the sequence of SP_STATUS reads needed for replay.

### 4. Presentation (swap and VI)

- **VI thread.** The VI thread `retrace_thread_entry` registers
  `osViSetEvent(..., retrace=1)` at `0x8000171C`. It forwards every VI to
  message queue `0x800AAA28`, which holds one message (`0x80001ADC`), so a
  VI nobody is waiting for is dropped rather than queued.
- **Completion relays.** Thread `0x800017E0` forwards `OS_EVENT_SP` to
  queue `0x800AA918`, which `graphics_wait_task` waits on before each swap.
  Thread `0x80001888` forwards `OS_EVENT_DP` to `0x800AA988`, which
  `rdp_wait` waits on inside the swap routine.
- **Swap routine.** The frame submitter calls the swap routine `framebuffer_swap`,
  recovered in `src/game_swap.cpp`.
  On the normal path it does, in order:
  1. `osRecvMesg(VI)` at `0x8000159C`;
  2. `osViSwapBuffer` at `0x800015A8`;
  3. `osRecvMesg(VI)` at `0x800015BC`;
  4. `osViGetCurrentFramebuffer`, then another wait if the swap has not landed.

  That is at least two VIs per frame.
  The runtime latches the framebuffer at the next VI before delivering that
  VI's message. Step 4 checks that the requested buffer has landed.

### What holds racing at 30 fps

Two independent limits, each worth one VI per frame. Either one alone
holds racing at exactly 30.0 fps.

1. **The swap routine waits for two VIs per frame.** Step 1 waits for a VI,
   step 2 swaps, and step 3 waits for the next VI. The next graphics task
   is only started after step 3 returns, so every frame costs at least two
   VIs, whatever the CPU and graphics task cost.
2. **Races sample input, and therefore time, at 30 Hz.** The race starts
   the input worker with divider 1 (see
   [simulation step](#1-simulation-step-fixed-per-sample)). A frame cannot
   start until a snapshot is ready, so a race frame cannot start more often
   than every second VI. Menus use divider 0.

`0x8007EDBC` is not a limiter. It is set to 3 by the frame submitter and
decremented by `frame_count_race_frame`, and its only reader (`0x8000A3C4`) gates a
call to `frame_set_scissor` with the framebuffer's width and height. The swap waits
and input divider operate independently of this word.

## Races at the display's rate

The ROM draws one picture for the samples it has just taken. The port separates the
two: samples keep coming 30 times a second, and the game's own frame draws whenever the
display is due a picture. `src/race_display.h` is the interface, and
[timing](reference/timing.md#pictures-between-two-samples) has the contract.

1. **When.** `src/race_clock.h` keeps an even grid of pictures over the samples, for any
   ratio above 30 and up to 1000 Hz, such as 60, 144 or 60000/1001. It says which moment
   of the race the next picture shows, how many samples it needs (usually none), and when
   it is due. A picture between two samples needs the later one, so the race is shown one
   sample, 33 ms, behind its inputs. A computer that is too slow shows fewer pictures; the
   race does not slow down.
2. **What.** `src/race_motion.cpp` remembers the state before a sample. Before a picture is
   drawn it puts cars, wheels, cameras, shadows, smoke, the ends of fresh tire marks and
   the fade where they were at that moment. The game then culls, sorts and draws as
   always. Afterwards every changed word is put back, so the race never sees it. A
   camera cut, a restart or a car that was put elsewhere is shown at once, not blended.
3. **How.** The picture's graphics task is finished and its picture handed over within
   the same frame, by `src/game_race_draw.cpp`. The swap waits until the picture is due
   instead of for two retraces, and is presented through patches 0022 and 0023.
4. **Once a sample.** Sounds, blinking, the age of tire marks and all else that the ROM
   counts by the picture ask `wdc::framerate::counts_picture()`, which is true for the first
   picture of a sample only. The rev needle and the blur move by `picture_samples()`.

Only pictures that begin a sample and have a light's mark in them are copied to RDRAM
(`skip_readback`, decided by `src/picture_readback.h`), because RT64 draws them a second time
for the copy and the CPU waits for the GPU. The lights' glows, which alone look at that copy,
use the last count in between, and count nothing where no light was marked. For half a second
after a race starts or its memory is replaced, each picture that begins a sample is copied,
because RT64 looks for changed frame buffers after a copy.

This holds for every race the game has: split screen, replays, ghosts and the demos
included, because it changes nothing that they depend on.

**Original** takes none of these steps. The race frame, the swap and its two waits are then
the ROM's.

### Why races stay at 30 steps

Recordings hold one input for each sample and nothing about its length. The demos, saved
replays and time-attack ghosts would all drive differently with other steps, and so would
the computer's cars, whose physics take one step for each sample. Gear changes, steering,
computer drivers, smoke and more count samples as well
([list](reference/timing.md#what-counts-samples)). With a fixed step none of them needs a
correction, and the result is the same to the bit at every display rate.

### Menus

The menus already take 60 samples a second and draw for every second one. With a frame
rate other than Original they draw for each, so at 60 fps at most. The input worker's start
decides this, so a change applies from the next menu or race. Before its first wait, the
swap (`src/game_swap.cpp`) posts a message to the one-slot VI queue `0x800AAA28` without
blocking. The ROM's receive consumes it, which leaves one retrace for each picture instead
of two. What the menus count by the picture counts every second one.

### Checking the speed

`WDC_RENDER_STATS=1` logs the pictures, race steps and late pictures of every two seconds. A
correct race shows 60 steps in each, whatever the number of pictures.
With the [modern renderer](reference/renderer.md#the-modern-renderer) a second line every 100 views has the time that the game
thread reads the scene and the time that the graphics thread records its commands.
`WDC_DISPLAY_HZ` overrides the setting with a number or a ratio.
[Runtime verification](runtime-verification.md#compare-frame-rates) compares whole races
at two rates step by step.

## Camera update inputs and helper calls

The USA update at `80012354` (`src/game_camera_follow.cpp`) takes the camera at `scene+0x11C` in `a0`, a
direction snap flag in `a1`, and an optional vehicle record pointer in `a2`.
The dispatcher call at `8000F684` loads the flag from its saved second argument
and the vehicle pointer from `scene+0x2E0`. The initializer call at `8000FBC0` sets
that scene pointer, sets native camera parameters, and passes a zero flag.
The ROM scan finds those two direct calls, no direct incoming interior
edge, and no aligned pointer word into the update. Computed targets are
outside that scan's coverage.

The game thread owns these word-aligned records in 8 MiB KSEG0 RDRAM.
The ROM uses a vehicle transform pointer at camera `+0x80`. With a zero
camera position at `+0x30`, it initializes that position and goes straight
to the epilogue. The general path derives the two camera bases and position
from the transform and previous camera state. It writes the basis vectors
at `+0x00/+0x10/+0x20` and `+0xB8/+0xC8/+0xD8`, positions at `+0x30` and
`+0xE8`, and the accumulated float32 at `+0xF0`. The direction cut path
clears the word at `+0xF8`. With the word at `8007DF40` and `a2` both nonzero,
the ROM walks the vehicle's obstruction ring at `+0xF18/+0xF1C/+0xF20` before
publishing the position at `+0x30`. It calls synchronous
vector, trigonometry and obstruction helpers through direct calls.

At `800124E8` the blend receives destination `sp+0x88` in `a0`, source
`sp+0x94` in `a1`, the destination again in `a2`, and the bits of the float32
weight 0.25 in `a3`. `8001A4C4` reads two float32 components from each source and
stores two in the destination, evaluating `((source - old) * weight) + old`
in that order.

The update samples the top-down setting at entry and accepts the two local
cameras during the active race callback only. It reads the positive finite
float32 scale at `+0x8C`. Each of the original's eight scalar loads selects between
the authored `+0x94/+0x9C` values and the local effective distance and height
in world units. Invalid pointers and scales select the authored loads. These
reads use word-swapped storage for N64 big-endian words.

At `80012858`, `8001A008` adds the three float32 words at `a1` and `a2`.
The authored path passes `camera+0xA0` as `a1`. The top-down path uses the
existing destination at `sp+0x64` to supply `(0, 0, 4)` in world units. It
is an aligned 12-byte span in the update's game-thread frame. The helper
loads all six components before any store and replaces all three destination
words. The next helper consumes the resulting vector at `sp+0x64` and reads
the camera basis and position only through `+0x38`. The camera's five
authored words stay in guest RAM with their original contents throughout.

The original generated entry and both shared helper calls retain their ROM
addresses. Hooks observing guest memory during top-down would see the authored
words and, at this vector call, an aliased input pointer. Runtime mod loading
is inactive in startup. Lookup, live hook order and replacement conflicts
remain subject to the checks in [issue #64](https://github.com/alondero/worlddriverchampionship-recomp/issues/64).
The ROM fixture ends at the update boundary. Matched visual captures and the
full projection and geometry stream matrix remain separate acceptance work.
## Measuring frame time

Offline BOSS replay isolates the cost of a BOSS task, native and translated.
For the translated microcode, use `wdc_boss_bench --profile` with `tools/boss/profile_report.py` on a captured
task. Live graphics-worker time also includes RDP submission and scheduling
delays. Time the RDP sink separately from its enclosing task to avoid double
counting. Compare thread CPU time with elapsed time to identify time spent
off CPU. Game-thread waits can overlap graphics work.

Do not judge frame spikes on Mesa's software Vulkan driver (lavapipe). Its queue stops while
RT64's shader thread compiles a graphics pipeline, so the picture under way waits for a
compile that it does not need, for 10 ms and more.

The [archived race-clock, wait and task measurements][render-measurements]
include the conditions and limitations of the original comparisons.

### Attribute the cost before replacing guest code

Use a [fixed-input scenario](runtime-verification.md) with an isolated profile.
Start with Original rate and repeat the same route at the target frame rate.
Record consumed game samples, pictures, RT64 admissions,
successful swap API calls and compositor completions separately. Report the
sample rate and display cadence alongside CPU time per sample and per draw.

| Cost | What to measure |
| --- | --- |
| Guest logic | CPU time in the owning translated function per invocation and per consumed sample |
| Host bridge and runtime | Placing and restoring the race, RSP helper execution, and the live task-to-renderer boundary |
| Renderer submission | CPU time in raw RDP decode, full sync, tile processing and command submission |
| GPU | Device timestamps and queue activity at a fixed resolution, then a resolution sweep to check sensitivity |
| I/O | File and disk activity in the timed window, with race loading measured separately |
| Synchronization | Off-CPU time around VI, SP/DP, renderer fences and presentation, with the producer and consumer identified |

If a measurement is missing, record the gap and the experiment
that would resolve it before choosing a guest replacement.

### Qualify a performance change

1. Define an independent behavior reference before editing. Compare matched RDP
   commands and pixels, and the [trace of a race](runtime-verification.md#compare-frame-rates)
   against the Original rate. Exercise pause, restart and checkpoint transitions in
   separate behavior runs.
2. Fix the ROM, checkpoint, input, build flags, dependency revisions, graphics
   settings, hardware and driver. Warm each fresh run, time the same sample
   window, and counterbalance A/B order across repeated pairs. Keep byte and
   pixel verification out of timed runs. Report per-run results and variation.
3. Choose success and regression thresholds before implementation.

For CPU stack attribution, start at the guest race dispatcher
`race_run_frame` (`src/game_race_frame.cpp`), which draws through
`race_draw_frame`. Follow the runtime Gfx Thread through BOSS in
`src/boss_rsp.cpp`, and the RDP Thread from the raw display-list call
`processDisplayLists(..., false)` in `src/renderer.cpp`. Sample
`decodeTriangles` in RT64's `rt64_gbi_rdp.cpp`
and `State::fullSync` in `rt64_state.cpp`. Inside full sync, follow
`fullSyncFramebufferPairTiles` through the TMEM block, tile and TLUT loads
and through `TextureManager` into hashing and the texture cache. Use a
separate system CPU/queue trace to collect the call stacks and waits.

## Why RT64 alone repeats raw triangles

`src/renderer.cpp` gives RT64 raw RDP commands
(`processDisplayLists(..., false)`). RT64 creates in-between frames by
re-rendering a workload with blend weights between the previous and current
frames' transform groups (`threadRenderFrame` in
`lib/rt64/src/hle/rt64_workload_queue.cpp`). Raw `Projection::Type::Triangle`
draws carry no transform groups, so a presentation target above the game's
own rate would only repeat frames. The port therefore leaves RT64 at the original
rate and draws the pictures itself.

## Tools and methods

- **BOSS task capture and replay.** `WDC_BOSS_CAPTURE` plus F10, then
  `wdc_boss_bench`, gives offline per-task timing and a byte-exact regression
  check. `--profile` with `tools/boss/profile_report.py` attributes time to RSP
  labels. See [BOSS task capture](../tools/boss/README.md).
- **Replaying BOSS needs all three of these**, or the output diverges:
  1. a journal of BOSS's RDRAM writes, so the input view can be rebuilt;
  2. the recorded SP_STATUS reads, played back in order;
  3. DP-complete held until the RDRAM view is saved.

  Forcing SIG0 on instead of replaying the reads loops the dispatcher at
  `L_1108`.
- **RDP command capture.** `WDC_RDP_CAPTURE` plus F10 records one task's raw
  RDP commands for `tools/rdp/`. See [configuration](configuration.md).
- **Game time against wall time.** Compare the HUD race clock across
  screenshots stamped with wall-clock time. The route to Hawaii practice is in
  [first playable](first-playable.md#controls-and-reproduction).
- **Live task timing.** Time `run_microcode`, the RDP sink and the status reads
  separately, and compare the thread's CPU cycles with wall time to tell
  "slow" from "descheduled". Keep such timing out of the tree; periodic
  logging on the graphics worker is not allowed (see
  [configuration](configuration.md)).
- **Timing pitfall.** On Windows, `sleep_for(1 ms)` is not a no-op: timer
  granularity inflates frame time. Never use a short sleep as a logging
  switch.

## Open questions

- Which per-view histories and car or effect inputs need isolation for a
  complete split-screen draw?
- How do task cost and SIG0 timing vary across menus, tracks and split-screen?

Native frame-rate verification is tracked in
[issue #42](https://github.com/alondero/worlddriverchampionship-recomp/issues/42).

## Keeping this page current

Keep ROM addresses, reproducible commands and verified mechanisms here.
Record individual runs, machine settings and research chronology in the
issue or pull request, and link the evidence from the relevant section.

[render-measurements]: https://github.com/alondero/worlddriverchampionship-recomp/pull/61#issuecomment-7052973775
