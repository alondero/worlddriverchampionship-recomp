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

`src/drafts/` holds machine-structured C++ for some functions that have no
recovered source. Control flow, calls and memory accesses are explicit and
checked against the ROM; names, types and meaning are not recovered. That is a
different claim from the readable source this page asks for, so a draft:

- never counts in the source percentages; the report shows drafts as a separate
  "Verified draft" state;
- counts even there only while `src/drafts/verification.txt` says that it
  agreed with the ROM body on every defined input, on at least 20 of them,
  reaching at least 80% of its instructions. The record holds a hash of each
  draft, so an edit drops the verdict until the draft is verified again;
- is not built into the player.

What is left there belongs to the Nintendo 64 library, and N64ModernRuntime takes
its place in the player. See [what is not recovered](#what-is-not-recovered).

A draft is a starting point: it saves the reading of machine code, not the
understanding of the game. See [turning a draft into source](#turning-a-draft-into-source).

## Rules of the approach

1. **Migrate complete behavioral units.** Do not call a convenient block a
   function when the original boundary is unknown. Shared tails and alternate
   entries belong to the same analysis until their relationship is proven.
2. **Evidence precedes names.** A confident wrong name is worse than an address.
   What is not understood is called `unknown_<address or offset>` and listed with
   the reason. Generated C and decompiler output are leads, not proof.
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
   [decompilation.toml](../decompilation.toml) with its name, address, source file,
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
python -B tools/decomp/drafts.py --verify build/wdc_draft_oracle cartridge_next_request
```

   After editing drafts, `--stale` in place of a symbol verifies whatever
   `--check` reports.

2. Work out what it does, with its callers and callees:

```text
python -B tools/decomp/context.py cartridge_next_request
```

   This prints the body, who calls it, what it calls and the texts it uses.
   `--code` lists the ROM's instructions. `--data` reads ROM data by name or
   address and lists who uses it.
3. Write it in its owner in `src/`, following the [naming rules](#names-for-addresses-and-offsets).
   Compare the file with the ROM as often as
   you like, without building the player:

```text
python -B tools/decomp/unit.py src/game_vector.cpp
```

   Raise `--seconds`, `--trials` and `--calls` when it reports `THIN` or low coverage.
   Say in the notes what the search cannot reach.
4. Describe the file in a small TOML file, whose format is at the top of
   `tools/decomp/register.py`, and pass it to that script. It edits the registry, the
   list of native entries and the CMake sources together, and removes the drafts.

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
replacement. None is byte-matched preservation. **All of the game's own code is
recovered**, and so is the part of the Nintendo 64 library that needs no hardware:
1,527 of 1,613 functions and 95.7% of the unique code bytes. The
[progress map](decompilation-progress/index.html) has the exact state.

| Area | Sources | Reference |
| --- | --- | --- |
| Car physics and contacts | `game_car_*`, `game_wheels`, `game_engine`, `game_steering`, `game_ground_probe` | [physics](reference/physics.md) |
| Race frame, replays, drivers | `game_race_*`, `game_replay_*`, `game_driver*`, `game_pause_*` | [race](reference/race.md) |
| Track files and use | `game_track_*`, `game_relocation`, `game_course_objects` | [track](reference/track.md) |
| Scenes and packets | `game_scene_*`, `game_polygon_*`, `game_frame_*`, `game_camera_*` | [drawing](reference/drawing.md) |
| Menus | `game_menu_*`, `game_details*`, `game_screen*` | [menus](reference/menus.md) |
| Career, records, Controller Pak | `game_career_*`, `game_pak_*` | [career](reference/career.md) |
| Text and images | `game_text_*`, `game_image` | [text](reference/text.md) |
| Sound and music | `game_audio_*`, `game_sound_*`, `game_voices`, `game_music_*` | [audio](reference/audio.md) |
| Boot, threads, memory, files | `game_threads`, `game_heap`, `game_cartridge`, `game_inflate`, `game_fault` | [system](reference/system.md) |
| Library code | `sdk_*` | [library](reference/sdk.md) |

### What is not recovered

These 86 functions keep their place in the denominator. None is game code:

- **Runtime-owned library calls**, such as `osSendMesg`, `osCreateThread`,
  `osViSwapBuffer`, `osPiStartDma` and the Controller Pak and motor bridges. The
  player never runs the ROM's bodies, so source for them would have no owner here.
- **The library's kernel**: the exception handler, thread dispatcher, interrupt masks,
  TLB and timer registers. These are written in terms of the processor's control
  registers, which the port does not have.
- **Device access**: PI, SI, SP and VI registers, and the VI manager's endless thread.
- **Conversions between floats and 64-bit integers**, which the recompiler supplies,
  and `recomp_entrypoint`, which clears memory and starts the game.

### Limits of the evidence

- The oracle compares behavior on inputs it finds. Most functions reach every
  instruction; the registry's notes name what a function does not reach and why.
- It discards inputs outside what C++ defines, and does not compare a buffer on the
  stack that a body hands to a callee it only records.
- Recovered functions are [protected from code mods](#recovered-functions-and-mods).

### Recovered functions and mods

The player registers recovered functions so that a code mod can neither replace
nor hook them, because the mod loader works on translated bodies. As all game code
is now recovered, an experimental `.nrm` mod that touches a game function is
rejected with "cannot be replaced" or "cannot be hooked". A supported way to change
the game would be a named capability in the source, not an address.

### Rules for this repository

`src/native_functions.h` lists the entries the player registers. Bodies that
call translated functions use `src/guest_call.h`, which reserves the original
stack frame and passes o32 arguments, leading floats in f12 and f14 included.
Read a session setting once per body, because the options screen can change it
from another thread. `scripts/gen_syms_toml.py` rejects a hook
or instruction patch on a recovered function. To add one, build its source into
`wdc_draft_oracle` through `WDC_ORACLE_SOURCES`, or, when it needs a fixture,
give it a scenario in `tests/test_recovered_rom.cpp` and move its hooks to
`tests/fixtures/recovered_hooks.toml`; see
[recovered-function testing](testing.md).

### Names for addresses and offsets

`src/` does not spell a guest address or a field's offset as a number, so a change
to a system starts from its names. `python -B scripts/check_guest_names.py` enforces
this, and a unit test runs it. Drafts, generated files and tests are exempt.

| Number | Its name |
| --- | --- |
| a function | its own, `<area>_<what it does>`; `sdk_<SDK name>` in the library. Memory that holds its address uses `entry::name` from `src/guest_entries.h` |
| a variable, table or buffer | `globals::name`, `src/guest_globals.h` |
| a text in the ROM | `rom_text::name`, `src/guest_texts.h`; the comment quotes it |
| a place inside a function, such as a division's trap | `code::name`, `src/guest_code.h` |
| a field that several systems use | `layout::Car::speed` and others, `src/guest_layouts.h` |
| a field of one system | a constant in that system's header or source |
| an argument on the stack | `argument(rdram, ctx, 5)` for the fifth |

- `globals::race_steps(rdram)` reads or writes the variable; with a const `rdram` it only reads. `globals::race_steps`
  alone is its guest address, and `.address` the same as a `uint32_t`.
- `AT_W(pointer)` and its siblings read or write what a pointer points at, for
  scalars and array elements. The first field of a structure has a name:
  `MEM_W(Scene::left, scene)`, not `MEM_W(0, scene)`.
- An index times the size of a scalar needs no name: `MEM_W(i * 4, table)`.
- A name starting with `unknown_` says that the meaning is not known. Each is in
  [unknown variables and fields](reference/unknowns.md) with what is known. When you
  find out, rename it and drop it from that list; the check compares the two.
- Bugs of the original game stay as they are, with a comment where they happen.
  [Issue 153](https://github.com/alondero/worlddriverchampionship-recomp/issues/153) collects them.

To find what an address from a trace or a debugger is, or who uses a variable:

```text
python -B tools/decomp/context.py --data 0x8007E530
python -B tools/decomp/context.py --data race_steps
```

Tests keep their own addresses where they check these names against the ROM, so
that a wrong name cannot confirm itself.

### Hooks

No translated function owns a hook or an instruction patch in
`rom-symbols.toml`. Recover the owner instead of adding one.

The generated recompiler configuration has no hooks either. Its instruction
patches only drop cache operations, which coherent host memory makes
redundant, and expand the ROM's cache markers.

Other `[native]` entries in `rom-symbols.toml` remain classified as `ignored`
("Ignored or native") rather than complete decompilation replacements. They are the
runtime, audio, Controller Pak, motor and RSP bridges: `wdc_get_count`,
`wdc_motor_*`, `wdc_ai_*`, `wdc_set_event`, `wdc_sp_*`, `wdc_pfs_is_plug` and
`wdc_pak_*`.

High-value future work is no longer the next unnamed function. Prefer data ownership,
such as typed structures in place of offsets, then preservation matching, without
mixing that baseline with port enhancements.
