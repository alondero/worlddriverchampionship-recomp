#include "guest_call.h"
#include "guest_memory.h"

#include <initializer_list>

extern "C" {
void triangle_contains_point_from_above(uint8_t*, recomp_context*); // point, three corners: whether it is inside, seen from above
void vec3_copy(uint8_t*, recomp_context*); // out, vector: copy
void vec3_dot(uint8_t*, recomp_context*); // vector, vector: dot product, f0
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void vec3_cross(uint8_t*, recomp_context*); // out, vector, vector: cross product
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void vec2_copy(uint8_t*, recomp_context*); // out, vector: copy x and y
void vec2_add_scaled(uint8_t*, recomp_context*); // out, a, b, factor: a + b * factor, x and y
void vec2_subtract(uint8_t*, recomp_context*); // out, vector, vector: x and y difference
void vec2_dot(uint8_t*, recomp_context*); // vector, vector: dot product of x and y, f0
void vec2_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize x and y
void vec2_turn_left(uint8_t*, recomp_context*); // out, vector: turn x and y 90 degrees left
void ground_probe_forget_triangle(uint8_t*, recomp_context*); // ground probe: no triangle, search from the start
void ground_probe_reset(uint8_t*, recomp_context*); // ground probe: reset
}

// Finds the track triangle under a moving point. A probe remembers its triangle
// and crosses that triangle's edges as the point moves; when this fails it
// searches the track. Metres, float32, z up. Game thread.
namespace {
using namespace wdc::guest;

// A probe. src/game_car_motion.cpp keeps one in each car.
constexpr int triangle_field = 0x00, section_field = 0x04;   // u32, both 0 without ground
constexpr int next_triangle = 0x08, next_section = 0x0C;     // s32, where a spread search goes on
constexpr int search_at_once = 0x10;                         // s32: 0 spreads a search over several calls
constexpr int corners = 0x14;                                // float32[3][3]
constexpr int edges = 0x38, inward = 0x50;                   // float32[3][2]: unit edge from each corner, and its left
constexpr int height = 0x68;                                 // the point's, over the ground, plus `reach`
constexpr int normal = 0x6C, ground = 0x78;                  // float32[3]
constexpr int probe_bytes = 0x84;

// The sections of a track, and one of them. A triangle is u16[3] vertices,
// counter-clockwise from above, and what lies across its three edges: s8[3]
// distances to triangles of the same section, or the number of an entry of
// `links`, s16[3][2] sections and triangles. 0 and -1 mean nothing.
constexpr int sections = 0x0, section_count = 0x4;
constexpr int triangles = 0x0, triangle_count = 0x4, vertices = 0x8, links = 0x10;
constexpr int triangle_bytes = 10, vertex_bytes = 0x14, link_bytes = 12;
constexpr int neighbours = 0x6, link_number = 0x6, link_mark = 0x8;
constexpr int8_t has_link = -0x80;

constexpr gpr unlimited = address(0x8009A440);               // float32 1e8
constexpr float reach = 1.5f;                                // how far above the point ground may be
constexpr int most_crossings = 6, triangles_per_call = 512;

struct Search {
    uint8_t* rdram;
    const Frame& frame;
    gpr track, probe, from, to;

    // On the stack: the section being looked at, and its vertices.
    gpr section = frame.local(0xC8), points = frame.local(0xD0);
    // The nearest ground so far, with its place and normal on the stack.
    struct Hit { int32_t triangle, of_section; float height; gpr ground, normal; };
    Hit above{0, 0, 0, frame.local(0x128), frame.local(0x140)}, below{0, 0, 0, frame.local(0x134), frame.local(0x14C)};

    gpr get(int field) const { return MEM_W(field, probe); }
    void set(int field, int32_t value) const { MEM_W(field, probe) = value; }
    void set_triangle(gpr triangle, gpr of_section) const { set(triangle_field, triangle); set(section_field, of_section); }
    gpr corner(int i) const { return ADD32(probe, corners + i * 12); }
    gpr edge(int i) const { return ADD32(probe, edges + i * 8); }
    gpr left_of(int i) const { return ADD32(probe, inward + i * 8); }
    gpr vertex(gpr triangle, int i) const {
        return ADD32(MEM_W(0, points), MEM_HU(i * 2, triangle) * vertex_bytes);
    }
    void enter(gpr next) const {
        MEM_W(0, section) = next;
        MEM_W(0, points) = MEM_W(vertices, next);
    }
    bool inside(gpr triangle) const {
        return frame.call(triangle_contains_point_from_above, to, vertex(triangle, 0), vertex(triangle, 1), vertex(triangle, 2)) != 0;
    }
    void measure() const {
        for (int i = 0; i < 3; ++i) {
            const gpr triangle = get(triangle_field);
            frame.call(vec2_subtract, edge(i), vertex(triangle, (i + 1) % 3), vertex(triangle, i));
            frame.call(vec2_normalize_in_place, edge(i));
            frame.call(vec2_turn_left, left_of(i), edge(i));
            frame.call(vec3_copy, corner(i), vertex(get(triangle_field), i));
        }
    }

    // The edge by which the way to the new place leaves the triangle, or -1.
    int way_out() const {
        const gpr start = frame.local(0xAC), direction = frame.local(0x94), offset = frame.local(0x11C),
            crossing = frame.local(0xA0);
        frame.call(vec2_copy, start, from);
        frame.call(vec2_subtract, direction, to, start);
        frame.call(vec2_normalize_in_place, direction);
        const auto is_left = [&](int side, int of_corner) {
            frame.call(vec2_subtract, offset, crossing, corner(of_corner));
            return frame.call_float(vec2_dot, offset, left_of(side)) >= 0.0f;
        };
        for (int i = 0; i < 3; ++i) {
            const float approach = frame.call_float(vec2_dot, direction, left_of(i));
            if (!(approach < 0.0f)) continue;
            frame.call(vec2_subtract, offset, corner(i), start);
            const float distance = frame.call_float(vec2_dot, offset, left_of(i));
            frame.call(vec2_add_scaled, crossing, start, direction, distance / approach);
            const int next = (i + 1) % 3, previous = (i + 2) % 3;
            if (is_left(next, next) && is_left(previous, i)) return i;
        }
        return -1;
    }
    bool cross(int i) {
        const gpr triangle = get(triangle_field);
        if (int8_t(MEM_B(link_mark, triangle)) != has_link) {
            const int32_t distance = MEM_B(neighbours + i, triangle);
            if (distance == 0) return false;
            set(triangle_field, ADD32(triangle, distance * triangle_bytes));
            return true;
        }
        const gpr link = ADD32(MEM_W(links, get(section_field)), MEM_H(link_number, triangle) * link_bytes + i * 4);
        const int32_t number = MEM_H(0, link);
        const gpr next = number == -1 ? 0 : gpr(MEM_W(0, ADD32(MEM_W(sections, track), number * 4)));
        if (next == 0) {
            set_triangle(0, 0);
            return false;
        }
        const int32_t index = MEM_H(2, link);
        enter(next);
        set_triangle(ADD32(MEM_W(triangles, next), index * triangle_bytes), next);
        return true;
    }
    // Whether the probe's triangle, or one a few edges away, is the one.
    bool follow() {
        if (get(triangle_field) == 0) return false;
        enter(get(section_field));
        if (inside(get(triangle_field))) return true;
        for (int crossings = 0; crossings < most_crossings; ++crossings) {
            const int out = way_out();
            if (out < 0 || !cross(out)) return false;
            if (inside(get(triangle_field))) return true;
            measure();
        }
        return false;
    }

    // Records the ground of a triangle that the point is over. Not that of a
    // ceiling. False when it is one.
    bool test(gpr triangle) {
        const gpr first = vertex(triangle, 0);
        const gpr side = frame.local(0xF4), other_side = frame.local(0xE8), up = frame.local(0x100),
            offset = frame.local(0x11C), place = frame.local(0x110);
        frame.call(vec3_subtract, side, vertex(triangle, 1), first);
        frame.call(vec3_subtract, other_side, vertex(triangle, 2), first);
        frame.call(vec3_cross, up, side, other_side);
        if (load_float(rdram, up, 8) <= 0.0f) return false;
        frame.call(vec3_normalize_in_place, up);
        frame.call(vec3_subtract, offset, first, to);
        frame.call(vec3_copy, place, to);
        const float fall = frame.call_float(vec3_dot, offset, up);
        const float z = load_float(rdram, place, 8) + fall / load_float(rdram, up, 8);
        store_float(rdram, place, 8, z);
        const float over = load_float(rdram, to, 8) + reach - z;
        const auto take = [&](Hit& hit, float value) {
            hit.triangle = triangle;
            hit.of_section = MEM_W(0, section);
            hit.height = value;
            frame.call(vec3_copy, hit.ground, place);
            frame.call(vec3_copy, hit.normal, up);
        };
        if (over >= 0.0f && over < above.height) take(above, over);
        // Meant for ground overhead when there is none below, but it asks for more
        // than 1e8 and for less than 0, so it is never taken.
        if (const float under = over - reach; under <= 0.0f && below.height < under) take(below, under);
        return true;
    }

    // Tests every triangle of the track, or the next 512 of them.
    void search() {
        const auto at_once = [&] { return get(search_at_once) != 0; };
        if (at_once()) {
            set(next_triangle, 0);
            set(next_section, 0);
        }
        int examined = 0;
        for (int32_t number = get(next_section);; ++number, set(next_triangle, 0)) {
            if (number >= int32_t(MEM_W(section_count, track))) {
                if (at_once()) return;
                number = 0;
                set(next_triangle, 0);
            }
            const gpr current = MEM_W(0, ADD32(MEM_W(sections, track), uint32_t(number) * 4));
            if (current == 0) continue;
            const gpr first = MEM_W(triangles, current);
            const gpr end = ADD32(first, uint32_t(MEM_W(triangle_count, current)) * triangle_bytes);
            gpr triangle = ADD32(first, uint32_t(get(next_triangle)) * triangle_bytes);
            if (triangle == end) continue;
            enter(current);
            for (; triangle != end; triangle = ADD32(triangle, triangle_bytes)) {
                if (inside(triangle)) test(triangle);
                if (at_once() || ++examined < triangles_per_call) continue;
                set(next_section, number);
                set(next_triangle, int32_t(uint32_t(triangle) - uint32_t(MEM_W(triangles, MEM_W(0, section)))) / triangle_bytes);
                return;
            }
        }
    }
    bool found() const { return above.triangle != 0 || below.triangle != 0; }
};
}

// ground_probe_forget_triangle(probe): on no triangle; a spread search starts over.
extern "C" void ground_probe_forget_triangle(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, probe_bytes, 4);
    for (int field : {triangle_field, section_field, next_triangle, next_section}) MEM_W(field, ctx->r4) = 0;
}

// ground_probe_reset(probe): resets it. It then searches the whole track at once.
extern "C" void ground_probe_reset(uint8_t* rdram, recomp_context* ctx) {
    const gpr probe = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(ground_probe_forget_triangle, probe);
    MEM_W(search_at_once, probe) = 1;
}

// ground_probe_reset_car(probe): the same, for a car that is put on the grid.
extern "C" void ground_probe_reset_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr probe = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(ground_probe_reset, probe);
}

// ground_probe_follow(track sections, probe, from, to): moves the probe between
// two points, float32[3], and fills in the triangle there, the ground under the
// new point, its normal and the height over it. Of several grounds the highest
// one that is at most 1.5 metres above the point counts. A probe that finds none
// keeps its old height and normal.
extern "C" void ground_probe_follow(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4, probe = ctx->r5, from = ctx->r6, to = ctx->r7;
    wdc_require_guest_range(probe, probe_bytes, 4);
    const Frame frame(rdram, ctx, 0x160);
    Search search{rdram, frame, track, probe, from, to};
    search.above.height = search.below.height = load_float(rdram, unlimited);
    if (search.follow()) search.test(search.get(triangle_field));
    if (!search.found()) search.search();

    if (!search.found()) {
        search.set_triangle(0, 0);
        return;
    }
    const Search::Hit& hit = search.above.triangle != 0 ? search.above : search.below;
    search.set_triangle(hit.triangle, hit.of_section);
    store_float(rdram, probe, height, hit.height);
    frame.call(vec3_copy, ADD32(probe, ground), hit.ground);
    frame.call(vec3_copy, ADD32(probe, normal), hit.normal);
    search.enter(search.get(section_field));
    search.measure();
}
