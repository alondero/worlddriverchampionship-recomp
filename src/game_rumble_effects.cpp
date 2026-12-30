#include "guest_call.h"
#include "guest_globals.h"
#include "guest_memory.h"

#include <algorithm>
#include <initializer_list>

extern "C" {
void rumble_effect_start(uint8_t*, recomp_context*); // player, wait, motor on, on, off, length: starts an effect
void wdc_motor_init(uint8_t*, recomp_context*); // SI queue, OSPfs, port
void wdc_motor_stop(uint8_t*, recomp_context*); // OSPfs
}

// Rumble effects: which pads have a Rumble Pak, and what a crash or the ground
// feels like. An effect switches the motor on and off in turn until its length
// has passed. src/game_rumble.cpp runs the effects, once for each poll of the
// input worker; all times count those polls. The two pads' state is at fixed
// USA addresses.
namespace {
using wdc::guest::argument;
using wdc::guest::address;
using wdc::guest::Frame;

constexpr int players = 2;
constexpr uint32_t pak_handle_bytes = 0x68;

// An OSContStatus of the controller query.
constexpr int status_bytes = 4, status = 2;      // u8
constexpr int pak_inserted = 1;

// How the ground feels, u8[6][3] by the surface under the car. Zeros follow
// the table, so any other surface feels like nothing.
constexpr int crash_off = 0, ground_on = 1, ground_off = 2;
constexpr int surface_ids = 256, surface_bytes = 3;

enum Event { Crash = 1, Impact = 2, Scrape = 3 }; // the first of src/game_car_sound.cpp
constexpr float hard_crash = 128.0f;             // of the strength that src/game_car_sound.cpp works out
constexpr float slowest = 5.0f;                  // m/s: nothing is felt up to it

gpr handle(int player) { return address(globals::pak_handles.address + uint32_t(player) * pak_handle_bytes); }
bool query_shows_pak(uint8_t* rdram, gpr statuses, int player) {
    return (MEM_BU(player * status_bytes + status, statuses) & pak_inserted) != 0;
}
}

// rumble_effects_stop(): stops both pads' effects. The first call also allows
// rumble and has every Pak looked at, as if it had just been inserted.
extern "C" void rumble_effects_stop(uint8_t* rdram, recomp_context*) {
    const bool first = globals::rumble_ever_reset(rdram) == 0;
    for (int player = 0; player < players; ++player) {
        for (gpr state : {globals::rumble_pulse_left, globals::rumble_motor_on, globals::rumble_on_time, globals::rumble_off_time, globals::rumble_effect_left, globals::rumble_pending}) MEM_H(player * 2, state) = 0;
        if (first) MEM_W(player * 4, globals::rumble_had_pak) = 0;
    }
    if (!first) return;
    globals::rumble_enabled(rdram) = 1;
    globals::rumble_ever_reset(rdram) = 1;
}

// rumble_inspect_inserted_pak(OSContStatus[]): looks whether a Pak that has just been
// inserted is a Rumble Pak. After each query, on the input worker's thread.
extern "C" void rumble_inspect_inserted_pak(uint8_t* rdram, recomp_context* ctx) {
    const gpr statuses = ctx->r4;
    wdc_require_guest_range(statuses, players * status_bytes);
    const Frame frame(rdram, ctx, 0x40);
    for (int player = 0; player < players; ++player) {
        if (!query_shows_pak(rdram, statuses, player)) {
            MEM_B(player, globals::rumble_pak_present) = 0;
        } else if (MEM_W(player * 4, globals::rumble_had_pak) == 0 && globals::rumble_enabled(rdram) != 0) {
            MEM_B(player, globals::rumble_pak_present) = 0;
            if (frame.call(wdc_motor_init, globals::controller_queue, handle(player), player) == 0) MEM_B(player, globals::rumble_pak_present) = 1;
        }
    }
}

// rumble_note_pads_with_pak(OSContStatus[]): notes which pads had a Pak, before the
// next query overwrites the answer.
extern "C" void rumble_note_pads_with_pak(uint8_t* rdram, recomp_context* ctx) {
    const gpr statuses = ctx->r4;
    wdc_require_guest_range(statuses, players * status_bytes);
    for (int player = 0; player < players; ++player)
        MEM_W(player * 4, globals::rumble_had_pak) = query_shows_pak(rdram, statuses, player);
}

// rumble_request_pak_search(): has the Rumble Paks looked for again.
extern "C" void rumble_request_pak_search(uint8_t* rdram, recomp_context*) { globals::rumble_redetect(rdram) = 1; }

// rumble_effect_start(player, wait, motor on, on time, off time, length): starts
// an effect, unless the pad still has one. `wait` is the time to the first
// switch and `motor on` the state the motor is said to be in. Not in a replay.
extern "C" void rumble_effect_start(uint8_t* rdram, recomp_context* ctx) {
    if (globals::next_race_is_replay(rdram) != 0) return;
    const int32_t player = int16_t(ctx->r4);
    wdc_require_guest_index(player, players);
    const int at = player * 2;
    if (MEM_H(at, globals::rumble_pending) != 0) return;
    MEM_H(at, globals::rumble_pulse_left) = int16_t(ctx->r5);
    MEM_H(at, globals::rumble_motor_on) = int16_t(ctx->r6);
    MEM_H(at, globals::rumble_on_time) = int16_t(ctx->r7);
    MEM_H(at, globals::rumble_off_time) = int16_t(argument(rdram, ctx, 5));
    MEM_H(at, globals::rumble_effect_left) = int16_t(argument(rdram, ctx, 6));
    MEM_H(at, globals::rumble_pending) = 1;
}

// rumble_update_driving(player, event, float32 strength, float32 speed in m/s):
// rumble for a frame of driving. An impact or scrape stronger than 1 rumbles
// for a longer part of 9 polls the stronger it is, and a hard crash gives one
// long pulse. Otherwise the ground is felt: longer pulses the faster the car
// goes, further apart below 30 m/s.
extern "C" void rumble_update_driving(uint8_t* rdram, recomp_context* ctx) {
    const int player = int16_t(ctx->r4), event = int16_t(ctx->r5);
    const float strength = std::bit_cast<float>(uint32_t(ctx->r6)), speed = std::bit_cast<float>(uint32_t(ctx->r7));
    const Frame frame(rdram, ctx, 0x20);
    const auto start = [&](int on, int off, int length) { frame.call(rumble_effect_start, player, 0, 0, on, off, length); };
    if ((event == Impact || event == Scrape) && strength > 1.0f) {
        const int on = std::min<int>(int16_t(TRUNC_W_S(strength * 0.5f + 0.5f)), 7);
        start(on, 9 - on, 10);
        return;
    }
    const int ground = globals::surface_sound(rdram);
    if (ground == -1 || !(speed > slowest)) return;
    wdc_require_guest_index(ground, surface_ids);
    const auto feel = [&](int field) -> int { return MEM_BU(ground * surface_bytes + field, globals::rumble_surfaces); };
    if (event == Crash && strength >= hard_crash) {
        const int on = (int16_t(TRUNC_W_S(strength) - 128) >> 4) + 1, off = feel(crash_off);
        start(on, off, on + off);
        return;
    }
    int on = feel(ground_on), off = feel(ground_off);
    if (speed < 30.0f) off = int16_t(off + TRUNC_W_S((30.0f - speed) * 0.25f));
    if (speed > 10.0f) on = int16_t(on + TRUNC_W_S((speed - 10.0f) * 0.05f));
    if (on != 0 && off != 0) start(on, off, 8);
}

// rumble_find_paks(): finds the Rumble Paks and stops their motors. Nothing
// calls it.
extern "C" void rumble_find_paks(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    for (int player = 0; player < players; ++player) {
        if (frame.call(wdc_motor_init, globals::controller_queue, handle(player), player) != 0) continue;
        MEM_B(player, globals::rumble_pak_present) = 1;
        frame.call(wdc_motor_stop, handle(player));
    }
}
