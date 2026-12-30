#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void fault_report_thread(uint8_t*, recomp_context*); // faulted thread or 0: prints which thread stopped and why
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void sdk_osGetCurrFaultedThread(uint8_t*, recomp_context*); // __osGetCurrFaultedThread: the thread that faulted last, or 0
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*); // queue, messages, count
void osCreateThread_recomp(uint8_t*, recomp_context*); // thread, id, entry, argument, stack end, priority
void osRecvMesg_recomp(uint8_t*, recomp_context*); // queue, message*, block
void osStartThread_recomp(uint8_t*, recomp_context*); // thread
void wdc_set_event(uint8_t*, recomp_context*); // event, queue, message: osSetEventMesg
}

// What is left of the developers' crash report: a thread that waits for CPU
// faults and prints the faulted thread's number, and a reason that failed
// checks can leave for it. The retail debug print shows nothing.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr gpr reason = address(0x80092490);       // text or 0
constexpr gpr no_reason = address(0x8009CF7C);    // ""
constexpr gpr fault_format = address(0x8009CF60); // "Fault in thread %d.  %s\n"

constexpr gpr fault_thread = address(0x800C7820), fault_stack = address(0x800C79D0);
constexpr int stack_bytes = 0x800, fault_thread_id = 5, fault_priority = 50;
constexpr gpr fault_entry = address(0x8003C7A0);
constexpr int OS_EVENT_FAULT = 12, OS_MESG_BLOCK = 1;
constexpr int thread_id = 0x14; // in OSThread
}

// fault_thread_entry(unused): the fault thread. Never returns.
extern "C" void fault_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    const gpr queue = frame.local(0x28), messages = frame.local(0x24), received = frame.local(0x20);
    frame.call(osCreateMesgQueue_recomp, queue, messages, 1);
    frame.call(wdc_set_event, OS_EVENT_FAULT, queue, 0);
    while (true) {
        frame.call(osRecvMesg_recomp, queue, received, OS_MESG_BLOCK);
        const gpr faulted = frame.call(sdk_osGetCurrFaultedThread);
        if (faulted != 0) frame.call(fault_report_thread, faulted);
    }
}

// fault_report_thread(faulted thread or 0): prints the thread's number and the
// reason, if a failed check left one. Without a thread it does nothing.
extern "C" void fault_report_thread(uint8_t* rdram, recomp_context* ctx) {
    const gpr faulted = ctx->r4;
    if (faulted == 0) return;
    wdc_require_guest_range(faulted, thread_id + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    const gpr text = MEM_W(0, reason);
    frame.call(sdk_rmonPrintf_empty, fault_format, MEM_W(thread_id, faulted), text ? text : no_reason);
}

// fault_note_failed_check(text): what a failed check calls. It keeps the text for a
// fault report and carries on: the report call has no thread, so prints nothing.
extern "C" void fault_note_failed_check(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, reason) = ctx->r4;
    frame.call(fault_report_thread, 0);
}

// fault_start_thread(): starts the fault thread at priority 50, above the game thread.
extern "C" void fault_start_thread(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateThread_recomp, fault_thread, fault_thread_id, fault_entry, 0, ADD32(fault_stack, stack_bytes), fault_priority);
    frame.call(osStartThread_recomp, fault_thread);
}
