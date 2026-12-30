#include "game_car.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include "guest_memory.h"
#include "scene_commands.h"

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

// Drawing one 0x1418-byte scene, in two passes per frame. The first gives the
// geometry to the BOSS microcode and queues a node for each thing it transforms;
// the second waits for each node's vertices and writes the RDP display list.
// Every scene of the frame has its first pass before any has its second. Game thread.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;

constexpr uint32_t scene_bytes = 0x1418;
constexpr int scene_count = 4;                    // two players, each with a mirror behind it
constexpr int information = 0xA;                  // a race mode without cars
constexpr int weather_flags = 0x14, sun_glows = 2, lights_glow = 4;

// Bits of a face's flags. The low 4 hide it on a course, bits 8 to 14 by distance.
constexpr int in_front_view = 0x20, outside_target_speed = 0x80, in_other_views = 0x8000;

// Scene fields.
constexpr int left = 0x0, top = 0x4, width = 0x8, height = 0xC, saved_viewport = 0x18, saved_matrix = 0x1C,
    saved_perspective = 0x5C, draw_range = 0x60, shown = 0x64, first_node = 0x68, look_back = 0x78, secondary = 0x7C,
    mirrored = 0x84, mirror = 0x88, plain = 0x8C, background = 0x90, car_camera = 0x9C, chase = 0x11C, key_camera = 0x224,
    attract_left = 0x2B0, attract_view = 0x2B4, hold = 0x2B8, key_field = 0x2C0, active_camera = 0x2DC,
    car_field = 0x2E0, unknown_2E4 = 0x2E4, hud_shown = 0x2E8, hud_overridden = 0x2EC, sun_glow = 0x2F4, car_glows = 0x370,
    fog_color = 0x13FC, fog_amount = 0x13FF, camera_mode = 0x1400, cut_frames = 0x140C, restart = 0x1410,
    sign_since = 0x1414;

// Glows: 0x7C bytes each, four for a car, head lights first.
constexpr int glow_bytes = 0x7C, car_glow_bytes = 0x1F0;
constexpr int glow_depth = 0x30, glow_brightness = 0x58, glow_size = 0x60;

// Camera: float32 forward, right and up at +0, +10 and +20, then its position.
constexpr int right = 0x10, up = 0x20, position = 0x30, travelled = 0x50;

// Car fields.
constexpr int car_position = 0x44, braking = 0x2E8, view_depth = 0x624, view_side = 0x628, range = 0x630,
    light_poses = 0x9F8, light_fixed = 0x9FC, smoke = 0xB78;

// A queued node: next, type, then what its draw takes. Bits of the type say
// what must be set up before the first such node.
enum Node { Sky = 0x102, Car = 0x300, Section = 0x301, Mesh = 0x304, Object = 0x305, Smoke = 0x306, LateCars = 0x307 };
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
    {Section, {0x60, 0x40, 0x20, rom_text::draw_boxes.address}, track_section_draw_model},  // "Draw boxes"
    {Car, {0, 0xC0, 0, rom_text::draw_cars.address}, car_draw_queued},            // "Draw cars"
    {Mesh, {0x30, 0x30, 0x30, rom_text::draw_bucketed_objects.address}, mesh_draw_one_shade},     // "Draw bucketed objects"
    {Object, {0xFF, 0x90, 0, rom_text::draw_skins.address}, course_object_draw_model},      // "Draw skins"
    {Smoke, {0xC0, 0xC0, 0xC0, rom_text::draw_stamps.address}, smoke_draw_car_queue},    // "Draw stamps"
    {LateCars, {0x80, 0xFF, 0x80, rom_text::draw_all_cars.address}, car_order_draw}, // "Draw all cars"
    {Sky, {0x40, 0xC0, 0xFF, rom_text::draw_sky.address}, sky_draw_model},      // "Draw sky"
};

// Whether the scene is drawn. A mirror goes when the view before it, its own
// player's, looks back.
bool visible(uint8_t* rdram, gpr scene) {
    if (MEM_W(shown, scene) == 0) return false;
    return MEM_W(secondary, scene) == 0 || MEM_W(look_back, ADD32(scene, -int(scene_bytes))) == 0;
}
bool front_view_of_one_player(uint8_t* rdram, gpr scene) {
    return globals::scene_count(rdram) == 2 && MEM_W(secondary, scene) == 0;
}
bool weather_has(uint8_t* rdram, int flag) { return (MEM_W(weather_flags, globals::weather(rdram)) & flag) != 0; }
}

// scene_queue_smoke(): queues the smoke of every car, only in the front view of
// one player.
extern "C" void scene_queue_smoke(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(secondary, globals::active_scene(rdram)) != 0 || globals::scene_count(rdram) != 2 || globals::draw_track(rdram) == 0) return;
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i)
        if (const gpr puffs = MEM_W(smoke, wdc::car::object(i))) frame.call(smoke_queue_car, puffs);
}

// scene_queue_geometry(scene): the first pass. Makes the scene active, loads its
// camera and queues sky, track, tire marks, course objects, cars and smoke.
extern "C" void scene_queue_geometry(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    wdc_require_guest_range(scene, scene_bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    if (!visible(rdram, scene)) return;
    const auto get = [&](int field) { return int32_t(MEM_W(field, scene)); };
    frame.call(scene_empty_draw_list, scene);
    globals::active_scene(rdram) = int32_t(scene);
    globals::scene_camera(rdram) = get(active_camera);
    frame.call(camera_setup_projection, get(active_camera), float(get(width)), float(get(height)), load_float(rdram, scene, draw_range));
    frame.call(scene_pixels_per_unit, scene);
    frame.call(scene_update_reflections_and_car_views);
    frame.call(rsp_set_viewport, get(left), get(top), get(mirrored) != 0 ? -get(width) : get(width), get(height));
    const gpr eye = get(active_camera);
    frame.call(scene_build_fog_table, scene, ADD32(eye, position), eye);

    // The second pass restores these.
    frame.call(matrix_copy, ADD32(scene, saved_matrix), globals::view_projection_matrix);
    MEM_H(saved_perspective, scene) = globals::perspective_scale(rdram);
    MEM_W(saved_viewport, scene) = globals::viewport(rdram);
    wdc::scene::command(rdram, 0x06000010, globals::perspective_scale(rdram));
    wdc::scene::command(rdram, 0x0403F870, uint32_t(globals::scene_view_matrix(rdram)) & 0xFFFFFF);

    if (get(plain) != 1) {
        profile(frame, calc_sky);
        frame.call(sky_draw, globals::track);
    }
    profile(frame, calc_boxes);
    frame.call(track_list_visible_sections);
    frame.call(tire_marks_age_and_draw, globals::skid_marks);
    if (get(secondary) == 0) {
        constexpr int objects = 0x2FC, object_count = 0x300, object_bytes = 0x28;
        const auto data = [&] { return gpr(globals::track(rdram)); };
        profile(frame, calc_skins);
        for (int32_t i = 0; i < int32_t(MEM_W(object_count, data())); ++i)
            frame.call(course_object_draw, ADD32(MEM_W(objects, data()), i * object_bytes));
    }
    profile(frame, calc_cars);
    if (globals::next_race_kind(rdram) == information) return;
    frame.call(scene_draw_cars);
    if (front_view_of_one_player(rdram, scene)) frame.call(scene_queue_smoke);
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
    wdc_require_guest_range(scene, scene_bytes, 4);
    const Frame frame(rdram, ctx, 0x70);
    if (!visible(rdram, scene)) return;
    const auto get = [&](int field) { return int32_t(MEM_W(field, scene)); };
    const auto on_view = [&](recomp_func_t* function, int grow = 0) {
        frame.call(function, get(left) - grow, get(top) - grow, get(width) + 2 * grow, get(height) + 2 * grow);
    };

    globals::polygon_winding(rdram) = get(mirrored) != 0 ? -1 : 0;
    globals::car_drawn_detail(rdram) = get(secondary) != 0;
    if (int32_t(globals::car_drawn_detail(rdram)) < int32_t(globals::car_least_detail(rdram))) globals::car_drawn_detail(rdram) = globals::car_least_detail(rdram);
    globals::active_scene(rdram) = int32_t(scene);
    globals::scene_camera(rdram) = get(active_camera);
    globals::viewport(rdram) = get(saved_viewport);
    globals::perspective_scale(rdram) = MEM_HU(saved_perspective, scene);
    frame.call(matrix_copy, globals::view_projection_matrix, ADD32(scene, saved_matrix));
    const auto hide = [&](int choices, int hidden) { globals::hidden_faces(rdram) = (globals::hidden_faces(rdram) & 0xFFFF & ~choices) | hidden; };
    hide(outside_target_speed, globals::target_speeds_shown(rdram) != 0 ? 0 : outside_target_speed);
    hide(in_front_view | in_other_views, front_view_of_one_player(rdram, scene) ? in_front_view : in_other_views);

    frame.call(scene_prepare_second_pass);
    globals::bucket_heads(rdram) = 0;
    on_view(frame_set_scissor);
    // Without a sky, or when the camera looks steeply down, the background is
    // plain, with as much fog as there is at the end of the view.
    if (get(plain) == 1 || load_float(rdram, get(active_camera), 8) < -0.5f) {
        const auto channel = [&](int i) {
            const int32_t base = MEM_BU(background + i, scene);
            return int32_t(((MEM_BU(fog_color + i, scene) - base) * int32_t(MEM_BU(fog_amount, scene))) >> 8) + base;
        };
        frame.call(frame_fill_rectangle, get(left), get(top), get(width), get(height), channel(0), channel(1), channel(2));
    }
    frame.call(polygon_set_guard_band, int32_t(globals::viewport(rdram)));
    globals::nearest_reciprocal(rdram) = int32_t(0x80000000u / (uint32_t(globals::perspective_scale(rdram)) << 5));

    bool fog_color_set = false;
    for (gpr node = get(first_node); node != 0; node = MEM_W(0, node)) {
        if (globals::bucket_heads(rdram) == 0 && (MEM_W(4, node) & needs_buckets)) frame.call(scene_prepare_depth_buckets, scene);
        if (!fog_color_set && (MEM_W(4, node) & needs_fog_color)) {
            // SetFogColor with half alpha, in the farthest bucket.
            const gpr list = frame.call(draw_memory_display_list, 2);
            frame.call(packet_append_lists_to_bucket, 0, globals::scene_fog_material, list, 0);
            const auto channel = [&](int i) { return uint32_t(MEM_BU(fog_color + i, globals::active_scene(rdram))); };
            MEM_W(0, list) = 0xF8000000;
            MEM_W(4, list) = channel(0) << 24 | channel(1) << 16 | channel(2) << 8 | 0x80;
            MEM_W(8, list) = 0xDF000000;
            MEM_W(12, list) = 0;
            fog_color_set = true;
        }
        const int32_t type = MEM_W(4, node);
        for (const Drawing& drawing : drawings) {
            if (drawing.type != type) continue;
            profile(frame, drawing.span);
            if (type == LateCars) frame.call(drawing.draw);
            else frame.call(drawing.draw, ADD32(node, 8));
            break;
        }
    }

    if (get(secondary) == 0 && weather_has(rdram, lights_glow)) {
        for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) {
            const int lights = MEM_W(braking, wdc::car::object(i)) != 0 ? 4 : 2;
            for (int j = 0; j < lights; ++j) {
                const gpr glow = ADD32(scene, car_glows + i * car_glow_bytes + j * glow_bytes);
                const float depth = load_float(rdram, glow, glow_depth);
                const float scale = depth < 16.0f ? 6.25f : 100.0f / depth;
                store_float(rdram, glow, glow_size, load_float(rdram, glow, glow_brightness) * scale);
                frame.call(glow_draw_by_visibility, glow);
            }
        }
    }
    if (get(secondary) == 0 && globals::scene_count(rdram) == 2 && weather_has(rdram, sun_glows))
        frame.call(glow_draw_by_visibility, ADD32(scene, sun_glow));

    on_view(frame_keep_view_edges_sharp);
    if (get(secondary) != 0) {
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
    wdc_require_guest_range(scene, scene_bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto set = [&](int field, int32_t value) { MEM_W(field, scene) = value; };
    frame.call(scene_place, scene, 80, 60, 160, 120);
    frame.call(scene_set_draw_range, scene, 384.0f);
    frame.call(scene_make_mirror, scene, 0);
    frame.call(scene_mirror_course, scene, 0);
    set(mirror, 0);
    frame.call(scene_set_plain_background, scene, 0);
    frame.call(scene_set_background_color, scene, 0x50, 0x70, 0xB0);
    frame.call(scene_set_visible, scene, 0);
    for (int field : {active_camera, car_field, unknown_2E4, key_field, attract_left}) set(field, 0);
    set(attract_view, 5);
    set(hold, -1);
    set(cut_frames, 1);
    set(restart, 1);
    for (int field : {sign_since, hud_shown, hud_overridden}) set(field, 0);
    frame.call(camera_reset, ADD32(scene, car_camera));
    frame.call(trackside_camera_reset, ADD32(scene, key_camera));
    frame.call(chase_camera_reset, ADD32(scene, chase));
    set(look_back, 0);
    set(camera_mode, 0);
    frame.call(glow_reset_scene, scene);
}

// scenes_reset(): resets the four scenes.
extern "C" void scenes_reset(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < scene_count; ++i) frame.call(scene_reset, address(globals::scenes.address + uint32_t(i) * scene_bytes));
}

// scene_update_reflections_and_car_views(): what the cars need of the active camera: the vectors
// their reflections use, and where each car is in the view.
extern "C" void scene_update_reflections_and_car_views(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    if (globals::draw_reflections(rdram) != 0) {
        const gpr vectors = frame.call(scene_memory_reflection_vectors);
        globals::reflection_vectors(rdram) = int32_t(vectors);
        const auto axis = [&](int offset) { return load_float(rdram, globals::scene_camera(rdram), offset); };
        frame.call(sdk_guLookAtReflectF, globals::scratch_matrix, vectors, 0.0f, 0.0f, 0.0f, axis(0), axis(4), axis(8),
                   axis(up), axis(up + 4), axis(up + 8));
        // Takes out the green the library gives the second vector's light.
        MEM_B(0x15, vectors) = 0;
        MEM_B(0x11, vectors) = MEM_BU(0x15, vectors);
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
    const float heading = frame.call_float(vec2_angle, load_float(rdram, eye()), load_float(rdram, eye(), 4));
    globals::car_reflection_column(rdram) = ((int32_t(MEM_W(travelled, eye())) >> 6) - TRUNC_W_S(heading * columns_per_radian) + 511) & 511;
    const auto view = [&](int field) { return int32_t(MEM_H(field, globals::viewport(rdram))); };
    MEM_W(8, globals::inverse_viewport) = 0x10000 / view(0);
    MEM_W(0xC, globals::inverse_viewport) = 0x10000 / view(2);
    MEM_W(0, globals::inverse_viewport) = -view(8);
    MEM_W(4, globals::inverse_viewport) = -view(0xA);
    frame.call(car_order_forget);
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) frame.call(scene_per_car_step_empty);
}

// car_forget_light_positions(car): lets its lights be placed anew this frame.
extern "C" void car_forget_light_positions(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    MEM_W(light_fixed, car) = 0;
    MEM_W(light_poses, car) = 0;
}

// cars_forget_light_positions(): the same for every car, once per frame.
extern "C" void cars_forget_light_positions(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(globals::race_car_count(rdram)); ++i) frame.call(car_forget_light_positions, wdc::car::object(i));
}

// scene_update_car_distance(car): its distance from the active camera, and how far it
// is along the camera's forward and right axes. World units.
extern "C" void scene_update_car_distance(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const gpr offset = frame.local(0x1C), place = ADD32(car, car_position);
    const auto eye = [&](int field) { return ADD32(globals::scene_camera(rdram), field); };
    store_float(rdram, car, range, frame.call_float(wdc_distance3, eye(position), place));
    frame.call(vec3_subtract, offset, place, eye(position));
    store_float(rdram, car, view_depth, frame.call_float(vec3_dot, eye(0), offset));
    store_float(rdram, car, view_side, frame.call_float(vec3_dot, eye(right), offset));
}
