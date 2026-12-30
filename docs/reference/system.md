# System services

Boot, threads, memory, files, controllers and faults: what the rest of the game
stands on. The [runtime reference](runtime.md) covers the host side.

## Button codes

`button_codes_match` runs for each of the four controller records on every sample. It
keeps the last 32 changes of the low half of the actions, releases included, in a
ring at record `+2C` (u16, newest at index `+6C`, older ones after it) and
compares them with 22 codes at `button_codes`: pairs of an entry and a sequence, newest
change first, ended by `FFFF`. A match calls the entry with the record, the ring
and the sequence, none of which the entries use.

The codes that unlock something change the career at `career`. The others flip
words the drawing code reads. Oddities of the ROM:

- The red tire mark code replaces the loaded track's 8 by 16 mark colors at
  `skid_marks`. Turning it off does not bring them back.
- Super blur flips bits `A0` of the blending word `picture_blur`, which fades use too.
- `button_code_team_specials` only prints; the switch of `button_code_switch_without_known_effect` has no known effect.
- The two camera codes act on the views as they are and are not undone by a
  second entry.

[Original button cheats](../research/original-button-cheats.md) lists every code.

## Cartridge reads and packed files

Reads use a ring of 32 OSIoMesg at `cartridge_requests` and are cut into pieces of 4 KiB.
`cartridge_reads_outstanding` counts the reads under way; `cartridge_wait_all_reads` waits for all of them.
Reads put off with `cartridge_delay_read_keep_cache` queue at `cartridge_delayed_reads` (`0x14` bytes: out, start,
end, length or 0, keep cache; room for 256, unchecked) until `cartridge_start_delayed_reads`.

A packed file is two big-endian u32, packed bytes (these eight included) and
unpacked bytes, then blocks. A block starts at an even address with a u32
length and holds one zlib stream of up to 16000 unpacked bytes.
`cartridge_unpack_file` reads a block into one buffer while it unpacks the other.

It can also work in steps with a `0x20`-byte stream: `+00` source, `+04` out (0
before the first step), `+08` buffers, `+0C` which half is next, `+10/+14` packed
and unpacked size, `+18` packed bytes left, `+1C` length of the block being read.
No caller uses this. The car loader's incremental mode resets the stream at
`car_load_stream` and then unpacks the whole file at once.

Memory from the top down: recording buffers (`race_recording`), then the two block
buffers (`cartridge_fixed_buffers`), then the heap. `800C81D0/D4` bound the memory offered to
zlib.

## Display modes

`display_describe_modes` fills nine descriptors of `0x74` bytes at `display_descriptors` once, at
boot. Offsets: `+00/+04` picture width and height, `+08/+0C` the size of the
full screen in the same pixels, `+10` pixels per line in RAM (all s32), `+14`
pixel aspect and `+18` picture aspect (float32), `+1C` shape bits, `+20` how many
axes of the full screen exceed 320x240, `+24` the OSViMode.

| Mode | Picture | Full screen | Notes |
| --- | --- | --- | --- |
| 0 | 320x240 | 320x240 | boot |
| 1 | 320x240 | 320x240 | races; second field one line later |
| 2 | 256x384 | 256x384 | |
| 3 | 320x480 | 320x480 | menus |
| 4 | 640x240 | 640x240 | |
| 5 | 640x480 | 640x480 | boot screens |
| 6 | 320x240 | 320x480 | letterbox of 3, moved two pixels sideways |
| 7 | 640x120 | 640x240 | letterbox of 4 |
| 8 | 640x240 | 640x480 | letterbox of 5 |

Shape bit 0 marks pixels wider than tall, bit 1 narrower, bit 2 VI registers
adapted from a libultra mode. MPAL consoles get MPAL timing, all others NTSC.
The sideways shift is applied while mode 8 is built but lands in mode 6.

A change passes through four pointers: requested `requested_display` (`display_request_mode`),
drawn `display` (`display_select_descriptor`), queued `queued_display` and shown `shown_display` (both
moved by `framebuffer_swap`). `clear_frames` counts frames that still clear the whole
picture after a change.

## Fault reports

- Thread 5 (priority 50, stack `fault_stack`, `0x800` bytes) waits for
  `OS_EVENT_FAULT` and prints the faulted thread's number with the text at
  `fault_reason`. The retail debug print `sdk_rmonPrintf_empty` discards its output.
- `fault_note_failed_check(text)` is what failed checks call. It stores the text and
  returns: it does **not** stop the game. Its call to the report passes no
  thread, for which the report prints nothing.

## Shared memory pool

`src/game_heap.cpp` owns the RAM between the game's variables and the fixed
buffers at the top of the first 4 MiB.

| Address | Contents |
| --- | --- |
| `heap_start`, `heap_end` | start and end of the pool; the start is always `variables_end` |
| `heap_frame_buffer_bytes` | bytes reserved for the frame buffers at the start |
| `heap_free_end` | offset of the lowest allocation |

- At boot the end begins at `heap_usable_end`. The two input recordings (2 * `0x37B0`
  bytes) and the two fixed buffers for packed blocks (`0x7D00` bytes) are taken
  off it. A pool below `0x248000` bytes only causes a debug message.
- Allocations go downwards in units of 16 bytes. They are freed all at once, by
  `heap_free_all`, which first waits for the graphics tasks.
- Nothing checks for exhaustion: an allocation that is too large overlaps the
  frame buffers.
- `heap_reserve_frame_buffers` reserves by size alone and always returns the pool's start, so
  changing the display mode moves the boundary but not the first frame buffer.

## Boot and idle thread

`boot_then_idle_thread` lays out memory, describes the display modes, clears both
framebuffers, starts the VI manager with a black screen and the PI manager,
patches cache hints into three drawing routines (`cache_patch_polygon_functions`), starts the
crash handler and the game thread, and drops to priority 0. The ROM then loops on
one instruction. The port calls the runtime's `pause_self` there, as the generated
code does: guest threads are scheduled cooperatively, and an empty loop would
never give the processor back.

## zlib inflate

The packed files of the cartridge are zlib streams, and `zlib_inflate_blocks_reset` to `zlib_uncompress`
is zlib 1.0.4's decompressor. The source keeps zlib's names; `src/game_inflate.h`
has the structure offsets and the locals (`Cursor`) that infutil.h's macros keep.

| Source | zlib files |
| --- | --- |
| `src/game_inflate.cpp` | inflate.c |
| `src/game_inflate_blocks.cpp` | infblock.c |
| `src/game_inflate_trees.cpp` | inftrees.c |
| `src/game_inflate_codes.cpp` | infcodes.c, inffast.c |
| `src/game_unpack.cpp` | infutil.c, uncompr.c, the allocator |

What differs from zlib, or matters to the game:

- No Adler-32. The check function is 0, so the value compared with a file's
  Adler-32 is still the header's method byte, `0x78`. Every file therefore ends
  in `Z_DATA_ERROR`, "incorrect data check", after all of its data has come out.
  Callers ignore the status.
- Without an allocator in the stream, `inflateInit2_` installs the game's, which
  takes memory from the block at `unpack_memory` (start, end) and never frees. When
  no block is offered it blanks the screen for two frames and reuses the last
  block given to `unpack_pool`.
- The tables for fixed codes are built on first use, in 530 entries at
  `zlib_fixed_mem`; `zlib_fixed_built` says that they exist.
- `inflate_fast` claims the cache lines of its first 256 output bytes, and loops
  forever when a distance entry links to `0x10001`. Why is unknown. The port
  waits there too.
- As in zlib 1.0.4, a code that is incomplete but no longer than 1 bit is
  accepted. Its unused table entry comes from stack memory that nothing wrote.
- As in zlib 1.0.4, both distance errors of `inflate_trees_dynamic` say
  "literal/length", and code lengths stay allocated when a code is refused.

## Controller records

A record is `0x7C` bytes. The game thread's four are at `current_snapshot`; the input
worker's snapshots hold four more each, followed by the sample's length in
seconds at `+1F0`.

| Offset | Type | Meaning |
| --- | --- | --- |
| `00` | u32 | actions held, without the hidden ones |
| `04` | u32 | actions hidden until they are released |
| `08..14` | float32[4] | repeat timers: up, down, left, right |
| `18`, `1C`, `20` | float32 | stick x, stick y, steering, -1 to 1 |
| `24`, `25`, `26` | s8 | the same in pad units |
| `27` | u8 | leaves out the driving actions |
| `28` | s32 | no controller |
| `2C`, `6C` | u16[32], s32 | changes for the button codes and the newest one |
| `74`, `78` | pointer | OSContPad, snapshot |

Taking a press (`input_take_press`) moves it from `+00` to `+04`, so that it counts
once. `input_apply_hidden_actions` keeps it out of later samples until it is released.

`stick_units_to_fraction` reaches 1 at 70 of the pad's units. For the menus
`stick_as_dpad` turns the stick into D-Pad presses: past 0.6 it presses, repeats
after 0.5 seconds and then every 0.2, and below 0.3 it releases. For driving
`stick_dead_zone_and_curve` applies a dead zone of 0.1 and a square curve.

`rumble_holds` counts who forbids starting or stopping the rumble motors: a read of
the controllers, and the boot code while it looks at the Controller Paks.

## Guest threads

| Id | Entry | Priority | Purpose |
| --- | --- | --- | --- |
| 1 | `boot_then_idle_thread` | 10, then 0 | boot, then idle |
| 3 | `game_thread_entry` | 10 | game: scenes and drawing |
| 5 | `fault_thread_entry` | 50 | crash handler |
| 9 | `input_worker_thread_entry` | 11 | input worker, see `input_worker_start` |
| 10 | `rsp_event_thread_entry` | 60 | RSP task done, to queue `rsp_done` |
| 11 | `rdp_event_thread_entry` | 60 | display processor done, to `rdp_done` |
| 12 | `cartridge_event_thread_entry` | 60 | cartridge read done, to `cartridge_reads_done` |
| 13 | `retrace_thread_entry` | 127 | retrace, to `retraces` and the input worker |
| 14 | `reset_button_thread_entry` | 120 | reset button |

Threads 10 to 13 note in the profiler when a unit falls idle and pass the event
on. Retrace messages are dropped when their queue is full; the
others wait. `cartridge_reads_started` and `cartridge_reads_finished` count cartridge reads started and finished.

The reset button's thread silences the sound, including the 16 KiB already mixed
at `output_ring`, blanks the screen and sets `game_halted`. That word is what makes
`framebuffer_swap` stay in its silencing loop until the console resets.

`frame_callback` is the function the frame loop calls, `before_swap_callback` one called once at
the next swap.

## Unpacking

`src/game_unpack.cpp` completes the zlib 1.0.4 of `src/game_inflate.cpp`:
`inflate_flush`, the allocator and `uncompress`, which `cartridge_unpack_file` calls for
each block of 0x3E80 unpacked bytes.

- zlib's memory comes from a pool of two words, the next free byte and the end.
  Nothing is freed; the pool goes as a whole. Running out stops the game with
  "Insufficient memory for zcalloc".
- The allocator aligns its result to 8 bytes but does not count that padding, so
  a pool must start aligned.
- `uncompress` returns a zlib status that the game ignores.
- The symbol of `inflate_flush` also holds `adler32` at 80040360 and
  `zlibVersion` at 80040530. Nothing calls them.

## Input samples

A worker thread, `input_worker_thread_entry`, reads the controllers at a steady rate while a
race draws at its own. It waits on the queue `sample_worker_wakes`, to which the VI thread
sends 0 at every frame of the display, and adds a snapshot to a ring of eight at
`sample_snapshots`. When eight wait, it drops the new one. `input_take_oldest_sample` moves the oldest
into the game's records at `current_snapshot` and returns 0 when there is none.

A snapshot is `0x200` bytes: four controller records of `0x7C`, float32 seconds
since the last sample at `+1F0` and a u64 time at `+1F8` in CPU counts of 64/3 ns.

The [timing reference](timing.md) says what samples drive.

| Address | Type | Meaning |
| --- | --- | --- |
| `sample_step` | u64 | Counts between two samples; 0 to measure them |
| `sample_clock`, `sample_last_stamp` | u64 | The clock, and the clock at the last sample |
| `sample_last_count` | u32 | Last CPU count |
| `sample_worker_running` | s32 | The worker is running |
| `samples_waiting`, `oldest_sample` | s32 | Samples that wait, number of the oldest |
| `sample_poll_divider` | s32 | Ticks to leave out between two samples |
| `sample_ring_lock`, `serial_bus_lock` | | Locks of the ring and of the controller bus |

The worker also serves the Controller Pak page (requests 0 to 9 on the queue
`pak_requests`; 9 repairs a pak's identification), looks for paks that were plugged
in, and steps the rumble motors. `input_worker_end` ends it: with both locks held it
is between two samples, and its thread is stopped and destroyed.

## Rumble effects

The state for two pads is at `rumble_pak_present`: u8[2] Rumble Pak present, then s16[2]
each: `+04` effect pending, `+08` motor on, `+0C` on time, `+10` off time,
`+14` time to the next switch, `+18` time left. All times count polls of the
input worker, whose thread runs the effects (`rumble_detect_paks_and_pulse`). A new effect is
dropped while one is pending and in a replay.

`rumble_had_pak` (s32[2]) says whether the pad had any Pak at the last query. A Pak
that appears between two queries is tested for a motor.

`rumble_update_driving` chooses the effect. Impact or scrape of strength s > 1: on for
`s / 2` polls rounded, up to 7, in 10. A crash of strength 128 or more above
5 m/s: one pulse of 1 poll and another for each 16 above 128. Otherwise, above
5 m/s, the ground: `rumble_surfaces` is u8[6][3] by surface (off time after a crash,
ground on time, ground off time). The off time grows by a poll for each 4 m/s
below 30, the on time by one for each 20 m/s above 10. A zero gives no rumble.

## Cache instructions added at boot

`cache_patch_polygon_functions` runs `cache_patch_function` on three drawing functions, `polygon_bucket_sky`,
`polygon_sort_into_buckets` and `polygon_clip_and_add`, before anything calls them. Their source marks the places
where a `cache` instruction belongs with `xori rt, base, N << 12 | 0xBFD`; the
first marker of a group says in N how many there are. Marker `i` becomes
`cache Create_Dirty_Exclusive_D, i * 16(base)`, which claims a data cache line
without reading it from memory. If a move into `base` follows within six
instructions, it is removed and the stores in the twelve instructions behind the
markers use `base` themselves.

In the USA ROM this changes 17 words. `scripts/rom_transforms.py` makes the same
changes before the translation, so the recompiled functions are the finished
ones. The function still runs on the guest's copy of the code, which nothing
executes.

## Frame bar

The game still records what each frame spends its time on. `profiler_start_span` ends the
open span of one of five tracks and starts another with a colour; labels are
passed but not kept. There are two banks, swapped by `profiler_end_frame` with the
picture; `profiler_bank` is the one being recorded.

- `profiler_spans` holds 128 spans a track, 5 tracks a bank: u32 colour (RGBA 5551
  twice) and u32 end, in ticks of 46.875 MHz since the frame started.
- `profiler_open_spans` holds the number of the open span of each. Span 0 ends at 0. When
  126 is open it is ended and written over.
- `profiler_draw_bar` draws the last bank at the right, time downward, with a line
  every 1/60 s. The full height is the longest recent frame. It grows at once
  and shrinks by 1/60 s after 30 frames, between about 1/20 and 1/4 s. Two bars
  show how full the command (`scene_commands_capacity`) and packet (`packet_capacity`) arenas are from
  each end.
