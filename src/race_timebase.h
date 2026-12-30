#pragma once
#include "guest_globals.h"
#include <algorithm>
#include <cstdint>

// The game's four units of time. USA addresses, aligned; words are native in
// word-swapped RDRAM. docs/reference/timing.md has the contract, and says which
// logic advances by which unit.
//
//   input sample       One reading of the pads by the input worker, stamped with
//                      the seconds it stands for. Waits in a ring of eight.
//   simulation step    The race's response to one sample it took while not held.
//                      A car's physics splits it further.
//   render frame       One run of race_run_frame or menu_run_frame: takes every
//                      waiting sample, then draws and submits one picture.
//   presentation slot  A retrace at which a finished picture can appear.
//
// Seconds belong to samples. Neither the count of frames nor that of retraces
// says how much game time has passed.
namespace wdc::timebase {
inline constexpr uint64_t counts_per_second = 46'875'000; // osGetCount
inline constexpr uint32_t retraces_per_second = 60;       // nominal; the ROM uses it for the step
inline constexpr uint64_t counts_per_retrace = counts_per_second / retraces_per_second;

// What one sample stands for when the worker leaves out `divider` retraces
// between two of them. 0 in the menus, 1 in a race: 1/60 and 1/30 second.
constexpr uint64_t sample_counts(int32_t divider) {
    return counts_per_retrace * (1 + uint64_t(std::max(divider, 0)));
}
static_assert(sample_counts(0) == 781'250 && sample_counts(1) == 1'562'500);

// Samples are stamped with globals::sample_clock. input_worker_start sets sample_step
// before the worker runs; after that only the worker writes either.

// The worker (thread 9) and its ring. The ring's lock guards both numbers; the
// frames only look at samples_waiting without it.
inline constexpr int32_t wake_retrace = 0, wake_read_early = 1;

// A snapshot: four controller records, then the sample's time.
inline constexpr int snapshot_records = 4, record_bytes = 0x7C;
inline constexpr int snapshot_seconds = 0x1F0; // float32 since the sample before
inline constexpr int snapshot_time = 0x1F8;    // u64 counts, high word first
inline constexpr int snapshot_bytes = 0x200, snapshot_count = 8;
inline constexpr uint32_t sample_seconds = globals::current_snapshot.address + snapshot_seconds;

}
