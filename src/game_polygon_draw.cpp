#include "game_frame_list.h"
#include "game_polygons.h"
#include "game_scene_room.h"
#include "game_track.h"
#include "game_track_seams.h"
#include "game_visibility.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "race_rules.h"

extern "C" {
void rsp_wait_job(uint8_t*, recomp_context*); // waits for the next job of the scene list
void polygon_bucket_sky(uint8_t*, recomp_context*); // draw, tail, material lists: adds the sky's polygons
void sky_draw_with_glow(uint8_t*, recomp_context*); // track, node's draw: draws the sky
void course_object_draw_parts(uint8_t*, recomp_context*); // object, node's draw: draws a course object
void polygon_clip_and_add(uint8_t*, recomp_context*); // draw, tail, material lists, packet, polygon: clips it; packet or 0
void packet_append_lists_to_bucket(uint8_t*, recomp_context*); // bucket, material, display list, extra: adds a packet that runs them
void polygon_sort_into_buckets(uint8_t*, recomp_context*); // draw, tails, last bucket, material lists: adds its polygons
void track_section_draw_with_props(uint8_t*, recomp_context*); // section, node's draw: draws a track section
void glow_place(uint8_t*, recomp_context*); // glow, tail, position: prepares it
}

// The second pass over what is not a car: the sky, sections of the track with
// their props, course objects and tire marks. Each waits until the RSP has
// projected its points, then adds its polygons to the depth buckets, see
// src/game_polygons.h. Game thread.
namespace {
using namespace wdc::polygon;
using wdc::guest::Frame;

using layout::MeshContent, layout::ObjectContent, layout::Scene, layout::SectionContent, layout::Weather;
namespace track = wdc::track;

// Sets of material tables in the track data.
constexpr int near_materials = track::materials, sky_materials = near_materials + track::materials_bytes;
constexpr int fog_red = Scene::fog_color, fog_green = fog_red + 1, fog_blue = fog_red + 2; // u8

constexpr int detail_flags = 0x7F00; // of hidden_faces: 0x100 for the nearest level, 0x4000 for the farthest

// A less negative area than this is too small to draw at the original distance.
constexpr int32_t smallest_area = -0x10;
constexpr int bucket_steps_shift = 5; // the depths of three corners make three buckets per metre

// The order of the corners in a strip. One triangle keeps its own.
constexpr int strip[] = {1, 0, 2, 3}, first_half[] = {0, 1, 2}, second_half[] = {0, 2, 3};

void set_lists(uint8_t* rdram, gpr packet, gpr materials, gpr polygon) {
    for (int i = 0; i < 3; ++i)
        MEM_W(packet_lists + i * 4, packet) = MEM_W(MEM_BU(material, polygon) * 4, MEM_W(i * 4, materials));
}

bool front_view(uint8_t* rdram) { return MEM_W(Scene::secondary, globals::active_scene(rdram)) == 0; }

void show_detail(uint8_t* rdram, int32_t level_flag) {
    globals::hidden_faces(rdram) = (globals::hidden_faces(rdram) & 0xFFFF & ~detail_flags) | level_flag;
}
}

// polygon_bucket_sky(draw, tail, material lists): adds a model's polygons at the
// end of one bucket in the model's own order. Leaves out only what lies wholly
// beyond an edge of the view: the sky has no back and never needs clipping. Its
// materials ignore the vertices' color, which holds a copy of the depth.
extern "C" void polygon_bucket_sky(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4, tail = ctx->r5, materials = ctx->r6;
    const gpr model = model_of(rdram, draw), points = MEM_W(layout::ModelDraw::points, draw);
    const gpr textures = MEM_W(model_textures, model);
    const int32_t count = MEM_W(model_polygon_count, model);
    if (count <= 0) return;
    gpr last = AT_W(tail), packet = globals::packet_cursor(rdram), polygon = MEM_W(model_polygons, model);
    const gpr lists[] = {gpr(MEM_W(material_set_ups, materials)), gpr(MEM_W(material_textures, materials)), gpr(MEM_W(material_colors, materials))};
    wdc_require_guest_array(polygon, count, polygon_bytes, 4);
    for (int32_t i = 0; i < count; ++i, polygon = ADD32(polygon, polygon_bytes)) {
        const int corners = MEM_H(fourth_point, polygon) < 0 ? 3 : 4;
        int beyond = 0xFF;
        for (int corner = 0; corner < corners; ++corner) beyond &= MEM_BU(outside, corner_of(rdram, points, polygon, corner));
        if (beyond != 0) continue;
        if (!packet_fits(rdram, packet, packet_bytes(corners))) break; // the port leaves out the rest
        packet = ADD32(packet, -packet_bytes(corners));
        int32_t place_on_screen[4], depths[4];
        for (int place = 0; place < corners; ++place) {
            const gpr point = corner_of(rdram, points, polygon, strip[place]);
            place_on_screen[place] = MEM_W(screen_x, point);
            depths[place] = MEM_W(reciprocal, point);
        }
        const auto vertex = [&](int place) { return ADD32(packet, packet_vertices + place * vertex_bytes); };
        for (int place = 0; place < corners; ++place) {
            MEM_W(screen_x, vertex(place)) = place_on_screen[place];
            MEM_W(vertex_color, vertex(place)) = depths[place];
            MEM_W(vertex_reciprocal, vertex(place)) = depths[place];
        }
        const auto texture = [&](int place) { return MEM_W(MEM_H(corner_texture + strip[place] * 2, polygon) * 4, textures); };
        if (corners == 4) MEM_W(vertex_texture, vertex(3)) = texture(3);
        const int32_t coordinates[] = {texture(0), texture(1), texture(2)};
        for (int place = 0; place < 3; ++place) MEM_W(vertex_texture, vertex(place)) = coordinates[place];
        const int entry = MEM_BU(material, polygon) * 4;
        MEM_W(packet_next, last) = link(packet, corners == 4 ? two_triangles : one_triangle);
        last = packet;
        const int32_t chosen[] = {MEM_W(entry, lists[0]), MEM_W(entry, lists[1]), MEM_W(entry, lists[2])};
        for (int k = 0; k < 3; ++k) MEM_W(packet_lists + k * 4, packet) = chosen[k];
    }
    globals::packet_cursor(rdram) = int32_t(packet);
    MEM_W(packet_next, last) = packet_link;
    AT_W(tail) = int32_t(last);
}

// sky_draw_model(node's draw): draws the sky.
extern "C" void sky_draw_model(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sky_draw_with_glow, globals::track, draw);
}

// sky_draw_with_glow(track, node's draw): draws the sky in the farthest bucket.
// Its primitive color is that of the fog, with an alpha of what the fog leaves.
// The sun's glow goes there too, in the view of a single player.
extern "C" void sky_draw_with_glow(uint8_t* rdram, recomp_context* ctx) {
    const gpr data = ctx->r4, node = ctx->r5;
    wdc_require_guest_range(node, 4, 4);
    const Frame frame(rdram, ctx, 0x20);
    const gpr list = frame.call(draw_memory_display_list, 2);
    frame.call(packet_append_lists_to_bucket, 0, globals::sky_setup, list, 0);
    const auto fog = [&](int offset) { return uint32_t(MEM_BU(offset, globals::active_scene(rdram))); };
    wdc::frame_list::List write{rdram, list};
    write(wdc::frame_list::primitive_color | 0x1700,
        fog(fog_red) << 24 | fog(fog_green) << 16 | fog(fog_blue) << 8 | (0xFF - fog(Scene::fog_amount)));
    write(wdc::frame_list::end_list);
    frame.call(rsp_wait_job);
    frame.call(polygon_bucket_sky, int32_t(MEM_W(MeshContent::draw, node)), int32_t(globals::bucket_tails(rdram)), ADD32(MEM_W(track::data, data), sky_materials));
    if (front_view(rdram) && wdc::visibility::full_views(globals::scene_count(rdram)) && (MEM_W(Weather::flags, globals::weather(rdram)) & layout::has_sun) && !wdc::race_rules::race.air.rain)
        frame.call(glow_place, ADD32(globals::active_scene(rdram), Scene::sun_glow), int32_t(globals::bucket_tails(rdram)), globals::sun_position);
}

// mesh_draw_one_shade(node's draw): draws a mesh in one of the shades its third
// table of display lists holds: a tire mark by how much it has faded.
extern "C" void mesh_draw_one_shade(uint8_t* rdram, recomp_context* ctx) {
    const gpr node = ctx->r4;
    wdc_require_guest_range(node, 0x14, 4);
    const Frame frame(rdram, ctx, 0x20);
    frame.call(rsp_wait_job);
    globals::use_fog_alpha(rdram) = MEM_W(MeshContent::fogged, node);
    const auto move_colors = [&](int direction) {
        const gpr materials = MEM_W(MeshContent::materials, node);
        MEM_W(material_colors, materials) = int32_t(ADD32(MEM_W(material_colors, materials), gpr(MEM_W(MeshContent::shade, node)) * 4 * direction));
    };
    move_colors(1);
    frame.call(polygon_sort_into_buckets, int32_t(MEM_W(MeshContent::draw, node)), int32_t(globals::bucket_tails(rdram)),
        int32_t(SUB32(globals::bucket_count(rdram), 1)), int32_t(MEM_W(MeshContent::materials, node)));
    move_colors(-1);
}

// course_object_draw_model(node's draw): draws a freestanding course object, without
// the polygons that its distance hides.
extern "C" void course_object_draw_model(uint8_t* rdram, recomp_context* ctx) {
    const gpr node = ctx->r4;
    wdc_require_guest_range(node, 0xC, 4);
    const Frame frame(rdram, ctx, 0x18);
    show_detail(rdram, MEM_W(ObjectContent::drawn_detail, node));
    frame.call(course_object_draw_parts, int32_t(MEM_W(ObjectContent::object, node)), node);
}

// course_object_draw_parts(object, node's draw): draws it. The object is not used.
extern "C" void course_object_draw_parts(uint8_t* rdram, recomp_context* ctx) {
    const gpr node = ctx->r5;
    wdc_require_guest_range(node, 0xC, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(rsp_wait_job);
    frame.call(polygon_sort_into_buckets, int32_t(MEM_W(ObjectContent::draw, node)), int32_t(globals::bucket_tails(rdram)),
        int32_t(SUB32(globals::bucket_count(rdram), 1)), ADD32(globals::track(rdram), near_materials));
}

// polygon_sort_into_buckets(draw, tails, last bucket, material lists): adds a model's
// visible polygons to the buckets. The last bucket is the nearest; polygons
// beyond the first are left out. A polygon that reaches out of the guard band
// is clipped first, see src/game_polygon_clip.cpp. The ROM's text calls this
// Draw_ShadeCullNearClip. The vertices' alpha is the fog's unless
// use_fog_alpha is 0, which holds for one call. When the frame's memory is full
// the port leaves out the rest of the model and prints the ROM's complaint.
extern "C" void polygon_sort_into_buckets(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4, tails = ctx->r5, materials = ctx->r7;
    const int32_t last_bucket = ctx->r6;
    const Frame frame(rdram, ctx, 0xB0);
    const gpr model = model_of(rdram, draw);
    const gpr textures = MEM_W(model_textures, model), colors = MEM_W(model_colors, model);
    const bool fogged = globals::use_fog_alpha(rdram) != 0;
    const int32_t mirrored = globals::polygon_winding(rdram), hidden = globals::hidden_faces(rdram);
    gpr packet = globals::packet_cursor(rdram);
    gpr polygon = MEM_W(model_polygons, model);
    const gpr polygons_end = ADD32(polygon, uint32_t(MEM_W(model_polygon_count, model)) * polygon_bytes);

    const Tiny tiny = wdc::seams::tiny_track_faces();
    bool full = false;
    for (; uint32_t(polygon) < uint32_t(polygons_end); polygon = ADD32(polygon, polygon_bytes)) {
        if (MEM_HU(hide, polygon) & hidden) continue;
        const int corners = MEM_H(fourth_point, polygon) < 0 ? 3 : 4;
        gpr point[4] = {};
        int32_t away[4] = {};
        int beyond_same = 0xFF, beyond_any = 0;
        for (int corner = 0; corner < corners; ++corner) {
            point[corner] = corner_of(rdram, MEM_W(layout::ModelDraw::points, draw), polygon, corner);
            away[corner] = MEM_H(depth, point[corner]);
            beyond_same &= MEM_BU(outside, point[corner]);
            beyond_any |= MEM_BU(outside, point[corner]);
        }
        if (beyond_same != 0) continue;

        const int32_t middle = corners == 4 ? (away[1] + away[3]) >> 1 : away[1];
        const int32_t steps = ((away[0] + middle + away[2]) >> bucket_steps_shift) - MEM_H(bias, polygon);
        if (last_bucket < steps) continue;
        const gpr tail = ADD32(tails, gpr(steps < 0 ? last_bucket : last_bucket - steps) * 4);
        if (beyond_any != 0) {
            const gpr clipped = frame.call(polygon_clip_and_add, draw, tail, materials, packet, polygon);
            if (clipped != 0) {
                packet = clipped;
                continue;
            }
        }

        const auto faces = [&](const int (&half)[3]) {
            return shows(rdram, point[half[0]], point[half[1]], point[half[2]], mirrored, smallest_area, tiny);
        };
        const bool first = faces(first_half), second = corners == 4 && faces(second_half);
        if (!first && !second) continue;
        const bool both = first && second;
        const int* order = both ? strip : first ? first_half : second_half;
        const int vertices = both ? 4 : 3;
        full = !packet_fits(rdram, packet, packet_bytes(vertices));
        if (full) break;
        packet = ADD32(packet, -packet_bytes(vertices));
        append(rdram, tail, packet, both ? two_triangles : one_triangle);
        for (int place = 0; place < vertices; ++place) {
            const int corner = order[place];
            const gpr vertex = ADD32(packet, packet_vertices + place * vertex_bytes);
            MEM_H(screen_x, vertex) = MEM_H(screen_x, point[corner]);
            MEM_H(screen_y, vertex) = MEM_H(screen_y, point[corner]);
            MEM_W(vertex_color, vertex) = MEM_W(MEM_H(corner_color + corner * 2, polygon) * 4, colors);
            if (fogged) MEM_B(vertex_alpha, vertex) = MEM_BU(fog_alpha, point[corner]);
            MEM_W(vertex_texture, vertex) = MEM_W(MEM_H(corner_texture + corner * 2, polygon) * 4, textures);
            MEM_W(vertex_reciprocal, vertex) = MEM_W(reciprocal, point[corner]);
        }
        set_lists(rdram, packet, materials, polygon);
    }
    globals::packet_cursor(rdram) = int32_t(packet) & ~0xF;
    if (full || uint32_t(globals::frame_commands(rdram)) >= uint32_t(globals::packet_cursor(rdram))) frame.call(sdk_rmonPrintf_empty, rom_text::allocated_some_polygons_too_far_back_draw_2);
    globals::use_fog_alpha(rdram) = 1;
}

// track_section_draw_model(node's draw): draws a track section, without the polygons
// that its distance hides.
extern "C" void track_section_draw_model(uint8_t* rdram, recomp_context* ctx) {
    const gpr node = ctx->r4;
    wdc_require_guest_range(node, 0x14, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(rsp_wait_job);
    show_detail(rdram, MEM_W(SectionContent::drawn_detail, node));
    frame.call(track_section_draw_with_props, int32_t(MEM_W(SectionContent::section, node)), node);
}

// track_section_draw_with_props(section, node's draw): draws a track section and, except in
// a mirror, its props. The port closes its joins with other sections.
extern "C" void track_section_draw_with_props(uint8_t* rdram, recomp_context* ctx) {
    const gpr section = ctx->r4, node = ctx->r5;
    wdc_require_guest_range(node, 0x14, 4);
    const Frame frame(rdram, ctx, 0x30);
    const int32_t tails = globals::bucket_tails(rdram), materials = MEM_W(SectionContent::materials, node);
    const int32_t last_bucket = int32_t(SUB32(globals::bucket_count(rdram), 1));
    const auto add = [&](gpr draw) { frame.call(polygon_sort_into_buckets, draw, tails, last_bucket, materials); };
#ifndef WDC_ORACLE
    wdc::seams::join_points(rdram, node);
    wdc::seams::closing = true;
#endif
    add(MEM_W(SectionContent::draw, node));
#ifndef WDC_ORACLE
    wdc::seams::closing = false;
#endif
    if (!front_view(rdram) || globals::draw_props(rdram) == 0) return;
    const int props = MEM_BU(track::Section::prop_count, section);
    for (int i = 0; i < props; ++i) add(ADD32(MEM_W(SectionContent::prop_draws, node), i * wdc::scene::model_draw_bytes));
}
