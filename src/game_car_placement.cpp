#include "game_track.h"

#include <bit>
#include <initializer_list>

extern "C" {
void func_80009824(uint8_t*, recomp_context*); // ground probe: forget its ground
void func_80013A50(uint8_t*, recomp_context*); // out, a, b: 3x3 product a * b
void func_80019F80(uint8_t*, recomp_context*); // out, x, y, z: set a vector
void func_8001A040(uint8_t*, recomp_context*); // a, b, factor: a += b * factor
void func_8001A0C8(uint8_t*, recomp_context*); // out, a, b: a - b
void func_8001A174(uint8_t*, recomp_context*); // out, a, b: a x b
void func_8001A1C0(uint8_t*, recomp_context*); // out, a, b: the middle
void func_8001A2AC(uint8_t*, recomp_context*); // vector: normalize
void func_8001A97C(uint8_t*, recomp_context*); // out, matrix: copy
void func_8001AA70(uint8_t*, recomp_context*); // out: identity matrix
void func_8002FF20(uint8_t*, recomp_context*); // wheel: no rotation, at the origin
void func_8002FFD4(uint8_t*, recomp_context*); // wheel: lift it off any mark
void func_8003003C(uint8_t*, recomp_context*); // car: start its dynamics where it stands
void func_8003007C(uint8_t*, recomp_context*); // car: forget where it was
void func_8003092C(uint8_t*, recomp_context*); // car, degrees, axis: turn it
void func_80031920(uint8_t*, recomp_context*); // out matrix, grid slot: find the place
void func_800364A0(uint8_t*, recomp_context*); // dynamics, placement, model: start
void func_80070730(uint8_t*, recomp_context*); // out matrix, degrees, x, y, z: guRotateF
}

// Placing a car: where it stands before anything moves it, and its place on
// the starting grid. Metres; x forward, y left, z up in a car's own axes. Game
// thread. src/game_car_motion.cpp goes on from here.
namespace {
using namespace wdc::track;

// Car fields. A placement is a float32[4][4] matrix: forward, left, up, position.
constexpr int model_record = 0x4;
constexpr int placement = 0x14, old_placement = 0x54, shadow_placement = 0x5E4;
constexpr int row = 0x10;
constexpr int wheel_records = 0x94, wheel_bytes = 0x84, wheels = 4;
constexpr int grid_slot = 0x2E0, ground_probe = 0x2F4;
constexpr int driving_line = 0x3C4;               // u32: the stretch of it that the car is on
constexpr int hidden = 0xB68, dynamics = 0xBA4;
constexpr int controls = 0x189C, manual_gears = 1; // u8 flags

// Wheel fields.
constexpr int mark_edges = 0x40, mark_edges_end = 0x70; // float32[4][3]
constexpr int wheel_car = 0x7C, mark_strip = 0x80;      // u32

constexpr uint32_t model_records = 0x80081030;
constexpr int record_shift = 7;

gpr wheel(gpr car, int number) { return ADD32(car, wheel_records + number * wheel_bytes); }

// Turns a car around an axis of its own; the degrees come as float32 bits.
void turn_around(uint8_t* rdram, recomp_context* ctx, int axis) {
    const gpr car = ctx->r4;
    const float degrees = std::bit_cast<float>(uint32_t(ctx->r5));
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8003092C, car, degrees, ADD32(car, placement + axis * row));
}
}

// USA func_8002FF20(wheel): no rotation, at the origin.
extern "C" void func_8002FF20(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8001AA70, record);
}

// USA func_8002FF40(car): a new car object, when the game starts.
extern "C" void func_8002FF40(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    for (int matrix : {placement, shadow_placement, old_placement}) frame.call(func_8001AA70, ADD32(car, matrix));
    for (int i = 0; i < wheels; ++i) {
        MEM_W(wheel_car, wheel(car, i)) = int32_t(car);
        frame.call(func_8002FF20, wheel(car, i));
    }
    MEM_W(hidden, car) = 0;
    MEM_B(controls, car) = MEM_BU(controls, car) & ~manual_gears;
}

// USA func_8002FFE8(wheel): forgets the tire marks it left.
extern "C" void func_8002FFE8(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    wdc_require_guest_range(record, wheel_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    for (int field = mark_edges; field < mark_edges_end; field += 4) MEM_W(field, record) = 0;
    MEM_W(mark_strip, record) = 0;
    frame.call(func_8002FFD4, record);
}

// USA func_8003003C(car): starts its dynamics where it stands, for its model.
extern "C" void func_8003003C(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t model = int32_t(uint32_t(MEM_W(model_record, car)) - model_records) >> record_shift;
    frame.call(func_800364A0, ADD32(car, dynamics), ADD32(car, placement), model);
}

// USA func_8003007C(car): after it was put somewhere else, so that nothing
// connects it with the place it was at.
extern "C" void func_8003007C(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(driving_line, car) = 0;
    frame.call(func_8001A97C, ADD32(car, old_placement), ADD32(car, placement));
    for (int i = 0; i < wheels; ++i) frame.call(func_8002FFD4, wheel(car, i));
}

// USA func_800300DC(car): back to its grid slot.
extern "C" void func_800300DC(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80031920, ADD32(car, placement), int32_t(MEM_W(grid_slot, car)));
    frame.call(func_8003007C, car);
    frame.call(func_80009824, ADD32(car, ground_probe));
    frame.call(func_8003003C, car);
}

// USA func_80031920(out matrix, grid slot): the place of a car in it. A slot is
// the line at its front, from right to left; the car's middle is 2 m behind.
extern "C" void func_80031920(uint8_t* rdram, recomp_context* ctx) {
    constexpr float behind_line = 2.0f;
    const gpr out = ctx->r4;
    const int32_t slot = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const gpr right_end = ADD32(item(MEM_W(data, state), slot, grid_slot_bytes), grid), left_end = ADD32(right_end, 12);
    const gpr forward = out, left = ADD32(out, row), up = ADD32(out, row * 2), position = ADD32(out, row * 3);
    frame.call(func_80019F80, up, 0.0f, 0.0f, 1.0f);
    frame.call(func_8001A0C8, left, left_end, right_end);
    frame.call(func_8001A174, forward, left, up);
    frame.call(func_8001A2AC, forward);
    frame.call(func_8001A174, left, up, forward);
    frame.call(func_8001A2AC, left);
    frame.call(func_8001A1C0, position, right_end, left_end);
    frame.call(func_8001A040, position, forward, -behind_line);
}

// USA func_8003092C(car, float32 degrees, axis): turns a car where it stands,
// around an axis in the world.
extern "C" void func_8003092C(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, axis = ctx->r6;
    const float degrees = std::bit_cast<float>(uint32_t(ctx->r5));
    const Frame frame(rdram, ctx, 0x68);
    const gpr rotation = frame.local(0x28), matrix = ADD32(car, placement);
    frame.call(func_80070730, rotation, degrees, load_float(rdram, axis), load_float(rdram, axis, 4), load_float(rdram, axis, 8));
    frame.call(func_80013A50, matrix, matrix, rotation);
}

// USA func_80030984(car, float32 degrees): turns it around its up axis. Nothing
// calls this function or the next two.
extern "C" void func_80030984(uint8_t* rdram, recomp_context* ctx) {
    turn_around(rdram, ctx, 2);
}

// USA func_800309AC(car, float32 degrees): around its left axis.
extern "C" void func_800309AC(uint8_t* rdram, recomp_context* ctx) {
    turn_around(rdram, ctx, 1);
}

// USA func_800309D4(car, float32 degrees): around its forward axis.
extern "C" void func_800309D4(uint8_t* rdram, recomp_context* ctx) {
    turn_around(rdram, ctx, 0);
}
