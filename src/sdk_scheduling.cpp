#include "guest_call.h"
#include "guest_memory.h"

#include <initializer_list>

extern "C" {
void __osDisableInt_recomp(uint8_t*, recomp_context*); // (): the old interrupt state
void __osRestoreInt_recomp(uint8_t*, recomp_context*); // interrupt state
void sdk_osDequeueThread(uint8_t*, recomp_context*); // queue, thread
void sdk_osEnqueueAndYield(uint8_t*, recomp_context*); // queue or 0: gives up the processor
void sdk_osDispatchThread(uint8_t*, recomp_context*); // (): runs the next thread
void sdk_osSiCreateAccessQueue(uint8_t*, recomp_context*); // ()
void sdk_osInsertTimer(uint8_t*, recomp_context*); // OSTimer
void sdk_osPiCreateAccessQueue(uint8_t*, recomp_context*); // ()
void sdk_osSetCompare(uint8_t*, recomp_context*); // count
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*);
void osRecvMesg_recomp(uint8_t*, recomp_context*);
void osSendMesg_recomp(uint8_t*, recomp_context*);
void osSetTime_recomp(uint8_t*, recomp_context*); // ticks: __osSetTimerIntr, despite the symbol
void wdc_get_count(uint8_t*, recomp_context*); // osGetCount
}

// libultra's thread lists, its timers, and the locks on the serial and the
// cartridge interface. In the port the threads and timers of N64ModernRuntime
// take the place of most callers. Fixed USA addresses.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

// OSThread. The lists end in a thread of priority -1.
constexpr int next_thread = 0x0, priority = 0x4, thread_queue = 0x8, next_active = 0xC, thread_state = 0x10; // state: u16
constexpr int thread_fields = 0x12;
enum : int { OS_STATE_STOPPED = 1, OS_STATE_RUNNABLE = 2, OS_STATE_RUNNING = 4, OS_STATE_WAITING = 8 };
constexpr int last_priority = -1;
constexpr gpr active_queue = address(0x80099E5C);   // __osActiveQueue, every thread there is
constexpr gpr running_thread = address(0x80099E60); // __osRunningThread

// OSTimer. The list is a ring, in order of expiry. `value` counts from the
// timer before.
constexpr int next_timer = 0x0, previous_timer = 0x4, interval = 0x8, value = 0x10, timer_queue = 0x18, timer_message = 0x1C;
constexpr int timer_bytes = 0x20;
constexpr gpr timer_list = address(0x80099F10);     // __osTimerList, the ring's head
constexpr gpr current_time = address(0x800E2560);   // u64, __osCurrentTime
constexpr gpr base_counter = address(0x800E2568);   // __osBaseCounter
constexpr gpr vi_interrupts = address(0x800E256C);  // __osViIntrCount
constexpr gpr timer_counter = address(0x800E2570);  // __osTimerCounter: the count when the first value was right

constexpr gpr pi_manager = address(0x80099DE0);     // OSDevMgr __osPiDevMgr
constexpr int manager_active = 0x0, manager_queue = 0x8;
constexpr gpr current_video = address(0x80099EF0);  // __osViCurr

// A lock is a queue that holds one message while nobody has the interface.
struct Lock {
    gpr created, queue, message;
    recomp_func_t* create;
};
constexpr Lock serial_lock = {address(0x80099F00), address(0x800E2528), address(0x800E2520), sdk_osSiCreateAccessQueue};
constexpr Lock cartridge_lock = {address(0x80099F20), address(0x800E2688), address(0x800E2680), sdk_osPiCreateAccessQueue};

void release(uint8_t* rdram, recomp_context* ctx, const Lock& lock) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osSendMesg_recomp, lock.queue, 0, 0);
}
void create(uint8_t* rdram, recomp_context* ctx, const Lock& lock) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, lock.created) = 1;
    frame.call(osCreateMesgQueue_recomp, lock.queue, lock.message, 1);
    frame.call(osSendMesg_recomp, lock.queue, 0, 0);
}
void take(uint8_t* rdram, recomp_context* ctx, const Lock& lock) {
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0, lock.created) == 0) frame.call(lock.create);
    frame.call(osRecvMesg_recomp, lock.queue, frame.local(0x1C), 1);
}
}

// sdk_osDestroyThread(thread or 0 for this one): osDestroyThread. Takes it off its
// queue and off the list of all threads.
extern "C" void sdk_osDestroyThread(uint8_t* rdram, recomp_context* ctx) {
    gpr thread = int32_t(ctx->r4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t interrupts = frame.call(__osDisableInt_recomp);
    if (thread == 0) {
        thread = MEM_W(0, running_thread);
    } else {
        wdc_require_guest_range(thread, thread_fields, 4);
        if (MEM_HU(thread_state, thread) != OS_STATE_STOPPED) frame.call(sdk_osDequeueThread, MEM_W(thread_queue, thread), thread);
    }
    gpr before = MEM_W(0, active_queue);
    if (before == thread) {
        MEM_W(0, active_queue) = MEM_W(next_active, thread);
    } else {
        for (; MEM_W(priority, before) != last_priority; before = MEM_W(next_active, before)) {
            if (MEM_W(next_active, before) != int32_t(thread)) continue;
            MEM_W(next_active, before) = MEM_W(next_active, thread);
            break;
        }
    }
    if (int32_t(thread) == MEM_W(0, running_thread)) frame.call(sdk_osDispatchThread);
    frame.call(__osRestoreInt_recomp, interrupts);
}

// sdk_osStopThread(thread or 0 for this one): osStopThread. Does nothing to a
// thread that is stopped already.
extern "C" void sdk_osStopThread(uint8_t* rdram, recomp_context* ctx) {
    const gpr thread = int32_t(ctx->r4);
    if (thread != 0) wdc_require_guest_range(thread, thread_fields, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t interrupts = frame.call(__osDisableInt_recomp);
    switch (thread == 0 ? OS_STATE_RUNNING : MEM_HU(thread_state, thread)) {
    case OS_STATE_RUNNING:
        MEM_H(thread_state, MEM_W(0, running_thread)) = OS_STATE_STOPPED;
        frame.call(sdk_osEnqueueAndYield, 0);
        break;
    case OS_STATE_RUNNABLE:
    case OS_STATE_WAITING:
        MEM_H(thread_state, thread) = OS_STATE_STOPPED;
        frame.call(sdk_osDequeueThread, MEM_W(thread_queue, thread), thread);
        break;
    }
    frame.call(__osRestoreInt_recomp, interrupts);
}

// sdk_osEnqueueThread(queue, thread): __osEnqueueThread. Puts it behind the
// threads of the same or a higher priority.
extern "C" void sdk_osEnqueueThread(uint8_t* rdram, recomp_context* ctx) {
    const gpr queue = ctx->r4, thread = ctx->r5;
    wdc_require_guest_range(queue, 4, 4);
    wdc_require_guest_range(thread, thread_fields, 4);
    gpr before = queue;
    while (MEM_W(priority, MEM_W(next_thread, before)) >= MEM_W(priority, thread)) before = MEM_W(next_thread, before);
    MEM_W(next_thread, thread) = MEM_W(next_thread, before);
    MEM_W(next_thread, before) = thread;
    MEM_W(thread_queue, thread) = queue;
}

// sdk_osPopThread(queue): __osPopThread, takes its first thread.
extern "C" void sdk_osPopThread(uint8_t* rdram, recomp_context* ctx) {
    const gpr queue = ctx->r4;
    wdc_require_guest_range(queue, 4, 4);
    const gpr first = MEM_W(0, queue);
    MEM_W(0, queue) = MEM_W(next_thread, first);
    ctx->r2 = first;
}

// sdk_osSiCreateAccessQueue(): __osSiCreateAccessQueue, for the serial interface.
extern "C" void sdk_osSiCreateAccessQueue(uint8_t* rdram, recomp_context* ctx) { create(rdram, ctx, serial_lock); }

// sdk_osSiGetAccess(): __osSiGetAccess, waits until no one uses it.
extern "C" void sdk_osSiGetAccess(uint8_t* rdram, recomp_context* ctx) { take(rdram, ctx, serial_lock); }

// sdk_osSiRelAccess(): __osSiRelAccess, lets the next thread use it.
extern "C" void sdk_osSiRelAccess(uint8_t* rdram, recomp_context* ctx) { release(rdram, ctx, serial_lock); }

// sdk_osPiCreateAccessQueue(): __osPiCreateAccessQueue, for the cartridge interface.
extern "C" void sdk_osPiCreateAccessQueue(uint8_t* rdram, recomp_context* ctx) { create(rdram, ctx, cartridge_lock); }

// sdk_osPiGetAccess(): __osPiGetAccess, waits until no one uses it.
extern "C" void sdk_osPiGetAccess(uint8_t* rdram, recomp_context* ctx) { take(rdram, ctx, cartridge_lock); }

// sdk_osPiRelAccess(): __osPiRelAccess, lets the next thread use it.
extern "C" void sdk_osPiRelAccess(uint8_t* rdram, recomp_context* ctx) { release(rdram, ctx, cartridge_lock); }

// sdk_osPiGetCmdQueue(): osPiGetCmdQueue, the cartridge manager's OSMesgQueue*, 0
// before there is a manager.
extern "C" void sdk_osPiGetCmdQueue(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(manager_active, pi_manager) == 0 ? 0 : MEM_W(manager_queue, pi_manager);
}

// sdk_osViGetCurrentContext(): __osViGetCurrentContext, the video mode on display.
extern "C" void sdk_osViGetCurrentContext(uint8_t* rdram, recomp_context* ctx) { ctx->r2 = MEM_W(0, current_video); }

// sdk_osTimerServicesInit(): __osTimerServicesInit. Sets the clock to 0 and empties
// the timer list.
extern "C" void sdk_osTimerServicesInit(uint8_t* rdram, recomp_context*) {
    for (gpr clock : {current_time, ADD32(current_time, 4), base_counter, vi_interrupts}) MEM_W(0, clock) = 0;
    const gpr head = MEM_W(0, timer_list);
    wdc_require_guest_range(head, timer_bytes, 4);
    MEM_W(previous_timer, head) = head;
    MEM_W(next_timer, head) = head;
    SD(0, value, head);
    SD(0, interval, head);
    MEM_W(timer_queue, head) = 0;
    MEM_W(timer_message, head) = 0;
}

// sdk_osTimerInterrupt(): __osTimerInterrupt. Sends the messages of all timers that
// have expired, starts periodic ones again, and sets the interrupt for the next.
extern "C" void sdk_osTimerInterrupt(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const auto empty = [&] { return MEM_W(next_timer, MEM_W(0, timer_list)) == MEM_W(0, timer_list); };
    if (empty()) return;
    while (!empty()) {
        const gpr timer = MEM_W(next_timer, MEM_W(0, timer_list));
        const uint32_t now = frame.call(wdc_get_count);
        const uint32_t elapsed = now - MEM_W(0, timer_counter);
        MEM_W(0, timer_counter) = now;
        if (elapsed < LD(value, timer)) {
            const uint64_t left = LD(value, timer) - elapsed;
            SD(left, value, timer);
            frame.call(osSetTime_recomp, uint32_t(left >> 32), uint32_t(left));
            return;
        }
        MEM_W(next_timer, MEM_W(previous_timer, timer)) = MEM_W(next_timer, timer);
        MEM_W(previous_timer, MEM_W(next_timer, timer)) = MEM_W(previous_timer, timer);
        MEM_W(next_timer, timer) = 0;
        MEM_W(previous_timer, timer) = 0;
        if (MEM_W(timer_queue, timer) != 0)
            frame.call(osSendMesg_recomp, MEM_W(timer_queue, timer), MEM_W(timer_message, timer), 0);
        if (const uint64_t period = LD(interval, timer)) {
            SD(period, value, timer);
            frame.call(sdk_osInsertTimer, timer);
        }
    }
    frame.call(sdk_osSetCompare, 0);
    MEM_W(0, timer_counter) = 0;
}

// sdk_osInsertTimer(OSTimer): __osInsertTimer. Puts it where it expires in turn
// and makes its value, and the next one's, relative. Returns the relative
// value, 64 bits.
extern "C" void sdk_osInsertTimer(uint8_t* rdram, recomp_context* ctx) {
    const gpr timer = ctx->r4;
    wdc_require_guest_range(timer, timer_bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t interrupts = frame.call(__osDisableInt_recomp);
    const gpr head = MEM_W(0, timer_list);
    gpr next = MEM_W(next_timer, head);
    uint64_t ticks = LD(value, timer);
    for (; next != head && ticks > LD(value, next); next = MEM_W(next_timer, next)) ticks -= LD(value, next);
    SD(ticks, value, timer);
    if (next != head) {
        const uint64_t after = LD(value, next) - ticks; // SD evaluates its value twice
        SD(after, value, next);
    }
    MEM_W(next_timer, timer) = next;
    MEM_W(previous_timer, timer) = MEM_W(previous_timer, next);
    MEM_W(next_timer, MEM_W(previous_timer, next)) = timer;
    MEM_W(previous_timer, next) = timer;
    frame.call(__osRestoreInt_recomp, interrupts);
    ctx->r2 = int32_t(ticks >> 32);
    ctx->r3 = int32_t(ticks);
}
