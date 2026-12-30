#include "game_car.h"
#include "game_driving.h"
#include "guest_memory.h"
#include "race_display.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <utility>

namespace {
using wdc::guest::address;
using layout::Car;
using layout::ContPad;
using layout::PadRecord;

constexpr uint8_t no_response = 8; // ContPad::error

constexpr std::pair<uint32_t, uint32_t> button_actions[] = {
    {0x0800, 0x0008}, {0x0400, 0x0002}, {0x0200, 0x0004}, {0x0100, 0x0001}, // D-Pad U D L R
    {0x8000, 0x0010}, {0x4000, 0x0020}, {0x0020, 0x1000}, {0x0010, 0x2000}, // A B L R
    {0x2000, 0x8000}, {0x1000, 0x4000},                                     // Z Start
    {0x0008, 0x0100}, {0x0001, 0x0200}, {0x0004, 0x0400}, {0x0002, 0x0800}, // C U R D L
};
constexpr std::pair<uint32_t, uint32_t> driving_actions[] = {
    {0x8000, 0x00200000}, {0x2000, 0x00100000},
    {0x0010, 0x00010000}, {0x0020, 0x00040000},
    {0x0100, 0x01000000}, {0x0200, 0x02000000}, {0x0400, 0x04000000}, {0x0800, 0x08000000},
};
constexpr uint32_t accelerate = 0x0010, reverse = 0x00020000;
constexpr int reverse_stick = -40; // N64 stick units

template <std::size_t Count>
uint32_t remap(uint32_t held, const std::pair<uint32_t, uint32_t> (&map)[Count]) {
    uint32_t result = 0;
    for (const auto& [from, to] : map) if (held & from) result |= to;
    return result;
}
}

// input_map_controller_actions(record): turns one polled controller pad into menu and
// driving actions. Input worker thread, on the snapshot being filled.
extern "C" void input_map_controller_actions(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    wdc_require_guest_range(record, PadRecord::bytes, 4);
    const gpr pad = MEM_W(PadRecord::pad, record);
    wdc_require_guest_range(pad, ContPad::bytes, 2);
    const uint8_t error = MEM_BU(ContPad::error, pad);
    MEM_W(PadRecord::no_controller, record) = error == no_response;
    if (error) {
        MEM_H(ContPad::buttons, pad) = 0;
        MEM_B(ContPad::stick_x, pad) = 0;
        MEM_B(ContPad::stick_y, pad) = 0;
    }
    MEM_B(PadRecord::raw_x, record) = MEM_B(ContPad::stick_x, pad);
    MEM_B(PadRecord::raw_y, record) = MEM_B(ContPad::stick_y, pad);
    uint32_t actions = remap(MEM_HU(ContPad::buttons, pad), button_actions);
    if (!MEM_BU(PadRecord::menu_only, record)) {
        MEM_B(PadRecord::raw_steering, record) = MEM_B(PadRecord::raw_x, record);
        const bool pulled_back = MEM_B(ContPad::stick_y, pad) < reverse_stick;
        const uint32_t held = actions;
        actions |= remap(held, driving_actions);
        if ((held & accelerate) && pulled_back) actions |= reverse;
    }
    MEM_W(PadRecord::actions, record) = actions;
    wdc::driving::add_pedal_actions(rdram, record);
}

// input_brake_light_callback(snapshot): race callback of the input worker. A held
// brake action restarts the driven car's brake-light timer, which
// replay_count_down_brake_lights counts down once per consumed sample. The race's pictures are
// timed by when its samples arrive, src/race_display.cpp.
extern "C" void input_brake_light_callback(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t braking = 0x00040000;
    const gpr snapshot = ctx->r4;
    wdc_require_guest_range(snapshot, 2 * PadRecord::bytes, 4);
    wdc::race_display::sample_arrived();
    for (int player = 0; player < 2; ++player) {
        if (!(uint32_t(MEM_W(PadRecord::actions + player * PadRecord::bytes, snapshot)) & braking)) continue;
        const gpr car = wdc::car::object(MEM_W(player * 4, globals::player_cars));
        wdc_require_guest_range(car, Car::bytes, 4);
        MEM_W(Car::brake_light_timer, car) = 3;
    }
}
