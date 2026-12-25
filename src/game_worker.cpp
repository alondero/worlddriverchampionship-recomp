#include "game_framerate.h"
#include "guest_call.h"
#include "race_timebase.h"

extern "C" {
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*);
void osSendMesg_recomp(uint8_t*, recomp_context*);
void osCreateThread_recomp(uint8_t*, recomp_context*);
void osStartThread_recomp(uint8_t*, recomp_context*);
void func_8002C494(uint8_t*, recomp_context*); // initialize one input snapshot
void func_8004D79C(uint8_t*, recomp_context*);
}

namespace {
using wdc::guest::address;
namespace timebase = wdc::timebase;
constexpr gpr sample_step = address(timebase::sample_step), running = address(timebase::worker_running);
constexpr gpr samples_waiting = address(timebase::samples_waiting), oldest_sample = address(timebase::oldest_sample);
constexpr gpr poll_divider = address(timebase::poll_divider), sample_callback = address(timebase::sample_callback);
constexpr gpr locks[] = {address(timebase::ring_lock), address(timebase::serial_lock)};
constexpr int lock_message = 0x18;                // slot follows its OSMesgQueue
constexpr gpr worker_queue = address(timebase::worker_wakes), worker_thread = address(timebase::worker_thread);
constexpr gpr worker_entry = address(0x8002C500);
}

// USA func_8002CB0C(callback, divider): creates and starts the input worker.
// Game thread. The ROM starts the thread before initializing its snapshots;
// the host scheduler can preempt the creator there, so start it last. See
// "Input-worker startup ordering" in docs/reference/runtime.md.
extern "C" void func_8002CB0C(uint8_t* rdram, recomp_context* ctx) {
    const gpr callback = ctx->r4;
    const int32_t divider = wdc::framerate::start_worker(rdram, uint32_t(callback), int32_t(ctx->r5));
    const wdc::guest::Frame frame(rdram, ctx, 0x28);
    for (gpr lock : locks) {
        frame.call(osCreateMesgQueue_recomp, lock, ADD32(lock, lock_message), 1);
        frame.call(osSendMesg_recomp, lock, 0, 0);
    }
    MEM_W(0, sample_callback) = int32_t(callback);
    MEM_W(0, samples_waiting) = 0;
    MEM_W(0, oldest_sample) = 0;
    const uint64_t counts = timebase::sample_counts(divider);
    MEM_W(0, sample_step) = uint32_t(counts >> 32);
    MEM_W(4, sample_step) = uint32_t(counts);
    MEM_W(0, poll_divider) = divider;

    frame.call(osCreateMesgQueue_recomp, worker_queue, ADD32(worker_queue, lock_message), 1);
    MEM_W(0, running) = 1;
    frame.call(func_8004D79C);
    frame.call(osCreateThread_recomp, worker_thread, 9, worker_entry, 0, address(timebase::snapshots), 11);
    for (int i = 0; i < timebase::snapshot_count; ++i)
        frame.call(func_8002C494, address(timebase::snapshots + i * timebase::snapshot_bytes));
    frame.call(osStartThread_recomp, worker_thread);
}
