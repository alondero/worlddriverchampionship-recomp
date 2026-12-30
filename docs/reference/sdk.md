# Nintendo 64 library

The parts of libultra and the C library that are linked into the game. N64ModernRuntime
replaces what touches devices and threads; the sources here do what the ROM does.

## Arithmetic, memory and strings

`src/sdk_library.cpp` holds what the compiler and the C library add to the game.

- 64-bit values take two registers, high word first: a0:a1, a2:a3 and v0:v1. After 64-bit
  arguments a structure result goes to a0 and a1 is skipped for alignment.
- `ldiv` and `lldiv` "correct" a negative quotient with a positive remainder, as if the
  division rounded down. It rounds towards 0, so this is wrong for a positive dividend and a
  negative divisor: 7 / -2 gives -2 with remainder 3. printf never divides by a negative number.
- `bcopy(from, to, bytes)` allows overlap; `memcpy` (`memory_copy`) does not.

## Matrices and trigonometry

`src/sdk_matrix.cpp` is the part of libgultra the game links: `gu` functions that
build a float32[4][4] of rows for row vectors, with the translation in the last row.

- The fixed point form of the RSP is 0x40 bytes: the upper halves of all 16 numbers,
  s15.16, then the lower halves. `guMtxF2L` rounds towards 0.
- `guLookAtReflectF` negates the view direction, because the camera looks along its
  negative z axis. It also fills two lights of 0x10 bytes with the camera's x and y
  axes, s8 at +8 with 1.0 as 127; the RSP maps reflections with them. The second one has
  green 0x80 in both copies of its color, which is part of the library.
- `guPerspectiveF` multiplies every element by its last argument and can give the RSP a
  divisor of 0x20000 / (near + far) as a u16: FFFF when the sum is 2 or less, and at least 1.
- Degrees become radians with pi as 3.1415926. `sinf` and `cosf` work in float64
  and give 0 from 2^28 on. `sinf` returns angles below 2^-12 as they are.
- `sinf` has its constants at `sine_constants` and `cosf` a second copy at `cosine_constants`: 1, four
  coefficients of the sine's polynomial, 1 / pi, pi in two parts, and the 0 for large angles.
- `guLookAtReflect`, `guPerspective`, `guMtxCatF` and `guMtxIdent` have no caller. Neither
  have the fixed point versions that share a symbol with `guRotateF` and `guScaleF`.

## printf

Only `sprintf` (`sdk_sprintf`) reaches the formatter; the two debug prints are empty.
`_Printf` takes an output function `(state, characters, count)` that returns its next
state, or 0 to stop. `sprintf` has no limit on the length.

`src/sdk_printf.h` has the conversion structure `_Pft`, 0x38 bytes on the stack of
`_Printf`. A conversion gives up to six parts: a prefix, zeros, digits, zeros, more digits,
zeros. The spaces of the width go before or after them, in runs of 32.

| Offset | Field |
| --- | --- |
| 0x00 | the value, s64 or float64 |
| 0x08 | where the digits or the string are |
| 0x0C to 0x20 | lengths of the six parts, s32 |
| 0x24, 0x28 | precision (-1 for none) and width |
| 0x2C | characters written so far |
| 0x30 | flags: 1 space, 2 `+`, 4 `-`, 8 `#`, 0x10 `0` |
| 0x34 | size: `h`, `l`, `L` (also for `ll`) or 0 |

The compiler passes the conversion of `_Putfld` in s0, and all arguments of `_Genld` in s0 to s4.

It differs from a current C library in these ways:

- Halves round up: 2.5 with `%.0f` gives 3.
- `%f` never rounds up a number whose first digit is past the precision: 0.96 with `%.0f`
  gives 0, and 0.07 with `%.1f` gives 0.0.
- The last of the 19 to 24 digits it works out are not exact: 12345678900 with `%f` gives 12345678899.999999.
- `%#g` leaves out the zeros after the point in the form with an exponent: `1.e+06`.
- `%lx` of a negative number gives 16 digits, and `%#x` of 0 gives `0x0`.
- Denormal numbers print as 0. A format that ends in a flag or `%` reads past its end.

## Serial interface, interrupts and tasks

- `src/sdk_controllers.cpp` builds the 64 bytes that go to the serial interface, once for the
  controllers (`osContPifRam`) and once for the Paks (`osPfsPifRam`): 8 bytes for each port, then
  FE, and 1 in the last word. In a command, byte 0 is FF, byte 1 how many bytes go out,
  byte 2 how many come back, byte 3 the command, and the answer lands on the FFs after it. The
  upper two bits of byte 2 come back as the error. `osMaxControllers` has the number of ports.
- `__osPfsReleasePages` frees a file bank by bank. When already the second page of a run is in
  another bank, it also marks the page with the same number in the current bank as free. This is
  the library's own mistake and only matters for a Pak with several banks.
- `osGlobalIntMask` is the mask of interrupts any thread may get. Bits 0x401 stay on.
- `_VirtualToPhysicalTask` has a single copy at `osSpTask_copy`, so one task can load at a time.
- `rmonPrintf` (`sdk_rmonPrintf_empty`) gets all debug messages of the game and does nothing.

Four functions of the library here work only on hardware and have no recovered source.
`osWritebackDCacheAll` (`sdk_osWritebackDCacheAll`) and `osInvalICache` (`sdk_osInvalICache`) are cache
instructions and `__osSetFpcCsr` (`sdk_osSetFpcCsr`) sets the control register of the
floating-point unit. `viMgrMain` (`sdk_viMgrMain`) is the endless loop of the video manager's
thread: it takes a message for every vertical retrace, swaps the video context, wakes the
thread that waits for it, and keeps the time.

## Threads, timers and interface locks

`src/sdk_scheduling.cpp`. N64ModernRuntime schedules the port's threads and timers.

- Thread queues are linked lists in order of priority, first come first served
  within one. They end in a thread of priority -1. `osActiveQueue` lists all threads,
  `osRunningThread` is the running one.
- Timers form a ring at `*80099F10`. Each value counts in ticks from the timer
  before, so inserting one shortens the next. The compare interrupt is set for the
  first; `osTimerCounter` is the tick count at which its value was last brought up to date.
- The serial (`osSiAccessQueue`) and cartridge (`osPiAccessQueue`) interfaces are locked with a
  queue of one message: taking it is taking the lock.

## Controller packets

`src/sdk_controller_packets.cpp` builds the commands for PIF RAM: 60 bytes of
commands and a status word. A zero byte skips a port, `FE` ends the list. A command
is the bytes to send, the bytes expected, the command (0 status, 2 read, 3 write)
and its data. An accessory's 11-bit block number is followed by a 5-bit checksum
(polynomial `0x15`); the accessory answers with an 8-bit checksum of the block
(`0x85`). The byte before the final `FE` of an accessory command is never set.

## Controller Pak file system

libultra's own code, with the public names in each function's comment.
`src/sdk_pak.h` has the layouts, `src/sdk_pak_files.cpp` the file operations,
`src/sdk_pak_id.cpp` the id, banks and page tables, `src/sdk_pak_check.cpp` the
repair. `src/controller_pak.cpp` moves the 32-byte blocks. With `n` banks of 128
pages (1 page = 8 blocks), bank 0 starts with:

| Blocks | Contents |
| --- | --- |
| 0 | overwritten by the test that counts the banks |
| 1, 3, 4, 6 | four copies of the id: serial number, device bits, banks, two checksums |
| 7 | label |
| 8 to 8n + 7 | page table (`__OSInode`) of each bank |
| 8n + 8 to 16n + 7 | second copy of the page tables |
| 16n + 8 to 16n + 23 | directory (`__OSDir`), 16 files |
| from page 2n + 3 | files |

- A table entry is a page's successor, `bank << 8 | page`; 1 ends a file, 3 is a
  free page. The low byte of entry 0 is the checksum of the entries files may use.
- Writing block `0x400` selects a bank. `activebank` in the handle remembers it.
- Offsets and sizes are multiples of 32 bytes; files are allocated in pages.
- Every operation first compares the id with the handle's, so a changed Pak is
  noticed as `PFS_ERR_NEW_PACK`.

Oddities kept from the ROM:

- When a page table is bad, the second copy's stored checksum is compared with the
  sum of the first copy. If they match, the second copy is used and rewritten
  without checking its entries.
- `osPfsFileState` does not end if a file's chain in bank 0 runs into a free page.
  `osPfsChecker`, which runs when a Pak is opened, deletes such files.
- `osPfsAllocateFile` leaves the entry's status byte unset, so bit 1, "has been
  written to", can be set by chance.
- `__osClearPage` and the page table writes do not report every failed write.
