#include "guest_call.h"
#include "guest_globals.h"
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

// The lists of threads end in one of priority -1.
struct OSThread {
    static constexpr int next = 0x0;             // u32, behind it in its queue
    static constexpr int priority = 0x4;
    static constexpr int queue = 0x8;            // u32, the queue it is in
    static constexpr int tlnext = 0xC;           // u32, in the list of all threads
    static constexpr int state = 0x10;           // u16
    static constexpr int fields = 0x12;          // bytes up to here; more follow
};
enum : int { OS_STATE_STOPPED = 1, OS_STATE_RUNNABLE = 2, OS_STATE_RUNNING = 4, OS_STATE_WAITING = 8 };
constexpr int last_priority = -1;

// The list of timers is a ring, in order of expiry.
struct OSTimer {
    static constexpr int next = 0x0, prev = 0x4; // u32
    static constexpr int interval = 0x8;         // u64, 0 for once
    static constexpr int value = 0x10;           // u64, counts from the timer before
    static constexpr int mq = 0x18, msg = 0x1C;  // u32
    static constexpr int bytes = 0x20;
};

struct OSDevMgr {
    static constexpr int active = 0x0;
    static constexpr int cmdQueue = 0x8;         // u32
};

// A lock is a queue that holds one message while nobody has the interface.
struct Lock {
    gpr created, queue, message;
    recomp_func_t* create;
};
constexpr Lock serial_lock = {globals::osSiAccessQueueEnabled, globals::osSiAccessQueue, globals::osSiAccessMessage, sdk_osSiCreateAccessQueue};
constexpr Lock cartridge_lock = {globals::osPiAccessQueueEnabled, globals::osPiAccessQueue, globals::osPiAccessMessage, sdk_osPiCreateAccessQueue};

void release(uint8_t* rdram, recomp_context* ctx, const Lock& lock) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osSendMesg_recomp, lock.queue, 0, 0);
}
void create(uint8_t* rdram, recomp_context* ctx, const Lock& lock) {
    const Frame frame(rdram, ctx, 0x18);
    AT_W(lock.created) = 1;
    frame.call(osCreateMesgQueue_recomp, lock.queue, lock.message, 1);
    frame.call(osSendMesg_recomp, lock.queue, 0, 0);
}
void take(uint8_t* rdram, recomp_context* ctx, const Lock& lock) {
    const Frame frame(rdram, ctx, 0x20);
    if (AT_W(lock.created) == 0) frame.call(lock.create);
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
        thread = globals::osRunningThread(rdram);
    } else {
        wdc_require_guest_range(thread, OSThread::fields, 4);
        if (MEM_HU(OSThread::state, thread) != OS_STATE_STOPPED) frame.call(sdk_osDequeueThread, MEM_W(OSThread::queue, thread), thread);
    }
    gpr before = globals::osActiveQueue(rdram);
    if (before == thread) {
        globals::osActiveQueue(rdram) = MEM_W(OSThread::tlnext, thread);
    } else {
        for (; MEM_W(OSThread::priority, before) != last_priority; before = MEM_W(OSThread::tlnext, before)) {
            if (MEM_W(OSThread::tlnext, before) != int32_t(thread)) continue;
            MEM_W(OSThread::tlnext, before) = MEM_W(OSThread::tlnext, thread);
            break;
        }
    }
    if (int32_t(thread) == globals::osRunningThread(rdram)) frame.call(sdk_osDispatchThread);
    frame.call(__osRestoreInt_recomp, interrupts);
}

// sdk_osStopThread(thread or 0 for this one): osStopThread. Does nothing to a
// thread that is stopped already.
extern "C" void sdk_osStopThread(uint8_t* rdram, recomp_context* ctx) {
    const gpr thread = int32_t(ctx->r4);
    if (thread != 0) wdc_require_guest_range(thread, OSThread::fields, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t interrupts = frame.call(__osDisableInt_recomp);
    switch (thread == 0 ? OS_STATE_RUNNING : MEM_HU(OSThread::state, thread)) {
    case OS_STATE_RUNNING:
        MEM_H(OSThread::state, globals::osRunningThread(rdram)) = OS_STATE_STOPPED;
        frame.call(sdk_osEnqueueAndYield, 0);
        break;
    case OS_STATE_RUNNABLE:
    case OS_STATE_WAITING:
        MEM_H(OSThread::state, thread) = OS_STATE_STOPPED;
        frame.call(sdk_osDequeueThread, MEM_W(OSThread::queue, thread), thread);
        break;
    }
    frame.call(__osRestoreInt_recomp, interrupts);
}

// sdk_osEnqueueThread(queue, thread): __osEnqueueThread. Puts it behind the
// threads of the same or a higher priority.
extern "C" void sdk_osEnqueueThread(uint8_t* rdram, recomp_context* ctx) {
    const gpr queue = ctx->r4, thread = ctx->r5;
    wdc_require_guest_range(queue, 4, 4);
    wdc_require_guest_range(thread, OSThread::fields, 4);
    gpr before = queue;
    while (MEM_W(OSThread::priority, MEM_W(OSThread::next, before)) >= MEM_W(OSThread::priority, thread)) before = MEM_W(OSThread::next, before);
    MEM_W(OSThread::next, thread) = MEM_W(OSThread::next, before);
    MEM_W(OSThread::next, before) = thread;
    MEM_W(OSThread::queue, thread) = queue;
}

// sdk_osPopThread(queue): __osPopThread, takes its first thread.
extern "C" void sdk_osPopThread(uint8_t* rdram, recomp_context* ctx) {
    const gpr queue = ctx->r4;
    wdc_require_guest_range(queue, 4, 4);
    const gpr first = AT_W(queue);
    AT_W(queue) = MEM_W(OSThread::next, first);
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
    ctx->r2 = MEM_W(OSDevMgr::active, globals::osPiDevMgr) == 0 ? 0 : MEM_W(OSDevMgr::cmdQueue, globals::osPiDevMgr);
}

// sdk_osViGetCurrentContext(): __osViGetCurrentContext, the video mode on display.
extern "C" void sdk_osViGetCurrentContext(uint8_t* rdram, recomp_context* ctx) { ctx->r2 = globals::osViCurr(rdram); }

// sdk_osTimerServicesInit(): __osTimerServicesInit. Sets the clock to 0 and empties
// the timer list.
extern "C" void sdk_osTimerServicesInit(uint8_t* rdram, recomp_context*) {
    constexpr int low_word = 4; // of the u64
    for (gpr clock : {gpr(globals::osCurrentTime), ADD32(globals::osCurrentTime, low_word), gpr(globals::osBaseCounter), gpr(globals::osViIntrCount)}) AT_W(clock) = 0;
    const gpr head = globals::osTimerList(rdram);
    wdc_require_guest_range(head, OSTimer::bytes, 4);
    MEM_W(OSTimer::prev, head) = head;
    MEM_W(OSTimer::next, head) = head;
    SD(0, OSTimer::value, head);
    SD(0, OSTimer::interval, head);
    MEM_W(OSTimer::mq, head) = 0;
    MEM_W(OSTimer::msg, head) = 0;
}

// sdk_osTimerInterrupt(): __osTimerInterrupt. Sends the messages of all timers that
// have expired, starts periodic ones again, and sets the interrupt for the next.
extern "C" void sdk_osTimerInterrupt(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const auto empty = [&] { return MEM_W(OSTimer::next, globals::osTimerList(rdram)) == globals::osTimerList(rdram); };
    if (empty()) return;
    while (!empty()) {
        const gpr timer = MEM_W(OSTimer::next, globals::osTimerList(rdram));
        const uint32_t now = frame.call(wdc_get_count);
        const uint32_t elapsed = now - globals::osTimerCounter(rdram);
        globals::osTimerCounter(rdram) = now;
        if (elapsed < LD(OSTimer::value, timer)) {
            const uint64_t left = LD(OSTimer::value, timer) - elapsed;
            SD(left, OSTimer::value, timer);
            frame.call(osSetTime_recomp, uint32_t(left >> 32), uint32_t(left));
            return;
        }
        MEM_W(OSTimer::next, MEM_W(OSTimer::prev, timer)) = MEM_W(OSTimer::next, timer);
        MEM_W(OSTimer::prev, MEM_W(OSTimer::next, timer)) = MEM_W(OSTimer::prev, timer);
        MEM_W(OSTimer::next, timer) = 0;
        MEM_W(OSTimer::prev, timer) = 0;
        if (MEM_W(OSTimer::mq, timer) != 0)
            frame.call(osSendMesg_recomp, MEM_W(OSTimer::mq, timer), MEM_W(OSTimer::msg, timer), 0);
        if (const uint64_t period = LD(OSTimer::interval, timer)) {
            SD(period, OSTimer::value, timer);
            frame.call(sdk_osInsertTimer, timer);
        }
    }
    frame.call(sdk_osSetCompare, 0);
    globals::osTimerCounter(rdram) = 0;
}

// sdk_osInsertTimer(OSTimer): __osInsertTimer. Puts it where it expires in turn
// and makes its value, and the next one's, relative. Returns the relative
// value, 64 bits.
extern "C" void sdk_osInsertTimer(uint8_t* rdram, recomp_context* ctx) {
    const gpr timer = ctx->r4;
    wdc_require_guest_range(timer, OSTimer::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t interrupts = frame.call(__osDisableInt_recomp);
    const gpr head = globals::osTimerList(rdram);
    gpr next = MEM_W(OSTimer::next, head);
    uint64_t ticks = LD(OSTimer::value, timer);
    for (; next != head && ticks > LD(OSTimer::value, next); next = MEM_W(OSTimer::next, next)) ticks -= LD(OSTimer::value, next);
    SD(ticks, OSTimer::value, timer);
    if (next != head) {
        const uint64_t after = LD(OSTimer::value, next) - ticks; // SD evaluates its value twice
        SD(after, OSTimer::value, next);
    }
    MEM_W(OSTimer::next, timer) = next;
    MEM_W(OSTimer::prev, timer) = MEM_W(OSTimer::prev, next);
    MEM_W(OSTimer::next, MEM_W(OSTimer::prev, next)) = timer;
    MEM_W(OSTimer::prev, next) = timer;
    frame.call(__osRestoreInt_recomp, interrupts);
    ctx->r2 = int32_t(ticks >> 32);
    ctx->r3 = int32_t(ticks);
}
