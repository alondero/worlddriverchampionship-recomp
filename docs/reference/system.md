# System reference

## Button codes

`func_80002E7C` runs for each of the four controller records on every sample. It
keeps the last 32 changes of the low half of the actions, releases included, in a
ring at record `+2C` (u16, newest at index `+6C`, older ones after it) and
compares them with 22 codes at `8007DC48`: pairs of an entry and a sequence, newest
change first, ended by `FFFF`. A match calls the entry with the record, the ring
and the sequence, none of which the entries use.

The codes that unlock something change the career at `80097D00`. The others flip
words the drawing code reads. Oddities of the ROM:

- The red tire mark code replaces the loaded track's 8 by 16 mark colors at
  `800821C0`. Turning it off does not bring them back.
- Super blur flips bits `A0` of the blending word `8007E0AC`, which fades use too.
- `func_80002B08` only prints; the switch of `func_80002B30` has no known effect.
- The two camera codes act on the views as they are and are not undone by a
  second entry.

[Original button cheats](../research/original-button-cheats.md) lists every code.

## Cartridge reads and packed files

Reads use a ring of 32 OSIoMesg at `800AA618` and are cut into pieces of 4 KiB.
`8007D728` counts the reads under way; `func_8000053C` waits for all of them.
Reads put off with `func_80002000` queue at `800A9100` (`0x14` bytes: out, start,
end, length or 0, keep cache; room for 256, unchecked) until `func_80001F1C`.

A packed file is two big-endian u32, packed bytes (these eight included) and
unpacked bytes, then blocks. A block starts at an even address with a u32
length and holds one zlib stream of up to 16000 unpacked bytes.
`func_80002200` reads a block into one buffer while it unpacks the other.

It can also work in steps with a `0x20`-byte stream: `+00` source, `+04` out (0
before the first step), `+08` buffers, `+0C` which half is next, `+10/+14` packed
and unpacked size, `+18` packed bytes left, `+1C` length of the block being read.
No caller uses this. The car loader's incremental mode resets the stream at
`800C6CF8` and then unpacks the whole file at once.

Memory from the top down: recording buffers (`8007DD00`), then the two block
buffers (`8007D860`), then the heap. `800C81D0/D4` bound the memory offered to
zlib.

## Display modes

`func_800006E0` fills nine descriptors of `0x74` bytes at `800AAE38` once, at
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

A change passes through four pointers: requested `8007D758` (`func_8000125C`),
drawn `8007D75C` (`func_800010A0`), queued `8007D760` and shown `8007D764` (both
moved by `func_800013DC`). `8007EDBC` counts frames that still clear the whole
picture after a change.

## Fault reports

- Thread 5 (priority 50, stack `800C79D0`, `0x800` bytes) waits for
  `OS_EVENT_FAULT` and prints the faulted thread's number with the text at
  `80092490`. The retail debug print `func_8006F63C` discards its output.
- `func_8003C8A8(text)` is what failed checks call. It stores the text and
  returns: it does **not** stop the game. Its call to the report passes no
  thread, for which the report prints nothing.

## Shared memory pool

`src/game_heap.cpp` owns the RAM between the game's variables and the fixed
buffers at the top of the first 4 MiB.

| Address | Contents |
| --- | --- |
| `800924A0`, `800924A4` | start and end of the pool; the start is always `800E3880` |
| `800924A8` | bytes reserved for the frame buffers at the start |
| `800924AC` | offset of the lowest allocation |

- At boot the end begins at `803DFFC0`. The two input recordings (2 * `0x37B0`
  bytes) and the two fixed buffers for packed blocks (`0x7D00` bytes) are taken
  off it. A pool below `0x248000` bytes only causes a debug message.
- Allocations go downwards in units of 16 bytes. They are freed all at once, by
  `func_8003C9A4`, which first waits for the graphics tasks.
- Nothing checks for exhaustion: an allocation that is too large overlaps the
  frame buffers.
- `func_8003C95C` reserves by size alone and always returns the pool's start, so
  changing the display mode moves the boundary but not the first frame buffer.

## Boot and idle thread

`func_800027CC` lays out memory, describes the display modes, clears both
framebuffers, starts the VI manager with a black screen and the PI manager,
patches cache hints into three drawing routines (`func_800380A4`), starts the
crash handler and the game thread, and drops to priority 0. The ROM then loops on
one instruction. The port calls the runtime's `pause_self` there, as the generated
code does: guest threads are scheduled cooperatively, and an empty loop would
never give the processor back.

## zlib inflate

The packed files of the cartridge are zlib streams, and `8003CAB0` to `800405C0`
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
  takes memory from the block at `800C81D0` (start, end) and never frees. When
  no block is offered it blanks the screen for two frames and reuses the last
  block given to `800C81D8`.
- The tables for fixed codes are built on first use, in 530 entries at
  `800C81E0`; `80092718` says that they exist.
- `inflate_fast` claims the cache lines of its first 256 output bytes, and loops
  forever when a distance entry links to `0x10001`. Why is unknown. The port
  waits there too.
- As in zlib 1.0.4, a code that is incomplete but no longer than 1 bit is
  accepted. Its unused table entry comes from stack memory that nothing wrote.
- As in zlib 1.0.4, both distance errors of `inflate_trees_dynamic` say
  "literal/length", and code lengths stay allocated when a code is refused.

## Controller records

A record is `0x7C` bytes. The game thread's four are at `800B7400`; the input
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

Taking a press (`func_80003658`) moves it from `+00` to `+04`, so that it counts
once. `func_800032D8` keeps it out of later samples until it is released.

`func_800031BC` reaches 1 at 70 of the pad's units. For the menus
`func_8000351C` turns the stick into D-Pad presses: past 0.6 it presses, repeats
after 0.5 seconds and then every 0.2, and below 0.3 it releases. For driving
`func_80003598` applies a dead zone of 0.1 and a square curve.

`8007D858` counts who forbids starting or stopping the rumble motors: a read of
the controllers, and the boot code while it looks at the Controller Paks.

## Guest threads

| Id | Entry | Priority | Purpose |
| --- | --- | --- | --- |
| 1 | `800027CC` | 10, then 0 | boot, then idle |
| 3 | `8000277C` | 10 | game: scenes and drawing |
| 5 | `8003C7A0` | 50 | crash handler |
| 9 | `8002C500` | 11 | input worker, see `func_8002CB0C` |
| 10 | `800017E0` | 60 | RSP task done, to queue `800AA918` |
| 11 | `80001888` | 60 | display processor done, to `800AA988` |
| 12 | `80001930` | 60 | cartridge read done, to `800A90E8` |
| 13 | `800016E8` | 127 | retrace, to `800AAA28` and the input worker |
| 14 | `800019EC` | 120 | reset button |

Threads 10 to 13 note in the profiler when a unit falls idle and pass the event
on. Retrace messages are dropped when their queue is full; the
others wait. `8007D72C` and `8007D730` count cartridge reads started and finished.

The reset button's thread silences the sound, including the 16 KiB already mixed
at `803F0400`, blanks the screen and sets `8007D76C`. That word is what makes
`func_800013DC` stay in its silencing loop until the console resets.

`8007D848` is the function the frame loop calls, `8007D844` one called once at
the next swap.

## Unpacking

`src/game_unpack.cpp` completes the zlib 1.0.4 of `src/game_inflate.cpp`:
`inflate_flush`, the allocator and `uncompress`, which `func_80002200` calls for
each block of 0x3E80 unpacked bytes.

- zlib's memory comes from a pool of two words, the next free byte and the end.
  Nothing is freed; the pool goes as a whole. Running out stops the game with
  "Insufficient memory for zcalloc".
- The allocator aligns its result to 8 bytes but does not count that padding, so
  a pool must start aligned.
- `uncompress` returns a zlib status that the game ignores.
- The symbol of `inflate_flush` also holds `adler32` at 80040360 and
  `zlibVersion` at 80040530. Nothing calls them.

## Button codes

`func_80002E7C` runs for each of the four controller records on every sample. It
keeps the last 32 changes of the low half of the actions, releases included, in a
ring at record `+2C` (u16, newest at index `+6C`, older ones after it) and
compares them with 22 codes at `8007DC48`: pairs of an entry and a sequence, newest
change first, ended by `FFFF`. A match calls the entry with the record, the ring
and the sequence, none of which the entries use.

The codes that unlock something change the career at `80097D00`. The others flip
words the drawing code reads. Oddities of the ROM:

- The red tire mark code replaces the loaded track's 8 by 16 mark colors at
  `800821C0`. Turning it off does not bring them back.
- Super blur flips bits `A0` of the blending word `8007E0AC`, which fades use too.
- `func_80002B08` only prints; the switch of `func_80002B30` has no known effect.
- The two camera codes act on the views as they are and are not undone by a
  second entry.

[Original button cheats](../research/original-button-cheats.md) lists every code.

## Cartridge reads and packed files

Reads use a ring of 32 OSIoMesg at `800AA618` and are cut into pieces of 4 KiB.
`8007D728` counts the reads under way; `func_8000053C` waits for all of them.
Reads put off with `func_80002000` queue at `800A9100` (`0x14` bytes: out, start,
end, length or 0, keep cache; room for 256, unchecked) until `func_80001F1C`.

A packed file is two big-endian u32, packed bytes (these eight included) and
unpacked bytes, then blocks. A block starts at an even address with a u32
length and holds one zlib stream of up to 16000 unpacked bytes.
`func_80002200` reads a block into one buffer while it unpacks the other.

It can also work in steps with a `0x20`-byte stream: `+00` source, `+04` out (0
before the first step), `+08` buffers, `+0C` which half is next, `+10/+14` packed
and unpacked size, `+18` packed bytes left, `+1C` length of the block being read.
No caller uses this. The car loader's incremental mode resets the stream at
`800C6CF8` and then unpacks the whole file at once.

Memory from the top down: recording buffers (`8007DD00`), then the two block
buffers (`8007D860`), then the heap. `800C81D0/D4` bound the memory offered to
zlib.

## Display modes

`func_800006E0` fills nine descriptors of `0x74` bytes at `800AAE38` once, at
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

A change passes through four pointers: requested `8007D758` (`func_8000125C`),
drawn `8007D75C` (`func_800010A0`), queued `8007D760` and shown `8007D764` (both
moved by `func_800013DC`). `8007EDBC` counts frames that still clear the whole
picture after a change.

## Fault reports

- Thread 5 (priority 50, stack `800C79D0`, `0x800` bytes) waits for
  `OS_EVENT_FAULT` and prints the faulted thread's number with the text at
  `80092490`. The retail debug print `func_8006F63C` discards its output.
- `func_8003C8A8(text)` is what failed checks call. It stores the text and
  returns: it does **not** stop the game. Its call to the report passes no
  thread, for which the report prints nothing.

## Shared memory pool

`src/game_heap.cpp` owns the RAM between the game's variables and the fixed
buffers at the top of the first 4 MiB.

| Address | Contents |
| --- | --- |
| `800924A0`, `800924A4` | start and end of the pool; the start is always `800E3880` |
| `800924A8` | bytes reserved for the frame buffers at the start |
| `800924AC` | offset of the lowest allocation |

- At boot the end begins at `803DFFC0`. The two input recordings (2 * `0x37B0`
  bytes) and the two fixed buffers for packed blocks (`0x7D00` bytes) are taken
  off it. A pool below `0x248000` bytes only causes a debug message.
- Allocations go downwards in units of 16 bytes. They are freed all at once, by
  `func_8003C9A4`, which first waits for the graphics tasks.
- Nothing checks for exhaustion: an allocation that is too large overlaps the
  frame buffers.
- `func_8003C95C` reserves by size alone and always returns the pool's start, so
  changing the display mode moves the boundary but not the first frame buffer.

## Boot and idle thread

`func_800027CC` lays out memory, describes the display modes, clears both
framebuffers, starts the VI manager with a black screen and the PI manager,
patches cache hints into three drawing routines (`func_800380A4`), starts the
crash handler and the game thread, and drops to priority 0. The ROM then loops on
one instruction. The port calls the runtime's `pause_self` there, as the generated
code does: guest threads are scheduled cooperatively, and an empty loop would
never give the processor back.

## zlib inflate

The packed files of the cartridge are zlib streams, and `8003CAB0` to `800405C0`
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
  takes memory from the block at `800C81D0` (start, end) and never frees. When
  no block is offered it blanks the screen for two frames and reuses the last
  block given to `800C81D8`.
- The tables for fixed codes are built on first use, in 530 entries at
  `800C81E0`; `80092718` says that they exist.
- `inflate_fast` claims the cache lines of its first 256 output bytes, and loops
  forever when a distance entry links to `0x10001`. Why is unknown. The port
  waits there too.
- As in zlib 1.0.4, a code that is incomplete but no longer than 1 bit is
  accepted. Its unused table entry comes from stack memory that nothing wrote.
- As in zlib 1.0.4, both distance errors of `inflate_trees_dynamic` say
  "literal/length", and code lengths stay allocated when a code is refused.

## Controller records

A record is `0x7C` bytes. The game thread's four are at `800B7400`; the input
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

Taking a press (`func_80003658`) moves it from `+00` to `+04`, so that it counts
once. `func_800032D8` keeps it out of later samples until it is released.

`func_800031BC` reaches 1 at 70 of the pad's units. For the menus
`func_8000351C` turns the stick into D-Pad presses: past 0.6 it presses, repeats
after 0.5 seconds and then every 0.2, and below 0.3 it releases. For driving
`func_80003598` applies a dead zone of 0.1 and a square curve.

`8007D858` counts who forbids starting or stopping the rumble motors: a read of
the controllers, and the boot code while it looks at the Controller Paks.

## Guest threads

| Id | Entry | Priority | Purpose |
| --- | --- | --- | --- |
| 1 | `800027CC` | 10, then 0 | boot, then idle |
| 3 | `8000277C` | 10 | game: scenes and drawing |
| 5 | `8003C7A0` | 50 | crash handler |
| 9 | `8002C500` | 11 | input worker, see `func_8002CB0C` |
| 10 | `800017E0` | 60 | RSP task done, to queue `800AA918` |
| 11 | `80001888` | 60 | display processor done, to `800AA988` |
| 12 | `80001930` | 60 | cartridge read done, to `800A90E8` |
| 13 | `800016E8` | 127 | retrace, to `800AAA28` and the input worker |
| 14 | `800019EC` | 120 | reset button |

Threads 10 to 13 note in the profiler when a unit falls idle and pass the event
on. Retrace messages are dropped when their queue is full; the
others wait. `8007D72C` and `8007D730` count cartridge reads started and finished.

The reset button's thread silences the sound, including the 16 KiB already mixed
at `803F0400`, blanks the screen and sets `8007D76C`. That word is what makes
`func_800013DC` stay in its silencing loop until the console resets.

`8007D848` is the function the frame loop calls, `8007D844` one called once at
the next swap.

## Unpacking

`src/game_unpack.cpp` completes the zlib 1.0.4 of `src/game_inflate.cpp`:
`inflate_flush`, the allocator and `uncompress`, which `func_80002200` calls for
each block of 0x3E80 unpacked bytes.

- zlib's memory comes from a pool of two words, the next free byte and the end.
  Nothing is freed; the pool goes as a whole. Running out stops the game with
  "Insufficient memory for zcalloc".
- The allocator aligns its result to 8 bytes but does not count that padding, so
  a pool must start aligned.
- `uncompress` returns a zlib status that the game ignores.
- The symbol of `inflate_flush` also holds `adler32` at 80040360 and
  `zlibVersion` at 80040530. Nothing calls them.
