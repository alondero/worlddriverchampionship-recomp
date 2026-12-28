# Rendering and frame rate

World Driver Championship builds race geometry from fixed-rate input samples.
This page describes how the game schedules simulation, rendering and swaps.
RT64 clipping, aspect and HUD fixes are in the [renderer reference](reference/renderer.md).

Under **Graphics → Frame rate**, the experimental **Match screen** and
**Custom** modes target the display refresh rate or a custom rate in single-view races with
stock 30 Hz simulation. If 60 fps was active, start a new race to
switch the input worker to 30 Hz.
Developers can also set a rational target with `WDC_EXPERIMENTAL_DISPLAY_HZ`.
The player draws intermediate poses before the authoritative draw. At 90 Hz,
that draw supplies every third presentation. At a fractional rate, it supplies a presentation only
when the simulation sample falls on the display grid. Its audio and gameplay
work still runs once per group. The dispatcher returns presentation to VI
retrace on scene exit and discards pose history after a checkpoint load.

The scheduler allows time for the current sample capture and the most recent
private draw. It times that draw from just before acquiring the render-bank
mutex to the first swap callback, before pacing. The graphics worker holds the
same mutex while running a task's BOSS RSP and RDP work and during each screen
update. The estimate therefore includes renderer contention as well as bank
restoration and pose application. Pose-to-screen latency remains unmeasured.

A discontinuity clears the estimate. The first private frame can then arrive
late by its own draw time. At a fixed rate, changes in the allowance can move
the next group's deadline by up to one display period. At 240 Hz, for example,
a 12 ms capture exhausts the 4.17 ms allowance. The scheduler skips stale
slots and preserves the interpolation fraction of each surviving slot. If a
private pose fails validation, the authoritative draw presents immediately.

Patch 0022 queues screen submission independently of the VI clock. Retrace still
latches the guest framebuffer and delivers VI/AI events. The graphics worker
discards queued retrace updates from before the latest switch to swap
presentation. VI and game-thread submissions use separate producers, so a
queued retrace can reach the graphics worker after a newer swap. Patch 0023 lets an
explicit swap present a new GPU image when VI registers and framebuffer RAM
are unchanged. Measure presentation with compositor feedback, and sample
moving pixels separately to check for repeat frames. See the
[reproduction commands](../tools/render_split_prototype/README.md) and
[hardware measurements](https://github.com/alondero/worlddriverchampionship-recomp/pull/61#issuecomment-7049340903).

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
  `0x8007FE18`, count `0x8007FE14`), calls `func_8002C0B8` on that slot,
  and then calls the per-sample callback at `0x8007FE24`, if set. When the
  ring is full, the sample is skipped.
- **Divider.** `func_8002CB0C(callback, divider)` starts the worker and
  stores both values. Menus call it as `(0, 0)` at `0x8004E128`, so one
  sample per VI. Races call it as `(func_8000C0D0, 1)` at `0x80037B40`, so
  one sample every second VI, 30 Hz. `tests/test_startup_rom.cpp` checks
  both stores against the translated code.
- **Timestep.** `func_8002C0B8` runs once per sample and adds a delta to a
  64-bit time at `0x8007FDF8`. The delta is the fixed pair at
  `0x8007FDF0` / `0x8007FDF4` whenever that pair is non-zero. Otherwise it
  is the `osGetCount` change since the last sample, kept at `0x8007FE08`.
  `func_8002CB0C` writes the pair: `0x8007FDF0` is 0, and `0x8007FDF4` is
  `0xBEBC2` (781,250 ticks, 1/60 s) plus one more `0xBEBC2` for each divider
  count, so the step is `(divider + 1) * 0xBEBC2`. Once the worker has
  started the pair is always non-zero, and no code path found clears it, so
  stock play always takes the fixed branch. The shared tail subtracts the
  value at `0x8007FE00`, converts the difference to nanoseconds (`x 64 / 3`;
  the counter runs at 46.875 MHz), divides by 1e9 (the float at
  `0x8009AC50`), and stores the result in **seconds** at `+0x1F0` of the
  snapshot slot.
- **Samples per frame.** Both frame paths, `func_8000C560` (racing) and
  `func_8004E950`, start with "while `0x8007FE14` is zero, wait one VI"
  (`func_800025D8`). `func_8002CA3C` then copies one snapshot to
  `0x800B7400`, so the current sample's delta is at `0x800B75F0`. Racing
  loops back from `0x8000C764` while another snapshot is available, applying
  `func_8000A5A0` to each and accumulating their deltas at stack `+0x3C`.
  The menu path similarly drains snapshots at `0x8004EA88..0x8004EA90`.
- `func_8000A5A0` copies that value into `0x8007E768`, whose initial value is
  1/60, before physics (`func_80017144`). It copies a quarter of it instead
  when record `+0xAC8` is clear, which suggests four substeps.
- `func_80017144` wraps the integrator `func_800194F0`. The 1/60 constant
  (`0x8009A6D8`) is loaded by the separate wheel animation routine
  `func_80017164`, not the integrator (see the audit below).
- Player records start at `0x800BA7F0`, stride `0x18A0`.

Simulation time follows consumed samples. The drain loop can process multiple
samples per draw. Logic that counts samples changes speed when the sampling rate
rises to 60 Hz, unless it is corrected; the [timing reference](reference/timing.md)
has the units and the full list.

### 2. Camera and display lists (CPU)

- **Camera.** `func_80011D54` builds view `0x800B2AC0` x projection
  `0x800B2A80` into `0x800B2A40`. `func_8002CF30` converts that to a
  fixed-point `Mtx` in a per-frame arena that grows downwards (top pointer
  `0x8007FE70`, counter `0x8007FE78`). The arena pointer is stored at
  `0x8007ED68`.
- **Display-list builders.** Six builders load the camera matrix:
  `0x800094BC`, `0x80010BE4`, `0x80022058`, `0x80022D08`, `0x800238A8` and
  `0x800239FC`. Each emits `04 03F870` (MOVEMEM to DMEM `0x870`), then
  `04 03F830 <model>` and `0A 000830 0870 08B0` (MTXCAT).
- **Write-back and CPU reads.** `func_80022660` has BOSS write a combined
  matrix back to RDRAM (`04 83F8B0`). The CPU reads the float view-projection
  matrix at `0x80010B60`, `0x80010FDC`, `0x80022D94`, `0x80022E40` and
  `0x80029E9C`.
- **ZSort.** Racing triangles come from the CPU's ZSort stage, which writes
  triangle sublists that BOSS consumes. They are not re-projected from the
  camera matrix inside BOSS (see [above 60 Hz](#above-60-hz)).
- **SP_BREAK handshake.** Queue `0x800B2B40` (512 messages) is registered
  for `OS_EVENT_SP_BREAK` (event 11) at `0x800241A8`. `func_80023F2C`
  counts a request at `0x8007ED74`. `func_80023F88` polls the queue and,
  if it is empty, blocks until BOSS raises a break. Its six callers
  (`0x800090A0`, `0x800256A0`, `0x80025740`, `0x80025810`, `0x8002780C`,
  `0x80028344`) then run the `cache_transform` functions
  `func_80025410` / `func_8002703C`. So the CPU's display-list build waits
  on BOSS progress within the same frame.

### 3. Graphics task (BOSS)

- **Submission.** The frame submitter `func_80024FCC` submits one BOSS
  graphics task per frame. The `OSTask` builder is at `0x80024F08`, and the
  microcode text is ROM `0x7D380`, size `0xF60` (`aspMain.us.toml`).
- **Execution in the port.** `src/boss_rsp.cpp` runs the task synchronously on
  the graphics worker thread. Each DP_START..DP_END command range goes straight
  to RT64's raw `processDisplayLists`.
- **SIG0 handshake.** The CPU signals that a triangle sublist is ready. A
  task capture records the sequence of SP_STATUS reads needed for replay.

### 4. Presentation (swap and VI)

- **VI thread.** The VI thread `func_800016E8` registers
  `osViSetEvent(..., retrace=1)` at `0x8000171C`. It forwards every VI to
  message queue `0x800AAA28`, which holds one message (`0x80001ADC`), so a
  VI nobody is waiting for is dropped rather than queued.
- **Completion relays.** Thread `0x800017E0` forwards `OS_EVENT_SP` to
  queue `0x800AA918`, which `func_800005F4` waits on before each swap.
  Thread `0x80001888` forwards `OS_EVENT_DP` to `0x800AA988`, which
  `func_80000678` waits on inside the swap routine.
- **Swap routine.** The frame submitter calls the swap routine `func_800013DC`,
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
decremented by `func_80025350`, and its only reader (`0x8000A3C4`) gates a
call to `func_800245AC` with the framebuffer's width and height. The swap waits
and input divider operate independently of this word.

### Native 60 fps option

Acceptance has not passed. One Windows run reached about 22.8 fps,
with conditions recorded in the [archived measurements][render-measurements].

The unified Graphics race-frame-rate selector exposes Native 60 fps. It is saved in `graphics.json` through the compatibility key `native_60fps`, default false.
The implementation is `src/game_framerate.cpp`; recovered functions ask its
queries. The game thread latches the
preference at `func_8002CB0C` entry. Only the menu `(0,0)` and race
`(8000C0D0,1)` argument pairs opt in. Other callers retain stock arguments.
The race divider becomes 0 before the ROM computes its fixed tick pair and
starts the worker. Apply during a race waits until the next worker startup;
it cannot change just the wait or just the timestep of queued samples.

Authored intro/demo scenes `0x11..0x13` retain stock 30 Hz sampling, the
pre-swap wait and all stock sample-counted behavior, even with the option on.
The game thread reads the current scene enum at `0x800923E4` before
worker startup. Race setup groups these modes at `0x80036D44..0x80036D78`
and loads scene `0x11`'s original recording at `0x80036ED0..0x80036EE4`.
Those inputs were authored at 30 Hz; reading twice as many per second changes
the cars' route even though elapsed game time remains correct. The selected
preference is preserved for the following menu or playable race.

Before its first VI wait, the recovered buffer swap (`src/game_swap.cpp`) posts message 0 nonblocking to the one-slot VI
queue `0x800AAA28`. A full queue is left intact. The original receive consumes
that message before `osViSwapBuffer`; the post-swap wait and framebuffer check
are retained. The pinned runtime's `ultramodern/src/events.cpp` implements
`osViSwapBuffer` by updating the next VI state under its message mutex.
`vi_thread_func` calls `update_vi()` before sending the VI message. Therefore
the buffer becomes current at a VI, even when the request is made between VIs.
The synthetic VI fixture exercises both an already queued VI and a delayed
buffer landing. It is not a physical display/scanout measurement.

Native OS queue helpers own synchronization and guest byte order. The queue
is a 24-byte `OSMesgQueue` with one u32 slot at `0x8007D740`. Startup's
callback/divider/tick words are documented beside the implementations. With
the option off, guest state and queue operations are unchanged.

The frame-count audit currently establishes these boundaries:

| Logic | ROM evidence | 60 Hz treatment |
| --- | --- | --- |
| Race/countdown time | `8000A5A0` consumes snapshot seconds; `8004CD44..8004CD60` subtracts them from countdown | Original elapsed-time path |
| Per-sample callback | `8000C0D0` checks bit `0x40000` in two controller records and sets player `+0x2E4` to 3; no forces or integration | Lifetime becomes 6 samples; decrement remains in `8000C164` |
| Physics | `8000B320..8000B418`: `+0xAC8 != 0` selects one full-delta call; zero selects four quarter-delta calls to `80017144`/`800194F0` | A player's car keeps its 1/120 second calls, two in each sample; a computer's car keeps its 1/30 second call, in every second sample |
| Integration method | `80017DEC` dispatches from `8007E76C`; automatic mode compares timestep against 0.02 (`8009A7A0`) | No fixed 30 Hz timestep in this dispatcher; all three algorithms tested with a controlled force |
| Wheel animation | `80017164` advances four wheel angles using the fixed 1/60 multiplier at `800171B8` | Halve the loaded multiplier; same angle per second |
| Camera direction smoothing | `80012354` calls the 2D blend `8001A4C4` at `800124E8` with coefficient 0.25 | Use `1-sqrt(0.75)` at that caller only, retaining the original exponential decay |
| Track animations/effects | `8000BF40`, `8000BFC8`, `8000C050` receive the sum of consumed sample seconds | Original elapsed-time arguments |
| Sample counter/HUD flash | `8000C6DC` increments `8007E530`; `8002E230..8002E254` uses its age for a delay and flashing mask | Halve the unsigned age in this reader, preserving stock hold and flash cadence |
| Replay/ghost input | `80003DA4` and `80003E74` advance stream `+0x70` once per consumed sample | Both run in the first step of a stock sample only, and the second repeats its entry; original intro/demo scenes stay at stock 30 Hz |

### Camera update inputs and helper calls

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
`sp+0x94` in `a1`, the destination again in `a2`, and float32 weight bits
in `a3`. The update selects the weight at the call using the active race
rate latch. `8001A4C4` reads two float32 components from each source and
stores two in the destination, evaluating `((source - old) * weight) + old`
in that order. Policy uses the rate latch only.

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
Issues [#60](https://github.com/alondero/worlddriverchampionship-recomp/issues/60)
and [draft PR #61](https://github.com/alondero/worlddriverchampionship-recomp/pull/61)
track render snapshots and interpolated poses.

### Replay and player verification

A recording holds one entry of actions and steering for each stock sample, and no
rate. `func_80003DA4` adds an entry and `func_80003E74` takes one. At native 60 fps
`func_8000C2AC` (`src/game_replay_controls.cpp`) calls them in the first step of a stock
sample only, and the second step repeats what the first took. The race recording and the
separate ghost stream at `0x8007E028` keep their repeated entries apart. A recording made at
either rate therefore plays at the other, and needs no rate flag.
`wdc_native_60` checks this without the ROM.

Versions that recorded an entry for each 60 Hz sample made recordings that now play
back wrong, and nothing in a recording tells them apart. Original intro/demo scenes use
their authored 30 Hz rate. What remains to be qualified is tracked in
[issue #54](https://github.com/alondero/worlddriverchampionship-recomp/issues/54).

To check game speed, multiply the change in consumed-sample counter
`0x8007E530` by the active fixed step and divide by elapsed wall time.
For example, a hypothetical ratio of 0.9 would mean 0.9 seconds of sample
time per wall second. This calculation includes every sample drained between
draws.

The integrator test compares all 16 state components under a controlled
decaying force over one simulated second at each rate. Fixed-input lap and
collision equivalence across tracks still require scenario tests. The
[timing reference](reference/timing.md#what-counts-samples) lists the AI, HUD, camera
and effect paths that count samples, and which of them the option corrects.
The remaining work is tracked under
[fixed-input comparisons](https://github.com/alondero/worlddriverchampionship-recomp/issues/53)
and [scenario infrastructure](https://github.com/alondero/worlddriverchampionship-recomp/issues/49).

## Measuring frame time

Offline BOSS replay isolates the cost of translated RSP code. Use
`wdc_boss_bench --profile` with `tools/boss/profile_report.py` on a captured
task. Live graphics-worker time also includes RDP submission and scheduling
delays. Time the RDP sink separately from its enclosing task to avoid double
counting. Compare thread CPU time with elapsed time to identify time spent
off CPU. Game-thread waits can overlap graphics work.

The [archived race-clock, wait and task measurements][render-measurements]
include the conditions and limitations of the original comparisons.

### Attribute the cost before replacing guest code

Use a [fixed-input scenario](runtime-verification.md) with an isolated profile.
Start with Original rate and repeat the same route at the target interpolated
rate. Record consumed game samples, intermediate draws, RT64 admissions,
successful swap API calls and compositor completions separately. Report the
sample rate and display cadence alongside CPU time per sample and per draw.

| Cost | What to measure |
| --- | --- |
| Guest logic | CPU time in the owning translated function per invocation and per consumed sample |
| Host bridge and runtime | Snapshot capture and restore, RSP helper execution, and the live task-to-renderer boundary |
| Renderer submission | CPU time in raw RDP decode, full sync, tile processing and command submission |
| GPU | Device timestamps and queue activity at a fixed resolution, then a resolution sweep to check sensitivity |
| I/O | File and disk activity in the timed window, with race loading measured separately |
| Synchronization | Off-CPU time around VI, SP/DP, renderer fences and presentation, with the producer and consumer identified |

The [render-split probe](../tools/render_split_prototype/README.md) provides
scratch builds for RT64 phase timing and swap audits. Its drain and GPU-wait
timers report elapsed time. Include device timing when attributing a cost to
GPU execution. If a measurement is missing, record the gap and the experiment
that would resolve it before choosing a guest replacement.

### Qualify a performance change

1. Define an independent behavior reference before editing. For an owned-bank
   restore change, use the full-copy path, compare all restored bytes before
   applying the pose, and check matched RDP commands and pixels. Compare the
   fixed-input all-car trace against the Original-rate path and exercise pause,
   restart and checkpoint transitions in separate behavior runs.
2. Fix the ROM, checkpoint, input, build flags, dependency revisions, graphics
   settings, hardware and driver. Warm each fresh run, time the same sample
   window, and counterbalance A/B order across repeated pairs. Keep byte and
   pixel verification out of timed runs. Report per-run results and variation.
3. Choose success and regression thresholds before implementation. For a
   Windows bank-policy comparison, one example is eight pairs on track 2
   eight-car Arcade at 120 Hz interpolation and 1× resolution, with ten seconds
   of warmup and 900 consumed samples per run. Require at least 1 ms less
   capture-and-restore CPU time per sample group, a 10% better p95 displayed
   interval, and at most a 3% p99 GPU-time regression. Require behavior parity
   and paired confidence intervals that exclude zero for the improvements.

#### Run the Windows eight-car benchmark

Build the Release player from this checkout. Use the
[PresentMon console executable](https://github.com/GameTechDev/PresentMon/releases)
and keep the window visible on the same display throughout the suite.

```powershell
python -B tools/render_split_prototype/benchmark_player.py --exe build/worlddriverchampionship_modern.exe --rom "World Driver Championship (USA).z64" --presentmon PATH_TO_PRESENTMON --output artifacts/track2-aa
```

The runner saves a shared checkpoint in track 2 Arcade, then replays the same
port-one accelerator input from that checkpoint for each fresh profile. It
records two Original runs and two unchanged pairs at 120 Hz interpolation,
all at 1×. It starts at the first eligible draw boundary after ten seconds
of warmup and ends 900 consumed samples later. The raw result records the
actual sample and poll range, so a difference in the warmup ends is visible.
After a repeatable A/A, add `--phase ab` and reuse the same output directory
for eight counterbalanced pairs. The runner refuses A/B when either A/A
pair varies by a qualification threshold. The timing result needs separate
behavior evidence before it can qualify a change. Use `--phase sweep` to
add 2× and 4× controls at both rates.

Each run keeps QPC window boundaries, native sample, draw and admission
counts, Windows thread CPU time for threads alive at both boundaries,
and capture and restore costs measured within the bank lock. The RT64
workload thread reports its device timestamp interval and host fence wait
after the existing query resolves. These samples cover the rendered
workload command list. Full-sync framebuffer work, uploads and presentation
can run on other queues. The game-thread graphics fence is also reported
as its own elapsed and CPU time. The PresentMon CSV supplies DXGI API
present events and delivered frame times in the same QPC window. Report
its GPU queue timing separately from the RT64 device timestamps.
Windows thread time can be quantized at scheduler-tick granularity.
Treat short-phase CPU totals as estimates and retain the cycle counts
and wall times for comparison. Use a scheduler trace to resolve short
CPU phases if that quantization affects the decision.

For the Steam Deck Vulkan comparison, build the same source for Linux
and run the collector in the Deck's Gamescope X11 session with
`xdotool` and `libxcb-present` available. The default phase records one
Original and one interpolated control. Then use `--phase sweep` in
the same directory to add 2× and 4× runs. Linux uses the dispatcher's
thread CPU clock for bank phases and records successful RT64 API presents
alongside XWayland pixmap completions.

```sh
python3 -B tools/render_split_prototype/benchmark_player.py --exe build/worlddriverchampionship_modern --rom "World Driver Championship (USA).z64" --output artifacts/track2-deck
```

For CPU stack attribution, start at the guest race dispatcher
`func_8000C560` (`src/game_race_frame.cpp`), which draws through
`func_8000A30C`. Follow the runtime Gfx Thread through the BOSS RDP sink
in `src/boss_rsp.cpp` and the raw display-list call
`processDisplayLists(..., false)` in `src/renderer.cpp`. Sample
`decodeTriangles` in RT64's `rt64_gbi_rdp.cpp`
and `State::fullSync` in `rt64_state.cpp`. Inside full sync, follow
`fullSyncFramebufferPairTiles` through the TMEM block, tile and TLUT loads
and through `TextureManager` into hashing and the texture cache. Use a
separate system CPU/queue trace to collect the call stacks and waits, with
the benchmark's QPC bounds for selection. The existing scratch RT64 phase
timers are also available for inclusive elapsed diagnostics.

## Why RT64 alone repeats raw triangles

`src/renderer.cpp` gives RT64 raw RDP commands
(`processDisplayLists(..., false)`). RT64 creates in-between frames by
re-rendering a workload with blend weights between the previous and current
frames' transform groups (`threadRenderFrame` in
`lib/rt64/src/hle/rt64_workload_queue.cpp`). Raw `Projection::Type::Triangle`
draws carry no transform groups, so a presentation target above the game's
own rate only repeats frames. The player-facing note is in
[configuration](configuration.md).

## Routes past 30 fps

### Native 60 fps

Acceptance has not passed. One Windows run reached about 22.8 fps,
with conditions recorded in the [archived measurements][render-measurements].

Let the game itself produce a frame every VI. Simulation steps are tied to
input samples, and the race loop drains them before drawing. Three things
have to hold for the higher sampling rate to retain stock speed:

- **The game's two frame limiters have to be lifted together**, so a frame
  really does happen every VI: the pre-swap VI wait at `0x8000159C`, and
  the race's input poll divider (1 at `0x80037B44`). Both are described in
  [what holds racing at 30 fps](#what-holds-racing-at-30-fps).

- **Logic that advances once per frame, instead of by the sample step, has to
  be found and changed.** Statically, the frame paths `func_8000C560` /
  `func_8004E950` and their callees; live, by comparing 30 and 60 fps for
  race clock against wall time, lap time under fixed input, menu and HUD
  animation, AI pace, demo and replay playback, and audio sync.
- **The physics step has to be sound at a 1/60 s sample step.** The
  [audit](#native-60-fps-option) establishes the substep selection and tests
  numerical integration; fixed-input laps and collision behavior still need
  comparisons in the running game.

Any change that lifts the limiter belongs behind an option, as a query
from the recovered owner.

### Above 60 Hz

The legacy Display and Custom choices control RT64 presentation. The
interpolated choices rebuild race geometry between fixed 30 Hz samples.
At the race draw call (8000C870), the port drains the transform pipeline,
waits for submitted graphics work, and freezes an 8 MiB snapshot. A copy
of the guest register context rebinds the odd floating-point register view
to its own storage. Each extra draw restores a private working image and
rebuilds view-space bounds, ZSort and BOSS geometry using camera, vehicle,
wheel and ground poses from the same point on the display grid.

Car words +B80..+B8C hold transformed bounds. The pointers at +B90..+B9C
belong to the current geometry arena. Each submitted graphics action carries
its image through the renderer fence. Scheduler queues stay live, and the
original race draw owns audio and gameplay effects. An unsupported scene,
multiple views, or an inactive sample clock returns to native presentation.

The [prototype guide](../tools/render_split_prototype/README.md) describes
frozen geometry, pixel comparisons, and the stock/interpolated driving test.
The [PR](https://github.com/alondero/worlddriverchampionship-recomp/pull/61)
records mode coverage, timing and known limits.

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
- **Live task timing.** Time `bossMain`, the RDP sink and the status reads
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
