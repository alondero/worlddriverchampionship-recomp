#include "game_track.h"

#include <initializer_list>

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void vec3_copy(uint8_t*, recomp_context*); // out, source: copy a vector
void vec2_copy(uint8_t*, recomp_context*); // out, source: copies x and y
void track_reverse_camera_flights(uint8_t*, recomp_context*); // camera flights: reverse their order
void track_reverse_gates(uint8_t*, recomp_context*); // gates: reverse
void track_reverse_road_piece(uint8_t*, recomp_context*); // road piece: reverse
void track_reverse_racing_line_stretch(uint8_t*, recomp_context*); // racing line stretch: reverse
void track_reverse_road(uint8_t*, recomp_context*); // road group: reverse
void track_reverse_racing_line(uint8_t*, recomp_context*); // racing line group: reverse
void track_reverse_camera_path(uint8_t*, recomp_context*); // camera path: reverse
void track_reverse_camera_key(uint8_t*, recomp_context*); // camera key: reverse its path
void track_reverse_camera_keys(uint8_t*, recomp_context*); // camera key group: reverse
void track_reverse_road_place(uint8_t*, recomp_context*); // place on the road: count its segment from the other end
void track_reverse_ground_mesh_places(uint8_t*, recomp_context*); // ground mesh: reverse its places
void track_reverse_ground_places(uint8_t*, recomp_context*); // ground group: reverse
void track_measure_lap(uint8_t*, recomp_context*); // road group: measure the lap
void track_reverse_course(uint8_t*, recomp_context*); // track data: reverse the course
void track_reverse_course_and_grid(uint8_t*, recomp_context*); // track data: reverse the course and the grid
}

// Reversing a loaded course: everything that has a direction is turned around
// in memory, so nothing else needs to know. Doing it twice restores it.
namespace {
using namespace wdc::track;
using wdc::guest::copy_words;

// The camera's flights over the track: from, to, the way to look, then
// for each course the place on the road below, for the choice of sections.
constexpr int flight_bytes = 0x38, flight_places = 0x24, flight_not_on = 0x34; // u16, a bit for each course

// A camera key's path, see src/game_camera_aim.cpp.
constexpr int key_flags = 0x0, key_path = 0x4, has_path = 0x1000;
constexpr int path_segments = 0x0, path_points = 0x4, path_point_bytes = 0x10, path_length = 0x0C;

constexpr int gate_end = 0x08, gate_other_end = 0x14;

constexpr int stretch_points = 0x14, stretch_point_bytes = 8;
constexpr int stretch_mph = 0x0C, stretch_reverse_mph = 0x10; // float32, for each direction

// Copies through a vector on the guest stack.
void swap(const Frame& frame, recomp_func_t* copy, gpr spare, gpr a, gpr b) {
    frame.call(copy, spare, a);
    frame.call(copy, a, b);
    frame.call(copy, b, spare);
}
void swap_word(uint8_t* rdram, gpr a, gpr b) {
    wdc_require_guest_range(a, 4, 4);
    wdc_require_guest_range(b, 4, 4);
    const int32_t kept = MEM_W(0, a);
    MEM_W(0, a) = MEM_W(0, b);
    MEM_W(0, b) = kept;
}
void swap_half(uint8_t* rdram, gpr a, gpr b) {
    wdc_require_guest_range(a, 2, 2);
    wdc_require_guest_range(b, 2, 2);
    const uint16_t kept = MEM_HU(0, a);
    MEM_H(0, a) = MEM_HU(0, b);
    MEM_H(0, b) = kept;
}
// Calls visit(object) for each object of a group that is loaded.
template <typename Visit>
void each_loaded(uint8_t* rdram, gpr group, Visit visit) {
    wdc_require_guest_range(group, entry_count + 4, 4);
    for (int32_t i = 0; i < int32_t(MEM_W(entry_count, group)); ++i)
        if (const gpr object = MEM_W(0, entry(rdram, group, i)); object != 0) visit(object);
}
}

// track_reverse_camera_flights(camera flights): reverses their order and the places below
// those of this course. A flight still goes the same way.
extern "C" void track_reverse_camera_flights(uint8_t* rdram, recomp_context* ctx) {
    constexpr int array = 0x0, count = 0x4;
    constexpr gpr course_number = address(0x800821B8); // `loaded_course` of the track
    const gpr group = ctx->r4;
    wdc_require_guest_range(group, count + 4, 4);
    const Frame frame(rdram, ctx, 0x68);
    const auto total = [&] { return int32_t(MEM_W(count, group)); };
    const auto flight = [&](int32_t i) {
        const gpr at = item(MEM_W(array, group), i, flight_bytes);
        wdc_require_guest_range(at, flight_bytes, 4);
        return at;
    };
    const gpr spare = frame.local(0x30);
    for (int32_t i = 0, half = total() >> 1; i < half; ++i) {
        copy_words(rdram, spare, flight(i), flight_bytes);
        copy_words(rdram, flight(i), flight(total() - i - 1), flight_bytes);
        copy_words(rdram, flight(total() - i - 1), spare, flight_bytes);
    }

    const uint32_t bit = 1u << (MEM_W(0, course_number) & 31);
    for (int32_t i = 0; i < total(); ++i)
        if ((MEM_HU(flight_not_on, flight(i)) & bit) == 0)
            frame.call(track_reverse_road_place, ADD32(flight(i), flight_places + MEM_W(0, course_number) * 4));
}

// track_reverse_gates(gates): turns their ring around and swaps the ends of
// every gate. The start/finish line stays the first.
extern "C" void track_reverse_gates(uint8_t* rdram, recomp_context* ctx) {
    const gpr group = ctx->r4;
    wdc_require_guest_range(group, 4, 4);
    const Frame frame(rdram, ctx, 0x40);
    reverse_ring(rdram, MEM_W(0, group), [&](gpr) {}, [&](gpr gate) {
        swap(frame, vec3_copy, frame.local(0x28), ADD32(gate, gate_end), ADD32(gate, gate_other_end));
    });
}

// track_reverse_road_piece(road piece): reverses its nodes. The section and the walls
// beside a segment move with the segment. The lengths are left to track_measure_lap.
extern "C" void track_reverse_road_piece(uint8_t* rdram, recomp_context* ctx) {
    const gpr piece = ctx->r4;
    wdc_require_guest_range(piece, nodes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto node = [&](int32_t i) { return ADD32(item(piece, i, node_bytes), nodes); };
    const int32_t segments = MEM_W(segment_count, piece);
    for (int32_t i = 0; i < (segments + 1) >> 1; ++i) {
        swap(frame, vec3_copy, frame.local(0x20), node(i), node(segments - i));
        for (int field : {node_section, node_walls})
            swap_half(rdram, ADD32(node(i), field), ADD32(node(segments - i - 1), field));
    }
}

// track_reverse_racing_line_stretch(racing line stretch): reverses its points and takes the
// speed for the other direction. The point behind the last one, which is where
// the next stretch begins, is stored too and becomes the first.
extern "C" void track_reverse_racing_line_stretch(uint8_t* rdram, recomp_context* ctx) {
    const gpr stretch = ctx->r4;
    wdc_require_guest_range(stretch, stretch_points, 4);
    const Frame frame(rdram, ctx, 0x30);
    const auto point = [&](int32_t i) { return ADD32(item(stretch, i, stretch_point_bytes), stretch_points); };
    const int32_t count = MEM_W(segment_count, stretch);
    for (int32_t i = 0; i < (count + 1) >> 1; ++i) swap(frame, vec2_copy, frame.local(0x1C), point(i), point(count - i));
    swap_word(rdram, ADD32(stretch, stretch_mph), ADD32(stretch, stretch_reverse_mph));
}

// track_reverse_road(road group): reverses the road and measures it again. It
// begins with the piece that was the last.
extern "C" void track_reverse_road(uint8_t* rdram, recomp_context* ctx) {
    const gpr group = ctx->r4;
    wdc_require_guest_range(group, road_first + 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    reverse_ring(rdram, MEM_W(road_first, group), [&](gpr piece) { frame.call(track_reverse_road_piece, piece); });
    MEM_W(road_first, group) = MEM_W(next, pointer(rdram, group, road_first));
    frame.call(track_measure_lap, group);
}

// track_reverse_racing_line(racing line group): reverses the line, if there is one. It
// begins with the stretch that was the last.
extern "C" void track_reverse_racing_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr group = ctx->r4;
    wdc_require_guest_range(group, racing_line_bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    if (MEM_W(entry_count, group) == 0 || MEM_W(racing_first, group) == 0) return;
    reverse_ring(rdram, MEM_W(racing_first, group), [&](gpr stretch) { frame.call(track_reverse_racing_line_stretch, stretch); });
    MEM_W(racing_first, group) = MEM_W(next, pointer(rdram, group, racing_first));
}

// track_reverse_camera_path(camera path): reverses its points and the lengths between.
extern "C" void track_reverse_camera_path(uint8_t* rdram, recomp_context* ctx) {
    const gpr path = ctx->r4;
    wdc_require_guest_range(path, path_points, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto point = [&](int32_t i) { return ADD32(item(path, i, path_point_bytes), path_points); };
    const int32_t segments = MEM_W(path_segments, path);
    for (int32_t i = 0; i < (segments + 1) >> 1; ++i) {
        swap(frame, vec3_copy, frame.local(0x20), point(i), point(segments - i));
        swap_word(rdram, ADD32(point(i), path_length), ADD32(point(segments - i - 1), path_length));
    }
}

// track_reverse_camera_key(camera key): reverses its path, if it has one.
extern "C" void track_reverse_camera_key(uint8_t* rdram, recomp_context* ctx) {
    const gpr key = ctx->r4;
    wdc_require_guest_range(key, key_path + 4, 4);
    const Frame frame(rdram, ctx, 0x18);
    if ((MEM_W(key_flags, key) & has_path) != 0) frame.call(track_reverse_camera_path, int32_t(MEM_W(key_path, key)));
}

// track_reverse_camera_keys(camera key group): reverses the path of every loaded key.
extern "C" void track_reverse_camera_keys(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    each_loaded(rdram, ctx->r4, [&](gpr key) { frame.call(track_reverse_camera_key, key); });
}

// track_reverse_road_place(place on the road): counts its segment from the other end
// of the piece. Leaves a place that stands for several alone.
extern "C" void track_reverse_road_place(uint8_t* rdram, recomp_context* ctx) {
    const gpr place = ctx->r4;
    wdc_require_guest_range(place, 4, 2);
    if (MEM_HU(place_piece, place) == shared) return;
    const gpr road_group = ADD32(pointer(rdram, state, data, data_bytes), road);
    const gpr piece = MEM_W(0, entry(rdram, road_group, MEM_HU(place_piece, place)));
    MEM_H(place_segment, place) = MEM_W(segment_count, piece) - MEM_HU(place_segment, place) - 1;
}

// track_reverse_ground_mesh_places(ground mesh): reverses the places of its vertices.
extern "C" void track_reverse_ground_mesh_places(uint8_t* rdram, recomp_context* ctx) {
    const gpr mesh = ctx->r4;
    wdc_require_guest_range(mesh, shared_place_count + 4, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto reverse_each = [&](int table, int count, int bytes, int place) {
        for (int32_t i = 0; i < int32_t(MEM_W(count, mesh)); ++i)
            frame.call(track_reverse_road_place, ADD32(item(MEM_W(table, mesh), i, bytes), place));
    };
    reverse_each(vertices, vertex_count, vertex_bytes, vertex_place);
    reverse_each(shared_places, shared_place_count, 4, 0);
}

// track_reverse_ground_places(ground group): the same for every loaded mesh.
extern "C" void track_reverse_ground_places(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    each_loaded(rdram, ctx->r4, [&](gpr mesh) { frame.call(track_reverse_ground_mesh_places, mesh); });
}

// track_reverse_course(track data): reverses the course that is loaded. The first
// two racing lines change places. The grid stays, so that choosing another
// course of a reversed track does not turn it again.
extern "C" void track_reverse_course(uint8_t* rdram, recomp_context* ctx) {
    const gpr shared_data = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    const auto part = [&](int field) { return ADD32(shared_data, field); };
    const auto line = [&](int i) { return part(racing_lines + i * racing_line_bytes); };
    frame.call(track_reverse_ground_places, part(ground));
    frame.call(track_reverse_road, part(road));
    for (int i = 0; i < racing_line_count; ++i) frame.call(track_reverse_racing_line, line(i));
    frame.call(track_reverse_camera_keys, part(camera_keys));
    frame.call(track_reverse_gates, part(first_gate));
    frame.call(track_reverse_camera_flights, part(flights));
    const gpr spare = frame.local(0x18);
    frame.call(memory_copy, spare, line(0), racing_line_bytes);
    frame.call(memory_copy, line(0), line(1), racing_line_bytes);
    frame.call(memory_copy, line(1), spare, racing_line_bytes);
}

// track_reverse_course_and_grid(track data): reverses the course and takes the starting
// grid for the other direction.
extern "C" void track_reverse_course_and_grid(uint8_t* rdram, recomp_context* ctx) {
    const gpr shared_data = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(track_reverse_course, shared_data);
    for (int slot = 0; slot < grid_slots; ++slot)
        for (int side = 0; side < 2; ++side) {
            const int offset = slot * grid_slot_bytes + side * 12;
            swap(frame, vec3_copy, frame.local(0x1C), ADD32(shared_data, grid + offset), ADD32(shared_data, reverse_grid + offset));
        }
}

// track_turn_course_around(track): reverses the loaded course, or puts it back.
extern "C" void track_turn_course_around(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    wdc_require_guest_range(track, reversed + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    frame.call(track_reverse_course_and_grid, int32_t(MEM_W(data, track)));
    MEM_W(reversed, track) = MEM_W(reversed, track) == 0;
}
