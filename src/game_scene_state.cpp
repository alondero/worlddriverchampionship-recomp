#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

extern "C" {
void scene_is_mirrored(uint8_t*, recomp_context*); // scene: whether its picture is mirrored
void scene_mirror_course(uint8_t*, recomp_context*); // scene, flipped: whether the course is mirrored
void scene_set_visible(uint8_t*, recomp_context*); // scene, shown
void scene_begin_frame(uint8_t*, recomp_context*); // scene: begin frame
void scene_choose_camera(uint8_t*, recomp_context*); // scene, camera: draw with it
void aimed_camera_set_target(uint8_t*, recomp_context*); // aimed camera, matrix: what it looks at
void aimed_camera_set_target_height(uint8_t*, recomp_context*); // aimed camera, height: how far above that
void chase_camera_turn_back(uint8_t*, recomp_context*); // chase camera, angle: turn to look back
void chase_camera_set_distance(uint8_t*, recomp_context*); // chase camera, distance behind the target
void chase_camera_set_height(uint8_t*, recomp_context*); // chase camera, height above the target
void chase_camera_update(uint8_t*, recomp_context*); // chase camera, snap, car: follow
void sdk_guRotateF(uint8_t*, recomp_context*); // out matrix, degrees, x, y, z: guRotateF
}

// Small state changes of the four scenes, which are two players'
// views, each followed by that player's mirror, and of the layout they share.
// Game thread.
namespace {
using namespace wdc::guest;

using layout::Camera, layout::Car, layout::Node, layout::Scene, layout::Vec3;

constexpr int scene_total = 4;
constexpr int green = 1, blue = 2;                  // u8, of a color
constexpr float half_turn = 3.1415927f;

// Views 1, 2, 4, 5, 6 and 8 ride on the car like the bonnet does.
enum View { on_bonnet = 0, bonnet_without_mirror = 1, chasing = 3, on_track_key = 7, views = 9 };

gpr scene_at(int32_t index) { return address(globals::scenes.address + uint32_t(index) * Scene::bytes); }
}

// rotation_about_axis(out matrix, degrees, axis): a rotation about a float32[3].
// Nothing calls it.
extern "C" void rotation_about_axis(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4, degrees = ctx->r5, axis = ctx->r6;
    wdc_require_guest_range(axis, Vec3::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    frame.call(sdk_guRotateF, matrix, degrees, load_float(rdram, axis, Vec3::x), load_float(rdram, axis, Vec3::y), load_float(rdram, axis, Vec3::z));
}

// scene_is_mirrored(scene): its picture is mirrored when either the scene is a
// mirror or the course is mirrored, not both.
extern "C" void scene_is_mirrored(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    MEM_W(Scene::mirrored, scene) = MEM_W(Scene::secondary, scene) ^ MEM_W(Scene::flipped, scene);
}

// scene_make_mirror(scene, secondary): whether it is a mirror.
extern "C" void scene_make_mirror(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(Scene::secondary, scene) = ctx->r5 != 0;
    frame.call(scene_is_mirrored, scene);
}

// scene_mirror_course(scene, flipped): whether the course is mirrored.
extern "C" void scene_mirror_course(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(Scene::flipped, scene) = ctx->r5 != 0;
    frame.call(scene_is_mirrored, scene);
}

// scene_look_back(scene, on): looks back, or ahead again.
extern "C" void scene_look_back(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const int32_t on = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(Scene::look_back, scene)) == on) return;
    MEM_W(Camera::cut, MEM_W(Scene::active_camera, scene)) = 1;
    frame.call(chase_camera_turn_back, ADD32(scene, Scene::chase_camera), on != 0 ? half_turn : 0.0f);
    MEM_W(Scene::look_back, scene) = on;
}

// scene_place(scene, left, top, width, height): its place on the screen,
// in pixels.
extern "C" void scene_place(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    wdc_require_guest_range(scene, Scene::bottom + 4, 4);
    MEM_W(Scene::left, scene) = ctx->r5;
    MEM_W(Scene::top, scene) = ctx->r6;
    MEM_W(Scene::width, scene) = ctx->r7;
    MEM_W(Scene::height, scene) = argument(rdram, ctx, 5);
    MEM_W(Scene::right, scene) = MEM_W(Scene::left, scene) + MEM_W(Scene::width, scene);
    MEM_W(Scene::bottom, scene) = MEM_W(Scene::top, scene) + MEM_W(Scene::height, scene);
}

// scene_set_plain_background(scene, plain): 1 fills its background with a colour and
// leaves out the sky.
extern "C" void scene_set_plain_background(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Scene::plain, ctx->r4) = ctx->r5;
}

// scene_set_background_color(scene, red, green, blue): the colour of a plain background.
extern "C" void scene_set_background_color(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    MEM_B(Scene::background, scene) = ctx->r5;
    MEM_B(Scene::background + green, scene) = ctx->r6;
    MEM_B(Scene::background + blue, scene) = ctx->r7;
}

// scene_set_visible(scene, shown): 0 leaves it out of the picture.
extern "C" void scene_set_visible(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Scene::shown, ctx->r4) = ctx->r5;
}

// scene_restart_track_flights(): the cameras that fly along the track start over.
extern "C" void scene_restart_track_flights(uint8_t* rdram, recomp_context*) {
    globals::next_flight(rdram) = 0;
    globals::flight_seconds_left(rdram) = 0.0f;
}

// scene_begin_frame(scene): begins a frame. `cut_frames` is 2 while its camera
// jumps, then counts down.
extern "C" void scene_begin_frame(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    if (MEM_W(Camera::cut, MEM_W(Scene::active_camera, scene)) != 0) MEM_W(Scene::cut_frames, scene) = 2;
    else if (MEM_W(Scene::cut_frames, scene) != 0) MEM_W(Scene::cut_frames, scene) = MEM_W(Scene::cut_frames, scene) - 1;
    MEM_W(Scene::restart, scene) = 1;
}

// scenes_begin_frame(): begins a frame of every scene in use.
extern "C" void scenes_begin_frame(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    for (int32_t i = 0; i < int32_t(globals::scene_count(rdram)); ++i) frame.call(scene_begin_frame, scene_at(i));
}

// scene_pixels_per_unit(scene): how many pixels a unit is wide at depth 1.
extern "C" void scene_pixels_per_unit(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4, camera = MEM_W(Scene::active_camera, scene);
    store_float(rdram, scene, Scene::pixels_per_unit,
        float(int32_t(MEM_W(Scene::width, scene)) >> 1) * (1.0f / load_float(rdram, camera, Camera::horizontal_extent)));
}

// scene_empty_draw_list(scene): empties the list of what it draws.
extern "C" void scene_empty_draw_list(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    MEM_W(Scene::first_node, scene) = 0;
    MEM_W(Scene::last_link, scene) = ADD32(scene, Scene::first_node);
}

// scene_append_draw(scene, node): adds a node to the end of that list. A node
// starts with the address of the next one.
extern "C" void scene_append_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4, node = ctx->r5;
    AT_W(MEM_W(Scene::last_link, scene)) = node;
    MEM_W(Node::next, node) = 0;
    MEM_W(Scene::last_link, scene) = node;
}

// scene_choose_camera(scene, camera): the camera to draw with.
extern "C" void scene_choose_camera(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Scene::active_camera, ctx->r4) = ctx->r5;
}

// scene_set_course_mirrored(flipped): whether the course is mirrored, for every scene.
extern "C" void scene_set_course_mirrored(uint8_t* rdram, recomp_context* ctx) {
    const int32_t on = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < scene_total; ++i) frame.call(scene_mirror_course, scene_at(i), on);
    globals::track_mirrored(rdram) = on;
}

// scene_set_draw_range(scene, float32 metres): how far it draws.
extern "C" void scene_set_draw_range(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Scene::draw_range, ctx->r4) = ctx->r5;
}

// scene_choose_view(scene, view): chooses its view, and with it the camera. The
// mirror is shown on the bonnet, with one player. Every change is a cut except
// one between the bonnet with and without the mirror.
extern "C" void scene_choose_view(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const int32_t view = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    if (view >= 0 && view < views)
        frame.call(scene_choose_camera, scene, ADD32(scene, view == chasing ? Scene::chase_camera : view == on_track_key ? Scene::key_camera : Scene::car_camera));
    if (MEM_W(Scene::mirror, scene) != 0)
        frame.call(scene_set_visible, int32_t(MEM_W(Scene::mirror, scene)), int(view == on_bonnet && globals::scene_count(rdram) == 2));
    const int32_t before = MEM_W(Scene::view_kind, scene);
    const bool same_place = (before == on_bonnet && view == bonnet_without_mirror) || (before == bonnet_without_mirror && view == on_bonnet);
    if (!same_place) MEM_W(Camera::cut, MEM_W(Scene::active_camera, scene)) = 1;
    MEM_W(Scene::view_kind, scene) = view;
}

// scene_turn_to_car(scene, car): turns its cameras to a car. The trackside one
// aims 0.7 metres over the ground at the car, the chase camera 1.35, from 6.5
// metres behind and 1.85 up.
extern "C" void scene_turn_to_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4, car = ctx->r5;
    const gpr matrix = ADD32(car, Car::forward), key = ADD32(scene, Scene::key_camera), chase = ADD32(scene, Scene::chase_camera);
    const Frame frame(rdram, ctx, 0x18);
    const auto above_ground = [&](gpr metres) { return load_float(rdram, car, Car::height) + load_float(rdram, metres); };
    MEM_W(Scene::car, scene) = car;
    frame.call(aimed_camera_set_target, key, matrix);
    frame.call(aimed_camera_set_target_height, key, above_ground(globals::chase_camera_key_aim));
    frame.call(aimed_camera_set_target, chase, matrix);
    frame.call(chase_camera_set_distance, chase, 6.5f);
    frame.call(chase_camera_set_height, chase, above_ground(globals::chase_camera_height));
    frame.call(aimed_camera_set_target_height, chase, above_ground(globals::chase_camera_aim));
    frame.call(chase_camera_update, chase, 0, car);
}

// scene_request_layout(layout, players): asks for a layout: 0 normal, 1 in a
// lower display mode of its own, 3 letterboxed. scene_apply_layout applies it.
extern "C" void scene_request_layout(uint8_t* rdram, recomp_context* ctx) {
    globals::next_scene_layout(rdram) = ctx->r4;
    globals::next_scene_players(rdram) = ctx->r5;
}

// scene_reapply_layout(): has the layout applied again even if it is the same.
extern "C" void scene_reapply_layout(uint8_t* rdram, recomp_context*) {
    globals::requested_display(rdram) = 0;
}
