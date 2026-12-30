// The polygon insertion and the clipper, both recovered, in a frame whose memory
// runs out: packets must stay above the command list, and all that fits must be
// what a roomy frame gets. Needs no ROM.
#undef NDEBUG
#include "guest_globals.h"
#include "guest_texts.h"
#include "game_polygons.h"
#include "game_visibility.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

extern "C" {
void polygon_set_guard_band(uint8_t*, recomp_context*); // viewport: sets the guard band
void polygon_sort_into_buckets(uint8_t*, recomp_context*);
void polygon_cut_edge_left_right(uint8_t*, recomp_context*); // cut at the left or right
void polygon_cut_edge_top_bottom(uint8_t*, recomp_context*); // cut at the top or bottom
void polygon_cut_edge_near(uint8_t*, recomp_context*); // cut near the eye
void do_break(uint32_t) { std::abort(); }
recomp_func_t* get_function(int32_t at) {
    switch (uint32_t(at)) {
    case 0x8002682C: return polygon_cut_edge_left_right;
    case 0x800269FC: return polygon_cut_edge_top_bottom;
    case 0x80026C1C: return polygon_cut_edge_near;
    }
    std::abort();
}
int complaints = 0;
void sdk_rmonPrintf_empty(uint8_t*, recomp_context* ctx) { assert(ctx->r4 == rom_text::allocated_some_polygons_too_far_back_draw_2); ++complaints; }
void cache_claim_six_lines(uint8_t*, recomp_context*) {}
#define UNREACHED(name) void name(uint8_t*, recomp_context*) { std::abort(); }
UNREACHED(memory_copy) UNREACHED(rsp_wait_job) UNREACHED(packet_append_lists_to_bucket) UNREACHED(glow_place) UNREACHED(draw_memory_display_list)
}

namespace {
using namespace wdc::polygon;
constexpr uint32_t start = 0x80200000, top = 0x80220000; // the frame's memory
constexpr gpr draw_record = address(0x80100000), model_field = draw_record + 0x20, model = draw_record + 0x40;
constexpr gpr polygons = address(0x80101000), points = address(0x80102000), colors = address(0x80103000);
constexpr gpr materials = address(0x80104000), tails = address(0x80105000), view = address(0x80106000);
constexpr int polygon_count = 24, last_bucket = 1000;

std::vector<uint8_t> roomy(0x800000), tight(0x800000);

// Quads and triangles in turn; every third one crosses the right edge of the
// guard band, so that the clipper makes its packets.
void prepare(uint8_t* rdram, uint32_t commands) {
    constexpr uint32_t planes[][3] = {{0x04000004, 0x180, 0x80026C1C}, {0x02000000, 0x180, 0x800269FC},
        {0x10000000, 0x180, 0x8002682C}, {0x01000500, 0x180, 0x8002682C}, {0x20000320, 0x180, 0x800269FC}};
    for (int i = 0; i < 5; ++i) for (int word = 0; word < 3; ++word) MEM_W(i * 12 + word * 4, address(0x8007EF04)) = planes[i][word];
    MEM_H(0, view) = 640; MEM_H(2, view) = -480; MEM_H(8, view) = 640; MEM_H(10, view) = 480;
    MEM_W(0, address(0x8007ED60)) = int32_t(view);
    MEM_W(0, address(0x8007ED64)) = 1 << 16;
    recomp_context ctx{};
    ctx.r4 = view;
    ctx.r29 = address(0x80700000);
    polygon_set_guard_band(rdram, &ctx);

    MEM_W(layout::ModelDraw::model, draw_record) = int32_t(model_field);
    MEM_W(layout::ModelDraw::points, draw_record) = int32_t(points);
    MEM_W(0, model_field) = int32_t(model);
    MEM_W(model_polygons, model) = int32_t(polygons);
    MEM_W(model_polygon_count, model) = polygon_count;
    MEM_W(model_textures, model) = MEM_W(model_colors, model) = int32_t(colors);
    for (int i = 0; i < 3; ++i) MEM_W(i * 4, materials) = int32_t(materials + 0x40);
    for (int i = 0; i <= last_bucket; ++i) MEM_W(i * 4, tails) = int32_t(tails + 0x4000 + i * 4);
    for (int i = 0; i < polygon_count; ++i) {
        const gpr polygon = polygons + i * polygon_bytes;
        const bool crosses = i % 3 == 2;
        for (int corner = 0; corner < 4; ++corner) {
            const gpr point = points + (i * 4 + corner) * point_bytes;
            const int right = corner == 1 || corner == 2, low = corner >= 2;
            MEM_H(screen_x, point) = right ? (crosses ? 4000 : 800) : 400;
            MEM_H(screen_y, point) = low ? 800 : 400;
            MEM_H(view_x, point) = right ? (crosses ? 1680 : 80) : -120;
            MEM_H(view_y, point) = low ? -213 : 53;
            MEM_B(outside, point) = crosses && right ? 1 : 0;
            MEM_H(depth, point) = 320;
            MEM_W(reciprocal, point) = 1000 + i;
            MEM_H(corner_point + corner * 2, polygon) = corner == 3 && i % 2 ? -1 : i * 4 + corner;
        }
    }
    // Which way round is visible depends on the view; try the other in mirrors.
    MEM_W(0, globals::polygon_winding) = -1;
    MEM_W(0, globals::use_fog_alpha) = 1;
    MEM_W(0, globals::packet_cursor) = top;
    MEM_W(0, globals::frame_commands) = commands;
    for (uint32_t at = start - 0x1000; at < top; at += 4) MEM_W(0, address(at)) = 0x5A5A5A5A;
}
uint32_t insert(uint8_t* rdram) {
    recomp_context ctx{};
    ctx.r4 = draw_record; ctx.r5 = tails; ctx.r6 = last_bucket; ctx.r7 = materials;
    ctx.r29 = address(0x80700000);
    complaints = 0;
    polygon_sort_into_buckets(rdram, &ctx);
    return MEM_W(0, globals::packet_cursor);
}

// One quad, a lamp's side at some distance, and how many of its corners get
// drawn. View units are 1/32 metre and `scale` makes quarter pixels of them.
// Its points are those that polygon_sort_into_buckets gets: rounded, so that the size and
// even the turn of a small face are uncertain in quarter pixels.
int lamp_vertices(int away, bool toward, bool mirror, int half_width = 8) {
    uint8_t* rdram = tight.data();
    prepare(rdram, start);
    MEM_W(model_polygon_count, model) = 1;
    MEM_H(corner_point + 6, polygons) = 3;
    MEM_W(0, globals::polygon_winding) = mirror ? -1 : 0;
    for (int corner = 0; corner < 4; ++corner) {
        const gpr point = points + corner * point_bytes;
        // Up on screen is less y, up in the view is more.
        const bool right = (corner == 1 || corner == 2) == toward, low = corner < 2;
        const int x = 300 + (right ? half_width : -half_width), y = 200 + (low ? -11 : 11);
        MEM_H(view_x, point) = x;
        MEM_H(view_y, point) = y;
        MEM_H(depth, point) = std::min(away * 32, 0x7FFF);
        MEM_B(outside, point) = 0;
        const auto quarters = [&](double value) { return int(std::floor(value)); };
        MEM_H(screen_x, point) = quarters((mirror ? -640.0 : 640.0) * x / (away * 32)) + 640;
        MEM_H(screen_y, point) = quarters(-480.0 * y / (away * 32)) + 480;
    }
    const int bytes = int(top - insert(rdram));
    return bytes == 0 ? 0 : (bytes - packet_vertices) / vertex_bytes;
}
void small_faces() {
    using wdc::visibility::configure;
    for (bool mirror : {false, true}) {
        configure(false, false, 1);
        assert(lamp_vertices(20, true, mirror) == 4);
        assert(lamp_vertices(110, true, mirror) == 0); // the ROM leaves it out
        struct { bool cars, track; int distance; } enhanced[] = {{false, false, 2}, {false, false, 16}, {false, true, 1}};
        for (const auto& choice : enhanced) {
            configure(choice.cars, choice.track, choice.distance);
            for (int away : {20, 110}) {
                assert(lamp_vertices(away, true, mirror) == 4);
                assert(lamp_vertices(away, false, mirror) == 0); // turned away
            }
            assert(lamp_vertices(110, true, mirror, 0) == 0); // seen from its edge
            assert(lamp_vertices(1024, true, mirror) == 0);   // too far for its depth to be known
        }
        configure(true, false, 1); // cars alone
        assert(lamp_vertices(110, true, mirror) == 0);
    }
    configure(false, false, 1);
    std::cout << "small faces are drawn with more distance or detail only\n";
}
}

int main() {
    small_faces();
    prepare(roomy.data(), start);
    const uint32_t lowest = insert(roomy.data());
    assert(complaints == 0 && lowest > start);
    // More packets than polygons: some were clipped into several.
    const int needed = int(top - lowest);
    assert(needed > polygon_count * packet_bytes(3));

    int partial = 0;
    for (int room = 0; room <= needed + 0x20; room += 8) { // beside what later drawing needs
        const uint32_t commands = top - uint32_t(room) - after_scenes;
        uint8_t* rdram = tight.data();
        prepare(rdram, commands);
        const uint32_t cursor = insert(rdram);
        assert(cursor > commands + after_scenes || (cursor == top && room == 0));
        assert((complaints != 0) == (room <= needed));
        assert(cursor >= lowest && (room <= needed || cursor == lowest));
        for (uint32_t at = start - 0x1000; at < cursor; at += 4) assert(uint32_t(MEM_W(0, address(at))) == 0x5A5A5A5A);
        // Links differ where a chain ends early; the rest of a packet does not.
        for (uint32_t at = cursor; at < top; at += 4) {
            const uint32_t got = MEM_W(0, address(at));
            rdram = roomy.data();
            const uint32_t want = MEM_W(0, address(at));
            rdram = tight.data();
            assert(got == want || got == packet_link);
        }
        partial += cursor != top && cursor != lowest;
    }
    assert(partial > 0);
    std::cout << needed << " bytes of packets: " << partial << " partly filled frames kept their command lists\n";
}
