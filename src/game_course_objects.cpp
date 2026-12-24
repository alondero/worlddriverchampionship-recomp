#include "guest_call.h"
#include "guest_memory.h"
#include <bit>
#include <initializer_list>

extern "C" {
void func_8001A1C4(uint8_t*, recomp_context*); // out, a, b, factor: from b at 0 to a at 1
void func_8002BB30(uint8_t*, recomp_context*); // animation, seconds: advance to its next key and fraction
void func_8002BEF4(uint8_t*, recomp_context*); // animation: rewind
void func_8002FCF0(uint8_t*, recomp_context*); // pointer, base: relocate unless it is 0
void func_8002FED8(uint8_t*, recomp_context*); // model reference, base: relocate
void func_800328FC(uint8_t*, recomp_context*); // sound source: its number among all sounds
void func_80036330(uint8_t*, recomp_context*); // animation, base: relocate its times
void func_800259F4(uint8_t*, recomp_context*); // does nothing
void func_80025A04(uint8_t*, recomp_context*); // does nothing
void func_80025A14(uint8_t*, recomp_context*); // track, base: relocate
void func_80025AB0(uint8_t*, recomp_context*); // joint, base: relocate it and those that hang from it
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

// USA func_80025854(track, seconds): advances a track and sets its joint between
// two keys. The joint is left alone while the animation stands still.
extern "C" void func_80025854(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const float seconds = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x30);
    const int32_t key_before = MEM_W(key, track);
    const float fraction_before = load_float(rdram, track, fraction);
    frame.call(func_8002BB30, track, seconds);
    const float part = load_float(rdram, track, fraction);
    const int32_t number = MEM_W(key, track);
    if (fraction_before == part && key_before == number) return;

    const gpr from = element(rdram, track, keys, number, key_bytes);
    // The last key has no next one, but then the fraction is 0.
    const gpr to = part != 0 ? gpr(ADD32(from, key_bytes)) : from;
    const float size = load_float(rdram, from, scale);
    store_float(rdram, MEM_W(joint, track), scale, (load_float(rdram, to, scale) - size) * part + size);
    for (int field : {pivot, angles, position})
        frame.call(func_8001A1C4, ADD32(MEM_W(joint, track), field), ADD32(to, field), ADD32(from, field), load_float(rdram, track, fraction));
}

// USA func_80025968(object, seconds): moves the joints of an object.
extern "C" void func_80025968(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4;
    const float seconds = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x28);
    for_each(rdram, object, track_count, [&](int32_t i) {
        frame.call(func_80025854, element(rdram, object, tracks, i, track_bytes), seconds);
    });
}

// USA func_800259D4(track): rewinds a track. Nothing calls it.
extern "C" void func_800259D4(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002BEF4, track);
}

// USA func_800259F4(group, base): nothing in a joint's group needs relocating.
extern "C" void func_800259F4(uint8_t*, recomp_context*) {
}

// USA func_80025A04(joint or key, base): nor in what joints and keys share.
extern "C" void func_80025A04(uint8_t*, recomp_context*) {
}

// USA func_80025A14(track, base): relocates a track.
extern "C" void func_80025A14(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80036330, track, base);
    frame.call(func_8002FCF0, ADD32(track, joint), base);
    frame.call(func_8002FCF0, ADD32(track, keys), base);
    for_each(rdram, track, key_count, [&](int32_t i) {
        frame.call(func_80025A04, element(rdram, track, keys, i, key_bytes), base);
    });
}

// USA func_80025AB0(joint, base): relocates a joint and those that hang from it.
extern "C" void func_80025AB0(uint8_t* rdram, recomp_context* ctx) {
    const gpr at = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80025A04, at, base);
    frame.call(func_8002FCF0, ADD32(at, children), base);
    for_each(rdram, at, child_count, [&](int32_t i) {
        frame.call(func_8002FCF0, element(rdram, at, children, i, 4), base);
        frame.call(func_80025AB0, MEM_W(0, element(rdram, at, children, i, 4)), base);
    });
    frame.call(func_8002FCF0, ADD32(at, groups), base);
    for_each(rdram, at, group_count, [&](int32_t i) {
        frame.call(func_800259F4, element(rdram, at, groups, i, group_bytes), base);
    });
}

// USA func_80025B9C(object, base): relocates an object. A course calls it for
// each when it loads.
extern "C" void func_80025B9C(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FED8, ADD32(object, model), base);
    if (MEM_W(root_joint, object) != 0) {
        frame.call(func_8002FCF0, ADD32(object, root_joint), base);
        frame.call(func_80025AB0, MEM_W(root_joint, object), base);
    }
    if (MEM_W(sound, object) != 0) {
        frame.call(func_8002FCF0, ADD32(object, sound), base);
        frame.call(func_800328FC, MEM_W(sound, object), base);
    }
    frame.call(func_8002FCF0, ADD32(object, tracks), base);
    for_each(rdram, object, track_count, [&](int32_t i) {
        frame.call(func_80025A14, element(rdram, object, tracks, i, track_bytes), base);
    });
}
