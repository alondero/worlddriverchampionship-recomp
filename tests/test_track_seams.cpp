// The joins of the track's surface: which edges belong together, and that two
// sections whose points were rounded apart leave no slit between them once they
// are drawn. Needs no ROM.
#undef NDEBUG
#include "game_polygons.h"
#include "game_track.h"
#include "game_track_seams.h"
#include "guest_globals.h"
#include "track_joins.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <vector>

extern "C" {
void polygon_sort_into_buckets(uint8_t*, recomp_context*);
void track_section_draw_with_props(uint8_t*, recomp_context*); // section, node's draw: draws a track section
void polygon_clip_and_add(uint8_t*, recomp_context*) { std::abort(); } // everything here is in the view
#define UNREACHED(name) void name(uint8_t*, recomp_context*) { std::abort(); }
UNREACHED(rsp_wait_job) UNREACHED(packet_append_lists_to_bucket) UNREACHED(glow_place) UNREACHED(draw_memory_display_list) UNREACHED(sdk_rmonPrintf_empty)
}

namespace {
namespace joins = wdc::track_joins;
using namespace wdc::polygon;
using layout::Model, layout::ModelDraw, layout::SectionContent;
using wdc::track::Section;

size_t edges_of(const std::vector<joins::Section>& sections) { return joins::find(sections).edge_count; }

void finding() {
    const std::array<int, 4> quad{0, 1, 2, 3};
    const joins::Section wide{{{0, 0, 0}, {1000, 0, 0}, {1000, 900, 0}, {0, 900, 0}}, {quad}};
    // A whole side in common: two shared points and nothing to fill.
    auto found = joins::find({wide, {{{1000, 0, 0}, {0, 0, 0}, {0, -900, 0}, {1000, -900, 0}}, {quad}}});
    assert(found.place_count == 2 && found.edge_count == 0);
    assert(found.sections[0].shared.size() == 2 && found.sections[1].shared.size() == 2);

    // The neighbour's side has a point more, which rounding put one unit off it.
    const joins::Section halves{{{0, 0, 0}, {400, -1, 0}, {1000, 0, 0}, {1000, -900, 0}, {0, -900, 0}}, {{0, 4, 1, -1}, {1, 4, 3, -1}, {1, 3, 2, -1}}};
    found = joins::find({wide, halves});
    assert(found.edge_count == 1 && found.sections[0].edges.size() == 1);
    const auto& edge = found.sections[0].edges[0];
    assert(edge.polygon == 0 && edge.corner == 0 && edge.points.size() == 1);
    assert(edge.points[0].part > 0.39f && edge.points[0].part < 0.41f);

    // A face that is there twice, as one seen from both sides, joins as well.
    auto both = wide;
    both.polygons.push_back({3, 2, 1, 0});
    assert(edges_of({both, halves}) == 1);

    // A polygon that only touches the side with a corner has no join with it,
    // nor has one that runs beside it out of reach.
    assert(edges_of({wide, {{{400, 0, 0}, {300, -500, 0}, {500, -500, 0}}, {{0, 1, 2, -1}}}}) == 0);
    assert(edges_of({wide, {{{900, -4, 0}, {100, -4, 0}, {100, -900, 0}, {900, -900, 0}}, {quad}}}) == 0);
    // Polygons of another course are not there.
    auto other = halves;
    for (auto& polygon : other.polygons) polygon.fill(-1);
    assert(edges_of({wide, other}) == 0);
}

// Two sections of road in RDRAM with the points the RSP made of them.
constexpr gpr track_data = address(0x80100000), sections = address(0x80110000), memory = address(0x80120000);
constexpr gpr materials = address(0x80180000), tails = address(0x80190000), heads = address(0x801A0000);
constexpr uint32_t packets_top = 0x80240000, commands = 0x80200000;
constexpr int section_room = 0x4000, last_bucket = 1000;
constexpr int content = 0x0, draw = 0x20, model = 0x40, model_points = 0x100, polygons = 0x400, projected = 0x1000, looks = 0x3000;
std::vector<uint8_t> ram(0x800000);

struct Corner { joins::Point world; int x, y; }; // where it is on screen, quarter pixels
struct Mesh { std::vector<Corner> corners; std::vector<std::array<int, 4>> polygons; };

gpr part_of(int section, int offset) { return memory + section * section_room + offset; }

void place(const std::vector<Mesh>& meshes) {
    uint8_t* rdram = ram.data();
    std::fill(ram.begin(), ram.end(), uint8_t(0));
    MEM_W(0, globals::track) = int32_t(track_data);
    MEM_W(wdc::track::sections + wdc::track::first_section, track_data) = int32_t(sections);
    for (int s = 0; s < int(meshes.size()); ++s) {
        const gpr section = sections + s * Section::bytes;
        MEM_W(Section::next, section) = int32_t(sections + (s + 1) % int(meshes.size()) * Section::bytes);
        MEM_W(Section::model, section) = int32_t(part_of(s, model));
        const int origin = s * 32; // each section counts from its own place
        MEM_W(Section::position, section) = origin << 11;
        MEM_W(SectionContent::section, part_of(s, content)) = int32_t(section);
        MEM_W(SectionContent::draw, part_of(s, content)) = int32_t(part_of(s, draw));
        MEM_W(SectionContent::materials, part_of(s, content)) = int32_t(materials);
        MEM_W(SectionContent::drawn_detail, part_of(s, content)) = 0x100;
        MEM_W(ModelDraw::model, part_of(s, draw)) = int32_t(section + Section::model);
        MEM_W(ModelDraw::points, part_of(s, draw)) = int32_t(part_of(s, projected));
        MEM_W(Model::points, part_of(s, model)) = int32_t(part_of(s, model_points));
        MEM_W(Model::point_count, part_of(s, model)) = int32_t(meshes[s].corners.size());
        MEM_W(wdc::polygon::model_polygons, part_of(s, model)) = int32_t(part_of(s, polygons));
        MEM_W(model_polygon_count, part_of(s, model)) = int32_t(meshes[s].polygons.size());
        MEM_W(model_textures, part_of(s, model)) = MEM_W(model_colors, part_of(s, model)) = int32_t(part_of(s, looks));
        for (int i = 0; i < int(meshes[s].corners.size()); ++i) {
            const Corner& corner = meshes[s].corners[i];
            for (int axis = 0; axis < 3; ++axis) MEM_H(i * 6 + axis * 2, part_of(s, model_points)) = corner.world[axis] - (axis == 0 ? origin : 0);
            const gpr point = part_of(s, projected) + i * point_bytes;
            MEM_H(screen_x, point) = corner.x;
            MEM_H(screen_y, point) = corner.y;
            MEM_H(depth, point) = 320;
        }
        for (int p = 0; p < int(meshes[s].polygons.size()); ++p)
            for (int corner = 0; corner < 4; ++corner) MEM_H(p * polygon_bytes + corner_point + corner * 2, part_of(s, polygons)) = meshes[s].polygons[p][corner];
    }
    for (int i = 0; i < 3; ++i) MEM_W(i * 4, materials) = int32_t(materials + 0x40);
    for (int i = 0; i <= last_bucket; ++i) MEM_W(i * 4, tails) = int32_t(heads + i * 4);
    MEM_W(0, globals::bucket_tails) = int32_t(tails);
    MEM_W(0, globals::bucket_count) = last_bucket + 1;
    MEM_W(0, globals::use_fog_alpha) = 1;
    MEM_W(0, globals::packet_cursor) = int32_t(packets_top);
    MEM_W(0, globals::frame_commands) = int32_t(commands);
    MEM_W(0, globals::active_scene) = int32_t(globals::scenes.address);
    MEM_W(layout::Scene::secondary, globals::scenes) = 1; // no props
}

using Triangle = std::array<std::array<int, 2>, 3>;
std::vector<Triangle> draw_view(int count) {
    uint8_t* rdram = ram.data();
    recomp_context ctx{};
    ctx.r29 = address(0x80700000);
    wdc::seams::begin_view(rdram);
    for (int s = 0; s < count; ++s) {
        ctx.r4 = sections + s * Section::bytes;
        ctx.r5 = part_of(s, content);
        track_section_draw_with_props(rdram, &ctx);
    }
    wdc::seams::fill_edges(rdram, &ctx);
    assert(ctx.r29 == address(0x80700000) && !wdc::seams::closing);

    std::vector<Triangle> triangles;
    for (int i = 0; i <= last_bucket; ++i) {
        for (uint32_t link = MEM_W(0, heads + i * 4); (link & 0xF) != 0;) {
            const gpr packet = address((link & 0x0FFFFFF0) | 0x80000000);
            std::array<std::array<int, 2>, 4> at{};
            const int corners = (link & 0xF) == two_triangles ? 4 : 3;
            for (int corner = 0; corner < corners; ++corner)
                at[corner] = {MEM_H(packet_vertices + corner * vertex_bytes + screen_x, packet), MEM_H(packet_vertices + corner * vertex_bytes + screen_y, packet)};
            triangles.push_back({at[0], at[1], at[2]});
            if (corners == 4) triangles.push_back({at[1], at[3], at[2]});
            link = MEM_W(packet_next, packet);
        }
    }
    return triangles;
}

// Samples inside left..right, top..bottom (quarter pixels) that no triangle
// covers, at 8 by 8 a quarter pixel: far finer than any screen.
int holes(const std::vector<Triangle>& triangles, int left, int top, int right, int bottom) {
    constexpr int fine = 8;
    int count = 0;
    for (int y = top * fine; y <= bottom * fine; ++y)
        for (int x = left * fine; x <= right * fine; ++x)
            count += std::none_of(triangles.begin(), triangles.end(), [&](const Triangle& t) {
                int sides = 0;
                for (int i = 0; i < 3; ++i) {
                    const auto &a = t[i], &b = t[(i + 1) % 3];
                    const int side = (b[0] - a[0]) * (y - a[1] * fine) - (b[1] - a[1]) * (x - a[0] * fine);
                    sides |= side > 0 ? 1 : side < 0 ? 2 : 0;
                }
                return sides != 3;
            });
    return count;
}

void drawing() {
    // The near section, then one behind it whose points landed up to a quarter
    // pixel away. Its last point has no partner: it lies on the near one's side.
    const Mesh near{{{{0, 0, 0}, 400, 440}, {{1000, 0, 0}, 480, 440}, {{1000, 900, 0}, 480, 420}, {{0, 900, 0}, 400, 420}}, {{0, 1, 2, 3}}};
    const Mesh far{{{{0, 900, 0}, 400, 419}, {{1000, 900, 0}, 481, 419}, {{1000, 1800, 0}, 480, 400}, {{0, 1800, 0}, 400, 400}, {{400, 900, 0}, 432, 418}},
        {{3, 0, 4, -1}, {3, 4, 2, -1}, {4, 1, 2, -1}}};
    place({near, far});
    const auto closed = draw_view(2);
    assert(holes(closed, 402, 402, 478, 438) == 0);
    // Without the triangle that fills the side there is a slit.
    auto open = closed;
    std::erase_if(open, [](const Triangle& t) {
        return std::all_of(t.begin(), t.end(), [](const auto& at) { return at[1] == 420 || at[1] == 418; });
    });
    assert(open.size() == closed.size() - 1 && holes(open, 402, 402, 478, 438) > 0);

    // The other order takes the other section's points, and is closed as well.
    place({far, near});
    assert(holes(draw_view(2), 402, 402, 478, 438) == 0);
    // Alone, a section is drawn as it is, and the other's old points are forgotten.
    place({near, far});
    assert(draw_view(1).size() == 2);

    // The side from a triangle's last corner to its first is filled as well. It
    // has no fourth corner: what lies before its points must not count as one.
    const Mesh corner{{{{0, 900, 0}, 400, 420}, {{500, 0, 0}, 440, 440}, {{1000, 900, 0}, 480, 420}}, {{0, 1, 2, -1}}};
    place({corner, far});
    {
        uint8_t* rdram = ram.data();
        const gpr before = part_of(0, projected) - point_bytes;
        MEM_H(screen_x, before) = 440; // would turn the triangle away
        MEM_H(screen_y, before) = 440;
    }
    assert(holes(draw_view(2), 404, 402, 476, 420) == 0);

    // Mirrored, all is turned around and still closed.
    auto mirrored = std::vector{near, far};
    for (auto& mesh : mirrored) for (auto& corner : mesh.corners) corner.x = 1280 - corner.x;
    place(mirrored);
    {
        uint8_t* rdram = ram.data();
        MEM_W(0, globals::polygon_winding) = -1;
    }
    assert(holes(draw_view(2), 1280 - 478, 402, 1280 - 402, 438) == 0);

    // A distant strip of road, a quarter pixel high: the ROM leaves both its
    // triangles out, which opens a slit as wide as the road.
    const Mesh strips{{{{0, 0, 0}, 400, 440}, {{900, 0, 0}, 412, 440}, {{900, 900, 0}, 412, 420}, {{0, 900, 0}, 400, 420},
        {{900, 1800, 0}, 412, 419}, {{0, 1800, 0}, 400, 419}, {{900, 2700, 0}, 412, 410}, {{0, 2700, 0}, 400, 410}}, {{0, 1, 2, 3}, {3, 2, 4, 5}, {5, 4, 6, 7}}};
    place({strips});
    assert(holes(draw_view(1), 400, 410, 412, 440) == 0);
    place({strips});
    {
        uint8_t* rdram = ram.data();
        recomp_context ctx{};
        ctx.r4 = part_of(0, draw); ctx.r5 = tails; ctx.r6 = last_bucket; ctx.r7 = materials;
        ctx.r29 = address(0x80700000);
        polygon_sort_into_buckets(rdram, &ctx); // as anything but a section
        assert(uint32_t(globals::packet_cursor(rdram)) == packets_top - 2 * packet_bytes(4));
    }
}
}

int main() {
    finding();
    drawing();
    std::cout << "track joins are found and closed\n";
}
