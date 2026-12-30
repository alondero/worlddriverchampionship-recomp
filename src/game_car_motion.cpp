#include "car_dynamics.h"
#include "game_car.h"
#include "game_track.h"
#include "guest_memory.h"
#include "race_timebase.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <initializer_list>

// What a car record keeps about its motion for drawing, sound and the
// computer drivers: per-sample displacement and speed, wheel poses, and the
// lights and brake glow. Units are metres, seconds and radians, float32. Game
// thread, once per simulation sample unless a comment says otherwise.
extern "C" {
void race_reset_lap_state(uint8_t*, recomp_context*); // car: back to before the start line
void ground_probe_reset_car(uint8_t*, recomp_context*); // ground probe: forget its ground
void ground_probe_follow(uint8_t*, recomp_context*); // track sections, ground probe, from, to
void driving_line_nearest_place(uint8_t*, recomp_context*); // ground probe, out line, along, segment, nearest point
void vec3_add_scaled_in_place(uint8_t*, recomp_context*); // a += b * factor
void vec3_blend(uint8_t*, recomp_context*); // out, a, b, factor: from b at 0 to a at 1
void matrix_copy(uint8_t*, recomp_context*); // out, matrix: copy
void wheel_forget_tire_marks(uint8_t*, recomp_context*); // wheel: reset
void car_return_to_grid(uint8_t*, recomp_context*); // car: back to its grid slot
void affine_multiply_in_place(uint8_t*, recomp_context*);
void rotation_from_angles(uint8_t*, recomp_context*);
void car_update_ground_probe(uint8_t*, recomp_context*);
void car_request_palette(uint8_t*, recomp_context*);
void car_reset_tire_marks(uint8_t*, recomp_context*);
void wdc_length3(uint8_t*, recomp_context*);   // vector: f0
}

namespace {
using namespace wdc::dynamics;
using wdc::guest::Frame;
using layout::Car, layout::CarFile, layout::GroundProbe, layout::Wheel;

constexpr gpr sample_seconds = address(wdc::timebase::sample_seconds);
constexpr float turn = 6.28318548f, half_turn = 3.14159274f;

constexpr int body = Car::forward; // the whole matrix

// Changes one of the lights, repainting the car only when it did change.
void set_light(uint8_t* rdram, recomp_context* ctx, int light) {
    const gpr car = ctx->r4;
    const int32_t on = ctx->r5;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    if (on == int32_t(MEM_W(light, car))) return;
    MEM_W(light, car) = on;
    frame.call(car_request_palette, car);
}
}

// car_update_ground_probe(probe, from, to): follows the ground under a moving point.
extern "C" void car_update_ground_probe(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, GroundProbe::bytes, 4);
    wdc_require_guest_range(ctx->r5, Vec3::bytes, 4);
    wdc_require_guest_range(ctx->r6, Vec3::bytes, 4);
    const gpr which = ctx->r4, from = ctx->r5, to = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(ground_probe_follow, ADD32(globals::track(rdram), wdc::track::ground), which, from, to);
}

// car_request_palette(car): asks for its palettes to be rebuilt.
extern "C" void car_request_palette(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    MEM_W(Car::paint_version, ctx->r4) = MEM_W(Car::paint_version, ctx->r4) + 1;
}

// affine_multiply_in_place(matrix, parent): matrix = matrix * parent, both affine.
extern "C" void affine_multiply_in_place(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    wdc_require_guest_range(ctx->r5, Matrix::bytes, 4);
    const Reals out(rdram, ctx->r4), parent(rdram, ctx->r5);
    for (int row = 0; row < Matrix::bytes; row += Matrix::row_bytes) {
        const float x = out[row + Vec3::x], y = out[row + Vec3::y], z = out[row + Vec3::z];
        float rotated[3];
        for (int i = 0; i < 3; ++i)
            rotated[i] = parent[Matrix::up + i * 4] * z + (x * parent[Matrix::forward + i * 4] + y * parent[Matrix::left + i * 4]);
        for (int i = 0; i < 3; ++i)
            out[row + i * 4] = row == Matrix::position ? parent[Matrix::position + i * 4] + rotated[i] : rotated[i];
    }
}

// rotation_from_angles(out, x, y, z): the matrix that turns by angles about the
// three axes.
extern "C" void rotation_from_angles(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    const Reals out(rdram, ctx->r4);
    const auto argument = [](gpr bits) { return std::bit_cast<float>(uint32_t(bits)); };
    const float x = argument(ctx->r5), y = argument(ctx->r6), z = argument(ctx->r7);
    const Frame frame(rdram, ctx, 0x58);
    const float cos_x = frame.call_float(table_cosine, x), sin_x = frame.call_float(table_sine, x);
    const float cos_y = frame.call_float(table_cosine, y), sin_y = frame.call_float(table_sine, y);
    const float sin_z = frame.call_float(table_sine, z), cos_z = frame.call_float(table_cosine, z);
    const float rows[4][4] = {
        {cos_y * cos_z, cos_y * sin_z, -sin_y, 0.0f},
        {sin_x * cos_z * sin_y - cos_x * sin_z, sin_x * sin_z * sin_y + cos_x * cos_z, sin_x * cos_y, 0.0f},
        {cos_x * cos_z * sin_y + sin_x * sin_z, cos_x * sin_z * sin_y - sin_x * cos_z, cos_x * cos_y, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    };
    for (int row = 0; row < 4; ++row)
        for (int column = 0; column < 4; ++column) out[row * Matrix::row_bytes + column * 4] = rows[row][column];
}

// car_reset_tire_marks(wheel): lifts it off any mark it was leaving.
extern "C" void car_reset_tire_marks(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Wheel::bytes, 4);
    for (int field : {Wheel::slide_strength, Wheel::mark_strength, Wheel::lengthen_left}) MEM_W(field, ctx->r4) = 0;
}

// car_reset(car): a car ready to race. When a race loads or restarts.
extern "C" void car_reset(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(car_return_to_grid, car);
    frame.call(race_reset_lap_state, car);
    for (int field : {Car::paint_version, Car::painted, Car::braking, Car::brake_light_timer, Car::brake_glow, Car::reversing, Car::computer_drives}) MEM_W(field, car) = 0;
    store_float(rdram, car, Car::wheel_turn, 0.0f);
    store_float(rdram, car, Car::front_steer, 0.0f);
    store_float(rdram, car, Car::drawn_wheel_radius, 0.3f);
    for (int wheel = 0; wheel < wheels; ++wheel) frame.call(wheel_forget_tire_marks, ADD32(car, Car::wheels + wheel * Wheel::bytes));
    MEM_W(Car::menu_model, car) = -1;
    MEM_W(Car::unknown_10, car) = 0;
    MEM_W(Car::opacity, car) = 0xFF;
    MEM_W(Car::next_spread, car) = 0;
    MEM_W(Car::smoke, car) = 0;
    store_float(rdram, car, Car::top_speed, 0.0f);
}

// car_set_grid_slot(car, slot): chooses its place on the grid. Before the reset.
extern "C" void car_set_grid_slot(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    MEM_W(Car::grid_slot, ctx->r4) = ctx->r5;
}

// car_set_brake_lights(car, on), car_set_reversing_lights(car, on): brake and reversing lights.
extern "C" void car_set_brake_lights(uint8_t* rdram, recomp_context* ctx) { set_light(rdram, ctx, Car::braking); }
extern "C" void car_set_reversing_lights(uint8_t* rdram, recomp_context* ctx) { set_light(rdram, ctx, Car::reversing); }

// car_set_brake_glow(car): a glow that braking builds up by half the speed in
// m/s and that fades by 2, per sample. It asks for new palettes every 8 levels,
// though no reader of the level has been found.
extern "C" void car_set_brake_glow(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t before = MEM_W(Car::brake_glow, car);
    int32_t glow = before >= 2 ? before - 2 : 0;
    if (MEM_W(Car::braking, car) != 0) {
        const int32_t gain = TRUNC_W_S(load_float(rdram, car, Car::car_velocity)) >> 1;
        glow += gain < 0 ? -gain : gain;
        if (glow >= 0x100) glow = 0xFF;
    }
    MEM_W(Car::brake_glow, car) = glow;
    if (before >> 3 != glow >> 3) frame.call(car_request_palette, car);
}

// car_place_unsimulated_on_ground(car): sets a car that is not simulated down on the ground,
// leaning most of the way to its slope. Off the track its wheels leave no marks.
extern "C" void car_place_unsimulated_on_ground(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr record = ctx->r4;
    const Reals car(rdram, record);
    const Frame frame(rdram, ctx, 0x38);
    if (MEM_W(Car::ground, record) == 0) {
        for (int wheel = 0; wheel < wheels; ++wheel) frame.call(car_reset_tire_marks, car.at(Car::wheels + wheel * Wheel::bytes));
        return;
    }
    const gpr forward = car.at(Car::forward), left = car.at(Car::left), up = car.at(Car::up);
    frame.call(copy, car.at(Car::position), car.at(Car::ground_point));
    frame.call(vec3_blend, up, up, car.at(Car::ground_normal), 0.81f);
    frame.call(normalize, up);
    frame.call(cross, left, up, forward);
    frame.call(normalize, left);
    frame.call(cross, forward, left, up);
    frame.call(normalize, forward);
    if (globals::cars_simulated(rdram) == 0) car[Car::position + Vec3::z] -= car[Car::height];
}

// car_measure_displacement_and_speed(car): how far it moved and how fast that is.
extern "C" void car_measure_displacement_and_speed(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const Reals car(rdram, ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    frame.call(subtract, car.at(Car::moved), car.at(Car::position), car.at(Car::old_position));
    frame.call(to_car, car.at(Car::moved_in_car), car.at(Car::moved), car.at(body));
    car[Car::wheel_turned] = car[Car::moved_in_car] / car[Car::drawn_wheel_radius];
    const float per_second = 1.0f / load_float(rdram, sample_seconds);
    frame.call(scale, car.at(Car::world_velocity), car.at(Car::moved), per_second);
    frame.call(scale, car.at(Car::car_velocity), car.at(Car::moved_in_car), per_second);
    car[Car::wheel_rate] = car[Car::wheel_turned] * per_second;
    car[Car::speed] = frame.call_float(wdc_length3, car.at(Car::world_velocity));
    const float reached = car[Car::speed];
    car[Car::moved_length] = frame.call_float(wdc_length3, car.at(Car::moved));
    if (car[Car::top_speed] < reached) car[Car::top_speed] = reached;
}

// car_spin_unsimulated_wheels(car): rolls the wheels of a car that is not simulated.
extern "C" void car_spin_unsimulated_wheels(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const Reals car(rdram, ctx->r4);
    car[Car::wheel_turn] += car[Car::wheel_turned];
    while (turn < car[Car::wheel_turn]) car[Car::wheel_turn] -= turn;
    while (car[Car::wheel_turn] < 0.0f) car[Car::wheel_turn] += turn;
}

// car_pose_unsimulated_wheels(car): poses those wheels. Right-hand wheels are the
// left-hand model turned round, and only the front ones steer.
extern "C" void car_pose_unsimulated_wheels(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const Reals car(rdram, ctx->r4);
    const Frame frame(rdram, ctx, 0x48);
    for (int wheel = 0; wheel < wheels; ++wheel) {
        const gpr matrix = car.at(Car::wheels + wheel * Wheel::bytes);
        const bool right = wheel & 1, rear = wheel & 2;
        const float roll = right ? half_turn : 0.0f;
        const float pitch = right ? car[Car::wheel_turn] + half_turn : float(car[Car::wheel_turn]);
        frame.call(rotation_from_angles, matrix, roll, pitch, rear ? 0.0f : float(car[Car::front_steer]));
        const gpr model = MEM_W(Car::model, car.at(0));
        wdc_require_guest_range(model, CarFile::wheel_hubs + wheels * Vec3::bytes, 4);
        frame.call(add_to, ADD32(matrix, Wheel::position), ADD32(model, CarFile::wheel_hubs + wheel * Vec3::bytes));
        frame.call(affine_multiply_in_place, matrix, car.at(body));
    }
}

// car_store_pose_before_sample(car): remembers its pose before a sample moves it.
extern "C" void car_store_pose_before_sample(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(matrix_copy, ADD32(car, Car::old_body), ADD32(car, body));
}

// car_find_unsimulated_ground(car): finds the ground under one that is not simulated.
extern "C" void car_find_unsimulated_ground(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(car_update_ground_probe, ADD32(car, Car::ground), ADD32(car, Car::old_position), ADD32(car, Car::position));
    MEM_W(Car::searches_all_ground, car) = 0;
}

// car_move_along(car, direction, metres): moves it.
extern "C" void car_move_along(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    wdc_require_guest_range(ctx->r5, Vec3::bytes, 4);
    const gpr car = ctx->r4, direction = ctx->r5, metres = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(vec3_add_scaled_in_place, ADD32(car, Car::position), direction, metres);
}

// car_find_driving_line_place(car): finds its place on the driving line.
extern "C" void car_find_driving_line_place(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(driving_line_nearest_place, ADD32(car, Car::ground), ADD32(car, Car::road_piece), ADD32(car, Car::along_segment),
        ADD32(car, Car::road_segment), ADD32(car, Car::road_point));
}
