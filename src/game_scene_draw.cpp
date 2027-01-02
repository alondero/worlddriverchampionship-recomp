#include "game_car.h"
#include "game_track.h"
#include "game_track_seams.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "game_visibility.h"
#include "guest_memory.h"
#include "race_rules.h"
#include "scene_commands.h"
#ifndef WDC_ORACLE
#include "game_frame_list.h"
#include "render3d.h"
#endif

#include <initializer_list>

extern "C" {
void smoke_queue_car(uint8_t*, recomp_context*); // smoke: queues a car's puffs when they are near
void smoke_draw_car_queue(uint8_t*, recomp_context*); // node's draw: smoke puffs
void scene_build_fog_table(uint8_t*, recomp_context*); // scene, position, direction: builds its fog table
void scene_make_mirror(uint8_t*, recomp_context*); // scene, secondary: build
void scene_mirror_course(uint8_t*, recomp_context*); // scene, flipped: whether the course is mirrored
void scene_place(uint8_t*, recomp_context*); // scene, left, top, width, height
void scene_set_plain_background(uint8_t*, recomp_context*); // scene, plain: a plain background instead of the sky
void scene_set_background_color(uint8_t*, recomp_context*); // scene, red, green, blue: background
void scene_set_visible(uint8_t*, recomp_context*); // scene, shown
void scene_pixels_per_unit(uint8_t*, recomp_context*); // scene: pixels per unit of width at depth 1
void scene_empty_draw_list(uint8_t*, recomp_context*); // scene: empties its node list
void scene_set_draw_range(uint8_t*, recomp_context*); // scene, draw range bits
void scene_draw_cars(uint8_t*, recomp_context*); // submits every simulated car
void scene_setup_depth_buckets(uint8_t*, recomp_context*); // scene: sets up the depth buckets
void camera_setup_projection(uint8_t*, recomp_context*); // camera, width bits, height bits, range bits: view and projection
void camera_reset(uint8_t*, recomp_context*); // camera: resets it
void chase_camera_reset(uint8_t*, recomp_context*); // chase camera: resets it
void trackside_camera_reset(uint8_t*, recomp_context*); // trackside camera: resets it
void vec2_angle(uint8_t*, recomp_context*); // f12 x, f14 y: heading angle
void vec3_dot(uint8_t*, recomp_context*); // vector, vector: dot product
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void matrix_copy(uint8_t*, recomp_context*); // to, from: copy matrix
void course_object_draw(uint8_t*, recomp_context*); // object: submits one freestanding course object
void sky_draw(uint8_t*, recomp_context*); // track: queues the sky
void track_list_visible_sections(uint8_t*, recomp_context*); // queues the visible track sections
void tire_marks_age_and_draw(uint8_t*, recomp_context*); // tire marks: queues them
void rsp_set_viewport(uint8_t*, recomp_context*); // left, top, width (negative mirrors), height: viewport
void frame_fill_rectangle(uint8_t*, recomp_context*); // left, top, width, height, red, green, blue: fill
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void frame_keep_view_edges_sharp(uint8_t*, recomp_context*); // left, top, width, height: smooth edges along its inside
void sky_draw_model(uint8_t*, recomp_context*); // node's draw: sky
void mesh_draw_one_shade(uint8_t*, recomp_context*); // node's draw: depth sorted mesh
void course_object_draw_model(uint8_t*, recomp_context*); // node's draw: freestanding object
void polygon_set_guard_band(uint8_t*, recomp_context*); // viewport: sets the clipping guard band
void packet_append_lists_to_bucket(uint8_t*, recomp_context*); // bucket, material, display list, extra: adds a command to it
void track_section_draw_model(uint8_t*, recomp_context*); // node's draw: track section
void car_draw_queued(uint8_t*, recomp_context*); // node's draw: car part
void car_order_draw(uint8_t*, recomp_context*); // draws the cars that were put aside
void car_order_forget(uint8_t*, recomp_context*); // forgets the cars that were put aside
void glow_draw_by_visibility(uint8_t*, recomp_context*); // glow: draws it by how much of it shows
void glow_reset_scene(uint8_t*, recomp_context*); // scene: resets the glows of the sun and the cars
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void scene_memory_reflection_vectors(uint8_t*, recomp_context*); // arena reflection vectors, 0x20 bytes
void draw_memory_display_list(uint8_t*, recomp_context*); // command count: arena display list
void hud_draw_race(uint8_t*, recomp_context*); // draws the active scene's race panel
void sdk_guLookAtReflectF(uint8_t*, recomp_context*); // out matrix, out vectors, eye, target, up: reflection
void wdc_distance3(uint8_t*, recomp_context*); // point, point: f0
void scene_reset(uint8_t*, recomp_context*);
void scene_update_reflections_and_car_views(uint8_t*, recomp_context*);
void scene_per_car_step_empty(uint8_t*, recomp_context*);
void scene_prepare_second_pass(uint8_t*, recomp_context*);
void scene_queue_smoke(uint8_t*, recomp_context*);
void scene_prepare_depth_buckets(uint8_t*, recomp_context*);
void car_forget_light_positions(uint8_t*, recomp_context*);
void scene_update_car_distance(uint8_t*, recomp_context*);
}

// Drawing one scene, in two passes per frame. The first gives the
// geometry to the BOSS microcode and queues a node for each thing it transforms;
// the second waits for each node's vertices and writes the RDP display list.
// Every scene of the frame has its first pass before any has its second. Game thread.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;

using layout::Camera, layout::Command, layout::Node, layout::Scene, layout::Vec3, layout::Viewport;

constexpr int scene_count = 4;                    // two players, each with a mirror behind it
constexpr int information = 0xA;                  // a race mode without cars

// Bits of a face's flags. The low 4 hide it on a course, bits 8 to 14 by distance.
constexpr int in_front_view = 0x20, outside_target_speed = 0x80, in_other_views = 0x8000;

// Glows of src/game_glow.cpp, four for a car, head lights first.
constexpr int glow_bytes = 0x7C, car_glow_bytes = 4 * glow_bytes;
constexpr int glow_depth = 0x30, glow_brightness = 0x58, glow_scale = 0x60; // float32

// Two lights of the RSP, whose directions are the reflections' axes. A light has
// its color twice.
constexpr int light_bytes = 0x10, light_green = 1, light_green_again = 5; // u8

// Of inverse_viewport, all s32: minus the middle, and 1 / scale in 16.16.
constexpr int minus_center_x = 0x0, minus_center_y = 0x4, inverse_scale_x = 0x8, inverse_scale_y = 0xC;

// Types of the nodes of the draw list. Bits of the type say what must be set up
// before the first such node.
enum NodeType { SkyNode = 0x102, CarNode = 0x300, SectionNode = 0x301, MeshNode = 0x304, ObjectNode = 0x305, SmokeNode = 0x306, LateCarsNode = 0x307 };
constexpr int needs_buckets = 0x100, needs_fog_color = 0x200;

// Coloured spans of the profiler's third bar. `label` is the text in the ROM.
struct Span { int red, green, blue; uint32_t label; };
constexpr Span calc_sky{0x40, 0xC0, 0xFF, rom_text::calc_sky.address}, calc_boxes{0x60, 0x40, 0x20, rom_text::calc_boxes.address},
    calc_skins{0xFF, 0x90, 0, rom_text::calc_skins.address}, calc_cars{0, 0xC0, 0, rom_text::calc_cars.address};
constexpr Span draw_readouts{0xFF, 0, 0x80, rom_text::draw_readouts.address}, other{0xFF, 0xFF, 0, 0};
void profile(const Frame& frame, const Span& span) {
    frame.call(profiler_start_span, 2, span.red, span.green, span.blue, int32_t(span.label));
}

struct Drawing { int type; Span span; recomp_func_t* draw; };
const Drawing drawings[] = {
    {SectionNode, {0x60, 0x40, 0x20, rom_text::draw_boxes.address}, track_section_draw_model},  // "Draw boxes"
    {CarNode, {0, 0xC0, 0, rom_text::draw_cars.address}, car_draw_queued},            // "Draw cars"
    {MeshNode, {0x30, 0x30, 0x30, rom_text::draw_bucketed_objects.address}, mesh_draw_one_shade},     // "Draw bucketed objects"
    {ObjectNode, {0xFF, 0x90, 0, rom_text::draw_skins.address}, course_object_draw_model},      // "Draw skins"
    {SmokeNode, {0xC0, 0xC0, 0xC0, rom_text::draw_stamps.address}, smoke_draw_car_queue},    // "Draw stamps"
    {LateCarsNode, {0x80, 0xFF, 0x80, rom_text::draw_all_cars.address}, car_order_draw}, // "Draw all cars"
    {SkyNode, {0x40, 0xC0, 0xFF, rom_text::draw_sky.address}, sky_draw_model},      // "Draw sky"
};

// Whether the scene is drawn. A mirror goes when the view before it, its own
// player's, looks back.
bool visible(uint8_t* rdram, gpr scene) {
    if (MEM_W(Scene::shown, scene) == 0) return false;
    return MEM_W(Scene::secondary, scene) == 0 || MEM_W(Scene::look_back, ADD32(scene, -Scene::bytes)) == 0;
}
// A player's own view with everything in it, see wdc::visibility::split_detail.
bool front_view_in_full(uint8_t* rdram, gpr scene) {
    return wdc::visibility::full_views(globals::scene_count(rdram)) && MEM_W(Scene::secondary, scene) == 0;
}
bool weather_has(uint8_t* rdram, int flag) { return (MEM_W(layout::Weather::flags, globals::weather(rdram)) & flag) != 0; }
}

// scene_queue_smoke(): queues the smoke of every car, only in the front view of
// one player, or of both if they see all detail.
extern "C" void scene_queue_smoke(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(Scene::secondary, globals::active_scene(rdram)) != 0 || !wdc::visibility::full_views(globals::scene_count(rdram)) || globals::draw_track(rdram) == 0) return;
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i)
        if (const gpr puffs = MEM_W(layout::Car::smoke, wdc::car::object(i))) frame.call(smoke_queue_car, puffs);
}

// scene_queue_geometry(scene): the first pass. Makes the scene active, loads its
// camera and queues sky, track, tire marks, course objects, cars and smoke.
extern "C" void scene_queue_geometry(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    wdc_require_guest_range(scene, Scene::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    if (!visible(rdram, scene)) return;
    const auto get = [&](int field) { return int32_t(MEM_W(field, scene)); };
    frame.call(scene_empty_draw_list, scene);
    globals::active_scene(rdram) = int32_t(scene);
    globals::scene_camera(rdram) = get(Scene::active_camera);
    frame.call(camera_setup_projection, get(Scene::active_camera), float(get(Scene::width)), float(get(Scene::height)), load_float(rdram, scene, Scene::draw_range));
    frame.call(scene_pixels_per_unit, scene);
    frame.call(scene_update_reflections_and_car_views);
    frame.call(rsp_set_viewport, get(Scene::left), get(Scene::top), get(Scene::mirrored) != 0 ? -get(Scene::width) : get(Scene::width), get(Scene::height));
    const gpr eye = get(Scene::active_camera);
    frame.call(scene_build_fog_table, scene, ADD32(eye, Camera::position), eye);
#ifndef WDC_ORACLE
    wdc::render3d::begin_view(rdram, scene); // what follows is then recorded, not queued
#endif

    // The second pass restores these.
    frame.call(matrix_copy, ADD32(scene, Scene::saved_matrix), globals::view_projection_matrix);
    MEM_H(Scene::saved_perspective, scene) = globals::perspective_scale(rdram);
    MEM_W(Scene::saved_viewport, scene) = globals::viewport(rdram);
    wdc::scene::command(rdram, 0x06000010, globals::perspective_scale(rdram));
    wdc::scene::command(rdram, 0x0403F870, uint32_t(globals::scene_view_matrix(rdram)) & 0xFFFFFF);

    if (get(Scene::plain) != 1) {
        profile(frame, calc_sky);
        frame.call(sky_draw, globals::track);
    }
    profile(frame, calc_boxes);
    frame.call(track_list_visible_sections);
    frame.call(tire_marks_age_and_draw, globals::skid_marks);
    if (get(Scene::secondary) == 0 || wdc::visibility::full_mirror()) {
        const auto data = [&] { return gpr(globals::track(rdram)); };
        profile(frame, calc_skins);
        for (int32_t i = 0; i < int32_t(MEM_W(wdc::track::object_count, data())); ++i)
            frame.call(course_object_draw, ADD32(MEM_W(wdc::track::objects, data()), i * wdc::track::CourseObject::bytes));
    }
    profile(frame, calc_cars);
    if (globals::next_race_kind(rdram) == information) return;
    frame.call(scene_draw_cars);
    if (front_view_in_full(rdram, scene)) frame.call(scene_queue_smoke);
}

// scene_prepare_depth_buckets(scene): sets up the depth buckets.
extern "C" void scene_prepare_depth_buckets(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(scene_setup_depth_buckets, gpr(ctx->r4));
}

// scene_draw_nodes(scene): the second pass. Draws the queued nodes in their
// order, then glows, the frame around the view and the race panel.
extern "C" void scene_draw_nodes(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    wdc_require_guest_range(scene, Scene::bytes, 4);
    const Frame frame(rdram, ctx, 0x70);
    if (!visible(rdram, scene)) return;
    const auto get = [&](int field) { return int32_t(MEM_W(field, scene)); };
    const auto on_view = [&](recomp_func_t* function, int grow = 0) {
        frame.call(function, get(Scene::left) - grow, get(Scene::top) - grow, get(Scene::width) + 2 * grow, get(Scene::height) + 2 * grow);
    };

    globals::polygon_winding(rdram) = get(Scene::mirrored) != 0 ? -1 : 0;
    globals::car_drawn_detail(rdram) = get(Scene::secondary) != 0 && !wdc::visibility::full_mirror();
    if (int32_t(globals::car_drawn_detail(rdram)) < int32_t(globals::car_least_detail(rdram))) globals::car_drawn_detail(rdram) = globals::car_least_detail(rdram);
    globals::active_scene(rdram) = int32_t(scene);
    globals::scene_camera(rdram) = get(Scene::active_camera);
    globals::viewport(rdram) = get(Scene::saved_viewport);
    globals::perspective_scale(rdram) = MEM_HU(Scene::saved_perspective, scene);
    frame.call(matrix_copy, globals::view_projection_matrix, ADD32(scene, Scene::saved_matrix));
    const auto hide = [&](int choices, int hidden) { globals::hidden_faces(rdram) = (globals::hidden_faces(rdram) & 0xFFFF & ~choices) | hidden; };
    hide(outside_target_speed, globals::target_speeds_shown(rdram) != 0 ? 0 : outside_target_speed);
    hide(in_front_view | in_other_views, front_view_in_full(rdram, scene) ? in_front_view : in_other_views);

    frame.call(scene_prepare_second_pass);
    globals::bucket_heads(rdram) = 0;
    on_view(frame_set_scissor);
    // Without a sky, or when the camera looks steeply down, the background is
    // plain, with as much fog as there is at the end of the view.
    if (get(Scene::plain) == 1 || load_float(rdram, get(Scene::active_camera), Camera::forward + Vec3::z) < -0.5f) {
        const auto channel = [&](int i) {
            const int32_t base = MEM_BU(Scene::background + i, scene);
            return int32_t(((MEM_BU(Scene::fog_color + i, scene) - base) * int32_t(MEM_BU(Scene::fog_amount, scene))) >> 8) + base;
        };
        frame.call(frame_fill_rectangle, get(Scene::left), get(Scene::top), get(Scene::width), get(Scene::height), channel(0), channel(1), channel(2));
    }
    frame.call(polygon_set_guard_band, int32_t(globals::viewport(rdram)));
    globals::nearest_reciprocal(rdram) = int32_t(0x80000000u / (uint32_t(globals::perspective_scale(rdram)) << 5)); // 2^31, not an address

#ifndef WDC_ORACLE
    // The view as one rectangle that stands for it.
    const uint32_t recorded = wdc::render3d::end_view(scene);
    if (recorded != 0) {
        namespace list = wdc::frame_list;
        list::List commands = list::begin(rdram, frame, 8);
        commands(list::pipe_sync);
        commands(list::cycle_type, list::fill_cycle);
        commands(list::fill_color, recorded);
        commands.rectangle(get(Scene::left), get(Scene::top), get(Scene::left) + get(Scene::width) - 1, get(Scene::top) + get(Scene::height) - 1);
        commands(list::pipe_sync);
        commands(list::cycle_type, list::one_cycle);
        commands(list::end_list);
    }
#else
    constexpr uint32_t recorded = 0;
#endif

    bool fog_color_set = false;
#ifndef WDC_ORACLE
    bool in_sections = false;
#endif
    for (gpr node = get(Scene::first_node); node != 0; node = MEM_W(Node::next, node)) {
        if (globals::bucket_heads(rdram) == 0 && (MEM_W(Node::type, node) & needs_buckets)) frame.call(scene_prepare_depth_buckets, scene);
        if (!fog_color_set && (MEM_W(Node::type, node) & needs_fog_color)) {
            // SetFogColor with half alpha, in the farthest bucket.
            const gpr list = frame.call(draw_memory_display_list, 2);
            frame.call(packet_append_lists_to_bucket, 0, globals::scene_fog_material, list, 0);
            const auto channel = [&](int i) { return uint32_t(MEM_BU(Scene::fog_color + i, globals::active_scene(rdram))); };
            MEM_W(Command::first, list) = 0xF8000000;
            MEM_W(Command::second, list) = channel(0) << 24 | channel(1) << 16 | channel(2) << 8 | 0x80;
            MEM_W(Command::bytes + Command::first, list) = 0xDF000000;
            MEM_W(Command::bytes + Command::second, list) = 0;
            fog_color_set = true;
        }
        const int32_t type = MEM_W(Node::type, node);
#ifndef WDC_ORACLE
        // The sections follow one another.
        if (type == SectionNode && !in_sections) wdc::seams::begin_view(rdram);
        if (type != SectionNode && in_sections) wdc::seams::fill_edges(rdram, ctx);
        in_sections = type == SectionNode;
#endif
        for (const Drawing& drawing : drawings) {
            if (drawing.type != type) continue;
            profile(frame, drawing.span);
            if (type == LateCarsNode) frame.call(drawing.draw);
            else frame.call(drawing.draw, ADD32(node, Node::content));
            break;
        }
    }
#ifndef WDC_ORACLE
    if (in_sections) wdc::seams::fill_edges(rdram, ctx);
#endif

    if (recorded == 0 && get(Scene::secondary) == 0 && weather_has(rdram, layout::has_lamps)) {
        for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) {
            const int lights = MEM_W(layout::Car::braking, wdc::car::object(i)) != 0 ? 4 : 2;
            for (int j = 0; j < lights; ++j) {
                const gpr glow = ADD32(scene, Scene::car_glows + i * car_glow_bytes + j * glow_bytes);
                const float depth = load_float(rdram, glow, glow_depth);
                const float scale = depth < 16.0f ? 6.25f : 100.0f / depth;
                store_float(rdram, glow, glow_scale, load_float(rdram, glow, glow_brightness) * scale);
                frame.call(glow_draw_by_visibility, glow);
            }
        }
    }
    if (recorded == 0 && get(Scene::secondary) == 0 && wdc::visibility::full_views(globals::scene_count(rdram)) && weather_has(rdram, layout::has_sun) && !wdc::race_rules::race.air.rain)
        frame.call(glow_draw_by_visibility, ADD32(scene, Scene::sun_glow));

    on_view(frame_keep_view_edges_sharp);
    if (get(Scene::secondary) != 0) {
        // A mirror's frame is two lines thick.
        on_view(frame_set_scissor, 1);
        on_view(frame_keep_view_edges_sharp, 1);
        on_view(frame_set_scissor);
    }
    profile(frame, draw_readouts);
    frame.call(hud_draw_race);
    profile(frame, other);
}

// scene_reset(scene): the state a scene has before a race sets it up.
extern "C" void scene_reset(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    wdc_require_guest_range(scene, Scene::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto set = [&](int field, int32_t value) { MEM_W(field, scene) = value; };
    frame.call(scene_place, scene, 80, 60, 160, 120);
    frame.call(scene_set_draw_range, scene, 384.0f);
    frame.call(scene_make_mirror, scene, 0);
    frame.call(scene_mirror_course, scene, 0);
    set(Scene::mirror, 0);
    frame.call(scene_set_plain_background, scene, 0);
    frame.call(scene_set_background_color, scene, 0x50, 0x70, 0xB0);
    frame.call(scene_set_visible, scene, 0);
    for (int field : {Scene::active_camera, Scene::car, Scene::unknown_2E4, Scene::key, Scene::attract_left}) set(field, 0);
    set(Scene::attract_view, 5);
    set(Scene::hold, -1);
    set(Scene::cut_frames, 1);
    set(Scene::restart, 1);
    for (int field : {Scene::sign_since, Scene::hud_level, Scene::hud_overridden}) set(field, 0);
    frame.call(camera_reset, ADD32(scene, Scene::car_camera));
    frame.call(trackside_camera_reset, ADD32(scene, Scene::key_camera));
    frame.call(chase_camera_reset, ADD32(scene, Scene::chase_camera));
    set(Scene::look_back, 0);
    set(Scene::camera_mode, 0);
    frame.call(glow_reset_scene, scene);
}

// scenes_reset(): resets the four scenes.
extern "C" void scenes_reset(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < scene_count; ++i) frame.call(scene_reset, address(globals::scenes.address + uint32_t(i) * Scene::bytes));
}

// scene_update_reflections_and_car_views(): what the cars need of the active camera: the vectors
// their reflections use, and where each car is in the view.
extern "C" void scene_update_reflections_and_car_views(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    if (globals::draw_reflections(rdram) != 0) {
        const gpr vectors = frame.call(scene_memory_reflection_vectors);
        globals::reflection_vectors(rdram) = int32_t(vectors);
        const auto axis = [&](int offset) { return load_float(rdram, globals::scene_camera(rdram), offset); };
        frame.call(sdk_guLookAtReflectF, globals::scratch_matrix, vectors, 0.0f, 0.0f, 0.0f, axis(Camera::forward), axis(Camera::forward + Vec3::y), axis(Camera::forward + Vec3::z),
                   axis(Camera::up), axis(Camera::up + Vec3::y), axis(Camera::up + Vec3::z));
        // Takes out the green the library gives the second vector's light.
        MEM_B(light_bytes + light_green_again, vectors) = 0;
        MEM_B(light_bytes + light_green, vectors) = MEM_BU(light_bytes + light_green_again, vectors);
    }
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) frame.call(scene_update_car_distance, wdc::car::object(i));
}

// scene_per_car_step_empty(): does nothing, once for each car.
extern "C" void scene_per_car_step_empty(uint8_t*, recomp_context*) {
}

// scene_prepare_second_pass(): prepares the second pass of the active scene: the
// sky column places a car's reflections, the viewport's inverse clips polygons.
extern "C" void scene_prepare_second_pass(uint8_t* rdram, recomp_context* ctx) {
    constexpr float columns_per_radian = 81.4873276f; // 512 for a turn
    const Frame frame(rdram, ctx, 0x28);
    const auto eye = [&] { return gpr(globals::scene_camera(rdram)); };
    const float heading = frame.call_float(vec2_angle, load_float(rdram, eye(), Vec3::x), load_float(rdram, eye(), Vec3::y));
    globals::car_reflection_column(rdram) = ((int32_t(MEM_W(Camera::travelled, eye())) >> 6) - TRUNC_W_S(heading * columns_per_radian) + 511) & 511;
    const auto view = [&](int field) { return int32_t(MEM_H(field, globals::viewport(rdram))); };
    MEM_W(inverse_scale_x, globals::inverse_viewport) = 0x10000 / view(Viewport::scale_x);
    MEM_W(inverse_scale_y, globals::inverse_viewport) = 0x10000 / view(Viewport::scale_y);
    MEM_W(minus_center_x, globals::inverse_viewport) = -view(Viewport::center_x);
    MEM_W(minus_center_y, globals::inverse_viewport) = -view(Viewport::center_y);
    frame.call(car_order_forget);
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) frame.call(scene_per_car_step_empty);
}

// car_forget_light_positions(car): lets its lights be placed anew this frame.
extern "C" void car_forget_light_positions(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    MEM_W(layout::Car::drawn_this_frame, car) = 0;
    MEM_W(layout::Car::shadow_done, car) = 0;
}

// cars_forget_light_positions(): the same for every car, once per frame.
extern "C" void cars_forget_light_positions(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) frame.call(car_forget_light_positions, wdc::car::object(i));
}

// scene_update_car_distance(car): its distance from the active camera, and how far it
// is along the camera's forward and left axes. World units.
extern "C" void scene_update_car_distance(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const gpr offset = frame.local(0x1C), place = ADD32(car, layout::Car::position);
    const auto eye = [&](int field) { return ADD32(globals::scene_camera(rdram), field); };
    store_float(rdram, car, layout::Car::view_range, frame.call_float(wdc_distance3, eye(Camera::position), place));
    frame.call(vec3_subtract, offset, place, eye(Camera::position));
    store_float(rdram, car, layout::Car::view_depth, frame.call_float(vec3_dot, eye(Camera::forward), offset));
    store_float(rdram, car, layout::Car::view_side, frame.call_float(vec3_dot, eye(Camera::left), offset));
}
