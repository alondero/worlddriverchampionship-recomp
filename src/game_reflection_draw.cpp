#include "game_car_parts.h"
#include "game_visibility.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include <algorithm>
#include <initializer_list>

// A car's reflections: its body once more, over itself, with a picture of the
// surroundings. Where a corner looks in the picture depends on its normal and,
// less, on where it is on screen. Game thread.
namespace {
using namespace wdc::polygon;

// What the RSP makes of a normal: s16 s, t.
constexpr int reflection_bytes = 4;
constexpr int32_t middle = 0x200; // for a component of 0; one of 1 adds 0x100

// The arc sine in four straight pieces, one for each quarter of a right angle or
// 22.5 degrees, which becomes 230. `x` is 256 times the sine; a negative one
// stays on the first piece.
int32_t arc_sine(int32_t x) {
    if (x < 97) return x * 0x260 >> 8;
    if (x < 181) return (x * 0x2BE - 0x23A6) >> 8;
    if (x < 236) return (x * 0x430 - 0x12950) >> 8;
    return (x * 0xB85 - 0x7EB70) >> 8;
}

// The record car_make_packets fills in for each part, at car_face_job. The other
// fields are in src/game_car_parts.h.
constexpr int job_last_packet = 0x08;
constexpr int job_lists = 0x0C;                      // u32[3], display lists
constexpr int job_polygons = 0x18, job_polygons_end = 0x1C;
constexpr int job_cursor = 0x20;                     // packets go below it
constexpr int job_reflections = 0x24, job_points = 0x28;
constexpr int job_center = 0x2C;                     // s32[2], added to screen x and y: minus the view's center
constexpr int job_inverse_scale = 0x34;              // s32[2], 16.16

constexpr int32_t horizon = 0x733;                   // t of a level normal at the view's center
constexpr int32_t picture_top = 0x8C0;               // a polygon with no t beyond it is left out

struct Reflections {
    uint8_t* rdram;
    gpr last, cursor, coordinates, points;
    int32_t lists[3], center_x, center_y, inverse_x, inverse_y;
    bool full = false; // then the port leaves out the other reflections
    const bool small = wdc::visibility::small_car_faces();

    Reflections(uint8_t* rdram, gpr job)
        : rdram(rdram), last(MEM_W(job_last_packet, job)), cursor(MEM_W(job_cursor, job)),
          coordinates(MEM_W(job_reflections, job)), points(MEM_W(job_points, job)),
          center_x(MEM_W(job_center, job)), center_y(MEM_W(job_center + 4, job)),
          inverse_x(MEM_W(job_inverse_scale, job)), inverse_y(MEM_W(job_inverse_scale + 4, job)) {
        for (int i = 0; i < 3; ++i) lists[i] = MEM_W(job_lists + i * 4, job);
    }

    struct Corner {
        gpr point;
        int32_t x, y;
    };
    Corner corner(int32_t number) const {
        const gpr at = ADD32(points, number * point_bytes);
        return {at, MEM_H(screen_x, at), MEM_H(screen_y, at)};
    }
    // Whether a triangle faces the viewer and is not beyond one edge of the view.
    bool shown(const Corner& a, const Corner& b, const Corner& c) const {
        if (MEM_BU(outside, a.point) & MEM_BU(outside, b.point) & MEM_BU(outside, c.point)) return false;
        return shows(rdram, a.point, b.point, c.point, globals::polygon_winding(rdram), -8, small);
    }

    // A polygon that would show only the picture's top leaves its vertices in
    // memory, but they are not linked and the next packet replaces them. No
    // vertex gets a color.
    void add(gpr polygon, const Corner (&corners)[4], std::initializer_list<int> strip) {
        const int bytes = packet_bytes(int(strip.size()));
        full = full || !packet_fits(rdram, cursor, bytes + wdc::parts::car_closing_bytes);
        if (full) return;
        const gpr packet = ADD32(cursor, -bytes);
        bool visible = false;
        for (int number = 0; number < 4; ++number) { // the ROM's order
            const auto place = std::find(strip.begin(), strip.end(), number);
            if (place == strip.end()) continue;
            const gpr vertex = ADD32(packet, packet_vertices + int(place - strip.begin()) * vertex_bytes);
            const Corner& from = corners[number];
            const gpr reflection = ADD32(coordinates, MEM_HU(corner_color + number * 2, polygon) * reflection_bytes);
            const int32_t depth_bits = MEM_W(reciprocal, from.point);
            MEM_H(screen_x, vertex) = from.x;
            MEM_H(screen_y, vertex) = from.y;
            MEM_H(vertex_texture, vertex) = (int32_t(uint32_t(from.x + center_x) * uint32_t(inverse_x)) >> 6) + MEM_H(0, reflection) * 4;
            const int32_t t = (int32_t(uint32_t(from.y + center_y) * uint32_t(inverse_y)) >> 7) + horizon + MEM_H(2, reflection) * 2;
            MEM_H(vertex_texture + 2, vertex) = t;
            MEM_W(vertex_reciprocal, vertex) = depth_bits;
            visible |= t > picture_top;
        }
        if (!visible) return;
        MEM_W(0, last) = link(packet, strip.size() == 4 ? two_triangles : one_triangle);
        for (int i = 0; i < 3; ++i) MEM_W(packet_lists + i * 4, packet) = lists[i];
        cursor = last = packet;
    }

    void add_shown(gpr polygon) {
        const int32_t fourth = MEM_H(corner_point + 6, polygon);
        Corner corners[4];
        for (int i = 0; i < 3; ++i) corners[i] = corner(MEM_HU(corner_point + i * 2, polygon));
        const bool first = shown(corners[0], corners[1], corners[2]);
        bool second = false;
        if (fourth >= 0) {
            corners[3] = corner(fourth);
            second = shown(corners[0], corners[2], corners[3]);
        }
        if (first && second) add(polygon, corners, {1, 0, 2, 3});
        else if (first) add(polygon, corners, {0, 1, 2});
        else if (second) add(polygon, corners, {0, 2, 3});
    }
};

// At least one polygon.
void add_reflections(uint8_t* rdram, gpr job, gpr polygon, gpr end) {
    Reflections reflections(rdram, job);
    do {
        reflections.add_shown(polygon);
        polygon = ADD32(polygon, polygon_bytes);
    } while (polygon != end && !reflections.full);
    MEM_W(job_last_packet, job) = int32_t(reflections.last);
    MEM_W(job_cursor, job) = int32_t(reflections.cursor);
}
}

// reflection_normals_to_angles(draw): turns what the RSP made of a model's normals into
// angles: s is only centered on 0, t becomes the elevation.
extern "C" void reflection_normals_to_angles(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4;
    gpr reflection = MEM_W(draw_reflections, draw);
    const gpr end = ADD32(reflection, uint32_t(MEM_W(model_normal_count, model_of(rdram, draw))) * reflection_bytes);
    for (; uint32_t(reflection) < uint32_t(end); reflection = ADD32(reflection, reflection_bytes)) {
        const int32_t s = MEM_H(0, reflection) - middle, t = arc_sine(MEM_H(2, reflection) - middle);
        MEM_H(0, reflection) = s;
        MEM_H(2, reflection) = t;
    }
}

// reflection_add_job(job): adds the reflections of a job's polygons to its chain
// of packets.
extern "C" void reflection_add_job(uint8_t* rdram, recomp_context* ctx) {
    const gpr job = ctx->r4;
    const gpr first = MEM_W(job_polygons, job), end = MEM_W(job_polygons_end, job);
    if (first != end) add_reflections(rdram, job, first, end);
}

// reflection_add_loop(job; first polygon in t5, end in t6): the loop of
// reflection_add_job, which runs on into it. At least one polygon.
extern "C" void reflection_add_loop(uint8_t* rdram, recomp_context* ctx) {
    add_reflections(rdram, ctx->r4, gpr(ctx->r13), gpr(ctx->r14));
}
