# Decompilation approach

Status: **Active direction**. The long-term target is complete, preservation-quality
decompilation. The current replacements are complete behavioral reconstructions,
not byte-matching builds of the original source.

This page has two parts. The first is the project-neutral approach shared with
sibling static-recompilation ports such as
[Automobili Lamborghini: Recompiled](https://github.com/alondero/automobililamborghini-recomp/blob/main/docs/decompilation.md).
The second records how this repository applies it. The current generated report
is the [decompilation progress map](decompilation-progress/index.html).

## Why decompile when static recompilation already runs?

Static recompilation answers an execution question: it translates original
machine code into native code. Decompilation answers an ownership question: it
recovers what the program means. The important product is not merely another
way to run the game. It is readable logic, named data, explicit invariants,
and behavior that can be changed safely.

The practical benefits are:

- fewer fixed addresses, register assumptions, stack offsets, and instruction
  hooks;
- safer gameplay, rendering, input, and content enhancements;
- stable mod seams that can be documented without exposing raw memory;
- better debugging because knowledge lives in types, names, tests, and invariants;
- deterministic comparison against the original program instead of repeated
  rediscovery;
- a cleaner preservation record for future ports, regional comparison, and
  research;
- eventually, the option to compile more of the game as ordinary native source
  rather than as machine-translated output.

These benefits arrive incrementally. A project does not need to wait for 100%
coverage before a migrated system becomes easier to maintain.

## What 100% means

Three different measurements must not be conflated:

1. **Coverage:** every original code body, data layout, and asset reference has
   a readable owner.
2. **Assurance:** the reconstruction is verified. Behavioral equivalence is a
   useful intermediate stage. Byte-identical preservation is the stronger final
   evidence for code where the original bytes and build process are known.
3. **Execution architecture:** the game may still run through a static
   recompilation pipeline even after a function is reconstructed. Moving to a
   natively compiled decompilation runtime is a separate migration.

A clean 100% target therefore means more than translating every function once.
It means a coherent source baseline, correct data ownership, a reproducible
preservation check, and a clear separation between retail behavior and port
enhancements. Enhancements should layer on top of that baseline rather than
being hidden inside it.

Data and assets are part of the complete preservation target, but the current
progress report measures declared code entries and code bytes first. A future
report revision should add data coverage only after data ownership is defined
well enough to measure honestly.

## Drafts are not recovered source

`src/drafts/` holds machine-structured C++ for most functions that have no
recovered source yet. Control flow, calls and memory accesses are explicit and
checked against the ROM; names, types and meaning are not recovered. That is a
different claim from the readable source this page asks for, so a draft:

- never counts in the source percentages; the report shows drafts as a separate
  "Verified draft" state;
- counts even there only while `src/drafts/verification.txt` says that it
  agreed with the ROM body on every defined input, on at least 20 of them,
  reaching at least 80% of its instructions. The record holds a hash of each
  draft, so an edit drops the verdict until the draft is verified again;
- is not built into the player, which still runs the static recompilation.

A few functions have no draft: the exception, interrupt-mask and TLB code that
is made of processor-control instructions, two unsigned float conversions that
depend on processor rounding flags, and `func_8003E6E0` and `func_80028314`,
whose drafts disagree with the ROM on malformed input. Others stay partial,
usually because they poll device registers, which the oracle does not model.

A draft is a starting point: it saves the reading of machine code, not the
understanding of the game. See [turning a draft into source](#turning-a-draft-into-source).

## Rules of the approach

1. **Migrate complete behavioral units.** Do not call a convenient block a
   function when the original boundary is unknown. Shared tails and alternate
   entries belong to the same analysis until their relationship is proven.
2. **Evidence precedes names.** Unknown fields remain unnamed. Generated C and
   decompiler output are leads, not proof.
3. **Use an independent oracle.** Compare persistent memory and ordered service
   calls against the original body. The oracle must not reuse the production
   reconstruction as its own evidence.
4. **Preserve original entry behavior.** Entry addresses, indirect callers,
   mod-hook regeneration, byte order, field widths, units, timing, and failure
   behavior remain compatibility requirements.
5. **Separate retail behavior from enhancements.** A behavior-preserving core
   comes first. Port settings and enhancements enter through explicit,
   documented seams.
6. **Keep host services outside gameplay.** Devices, files, windows, renderer
   backends, Android lifecycle, and frontend policy remain host-owned. Guest
   source owns game rules and game state.
7. **Treat regions as separate until proven.** A matching name or instruction
   sequence does not authorize installing one region's replacement at another
   region's address.
8. **Move settled knowledge into durable form.** The result belongs in source,
   tests, symbol data, and stable documentation rather than only in a pull
   request or investigation note.

## Stages

### Stage 0: inventory and boundaries

Build a trustworthy symbol table, correct split or merged functions, identify
alternate entries, and record static callers. Classify stubs, native runtime
replacements, overlaps, and unclassified bytes. This stage is not optional:
bad boundaries make later percentages meaningless.

### Stage 1: behavioral source ownership

Recover a complete unit in readable source. Preserve unknowns explicitly.
Compile it through the existing guest pipeline when that pipeline is still the
production runtime. Verify it against an independent original-body oracle and
run the normal port checks. Most current migrations are at this stage.

### Stage 2: system hardening

Connect recovered functions through recovered data structures rather than
isolated address bindings. Replace private host shortcuts with named guest or
mod capabilities. Retire hooks only when their complete owner is understood.
At this stage, a system becomes maintainable rather than merely translated.

### Stage 3: preservation hardening

Reconstruct original file, data, compiler, assembler, and link behavior well
enough for byte-identical output where that is achievable. Keep enhancements
outside the preservation baseline. A byte-matched body is stronger evidence
than a finite behavioral matrix because the comparison is exhaustive for that
body's bytes.

### Stage 4: native integration

Decide whether the executable still needs machine-translated runtime plumbing.
A complete decompilation can initially continue through that pipeline for
compatibility. Replacing emulated-memory and recompiled-register machinery
with native objects is a separate architectural migration and should not be
pretended to happen automatically at 100% source coverage.

## Measurement contract

The checked-in [decompilation registry](../decompilation.toml) is the source
of truth for complete source replacements. The generated report reads that
registry, the generated symbol table (`worlddriverchampionship.syms.toml`), and
the generated recompilation configuration (`worlddriverchampionship.us.toml`).
It reports:

- **function entries:** complete source-owned entries divided by independent
  declared entries. A replacement can list non-independent split fragments in
  its `absorbs` field; those fragments are excluded from the denominator
  instead of being counted as remaining work;
- **code bytes:** ranges covered by complete source replacements divided by
  declared function ranges. Ranges are unioned within each code section and
  then summed, so overlays that reuse one runtime address remain distinct
  bodies;
- **byte-matched bytes:** the subset with byte-identical preservation evidence;
- **verified drafts:** functions and bytes with a draft whose verification
  counts, reported beside the source percentages and never added to them;
- **overlapping declarations:** bytes named by more than one entry, reported
  separately rather than counted twice in the headline percentage;
- **mixed-source bytes:** source coverage that also has a non-source
  declaration. These bytes remain visible instead of being silently treated as
  exclusive ownership;
- **unclassified bytes:** bytes inside a code section but outside every
  declared function range.

Function count and byte count answer different questions. A small helper and a
large renderer or physics updater each count as one function, but their byte
impact is very different. Alternate entries and shared tails can overlap, so
summing declared function sizes is not a valid total. Absorbed split fragments
do not compete with their complete replacement for display area. For genuinely
overlapping independent entries, the report's function-size map divides shared
bytes among the covering entries only for display; the headline byte percentage
uses union ranges.

A percentage is evidence about declared code only. It is not a claim that data,
assets, regional overlays, or native runtime integration are complete.

## Adding a replacement in this repository

1. Select a complete unit using maintenance impact, feature value, behavior
   risk, and oracle feasibility.
2. Prove its boundaries, incoming edges, outgoing calls, data references,
   widths, units, owner thread, game phase, and failure behavior against the
   supported USA ROM.
3. Add or update its `[[replacement]]` entry in
   [decompilation.toml](../decompilation.toml) with the source file,
   documentation, verification, and status. Use `behavioral` until a byte-matched
   preservation check exists; reserve `matching` for that stronger state.
4. Implement the complete replacement in `src/` with explicit guest-memory
   range checks and documented contracts. Keep host settings and diagnostics
   behind narrow value-returning queries.
5. Verify against the original body (host guard tests, ROM-backed tests, and
   runtime checks as appropriate).
6. Regenerate `worlddriverchampionship.syms.toml` and
   `worlddriverchampionship.us.toml` via `scripts/gen_syms_toml.py`, which
   reads `decompilation.toml` so replaced symbols are included in `ignored`.
7. Run the focused checks, then regenerate and verify the progress report:

```text
python -B scripts/gen_syms_toml.py
python -B tools/build_decompilation_progress.py
python -B tools/build_decompilation_progress.py --check
python -B -m unittest tests.test_decompilation_progress -v
```

The generated HTML report is checked in so a reader can inspect the current map
without Python, a ROM, or a build tree. It contains no ROM bytes. Because
`worlddriverchampionship.syms.toml` and `worlddriverchampionship.us.toml` are
gitignored and generated from a local ROM, the ROM-free CI suite validates the
registry and tool contracts without requiring the ROM, while local verification
with a ROM regenerates and checks the report directly.

## Turning a draft into source

1. Find the function in `src/drafts/` and verify that the draft still agrees:

```text
cmake --build build --target wdc_draft_oracle
python -B tools/decomp/drafts.py --verify build/wdc_draft_oracle func_80000470
```

   After editing drafts, `--stale` in place of a symbol verifies whatever
   `--check` reports.

2. Work out what it does, with its callers and callees. Name the state it
   owns, replace offsets by shared constants or accessors, and simplify. The
   same command re-checks each step while the function is still a draft.
3. Move it to its owner in `src/`, remove it from `src/drafts/`, and follow
   [Adding a replacement](#adding-a-replacement-in-this-repository).

`tests/oracle/oracle.cpp` explains the automatic oracle and its limits. In
short, it runs the ROM bytes in a small interpreter on inputs it finds by
itself, and compares calls, live arguments, memory and results. It discards
inputs that divide by zero, meet NaN or convert an out-of-range float. It knows
nothing about threads, timing, devices or the display processor. It builds on
Linux only; see [testing](testing.md).

## Applying the same interface to another static-recompilation project

Keep the interface contract stable even when project details differ:

- a versioned `decompilation.toml` registry at the project root;
- complete replacement entries with symbol, label, unit, status, source,
  evidence document, and verification summary;
- the same `behavioral` and `matching` status meanings;
- generation inputs that consume the registry rather than maintaining a second
  replacement list;
- a deterministic self-contained HTML report generated by the same tool;
- overlap-aware byte measurement and explicitly reported unclassified bytes;
- no hand-edited percentages.

`absorbs` and `notes` are optional. Every other replacement field is required
so the map links evidence rather than presenting an unsupported percentage.
The symbol input is TOML with one or more `[[section]]` tables containing
`name`, `rom`, `vram`, `size`, and a `functions` array of `name`, `vram`, and
`size`. The recompilation configuration uses `[patches]` with `stubs` and
`ignored` arrays.

## Current World Driver Championship application

[decompilation.toml](../decompilation.toml) records every complete behavioral
replacement. None is byte-matched preservation. They group into these units:

- **camera projection and depth sort**: `src/game_projection.cpp`,
  `src/game_depth_sort.cpp`;
- **career**: the ten accessors menus, saves and progression share, whether menus
  offer the GT1 series, and championship race setup (`src/game_career.cpp`, `src/game_championship.cpp`);
- **menu frame, art and text**: menu loop and attract sequence, title band, separator, ticker, button list, car
  preview load and text placement (`src/game_menu_frame.cpp`, `src/game_menu_art.cpp`,
  `src/game_car_preview.cpp`, `src/game_text.cpp`);
- **menu pages**: opening, drawing, moving through and leaving every page, the car and
  event lists, track layouts, car details and the pause menu (`src/game_menu_pages.cpp`,
  `src/game_menu_lists.cpp`, `src/game_menu_tracks.cpp`, `src/game_car_details.cpp`,
  `src/game_pause_menu.cpp`);
- **boot and race frame**: boot scene, race loader, and one race frame from input to
  results (`src/game_boot.cpp`, `src/game_race_load.cpp`, `src/game_race_frame.cpp`);
- **scene draw and submission**: view layout, scene and chase cameras, race HUD and texts, car loop and draw, visible track sections, course objects, gauge
  needle, frame arena, motion blur, BOSS frame submission and framebuffer swap
  (`src/game_scene_layout.cpp`, `src/game_scene_camera.cpp`,
  `src/game_camera_follow.cpp`, `src/game_race_hud.cpp`, `src/game_race_text.cpp`,
  `src/game_scene_objects.cpp`, `src/game_car_draw.cpp`,
  `src/game_track_list.cpp`, `src/game_track_section.cpp`,
  `src/game_hud_needle.cpp`, `src/game_arena.cpp`, `src/game_frame_blend.cpp`,
  `src/game_frame_submit.cpp`, `src/game_swap.cpp`);
- **race setup**: Quick Race configuration (`src/game_race_setup.cpp`);
- **cars**: dynamics setup, wheels, skid marks and paint
  (`src/game_car_setup.cpp`, `src/game_wheels.cpp`,
  `src/game_skid_marks.cpp`, `src/game_car_paint.cpp`);
- **race physics**: engine and gears, steering, tires, suspension, integration,
  ground, wall and car contacts, and the vector library; see the [physics reference](reference/physics.md);
- **input, startup and sound**: pad mapping, brake-light callback, human
  drivetrain, rumble, input worker, dispatcher, car sound events, positional
  sound list, voice mixer and audio buffers (`src/game_input.cpp`, `src/game_drivetrain.cpp`,
  `src/game_rumble.cpp`, `src/game_worker.cpp`, `src/game_dispatcher.cpp`,
  `src/game_car_sound.cpp`, `src/game_sound_list.cpp`,
  `src/game_audio_build.cpp`, `src/game_audio_retire.cpp`).

`src/native_functions.h` lists the entries the player registers. Bodies that
call translated functions use `src/guest_call.h`, which reserves the original
stack frame and passes o32 arguments, leading floats in f12 and f14 included.
Read a session setting once per body, because the options screen can change it
from another thread. `scripts/gen_syms_toml.py` rejects a hook
or instruction patch on a recovered function. To add one, build its source into
`wdc_draft_oracle` through `WDC_PHYSICS_SOURCES`, or, when it needs a fixture,
give it a scenario in `tests/test_recovered_rom.cpp` and move its hooks to
`tests/fixtures/recovered_hooks.toml`; see
[recovered-function testing](testing.md).

### Hooks

No translated function owns a hook or an instruction patch in
`rom-symbols.toml`. Recover the owner instead of adding one.

The generated recompiler configuration has no hooks either. Its instruction
patches only drop cache operations, which coherent host memory makes
redundant, and expand the ROM's cache markers.

Other `[native]` entries in `rom-symbols.toml` remain classified as `ignored`
("Ignored or native") rather than complete decompilation replacements:

- runtime, audio, Controller Pak, motor, and RSP bridges (`wdc_get_count`,
  `wdc_motor_*`, `wdc_ai_*`, `wdc_set_event`, `wdc_sp_*`, `wdc_pfs_is_plug`,
  `wdc_pak_*`, `wdc_invalidate_cache`);
- shared-tail assembly helpers in `src/guest_math.cpp` (`wdc_length3`,
  `wdc_distance3`, `wdc_distance2`, `wdc_length2`, `wdc_compare_string`), which
  retain computed-return-address register contracts for N64Recomp compatibility.

High-value future work is not simply the next large unnamed function. Prefer
units that let another one stop reading raw guest offsets.

The target remains 100% decompilation. The route is incremental and evidence
led: recover complete units, prove them independently, harden the data model,
then undertake preservation matching without mixing that baseline with port
enhancements.
