#include "game_framerate.h"
#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "race_timebase.h"

extern "C" {
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*);
void osSendMesg_recomp(uint8_t*, recomp_context*);
void osCreateThread_recomp(uint8_t*, recomp_context*);
void osStartThread_recomp(uint8_t*, recomp_context*);
void input_attach_records(uint8_t*, recomp_context*); // initialize one input snapshot
void rumble_effects_stop(uint8_t*, recomp_context*);
}

namespace {
using wdc::guest::address;
namespace timebase = wdc::timebase;
using layout::U64;
constexpr gpr locks[] = {globals::sample_ring_lock, globals::serial_bus_lock};
constexpr int lock_message = 0x18;                // slot follows its OSMesgQueue
constexpr gpr worker_entry = address(entry::input_worker_thread_entry);
}

// input_worker_start(callback, divider): creates and starts the input worker.
// Game thread. The ROM starts the thread before initializing its snapshots;
// the host scheduler can preempt the creator there, so start it last. See
// "Input-worker startup ordering" in docs/reference/runtime.md.
extern "C" void input_worker_start(uint8_t* rdram, recomp_context* ctx) {
    const gpr callback = ctx->r4;
    const int32_t divider = ctx->r5;
    wdc::framerate::start_worker(uint32_t(callback), divider);
    const wdc::guest::Frame frame(rdram, ctx, 0x28);
    for (gpr lock : locks) {
        frame.call(osCreateMesgQueue_recomp, lock, ADD32(lock, lock_message), 1);
        frame.call(osSendMesg_recomp, lock, 0, 0);
    }
    globals::sample_callback(rdram) = int32_t(callback);
    globals::samples_waiting(rdram) = 0;
    globals::oldest_sample(rdram) = 0;
    const uint64_t counts = timebase::sample_counts(divider);
    MEM_W(U64::high, globals::sample_step) = uint32_t(counts >> 32);
    MEM_W(U64::low, globals::sample_step) = uint32_t(counts);
    globals::sample_poll_divider(rdram) = divider;

    frame.call(osCreateMesgQueue_recomp, globals::sample_worker_wakes, ADD32(globals::sample_worker_wakes, lock_message), 1);
    globals::sample_worker_running(rdram) = 1;
    frame.call(rumble_effects_stop);
    frame.call(osCreateThread_recomp, globals::sample_worker_thread, 9, worker_entry, 0, globals::sample_snapshots, 11);
    for (int i = 0; i < timebase::snapshot_count; ++i)
        frame.call(input_attach_records, address(globals::sample_snapshots.address + i * timebase::snapshot_bytes));
    frame.call(osStartThread_recomp, globals::sample_worker_thread);
}
