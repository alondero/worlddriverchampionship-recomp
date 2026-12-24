#include "boss_rsp.h"
#include "recomp.h"
#include "ultramodern/ultramodern.hpp"
#include <array>
#include <mutex>

extern "C" void osSetEventMesg_recomp(uint8_t*, recomp_context*);
extern "C" void osSpTaskStartGo_recomp(uint8_t*, recomp_context*);

// Starts a graphics task on the RSP: osSpTaskStartGo.
extern "C" void wdc_sp_start_task(uint8_t* rdram, recomp_context* ctx) {
    // Both USA callers (80025204 and 800252B8) submit BOSS graphics tasks.
    // Publish the pending task before the runtime can dispatch it.
    wdc::rsp::task_submitted();
    osSpTaskStartGo_recomp(rdram, ctx);
}

// Game-side OS event registrations for the BOSS device in boss_rsp.cpp. Kept
// apart so offline replay tools link the device without the guest OS.
namespace {
struct Event { int32_t queue = 0; int32_t message = 0; };
std::array<Event, 16> events;
std::mutex event_mutex;
}

// osSetEventMesg(event, queue, message), also noted here for events BOSS raises.
extern "C" void wdc_set_event(uint8_t* rdram, recomp_context* ctx) {
    const auto event = static_cast<unsigned>(ctx->r4);
    if (event < events.size()) {
        std::lock_guard lock(event_mutex);
        events[event] = {static_cast<int32_t>(ctx->r5), static_cast<int32_t>(ctx->r6)};
    }
    osSetEventMesg_recomp(rdram, ctx);
}

void wdc::rsp::post_game_event(unsigned event) {
    Event target;
    {
        std::lock_guard lock(event_mutex);
        // The device only posts events the game registered, but it must not
        // throw on the graphics worker if it posts one that was never
        // registered. An event outside the table is dropped here; an event
        // inside it that was never registered has a null queue and is
        // dropped below.
        if (event >= events.size()) return;
        target = events[event];
    }
    if (target.queue) ultramodern::enqueue_external_message(target.queue, target.message, false, false);
}
