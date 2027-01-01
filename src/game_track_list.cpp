#include "game_track.h"
#include "game_visibility.h"
#include "guest_memory.h"
#include "scene_commands.h"
#include "guest_globals.h"
#include "guest_layouts.h"

extern "C" {
void vec3_subtract_in_place(uint8_t*, recomp_context*); // vector, vector: subtract in place
void vec3_from_fixed_point(uint8_t*, recomp_context*); // out float[3], fixed s32[3]
void matrix_level(uint8_t*, recomp_context*); // out matrix, camera, scale bits: prop facing
void course_sound_request(uint8_t*, recomp_context*); // positional sound source
void view_volume_prepare(uint8_t*, recomp_context*); // prepares the view volume
void view_volume_test_box(uint8_t*, recomp_context*); // corners, position, count: nonzero when outside it
void track_section_draw(uint8_t*, recomp_context*); // draws one section
void scene_memory_copy_matrix(uint8_t*, recomp_context*); // matrix: arena copy
void sdk_guScaleF(uint8_t*, recomp_context*); // out matrix, x, y, z scale bits
}

// track_list_visible_sections(): lists the track sections around the viewer, drops the
// ones outside the view and draws the rest, farthest first. Game thread.
// Sections are game-owned nodes with u32 links to the next and previous one, in
// word-swapped RDRAM. They live until the track is unloaded; no pointer to one
// is kept here after the call, except in the list.
//
// The list is the port's 1024-entry one at 807F2880, not the ROM's at
// 800B2880, which has no room for longer draw distances. It holds u32 section
// addresses, is rebuilt in every call and read by the car draw in the same
// frame. It can go back once draw distance no longer needs more than 64 entries.
//
// The loader joins a course's sections in a ring, so a link is never broken in
// the ROM's tracks. If one is, a null link that ends a walk leaves an empty
// entry, which every pass skips as in the ROM. The ROM would read through any
// other bad link; the port stops with a message before it does.
namespace {
using layout::Camera, layout::Car, layout::Matrix, layout::Model, layout::Scene;
using wdc::guest::address;
using wdc::track::CourseSound, wdc::track::Flight, wdc::track::Section;
namespace track = wdc::track;

constexpr int point_bytes = 6, box_corners = 8;
constexpr uint32_t scale = 0x3D000000; // float32 1/32

gpr entry(int index) { return address(globals::track_section_list.address + uint32_t(index) * 4); }
// The section at an index of the list, or 0 if it was left out.
gpr listed(uint8_t* rdram, int index) {
    const gpr section = AT_W(entry(index));
    if (section != 0) wdc_require_guest_range(section, Section::bytes, 4);
    return section;
}

// The section under the viewer: that of a recorded camera path or of the followed car.
gpr current_section(uint8_t* rdram, gpr scene) {
    gpr path = 0;
    uint32_t point = 0;
    if (const gpr recorded = globals::flight_camera(rdram); MEM_W(Scene::camera_mode, scene) == layout::flies && recorded != 0) {
        const gpr step = ADD32(recorded, globals::track_loaded_course(rdram) * Flight::place_bytes + Flight::places);
        path = MEM_W(MEM_HU(track::place_piece, step) * 4, MEM_W(track::road + track::entries, globals::track(rdram)));
        point = MEM_HU(track::place_segment, step);
    } else {
        const gpr car = MEM_W(Scene::car, scene);
        path = MEM_W(Car::road_piece, car);
        if (path != 0) point = MEM_W(Car::road_segment, car);
    }
    uint32_t section = 0;
    if (path != 0) {
        section = MEM_HU(track::nodes + track::node_section, ADD32(path, point * track::node_bytes)) & 0x8FFF;
        if (section & 0x8000) section = AT_HU(ADD32(MEM_W(track::drawn_sections, path), (section & 0xFFF) * 2));
        if (section == 0xFFFF) return 0;
    }
    return AT_W(ADD32(MEM_W(track::sections + track::entries, globals::track(rdram)), section * 4));
}

// Shorter for a four-way screen, and in coarser steps for a secondary view.
int range(uint8_t* rdram, gpr scene, int authored) {
    if (globals::scene_count(rdram) == 4 && !wdc::visibility::split_in_full()) {
        if (authored >= 2) --authored;
        if (authored >= 8) --authored;
        return authored;
    }
    if (MEM_W(Scene::secondary, scene) == 0 || wdc::visibility::full_mirror()) return authored;
    return authored >> 3 < 2 ? 2 : authored >> 3;
}
}

extern "C" void track_list_visible_sections(uint8_t* rdram, recomp_context* ctx) {
    if (globals::draw_track(rdram) == 0) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x98);
    const gpr start = current_section(rdram, globals::active_scene(rdram));
    if (start == 0) return;
    wdc_require_guest_range(start, Section::bytes, 4);

    frame.call(sdk_guScaleF, globals::scratch_matrix, scale, scale, scale);
    frame.call(vec3_subtract_in_place, globals::scratch_matrix + Matrix::position, ADD32(globals::scene_camera(rdram), Camera::position));
    globals::track_section_matrix(rdram) = int32_t(frame.call(scene_memory_copy_matrix, globals::scratch_matrix));
    frame.call(matrix_level, globals::scratch_matrix, int32_t(globals::scene_camera(rdram)), scale);
    globals::track_prop_matrix(rdram) = int32_t(frame.call(scene_memory_copy_matrix, globals::scratch_matrix));

    const gpr scene = globals::active_scene(rdram);
    int ahead = range(rdram, scene, MEM_BU(Section::sections_ahead, start)), behind = range(rdram, scene, MEM_BU(Section::sections_behind, start));
    wdc::visibility::extend_sections(rdram, uint32_t(start), ahead, behind);

    // This section and those ahead of it, then those behind.
    int count = 0;
    AT_W(entry(count++)) = int32_t(start);
    const auto walk = [&](int link, int steps) {
        gpr node = start;
        for (int i = 0; i < steps; ++i) {
            wdc_require_guest_range(node, Section::bytes, 4);
            AT_W(entry(count++)) = int32_t(node = MEM_W(link, node));
        }
    };
    walk(Section::next, ahead);
    walk(Section::previous, behind);
    globals::track_visible_sections(rdram) = count;

    if (MEM_W(Scene::secondary, scene) == 0) {
        for (int i = int32_t(globals::track_visible_sections(rdram)) - 1; i >= 0; --i) {
            const gpr section = listed(rdram, i);
            if (section == 0) continue;
            const gpr first = MEM_W(Section::sounds, section), last = ADD32(first, MEM_BU(Section::sound_count, section) * CourseSound::bytes);
            for (gpr sound = first; sound != last; sound = ADD32(sound, CourseSound::bytes)) frame.call(course_sound_request, sound);
        }
    }

    // The current section always stays.
    frame.call(view_volume_prepare);
    const gpr position = frame.local(0x40);
    for (int i = int32_t(globals::track_visible_sections(rdram)) - 1; i > 0; --i) {
        const gpr section = listed(rdram, i);
        if (section == 0) continue;
        frame.call(vec3_from_fixed_point, position, ADD32(section, Section::position));
        // The model's last eight points are the corners of its bounding box.
        const gpr model = MEM_W(Section::model, section);
        const gpr corners = ADD32(MEM_W(Model::points, model), int32_t(MEM_W(Model::point_count, model)) * point_bytes - box_corners * point_bytes);
        if (frame.call(view_volume_test_box, corners, position, box_corners) != 0) AT_W(entry(i)) = 0;
    }

    wdc::scene::command(rdram, 0x0403F870, uint32_t(globals::scene_view_matrix(rdram)) & 0xFFFFFF);
    for (int i = int32_t(globals::track_visible_sections(rdram)) - 1; i >= 0; --i)
        if (const gpr section = listed(rdram, i); section != 0) frame.call(track_section_draw, section);
}
