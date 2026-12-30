#include "game_track.h"

extern "C" {
void camera_key_finish_loading(uint8_t*, recomp_context*); // camera key, load address: finish it
void track_ring_link(uint8_t*, recomp_context*); // racing line stretch, load address: relocate its links
void relocate_track_section(uint8_t*, recomp_context*); // track section, load address: relocate
void track_relocate_ground_mesh(uint8_t*, recomp_context*); // ground mesh, load address: relocate
void track_link_gates(uint8_t*, recomp_context*); // gates, free memory, course: link its gates; returns the free memory
void track_load_camera_flights_empty(uint8_t*, recomp_context*); // camera flights, free memory: returns the free memory
void track_load_ground_meshes(uint8_t*, recomp_context*); // ground group, free memory, course: load; returns what is free then
void track_load_sections(uint8_t*, recomp_context*); // section group, free memory, course: load; returns what is free then
void track_load_road_and_walls(uint8_t*, recomp_context*); // road group, free memory, course: load, find walls; returns what is free then
void track_load_racing_line(uint8_t*, recomp_context*); // racing line group, free memory, course: load; returns what is free then
void track_load_camera_keys(uint8_t*, recomp_context*); // camera key group, free memory, course: load; returns what is free then
void track_load_course(uint8_t*, recomp_context*); // track data, free memory, course: load the course
void track_draw_map(uint8_t*, recomp_context*); // track: draw its map
void track_reverse_course(uint8_t*, recomp_context*); // track data: reverse the course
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

// track_link_gates(gates, free memory, course): links the gates of the course
// into a ring and returns the memory, of which it takes none.
extern "C" void track_link_gates(uint8_t* rdram, recomp_context* ctx) {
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

// track_load_camera_flights_empty(camera flights, free memory, course): the flights need
// nothing. Returns the memory.
extern "C" void track_load_camera_flights_empty(uint8_t*, recomp_context* ctx) {
    ctx->r2 = int32_t(ctx->r5);
}

// track_load_ground_meshes(ground group, free memory, course): loads the course's
// ground meshes and returns what is free then.
extern "C" void track_load_ground_meshes(uint8_t* rdram, recomp_context* ctx) {
    constexpr Kind meshes{.files = 0x10, .relocate = track_relocate_ground_mesh, .table = shared_places, .table_count = shared_place_count, .table_item = 4};
    const gpr group = ctx->r4;
    const int32_t free = ctx->r5, number = ctx->r6;
    wdc_require_guest_range(group, meshes.files + 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t left = load_objects(rdram, frame, group, free, number, meshes);
    ctx->r2 = left;
}

// track_load_sections(section group, free memory, course): loads the course's
// drawn sections, 16-byte aligned, and returns what is free then.
extern "C" void track_load_sections(uint8_t* rdram, recomp_context* ctx) {
    constexpr Kind drawn{.files = section_files, .relocate = relocate_track_section, .first = first_section};
    const gpr group = ctx->r4;
    const int32_t free = (uint32_t(ctx->r5) + 15) & ~15u, number = ctx->r6;
    wdc_require_guest_range(group, first_section + 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t left = load_objects(rdram, frame, group, free, number, drawn);
    ctx->r2 = left;
}

// track_load_racing_line(racing line group, free memory, course): loads one racing
// line of the course and returns what is free then. The first stretch of an
// empty group is read through its empty list all the same and means nothing.
extern "C" void track_load_racing_line(uint8_t* rdram, recomp_context* ctx) {
    constexpr Kind stretches{.files = racing_files, .relocate = track_ring_link, .first = racing_first};
    const gpr group = ctx->r4;
    const int32_t free = ctx->r5, number = ctx->r6;
    wdc_require_guest_range(group, racing_line_bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t left = load_objects(rdram, frame, group, free, number, stretches);
    ctx->r2 = left;
}

// track_load_camera_keys(camera key group, free memory, course): loads the keys of
// the course's trackside cameras and returns what is free then.
extern "C" void track_load_camera_keys(uint8_t* rdram, recomp_context* ctx) {
    constexpr Kind keys{.files = key_files, .relocate = camera_key_finish_loading};
    const gpr group = ctx->r4;
    const int32_t free = ctx->r5, number = ctx->r6;
    wdc_require_guest_range(group, keys.files + 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    const int32_t left = load_objects(rdram, frame, group, free, number, keys);
    ctx->r2 = left;
}

// track_load_course(track data, free memory, course): loads everything the
// course uses and returns what is free then. Also finds, for each freestanding
// object, the animation that moves the whole of it, or 0.
extern "C" void track_load_course(uint8_t* rdram, recomp_context* ctx) {
    const gpr shared_data = ctx->r4;
    int32_t free = ctx->r5;
    const int32_t number = ctx->r6;
    wdc_require_guest_range(shared_data, data_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto load = [&](recomp_func_t* loader, int part) { free = frame.call(loader, ADD32(shared_data, part), free, number); };
    load(track_load_ground_meshes, ground);
    load(track_load_sections, sections);
    load(track_load_road_and_walls, road);
    for (int i = 0; i < racing_line_count; ++i) load(track_load_racing_line, racing_lines + i * racing_line_bytes);
    load(track_load_camera_keys, camera_keys);
    load(track_link_gates, first_gate);
    load(track_load_camera_flights_empty, flights);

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

// track_choose_course(track, course): chooses a course of the loaded track:
// loads what it uses, hides the faces it lacks and draws its map. A track that
// was reversed stays so. The map's place and scale are set twice: track_draw_map
// replaces the ones written here.
extern "C" void track_choose_course(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    const int32_t number = ctx->r5;
    wdc_require_guest_range(track, reversed + 4, 4);
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(course, track) = number;
    const gpr shared_data = pointer(rdram, track, data);
    frame.call(track_load_course, shared_data, int32_t(ADD32(shared_data, MEM_W(0, shared_data))), number);
    MEM_W(0, hidden_faces) = (MEM_W(0, hidden_faces) & (0xFFFF & ~course_flags)) | 1u << (number & 31);
    MEM_W(loaded_course, track) = number;
    if (MEM_W(reversed, track) != 0) frame.call(track_reverse_course, int32_t(MEM_W(data, track)));
    for (int axis = 0; axis < 2; ++axis) store_float(rdram, track, map_scale + axis * 4, 0.01f);
    for (int axis = 0; axis < 2; ++axis) store_float(rdram, track, map_middle + axis * 4, 0.0f);
    frame.call(track_draw_map, track);
}
