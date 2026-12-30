#include "game_track.h"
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

using wdc::track::CourseObject, wdc::track::Joint, wdc::track::JointAnimation, wdc::track::PointGroup;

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
    const int32_t key_before = MEM_W(JointAnimation::key, track);
    const float fraction_before = load_float(rdram, track, JointAnimation::fraction);
    frame.call(animation_clock_advance, track, seconds);
    const float part = load_float(rdram, track, JointAnimation::fraction);
    const int32_t number = MEM_W(JointAnimation::key, track);
    if (fraction_before == part && key_before == number) return;

    const gpr from = element(rdram, track, JointAnimation::keys, number, Joint::key_bytes);
    // The last key has no next one, but then the fraction is 0.
    const gpr to = part != 0 ? gpr(ADD32(from, Joint::key_bytes)) : from;
    const float size = load_float(rdram, from, Joint::scale);
    store_float(rdram, MEM_W(JointAnimation::joint, track), Joint::scale, (load_float(rdram, to, Joint::scale) - size) * part + size);
    for (int field : {Joint::pivot, Joint::angles, Joint::position})
        frame.call(vec3_blend, ADD32(MEM_W(JointAnimation::joint, track), field), ADD32(to, field), ADD32(from, field), load_float(rdram, track, JointAnimation::fraction));
}

// course_object_move_joints(object, seconds): moves the joints of an object.
extern "C" void course_object_move_joints(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4;
    const float seconds = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x28);
    for_each(rdram, object, CourseObject::animation_count, [&](int32_t i) {
        frame.call(joint_track_advance, element(rdram, object, CourseObject::animations, i, JointAnimation::bytes), seconds);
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
    frame.call(relocate_pointer_unless_null, ADD32(track, JointAnimation::joint), base);
    frame.call(relocate_pointer_unless_null, ADD32(track, JointAnimation::keys), base);
    for_each(rdram, track, JointAnimation::key_count, [&](int32_t i) {
        frame.call(joint_fields_relocate_empty, element(rdram, track, JointAnimation::keys, i, Joint::key_bytes), base);
    });
}

// joint_tree_relocate(joint, base): relocates a joint and those that hang from it.
extern "C" void joint_tree_relocate(uint8_t* rdram, recomp_context* ctx) {
    const gpr at = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(joint_fields_relocate_empty, at, base);
    frame.call(relocate_pointer_unless_null, ADD32(at, Joint::children), base);
    for_each(rdram, at, Joint::child_count, [&](int32_t i) {
        frame.call(relocate_pointer_unless_null, element(rdram, at, Joint::children, i, 4), base);
        frame.call(joint_tree_relocate, AT_W(element(rdram, at, Joint::children, i, 4)), base);
    });
    frame.call(relocate_pointer_unless_null, ADD32(at, Joint::groups), base);
    for_each(rdram, at, Joint::group_count, [&](int32_t i) {
        frame.call(joint_group_relocate_empty, element(rdram, at, Joint::groups, i, PointGroup::bytes), base);
    });
}

// course_object_relocate(object, base): relocates an object. A course calls it for
// each when it loads.
extern "C" void course_object_relocate(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4, base = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(relocate_model_reference, ADD32(object, CourseObject::model), base);
    if (MEM_W(CourseObject::root_joint, object) != 0) {
        frame.call(relocate_pointer_unless_null, ADD32(object, CourseObject::root_joint), base);
        frame.call(joint_tree_relocate, MEM_W(CourseObject::root_joint, object), base);
    }
    if (MEM_W(CourseObject::sound, object) != 0) {
        frame.call(relocate_pointer_unless_null, ADD32(object, CourseObject::sound), base);
        frame.call(track_number_course_sound, MEM_W(CourseObject::sound, object), base);
    }
    frame.call(relocate_pointer_unless_null, ADD32(object, CourseObject::animations), base);
    for_each(rdram, object, CourseObject::animation_count, [&](int32_t i) {
        frame.call(joint_track_relocate, element(rdram, object, CourseObject::animations, i, JointAnimation::bytes), base);
    });
}
