#include "guest_call.h"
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

constexpr gpr world_up = address(0x8007E6E0);       // float32[3]
constexpr gpr wall_test_enabled = address(0x8007DF40);
constexpr gpr slow_wall_weight = address(0x8009A62C);
constexpr gpr wall_weight_per_speed = address(0x8009A630);
constexpr int wall_ring = 50, wall_bytes = 0x30;    // two float32[3] ends each

// Camera fields.
constexpr int right = 0x10, up = 0x20, position = 0x30, target_matrix = 0x80, look_height = 0x88,
    distance_field = 0x94, height_field = 0x9C, view_offset = 0xA0, view_offset_2 = 0xAC,
    direction = 0xB8, direction_right = 0xC8, direction_up = 0xD8, eye = 0xE8, eye_z = 0xF0,
    align_once = 0xF8, tilt = 0x104;

bool flat_zero(const uint8_t* rdram, gpr vector) {
    return load_float(rdram, vector) == 0.0f && load_float(rdram, vector, 4) == 0.0f;
}
// How much of a wall hit moves the camera: all of it when slow, none from 20.
float wall_weight(const uint8_t* rdram, float speed) {
    if (speed < 10.5f) return load_float(rdram, slow_wall_weight);
    if (speed < 20.0f) return (20.0f - speed) * load_float(rdram, wall_weight_per_speed);
    return 0.0f;
}
}

extern "C" void chase_camera_update(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = ctx->r4, car = ctx->r6;
    const bool snap = ctx->r5 != 0;
    wdc_require_guest_range(camera, 0x108, 4);
    uint32_t distance_bits, height_bits;
    const bool top_down = wdc_camera_top_down(rdram, camera, &distance_bits, &height_bits) != 0;
    const auto distance = [&] { return top_down ? std::bit_cast<float>(distance_bits) : load_float(rdram, camera, distance_field); };
    const auto height = [&] { return top_down ? std::bit_cast<float>(height_bits) : load_float(rdram, camera, height_field); };
    const auto target = [&] { return gpr(MEM_W(target_matrix, camera)); };
    const auto target_position = [&] { return gpr(ADD32(target(), position)); };
    const auto field = [&](int offset) { return gpr(ADD32(camera, offset)); };

    const wdc::guest::Frame frame(rdram, ctx, 0xA0);
    if (flat_zero(rdram, field(position)) && load_float(rdram, camera, position + 8) == 0.0f) {
        // First update: start straight behind the target.
        frame.call(vec3_add_scaled, field(position), target_position(), target(), -distance());
        store_float(rdram, camera, position + 8, load_float(rdram, camera, position + 8) + height());
        return;
    }

    // The direction the target faces and the one the camera looks along, flat.
    const gpr facing = frame.local(0x94), offset = frame.local(0x88);
    frame.call(vec2_copy, facing, flat_zero(rdram, target()) ? field(direction) : target());
    store_float(rdram, facing, 8, 0.0f);
    frame.call(vec2_normalize_in_place, facing);
    frame.call(vec2_subtract, offset, target_position(), field(eye));
    if (flat_zero(rdram, offset)) frame.call(vec2_copy, offset, field(direction));
    store_float(rdram, offset, 8, 0.0f);
    frame.call(vec2_normalize_in_place, offset);
    if (snap) {
        frame.call(vec2_copy, facing, offset);
    } else if (MEM_W(align_once, camera) != 0) {
        frame.call(vec2_copy, offset, facing);
        MEM_W(align_once, camera) = 0;
    } else {
        frame.call(vec2_blend, offset, facing, offset, 0.25f);
        frame.call(vec2_normalize_in_place, offset);
    }

    // Step back from the target, lower as it pitches up.
    const auto pitch_drop = [&](float sign) {
        const float pitch = load_float(rdram, target(), 8);
        return (0.0f <= pitch ? sign : -sign) * pitch * pitch * distance();
    };
    frame.call(vec2_scale_in_place, offset, -distance());
    store_float(rdram, offset, 8, height() - load_float(rdram, camera, look_height));
    store_float(rdram, offset, 8, load_float(rdram, offset, 8) - pitch_drop(2.0f));

    frame.call(vec3_negate, field(direction), offset);
    frame.call(vec3_normalize_in_place, field(direction));
    frame.call(vec3_cross, field(direction_right), world_up, field(direction));
    frame.call(vec3_normalize_in_place, field(direction_right));
    frame.call(vec3_cross, field(direction_up), field(direction), field(direction_right));
    frame.call(vec3_add, field(eye), target_position(), offset);
    store_float(rdram, camera, eye_z, load_float(rdram, camera, eye_z) + load_float(rdram, camera, look_height));

    // Tilt the view around the axis across it.
    const gpr side = frame.local(0x7C), axis = frame.local(0x70);
    store_float(rdram, offset, 8, pitch_drop(-2.0f));
    frame.call(vec3_cross, side, world_up, offset);
    frame.call(vec3_cross, axis, offset, side);
    frame.call(vec3_normalize_in_place, axis);
    frame.call(vec3_rotate_around_axis, offset, int32_t(MEM_W(tilt, camera)), axis);
    const float rise = height() - load_float(rdram, camera, look_height);
    store_float(rdram, offset, 8, load_float(rdram, offset, 8) + rise);

    frame.call(vec3_negate, camera, offset);
    frame.call(vec3_normalize_in_place, camera);
    frame.call(vec3_cross, field(right), world_up, camera);
    frame.call(vec3_normalize_in_place, field(right));
    frame.call(vec3_cross, field(up), camera, field(right));

    if (MEM_W(0, wall_test_enabled) != 0 && car != 0) {
        const gpr viewpoint = frame.local(0x48), depth = frame.local(0x44), start = target_position();
        frame.call(vec3_add, viewpoint, start, offset);
        bool hit = false;
        for (int32_t i = MEM_W(0xF18, car); i != int32_t(MEM_W(0xF1C, car));) {
            const gpr wall = ADD32(car, 0xF20 + i * wall_bytes);
            if (frame.call(segments_crossing_point, wall, ADD32(wall, 0xC), viewpoint, start, depth) == 1) hit = true;
            if (++i >= wall_ring) i -= wall_ring;
        }
        if (hit) {
            const float weight = load_float(rdram, depth) * wall_weight(rdram, load_float(rdram, car, 0x3A4));
            frame.call(vec3_blend, viewpoint, start, viewpoint, weight);
            frame.call(vec3_subtract, offset, viewpoint, start);
        }
    }

    frame.call(vec3_add, field(position), target_position(), offset);
    store_float(rdram, camera, position + 8,
        load_float(rdram, camera, position + 8) + load_float(rdram, camera, look_height));
    const gpr shift = frame.local(0x64);
    if (top_down) {
        // The bird's-eye view replaces the first authored offset.
        MEM_W(0, shift) = 0;
        MEM_W(4, shift) = 0;
        store_float(rdram, shift, 8, 4.0f);
    }
    frame.call(vec3_add, shift, top_down ? shift : field(view_offset), field(view_offset_2));
    frame.call(matrix_transform_point, field(position), shift, camera);
}
