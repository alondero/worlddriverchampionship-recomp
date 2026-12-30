#include "game_car.h"
#include "game_driving.h"
#include "guest_memory.h"
#include "race_display.h"
#include <utility>

namespace {
using wdc::guest::address;

// Controller record: 0x7C bytes, four per input snapshot.
struct Record {
    static constexpr int actions = 0x00;     // u32 mask
    static constexpr int stick_x = 0x24;     // s8
    static constexpr int stick_y = 0x25;     // s8
    static constexpr int steering = 0x26;    // s8
    static constexpr int menu_only = 0x27;   // u8, suppresses driving actions
    static constexpr int no_controller = 0x28; // s32
    static constexpr int pad = 0x74;         // OSContPad*
};
// OSContPad: u16 buttons, s8 stick x/y, u8 error.
constexpr uint8_t no_response = 8;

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
    wdc_require_guest_range(record, 0x7C, 4);
    const gpr pad = MEM_W(Record::pad, record);
    wdc_require_guest_range(pad, 6, 2);
    const uint8_t error = MEM_BU(4, pad);
    MEM_W(Record::no_controller, record) = error == no_response;
    if (error) {
        MEM_H(0, pad) = 0;
        MEM_B(2, pad) = 0;
        MEM_B(3, pad) = 0;
    }
    MEM_B(Record::stick_x, record) = MEM_B(2, pad);
    MEM_B(Record::stick_y, record) = MEM_B(3, pad);
    uint32_t actions = remap(MEM_HU(0, pad), button_actions);
    if (!MEM_BU(Record::menu_only, record)) {
        MEM_B(Record::steering, record) = MEM_B(Record::stick_x, record);
        const bool pulled_back = MEM_B(3, pad) < reverse_stick;
        const uint32_t held = actions;
        actions |= remap(held, driving_actions);
        if ((held & accelerate) && pulled_back) actions |= reverse;
    }
    MEM_W(Record::actions, record) = actions;
    wdc::driving::add_pedal_actions(rdram, record);
}

// input_brake_light_callback(snapshot): race callback of the input worker. A held
// brake action restarts the driven car's brake-light timer at +0x2E4, which
// replay_count_down_brake_lights counts down once per consumed sample. The race's pictures are
// timed by when its samples arrive, src/race_display.cpp.
extern "C" void input_brake_light_callback(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr player_cars = address(0x800ABE30); // s32[2]
    constexpr uint32_t braking = 0x00040000;
    const gpr snapshot = ctx->r4;
    wdc_require_guest_range(snapshot, 2 * 0x7C, 4);
    wdc::race_display::sample_arrived();
    for (int player = 0; player < 2; ++player) {
        if (!(uint32_t(MEM_W(player * 0x7C, snapshot)) & braking)) continue;
        const gpr car = wdc::car::object(MEM_W(player * 4, player_cars));
        wdc_require_guest_range(car, wdc::car::car_bytes, 4);
        MEM_W(0x2E4, car) = 3;
    }
}
