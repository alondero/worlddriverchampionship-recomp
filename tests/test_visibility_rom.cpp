#undef NDEBUG
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "recomp.h"
#include "game_cheats.h"
#include "game_polygons.h"
#include "game_visibility.h"
#include <array>
#include <bit>
#include <cassert>
#include <csetjmp>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <string_view>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
namespace {
std::jmp_buf packet_boundary;
constexpr gpr car = int32_t(0x80400000), scene = int32_t(0x80402000);
constexpr gpr camera = int32_t(0x80403000), track = int32_t(0x80404000);
constexpr gpr sections = int32_t(0x80405000), packet = int32_t(0x80410000);
constexpr gpr visibility_list = globals::track_section_list;
int boundary_kind = 0; // car allocation, track detail, track visibility list, menu, scenery
int completed_car_lists = 0;
// What the polygon insertion hands to its callees.
struct ClipCalls {
    uint32_t draw, tail, materials, packet; // of the last call
    int count;
    bool operator==(const ClipCalls&) const = default;
};
ClipCalls clip_calls{};
bool clipper_adds_packet = false; // or finds nothing to clip
int complaints = 0;               // "Allocated some polygons too far back!"
}
extern "C" {
void do_break(uint32_t) { std::abort(); }
recomp_func_t* get_function(int32_t) { std::abort(); }
void car_queue_draw(uint8_t*, recomp_context*);
void scene_draw_cars(uint8_t*, recomp_context*);
void track_section_draw(uint8_t*, recomp_context*);
void track_list_visible_sections(uint8_t*, recomp_context*);
void course_object_draw(uint8_t*, recomp_context*);
void scene_setup_depth_buckets(uint8_t*, recomp_context*);
void polygon_sort_into_buckets(uint8_t*, recomp_context*);
void rom_polygon_sort_into_buckets(uint8_t*, recomp_context*);
void frame_arena_allocate(uint8_t*, recomp_context*);
// Inputs are already transformed into camera space. These two update helpers
// are outside the visibility decision under test.
void car_sound_release(uint8_t*, recomp_context*) {}
void car_sound_update_events(uint8_t*, recomp_context*) {}
void scene_memory_node(uint8_t*, recomp_context* ctx) {
    if (boundary_kind == 3) { assert(ctx->r4 == 0x307); ctx->r2 = packet; return; }
    if (boundary_kind == 4) { assert(ctx->r4 == 0x305); std::longjmp(packet_boundary, 1); }
    if (boundary_kind == 0) std::longjmp(packet_boundary, 1);
    assert(boundary_kind == 1 && ctx->r4 == 0x301);
    ctx->r2 = packet;
}
void scene_memory_model_reference(uint8_t*, recomp_context* ctx) { assert(boundary_kind == 1); ctx->r2 = packet + 0x100; }
void scene_memory_placed_models(uint8_t*, recomp_context* ctx) { assert(boundary_kind == 1); ctx->r2 = packet + 0x200; }
void scene_memory_matrices(uint8_t*, recomp_context*) { assert(boundary_kind == 1); std::longjmp(packet_boundary, 1); }
void view_volume_prepare(uint8_t*, recomp_context*) { assert(boundary_kind == 2); std::longjmp(packet_boundary, 1); }
// Track-list matrix setup is outside list selection. No list writes are mocked.
void sdk_guScaleF(uint8_t*, recomp_context*) { assert(boundary_kind == 2); }
void vec3_subtract_in_place(uint8_t*, recomp_context*) { assert(boundary_kind == 2); }
void matrix_level(uint8_t*, recomp_context*) { assert(boundary_kind == 2); }
void scene_memory_copy_matrix(uint8_t*, recomp_context* ctx) { assert(boundary_kind == 2); ctx->r2 = packet; }
// Any unexpected path fails instead of silently mocking another decision.
#define UNEXPECTED(name) void name(uint8_t*, recomp_context*) { std::abort(); }
UNEXPECTED(frame_callback_is_set)
void scene_append_draw(uint8_t*, recomp_context* ctx) {
    assert(boundary_kind == 3 && ctx->r5 == packet);
    ++completed_car_lists;
}
UNEXPECTED(triangle_blend_colors)
UNEXPECTED(vec3_add_scaled_in_place)
UNEXPECTED(rotation_scale)
UNEXPECTED(matrix_copy)
UNEXPECTED(model_transform_rigid_points)
UNEXPECTED(reflection_make_texture_coordinates)
UNEXPECTED(rsp_end_job_with_signal)
UNEXPECTED(scene_memory_reflecting_model_reference)
UNEXPECTED(car_shadow_place_and_shape)
UNEXPECTED(course_sound_request)
UNEXPECTED(view_volume_test_box)
UNEXPECTED(rsp_matrix_move)
UNEXPECTED(vec3_copy)
UNEXPECTED(model_transform_articulated_points)
UNEXPECTED(scene_memory_articulated_model_reference)
// Clipping has its own ROM comparison. Here it either adds a packet of its own
// or, for a polygon that needs none, returns 0.
void polygon_clip_and_add(uint8_t*, recomp_context* ctx) {
    clip_calls = {uint32_t(ctx->r4), uint32_t(ctx->r5), uint32_t(ctx->r6), uint32_t(ctx->r7), clip_calls.count + 1};
    ctx->r2 = clipper_adds_packet ? ADD32(ctx->r7, -wdc::polygon::packet_bytes(3)) : 0;
}
void sdk_rmonPrintf_empty(uint8_t*, recomp_context* ctx) {
    assert(ctx->r4 == rom_text::allocated_some_polygons_too_far_back_draw_2); // so all that is queued here had room
    ++complaints;
}
UNEXPECTED(rsp_wait_job)
UNEXPECTED(draw_memory_display_list)
UNEXPECTED(packet_append_lists_to_bucket)
UNEXPECTED(glow_place)
}
// Memory of the polygon insertion's models, clear of the ROM image.
constexpr gpr render_mesh = int32_t(0x80550000), mesh_ref = render_mesh + 0x40;
constexpr gpr mesh = mesh_ref + 0x40, polygon = mesh + 0x40;
constexpr gpr vertices = polygon + 0x40, material = vertices + 0x40;

// The recovered insertion against the ROM's, with its cache instructions
// expanded as at boot: random models around each sort table's far end. Clipping
// is a stub, compared by its arguments only. Where the ROM runs into the command
// list, the port must stop before it. `prepare` sets up the table of a distance.
template <typename Prepare>
void compare_insertion(std::vector<uint8_t>& memory, Prepare prepare) {
    namespace polygons = wdc::polygon;
    auto* rdram = memory.data();
    constexpr gpr command_cursor = globals::frame_commands;
    constexpr gpr models = int32_t(0x80560000), points = models + 0x1000;
    constexpr int rounds = 240, scales[] = {1, 2, 8, 16}, tables[] = {1152, 2304, 4096, 4096};
    std::vector<uint8_t> initial, rom_result;
    std::mt19937 random(132);
    const auto pick = [&](int low, int high) { return low + int(random() % uint32_t(high - low + 1)); };
    int inserted = 0, collided = 0;
    for (int round = 0; round < rounds; ++round) {
        prepare(scales[round % 4], true, 1, tables[round % 4], true);
        const int buckets = MEM_W(0, globals::bucket_count);
        const int count = pick(1, 12);
        MEM_W(layout::ModelDraw::points, render_mesh) = int32_t(points);
        MEM_W(polygons::model_polygons, mesh) = int32_t(models);
        MEM_W(polygons::model_polygon_count, mesh) = count;
        for (int i = 0; i < 48; ++i) {
            const gpr point = points + i * polygons::point_bytes;
            for (int at = 0; at < polygons::point_bytes; at += 4) MEM_W(at, point) = int32_t(random());
            MEM_H(polygons::screen_x, point) = pick(-900, 900);
            MEM_H(polygons::screen_y, point) = pick(-900, 900);
            MEM_B(polygons::outside, point) = pick(0, 3) == 0 ? 1 << pick(0, 7) : 0;
            MEM_H(polygons::depth, point) =
                std::min(32767, pick(0, 5) == 0 ? pick(0, 32767) : buckets / 3 * 32 + pick(-600, 600));
        }
        for (int i = 0; i < count; ++i) {
            const gpr face = models + i * polygons::polygon_bytes;
            MEM_H(polygons::bias, face) = pick(-80, 80);
            MEM_H(polygons::hide, face) = pick(0, 4) == 0 ? 1 << pick(0, 15) : 0;
            MEM_B(polygons::material, face) = 0;
            for (int corner = 0; corner < 4; ++corner) {
                MEM_H(polygons::corner_point + corner * 2, face) = corner == 3 && pick(0, 1) ? -1 : i * 4 + corner;
                MEM_H(polygons::corner_texture + corner * 2, face) = pick(0, 15);
                MEM_H(polygons::corner_color + corner * 2, face) = pick(0, 15);
            }
        }
        MEM_W(0, globals::use_fog_alpha) = pick(0, 1);
        MEM_W(0, globals::hidden_faces) = pick(0, 0xFFFF);
        MEM_W(0, globals::polygon_winding) = -pick(0, 1);
        const int32_t before = MEM_W(0, globals::packet_cursor);
        // Now and then there is no room for even one packet.
        const bool tight = pick(0, 9) == 0;
        if (tight) MEM_W(0, command_cursor) = before - polygons::packet_bytes(3);
        clipper_adds_packet = !tight && pick(0, 1) != 0;
        const auto insert = [&](recomp_func_t* body) {
            recomp_context ctx{};
            ctx.f_odd = &ctx.f0.u32h;
            ctx.r29 = int32_t(0x807FF000);
            ctx.r4 = render_mesh;
            ctx.r5 = MEM_W(0, globals::bucket_tails);
            ctx.r6 = buckets - 1;
            ctx.r7 = material;
            clip_calls = {};
            complaints = 0;
            body(rdram, &ctx);
            assert(uint32_t(ctx.r29) == 0x807FF000);
            std::memset(rdram + 0x7FE000, 0, 0x1010); // the body's own stack
        };
        initial = memory;
        insert(rom_polygon_sort_into_buckets);
        const ClipCalls rom_clip_calls = clip_calls;
        const int rom_complaints = complaints;
        rom_result = memory;
        std::memcpy(rdram, initial.data(), memory.size());
        insert(polygon_sort_into_buckets);
        assert(complaints == rom_complaints);
        if (rom_complaints == 0) {
            assert(clip_calls == rom_clip_calls);
            assert(memory == rom_result);
        } else {
            assert(tight && memory != rom_result);
            // Only the flag that holds for one call is reset.
            std::memcpy(initial.data() + (globals::use_fog_alpha & 0x7FFFFF), rdram + (globals::use_fog_alpha & 0x7FFFFF), 4);
            std::memset(initial.data() + 0x7FE000, 0, 0x1010);
            assert(memory == initial); // nothing else was written
        }
        inserted += int32_t(MEM_W(0, globals::packet_cursor)) != before;
        collided += complaints;
        MEM_W(layout::ModelDraw::points, render_mesh) = int32_t(vertices);
        MEM_W(polygons::model_polygons, mesh) = int32_t(polygon);
        MEM_W(polygons::model_polygon_count, mesh) = 1;
        for (gpr at : {globals::use_fog_alpha, globals::hidden_faces, globals::polygon_winding}) MEM_W(0, at) = 0;
    }
    assert(inserted > 100 && inserted < rounds && collided > 0);
    std::cout << "Polygons: " << rounds - collided << " models match the ROM, " << inserted << " of them drawn; "
              << collided << " without room left the command list alone\n";
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    assert(argc == 2 || argc == 3);
    const std::string_view broken_link = argc == 3 ? argv[2] : ""; // of the section walk; see check_visibility_guard.py
    std::vector<uint8_t> memory(8 * 1024 * 1024);
    auto* rdram = memory.data();
    std::ifstream rom(argv[1], std::ios::binary);
    assert(rom);
    rom.seekg(0x1000);
    std::vector<char> data(0x100000);
    rom.read(data.data(), data.size());
    assert(rom);
    for (size_t i = 0; i < data.size(); ++i) MEM_B(i, int32_t(0x80000400)) = data[i];
    auto put = [&](gpr address, int offset, float value) {
        MEM_W(offset, address) = std::bit_cast<uint32_t>(value);
    };
    // First-pass memory and empty models, for the port's room check.
    constexpr gpr car_model = int32_t(0x80420000), empty_model = int32_t(0x80421000);
    const auto first_pass_room = [&] {
        MEM_W(0, int32_t(0x8007ED40)) = int32_t(0x80430000);
        MEM_W(0, int32_t(0x8007FE70)) = int32_t(0x80440000);
    };
    first_pass_room();
    MEM_W(0, car) = int32_t(car_model);
    MEM_W(0xF4, car_model) = int32_t(empty_model);
    for (int i = 0; i < 8; ++i) MEM_W(0x2C4 + i * 0x10, car_model) = int32_t(empty_model);
    MEM_W(8, sections) = int32_t(empty_model);
    // Run the actual car-list loop. Rejected cars still mark their detail row;
    // a hidden preview must never enter that loop, but must finish its list.
    boundary_kind = 3;
    MEM_W(0, int32_t(0x800821B0)) = int32_t(track);
    MEM_W(0, int32_t(0x80080D90)) = 3;
    MEM_W(0, int32_t(0x8007D848)) = int32_t(0x8004E950);
    auto menu_cars = [&](gpr active_scene, int page, bool hidden) {
        MEM_W(0, int32_t(0x8007E570)) = int32_t(active_scene);
        MEM_W(0, int32_t(0x80094810)) = page;
        put(active_scene, 0x60, 200);
        for (int i = 0; i < 3; ++i) {
            const gpr preview = int32_t(0x800BA7F0 + i * 0x18A0);
            MEM_W(0x3C4, preview) = 0;
            MEM_W(0x9B4, preview) = 0x12345678;
            put(preview, 0x624, -2); // real near rejection, before packet generation
        }
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000);
        const auto old_sp = ctx.r29;
        const int before = completed_car_lists;
        scene_draw_cars(rdram, &ctx);
        assert(ctx.r29 == old_sp && completed_car_lists == before + 1);
        assert(MEM_W(0, int32_t(0x80080D90)) == 3); // simulation count untouched
        for (int i = 0; i < 3; ++i)
            assert(MEM_W(0x9B4, int32_t(0x800BA7F0 + i * 0x18A0)) ==
                   (hidden ? 0x12345678 : -1));
    };
    menu_cars(int32_t(0x800ABE40), 44, true); // title
    menu_cars(int32_t(0x800ABE40), 0, true);  // main menu
    menu_cars(int32_t(0x800ABE40), 1, false); // other pages retain the ROM path
    menu_cars(int32_t(0x800ABE40), 45, false); // transitions retain the ROM path
    menu_cars(scene, 44, false); // stale menu state cannot hide race cars
    menu_cars(scene, 0, false);
    MEM_W(0, int32_t(0x8007D848)) = int32_t(0x8000A30C);
    menu_cars(int32_t(0x800ABE40), 44, false); // races reuse the same scene storage
    menu_cars(int32_t(0x800ABE40), 0, false);
    boundary_kind = 0;
    MEM_W(0, int32_t(0x800821B0)) = int32_t(track);
    MEM_W(0, int32_t(0x8007E570)) = int32_t(scene);
    MEM_W(0, int32_t(0x8007ED6C)) = int32_t(camera);
    MEM_W(0, int32_t(0x8007D808)) = 1; // car rendering enabled
    MEM_W(0, int32_t(0x8007F748)) = 1; // LOD stepping enabled
    MEM_W(0, int32_t(0x800923E8)) = 0; // no debug size multiplier
    put(scene, 0x60, 200); put(scene, 0x98, 100);
    put(camera, 0x7C, 1);
    auto draw = [&](float depth, float lateral = 0) {
        put(car, 0x624, depth); put(car, 0x628, lateral);
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000); ctx.r4 = car;
        if (setjmp(packet_boundary) == 0) {
            car_queue_draw(rdram, &ctx);
            return -1;
        }
        return int(MEM_W(0x9B4, car));
    };
    assert(draw(2) == 0);
    assert(draw(10) == 3);
    assert(draw(40) == 6);
    assert(draw(100) == 7);
    assert(draw(125) == 7);
    assert(draw(126) == -1); // final detail row hides the car before the far plane
    assert(draw(201) == -1);
    assert(draw(-2) == -1);
    assert(draw(10, 16) == -1);
    assert(draw(10, -16) == -1);
    std::cout << "ROM baseline: distance selects detail rows 0/3/6/7, then rejects far cars\n";
    wdc::visibility::configure(true, false, 1);
    for (float depth : {2.f, 10.f, 40.f, 100.f, 200.f}) assert(draw(depth) == 0);
    assert(draw(201) == -1); // detail does not bypass distance
    wdc::visibility::configure(true, false, 4);
    assert(draw(201) == 0);
    assert(draw(800) == 0);
    assert(draw(801) == -1);
    // A distance of 8 must remain distance, not overlap either detail bit.
    wdc::visibility::configure(false, false, 8);
    assert(draw(100) == 7);
    wdc::visibility::configure(true, false, 8);
    assert(draw(1600) == 0);
    assert(draw(1601) == -1);
    wdc::visibility::configure(true, false, 16);
    assert(draw(12800) == 0);
    assert(draw(12801) == -1);
    wdc::visibility::configure(true, false, 4);
    assert(draw(-2) == -1);
    assert(draw(10, 16) == -1);
    assert(draw(10, -16) == -1);
    // Preserve actual projected size for fading, not the comparison override.
    assert(draw(100) == 0);
    assert(std::bit_cast<float>(uint32_t(MEM_W(0x9B0, car))) == 2.5f);
    // Section visibility is independent of detail: distant cars must belong
    // to a submitted track section, while near cars bypass this membership test.
    MEM_W(0x3C4, car) = int32_t(packet);
    MEM_W(0x34, track) = int32_t(track + 0x400);
    MEM_W(0x400, track) = int32_t(sections);
    MEM_W(0, int32_t(0x8007E920)) = 0;
    assert(draw(40) == -1);
    assert(draw(10) == 0);
    MEM_W(0, int32_t(0x8007E920)) = 1;
    MEM_W(0, visibility_list) = int32_t(sections);
    assert(draw(40) == 0);
    // The car consumer follows the expanded host list beyond the original
    // 64-entry guest storage.
    MEM_W(0, int32_t(0x8007E920)) = 65;
    MEM_W(0, visibility_list) = 0;
    MEM_W(64 * 4, visibility_list) = int32_t(sections);
    assert(draw(40) == 0);
    MEM_W(0x3C4, car) = 0;
    wdc::visibility::configure(false, false, 1);
    assert(draw(40) == 6);
    assert(draw(201) == -1);
    // Each reason to leave a car out holds by itself, at any distance and detail.
    for (int distance : {1, wdc::visibility::unlimited_draw_distance}) for (bool full : {false, true}) {
        wdc::visibility::configure(full, false, distance);
        const int row = full ? 0 : 3;
        assert(draw(10) == row);
        MEM_W(0x2E0, scene) = int32_t(car); // the scene's own car, by its view
        for (int view = 0; view < 5; ++view) {
            MEM_W(0x74, scene) = view;
            assert(draw(10) == (view < 3 ? -1 : row));
        }
        MEM_W(0x2E0, scene) = MEM_W(0x74, scene) = 0;
        wdc::cheats::set_enabled(wdc::cheats::Cheat::InvisibleCars, true);
        assert(draw(10) == -1);
        wdc::cheats::set_enabled(wdc::cheats::Cheat::InvisibleCars, false);
        wdc::cheats::set_enabled(wdc::cheats::Cheat::SmallCars, true); // size on screen only
        assert(draw(10) == row && draw(-2) == -1 && draw(10, 16) == -1);
        wdc::cheats::set_enabled(wdc::cheats::Cheat::SmallCars, false);
        MEM_W(0xB68, car) = 1;
        assert(draw(10) == -1);
        MEM_W(0xB68, car) = 0;
    }
    wdc::visibility::configure(false, false, 1);
    std::cout << "Enhanced: full car detail, extended distance, retained near/side rejection, live restoration\n";

    // Scenery has a separate radial range. Exercise the original squared
    // distance calculation and rejection branch up to packet allocation.
    boundary_kind = 4;
    constexpr gpr scenery = track + 0x800, position = scenery + 0x40; // the position begins a joint
    MEM_W(0, scenery) = int32_t(empty_model);
    MEM_W(0x10, scenery) = int32_t(position);
    auto submit_scenery = [&](float x, float y) {
        put(position, 0, x);
        put(position, 4, y);
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000);
        ctx.r4 = scenery;
        if (setjmp(packet_boundary) != 0) return true;
        course_object_draw(rdram, &ctx);
        return false;
    };
    assert(submit_scenery(383, 0));
    assert(!submit_scenery(384, 0));
    assert(!submit_scenery(300, 300));
    assert(!submit_scenery(512, 0));
    wdc::visibility::configure(false, false, 2);
    assert(submit_scenery(512, 0));
    assert(submit_scenery(767, 0));
    assert(!submit_scenery(768, 0));
    wdc::visibility::configure(false, false, 8);
    assert(submit_scenery(512, 0));
    assert(submit_scenery(3071, 0));
    assert(!submit_scenery(3072, 0));
    wdc::visibility::configure(false, false, 16);
    assert(submit_scenery(3072, 0));
    assert(submit_scenery(24575, 0));
    assert(!submit_scenery(24576, 0));
    wdc::visibility::configure(false, true, 1);
    assert(!submit_scenery(512, 0));
    wdc::visibility::configure(false, false, 1);

    // Run the ROM's sort-table setup and insert projected track triangles
    // through its real depth rejection and packet writer.
    constexpr gpr commands = int32_t(0x80500010), primary_top = int32_t(0x80520000);
    constexpr gpr secondary_top = int32_t(0x80540000);
    MEM_W(0, render_mesh) = int32_t(mesh_ref);
    MEM_W(4, render_mesh) = int32_t(vertices);
    MEM_W(0, mesh_ref) = int32_t(mesh);
    MEM_W(8, mesh) = int32_t(polygon);
    MEM_W(0xC, mesh) = 1;
    MEM_W(0x10, mesh) = MEM_W(0x18, mesh) = int32_t(material);
    MEM_W(0, material) = MEM_W(4, material) = MEM_W(8, material) = int32_t(material + 0x40);
    MEM_H(0, polygon) = -64; // authored sort bias
    MEM_H(0xA, polygon) = 1;
    MEM_H(0xC, polygon) = 2;
    MEM_H(0xE, polygon) = -1; // triangle
    MEM_H(2, vertices + 16) = 200;
    MEM_H(0, vertices + 32) = 200;
    MEM_W(0, int32_t(0x8007EF48)) = 0;
    MEM_W(0, int32_t(0x8007EF4C)) = 0;
    MEM_W(0, int32_t(0x8007EF58)) = 0;
    put(scene, 0x60, 384);

    auto sort_triangle = [&](int scale, bool race, int depth, int buckets, bool expected) {
        wdc::visibility::configure(false, false, scale);
        MEM_W(0, int32_t(0x8007D848)) = int32_t(race ? 0x8000C560 : 0x8004E950);
        MEM_W(0, int32_t(0x8007ED40)) = int32_t(commands - 8);
        MEM_W(0, int32_t(0x8007ED84)) = int32_t(commands - 8);
        MEM_W(0, int32_t(0x8007FE70)) = int32_t(primary_top);
        MEM_W(0, int32_t(0x8007FE74)) = int32_t(secondary_top);
        for (int i = 0; i < 3; ++i) MEM_H(0xE, vertices + 16 * i) = depth * 32;

        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000);
        ctx.r4 = scene;
        scene_setup_depth_buckets(rdram, &ctx);
        const gpr tails = MEM_W(0, int32_t(0x8007ED9C));
        assert(MEM_W(0, int32_t(0x8007EDA0)) == buckets);
        assert(MEM_W(0, int32_t(0x8007ED98)) == int32_t(commands));
        assert(MEM_W(0, int32_t(0x8007ED84)) == int32_t(commands + 4 * buckets));
        const bool extended = buckets > 1152;
        assert(tails == (extended ? int32_t(0x807C0000) : primary_top - 4 * buckets));
        assert(MEM_W(0, int32_t(0x8007FE70)) == int32_t(extended ? primary_top : tails));
        assert(MEM_W(4 * (buckets - 1), tails) == int32_t(commands + 4 * (buckets - 1)));

        ctx.r4 = render_mesh;
        ctx.r5 = tails;
        ctx.r6 = buckets - 1;
        ctx.r7 = material;
        polygon_sort_into_buckets(rdram, &ctx);
        assert(MEM_W(0, int32_t(0x8007FE74)) == int32_t(secondary_top - (expected ? 0x40 : 0)));
        if (expected) {
            const int index = buckets - 1 - (3 * depth + 64);
            assert(MEM_W(4 * index, tails) == int32_t(secondary_top - 0x40));
        }
    };
    sort_triangle(1, true, 350, 1152, true);
    sort_triangle(1, true, 410, 1152, false);
    sort_triangle(2, true, 410, 2304, true);
    sort_triangle(8, true, 960, 4096, true);
    sort_triangle(16, true, 960, 4096, true);
    sort_triangle(16, false, 410, 1152, false);
    sort_triangle(1, true, 410, 1152, false);

    if (broken_link.empty()) compare_insertion(memory, sort_triangle);

    // Actual track depth->detail bucket and mode-remapping routines.
    first_pass_room();
    boundary_kind = 1;
    put(camera, 0, 1);
    auto track_detail = [&](int depth) {
        MEM_W(0xC, sections) = depth * 65536; // 16.16 world position
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000); ctx.r4 = sections;
        if (setjmp(packet_boundary) == 0) {
            track_section_draw(rdram, &ctx);
            std::abort();
        }
        return uint32_t(MEM_W(0x18, packet));
    };
    MEM_W(0, int32_t(0x8007E580)) = 0;
    assert(track_detail(47) == 0x100);
    assert(track_detail(48) == 0x200);
    assert(track_detail(288) == 0x4000);
    for (int mode : {0, 2}) for (int secondary : {0, 1}) {
        MEM_W(0, int32_t(0x8007E580)) = mode;
        MEM_W(0x7C, scene) = secondary;
        wdc::visibility::configure(false, true, 1);
        for (int depth : {0, 47, 48, 96, 144, 192, 240, 288, 500})
            assert(track_detail(depth) == 0x100);
    }
    wdc::visibility::configure(false, false, 1);
    MEM_W(0, int32_t(0x8007E580)) = 0;
    MEM_W(0x7C, scene) = 0;
    assert(track_detail(288) == 0x4000);
    // Real linked-list producer, relocated to host-reserved extended memory.
    boundary_kind = 2;
    MEM_W(0, int32_t(0x8007DF70)) = 1;
    MEM_W(0, int32_t(0x8007E574)) = 0;
    MEM_W(0x2E0, scene) = int32_t(car);
    MEM_W(0x34, track) = int32_t(track + 0x400);
    MEM_W(0x400, track) = int32_t(sections);
    auto ring = [&](int size, int ahead, int behind) {
        for (int i = 0; i < size; ++i) {
            const gpr node = sections + i * 0x40;
            MEM_W(0, node) = int32_t(sections + (i + 1) % size * 0x40);
            MEM_W(4, node) = int32_t(sections + (i + size - 1) % size * 0x40);
            MEM_B(0x1F, node) = 0; // no scenery-update work
        }
        MEM_B(0x1C, sections) = ahead;
        MEM_B(0x1D, sections) = behind;
    };
    auto track_list = [&](int scale, int size, int ahead, int behind) {
        wdc::visibility::configure(false, false, scale);
        MEM_W(0, int32_t(0x800B2980)) = 0x12345678;
        constexpr int capacity = wdc::visibility::max_track_sections;
        MEM_W(-4, visibility_list) = 0x12345678;
        MEM_W(capacity * 4, visibility_list) = 0x12345678;
        std::array<int32_t, capacity> previous{};
        for (int i = 0; i < capacity; ++i) previous[i] = MEM_W(i * 4, visibility_list);
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000);
        if (setjmp(packet_boundary) == 0) { track_list_visible_sections(rdram, &ctx); std::abort(); }
        assert(MEM_W(0, int32_t(0x800B2980)) == 0x12345678);
        const int count = MEM_W(0, int32_t(0x8007E920));
        assert(count == 1 + ahead + behind && count <= capacity);
        // The enhancement alternates while extending counts. The ROM emits
        // the current section and the entire forward run first, then backward.
        for (int i = 0; i <= ahead; ++i)
            assert(MEM_W(i * 4, visibility_list) == int32_t(sections + i * 0x40));
        for (int i = 1; i <= behind; ++i)
            assert(MEM_W((ahead + i) * 4, visibility_list) == int32_t(sections + (size - i) * 0x40));
        for (int i = count; i < capacity; ++i) assert(MEM_W(i * 4, visibility_list) == previous[i]);
        assert(MEM_W(-4, visibility_list) == 0x12345678);
        assert(MEM_W(capacity * 4, visibility_list) == 0x12345678);
    };
    // The ROM would read through a bad link in the middle of a walk. The port
    // stops first: tests/check_visibility_guard.py looks for the message.
    if (!broken_link.empty()) {
        std::signal(SIGABRT, [](int) { std::_Exit(73); });
        ring(32, 8, 8);
        const gpr at = sections + (broken_link.starts_with("ahead") ? 3 : 32 - 3) * 0x40 + (broken_link.starts_with("ahead") ? 0 : 4);
        MEM_W(0, at) = broken_link.ends_with("null") ? 0 : broken_link.ends_with("odd") ? int32_t(sections + 2) : 0x00123400;
        track_list(broken_link.starts_with("ahead") ? 1 : 16, 32, 8, 8);
        return 1;
    }
    ring(256, 8, 8);
    track_list(1, 256, 8, 8);
    track_list(2, 256, 16, 16);
    track_list(4, 256, 32, 32);
    track_list(8, 256, 64, 64);
    track_list(16, 256, 128, 127);
    ring(1100, 8, 8);
    track_list(16, 1100, 512, 511); // bounded safety cap
    ring(256, 8, 8);
    track_list(1, 256, 8, 8); // the unused slots still hold the previous pass's bytes
    ring(32, 0, 8);
    track_list(1, 32, 0, 8);
    ring(32, 8, 0);
    track_list(1, 32, 8, 0);
    ring(20, 8, 8);
    track_list(16, 20, 10, 9);
    ring(20, 0, 0);
    track_list(16, 20, 10, 9); // Unlimited follows valid links from zero authored counts
    ring(256, 8, 8);
    MEM_W(0, sections + 8 * 0x40) = 0; // invalid extension, original list valid
    track_list(2, 256, 8, 16);
    // Distance 8 alone must not enable the full track detail bit.
    boundary_kind = 1;
    wdc::visibility::configure(false, false, 8);
    assert(track_detail(288) == 0x4000);

    // Run the original arena initializer and descending allocator using the
    // New Zealand race's heap bounds. Only the primary and packet reservations may move.
    auto check_arena = [&](int scale, uint32_t size, bool expanded, uint32_t packets = 0x3C000, bool cars = false, bool detail = false) {
        constexpr int32_t heap = int32_t(0x800E3880);
        constexpr uint32_t top = 0x2EDAE0;
        const bool roomy = packets == 0x3C000 && (scale != 1 || cars || detail);
        const uint32_t packet_top = top - 0x8000, primary_top = roomy ? packet_top : packet_top - 2 * packets;
        MEM_W(0, int32_t(0x800924A0)) = heap;
        MEM_W(0, int32_t(0x800924A8)) = 0x4B000;
        MEM_W(0, int32_t(0x800924AC)) = top;
        wdc::visibility::configure(cars, detail, scale);
        recomp_context ctx{};
        ctx.r29 = int32_t(0x807FF000);
        ctx.r4 = size; ctx.r5 = packets; ctx.r6 = 0x8000;
        frame_arena_allocate(rdram, &ctx);
        assert(ctx.r29 == int32_t(0x807FF000));
        assert(MEM_W(0, int32_t(0x800B3838)) == ADD32(heap, top - 0x8000));
        assert(uint32_t(MEM_W(0, int32_t(0x800B3834))) == (roomy ? 0x80678000u : uint32_t(heap) + primary_top + packets));
        assert(uint32_t(MEM_W(0, int32_t(0x800B3830))) == (roomy ? 0x80600000u : uint32_t(heap) + primary_top));
        assert(uint32_t(MEM_W(0, int32_t(0x8007ED90))) * 8 == (roomy ? 2 * packets : packets));
        assert(uint32_t(MEM_W(0, int32_t(0x8007ED50))) ==
               (expanded ? 0x80700000u : uint32_t(heap) + primary_top - size));
        assert(uint32_t(MEM_W(0, int32_t(0x8007ED54))) * 8 == (expanded ? size * 2 : size));
        assert(uint32_t(MEM_W(0, int32_t(0x800924AC))) == (expanded ? primary_top : primary_top - size));
        assert(MEM_W(0, int32_t(0x800924A8)) == 0x4B000);
    };
    check_arena(1, 0x40000, false);
    check_arena(2, 0x40000, true);
    check_arena(8, 0x60000, true);
    check_arena(16, 0x40000, true);
    check_arena(16, 0x38000, false, 0x38000); // menu allocation remains unchanged
    check_arena(1, 0x40000, false, 0x3C000, true, false); // detail alone needs more packets
    check_arena(1, 0x40000, false, 0x3C000, false, true);
    std::cout << "Track: original/detail override, mode remaps, expanded list relocation, wrap and invalid extension\n";
}
