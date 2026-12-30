#include "car_dynamics.h"
#include "game_car.h"
#include "guest_memory.h"
#include "race_timebase.h"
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

constexpr gpr track = address(0x800821B0);        // track data pointer first
constexpr gpr simulated = address(0x8007DF40);    // s32: 0 when cars are only placed on the ground
constexpr gpr sample_seconds = address(wdc::timebase::sample_seconds);
constexpr int track_sections = 0x20;
constexpr float turn = 6.28318548f, half_turn = 3.14159274f;

// Car record fields. The body matrix has rows forward, left, up and position.
constexpr int body = 0x14, body_forward = 0x14, body_left = 0x24, body_up = 0x34, body_position = 0x44;
constexpr int old_body = 0x54, old_position = 0x84;
constexpr int wheel_records = 0x94, wheel_bytes = 0x84;
constexpr int height = 0x2DC;                     // of the ground above the body's origin
constexpr int grid_slot = 0x2E0;                  // s32
constexpr int braking = 0x2E8, reversing = 0x2F0; // s32, 0 or 1: what its lights show
constexpr int brake_glow = 0x2EC;                 // s32, 0..255
constexpr int probe = 0x2F4, probe_bytes = 0x84;  // ground under the car
constexpr int probe_searches_all = 0x304;         // s32: not 0 searches the whole track at once
constexpr int below_normal = 0x360, below_point = 0x36C;
constexpr int wheel_turn = 0x378, front_steer = 0x37C, drawn_wheel_radius = 0x380;
constexpr int moved_length = 0x384;
constexpr int moved = 0x388, moved_in_car = 0x394, wheel_turned = 0x3A0; // this sample, world and car axes
constexpr int speed = 0x3A4, world_velocity = 0x3A8, car_velocity = 0x3B4, wheel_rate = 0x3C0;
constexpr int driving_line = 0x3C4, line_segment = 0x3C8, along_segment = 0x3CC, nearest = 0x3D0;
constexpr int top_speed = 0x3DC;
constexpr int painted = 0x5E0, paint_version = 0xB6C; // s32, repainted when they differ
constexpr int computer_drives = 0xAC8;            // s32

// Wheel record fields after its own 4x4 matrix.
constexpr int wheel_position = 0x30;
constexpr int slide_strength = 0x70, mark_strength = 0x74, mark_samples = 0x78; // s32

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
    wdc_require_guest_range(ctx->r4, probe_bytes, 4);
    wdc_require_guest_range(ctx->r5, 12, 4);
    wdc_require_guest_range(ctx->r6, 12, 4);
    const gpr which = ctx->r4, from = ctx->r5, to = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(ground_probe_follow, ADD32(MEM_W(0, track), track_sections), which, from, to);
}

// car_request_palette(car): asks for its palettes to be rebuilt.
extern "C" void car_request_palette(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    MEM_W(paint_version, ctx->r4) = MEM_W(paint_version, ctx->r4) + 1;
}

// affine_multiply_in_place(matrix, parent): matrix = matrix * parent, both affine.
extern "C" void affine_multiply_in_place(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 0x40, 4);
    wdc_require_guest_range(ctx->r5, 0x40, 4);
    const Reals out(rdram, ctx->r4), parent(rdram, ctx->r5);
    for (int row = 0; row < 0x40; row += 0x10) {
        const float x = out[row], y = out[row + 4], z = out[row + 8];
        float rotated[3];
        for (int i = 0; i < 3; ++i)
            rotated[i] = parent[0x20 + i * 4] * z + (x * parent[i * 4] + y * parent[0x10 + i * 4]);
        for (int i = 0; i < 3; ++i)
            out[row + i * 4] = row == 0x30 ? parent[0x30 + i * 4] + rotated[i] : rotated[i];
    }
}

// rotation_from_angles(out, x, y, z): the matrix that turns by angles about the
// three axes.
extern "C" void rotation_from_angles(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 0x40, 4);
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
        for (int column = 0; column < 4; ++column) out[row * 16 + column * 4] = rows[row][column];
}

// car_reset_tire_marks(wheel): lifts it off any mark it was leaving.
extern "C" void car_reset_tire_marks(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wheel_bytes, 4);
    for (int field : {slide_strength, mark_strength, mark_samples}) MEM_W(field, ctx->r4) = 0;
}

// car_reset(car): a car ready to race. When a race loads or restarts.
extern "C" void car_reset(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(car_return_to_grid, car);
    frame.call(race_reset_lap_state, car);
    for (int field : {paint_version, painted, braking, 0x2E4, brake_glow, reversing, computer_drives}) MEM_W(field, car) = 0;
    store_float(rdram, car, wheel_turn, 0.0f);
    store_float(rdram, car, front_steer, 0.0f);
    store_float(rdram, car, drawn_wheel_radius, 0.3f);
    for (int wheel = 0; wheel < wheels; ++wheel) frame.call(wheel_forget_tire_marks, ADD32(car, wheel_records + wheel * wheel_bytes));
    MEM_W(0x0C, car) = -1;
    MEM_W(0x10, car) = 0;
    MEM_W(0xB70, car) = 0xFF;
    MEM_W(0xB74, car) = 0;
    MEM_W(0xB78, car) = 0;
    store_float(rdram, car, top_speed, 0.0f);
}

// car_set_grid_slot(car, slot): chooses its place on the grid. Before the reset.
extern "C" void car_set_grid_slot(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    MEM_W(grid_slot, ctx->r4) = ctx->r5;
}

// car_set_brake_lights(car, on), car_set_reversing_lights(car, on): brake and reversing lights.
extern "C" void car_set_brake_lights(uint8_t* rdram, recomp_context* ctx) { set_light(rdram, ctx, braking); }
extern "C" void car_set_reversing_lights(uint8_t* rdram, recomp_context* ctx) { set_light(rdram, ctx, reversing); }

// car_set_brake_glow(car): a glow that braking builds up by half the speed in
// m/s and that fades by 2, per sample. It asks for new palettes every 8 levels,
// though no reader of the level has been found.
extern "C" void car_set_brake_glow(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t before = MEM_W(brake_glow, car);
    int32_t glow = before >= 2 ? before - 2 : 0;
    if (MEM_W(braking, car) != 0) {
        const int32_t gain = TRUNC_W_S(load_float(rdram, car, car_velocity)) >> 1;
        glow += gain < 0 ? -gain : gain;
        if (glow >= 0x100) glow = 0xFF;
    }
    MEM_W(brake_glow, car) = glow;
    if (before >> 3 != glow >> 3) frame.call(car_request_palette, car);
}

// car_place_unsimulated_on_ground(car): sets a car that is not simulated down on the ground,
// leaning most of the way to its slope. Off the track its wheels leave no marks.
extern "C" void car_place_unsimulated_on_ground(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr record = ctx->r4;
    const Reals car(rdram, record);
    const Frame frame(rdram, ctx, 0x38);
    if (MEM_W(probe, record) == 0) {
        for (int wheel = 0; wheel < wheels; ++wheel) frame.call(car_reset_tire_marks, car.at(wheel_records + wheel * wheel_bytes));
        return;
    }
    const gpr forward = car.at(body_forward), left = car.at(body_left), up = car.at(body_up);
    frame.call(copy, car.at(body_position), car.at(below_point));
    frame.call(vec3_blend, up, up, car.at(below_normal), 0.81f);
    frame.call(normalize, up);
    frame.call(cross, left, up, forward);
    frame.call(normalize, left);
    frame.call(cross, forward, left, up);
    frame.call(normalize, forward);
    if (MEM_W(0, simulated) == 0) car[body_position + 8] -= car[height];
}

// car_measure_displacement_and_speed(car): how far it moved and how fast that is.
extern "C" void car_measure_displacement_and_speed(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const Reals car(rdram, ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    frame.call(subtract, car.at(moved), car.at(body_position), car.at(old_position));
    frame.call(to_car, car.at(moved_in_car), car.at(moved), car.at(body));
    car[wheel_turned] = car[moved_in_car] / car[drawn_wheel_radius];
    const float per_second = 1.0f / load_float(rdram, sample_seconds);
    frame.call(scale, car.at(world_velocity), car.at(moved), per_second);
    frame.call(scale, car.at(car_velocity), car.at(moved_in_car), per_second);
    car[wheel_rate] = car[wheel_turned] * per_second;
    car[speed] = frame.call_float(wdc_length3, car.at(world_velocity));
    const float reached = car[speed];
    car[moved_length] = frame.call_float(wdc_length3, car.at(moved));
    if (car[top_speed] < reached) car[top_speed] = reached;
}

// car_spin_unsimulated_wheels(car): rolls the wheels of a car that is not simulated.
extern "C" void car_spin_unsimulated_wheels(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const Reals car(rdram, ctx->r4);
    car[wheel_turn] += car[wheel_turned];
    while (turn < car[wheel_turn]) car[wheel_turn] -= turn;
    while (car[wheel_turn] < 0.0f) car[wheel_turn] += turn;
}

// car_pose_unsimulated_wheels(car): poses those wheels. Right-hand wheels are the
// left-hand model turned round, and only the front ones steer.
extern "C" void car_pose_unsimulated_wheels(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const Reals car(rdram, ctx->r4);
    const Frame frame(rdram, ctx, 0x48);
    for (int wheel = 0; wheel < wheels; ++wheel) {
        const gpr matrix = car.at(wheel_records + wheel * wheel_bytes);
        const bool right = wheel & 1, rear = wheel & 2;
        const float roll = right ? half_turn : 0.0f;
        const float pitch = right ? car[wheel_turn] + half_turn : float(car[wheel_turn]);
        frame.call(rotation_from_angles, matrix, roll, pitch, rear ? 0.0f : float(car[front_steer]));
        // The car starts with a pointer to its model, whose hubs are at +0x14.
        const gpr model = MEM_W(0, car.at(0));
        wdc_require_guest_range(model, 0x14 + wheels * 12, 4);
        frame.call(add_to, ADD32(matrix, wheel_position), ADD32(model, 0x14 + wheel * 12));
        frame.call(affine_multiply_in_place, matrix, car.at(body));
    }
}

// car_store_pose_before_sample(car): remembers its pose before a sample moves it.
extern "C" void car_store_pose_before_sample(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(matrix_copy, ADD32(car, old_body), ADD32(car, body));
}

// car_find_unsimulated_ground(car): finds the ground under one that is not simulated.
extern "C" void car_find_unsimulated_ground(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(car_update_ground_probe, ADD32(car, probe), ADD32(car, old_position), ADD32(car, body_position));
    MEM_W(probe_searches_all, car) = 0;
}

// car_move_along(car, direction, metres): moves it.
extern "C" void car_move_along(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    wdc_require_guest_range(ctx->r5, 12, 4);
    const gpr car = ctx->r4, direction = ctx->r5, metres = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(vec3_add_scaled_in_place, ADD32(car, body_position), direction, metres);
}

// car_find_driving_line_place(car): finds its place on the driving line.
extern "C" void car_find_driving_line_place(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, wdc::car::car_bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(driving_line_nearest_place, ADD32(car, probe), ADD32(car, driving_line), ADD32(car, along_segment),
        ADD32(car, line_segment), ADD32(car, nearest));
}
