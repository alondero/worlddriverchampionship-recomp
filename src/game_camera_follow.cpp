#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void func_80012F2C(uint8_t*, recomp_context*); // vector, angle bits, axis: rotate in place
void func_80013544(uint8_t*, recomp_context*); // out, vector, matrix: transform point
void func_80014D60(uint8_t*, recomp_context*); // wall start, wall end, eye, target, out depth: 1 on a hit
void func_80019F94(uint8_t*, recomp_context*); // out, vector: negate
void func_8001A008(uint8_t*, recomp_context*); // out, vector, vector: sum
void func_8001A04C(uint8_t*, recomp_context*); // out, base, vector, scale bits
void func_8001A0C8(uint8_t*, recomp_context*); // out, vector, vector: difference
void func_8001A174(uint8_t*, recomp_context*); // out, vector, vector: cross product
void func_8001A1C4(uint8_t*, recomp_context*); // out, to, from, weight bits: blend
void func_8001A2AC(uint8_t*, recomp_context*); // vector: normalize
void func_8001A320(uint8_t*, recomp_context*); // out, vector: copy x and y
void func_8001A3E8(uint8_t*, recomp_context*); // out, vector, vector: x and y difference
void func_8001A440(uint8_t*, recomp_context*); // vector, scale bits: scale x and y
void func_8001A4C4(uint8_t*, recomp_context*); // out, to, from, weight bits: blend x and y
void func_8001A520(uint8_t*, recomp_context*); // vector: normalize x and y
// Session bird's-eye view: nonzero when it replaces the authored distance and
// height (float32 bits, world units). src/game_cheat_camera.cpp.
int wdc_camera_top_down(uint8_t*, uint64_t, uint32_t*, uint32_t*);
// float32 bits: 0.25 per 30 Hz update, less at 60 Hz. src/game_framerate.cpp.
uint32_t wdc_camera_blend_weight(void);
}

// USA func_80012354(camera, snap, car): moves a chase camera behind its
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

extern "C" void func_80012354(uint8_t* rdram, recomp_context* ctx) {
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
        frame.call(func_8001A04C, field(position), target_position(), target(), -distance());
        store_float(rdram, camera, position + 8, load_float(rdram, camera, position + 8) + height());
        return;
    }

    // The direction the target faces and the one the camera looks along, flat.
    const gpr facing = frame.local(0x94), offset = frame.local(0x88);
    frame.call(func_8001A320, facing, flat_zero(rdram, target()) ? field(direction) : target());
    store_float(rdram, facing, 8, 0.0f);
    frame.call(func_8001A520, facing);
    frame.call(func_8001A3E8, offset, target_position(), field(eye));
    if (flat_zero(rdram, offset)) frame.call(func_8001A320, offset, field(direction));
    store_float(rdram, offset, 8, 0.0f);
    frame.call(func_8001A520, offset);
    if (snap) {
        frame.call(func_8001A320, facing, offset);
    } else if (MEM_W(align_once, camera) != 0) {
        frame.call(func_8001A320, offset, facing);
        MEM_W(align_once, camera) = 0;
    } else {
        frame.call(func_8001A4C4, offset, facing, offset, wdc_camera_blend_weight());
        frame.call(func_8001A520, offset);
    }

    // Step back from the target, lower as it pitches up.
    const auto pitch_drop = [&](float sign) {
        const float pitch = load_float(rdram, target(), 8);
        return (0.0f <= pitch ? sign : -sign) * pitch * pitch * distance();
    };
    frame.call(func_8001A440, offset, -distance());
    store_float(rdram, offset, 8, height() - load_float(rdram, camera, look_height));
    store_float(rdram, offset, 8, load_float(rdram, offset, 8) - pitch_drop(2.0f));

    frame.call(func_80019F94, field(direction), offset);
    frame.call(func_8001A2AC, field(direction));
    frame.call(func_8001A174, field(direction_right), world_up, field(direction));
    frame.call(func_8001A2AC, field(direction_right));
    frame.call(func_8001A174, field(direction_up), field(direction), field(direction_right));
    frame.call(func_8001A008, field(eye), target_position(), offset);
    store_float(rdram, camera, eye_z, load_float(rdram, camera, eye_z) + load_float(rdram, camera, look_height));

    // Tilt the view around the axis across it.
    const gpr side = frame.local(0x7C), axis = frame.local(0x70);
    store_float(rdram, offset, 8, pitch_drop(-2.0f));
    frame.call(func_8001A174, side, world_up, offset);
    frame.call(func_8001A174, axis, offset, side);
    frame.call(func_8001A2AC, axis);
    frame.call(func_80012F2C, offset, int32_t(MEM_W(tilt, camera)), axis);
    const float rise = height() - load_float(rdram, camera, look_height);
    store_float(rdram, offset, 8, load_float(rdram, offset, 8) + rise);

    frame.call(func_80019F94, camera, offset);
    frame.call(func_8001A2AC, camera);
    frame.call(func_8001A174, field(right), world_up, camera);
    frame.call(func_8001A2AC, field(right));
    frame.call(func_8001A174, field(up), camera, field(right));

    if (MEM_W(0, wall_test_enabled) != 0 && car != 0) {
        const gpr viewpoint = frame.local(0x48), depth = frame.local(0x44), start = target_position();
        frame.call(func_8001A008, viewpoint, start, offset);
        bool hit = false;
        for (int32_t i = MEM_W(0xF18, car); i != int32_t(MEM_W(0xF1C, car));) {
            const gpr wall = ADD32(car, 0xF20 + i * wall_bytes);
            if (frame.call(func_80014D60, wall, ADD32(wall, 0xC), viewpoint, start, depth) == 1) hit = true;
            if (++i >= wall_ring) i -= wall_ring;
        }
        if (hit) {
            const float weight = load_float(rdram, depth) * wall_weight(rdram, load_float(rdram, car, 0x3A4));
            frame.call(func_8001A1C4, viewpoint, start, viewpoint, weight);
            frame.call(func_8001A0C8, offset, viewpoint, start);
        }
    }

    frame.call(func_8001A008, field(position), target_position(), offset);
    store_float(rdram, camera, position + 8,
        load_float(rdram, camera, position + 8) + load_float(rdram, camera, look_height));
    const gpr shift = frame.local(0x64);
    if (top_down) {
        // The bird's-eye view replaces the first authored offset.
        MEM_W(0, shift) = 0;
        MEM_W(4, shift) = 0;
        store_float(rdram, shift, 8, 4.0f);
    }
    frame.call(func_8001A008, shift, top_down ? shift : field(view_offset), field(view_offset_2));
    frame.call(func_80013544, field(position), shift, camera);
}
