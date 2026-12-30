#include "guest_call.h"
#include "guest_memory.h"
#include <bit>
#include <initializer_list>

extern "C" {
void vec3_blend(uint8_t*, recomp_context*); // out, a, b, factor: from b at 0 to a at 1
void animation_clock_advance(uint8_t*, recomp_context*); // animation, seconds: advance to its next key and fraction
void animation_clock_rewind(uint8_t*, recomp_context*); // animation: rewind
void relocate_pointer_unless_null(uint8_t*, recomp_context*); // pointer, base: relocate unless it is 0
void relocate_model_reference(uint8_t*, recomp_context*); // model reference, base: relocate
void track_number_course_sound(uint8_t*, recomp_context*); // sound source: its number among all sounds
void track_relocate_animation(uint8_t*, recomp_context*); // animation, base: relocate its times
void joint_group_relocate_empty(uint8_t*, recomp_context*); // does nothing
void joint_fields_relocate_empty(uint8_t*, recomp_context*); // does nothing
void joint_track_relocate(uint8_t*, recomp_context*); // track, base: relocate
void joint_tree_relocate(uint8_t*, recomp_context*); // joint, base: relocate it and those that hang from it
}

// Freestanding objects of a course that can move: a model, a tree of joints and
// a track of keys for each joint that moves. They load
// with the course; relocation turns offsets in its file into pointers.
namespace {
using wdc::guest::Frame, wdc::guest::load_float, wdc::guest::store_float;

// An object: 0x28 bytes.
constexpr int model = 0x00;
constexpr int root_joint = 0x10;                     // 0 without one
constexpr int tracks = 0x14, track_count = 0x18;
constexpr int sound = 0x24;                          // 0 without one

// A joint. A key holds the same first fields.
constexpr int position = 0x00, angles = 0x0C, pivot = 0x18; // float32[3]
constexpr int scale = 0x24;                          // float32
constexpr int children = 0x28, child_count = 0x2C;   // u32 pointers
constexpr int groups = 0x30, group_count = 0x34;     // 8 bytes each
constexpr int key_bytes = 0x28, group_bytes = 8;

// A track: an animation, then the joint it moves and its keys.
constexpr int key_count = 0x00, key = 0x04;          // s32
constexpr int fraction = 0x08;                       // float32, of the way to the next key
constexpr int joint = 0x18, keys = 0x1C;
constexpr int track_bytes = 0x20;

// The ROM reads a table and its size again for every item.
template <typename Each> void for_each(const uint8_t* rdram, gpr owner, int count, Each each) {
    for (int32_t i = 0; i < MEM_W(count, owner); ++i) each(i);
}
gpr element(const uint8_t* rdram, gpr owner, int table, int32_t number, int bytes) {
    return ADD32(MEM_W(table, owner), uint32_t(number) * uint32_t(bytes));
}
}

// joint_track_advance(track, seconds): advances a track and sets its joint between
// two keys. The joint is left alone while the animation stands still.
extern "C" void joint_track_advance(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const float seconds = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x30);
    const int32_t key_before = MEM_W(key, track);
    const float fraction_before = load_float(rdram, track, fraction);
    frame.call(animation_clock_advance, track, seconds);
    const float part = load_float(rdram, track, fraction);
    const int32_t number = MEM_W(key, track);
    if (fraction_before == part && key_before == number) return;

    const gpr from = element(rdram, track, keys, number, key_bytes);
    // The last key has no next one, but then the fraction is 0.
    const gpr to = part != 0 ? gpr(ADD32(from, key_bytes)) : from;
    const float size = load_float(rdram, from, scale);
    store_float(rdram, MEM_W(joint, track), scale, (load_float(rdram, to, scale) - size) * part + size);
    for (int field : {pivot, angles, position})
        frame.call(vec3_blend, ADD32(MEM_W(joint, track), field), ADD32(to, field), ADD32(from, field), load_float(rdram, track, fraction));
}

// course_object_move_joints(object, seconds): moves the joints of an object.
extern "C" void course_object_move_joints(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4;
    const float seconds = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x28);
    for_each(rdram, object, track_count, [&](int32_t i) {
        frame.call(joint_track_advance, element(rdram, object, tracks, i, track_bytes), seconds);
    });
}

// joint_track_rewind(track): rewinds a track. Nothing calls it.
extern "C" void joint_track_rewind(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(animation_clock_rewind, track);
}

// joint_group_relocate_empty(group, base): nothing in a joint's group needs relocating.
extern "C" void joint_group_relocate_empty(uint8_t*, recomp_context*) {
}

// joint_fields_relocate_empty(joint or key, base): nor in what joints and keys share.
extern "C" void joint_fields_relocate_empty(uint8_t*, recomp_context*) {
}

// joint_track_relocate(track, base): relocates a track.
extern "C" void joint_track_relocate(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(track_relocate_animation, track, base);
    frame.call(relocate_pointer_unless_null, ADD32(track, joint), base);
    frame.call(relocate_pointer_unless_null, ADD32(track, keys), base);
    for_each(rdram, track, key_count, [&](int32_t i) {
        frame.call(joint_fields_relocate_empty, element(rdram, track, keys, i, key_bytes), base);
    });
}

// joint_tree_relocate(joint, base): relocates a joint and those that hang from it.
extern "C" void joint_tree_relocate(uint8_t* rdram, recomp_context* ctx) {
    const gpr at = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(joint_fields_relocate_empty, at, base);
    frame.call(relocate_pointer_unless_null, ADD32(at, children), base);
    for_each(rdram, at, child_count, [&](int32_t i) {
        frame.call(relocate_pointer_unless_null, element(rdram, at, children, i, 4), base);
        frame.call(joint_tree_relocate, MEM_W(0, element(rdram, at, children, i, 4)), base);
    });
    frame.call(relocate_pointer_unless_null, ADD32(at, groups), base);
    for_each(rdram, at, group_count, [&](int32_t i) {
        frame.call(joint_group_relocate_empty, element(rdram, at, groups, i, group_bytes), base);
    });
}

// course_object_relocate(object, base): relocates an object. A course calls it for
// each when it loads.
extern "C" void course_object_relocate(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(relocate_model_reference, ADD32(object, model), base);
    if (MEM_W(root_joint, object) != 0) {
        frame.call(relocate_pointer_unless_null, ADD32(object, root_joint), base);
        frame.call(joint_tree_relocate, MEM_W(root_joint, object), base);
    }
    if (MEM_W(sound, object) != 0) {
        frame.call(relocate_pointer_unless_null, ADD32(object, sound), base);
        frame.call(track_number_course_sound, MEM_W(sound, object), base);
    }
    frame.call(relocate_pointer_unless_null, ADD32(object, tracks), base);
    for_each(rdram, object, track_count, [&](int32_t i) {
        frame.call(joint_track_relocate, element(rdram, object, tracks, i, track_bytes), base);
    });
}
