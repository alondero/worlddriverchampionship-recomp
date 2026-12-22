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
- **career**: the ten accessors menus, saves and progression share, and
  championship race setup (`src/game_career.cpp`, `src/game_championship.cpp`);
- **menu art and text**: title band, separator, ticker, button list, car
  preview load and text placement (`src/game_menu_art.cpp`,
  `src/game_car_preview.cpp`, `src/game_text.cpp`);
- **scene draw and submission**: car loop, course objects, gauge needle, frame
  arena and BOSS frame submission (`src/game_scene_objects.cpp`,
  `src/game_hud_needle.cpp`, `src/game_arena.cpp`, `src/game_frame_submit.cpp`);
- **car effects**: wheels, skid marks and paint (`src/game_wheels.cpp`,
  `src/game_skid_marks.cpp`, `src/game_car_paint.cpp`);
- **input, startup and sound**: pad mapping, brake-light callback, input
  worker, dispatcher and positional sound list (`src/game_input.cpp`,
  `src/game_worker.cpp`, `src/game_dispatcher.cpp`, `src/game_sound_list.cpp`).

`src/native_functions.h` lists the entries the player registers. Bodies that
call translated functions use `src/guest_call.h`, which reserves the original
stack frame and passes o32 arguments. `scripts/gen_syms_toml.py` rejects a hook
or instruction patch on a recovered function. To add one, give it a scenario in
`tests/test_recovered_rom.cpp` and move its hooks to
`tests/fixtures/recovered_hooks.toml`; see
[recovered-function testing](testing.md).

### Remaining hooks

The aim is to need no hooks. 22 translated
functions still own 67 reviewed edits in `rom-symbols.toml`: hooks,
instruction patches and rerouted swap calls. Each goes when its owner is
recovered:

| Owner | Size (bytes) | Patches | Purpose |
| --- | --- | --- | --- |
| `func_80042FA8` | 716 | 1 | audio build retirement skipped by extra draws |
| `func_800013DC` | 780 | 9 | framebuffer swap waits and native 60 fps |
| `func_8004D450` | 844 | 1 | held rumble |
| `func_80016DF8` | 844 | 2 | analog throttle and brake |
| `func_800230D4` | 872 | 2 | track detail and retro graphics |
| `func_80024944` | 1012 | 2 | super blur |
| `func_80068AA8` | 1084 | 2 | lap count and Arcade profile |
| `func_8001FC64` | 1212 | 1 | sound parameters skipped by extra draws |
| `func_8002343C` | 1272 | 1 | track-section visibility |
| `func_80012354` | 1328 | 12 | bird's-eye camera and blend rate |
| `func_800364A0` | 1344 | 1 | EVILROB |
| `func_8004E950` | 1376 | 1 | menu warp |
| `func_80043274` | 1512 | 1 | audio build skipped by extra draws |
| `func_80043A30` | 1600 | 1 | one-shot voice pitch |
| `func_8000C560` | 2576 | 3 | race warp and display-rate draw |
| `func_8003BC50` | 2896 | 3 | boot warp |
| `func_800218F0` | 3072 | 6 | car distance, detail, size and visibility |
| `func_8000FC18` | 3228 | 1 | overscan |
| `func_80046D40` | 5148 | 5 | race information and results layout |
| `func_800369E0` | 5440 | 1 | race warp and custom grid |
| `func_8000E1F4` | 5552 | 6 | trackside cameras |
| `func_8002E13C` | 6492 | 5 | race HUD layout |

The generator also publishes the JAL link at calls to the career accessors, and
relocates the track-section list in `func_8002343C` and `func_800218F0`. The
links go when the menus that call the accessors are recovered.

Other `[native]` entries in `rom-symbols.toml` remain classified as `ignored`
("Ignored or native") rather than complete decompilation replacements:

- runtime, audio, Controller Pak, motor, and RSP bridges (`wdc_get_count`,
  `wdc_motor_*`, `wdc_ai_*`, `wdc_set_event`, `wdc_sp_*`, `wdc_pfs_is_plug`,
  `wdc_pak_*`, `wdc_invalidate_cache`);
- shared-tail assembly helpers in `src/guest_math.cpp` (`wdc_length3`,
  `wdc_distance3`, `wdc_distance2`, `wdc_length2`, `wdc_compare_string`), which
  retain computed-return-address register contracts for N64Recomp compatibility.

High-value future work is not simply the next large unnamed function. Prefer
owners in the table above, where one replacement retires several
address-specific patches.

The target remains 100% decompilation. The route is incremental and evidence
led: recover complete units, prove them independently, harden the data model,
then undertake preservation matching without mixing that baseline with port
enhancements.
