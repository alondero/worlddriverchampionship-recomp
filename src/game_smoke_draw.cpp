#include "game_polygons.h"
#include "game_scene_room.h"
#include "game_visibility.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#ifndef WDC_ORACLE
#include "render3d.h"
#endif

extern "C" {
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, ROM start, async: read and unpack
void smoke_build_puff_squares(uint8_t*, recomp_context*); // stamp, bucket tails, last bucket, display lists: draw
void scene_append_draw(uint8_t*, recomp_context*); // scene, node: append to the draw list
void memory_copy(uint8_t*, recomp_context*); // out, source, bytes: copy
void rsp_matrix_move(uint8_t*, recomp_context*); // out matrix, scale matrix, fixed s32[3]
void model_transform_rigid_points(uint8_t*, recomp_context*); // draw one submodel
void rsp_end_job_with_signal(uint8_t*, recomp_context*); // asks the RSP to signal that the vertices are ready
void rsp_wait_job(uint8_t*, recomp_context*); // waits for the next such signal
void scene_memory_matrix(uint8_t*, recomp_context*); // arena matrix
void scene_memory_stamp_reference(uint8_t*, recomp_context*); // object: arena stamp
void scene_memory_node(uint8_t*, recomp_context*); // node type: arena node
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// Draws the smoke and dust of src/game_tire_marks.cpp: one flat square per puff
// that always faces the screen (the ROM's texts call it a stamp). The scene's
// first pass has the RSP transform the puffs; the second builds the squares.
// Game thread.
namespace {
using namespace wdc::guest;
namespace polygon = wdc::polygon;
using layout::Camera, layout::Command, layout::Display, layout::ModelDraw, layout::Node, layout::PuffLook, layout::Puffs, layout::Smoke,
    layout::Vec3, layout::Viewport;

constexpr int wide_pixels = 1;                        // of a display's shape
constexpr int smoke_node = 0x306;                     // a node of the scene's draw list with smoke
// Its content.
struct StampDraw {
    static constexpr int stamp = 0x0;                 // u32, ModelDraw
    static constexpr int lists = 0x4;                 // u32, puff_lists
};
constexpr int look_color = PuffLook::red;             // all of it as a word
constexpr int nearest = 0x40;                         // depth, 1/32 metre

// A puff's display lists by its age: 32 for smoke, then 32 for dirt.
constexpr uint32_t texture_rom = 0x99A100;
constexpr int ages = 32;

// BOSS packets: a link, three display lists, then vertices.
constexpr uint32_t packet_link = 0x10000000, two_triangles = 4;
constexpr int square_bytes = 0x50, lists_bytes = 0x10;
constexpr int first_list = polygon::packet_lists, second_list = first_list + 4, third_list = first_list + 8;

uint32_t link(gpr packet) { return bits(packet) & 0xFFFFFF | packet_link; }

// How solid a puff is: it fades in over 4 samples, then out.
int opacity(int age) {
    if (age == ages - 1) return 8;
    if (age < 4) return age << 6;
    const int faded = age - 3, alpha = 64 / faded - faded * 2 + 71;
    return alpha < 256 ? alpha : 255;
}
}

// smoke_draw_car_queue(node's draw): the second pass over a car's puffs.
extern "C" void smoke_draw_car_queue(uint8_t* rdram, recomp_context* ctx) {
    const gpr draw = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(rsp_wait_job);
    frame.call(smoke_build_puff_squares, int32_t(MEM_W(StampDraw::stamp, draw)), int32_t(globals::bucket_tails(rdram)),
        int32_t(globals::bucket_count(rdram)) - 1, int32_t(MEM_W(StampDraw::lists, draw)));
}

// smoke_build_puff_squares(stamp, bucket tails, last bucket, display lists): puts a
// square for each puff, 2 metres away or more, in the bucket of its depth. The
// last bucket is the nearest one. A stamp is a smoke object and the RSP's
// vertices for it. A puff counts as 13 metres further away than it is, so that
// a car hides its own smoke.
extern "C" void smoke_build_puff_squares(uint8_t* rdram, recomp_context* ctx) {
    const gpr stamp = ctx->r4, tails = ctx->r5, lists = ctx->r7;
    const int32_t last_bucket = ctx->r6;
    const Frame frame(rdram, ctx, 0x68);
    const gpr points = MEM_W(ModelDraw::points, stamp), buffer = MEM_W(Smoke::puffs, MEM_W(ModelDraw::model, stamp));
    const gpr looks = MEM_W(Puffs::looks, buffer);
    const gpr points_end = ADD32(points, uint32_t(MEM_W(Puffs::capacity, buffer)) * polygon::point_bytes);
    const gpr modes = MEM_W(polygon::material_set_ups, lists), textures = MEM_W(polygon::material_textures, lists),
        colors = MEM_W(polygon::material_colors, lists);

    const int32_t scale_y = TRUNC_W_S(float(MEM_H(Viewport::scale_y, globals::viewport(rdram)) * globals::perspective_scale(rdram)) *
        load_float(rdram, globals::scene_camera(rdram), Camera::cotangent));
    const int32_t scale_x = MEM_W(Display::shape, globals::display(rdram)) & wide_pixels ? scale_y >> 1 : scale_y;

    gpr packet = globals::packet_cursor(rdram);
    const auto append = [&](gpr tail, uint32_t flags) {
        MEM_W(polygon::packet_next, AT_W(tail)) = link(packet) + flags;
        AT_W(tail) = packet;
        MEM_W(polygon::packet_next, packet) = packet_link;
    };
    gpr look = looks;
    bool full = false; // then the port leaves out the other puffs
    for (gpr point = points; bits(point) < bits(points_end);
         point = ADD32(point, polygon::point_bytes), look = ADD32(look, PuffLook::bytes)) {
        const int32_t size = MEM_H(PuffLook::size, look);
        if (size == 0) continue;
        const int32_t away = MEM_H(polygon::depth, point);
        if (away < nearest) continue;
        const int32_t steps = (away * 3 >> 5) + 40;
        if (last_bucket < steps) continue;
        const gpr tail = ADD32(tails, uint32_t(last_bucket - steps) * 4);

        full = !wdc::polygon::packet_fits(rdram, packet, square_bytes + lists_bytes);
        if (full) break;
        packet = ADD32(packet, -square_bytes);
        append(tail, two_triangles);
        const int32_t radius = int32_t(uint32_t(MEM_W(polygon::reciprocal, point)) * uint32_t(size)) >> 21;
        const auto reach = [&](int32_t scale) { return int32_t(uint32_t(radius) * uint32_t(scale)) >> 12; };
        const int32_t reach_x = reach(scale_x), reach_y = reach(scale_y);
        const int32_t left = MEM_H(polygon::screen_x, point) - reach_x, top = MEM_H(polygon::screen_y, point) - reach_y;
        constexpr int32_t texture_size = 32 << 5;
        for (int corner = 0; corner < 4; ++corner) {
            const bool right = corner & 1, bottom = corner & 2;
            const gpr vertex = ADD32(packet, polygon::packet_vertices + corner * polygon::vertex_bytes);
            MEM_H(polygon::screen_x, vertex) = right ? left + reach_x * 2 : left;
            MEM_H(polygon::screen_y, vertex) = bottom ? top + reach_y * 2 : top;
            MEM_W(polygon::vertex_color, vertex) = MEM_W(look_color, look);
            MEM_B(polygon::vertex_alpha, vertex) = MEM_BU(polygon::fog_alpha, point);
            MEM_H(polygon::vertex_s, vertex) = right ? texture_size : 0;
            MEM_H(polygon::vertex_t, vertex) = bottom ? 0 : texture_size;
            MEM_W(polygon::vertex_reciprocal, vertex) = 0xF000;
        }
        const int age = MEM_BU(PuffLook::age, look) * 4;
        MEM_W(first_list, packet) = MEM_W(age, modes);
        MEM_W(second_list, packet) = MEM_W(age, textures);
        MEM_W(third_list, packet) = MEM_W(age, colors);

        packet = ADD32(packet, -lists_bytes);
        append(tail, 0);
        MEM_W(first_list, packet) = globals::smoke_normal_dither.address;
        MEM_W(second_list, packet) = 0;
        MEM_W(third_list, packet) = 0;
    }
    const uint32_t cursor = bits(packet) & ~0xFu;
    globals::packet_cursor(rdram) = cursor;
    if (full || uint32_t(globals::frame_commands(rdram)) >= cursor) frame.call(sdk_rmonPrintf_empty, rom_text::allocated_some_polygons_too_far_back_draw);
}

// smoke_queue_car(smoke): the first pass over a car's puffs, if it has any and
// they are within 128 metres of the camera, or further with a longer draw distance.
extern "C" void smoke_queue_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr smoke = ctx->r4;
    const Frame frame(rdram, ctx, 0x78);
    if (MEM_W(Smoke::puff_count, smoke) == 0) return;
#ifndef WDC_ORACLE
    if (wdc::render3d::recording()) return wdc::render3d::record_smoke(smoke);
#endif
    // An N64 matrix: s16[4][4] whole parts, then u16[4][4] fractions.
    const gpr placed = frame.local(0x38);
    constexpr int whole_translation = 0x18, fractions = 0x20;
    frame.call(rsp_matrix_move, placed, int32_t(globals::track_section_matrix(rdram)), ADD32(smoke, Smoke::origin));
    int32_t squared = 0;
    for (int axis = 0; axis < 3; ++axis) {
        const int32_t distance = MEM_H(whole_translation + axis * 2, placed);
        squared = int32_t(uint32_t(squared) + uint32_t(distance * distance));
    }
    if (wdc::visibility::effect_too_far(squared)) return;
    // The track's scale is for 1/32 metre. Puffs are placed to 1/128.
    for (int axis = 0; axis < 3; ++axis) {
        const int scale = fractions + axis * 10;
        MEM_H(scale, placed) = MEM_HU(scale, placed) >> 2;
    }

    const auto smoke_memory = [&] {
        using namespace wdc::scene;
        return node_bytes + reference_bytes + matrix_bytes + 3 * command_bytes + job_bytes + model_bytes(rdram, smoke);
    };
    if (!wdc::scene::fits(rdram, frame, smoke_memory)) return;
    const gpr node = frame.call(scene_memory_node, smoke_node);
    frame.call(scene_append_draw, int32_t(globals::active_scene(rdram)), node);
    const gpr matrix = frame.call(scene_memory_matrix);
    frame.call(memory_copy, matrix, placed, 0x40);
    wdc::scene::command(rdram, 0x0403F870, uint32_t(globals::scene_view_matrix(rdram)) & 0xFFFFFF);
    wdc::scene::command(rdram, 0x0403F830, bits(matrix) & 0xFFFFFF);
    wdc::scene::command(rdram, 0x0A000830, 0x087008B0);
    const gpr stamp = frame.call(scene_memory_stamp_reference, smoke);
    MEM_W(Node::content + StampDraw::stamp, node) = stamp;
    MEM_W(Node::content + StampDraw::lists, node) = int32_t(globals::puff_lists);
    frame.call(model_transform_rigid_points, stamp);
    frame.call(rsp_end_job_with_signal);
}

// smoke_setup_car(smoke, position): when a race loads, empties a car's smoke
// and builds the display lists that all smoke shares. The origin should be 16.16
// like tire_smoke_move's, but the position is not scaled, so it is near 0. The
// first sample corrects it, while there are no puffs yet.
extern "C" void smoke_setup_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr smoke = ctx->r4, position = ctx->r5;
    wdc_require_guest_range(smoke, Smoke::bytes, 4);
    wdc_require_guest_range(position, Vec3::bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    for (int axis = 0; axis < 3; ++axis)
        MEM_W(Smoke::origin + axis * 4, smoke) = TRUNC_W_S(load_float(rdram, position, axis * 4)) & ~0x1FF;
    MEM_W(Smoke::next_puff, smoke) = 0;
    MEM_W(Smoke::puff_count, smoke) = 0;
    const gpr buffer = MEM_W(Smoke::puffs, smoke), looks = MEM_W(Puffs::looks, buffer);
    const int32_t capacity = MEM_W(Puffs::capacity, buffer);
    for (int32_t i = 0; i < capacity; ++i) MEM_H(PuffLook::size, ADD32(looks, i * PuffLook::bytes)) = 0;

    // The colour lists set the RDP's primitive colour.
    constexpr uint32_t set_color = 0xFA001700, end_list = 0xDF000000;
    constexpr int color_list_bytes = 2 * Command::bytes;
    struct Kind { uint32_t mode, texture, color; };
    constexpr Kind kinds[] = {{globals::smoke_mode.address, globals::smoke_texture_setup.address, 0xFFFFFF00}, {globals::dirt_mode.address, globals::dirt_texture_setup.address, 0xFFC08000}};
    for (int age = 0; age < ages; ++age) {
        for (int kind = 0; kind < 2; ++kind) {
            const uint32_t index = kind * ages + age;
            const gpr list = address(globals::smoke_color_lists.address + index * color_list_bytes);
            AT_W(address(globals::smoke_mode_table.address + index * 4)) = kinds[kind].mode;
            AT_W(address(globals::smoke_texture_table.address + index * 4)) = kinds[kind].texture;
            AT_W(address(globals::smoke_color_table.address + index * 4)) = list;
            MEM_W(Command::first, list) = set_color;
            MEM_W(Command::second, list) = kinds[kind].color | uint32_t(opacity(age) & 0xFF);
            MEM_W(Command::bytes + Command::first, list) = end_list;
            MEM_W(Command::bytes + Command::second, list) = 0;
        }
    }
    frame.call(cartridge_unpack_file, globals::smoke_texture, texture_rom, 0);
}
