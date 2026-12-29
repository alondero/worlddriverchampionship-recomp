#include "game_car.h"
#include "game_scene_room.h"
#include "game_visibility.h"
#include "guest_memory.h"

extern "C" {
void func_8000F8D8(uint8_t*, recomp_context*); // scene, node: append to the draw list
void func_80019F60(uint8_t*, recomp_context*); // vector copy: destination, source
void func_8001A090(uint8_t*, recomp_context*); // dot product, returns float
void func_8001A0C8(uint8_t*, recomp_context*); // vector subtract: out, a, b
void func_8001A22C(uint8_t*, recomp_context*); // squared distance, returns float
void func_8001FBB0(uint8_t*, recomp_context*); // publish a positional sound
void func_800218F0(uint8_t*, recomp_context*); // submit one car
void func_80022660(uint8_t*, recomp_context*); // mesh, position
void func_80023F2C(uint8_t*, recomp_context*);
void func_8002D378(uint8_t*, recomp_context*); // object -> mesh packet
void func_8002D4F4(uint8_t*, recomp_context*); // node type -> draw-list node
}

namespace {
using wdc::guest::address;
using wdc::guest::Frame;
constexpr gpr active_scene = address(0x8007E570);
constexpr gpr camera = address(0x8007ED6C); // view axis at +0, position at +0x30

// Detail bands are 48 world units deep; the last covers everything beyond.
int detail_band(int32_t depth) {
    if (depth < 48) return 0;
    if (depth < 288) return depth / 48;
    return 6;
}

// The most first-pass memory that a joint of an articulated model and those
// below it take, see src/game_scene_points.cpp. The ROM's stack has 64 levels.
uint32_t joint_bytes(const uint8_t* rdram, gpr joint, int levels = 64) {
    using namespace wdc::scene;
    constexpr int children = 0x28, child_count = 0x2C, groups = 0x30, group_count = 0x34, group_bytes = 8, group_points = 0x2;
    wdc_require_guest_index(levels, 65);
    wdc_require_guest_range(joint, 0x38, 4);
    const int32_t below = MEM_W(child_count, joint), own = MEM_W(group_count, joint);
    // Its matrix for its children: the copy, three commands, then a load or two for each child.
    uint32_t bytes = matrix_bytes + 3 * command_bytes;
    for (int32_t i = 0; i < own; ++i) {
        const uint32_t points = MEM_HU(group_points, ADD32(MEM_W(groups, joint), i * group_bytes));
        bytes += matrix_bytes + 5 * command_bytes + batch_bytes(points + 3, points_at_once);
    }
    for (int32_t i = 0; i < below; ++i)
        bytes += 2 * command_bytes + joint_bytes(rdram, MEM_W(i * 4, MEM_W(children, joint)), levels - 1);
    return bytes;
}
uint32_t object_bytes(const uint8_t* rdram, gpr object) {
    using namespace wdc::scene;
    const uint32_t points = count_at(rdram, MEM_W(0, object), 0x4);
    return node_bytes + reference_bytes + points * transformed_bytes + matrix_bytes + command_bytes + job_bytes +
        joint_bytes(rdram, MEM_W(0x10, object));
}
}

// USA func_800108B4(): submits every simulated car, then closes the car list.
extern "C" void func_800108B4(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr car_count = address(0x80080D90); // s32
    const Frame frame(rdram, ctx, 0x28);
    if (!wdc::visibility::hide_menu_cars(rdram))
        for (int32_t i = 0; i < MEM_W(0, car_count); ++i)
            frame.call(func_800218F0, wdc::car::object(i));
    const gpr finalizer = frame.call(func_8002D4F4, 0x307);
    frame.call(func_8000F8D8, MEM_W(0, active_scene), finalizer);
}

// USA func_800224F0(object): submits one freestanding course object when it is
// within 384 world units of the camera. +0x10 points to its float32 position
// and +0x24 to an optional positional sound. One that the frame has no memory for
// is heard but not drawn.
extern "C" void func_800224F0(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4;
    wdc_require_guest_range(object, 0x28, 4);
    const Frame frame(rdram, ctx, 0x40);
    const auto position = [&] { return gpr(MEM_W(0x10, object)); };
    const auto eye = [&] { return ADD32(MEM_W(0, camera), 0x30); };
    const float distance_squared = frame.call_float(func_8001A22C, position(), eye());
    if (!(distance_squared < wdc::visibility::scenery_cutoff(384.0f * 384.0f))) return;

    if (const gpr sound = MEM_W(0x24, object)) {
        frame.call(func_80019F60, ADD32(sound, 8), position());
        frame.call(func_8001FBB0, MEM_W(0x24, object));
    }
    if (!wdc::scene::fits(rdram, frame, [&] { return object_bytes(rdram, object); })) return;
    const gpr node = frame.call(func_8002D4F4, 0x305);
    wdc_require_guest_range(node, 0x14, 4);
    frame.call(func_8000F8D8, MEM_W(0, active_scene), node);
    const gpr offset = frame.local(0x28);
    frame.call(func_8001A0C8, offset, position(), eye());
    const int32_t depth = TRUNC_W_S(frame.call_float(func_8001A090, offset, MEM_W(0, camera)));
    MEM_W(0x10, node) = 0x100 << wdc::visibility::track_detail(detail_band(depth));
    const gpr mesh = frame.call(func_8002D378, object);
    MEM_W(0xC, node) = int32_t(mesh);
    frame.call(func_80022660, mesh, position());
    MEM_W(0x8, node) = int32_t(object);
    frame.call(func_80023F2C);
}
