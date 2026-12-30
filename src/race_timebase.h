#pragma once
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

// The clock samples are stamped with. input_worker_start sets the step before the
// worker runs; after that only the worker writes these.
inline constexpr uint32_t sample_step = 0x8007FDF0;  // u64 counts, high word first; 0 measures them
inline constexpr uint32_t sample_clock = 0x8007FDF8; // u64 counts
inline constexpr uint32_t last_stamp = 0x8007FE00;   // u64, the clock at the last sample
inline constexpr uint32_t last_count = 0x8007FE08;   // u32, osGetCount then

// The worker (thread 9) and its ring. The ring's lock guards both numbers; the
// frames only look at `samples_waiting` without it.
inline constexpr uint32_t worker_running = 0x8007FE10;  // u32; the VI thread and the swap then wake it
inline constexpr uint32_t samples_waiting = 0x8007FE14; // s32, 0 to 8
inline constexpr uint32_t oldest_sample = 0x8007FE18;   // s32 index
inline constexpr uint32_t poll_divider = 0x8007FE1C;    // s32, retraces left out between two samples
inline constexpr uint32_t sample_callback = 0x8007FE24; // function called with each new snapshot, or 0
inline constexpr uint32_t ring_lock = 0x8007FE28;       // OSMesgQueue holding one message: free
inline constexpr uint32_t serial_lock = 0x8007FE44;     // the same, for the controller bus
inline constexpr uint32_t worker_wakes = 0x800B7600;    // OSMesgQueue; a wake below
inline constexpr uint32_t worker_thread = 0x800B7620;   // OSThread
inline constexpr int32_t wake_retrace = 0, wake_read_early = 1;

// A snapshot: four controller records, then the sample's time.
inline constexpr int snapshot_records = 4, record_bytes = 0x7C;
inline constexpr int snapshot_seconds = 0x1F0; // float32 since the sample before
inline constexpr int snapshot_time = 0x1F8;    // u64 counts, high word first
inline constexpr int snapshot_bytes = 0x200, snapshot_count = 8;
inline constexpr uint32_t snapshots = 0x800B97E8;       // the ring; its start is also the worker's stack top
inline constexpr uint32_t current_snapshot = 0x800B7400; // the sample the game thread took last
inline constexpr uint32_t sample_seconds = current_snapshot + snapshot_seconds;

// Simulation. Game thread.
inline constexpr uint32_t race_held = 0x8007D794;    // s32, nonzero: the race takes samples without a step
inline constexpr uint32_t race_steps = 0x8007E530;   // s32, simulation steps; the race loader sets -1

// Retraces for the swap. OSMesgQueue of one message: those nobody waits for are lost.
inline constexpr uint32_t retraces = 0x800AAA28;
}
