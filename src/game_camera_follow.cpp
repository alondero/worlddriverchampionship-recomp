#include "car_dynamics.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

extern "C" {
void vec3_rotate_around_axis(uint8_t*, recomp_context*); // vector, angle bits, axis: rotate in place
void matrix_transform_point(uint8_t*, recomp_context*); // out, vector, matrix: transform point
void segments_crossing_point(uint8_t*, recomp_context*); // wall start, wall end, eye, target, out depth: 1 on a hit
void vec3_negate(uint8_t*, recomp_context*); // out, vector: negate
void vec3_add(uint8_t*, recomp_context*); // out, vector, vector: sum
void vec3_add_scaled(uint8_t*, recomp_context*); // out, base, vector, scale bits
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void vec3_cross(uint8_t*, recomp_context*); // out, vector, vector: cross product
void vec3_blend(uint8_t*, recomp_context*); // out, to, from, weight bits: blend
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void vec2_copy(uint8_t*, recomp_context*); // out, vector: copy x and y
void vec2_subtract(uint8_t*, recomp_context*); // out, vector, vector: x and y difference
void vec2_scale_in_place(uint8_t*, recomp_context*); // vector, scale bits: scale x and y
void vec2_blend(uint8_t*, recomp_context*); // out, to, from, weight bits: blend x and y
void vec2_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize x and y
// Session bird's-eye view: nonzero when it replaces the authored distance and
// height (float32 bits, world units). src/game_cheat_camera.cpp.
int wdc_camera_top_down(uint8_t*, uint64_t, uint32_t*, uint32_t*);
}

// chase_camera_update(camera, snap, car): moves a chase camera behind its
// target, clears track walls and publishes the camera matrix. `snap` skips the
// smoothing; `car` may be null and otherwise owns a ring of nearby walls.
// Game thread; every pointer is live scene data.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

using layout::Car, layout::ChaseCamera, layout::Matrix, layout::Vec3;

// The ring of nearby walls, in the car's physics. A wall is a float32[3] for each
// end and more, see src/game_wall_window.cpp.
constexpr int walls = Car::physics + wdc::dynamics::contacts, wall_bytes = wdc::dynamics::contact_bytes;
constexpr int first_wall = Car::physics + wdc::dynamics::contact_first, end_wall = Car::physics + wdc::dynamics::contact_end;
constexpr int wall_ring = wdc::dynamics::contact_capacity, wall_end = Vec3::bytes;

bool flat_zero(const uint8_t* rdram, gpr vector) {
    return load_float(rdram, vector, Vec3::x) == 0.0f && load_float(rdram, vector, Vec3::y) == 0.0f;
}
// How much of a wall hit moves the camera: all of it when slow, none from 20.
float wall_weight(const uint8_t* rdram, float speed) {
    if (speed < 10.5f) return globals::camera_slow_wall_weight(rdram);
    if (speed < 20.0f) return (20.0f - speed) * globals::camera_wall_weight_per_speed(rdram);
    return 0.0f;
}
}

extern "C" void chase_camera_update(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = ctx->r4, car = ctx->r6;
    const bool snap = ctx->r5 != 0;
    wdc_require_guest_range(camera, ChaseCamera::bytes, 4);
    uint32_t distance_bits, height_bits;
    const bool top_down = wdc_camera_top_down(rdram, camera, &distance_bits, &height_bits) != 0;
    const auto distance = [&] { return top_down ? std::bit_cast<float>(distance_bits) : load_float(rdram, camera, ChaseCamera::distance); };
    const auto height = [&] { return top_down ? std::bit_cast<float>(height_bits) : load_float(rdram, camera, ChaseCamera::height); };
    const auto target = [&] { return gpr(MEM_W(ChaseCamera::target, camera)); };
    const auto target_position = [&] { return gpr(ADD32(target(), Matrix::position)); };
    const auto field = [&](int offset) { return gpr(ADD32(camera, offset)); };

    const wdc::guest::Frame frame(rdram, ctx, 0xA0);
    if (flat_zero(rdram, field(ChaseCamera::position)) && load_float(rdram, camera, ChaseCamera::position + Vec3::z) == 0.0f) {
        // First update: start straight behind the target.
        frame.call(vec3_add_scaled, field(ChaseCamera::position), target_position(), target(), -distance());
        store_float(rdram, camera, ChaseCamera::position + Vec3::z, load_float(rdram, camera, ChaseCamera::position + Vec3::z) + height());
        return;
    }

    // The direction the target faces and the one the camera looks along, flat.
    const gpr facing = frame.local(0x94), offset = frame.local(0x88);
    frame.call(vec2_copy, facing, flat_zero(rdram, target()) ? field(ChaseCamera::direction) : target());
    store_float(rdram, facing, Vec3::z, 0.0f);
    frame.call(vec2_normalize_in_place, facing);
    frame.call(vec2_subtract, offset, target_position(), field(ChaseCamera::eye));
    if (flat_zero(rdram, offset)) frame.call(vec2_copy, offset, field(ChaseCamera::direction));
    store_float(rdram, offset, Vec3::z, 0.0f);
    frame.call(vec2_normalize_in_place, offset);
    if (snap) {
        frame.call(vec2_copy, facing, offset);
    } else if (MEM_W(ChaseCamera::align_once, camera) != 0) {
        frame.call(vec2_copy, offset, facing);
        MEM_W(ChaseCamera::align_once, camera) = 0;
    } else {
        frame.call(vec2_blend, offset, facing, offset, 0.25f);
        frame.call(vec2_normalize_in_place, offset);
    }

    // Step back from the target, lower as it pitches up.
    const auto pitch_drop = [&](float sign) {
        const float pitch = load_float(rdram, target(), Matrix::forward + Vec3::z);
        return (0.0f <= pitch ? sign : -sign) * pitch * pitch * distance();
    };
    frame.call(vec2_scale_in_place, offset, -distance());
    store_float(rdram, offset, Vec3::z, height() - load_float(rdram, camera, ChaseCamera::look_height));
    store_float(rdram, offset, Vec3::z, load_float(rdram, offset, Vec3::z) - pitch_drop(2.0f));

    frame.call(vec3_negate, field(ChaseCamera::direction), offset);
    frame.call(vec3_normalize_in_place, field(ChaseCamera::direction));
    frame.call(vec3_cross, field(ChaseCamera::direction_left), globals::world_up, field(ChaseCamera::direction));
    frame.call(vec3_normalize_in_place, field(ChaseCamera::direction_left));
    frame.call(vec3_cross, field(ChaseCamera::direction_up), field(ChaseCamera::direction), field(ChaseCamera::direction_left));
    frame.call(vec3_add, field(ChaseCamera::eye), target_position(), offset);
    store_float(rdram, camera, ChaseCamera::eye + Vec3::z, load_float(rdram, camera, ChaseCamera::eye + Vec3::z) + load_float(rdram, camera, ChaseCamera::look_height));

    // Tilt the view around the axis across it.
    const gpr side = frame.local(0x7C), axis = frame.local(0x70);
    store_float(rdram, offset, Vec3::z, pitch_drop(-2.0f));
    frame.call(vec3_cross, side, globals::world_up, offset);
    frame.call(vec3_cross, axis, offset, side);
    frame.call(vec3_normalize_in_place, axis);
    frame.call(vec3_rotate_around_axis, offset, int32_t(MEM_W(ChaseCamera::turn, camera)), axis);
    const float rise = height() - load_float(rdram, camera, ChaseCamera::look_height);
    store_float(rdram, offset, Vec3::z, load_float(rdram, offset, Vec3::z) + rise);

    frame.call(vec3_negate, camera, offset);
    frame.call(vec3_normalize_in_place, camera);
    frame.call(vec3_cross, field(ChaseCamera::left), globals::world_up, camera);
    frame.call(vec3_normalize_in_place, field(ChaseCamera::left));
    frame.call(vec3_cross, field(ChaseCamera::up), camera, field(ChaseCamera::left));

    if (globals::cars_simulated(rdram) != 0 && car != 0) {
        const gpr viewpoint = frame.local(0x48), depth = frame.local(0x44), start = target_position();
        frame.call(vec3_add, viewpoint, start, offset);
        bool hit = false;
        for (int32_t i = MEM_W(first_wall, car); i != int32_t(MEM_W(end_wall, car));) {
            const gpr wall = ADD32(car, walls + i * wall_bytes);
            if (frame.call(segments_crossing_point, wall, ADD32(wall, wall_end), viewpoint, start, depth) == 1) hit = true;
            if (++i >= wall_ring) i -= wall_ring;
        }
        if (hit) {
            const float weight = load_float(rdram, depth) * wall_weight(rdram, load_float(rdram, car, Car::speed));
            frame.call(vec3_blend, viewpoint, start, viewpoint, weight);
            frame.call(vec3_subtract, offset, viewpoint, start);
        }
    }

    frame.call(vec3_add, field(ChaseCamera::position), target_position(), offset);
    store_float(rdram, camera, ChaseCamera::position + Vec3::z,
        load_float(rdram, camera, ChaseCamera::position + Vec3::z) + load_float(rdram, camera, ChaseCamera::look_height));
    const gpr shift = frame.local(0x64);
    if (top_down) {
        // The bird's-eye view replaces the first authored offset.
        MEM_W(Vec3::x, shift) = 0;
        MEM_W(Vec3::y, shift) = 0;
        store_float(rdram, shift, Vec3::z, 4.0f);
    }
    frame.call(vec3_add, shift, top_down ? shift : field(ChaseCamera::offset), field(ChaseCamera::layout_offset));
    frame.call(matrix_transform_point, field(ChaseCamera::position), shift, camera);
}
