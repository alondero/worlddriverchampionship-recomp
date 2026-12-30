#include "game_cheats.h"
#include "guest_call.h"
#include "guest_memory.h"
#include <tuple>

extern "C" {
void vec2_angle(uint8_t*, recomp_context*); // f12 x, f14 y: heading angle
void memory_copy(uint8_t*, recomp_context*); // out, source, bytes: copy
void wdc_compare_string(uint8_t*, recomp_context*); // text, text: 0 when equal
void vec2_normalize(uint8_t*, recomp_context*); // out, vector: normalize x and y
void ground_find_start_polygon(uint8_t*, recomp_context*); // dynamics, wheels: settle on the ground
void career_driver_name(uint8_t*, recomp_context*); // driver record: name
void career_driver(uint8_t*, recomp_context*); // career: driver record
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
}

// car_setup_dynamics(dynamics, placement, model): puts a car on the grid with
// the handling of its model. Loader thread, before the race runs. `dynamics`
// is +0xBA4 in a car record, `placement` its 4x4 float32 start matrix.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

constexpr uint32_t player_car = 0x800BA7F0, dynamics_offset = 0xBA4;
constexpr gpr career = address(0x80097D00);
constexpr gpr light_player = address(0x80092350); // the EVILROB car is in play
constexpr uint32_t handling = 0x80090CD0, handling_bytes = 160;
constexpr int mccloud = 27, evilrob = 35;
constexpr gpr car_text = address(0x8009C690), evilrob_name = address(0x8009C6C0),
    evilrob_text = address(0x8009C6C8), name_text = address(0x8009C6DC);
constexpr gpr ride_height = address(0x8009C6E8), constants = address(0x8009C6EC); // float32
constexpr int wheels = 4;

// Handling field -> dynamics field, copied unchanged.
constexpr struct { int from, to; } copied[] = {
    {0x00, 0x60}, {0x04, 0x64}, {0x08, 0x68}, {0x0C, 0x6C}, {0x10, 0x70}, {0x14, 0x74}, {0x28, 0x13C},
    {0x4C, 0x22C}, {0x44, 0x230}, {0x48, 0x234}, {0x40, 0x238}, {0x78, 0x264}, {0x5C, 0x248},
    {0x60, 0x24C}, {0x64, 0x250}, {0x68, 0x254}, {0x6C, 0x258}, {0x70, 0x25C}, {0x74, 0x260},
    {0x7C, 0x268}, {0x80, 0x26C}, {0x84, 0x270}, {0x88, 0x274}, {0x8C, 0x278}, {0x90, 0x27C},
};
}

extern "C" void car_setup_dynamics(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, placement = ctx->r5;
    int32_t model = int32_t(ctx->r6);
    wdc_require_guest_range(car, 0xCFC, 4);
    wdc_require_guest_range(placement, 0x40, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x78);
    const auto set = [&](int offset, float value) { store_float(rdram, car, offset, value); };
    const auto get = [&](int offset) { return load_float(rdram, car, offset); };
    const auto constant = [&](int index) { return load_float(rdram, constants, index * 4); };

    frame.call(sdk_rmonPrintf_empty, car_text, model);
    if (uint32_t(car) - dynamics_offset == player_car) {
        const auto driver_name = [&] { return frame.call(career_driver_name, frame.call(career_driver, career)); };
        const bool light = model == mccloud &&
            (frame.call(wdc_compare_string, driver_name(), evilrob_name) == 0 ||
             wdc::cheats::enabled(wdc::cheats::Cheat::EvilRob));
        if (light) {
            MEM_W(0, light_player) = 1;
            model = evilrob;
            frame.call(sdk_rmonPrintf_empty, evilrob_text);
        } else {
            frame.call(sdk_rmonPrintf_empty, name_text, driver_name());
            MEM_W(0, light_player) = 0;
        }
    }

    // At rest: velocity, forces and integrator state.
    for (int i = 0; i < wheels; ++i) {
        for (int axis = 0; axis < 12; axis += 4) {
            set(0xC8 + i * 12 + axis, 0.0f);
            set(0x108 + i * 12 + axis, 0.0f);
        }
        set(0xF8 + i * 4, 0.0f);
    }
    for (int offset = 0; offset < 0x50; offset += 4) set(offset, 0.0f);
    const gpr forward = frame.local(0x68);
    frame.call(vec2_normalize, forward, placement);
    MEM_W(0, car) = MEM_W(0x30, placement);
    MEM_W(4, car) = MEM_W(0x34, placement);
    set(0x8, load_float(rdram, placement, 0x38) + load_float(rdram, ride_height));
    set(0xC, 0.0f);
    set(0x10, 0.0f);
    set(0x14, frame.call_float(vec2_angle, load_float(rdram, forward), load_float(rdram, forward, 4)));

    const gpr table = address(handling + uint32_t(model) * handling_bytes);
    wdc_require_guest_range(table, handling_bytes, 4);
    const auto tuned = [&](int offset) { return load_float(rdram, table, offset); };
    for (const auto [from, to] : copied) MEM_W(to, car) = MEM_W(from, table);

    for (int i = 0; i < wheels; ++i) {
        const int axle = i < 2 ? 0x18 : 0x20;
        MEM_W(0x78 + i * 4, car) = MEM_W(axle, table);
        MEM_W(0x88 + i * 4, car) = MEM_W(axle + 4, table);
        MEM_B(0x138 + i, car) = 0;
        set(0x1D8 + i * 4, constant(0));
        set(0x1E8 + i * 4, constant(2));
        set(0x1C8 + i * 4, constant(1));
        for (int offset : {0x214, 0x204, 0x50}) set(offset + i * 4, 0.0f);
    }
    set(0x1F8, 7.0f);
    set(0x1FC, constant(3));
    set(0x200, constant(4));

    // Wheel positions about the centre of mass: half track, wheelbase, height.
    const float front = get(0x60), left = get(0x64), right = get(0x68), rear = get(0x6C);
    for (const auto& [offset, x, y, z] : {std::tuple{0x98, front, right, get(0x70)}, {0xA4, front, -right, get(0x70)},
                                        {0xB0, -left, rear, get(0x74)}, {0xBC, -left, -rear, get(0x74)}}) {
        set(offset, x);
        set(offset + 4, y);
        set(offset + 8, z);
    }

    // Inverse mass, then the inverse inertia tensor's diagonal.
    set(0x140, 1.0f / get(0x13C));
    for (int offset = 0x144; offset < 0x184; offset += 4) set(offset, 0.0f);
    set(0x144, 1.0f / tuned(0x2C));
    set(0x158, 1.0f / tuned(0x30));
    set(0x16C, 1.0f / tuned(0x34));
    set(0x184, 1.0f / tuned(0x34));
    set(0x224, constant(5));
    set(0x228, 0.0f);
    set(0x23C, float(int32_t(MEM_W(0x58, table))));
    const float power = tuned(0x38), peak = tuned(0x3C);
    set(0x280, power / peak);
    set(0x284, power / (peak * peak));
    set(0x288, -power / (peak * peak * peak));

    // Settle, then use the first contact as every wheel's history.
    frame.call(ground_find_start_polygon, car, wheels);
    for (int i = 0; i < wheels; ++i) {
        for (int offset = 0x28C; offset <= 0x2DC; offset += 0x14) MEM_W(offset + i * 4, car) = MEM_W(offset + 0x10, car);
        frame.call(memory_copy, ADD32(car, 0x2F0 + i * 0x10), ADD32(car, 0x330), 0x10);
    }
    for (int i = 0; i < 50; ++i) {
        MEM_W(0x3A4 + i * 0x30, car) = -1;
        MEM_W(0x3A8 + i * 0x30, car) = -1;
    }
    for (int offset : {0x378, 0x374, 0x240}) MEM_W(offset, car) = 0;
    constexpr struct { int from, to; } late[] = {{0x50, 0x340}, {0x54, 0x344}, {0x94, 0x348}, {0x98, 0x34C}, {0x9C, 0x350}};
    for (const auto [from, to] : late) MEM_W(to, car) = MEM_W(from, table);
    MEM_B(0xCF8, car) = 0;
    set(0xCF4, 0.0f);
    set(0x244, 0.0f);
}
