# Runtime reference

The intended runtime path is the shared N64ModernRuntime implementation:
translated guest threads and RDRAM are owned by librecomp/ultramodern, with
RT64 receiving graphics work and the host owning SDL presentation.

## Developer checkpoint boundary

`game_dispatch_scenes`, recovered in `src/game_dispatcher.cpp`, owns the render/game
dispatcher loop. It reloads the u32 callback at `frame_callback`, then calls it. The
save-state tick runs before that reload on every loop iteration. Recognized
callbacks are `menu_run_frame` (menu) and `race_run_frame` (race); loaders are excluded.
`next_race_kind` is the u32 scene ID, and `80092360..800923FF` is the race setup.
The tick copies the low 8 MiB allocation without changing its word-swapped
layout. See [save-state workflow and limits](../debugging.md#development-save-states).

Race identity checks compare configuration offsets `00..27` (participant
counts/model grid) and `70..87` (course/layout/mirror/variant/laps/mode), as
constructed by `career_setup_quick_race`. The full `0xA0`-byte structure is live race state:
for example, `8004CC00/14` stores `+68` during play. Comparing every byte
rejected a measured F8 load three seconds after F7 in the same practice race.
Live fields are restored from the checkpoint without requiring equality.

Pinned ultramodern stores a native `UltraThreadContext*` in each guest
OSThread. Patch 0019 registers live contexts on creation, removes them on
destruction/termination, validates the complete roster and its queue metadata,
and prepares a scratch snapshot. Saves zero those pointers; loads reconnect
them to the current process before publishing RAM. Roster addresses must be
8-byte aligned and the runtime's full OSThread must fit in the snapshot.
No guest scheduling call may occur between preparation and publication.
This is pointer repair, not native stack or scheduler serialization.

All translated calls to the measured `osGetCount` entry at `80071930` route
through `wdc_get_count`. Its host-owned atomic bias initially equals zero.
A successful checkpoint load resets that bias to the difference between the
current native count and the saved guest count, modulo 2^32. This preserves
RAM clock-anchor ages without rebasing the host timer thread or guessing a
list of game clock fields. It does not restore native register-held samples.

## Custom starting grid

The race loader `race_load` (`src/game_race_load.cpp`) applies the settings
after the warp setup and before loading vehicles. The USA config at `next_race` holds u32 participant
counts at offsets `00` and `04`, model IDs at `08..27`, palette IDs at
`28..47`, zero-based starting positions at `48..67`, and mode at `84`.
The loader passes the model and palette words to `car_load_by_model_number` at
`80037034..40`. Mode 3 (Arcade Race) assigns positions in reverse slot order
at `80068D24..38`. Mode 2 (Championship) fills them from entrant order at
`80067FE4..80067FF0`.

The dispatcher writes the selected model and palette words for active CPU
slots. Native setup or retry restores the starting grid before each load, so
the loader can apply the latest choices to the live config. This leaves
the cached setup at `saved_race` available for retries.

## Input-worker startup ordering

The USA initializer `input_worker_start` creates thread 9 (entry `input_worker_thread_entry`,
priority 11, OSThread at `sample_worker_thread`). The ROM starts it at `0x8002CCF4`
before initializing the eight input snapshots at `sample_snapshots`, stride `0x200`.
Each snapshot contains four `0x7C`-byte controller records; `input_attach_records`
and `input_bind_record_to_pad` set their pad pointers and snapshot back-pointers.

A Windows boot reproduced a preemption before that loop: the worker reached
`input_map_controller_actions` with snapshot `sample_snapshots` and a null pad pointer at offset
`0x74`, then faulted reading the pad's status byte. All eight snapshots were
still uninitialized, and the creator was suspended in `osStartThread`.
Other boots passed this point, making splash-screen failure timing dependent.

The recovered `input_worker_start` in `src/game_worker.cpp` starts the thread after
the initialization loop.
The scheduler and input-reading code retain their existing behavior.

`wdc_startup_rom` executes the recovered initializer and both real ring
initializers. Its OS-start boundary checks all 32 pad pointers and back-pointers
immediately, modeling a worker that preempts its creator. It checks fresh
initialization and reinitialization, exactly one start per creation, the worker
identity, and preserved stack/callee-saved registers. The ROM's own
order fails this test before the first worker start completes. Run it with
`ctest --test-dir build -R wdc_startup_rom --output-on-failure` after regeneration.

On 2026-10-23 the regenerated startup was compiled and linked into the Windows
D3D12 player using the existing dependency/build objects. Three fresh
15-second diagnostic runs passed the transition and exited with the expected
diagnostic code 2; a separate run stayed alive for several minutes and rendered
the 3D intro. The focused startup regression, 17 existing CTest entries, nine
Python tests, documentation, repository-hygiene and whitespace checks passed.
This was an incremental player rebuild, not a clean build or full-race test.

## Expansion Pak renderer reservations

The port reserves `0x80600000..0x806EFFFF` for the two enlarged packet arenas,
`0x80700000..0x807BFFFF` for the enlarged primary race draw arena,
`0x807C0000..0x807C3FFF` for enlarged depth sort tails,
`0x807C4000..0x807C5FFF` for packing the [port's own saves](career.md#native-saves), and
`0x807F2880..0x807F387F` for the track-section list. These ranges sit
above the ROM's 4 MiB heap and inside the 8 MiB RDRAM copied for
development checkpoints. Runtime patch data starts at
`0x80801000`. See [distance and detail](visibility.md).

## BOSS graphics task

`src/boss_rsp.cpp` is the RSP as a device: its status, its signals and the RDP
ranges, which it passes to RT64. Each BOSS graphics task runs there
synchronously on the graphics worker, in one of two ways (`WDC_BOSS_BACKEND`):

- **Native**, the default: `src/boss_native.cpp` reads the task's lists from
  RDRAM and runs them. It has all commands that the game's tasks use, those
  for sound included. `src/boss_kernels.cpp` has the triangles, points, lights,
  matrices and sound, in plain C++ and with vectors: AVX2 where the processor
  has it, and NEON on arm64.
- **Translated**: `bossMain` in the generated `src/aspMain.cpp`. A task whose
  constants or flags are not the game's goes here in any case, with a warning
  in the log.

That choice is made before a task starts, because its output cannot be taken
back. A command in the middle that no list of the game has, such as an unknown
number, a matrix at an address that is not a multiple of 16 or reflections from
a single light, ends the program with "BOSS did not finish".

The native code gives the same bytes as the translated microcode: RDP
commands, their ranges, other writes to RDRAM, the data memory that later
commands can read, and signals at the same point among them. That includes
results out of range, where each half of a number saturates on its own, and the
carry that one command leaves for the next. It writes RDP commands directly
where the RDP reads them, and packets and lists are not copied first. Points
and matrices stay in the RSP's data memory, because the game's lists name
places there.

What remains of the waits belongs to the game's protocol:

- At the end of the frame list BOSS waits for SIG0, because the CPU may still
  build the scene list.
- Before each signal, and before that wait, the RDP finishes the commands it
  has. From then on the CPU may write textures and read what was drawn.

`wdc_boss_native_diff_tests` compares the two on tasks made up from random
commands, and on captures in `artifacts/boss/` if there are any.

The generated BOSS code writes RDRAM only through `wdc_boss_dma_write` (`src/boss_dma.h` is force-included into
`src/aspMain.cpp`), and the native code announces its writes while a task is
recorded. `WDC_BOSS_CAPTURE` records one task, and `wdc_boss_bench`
replays it offline; see [BOSS task capture](../../tools/boss/README.md). OS
event registration lives in `src/boss_events.cpp`, so the replay tool links
the device without the guest OS.

For offline task profiling, live timing methods and historical measurements,
see [Rendering and frame rate](../rendering.md#measuring-frame-time).

### Quick Race car preview reload

The menu's preview loader at `car_preview_load` can overwrite car texture commands
still referenced by the previous BOSS main list. Changing class or car can
make BOSS read a zero command and exit on an invalid microcode jump.

The port tracks submissions at `osSpTaskStartGo`. The recovered loader in
`src/game_car_preview.cpp` waits until BOSS finishes or reaches the EndMainDL wait for SIG0. In the USA
microcode, `0x11AC` marks the main list done in DMEM byte `0x941`, then
`0x1138` polls SP_STATUS. The menu builds the next sublist after the reload
and publishes it at the call to `frame_run_scene_list` from `0x8004EBDC`. BOSS can then
read the updated car data and finish the task. [Issue #63](https://github.com/alondero/worlddriverchampionship-recomp/issues/63)

Runtime patches must be listed in `patches/README.md`, applied by the scripts,
and accompanied by a focused reproducer or test. A patch that is useful to a
general upstream project should also be compared with upstream before being
kept locally.
