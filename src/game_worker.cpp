#include "game_framerate.h"
#include "guest_call.h"
#include <algorithm>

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
constexpr gpr step_ticks = address(0x8007FDF0);   // u64, high word first
constexpr gpr running = address(0x8007FE10);
constexpr gpr samples_written = address(0x8007FE14), samples_read = address(0x8007FE18);
constexpr gpr poll_divider = address(0x8007FE1C); // s32 extra retraces per sample
constexpr gpr sample_callback = address(0x8007FE24);
constexpr gpr locks[] = {address(0x8007FE28), address(0x8007FE44)}; // one-message queues
constexpr int lock_message = 0x18;                // slot follows its OSMesgQueue
constexpr gpr worker_queue = address(0x800B7600);
constexpr gpr worker_thread = address(0x800B7620);
constexpr gpr worker_entry = address(0x8002C500);
constexpr uint32_t snapshots = 0x800B97E8;        // also the worker's initial stack top
constexpr int snapshot_count = 8, snapshot_bytes = 0x200;
constexpr uint64_t retrace_ticks = 781250;        // 46.875 MHz / 60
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
    MEM_W(0, samples_written) = 0;
    MEM_W(0, samples_read) = 0;
    const uint64_t ticks = retrace_ticks * (1 + uint64_t(std::max(divider, 0)));
    MEM_W(0, step_ticks) = uint32_t(ticks >> 32);
    MEM_W(4, step_ticks) = uint32_t(ticks);
    MEM_W(0, poll_divider) = divider;

    frame.call(osCreateMesgQueue_recomp, worker_queue, ADD32(worker_queue, lock_message), 1);
    MEM_W(0, running) = 1;
    frame.call(func_8004D79C);
    frame.call(osCreateThread_recomp, worker_thread, 9, worker_entry, 0, address(snapshots), 11);
    for (int i = 0; i < snapshot_count; ++i)
        frame.call(func_8002C494, address(snapshots + i * snapshot_bytes));
    frame.call(osStartThread_recomp, worker_thread);
}
