#include "game_track.h"
#include "guest_globals.h"

#include <bit>
#include <initializer_list>

extern "C" {
void ground_probe_reset_car(uint8_t*, recomp_context*); // ground probe: forget its ground
void rotation_multiply(uint8_t*, recomp_context*); // out, a, b: 3x3 product a * b
void vec3_set(uint8_t*, recomp_context*); // out, x, y, z: set a vector
void vec3_add_scaled_in_place(uint8_t*, recomp_context*); // a, b, factor: a += b * factor
void vec3_subtract(uint8_t*, recomp_context*); // out, a, b: a - b
void vec3_cross(uint8_t*, recomp_context*); // out, a, b: a x b
void vec3_midpoint(uint8_t*, recomp_context*); // out, a, b: the middle
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void matrix_copy(uint8_t*, recomp_context*); // out, matrix: copy
void matrix_set_identity(uint8_t*, recomp_context*); // out: identity matrix
void wheel_reset_placement(uint8_t*, recomp_context*); // wheel: no rotation, at the origin
void car_reset_tire_marks(uint8_t*, recomp_context*); // wheel: lift it off any mark
void car_start_dynamics(uint8_t*, recomp_context*); // car: start its dynamics where it stands
void car_forget_previous_place(uint8_t*, recomp_context*); // car: forget where it was
void car_turn_around_axis(uint8_t*, recomp_context*); // car, degrees, axis: turn it
void grid_slot_place(uint8_t*, recomp_context*); // out matrix, grid slot: find the place
void car_setup_dynamics(uint8_t*, recomp_context*); // dynamics, placement, model: start
void sdk_guRotateF(uint8_t*, recomp_context*); // out matrix, degrees, x, y, z: guRotateF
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

constexpr int record_shift = 7;

gpr wheel(gpr car, int number) { return ADD32(car, wheel_records + number * wheel_bytes); }

// Turns a car around an axis of its own; the degrees come as float32 bits.
void turn_around(uint8_t* rdram, recomp_context* ctx, int axis) {
    const gpr car = ctx->r4;
    const float degrees = std::bit_cast<float>(uint32_t(ctx->r5));
    const Frame frame(rdram, ctx, 0x18);
    frame.call(car_turn_around_axis, car, degrees, ADD32(car, placement + axis * row));
}
}

// wheel_reset_placement(wheel): no rotation, at the origin.
extern "C" void wheel_reset_placement(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(matrix_set_identity, record);
}

// car_construct(car): a new car object, when the game starts.
extern "C" void car_construct(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    for (int matrix : {placement, shadow_placement, old_placement}) frame.call(matrix_set_identity, ADD32(car, matrix));
    for (int i = 0; i < wheels; ++i) {
        MEM_W(wheel_car, wheel(car, i)) = int32_t(car);
        frame.call(wheel_reset_placement, wheel(car, i));
    }
    MEM_W(hidden, car) = 0;
    MEM_B(controls, car) = MEM_BU(controls, car) & ~manual_gears;
}

// wheel_forget_tire_marks(wheel): forgets the tire marks it left.
extern "C" void wheel_forget_tire_marks(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    wdc_require_guest_range(record, wheel_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    for (int field = mark_edges; field < mark_edges_end; field += 4) MEM_W(field, record) = 0;
    MEM_W(mark_strip, record) = 0;
    frame.call(car_reset_tire_marks, record);
}

// car_start_dynamics(car): starts its dynamics where it stands, for its model.
extern "C" void car_start_dynamics(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t model = int32_t(uint32_t(MEM_W(model_record, car)) - globals::car_model_records.address) >> record_shift;
    frame.call(car_setup_dynamics, ADD32(car, dynamics), ADD32(car, placement), model);
}

// car_forget_previous_place(car): after it was put somewhere else, so that nothing
// connects it with the place it was at.
extern "C" void car_forget_previous_place(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(driving_line, car) = 0;
    frame.call(matrix_copy, ADD32(car, old_placement), ADD32(car, placement));
    for (int i = 0; i < wheels; ++i) frame.call(car_reset_tire_marks, wheel(car, i));
}

// car_return_to_grid(car): back to its grid slot.
extern "C" void car_return_to_grid(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(grid_slot_place, ADD32(car, placement), int32_t(MEM_W(grid_slot, car)));
    frame.call(car_forget_previous_place, car);
    frame.call(ground_probe_reset_car, ADD32(car, ground_probe));
    frame.call(car_start_dynamics, car);
}

// grid_slot_place(out matrix, grid slot): the place of a car in it. A slot is
// the line at its front, from right to left; the car's middle is 2 m behind.
extern "C" void grid_slot_place(uint8_t* rdram, recomp_context* ctx) {
    constexpr float behind_line = 2.0f;
    const gpr out = ctx->r4;
    const int32_t slot = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const gpr right_end = ADD32(item(MEM_W(data, globals::track), slot, grid_slot_bytes), grid), left_end = ADD32(right_end, 12);
    const gpr forward = out, left = ADD32(out, row), up = ADD32(out, row * 2), position = ADD32(out, row * 3);
    frame.call(vec3_set, up, 0.0f, 0.0f, 1.0f);
    frame.call(vec3_subtract, left, left_end, right_end);
    frame.call(vec3_cross, forward, left, up);
    frame.call(vec3_normalize_in_place, forward);
    frame.call(vec3_cross, left, up, forward);
    frame.call(vec3_normalize_in_place, left);
    frame.call(vec3_midpoint, position, right_end, left_end);
    frame.call(vec3_add_scaled_in_place, position, forward, -behind_line);
}

// car_turn_around_axis(car, float32 degrees, axis): turns a car where it stands,
// around an axis in the world.
extern "C" void car_turn_around_axis(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, axis = ctx->r6;
    const float degrees = std::bit_cast<float>(uint32_t(ctx->r5));
    const Frame frame(rdram, ctx, 0x68);
    const gpr rotation = frame.local(0x28), matrix = ADD32(car, placement);
    frame.call(sdk_guRotateF, rotation, degrees, load_float(rdram, axis), load_float(rdram, axis, 4), load_float(rdram, axis, 8));
    frame.call(rotation_multiply, matrix, matrix, rotation);
}

// car_turn_around_up(car, float32 degrees): turns it around its up axis. Nothing
// calls this function or the next two.
extern "C" void car_turn_around_up(uint8_t* rdram, recomp_context* ctx) {
    turn_around(rdram, ctx, 2);
}

// car_turn_around_left(car, float32 degrees): around its left axis.
extern "C" void car_turn_around_left(uint8_t* rdram, recomp_context* ctx) {
    turn_around(rdram, ctx, 1);
}

// car_turn_around_forward(car, float32 degrees): around its forward axis.
extern "C" void car_turn_around_forward(uint8_t* rdram, recomp_context* ctx) {
    turn_around(rdram, ctx, 0);
}
