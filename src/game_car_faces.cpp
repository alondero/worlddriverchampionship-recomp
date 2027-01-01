#include "game_car_parts.h"
#include "game_visibility.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include <initializer_list>

// Turns the faces of a car's part into packets for the BOSS microcode. Those
// turned away or beyond one side of the view are left out. Game thread.
namespace {
using namespace wdc::parts;

// In a car, a polygon's texture coordinates are s8[4][2] texels of its own.
constexpr int corner_s = polygon::corner_texture, corner_t = corner_s + 1, texture_place_bytes = 2;

struct Corner {
    gpr point;
    int32_t x, y;
};

struct Faces {
    uint8_t* rdram;
    gpr points, fog, end, memory;
    bool full = false; // then the port leaves out the other faces
    const bool small = wdc::visibility::small_car_faces();
    int32_t lists[3];

    Faces(uint8_t* rdram, gpr job)
        : rdram(rdram), points(MEM_W(job_points, job)), fog(MEM_W(job_fog, job)), end(MEM_W(job_end, job)),
          memory(MEM_W(job_memory, job)) {
        for (int i = 0; i < 3; ++i) lists[i] = MEM_W(job_lists + i * 4, job);
    }

    Corner corner(int32_t number) const {
        const gpr at = ADD32(points, number * point_bytes);
        wdc_require_guest_range(at, point_bytes, 4);
        return {at, MEM_H(polygon::screen_x, at), MEM_H(polygon::screen_y, at)};
    }
    // Whether a triangle faces the camera, is not beyond one side of the view and
    // has more than four square quarter pixels, or any with more detail or distance.
    bool shown(const Corner& a, const Corner& b, const Corner& c) const {
        const auto beyond = [&](const Corner& corner) { return MEM_BU(polygon::outside, corner.point); };
        if (beyond(a) & beyond(b) & beyond(c)) return false;
        return polygon::shows(rdram, a.point, b.point, c.point, globals::polygon_winding(rdram), -8, polygon::tiny_faces(small));
    }

    void add(gpr face, const Corner (&corners)[4], std::initializer_list<int> order) {
        const int corners_drawn = int(order.size());
        full = full || !polygon::packet_fits(rdram, memory, polygon::packet_bytes(corners_drawn) + car_closing_bytes);
        if (full) return;
        memory = ADD32(memory, -polygon::packet_bytes(corners_drawn));
        wdc_require_guest_range(memory, polygon::packet_bytes(corners_drawn), 8);
        gpr vertex = ADD32(memory, polygon::packet_vertices);
        for (int i : order) {
            const Corner& from = corners[i];
            const int32_t s = MEM_B(corner_s + i * texture_place_bytes, face), t = MEM_B(corner_t + i * texture_place_bytes, face);
            MEM_H(polygon::screen_x, vertex) = from.x;
            MEM_H(polygon::screen_y, vertex) = from.y;
            MEM_W(polygon::vertex_color, vertex) = fog;
            MEM_W(polygon::vertex_texture, vertex) = uint32_t(s) << 20 | (uint32_t(t) << 4 & 0xFFFF);
            MEM_W(polygon::vertex_reciprocal, vertex) = MEM_W(polygon::reciprocal, from.point);
            vertex = ADD32(vertex, polygon::vertex_bytes);
        }
        MEM_W(polygon::packet_next, end) = polygon::link(memory, corners_drawn == 4 ? polygon::two_triangles : polygon::one_triangle);
        end = memory;
        for (int i = 0; i < 3; ++i) MEM_W(polygon::packet_lists + i * 4, memory) = lists[i];
    }

    void add_shown(gpr face) {
        const int32_t last = MEM_H(polygon::fourth_point, face);
        Corner corners[4];
        for (int i = 0; i < 3; ++i) corners[i] = corner(MEM_HU(polygon::corner_point + i * 2, face));
        const bool first = shown(corners[0], corners[1], corners[2]);
        bool second = false;
        if (last >= 0) {
            corners[3] = corner(last);
            second = shown(corners[0], corners[2], corners[3]);
        }
        if (first && second) add(face, corners, {1, 0, 2, 3});
        else if (first) add(face, corners, {0, 1, 2});
        else if (second) add(face, corners, {0, 2, 3});
    }
};

void add_faces(uint8_t* rdram, gpr job, gpr face, gpr end) {
    wdc_require_guest_range(job, job_bytes, 4);
    Faces faces(rdram, job);
    do {
        wdc_require_guest_range(face, polygon::polygon_bytes, 4);
        faces.add_shown(face);
        face = ADD32(face, polygon::polygon_bytes);
    } while (face != end && !faces.full);
    MEM_W(job_end, job) = faces.end;
    MEM_W(job_memory, job) = faces.memory;
}
}

// car_faces_to_packets(job): adds the packets of a job's faces to its chain.
extern "C" void car_faces_to_packets(uint8_t* rdram, recomp_context* ctx) {
    const gpr job = ctx->r4;
    const gpr first = MEM_W(job_faces, job), end = MEM_W(job_faces_end, job);
    if (first != end) add_faces(rdram, job, first, end);
}

// car_faces_loop(job; first face in t5, end in t6): the loop of
// car_faces_to_packets, which jumps into it. At least one face.
extern "C" void car_faces_loop(uint8_t* rdram, recomp_context* ctx) {
    add_faces(rdram, ctx->r4, gpr(ctx->r13), gpr(ctx->r14));
}
