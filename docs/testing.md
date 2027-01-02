# Testing

Tests should cross the smallest useful seam and use the strongest repeatable
evidence available.

| Evidence | Use |
| --- | --- |
| Host unit test | Pure policy, parsing, math, or classification |
| Synthetic RDRAM test | Guest-memory layout and byte-order contracts |
| ROM-backed test | Translated function or display-list boundary |
| Bounded end-to-end run | Startup, renderer, audio, input, or device path |
| Manual capture | Visual acceptance only, with exact repro details |

For a repeatable run through the ordinary game executable, use the
[runtime scenario runner](runtime-verification.md). It drives the guest
controller and checks race identity, simulation progress and renderer activity.

Run the source-only checks from the repository root:

```bash
python -B scripts/check_docs.py
python -B scripts/check_repo.py
python -B scripts/check_guest_names.py
python -m unittest discover tests
git diff --check
```

The source-check workflow runs on every push and pull request. It also checks
that no ignored files are tracked and scans Git history for credentials with
[Gitleaks](https://github.com/gitleaks/gitleaks).

## ROM-free host tests

This mode builds the same C++ host-test targets used by the player build,
without compiling the player, renderer, frontend or ROM translation. It uses
headers from pinned public dependencies and the full desktop patch series. From a fresh checkout:

```bash
bash build.sh --patches-only
cmake -S . -B build-host-tests -G Ninja -DCMAKE_BUILD_TYPE=Release -DWDC_TESTS_ONLY=ON
cmake --build build-host-tests --parallel 2
ctest --test-dir build-host-tests --output-on-failure --no-tests=error
```

On Windows, use the native CMake and MinGW tools described in
[Building](../BUILDING.md), and set `Python3_EXECUTABLE` to the actual Python
executable if CMake finds a Windows Store alias. MinGW's `bin` directory must
be on `PATH`: the compiler proper (`cc1.exe`) needs the MinGW runtime DLLs,
and without them CMake's compiler check fails with "The C compiler ... is
broken" rather than naming the missing DLL. The patch helper restores the
paths a series owns before applying it, so it is safe to run against a tree a
player build already patched. `git apply --reverse --check` cannot verify that
state for patch 0014, because patch 0016 rewrites the context it matched.
`tests/test_patch_series.py` covers the helper on a synthetic repository,
`tests/test_patch_manifest.py` checks that `patches/series.txt` lists every
patch once, and `tests/test_build_scripts.py` keeps patch names out of the
build scripts.
`wdc_rom_path` covers missing-ROM discovery and working-directory, executable-directory,
and `.z64`/`.n64` precedence without a ROM.

## Frame rates

`wdc_race_clock`, `wdc_race_motion` and `wdc_frame_rates` need neither ROM nor GPU. They
check the timing of pictures, where the race is shown between two samples, and that every
step of a race is the original one at each rate; the
[timing reference](reference/timing.md#checks) has the details. `wdc_picture_readback` checks
which pictures come back to RDRAM for the glows. In the player,
[compare whole races](runtime-verification.md#compare-frame-rates) and run
`scenarios/race-transition.json` and `scenarios/warp-exit-restart.json`, which enter and leave
races at 90 fps.

`wdc_frame_rates` also plays 300 steps with the replay director at every speed, goes back to 120
and runs to 300 again, which must give the same bytes. `wdc_replay_director` and `wdc_photo_mode`
check the keyframes, the playhead, the cameras and the PNG files.

## ROM-backed and player checks

`wdc_savestate`, `wdc_savestate_automatic`, `wdc_savestate_automatic_load`
and `wdc_savestate_invalid_config`
exercise real slot I/O and the patched runtime thread registry over synthetic
RDRAM: deferred requests, settle/fade gating, byte-exact restoration, context
replacement, stale thread cleanup, count-clock wrap/rebasing, malformed files,
scene/race/queue/frame-rate mismatch rejection, and preservation of the previous slot
after write failure. These do not establish live renderer or race reliability;
see [development checkpoints](debugging.md#development-save-states).

Once the ROM and generated image exist:

```bash
cmake --build build
ctest --test-dir build --output-on-failure
```

`wdc_startup_rom` checks that the translated input-worker startup initializes
every controller snapshot before making the worker runnable, including on
restart. See [startup ordering](reference/runtime.md#input-worker-startup-ordering).

`wdc_projection_rom` compares the production projection entry against the
frozen enhanced USA ROM translation. It also compares the recovered stock
policy against the stock translation. Both references are generated
independently from the accepted USA ROM with the production mappings,
ROM transforms and patch inputs outside this entry. The test checks
ordered helper calls, argument bits, helper memory inputs and outputs, the real
matrix allocator, final registers and independent RDRAM banks. It covers all
nine descriptors, the layout selector and both split-screen partitions,
window aspect and distance settings, and the ROM allocator's low-space path.
Negative controls change a matrix word, normalization, call order and bytes
outside the write set. `wdc_projection_descriptor_guard` checks deliberate
address rejection at the production entry. `wdc_projection_runtime` uses
the production overlay registration and an isolated mod game ID. It checks
exact lookup and rejection of entry/return hooks and ordinary, forced and
offline replacements at the projection entry. An ordinary ROM entry verifies
accepted replacements, hook order, duplicate and offline conflicts, and
unload restoration. Every case checks that direct and indirect projection
calls retain aspect, range, normalization and the published matrix. See the
[projection entry contract](reference/renderer.md#projection-entry-contract).

```bash
cmake --build build --target wdc_projection_rom_tests
ctest --test-dir build -R "wdc_projection_" --output-on-failure
```

`wdc_depth_sort_rom` compares the recovered depth-sort entry with independently
recompiled stock and frozen-hook USA references. It checks ordered allocator,
diagnostic and table-initialization calls, argument and result bits, the full
post-call register context and all 8 MiB of RDRAM across alignment, race,
distance, cap and low-space cases. Its extractor rejects a changed entry
prologue, return boundary, direct caller/callee edge, incoming interior edge
or raw entry pointer. `wdc_depth_sort_guard` rejects malformed scene addresses.
`wdc_depth_sort_runtime` checks exact overlay lookup,
rejection of hooks and replacements at the protected entry, ordinary control
replacement and hook ordering, duplicate/offline conflicts and unload.

```bash
cmake --build build --target wdc_depth_sort_rom_tests
ctest --test-dir build -R "wdc_depth_sort_" --output-on-failure
```

`wdc_rt64_missing_texture_*` and `wdc_rt64_texture_replacement_*` drive RT64 with raw RDP commands on a Vulkan device
and read the pixels back from RDRAM. They need the real renderer, a display and
Vulkan, but not the ROM; without a display or Vulkan CTest reports them as
skipped. `undefined`, `regrown` and `evicted` draw from a tile without a texture,
which crashed llvmpipe before RT64 patch 0035. `lod` draws two textures selected
by LOD, the race-load crash that patch 0037 avoids. `reused` draws a texture that
was loaded into an old frame buffer's memory, which patch 0038 fixes, and `grown` checks
its page hashes when a frame buffer grows. `farthest` looks for pixels missing from
triangles at the farthest primitive depth, which patch 0043 fixes.

```bash
cmake --build build --target wdc_rt64_missing_texture_tests wdc_rt64_texture_replacement_tests
xvfb-run ctest --test-dir build -R "wdc_rt64_" --output-on-failure
```

`wdc_postfx_gpu_*` run the shaders of the picture effects on such a device and check what comes
out: how the glow falls off, that the tone curves rise and stay below white, that speed blurs the
edges but not the middle, and that shaders with nothing to do change no pixel. `wdc_postfx_config`
covers the presets and the numbers that the shaders get, without a device.
`wdc_render3d` checks the arithmetic of the modern renderer without a device: depth from 0.2 m to 20 km, culling against
a brute-force search, that the shadow cascades hold everything in view and stay on their texels, and
that meshes are closed, face outward and have whole normals and indices, and that pictures of packs replace, mirror and decode as they should. `wdc_render3d_gpu_*` draw small worlds and read them back:
which of two boxes is in front, shadow, headlights, clear coat at a flat angle, soft shade, wet roads, distant smoke and sparks, and a model over another picture.
`wdc_render3d_gltf_*` do the same with glTF files: where wheels, calipers and the steering wheel come to lie, that every triangle
is drawn, the light of a material's numbers and normal map, leaves that are cut out, and a broken file that gives way to the next mod.
`wdc_vfx_particles` checks the effects by themselves: that 10,000 steps of sparks stay within the pool, how sparks fall and end, that a
brake disc's heat follows its equation at every step length, when an exhaust pops, 2,048 tire marks and more, and where it rains.
`wdc_vfx_rom` lets the recovered contact code hit a wall and another car and compares the sparks' place with the point worked out by hand.
`wdc_tuning_rom` also brakes one of the ROM's cars on a wet road.
On Windows the GPU tests use Direct3D 12, which the checks on GitHub do not run. Run them there
after a change to these passes:

```powershell
cmake --build build --target wdc_postfx_gpu_tests wdc_render3d_gpu_tests
ctest --test-dir build -R "wdc_(postfx|render3d)_gpu" --output-on-failure
```

`wdc_recovered_rom` covers the bodies in `src/native_functions.h` that the ROM oracle
below does not, mostly those where the port changes something on purpose. It
translates the original functions twice with the pinned recompiler: with no
port edits, and with the hooks they carried before recovery
(`tests/fixtures/recovered_hooks.toml`). For 300 seeds per function, or more for the
menu pages, it compares
the native body with both: ordered calls, arguments and the vectors they point to, stack depth and watched
memory at each call, then all RDRAM outside the body's own frame, preserved
registers and accessor results. Callees are recorded, not run. They return
seeded values, overwrite the caller-saved registers and may change guest state,
so a body that reads a global at the wrong time fails. Input-worker startup and
the view layout are compared only with the hooked reference, because the port
changes their order and margins on purpose. The frozen hooks call today's policy queries, which have their own
tests. A second run of the motion blur switches its cheat off inside the body, as
the options screen can, and must match a run with the cheat left on.
A native entry with neither a scenario nor a place in the oracle fails.

```bash
cmake --build build --target wdc_recovered_rom_tests
ctest --test-dir build -R wdc_recovered_rom --output-on-failure
```

`wdc_draft_oracle` checks every function in `src/drafts/` against the ROM bytes
with a short automatic search. It is a smoke test: the longer search that
decides whether a draft counts is
`python -B tools/decomp/drafts.py --verify build/wdc_draft_oracle`. See
[Drafts are not recovered source](decompilation.md#drafts-are-not-recovered-source).

`wdc_rom_oracle_0` to `_15` run the same oracle, with a longer search, over the
recovered sources in `WDC_ORACLE_SOURCES`, which is nearly the whole game. Recovered
source writes the ROM's float literals as C++ constants, so the search leaves those
alone. A function fails when a body differs from the ROM, or when fewer than 20
inputs gave a comparison, for instance because its range checks refused the rest.
Each shard takes under a minute; `ctest -j` runs them side by side. While working on
one file, `python -B tools/decomp/unit.py src/<file>.cpp` compares just that one.

The other ROM tests run original bodies around a port change. `RecompiledFuncs` holds
no body for recovered source, so `tests/translate_rom.py` translates the ROM once more
into the build tree, with every function the oracle finds equal to its source. No
player links that translation.

The oracle uses `mmap`, POSIX signals and interval timers, so CMake builds it on
Linux only and says so elsewhere. **On Windows the functions in
`WDC_ORACLE_SOURCES` have no ROM comparison.** Run these tests on Linux before
changing those sources. CI has no ROM and runs none of the ROM tests.

`wdc_physics_guards` needs no ROM and runs on every system. It gives recovered
physics null, uncached, misaligned and truncated ranges, negative sizes and a
track segment with too many walls, and requires each to stop at the check.

`wdc_warp` checks strict request parsing, invalid-input preservation and guards
against boot/transition writes. `wdc_warp_rom` compares all 6,090 combinations
of 58 layouts, 35 models and three Quick Race modes against the translated
native constructor. It also checks native fade requests, lap-dependent arcade
AI profiles, byte-exact career restoration, register preservation, retry cache,
one-shot application and queued repeats. Only guest debug printing is stubbed;
scene cleanup and rendering are outside this fixture. `wdc_warp_exit_rom`
runs the recovered menu frame `8004E950` through the reported chain to `800565E0`, the real warp
constructor closure, and the native selection setup. It proves that a warped
Arcade exit and the native control complete while the same state-36 chain with
a null selected record still crashes in a child process. The extractor rejects
missing chain edges and unresolved computed control flow. A separate execution of the recovered boot scene
stubs presentation/input/SDK boundaries and asserts that pending warps retain
the Pak scan and skip interactive dialogs. These are setup checks, not completed races. `wdc_quick_race_laps` checks the
saved count: course default leaves the looked-up count, Arcade and Time Attack
replace it for 1 through 10, 15, and 20, Practice is left unchanged, an explicit
warp count wins, and the Arcade profile register uses the game's 2, 3, 4, or 5
lap column.

With the frontend enabled, `wdc_input` exercises SDL virtual-gamepad hotplug,
native profile evaluation/remapping/persistence, analog axes and overlay input
gating without a ROM or GPU. Its startup fixture checks mapping file discovery
and precedence, registration of already-connected devices and handle release
after a duplicate add. `wdc_frontend_settings` checks staged host-owned
graphics settings, the track and car detail choice, live lap counts, the
opponent grid, the session Cheats tab, and the pending-open
gate. Build these targets
explicitly if only frontend checks are needed:

```bash
cmake --build build --target wdc_input_tests wdc_frontend_settings_tests
ctest --test-dir build -R "wdc_(input|frontend_settings)$" --output-on-failure
```

See the [input reference](reference/input.md) for ownership and test limits.

`wdc_driving` checks pedal publication and guest-record bounds with synthetic
RDRAM. `wdc_cheats` checks the session unlock queries against synthetic car, team
and track records, original effect flags and ending requests, checking that
guest bytes stay unchanged. `wdc_cheat_camera` checks local camera eligibility,
parameter values and preservation of native fields. `wdc_cheats_rom` executes
the recovered career accessors with every cheat on, checking that saving and
progression still see the stored career. `wdc_driving_rom`
runs the recovered input, drivetrain, engine and steering code and the translated
helpers against USA ROM constants and controlled car parameters. It verifies
progressive throttle/brake torque, reverse and full-power digital overrides,
with stock results for untagged input. The frontend tests also cover Driving
defaults/persistence/reset and virtual-gamepad pedal release gating. These
checks do not validate physical pedal compatibility or racing feel.

`wdc_camera_update_rom` compares the recovered camera update with a separately
translated USA ROM reference whose top-down and blend-rate hooks are frozen.
It executes the update's real helper closure on independent RDRAM banks and
compares call order, stack depth, first argument and scene bytes at helper entry,
then preserved registers and all RDRAM outside the update's own frame after return. It uses both local camera records, runs the
translated `8000FAE8` initializer, and runs the translated dispatcher slice
through the call at `8000F684` using a fixture for the dispatcher's saved
arguments. Cases cover position initialization, heading fallback, cuts,
obstruction-ring hits and misses, settings changes at blend entry, invalid
scales and consecutive updates. It compares the effective top-down
offset and the blend weight, accounting for the frozen reference's temporary
fields, and verifies the untouched authored words at every production boundary.
Every call's other arguments are `wdc_recovered_rom`'s part. See [camera update inputs and helper calls](rendering.md#camera-update-inputs-and-helper-calls).

`wdc_results_rom` runs the recovered results drawer, text blitter and frame
packet allocator with prebuilt text objects; texture loading and unrelated
menu branches are stubbed. It compares the title and every field of eight
results rows between normal and H-RES pictures at five uncropped scroll
offsets: H-RES must keep native heights and texture steps while restoring the
ROM's doubled positions. At the settled scroll value it requires the
first-place row below the results clip, checks that true 480-line menus
keep the ROM's geometry, and checks invalid-descriptor fallback. It does
not run a race or validate GPU output.

Headless runs must have a bounded frame/VI budget and a machine-readable result
when they are used in CI. A passing process exit alone is not proof that the
game reached the intended scene or submitted a graphics/audio task.

`wdc_frame_rates` runs the race frame, race sample, countdown, replay controls,
recorder and HUD on synthetic RDRAM, with test doubles for physics, cameras and
drawing. It draws at nine rates from 31 to 1000 Hz, evenly and with six of seven pictures
left out, and compares every step with the original rate bit for bit: the clock, blinking and
release of the countdown, also when held in between; both cars' whole records; both players'
recorded controls through slow motion, pause and single steps; and a time attack's ghost.
The rev needle must turn as fast as the original one. It needs no ROM.

The port's own race features have focused tests without a ROM. `wdc_assists` checks the aids'
curves and limits, and `wdc_driving_aids` drives a car through the recovered tires, steering
and forces on flat ground: a full stop, a corner exit under power and an induced slide.
`wdc_race_config` covers the choices, the countdown and the rules kept with a recording, and
`wdc_race_tuning` the computer drivers' pace and catching up, and that the fog never writes
the course's map. `wdc_race_telemetry` checks what the panel shows, `wdc_camera_modern` the
camera and mirror, `wdc_drs` the controller of dynamic resolution, `wdc_perf_metrics` the
performance display, and `wdc_experience_preset` that every setting is in a preset or listed as personal.

`wdc_asset_mods` loads models that it makes: a car with all its parts, without some of them, cut off or changed
at every place, too large, and with a missing picture. It also checks `mod.json`, the order, dependencies,
overrides, and names and links that lead out of a mod. `tests/test_mod_sdk.py` checks that the mod tool has
the game's limits, and its test car. Set `WDC_ASSET_MOD_TESTS` to the built `wdc_asset_mod_tests` to load
that car as the game does.

`wdc_framerate_rom` executes the translated steady-state swap, controller
callback, wheel animation and numerical integrators. A controlled VI queue
checks the race's two waits and the faster menus' one, pending messages, delayed
buffer landing and settings changed while a worker runs. Wheel angles and the controller
action lifetime do not depend on the setting, and what the menus count by the picture counts
30 times a second. Integrators run all 16 components
against a controlled decaying force at two step lengths; vehicle forces and
track collisions are outside that fixture. `wdc_startup_rom` also checks the
recovered startup, divider and tick pair before worker preemption.
It also runs the real replay initializer and both players' RLE decoders on a
synthetic stream for 60 VIs. Intro/demo scenes `0x11..0x13` must consume exactly
30 recorded inputs, with identical steering and elapsed time at every setting, and the
following practice race keeps its 30 samples a second.
`wdc_render_boundary_rom` exercises the translated race drawing root with
zero, one and two views. Its actual car-field reset, sound-event rollover and
cleanup helpers show that drawing twice asks for sounds twice, which is why a picture
between two samples must not; drawing, submission and sound consumption are test doubles.
It checks view addresses, call order, register preservation and repeated-call
sound-list changes.

The graphics/frontend checks cover opt-in defaults, persistence, Apply/Discard
and restoring defaults, and that older frame-rate settings still load.

The first-playable headless diagnostic exits 2 on its 15-second limit and is
not a CI success gate. See [acceptance evidence](first-playable.md) for the
separately verified windowed practice-driving path. Synthetic tests cover
guest-memory math/string contracts and startup cache-marker transformation.
Audio tests use a synthetic circular buffer and an SDL device stub; they do
not require a physical audio endpoint. Graphics tests check that saving before
configuration-path initialization preserves live settings and leaves the
working directory's files untouched. They also include migration of
old forced-4:3 preferences to the camera-aware window aspect, and persistence
of an explicit Original choice in the new schema.
The RSP packed-load test runs the actual dependency helpers on synthetic DMEM,
covering all unsigned byte values, vector elements, byte alignment and wrapping.
The raw RDP clipping test uses a synthetic triangle and the vertex shader's
homogeneous GPU clipping rule to reproduce visible coverage loss from an
off-screen negative W. It verifies restored coverage and perspective texture,
depth and shade values, clips positive-W off-screen coverage, and preserves
fully visible and visible-singularity cases. Extreme finite inputs exercise
bounded polygon storage and attribute-overflow fallback.
An offset-aware standard four-sample MSAA fixture checks that conservative
clipping retains edge coverage at 1x, 2x and 3x, including fractional scissors.
The raw RDP edge test counts GPU sample centres left uncovered between two
neighbours at 1x, 2x, 4.8x and 8x. It uses a synthetic pair with 10-bit slopes
and a pair reduced from a captured Hawaii frame (rounded coefficients, no
command words); the three-point reconstruction fails both. It also checks
that exact coefficients preserve the original four-sample MSAA coverage
while newly covered samples and emitted vertices stay within the guard band,
and that attribute-plane offsets and interpolated shade match the original
plane. Inverted spans and YM outside YH..YL retain the original valid Y
intervals before the coverage guard is applied. A shared H/L fixture models
the half-output-pixel offset and 8-bit GPU vertex snapping at 1x, 2x, 4.8x and
8x with single-, two- and four-sample positions. It retains the rounded
slopes and inverted corners that the earlier fixture avoided. The unbroken-H fallback fails it; the bounded outer-edge
coverage guard passes, including translated and mirrored geometry. Additional
checks bound the guard, preserve Y endpoints and empty spans, and verify that
attributes still use the original coefficient plane. Every geometry fixture
calls the production guarded-trapezoid function; there is no separate
unguarded/fan test path. Continuous minor edges with unequal slopes must
share identical vertices at YM, while original jogs in both directions remain
unchanged. Slopes outside the command's Y range cannot enlarge the guard.
This is a host coverage model, not a GPU or reference-console comparison.
`tests/test_rdp_seams.py` covers the capture decoder and seam measurement in
`tools/rdp/` with the same synthetic encoding.

`wdc_boss_capture` covers the BOSS task capture format with synthetic memories:
N64 byte order on disk, status-read run-length recording and in-order playback,
the write journal's first-write semantics, and rejection of truncated or
out-of-bounds, misaligned or over-limit files. `wdc_rsp_dma` also checks that
the journalled range equals what the patched runtime DMA helper writes.

`wdc_boss_dma_seam` pins the compile-time seam the capture depends on: the
generated BOSS unit is compiled with `src/boss_dma.h` force-included, and
that header's `DO_DMA_WRITE` override must win over the runtime's macro.
`tests/test_boss_seam.py` checks the same wiring from the build's side, so the
seam cannot be dropped from the compile line without a test failing. It also
checks the pinned runtime header, which is what carries the seam in CI: the
generated unit is not built there, and a new pin that renamed the macro
would leave the override quietly dead.

`wdc_boss_replay` covers the replay contract without a ROM or a capture: a
scripted stand-in for the generated microcode reads the recorded SP_STATUS
values, writes DP ranges and restores DMEM, and the test checks that the
recorded reads are consumed in order, that an over-read or an under-read is
reported, and that no game event is posted during a replay. Its live-task
fixture also checks the Quick Race reload wait while BOSS is queued and while
it still reads the old material data. The reload can proceed at BREAK or the
EndMainDL handoff. At the handoff, BOSS sees the new data after the menu
publishes SIG0. It also checks that no SP event overtakes the RDP commands
before it. `wdc_rdp_worker` sends ranges of many sizes through the RDP thread
and checks their bytes and order, the wait for them, and that a full sync is not
held back. `wdc_boss_bench`
is the regression check against real captures: it must reproduce a capture's
RDP output exactly on every iteration, and it must not signal the game. Its
argument handling is in `tools/boss/boss_bench_args.h` and is checked by
`wdc_boss_bench_args` without a capture, because the bench needs one to do
anything: the count of timed iterations must be a plain number from 1 to
1,000,000, so a count that would wrap the bench's loop and never end is
refused. See [BOSS task capture](../tools/boss/README.md).

`wdc_profile_report` covers the profiler's report with no build and no
profile: reading the bench's sample file, rejecting a malformed line, reading
the generated RSP labels, splitting addr2line's output into frames, reading
the executable's image base and size, dropping the samples that fall outside
that image, and grouping samples by label, by IMEM window and by innermost
function.

`wdc_controller_pak` covers device reporting, raw-image byte order, block and
guest-buffer boundaries, ID protection, bank selection, failed publication,
and preservation of malformed files. `wdc_pfs_rom` is registered only when
the local USA ROM and generated CPU sources exist. It extracts the translated
SDK call closure into the build tree and exercises initialization/checking,
note allocation, write, reload with fresh guest RAM, read, free space and file
metadata. SI lock queues and the timer count are replaced in this
single-threaded harness; no Pak filesystem call is mocked. Missing translated
bodies fail generation.

`wdc_rumble` checks motor identity, errors, no guest-memory access (including a
null-RDRAM call), filesystem preservation, absent ports and short lease. Its per-device output
fixture checks idle suppression, active refresh, exactly one stop and recovery
after a failed stop before driver caching. `wdc_rumble_rom` extracts the real
USA detection/request/timer and filesystem bodies and verifies pulse start/stop
while a note is allocated, written and reopened using the same primary Pak
object. A separate unpatched translation of the original motor initializer
compares its full 104-byte result against ROM-measured stores, using controlled
Controller Pak probe responses; virtual detection must leave the filesystem
object entirely unchanged. Reference code and recompiler inputs are generated
only in the build tree; production generated files are untouched. The effect
engine, gameplay predicate, callback setter and filesystem are translated.
The fixture compiles the pinned runtime's real controller-query source with
the port's device callback. `osContInit` populates the boot status; the worker
snapshot, query start/result and detector follow the pinned ROM call order.
The controller type is checked as guest bytes `00 05`. The first query has
no accessory transition, so detection must leave the motor uninitialized.
The timer's independent mode gate initializes before the first successful
effect, using the real predicate and startup callback. Callback selection,
later pause coverage and SI completion delivery are controlled.
The four initial mode/request gate words are asserted from the loaded ROM
image and again after the selected startup/query sequence, with no fixture
writes to those words before the first Init/Start. Later pause coverage writes
1 and then 0 to `8007D858`, asserting 1 before restoring 0. The input reference
inventories the observed values, ROM offsets, writers and deliberate controls.
No direct native Init or unused standalone helper enables that first effect.
The fixture also exercises the Pak menu's delete/count path with motor status
mask `0x08` clear. The full status/bank reader inventory is in the input reference.
`wdc_input` observes rumble through SDL's virtual
gamepad callback, including a transient stop failure, live strength, zero mute, settings/focus capture,
shutdown and detach. These are deterministic host/ROM checks, not a physical
controller playthrough. See [input](reference/input.md#rumble-alongside-saves).

`wdc_camera_rom` extracts the real camera/perspective/matrix call closure.
It loads ROM constants into word-swapped RDRAM and supplies a deterministic
camera and framebuffer descriptor. It checks wider horizontal projection and
visibility with unchanged vertical/depth terms, points newly entering the view,
16:9/ultrawide and narrow windows, and non-square-pixel framebuffer modes.
Zero/negative output dimensions are tested immediately after a wide camera,
checking that scale, projection and horizontal visibility return to 4:3.
CTest bounds this translated execution with a 30-second timeout.
Only display-list allocation is replaced in the projection closure. A separate
layout fixture retains the ROM's display initialization, descriptor lookup,
mode selection, scene partition arithmetic and rectangle writer. Framebuffer
allocation, orientation setters and heap clearing are outside that seam.
It checks full-screen bounds and horizontal/vertical split boundaries, plus
displayed projection proportions and horizontal culling in normal/Hi-Rez racing,
menu and cinematic modes at 4:3, 16:9, ultrawide and narrow output. Logical
picture dimensions are used independently of allocated buffer dimensions.
The test compiles the pinned RT64 VI decoder and extracts the production
presenter's coordinate transforms, substituting only GPU interfaces. Both VI
fields give 80 presentation cases. Reference dimensions are independent ROM/VI
measurements rather than fields read by the camera hook. All nine descriptors'
logical/buffer dimensions are checked before layout, and the boot camera runs.
A 96-case layout/variant/player sweep selects only modes 1, 3, 6 and 8. Seven
malformed size pairs at four output widths and pixel corrections 1/2 exercise
56 fallback cases. Relative to the valid correction-1 camera at that size,
the expected cull extent doubles and horizontal matrix term halves for correction
2; vertical/depth terms stay fixed. This rejects substituting plain 4:3 for the
ROM aspect. The first malformed state warns once per process.
The renderer reference records the decoded VI sizes, distinct render/presentation
aspects and mode 3's existing four-row sampling estimate.
The layout sweep also checks the race-HUD configuration the selector copies: in
every mode-6 case `wdc::hud::race_panel` must return the same bytes a normal
race with that player count copies, and mode 8 keeps its own entry. The needle
fixture also checks H-RES Y at 4:3 and 16:9. In mode 6
`wdc::hud::native_layout` clears the vertical flag before the needle builder
runs, so Y stays at the normal layout's value. Mode 3 keeps the builder's
doubled Y. A clear flag leaves Y unchanged. `wdc_hud_triangle` checks both HUD
layout queries without the ROM: modes 6 and 8 keep the normal layout, and mode
6 switches to the one- or two-player normal configuration. Mode 3, mode 1 and a
bad descriptor pointer keep the ROM's values. It also checks that needle
alignment leaves Y alone. `wdc_hud_stream` checks that the graphics worker
passes H-RES rectangles unchanged, aligns bracketed ones and fills menu art,
also when a chunk splits a rectangle. It does not call RT64.
Missing/indirect calls fail extraction.

`wdc_hres_layout_rom` checks what the drawers emit where the port fills the window with
the H-RES picture. The pause panel, credits and versus places must equal the ROM's H-RES
rectangles squeezed to half height about the centre line, as a console shows them. The
countdown must equal the normal picture's.

`wdc_hud_intro` uses synthetic RDRAM for the championship race-information
overlay. It checks marker begin/end pairing, repeated-entry behavior, the
cosmetic full-arena fallback, native text-coordinate selection in a doubled
240-line picture, and left/right/center rectangle classification.
`wdc_hud_intro_rom` executes the recovered scene-0xA
branch with prebuilt text objects and requires exactly one bracket plus
normal-resolution geometry in a doubled buffer. These tests do not validate
live GPU output.

`wdc_visibility_rom` exercises the recovered car-detail selector, car
visibility decisions, track-detail buckets and the port's larger linked-section list.
It tests stock/enhanced thresholds through 8x and bounded Unlimited, live
restoration, preserved near/side and section rejection beyond the original
64 slots, mode remapping, short loops, zero-count Unlimited expansion and
invalid extension links.
It compares the recovered polygon insertion with the ROM's on random models.
`wdc_visibility_guard` requires broken section links to be refused, and
`wdc_course_sections_rom` compares the section walk with the ROM from every
section of every course and on altered ones.
`wdc_polygon_room` needs no ROM: it checks that polygon packets never reach the
command list of a frame that runs out of memory. Neither does `wdc_track_seams`, which
checks that no slit is left between two sections whose points were rounded apart.
Packet allocation and non-decision setup are explicit boundaries; final BOSS
rendering is not mocked as a passing visual test. See
[distance and detail evidence](reference/visibility.md).
`wdc_scene_room` needs none either: it runs the draws of cars, sections, objects,
sky, tire marks and smoke in frames whose memory runs out.

Windows host CI requires VirtualAlloc write-watch and checks the number of dirty pages restored. Linux exercises the full-copy fallback. Both paths compare restored bytes.
