#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void __osDisableInt_recomp(uint8_t*, recomp_context*); // (): the old interrupt state
void __osRestoreInt_recomp(uint8_t*, recomp_context*); // interrupt state
void sdk_bcopy(uint8_t*, recomp_context*); // from, to, bytes: bcopy
void sdk_osEnqueueAndYield(uint8_t*, recomp_context*); // queue or 0: gives up the processor
void sdk_osEnqueueThread(uint8_t*, recomp_context*); // queue, thread
void sdk_osPopThread(uint8_t*, recomp_context*); // queue: takes its first thread
void sdk_osSiDeviceBusy(uint8_t*, recomp_context*); // (): whether the serial interface is busy
void osVirtualToPhysical_recomp(uint8_t*, recomp_context*); // address: the one the hardware uses
}

// Small parts of the Nintendo 64 library (libultra): debug output, access to
// the serial interface, interrupts and threads. The names in the comments are
// the public ones. In the port N64ModernRuntime takes the place of most callers.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr gpr interrupt_mask = address(0x80099E20); // u32, __OSGlobalIntMask: the interrupts any thread may get
constexpr uint32_t OS_IM_RCP = 0x401;               // never taken away
constexpr gpr run_queue = address(0x80099E58);      // __osRunQueue, the threads ready to run
constexpr gpr running_thread = address(0x80099E60); // __osRunningThread
constexpr gpr faulted_thread = address(0x80099E64); // __osFaultedThread
constexpr int thread_state = 0x10, OS_STATE_RUNNABLE = 2; // u16

// __osEventStateTab: the queue and the message of each event.
constexpr uint32_t event_states = 0x800DFD40;
constexpr int event_bytes = 8, event_message = 4, OS_EVENT_PI = 8;
// OSMesgQueue.
constexpr int waiting_threads = 0x00, valid_count = 0x08, first_message = 0x0C, message_count = 0x10, messages = 0x14;

// OSTask: ten addresses and sizes behind the type and the flags.
constexpr gpr task_copy = address(0x800E2260); // tmp_task in sptask.c
constexpr int task_bytes = 0x40;
constexpr int ucode = 0x10, ucode_data = 0x18, dram_stack = 0x20, output_buff = 0x28, output_buff_size = 0x2C,
    data_ptr = 0x30, yield_data_ptr = 0x38; // despite its name output_buff_size is an address, that of the end

constexpr gpr uncached(gpr physical) { return physical | address(0xA0000000); }

// A variadic function that does nothing still stores its arguments.
void store_arguments(uint8_t* rdram, const recomp_context* ctx) {
    const gpr arguments[] = {ctx->r4, ctx->r5, ctx->r6, ctx->r7};
    for (int i = 0; i < 4; ++i) MEM_W(i * 4, ctx->r29) = arguments[i];
}
}

// sdk_osSyncPrintf_empty(format, values...): debug output that this version of the
// library leaves out. Nothing calls it. osSyncPrintf, by its place before the
// next one.
extern "C" void sdk_osSyncPrintf_empty(uint8_t* rdram, recomp_context* ctx) {
    store_arguments(rdram, ctx);
}

// sdk_rmonPrintf_empty(format, values...): the same; the game's own messages all go
// here. rmonPrintf, by its place in the library.
extern "C" void sdk_rmonPrintf_empty(uint8_t* rdram, recomp_context* ctx) {
    store_arguments(rdram, ctx);
}

// sdk_VirtualToPhysicalTask(OSTask): a copy of the task with physical addresses for the
// RSP; an address of 0 stays 0. The copy is always the same one, so a second
// call overwrites it. Returns it. _VirtualToPhysicalTask.
extern "C" void sdk_VirtualToPhysicalTask(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(sdk_bcopy, ctx->r4, task_copy, task_bytes);
    constexpr int addresses[] = {ucode, ucode_data, dram_stack, output_buff, output_buff_size, data_ptr, yield_data_ptr};
    for (int field : addresses)
        if (const gpr target = MEM_W(field, task_copy)) MEM_W(field, task_copy) = frame.call(osVirtualToPhysical_recomp, target);
    ctx->r2 = task_copy;
}

// sdk_osGetCurrFaultedThread(): the thread that faulted last, or 0. __osGetCurrFaultedThread.
extern "C" void sdk_osGetCurrFaultedThread(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(0, faulted_thread);
}

// sdk_osSiRawReadIo(physical address, out u32): reads a word of the serial
// interface's memory. Returns -1 while the interface is busy, or 0.
// __osSiRawReadIo.
extern "C" void sdk_osSiRawReadIo(uint8_t* rdram, recomp_context* ctx) {
    const gpr from = ctx->r4, out = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    const bool busy = frame.call(sdk_osSiDeviceBusy) != 0;
    if (!busy) MEM_W(0, out) = MEM_W(0, uncached(from));
    ctx->r2 = busy ? address(0xFFFFFFFF) : 0;
}

// sdk_osSiRawWriteIo(physical address, u32): writes one. __osSiRawWriteIo.
extern "C" void sdk_osSiRawWriteIo(uint8_t* rdram, recomp_context* ctx) {
    const gpr to = ctx->r4;
    const int32_t word = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    const bool busy = frame.call(sdk_osSiDeviceBusy) != 0;
    if (!busy) MEM_W(0, uncached(to)) = word;
    ctx->r2 = busy ? address(0xFFFFFFFF) : 0;
}

// sdk_osLeoResume(): sends the message of the cartridge interface's event, as
// its interrupt would. Nothing calls it. The library has it for the disk
// drive's interrupt. __osLeoResume.
extern "C" void sdk_osLeoResume(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr event = address(event_states + OS_EVENT_PI * event_bytes);
    const Frame frame(rdram, ctx, 0x30);
    const gpr queue = MEM_W(0, event);
    if (queue == 0 || MEM_W(valid_count, queue) >= MEM_W(message_count, queue)) return;
    const int32_t end = (MEM_W(first_message, queue) + MEM_W(valid_count, queue)) % MEM_W(message_count, queue);
    MEM_W(end * 4, MEM_W(messages, queue)) = MEM_W(event_message, event);
    ++MEM_W(valid_count, queue);
    if (MEM_W(0, MEM_W(waiting_threads, queue)) != 0) // the end of a list has no next thread
        frame.call(sdk_osEnqueueThread, run_queue, frame.call(sdk_osPopThread, queue));
}

// sdk_osResetGlobalIntMask(OS_IM_ mask): turns interrupts off for all threads, but not
// those of the RCP as a whole. Nothing calls it. __osResetGlobalIntMask.
extern "C" void sdk_osResetGlobalIntMask(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t mask = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const gpr interrupts = frame.call(__osDisableInt_recomp);
    MEM_W(0, interrupt_mask) &= ~(mask & ~OS_IM_RCP);
    frame.call(__osRestoreInt_recomp, interrupts);
}

// sdk_osSetGlobalIntMask(OS_IM_ mask): turns them on. Nothing calls it.
// __osSetGlobalIntMask.
extern "C" void sdk_osSetGlobalIntMask(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t mask = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const gpr interrupts = frame.call(__osDisableInt_recomp);
    MEM_W(0, interrupt_mask) |= mask;
    frame.call(__osRestoreInt_recomp, interrupts);
}

// sdk_osYieldThread(): lets another thread of the same priority run. Nothing
// calls it. osYieldThread.
extern "C" void sdk_osYieldThread(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const gpr interrupts = frame.call(__osDisableInt_recomp);
    MEM_H(thread_state, MEM_W(0, running_thread)) = OS_STATE_RUNNABLE;
    frame.call(sdk_osEnqueueAndYield, run_queue);
    frame.call(__osRestoreInt_recomp, interrupts);
}
