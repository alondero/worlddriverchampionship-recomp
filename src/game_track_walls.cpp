#include "game_track.h"

extern "C" {
void driving_line_measure_piece(uint8_t*, recomp_context*); // road piece: measure its segments
void driving_line_link(uint8_t*, recomp_context*); // road piece, load address: relocate and measure
void track_measure_lap(uint8_t*, recomp_context*); // road group: measure the lap
void fault_note_failed_check(uint8_t*, recomp_context*); // text: keeps it for a crash report
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The road of a course, a ring of pieces (src/game_driving_line.cpp), and its
// walls. A wall is an open edge of the ground: one without a triangle of the
// course on its other side. Every road segment gets a list of the walls beside
// it, which src/game_wall_window.cpp follows as a car moves.
//
// The lists lie behind the course's files, as s16. A list is, for each ground
// mesh with walls there, the mesh's number, two vertices for each wall, and a
// negative number, and after the last mesh another negative number.
namespace {
using namespace wdc::track;

constexpr gpr size_text = address(0x8009C5B0);    // "edge database size = %d bytes\n"
constexpr gpr too_big_text = address(0x8009C5D0); // "Physics edge list is too big; tell Brian Fehdrau"
constexpr int most_words = 0x2800;                // s16

constexpr int triangle_bytes = 10, link_bytes = 12;
constexpr int neighbours = 0x6, link_number = 0x6, link_mark = 0x8;
constexpr int8_t has_link = -0x80;

// Builds the lists in two passes over the walls: the first counts, the second
// writes. Meanwhile a segment's `node_walls` is the place in `lists` it is at.
class WallLists {
public:
    WallLists(uint8_t* rdram, const Frame& frame, gpr first_piece, gpr lists, int32_t number)
        : rdram(rdram), frame(frame), first_piece(first_piece), lists(lists), number(number) {}

    // Returns where the memory behind the lists begins.
    int32_t build() const {
        int32_t used = 0;
        each_segment([&](gpr, gpr segment) {
            MEM_H(node_walls, segment) = used;
            word(used + count_walls) = 0;
            word(used + count_meshes) = 0;
            word(used + last_mesh) = -1;
            used += count_words;
        });
        each_wall([&](gpr segment, int32_t mesh, int32_t, int32_t) { count(segment, mesh); });

        used = 0;
        each_piece([&](gpr piece) {
            MEM_W(wall_lists, piece) = item(lists, used, 2);
            each_segment_of(piece, [&](gpr segment) {
                const int32_t counts = MEM_HU(node_walls, segment);
                MEM_H(node_walls, segment) = used;
                used += word(counts + count_walls) * 2 + word(counts + count_meshes) * 2 + 1;
            });
        });
        each_segment([&](gpr, gpr segment) { word(MEM_HU(node_walls, segment)) = 0; });
        frame.call(sdk_rmonPrintf_empty, size_text, used * 2);
        if (used > most_words) frame.call(fault_note_failed_check, too_big_text);
        each_wall([&](gpr segment, int32_t mesh, int32_t from, int32_t to) { add(segment, mesh, from, to); });

        // Every segment is at the end of its list now, where the distance back
        // to its start is.
        each_segment([&](gpr piece, gpr segment) {
            const int32_t back = word(MEM_HU(node_walls, segment));
            word(MEM_HU(node_walls, segment)) = -1;
            MEM_H(node_walls, segment) = MEM_HU(node_walls, segment) + back;
            MEM_H(node_walls, segment) = MEM_HU(node_walls, segment) - (int32_t(MEM_W(wall_lists, piece) - lists) >> 1);
        });
        return ADD32(lists, ((used + 7) & ~7) * 2);
    }

private:
    uint8_t* rdram;
    const Frame& frame;
    gpr first_piece, lists;
    int32_t number; // the course

    // What the first pass keeps for a segment.
    static constexpr int count_walls = 0, count_meshes = 1, last_mesh = 2, count_words = 3;

    int16_t& word(int32_t index) const {
        const gpr at = item(lists, index, 2);
        wdc_require_guest_range(at, 2, 2);
        return MEM_H(0, at);
    }

    template <typename Visit>
    void each_piece(Visit visit) const {
        gpr piece = first_piece;
        do {
            wdc_require_guest_range(piece, nodes, 4);
            visit(piece);
            piece = MEM_W(next, piece);
        } while (piece != first_piece);
    }
    template <typename Visit>
    void each_segment_of(gpr piece, Visit visit) const {
        for (int32_t i = 0; i < int32_t(MEM_W(segment_count, piece)); ++i) {
            const gpr segment = ADD32(item(piece, i, node_bytes), nodes);
            wdc_require_guest_range(segment, node_bytes, 4);
            visit(segment);
        }
    }
    template <typename Visit>
    void each_segment(Visit visit) const {
        each_piece([&](gpr piece) { each_segment_of(piece, [&](gpr segment) { visit(piece, segment); }); });
    }

    // Calls visit(segment, mesh number, vertex, vertex) for each wall of the
    // course: twice when its ends are beside different segments.
    template <typename Visit>
    void each_wall(Visit visit) const {
        const auto shared_data = [&] { return pointer(rdram, state, data, data_bytes); };
        const auto list = [&] { return pointer(rdram, MEM_W(ground + course_lists, shared_data()), number * 4, 8); };
        for (int32_t i = 0; i < int32_t(MEM_W(list_count, list())); ++i) {
            const int32_t mesh_number = MEM_HU(0, item(MEM_W(list_numbers, list()), i, 2));
            const gpr mesh = MEM_W(0, entry(rdram, ADD32(shared_data(), ground), mesh_number));
            wdc_require_guest_range(mesh, shared_place_count + 4, 4);
            const gpr first = MEM_W(triangles, mesh);
            const int32_t count = MEM_W(triangle_count, mesh);
            for (int32_t j = 0; j < count; ++j) {
                const gpr triangle = item(first, j, triangle_bytes);
                wdc_require_guest_range(triangle, triangle_bytes, 2);
                bool open[3];
                for (int edge = 0; edge < 3; ++edge) open[edge] = is_open(mesh, triangle, edge);
                for (int edge = 0; edge < 3; ++edge)
                    if (open[edge]) place_wall(mesh, mesh_number, triangle, edge, visit);
            }
        }
    }
    bool is_open(gpr mesh, gpr triangle, int edge) const {
        if (int8_t(MEM_B(link_mark, triangle)) != has_link) return MEM_B(neighbours + edge, triangle) == 0;
        const gpr link = ADD32(item(MEM_W(links, mesh), MEM_H(link_number, triangle), link_bytes), edge * 4);
        wdc_require_guest_range(link, 2, 2);
        const int32_t other_mesh = MEM_H(0, link);
        if (other_mesh == -1) return true;
        return MEM_W(0, entry(rdram, ADD32(MEM_W(data, state), ground), other_mesh)) == 0; // not in this course
    }
    template <typename Visit>
    void place_wall(gpr mesh, int32_t mesh_number, gpr triangle, int edge, Visit visit) const {
        const int32_t ends[] = {MEM_HU(edge * 2, triangle), MEM_HU((edge + 1) % 3 * 2, triangle)};
        int32_t last_piece = -1, last_segment = -1;
        for (int32_t end : ends) {
            gpr place = ADD32(item(MEM_W(vertices, mesh), end, vertex_bytes), vertex_place);
            wdc_require_guest_range(place, 4, 2);
            if (MEM_HU(place_piece, place) == shared) {
                place = item(MEM_W(shared_places, mesh), MEM_HU(place_segment, place), 4);
                wdc_require_guest_range(place, 4, 2);
            }
            const int32_t piece_number = MEM_HU(place_piece, place), segment = MEM_HU(place_segment, place);
            const gpr piece = MEM_W(0, entry(rdram, ADD32(MEM_W(data, state), road), piece_number));
            if (piece == 0 || (piece_number == last_piece && segment == last_segment)) continue;
            last_piece = piece_number;
            last_segment = segment;
            const gpr at = ADD32(item(piece, segment, node_bytes), nodes);
            wdc_require_guest_range(at, node_bytes, 4);
            visit(at, mesh_number, ends[0], ends[1]);
        }
    }

    void count(gpr segment, int32_t mesh) const {
        const int32_t counts = MEM_HU(node_walls, segment);
        word(counts + count_walls) = word(counts + count_walls) + 1;
        if (word(counts + last_mesh) == mesh) return;
        word(counts + count_meshes) = word(counts + count_meshes) + 1;
        word(counts + last_mesh) = mesh;
    }
    // While it grows, a list ends with two negative numbers: how far back the
    // number of its last mesh is, seen from behind the first of them, and how
    // far back the list begins, seen from the second. Those of a mesh stay as
    // the end of its walls when the next mesh follows.
    void add(gpr segment, int32_t mesh, int32_t from, int32_t to) const {
        int32_t at = MEM_HU(node_walls, segment);
        const int32_t back = word(at);
        const int32_t to_mesh = back != 0 ? word(at - 1) : 0;
        if (back != 0 && word(at + to_mesh - 1) == mesh) {
            word(at - 1) = from;
            word(at) = to;
            word(at + 1) = to_mesh - 2;
            word(at + 2) = back - 2;
            at += 2;
        } else {
            word(at) = mesh;
            word(at + 1) = from;
            word(at + 2) = to;
            word(at + 3) = -3;
            word(at + 4) = back - 4;
            at += 4;
        }
        MEM_H(node_walls, segment) = at;
    }
};
}

// track_load_road_and_walls(road group, free memory, course): loads the course's road
// pieces, measures the lap and lists the walls beside every segment. Returns
// what is free then. The ground meshes must be loaded already.
extern "C" void track_load_road_and_walls(uint8_t* rdram, recomp_context* ctx) {
    constexpr Kind pieces{.files = road_files, .relocate = driving_line_link, .first = road_first,
        .table = 0x20, .table_count = 0x1C, .table_item = 2}; // the drawn sections beside the piece
    const gpr group = ctx->r4;
    const int32_t at = ctx->r5, number = ctx->r6;
    wdc_require_guest_range(group, road_files + 4, 4);
    const Frame frame(rdram, ctx, 0xC8);
    int32_t free = load_objects(rdram, frame, group, at, number, pieces);
    frame.call(track_measure_lap, group);
    if (group == ADD32(MEM_W(data, state), road))
        if (const gpr first = MEM_W(road_first, group); first != 0) free = WallLists(rdram, frame, first, free, number).build();
    ctx->r2 = free;
}

// track_measure_lap(road group): measures the pieces of the road and gives each
// its distance from the start. Without a road the lap is 1 m long.
extern "C" void track_measure_lap(uint8_t* rdram, recomp_context* ctx) {
    const gpr group = ctx->r4;
    wdc_require_guest_range(group, road_length + 4, 4);
    const Frame frame(rdram, ctx, 0x28);
    const gpr first = MEM_W(road_first, group);
    if (first == 0) {
        store_float(rdram, group, road_length, 1.0f);
        return;
    }
    float length = 0.0f;
    gpr piece = first;
    do {
        wdc_require_guest_range(piece, nodes, 4);
        frame.call(driving_line_measure_piece, piece);
        store_float(rdram, piece, piece_start, length);
        length += load_float(rdram, piece, piece_length);
        piece = MEM_W(next, piece);
    } while (piece != first);
    store_float(rdram, group, road_length, length);
}
