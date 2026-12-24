#include "game_track.h"

extern "C" {
void func_80012BEC(uint8_t*, recomp_context*); // camera key, load address: finish it
void func_80016608(uint8_t*, recomp_context*); // racing line stretch, load address: relocate its links
void func_80031ED0(uint8_t*, recomp_context*); // track section, load address: relocate
void func_80032934(uint8_t*, recomp_context*); // ground mesh, load address: relocate
void func_80032C90(uint8_t*, recomp_context*); // gates, free memory, course: link its gates; returns the free memory
void func_80032D40(uint8_t*, recomp_context*); // camera flights, free memory: returns the free memory
void func_800334F8(uint8_t*, recomp_context*); // ground group, free memory, course: load; returns what is free then
void func_8003373C(uint8_t*, recomp_context*); // section group, free memory, course: load; returns what is free then
void func_80033A18(uint8_t*, recomp_context*); // road group, free memory, course: load, find walls; returns what is free then
void func_80034764(uint8_t*, recomp_context*); // racing line group, free memory, course: load; returns what is free then
void func_80034AC0(uint8_t*, recomp_context*); // camera key group, free memory, course: load; returns what is free then
void func_80034C84(uint8_t*, recomp_context*); // track data, free memory, course: load the course
void func_800351D4(uint8_t*, recomp_context*); // track: draw its map
void func_800360A0(uint8_t*, recomp_context*); // track data: reverse the course
}

// Loading one course of a track, behind the track's shared data
// (src/game_track_load.cpp). A track has one to four courses, which share parts
// of the road; each uses some of the track's objects. The road itself is in
// src/game_track_walls.cpp.
namespace {
using namespace wdc::track;

constexpr int section_files = 0x10, first_section = 0x14; // group fields
constexpr int key_files = 0x10;
constexpr gpr hidden_faces = address(0x8007EF4C); // a face with any of these flags is not drawn
constexpr int course_flags = 0xF;                 // a flag for each course; faces have those of the courses that lack them

constexpr int gate_bytes = 0x2C, gate_not_on = 0x28; // u16, a bit for each course

// A freestanding object and the animations of its joints.
constexpr int root_joint = 0x10, joint_animations = 0x14, joint_animation_count = 0x18, root_animation = 0x20;
constexpr int joint_animation_bytes = 0x20, animated_joint = 0x18;
}

// USA func_80032C90(gates, free memory, course): links the gates of the course
// into a ring and returns the memory, of which it takes none.
extern "C" void func_80032C90(uint8_t* rdram, recomp_context* ctx) {
    constexpr int first = 0x0, array = 0x4, count = 0x8;
    const gpr group = ctx->r4, free = ctx->r5;
    const uint32_t bit = 1u << (ctx->r6 & 31);
    wdc_require_guest_range(group, count + 4, 4);
    gpr last = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(count, group)); ++i) {
        const gpr gate = item(MEM_W(array, group), i, gate_bytes);
        wdc_require_guest_range(gate, gate_bytes, 4);
        if ((MEM_HU(gate_not_on, gate) & bit) != 0) continue;
        if (last != 0) {
            MEM_W(next, last) = gate;
            MEM_W(previous, gate) = last;
        } else {
            MEM_W(first, group) = gate;
        }
        last = gate;
    }
    wdc_require_guest_range(last, 8, 4);
    MEM_W(next, last) = MEM_W(first, group);
    MEM_W(previous, MEM_W(first, group)) = last;
    ctx->r2 = free;
}

// USA func_80032D40(camera flights, free memory, course): the flights need
// nothing. Returns the memory.
extern "C" void func_80032D40(uint8_t*, recomp_context* ctx) {
    ctx->r2 = int32_t(ctx->r5);
}

// USA func_800334F8(ground group, free memory, course): loads the course's
// ground meshes and returns what is free then.
extern "C" void func_800334F8(uint8_t* rdram, recomp_context* ctx) {
    constexpr Kind meshes{.files = 0x10, .relocate = func_80032934, .table = shared_places, .table_count = shared_place_count, .table_item = 4};
    const gpr group = ctx->r4;
    const int32_t free = ctx->r5, number = ctx->r6;
    wdc_require_guest_range(group, meshes.files + 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t left = load_objects(rdram, frame, group, free, number, meshes);
    ctx->r2 = left;
}

// USA func_8003373C(section group, free memory, course): loads the course's
// drawn sections, 16-byte aligned, and returns what is free then.
extern "C" void func_8003373C(uint8_t* rdram, recomp_context* ctx) {
    constexpr Kind drawn{.files = section_files, .relocate = func_80031ED0, .first = first_section};
    const gpr group = ctx->r4;
    const int32_t free = (uint32_t(ctx->r5) + 15) & ~15u, number = ctx->r6;
    wdc_require_guest_range(group, first_section + 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t left = load_objects(rdram, frame, group, free, number, drawn);
    ctx->r2 = left;
}

// USA func_80034764(racing line group, free memory, course): loads one racing
// line of the course and returns what is free then. The first stretch of an
// empty group is read through its empty list all the same and means nothing.
extern "C" void func_80034764(uint8_t* rdram, recomp_context* ctx) {
    constexpr Kind stretches{.files = racing_files, .relocate = func_80016608, .first = racing_first};
    const gpr group = ctx->r4;
    const int32_t free = ctx->r5, number = ctx->r6;
    wdc_require_guest_range(group, racing_line_bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t left = load_objects(rdram, frame, group, free, number, stretches);
    ctx->r2 = left;
}

// USA func_80034AC0(camera key group, free memory, course): loads the keys of
// the course's trackside cameras and returns what is free then.
extern "C" void func_80034AC0(uint8_t* rdram, recomp_context* ctx) {
    constexpr Kind keys{.files = key_files, .relocate = func_80012BEC};
    const gpr group = ctx->r4;
    const int32_t free = ctx->r5, number = ctx->r6;
    wdc_require_guest_range(group, keys.files + 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t left = load_objects(rdram, frame, group, free, number, keys);
    ctx->r2 = left;
}

// USA func_80034C84(track data, free memory, course): loads everything the
// course uses and returns what is free then. Also finds, for each freestanding
// object, the animation that moves the whole of it, or 0.
extern "C" void func_80034C84(uint8_t* rdram, recomp_context* ctx) {
    const gpr shared_data = ctx->r4;
    int32_t free = ctx->r5;
    const int32_t number = ctx->r6;
    wdc_require_guest_range(shared_data, data_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto load = [&](recomp_func_t* loader, int part) { free = frame.call(loader, ADD32(shared_data, part), free, number); };
    load(func_800334F8, ground);
    load(func_8003373C, sections);
    load(func_80033A18, road);
    for (int i = 0; i < racing_line_count; ++i) load(func_80034764, racing_lines + i * racing_line_bytes);
    load(func_80034AC0, camera_keys);
    load(func_80032C90, first_gate);
    load(func_80032D40, flights);

    for (int32_t i = 0; i < int32_t(MEM_W(object_count, shared_data)); ++i) {
        const gpr object = item(MEM_W(objects, shared_data), i, object_bytes);
        wdc_require_guest_range(object, object_bytes, 4);
        MEM_W(root_animation, object) = 0;
        for (int32_t j = 0; j < int32_t(MEM_W(joint_animation_count, object)); ++j) {
            const gpr animation = item(MEM_W(joint_animations, object), j, joint_animation_bytes);
            wdc_require_guest_range(animation, joint_animation_bytes, 4);
            if (MEM_W(animated_joint, animation) != MEM_W(root_joint, object)) continue;
            MEM_W(root_animation, object) = animation;
            break;
        }
    }
    ctx->r2 = free;
}

// USA func_800350CC(track, course): chooses a course of the loaded track:
// loads what it uses, hides the faces it lacks and draws its map. A track that
// was reversed stays so. The map's place and scale are set twice: func_800351D4
// replaces the ones written here.
extern "C" void func_800350CC(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const int32_t number = ctx->r5;
    wdc_require_guest_range(track, reversed + 4, 4);
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(course, track) = number;
    const gpr shared_data = pointer(rdram, track, data);
    frame.call(func_80034C84, shared_data, int32_t(ADD32(shared_data, MEM_W(0, shared_data))), number);
    MEM_W(0, hidden_faces) = (MEM_W(0, hidden_faces) & (0xFFFF & ~course_flags)) | 1u << (number & 31);
    MEM_W(loaded_course, track) = number;
    if (MEM_W(reversed, track) != 0) frame.call(func_800360A0, int32_t(MEM_W(data, track)));
    for (int axis = 0; axis < 2; ++axis) store_float(rdram, track, map_scale + axis * 4, 0.01f);
    for (int axis = 0; axis < 2; ++axis) store_float(rdram, track, map_middle + axis * 4, 0.0f);
    frame.call(func_800351D4, track);
}
