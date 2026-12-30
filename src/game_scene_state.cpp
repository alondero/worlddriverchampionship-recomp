#include "guest_call.h"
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

// Small state changes of the four 0x1418-byte scenes, which are two players'
// views, each followed by that player's mirror, and of the layout they share.
// Game thread.
namespace {
using namespace wdc::guest;

constexpr uint32_t scenes = 0x800ABE40, scene_bytes = 0x1418;
constexpr int scene_total = 4;
constexpr gpr scene_count = address(0x8007E574);    // s32, those in use
constexpr gpr next_layout = address(0x8007E57C), next_players = address(0x8007E584); // s32, src/game_scene_layout.cpp
constexpr gpr next_display = address(0x8007D758);   // descriptor; 0 has the layout applied again
constexpr gpr course_mirrored = address(0x8007E588); // s32
constexpr gpr next_flight = address(0x8007E58C);    // s32, of the cameras that fly along the track
constexpr gpr flight_left = address(0x8007E590);    // float32 seconds

// Scene fields.
constexpr int left = 0x0, top = 0x4, width = 0x8, height = 0xC, right = 0x10, bottom = 0x14; // s32 pixels
constexpr int draw_range = 0x60;                    // float32 metres
constexpr int shown = 0x64, first_node = 0x68, last_link = 0x6C, view_field = 0x74, look_back = 0x78;
constexpr int secondary = 0x7C, flipped = 0x80, mirrored = 0x84; // s32, 0 or 1
constexpr int mirror = 0x88, plain = 0x8C, background = 0x90;    // u32 scene, s32, u8[3]
constexpr int pixels_per_unit = 0x98;               // float32, at depth 1
constexpr int car_camera = 0x9C, chase_camera = 0x11C, key_camera = 0x224;
constexpr int active_camera = 0x2DC, car_field = 0x2E0;
constexpr int cut_frames = 0x140C;                  // s32, 2 in the frame of a cut
constexpr int restart = 0x1410;                     // s32: the next camera move ends the cut

constexpr int cut = 0x4C, horizontal_extent = 0x7C; // camera: s32; float32, half the view's width at depth 1
constexpr int car_matrix = 0x14, car_height = 0x2DC; // float32 metres, of the ground above the body's origin
constexpr float half_turn = 3.1415927f;

// Views 1, 2, 4, 5, 6 and 8 ride on the car like the bonnet does.
enum View { on_bonnet = 0, bonnet_without_mirror = 1, chasing = 3, on_track_key = 7, views = 9 };

gpr scene_at(int32_t index) { return address(scenes + uint32_t(index) * scene_bytes); }
}

// rotation_about_axis(out matrix, degrees, axis): a rotation about a float32[3].
// Nothing calls it.
extern "C" void rotation_about_axis(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4, degrees = ctx->r5, axis = ctx->r6;
    wdc_require_guest_range(axis, 12, 4);
    const Frame frame(rdram, ctx, 0x20);
    frame.call(sdk_guRotateF, matrix, degrees, load_float(rdram, axis), load_float(rdram, axis, 4), load_float(rdram, axis, 8));
}

// scene_is_mirrored(scene): its picture is mirrored when either the scene is a
// mirror or the course is mirrored, not both.
extern "C" void scene_is_mirrored(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    MEM_W(mirrored, scene) = MEM_W(secondary, scene) ^ MEM_W(flipped, scene);
}

// scene_make_mirror(scene, secondary): whether it is a mirror.
extern "C" void scene_make_mirror(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(secondary, scene) = ctx->r5 != 0;
    frame.call(scene_is_mirrored, scene);
}

// scene_mirror_course(scene, flipped): whether the course is mirrored.
extern "C" void scene_mirror_course(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(flipped, scene) = ctx->r5 != 0;
    frame.call(scene_is_mirrored, scene);
}

// scene_look_back(scene, on): looks back, or ahead again.
extern "C" void scene_look_back(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const int32_t on = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (int32_t(MEM_W(look_back, scene)) == on) return;
    MEM_W(cut, MEM_W(active_camera, scene)) = 1;
    frame.call(chase_camera_turn_back, ADD32(scene, chase_camera), on != 0 ? half_turn : 0.0f);
    MEM_W(look_back, scene) = on;
}

// scene_place(scene, left, top, width, height): its place on the screen,
// in pixels.
extern "C" void scene_place(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    wdc_require_guest_range(scene, 0x18, 4);
    MEM_W(left, scene) = ctx->r5;
    MEM_W(top, scene) = ctx->r6;
    MEM_W(width, scene) = ctx->r7;
    MEM_W(height, scene) = MEM_W(0x10, ctx->r29);
    MEM_W(right, scene) = MEM_W(left, scene) + MEM_W(width, scene);
    MEM_W(bottom, scene) = MEM_W(top, scene) + MEM_W(height, scene);
}

// scene_set_plain_background(scene, plain): 1 fills its background with a colour and
// leaves out the sky.
extern "C" void scene_set_plain_background(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(plain, ctx->r4) = ctx->r5;
}

// scene_set_background_color(scene, red, green, blue): the colour of a plain background.
extern "C" void scene_set_background_color(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    MEM_B(background, scene) = ctx->r5;
    MEM_B(background + 1, scene) = ctx->r6;
    MEM_B(background + 2, scene) = ctx->r7;
}

// scene_set_visible(scene, shown): 0 leaves it out of the picture.
extern "C" void scene_set_visible(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(shown, ctx->r4) = ctx->r5;
}

// scene_restart_track_flights(): the cameras that fly along the track start over.
extern "C" void scene_restart_track_flights(uint8_t* rdram, recomp_context*) {
    MEM_W(0, next_flight) = 0;
    store_float(rdram, flight_left, 0, 0.0f);
}

// scene_begin_frame(scene): begins a frame. `cut_frames` is 2 while its camera
// jumps, then counts down.
extern "C" void scene_begin_frame(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    if (MEM_W(cut, MEM_W(active_camera, scene)) != 0) MEM_W(cut_frames, scene) = 2;
    else if (MEM_W(cut_frames, scene) != 0) MEM_W(cut_frames, scene) = MEM_W(cut_frames, scene) - 1;
    MEM_W(restart, scene) = 1;
}

// scenes_begin_frame(): begins a frame of every scene in use.
extern "C" void scenes_begin_frame(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    for (int32_t i = 0; i < int32_t(MEM_W(0, scene_count)); ++i) frame.call(scene_begin_frame, scene_at(i));
}

// scene_pixels_per_unit(scene): how many pixels a unit is wide at depth 1.
extern "C" void scene_pixels_per_unit(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4, camera = MEM_W(active_camera, scene);
    store_float(rdram, scene, pixels_per_unit,
        float(int32_t(MEM_W(width, scene)) >> 1) * (1.0f / load_float(rdram, camera, horizontal_extent)));
}

// scene_empty_draw_list(scene): empties the list of what it draws.
extern "C" void scene_empty_draw_list(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    MEM_W(first_node, scene) = 0;
    MEM_W(last_link, scene) = ADD32(scene, first_node);
}

// scene_append_draw(scene, node): adds a node to the end of that list. A node
// starts with the address of the next one.
extern "C" void scene_append_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4, node = ctx->r5;
    MEM_W(0, MEM_W(last_link, scene)) = node;
    MEM_W(0, node) = 0;
    MEM_W(last_link, scene) = node;
}

// scene_choose_camera(scene, camera): the camera to draw with.
extern "C" void scene_choose_camera(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(active_camera, ctx->r4) = ctx->r5;
}

// scene_set_course_mirrored(flipped): whether the course is mirrored, for every scene.
extern "C" void scene_set_course_mirrored(uint8_t* rdram, recomp_context* ctx) {
    const int32_t on = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < scene_total; ++i) frame.call(scene_mirror_course, scene_at(i), on);
    MEM_W(0, course_mirrored) = on;
}

// scene_set_draw_range(scene, float32 metres): how far it draws.
extern "C" void scene_set_draw_range(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(draw_range, ctx->r4) = ctx->r5;
}

// scene_choose_view(scene, view): chooses its view, and with it the camera. The
// mirror is shown on the bonnet, with one player. Every change is a cut except
// one between the bonnet with and without the mirror.
extern "C" void scene_choose_view(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const int32_t view = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    if (view >= 0 && view < views)
        frame.call(scene_choose_camera, scene, ADD32(scene, view == chasing ? chase_camera : view == on_track_key ? key_camera : car_camera));
    if (MEM_W(mirror, scene) != 0)
        frame.call(scene_set_visible, int32_t(MEM_W(mirror, scene)), int(view == on_bonnet && MEM_W(0, scene_count) == 2));
    const int32_t before = MEM_W(view_field, scene);
    const bool same_place = (before == on_bonnet && view == bonnet_without_mirror) || (before == bonnet_without_mirror && view == on_bonnet);
    if (!same_place) MEM_W(cut, MEM_W(active_camera, scene)) = 1;
    MEM_W(view_field, scene) = view;
}

// scene_turn_to_car(scene, car): turns its cameras to a car. The trackside one
// aims 0.7 metres over the ground at the car, the chase camera 1.35, from 6.5
// metres behind and 1.85 up.
extern "C" void scene_turn_to_car(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr key_aim = address(0x8009A5E4), chase_height = address(0x8009A5E8), chase_aim = address(0x8009A5EC); // 0.7, 1.85, 1.35
    const gpr scene = ctx->r4, car = ctx->r5;
    const gpr matrix = ADD32(car, car_matrix), key = ADD32(scene, key_camera), chase = ADD32(scene, chase_camera);
    const Frame frame(rdram, ctx, 0x18);
    const auto above_ground = [&](gpr metres) { return load_float(rdram, car, car_height) + load_float(rdram, metres); };
    MEM_W(car_field, scene) = car;
    frame.call(aimed_camera_set_target, key, matrix);
    frame.call(aimed_camera_set_target_height, key, above_ground(key_aim));
    frame.call(aimed_camera_set_target, chase, matrix);
    frame.call(chase_camera_set_distance, chase, 6.5f);
    frame.call(chase_camera_set_height, chase, above_ground(chase_height));
    frame.call(aimed_camera_set_target_height, chase, above_ground(chase_aim));
    frame.call(chase_camera_update, chase, 0, car);
}

// scene_request_layout(layout, players): asks for a layout: 0 normal, 1 in a
// lower display mode of its own, 3 letterboxed. scene_apply_layout applies it.
extern "C" void scene_request_layout(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, next_layout) = ctx->r4;
    MEM_W(0, next_players) = ctx->r5;
}

// scene_reapply_layout(): has the layout applied again even if it is the same.
extern "C" void scene_reapply_layout(uint8_t* rdram, recomp_context*) {
    MEM_W(0, next_display) = 0;
}
