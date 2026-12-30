#include "game_track.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

extern "C" {
void camera_set_identity(uint8_t*, recomp_context*); // matrix: identity
void camera_move_to_point(uint8_t*, recomp_context*); // matrix, position: move to
void camera_reset(uint8_t*, recomp_context*); // camera: resets it
void camera_place_and_look_at(uint8_t*, recomp_context*); // camera, position, target, up: looks at a point
void camera_refresh_view_angle(uint8_t*, recomp_context*); // camera: refreshes what follows from its angle of view
void camera_set_view_angle(uint8_t*, recomp_context*); // camera, half angle bits: angle of view
void aimed_camera_reset(uint8_t*, recomp_context*); // aimed camera: resets it
void chase_camera_set_offset(uint8_t*, recomp_context*); // chase camera, x, y, z bits: first offset
void chase_camera_set_layout_offset(uint8_t*, recomp_context*); // chase camera, x, y, z bits: second offset
void aimed_camera_turn_to_point(uint8_t*, recomp_context*); // aimed camera, point: looks at it
void camera_path_measure(uint8_t*, recomp_context*); // points, load address: measures the lengths between them
void vec3_copy(uint8_t*, recomp_context*); // to, from: copy vector
void vec3_set(uint8_t*, recomp_context*); // out, x, y, z bits
void vec3_dot(uint8_t*, recomp_context*); // vector, vector: dot product
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void vec3_divide(uint8_t*, recomp_context*); // out, vector, divisor bits: divide
void vec3_cross(uint8_t*, recomp_context*); // out, vector, vector: cross product
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void matrix_copy(uint8_t*, recomp_context*); // to, from: copy matrix
void matrix_set_identity(uint8_t*, recomp_context*); // out: identity matrix
void relocate_pointer(uint8_t*, recomp_context*); // pointer's place, load address: turns an offset into a pointer
void sdk_sinf(uint8_t*, recomp_context*); // radians in f12: sine
void sdk_cosf(uint8_t*, recomp_context*); // radians in f12: cosine
void wdc_distance3(uint8_t*, recomp_context*); // point, point: f0
void wdc_length3(uint8_t*, recomp_context*);   // vector: f0
}

// A scene's cameras: setting them up and aiming them. src/game_camera_follow.cpp
// moves the chase camera and src/game_scene_camera.cpp chooses between them. A
// camera starts with its matrix: float32 rows forward, left, up and position,
// in world units, z up. Angles are radians. Game thread; cameras are live
// scene data.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;
using layout::AimedCamera, layout::Camera, layout::ChaseCamera, layout::Matrix, layout::Vec3;
using wdc::track::CameraKey, wdc::track::CameraPath;

constexpr float full_turn = 6.2831855f;

float real(gpr bits) { return std::bit_cast<float>(uint32_t(bits)); }

gpr camera_argument(recomp_context* ctx, int bytes) {
    wdc_require_guest_range(ctx->r4, bytes, 4);
    return ctx->r4;
}
void use_default_angle(uint8_t* rdram, const Frame& frame, gpr camera) {
    frame.call(camera_set_view_angle, camera, float(globals::aimed_camera_default_angle(rdram)));
}
// 0 to a full turn, both included.
float within_turn(float angle) {
    while (full_turn < angle) angle -= full_turn;
    while (angle < 0.0f) angle += full_turn;
    return angle;
}
}

// camera_set_identity(matrix): the identity matrix.
extern "C" void camera_set_identity(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(matrix_set_identity, gpr(ctx->r4));
}

// camera_move_to_point(camera, position): moves it.
extern "C" void camera_move_to_point(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(vec3_copy, ADD32(ctx->r4, Camera::position), gpr(ctx->r5));
}
// camera_move_to_coordinates(camera, x, y, z): moves it. Has no caller.
extern "C" void camera_move_to_coordinates(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(vec3_set, ADD32(ctx->r4, Camera::position), gpr(ctx->r5), gpr(ctx->r6), gpr(ctx->r7));
}

// camera_reset(camera): at the origin, looking along x at the default angle.
extern "C" void camera_reset(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, Camera::bytes);
    const Frame frame(rdram, ctx, 0x20);
    frame.call(camera_set_identity, camera);
    store_float(rdram, camera, Camera::lens, 1.0f);
    use_default_angle(rdram, frame, camera);
    frame.call(vec3_copy, ADD32(camera, Camera::old_position), ADD32(camera, Camera::position));
    MEM_W(Camera::cut, camera) = 1;
    MEM_W(Camera::travelled, camera) = 0;
}

// camera_place_and_look_at(camera, position, target, up): places the camera and turns it
// to the target. Changes nothing when the two points are the same.
extern "C" void camera_place_and_look_at(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = ctx->r4, from = ctx->r5, to = ctx->r6, upward = ctx->r7;
    const Frame frame(rdram, ctx, 0x38);
    const gpr view = frame.local(0x28), side = ADD32(camera, Camera::left);
    frame.call(vec3_subtract, view, to, from);
    const float length = frame.call_float(wdc_length3, view);
    if (length == 0.0f) return;
    frame.call(vec3_divide, camera, view, length);
    frame.call(vec3_cross, side, upward, camera);
    frame.call(vec3_normalize_in_place, side);
    frame.call(vec3_cross, ADD32(camera, Camera::up), camera, side);
    frame.call(vec3_copy, ADD32(camera, Camera::position), from);
}

// camera_look_at(camera, target): turns it to the target from where it is.
extern "C" void camera_look_at(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(camera_place_and_look_at, gpr(ctx->r4), ADD32(ctx->r4, Camera::position), gpr(ctx->r5), globals::world_up);
}

// camera_jump_to(camera, position): jumps there.
extern "C" void camera_jump_to(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, Camera::bytes);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(camera_move_to_point, camera, gpr(ctx->r5));
    MEM_W(Camera::cut, camera) = 1;
}

// camera_refresh_view_angle(camera): the sine, cosine, tangent and cotangent of half its
// angle of view. The projection uses the tangent.
extern "C" void camera_refresh_view_angle(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, Camera::bytes);
    const Frame frame(rdram, ctx, 0x18);
    store_float(rdram, camera, Camera::sine, frame.call_float(sdk_sinf, load_float(rdram, camera, Camera::half_angle)));
    const float across = frame.call_float(sdk_cosf, load_float(rdram, camera, Camera::half_angle));
    const float along = load_float(rdram, camera, Camera::sine);
    store_float(rdram, camera, Camera::cosine, across);
    store_float(rdram, camera, Camera::tangent, along / across);
    store_float(rdram, camera, Camera::cotangent, across / along);
}

// camera_set_view_angle(camera, angle): half the angle of view, before the lens.
extern "C" void camera_set_view_angle(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, Camera::bytes);
    const float angle = real(ctx->r5);
    const Frame frame(rdram, ctx, 0x18);
    store_float(rdram, camera, Camera::set_angle, angle);
    store_float(rdram, camera, Camera::half_angle, angle * load_float(rdram, camera, Camera::lens));
    frame.call(camera_refresh_view_angle, camera);
}

// camera_set_lens_factor(camera, factor): the lens. A view wider than 4:3 has one
// below 1 and shows less from top to bottom.
extern "C" void camera_set_lens_factor(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, Camera::bytes);
    const float factor = real(ctx->r5);
    const Frame frame(rdram, ctx, 0x18);
    store_float(rdram, camera, Camera::lens, factor);
    store_float(rdram, camera, Camera::half_angle, load_float(rdram, camera, Camera::set_angle) * factor);
    frame.call(camera_refresh_view_angle, camera);
}

// aimed_camera_reset(aimed camera): resets it, with nothing to look at.
extern "C" void aimed_camera_reset(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, AimedCamera::bytes);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(camera_reset, camera);
    MEM_W(AimedCamera::target, camera) = 0;
    MEM_W(AimedCamera::look_height, camera) = 0;
}

// aimed_camera_set_target(aimed camera, matrix): what it looks at, a car's matrix.
extern "C" void aimed_camera_set_target(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(AimedCamera::target, camera_argument(ctx, AimedCamera::bytes)) = ctx->r5;
}

// aimed_camera_set_target_height(aimed camera, height): how far above the target's position it looks.
extern "C" void aimed_camera_set_target_height(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(AimedCamera::look_height, camera_argument(ctx, AimedCamera::bytes)) = ctx->r5;
}

// chase_camera_turn(chase camera, angle): turns its view around the target, at
// once. Pi looks back from ahead.
extern "C" void chase_camera_turn(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, ChaseCamera::bytes);
    const float angle = within_turn(real(ctx->r5));
    store_float(rdram, camera, ChaseCamera::own_turn, angle);
    store_float(rdram, camera, ChaseCamera::turn, angle + load_float(rdram, camera, ChaseCamera::look_back_turn));
}

// chase_camera_turn_back(chase camera, angle): a second turn on top of that, pi
// while the player looks back.
extern "C" void chase_camera_turn_back(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, ChaseCamera::bytes);
    const float angle = within_turn(real(ctx->r5));
    store_float(rdram, camera, ChaseCamera::look_back_turn, angle);
    store_float(rdram, camera, ChaseCamera::turn, load_float(rdram, camera, ChaseCamera::own_turn) + angle);
}

// chase_camera_set_offset_vector(chase camera, vector): moves the view along the camera's own
// axes: forward, left, up.
extern "C" void chase_camera_set_offset_vector(uint8_t* rdram, recomp_context* ctx) {
    const gpr vector = ctx->r5;
    wdc_require_guest_range(vector, Vec3::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(chase_camera_set_offset, gpr(ctx->r4), int32_t(MEM_W(Vec3::x, vector)), int32_t(MEM_W(Vec3::y, vector)), int32_t(MEM_W(Vec3::z, vector)));
}
// chase_camera_set_offset(chase camera, x, y, z): the same.
extern "C" void chase_camera_set_offset(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(vec3_set, ADD32(ctx->r4, ChaseCamera::offset), gpr(ctx->r5), gpr(ctx->r6), gpr(ctx->r7));
}

// chase_camera_set_layout_offset_vector(chase camera, vector): the view layout's offset, added to
// the other one.
extern "C" void chase_camera_set_layout_offset_vector(uint8_t* rdram, recomp_context* ctx) {
    const gpr vector = ctx->r5;
    wdc_require_guest_range(vector, Vec3::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(chase_camera_set_layout_offset, gpr(ctx->r4), int32_t(MEM_W(Vec3::x, vector)), int32_t(MEM_W(Vec3::y, vector)), int32_t(MEM_W(Vec3::z, vector)));
}
// chase_camera_set_layout_offset(chase camera, x, y, z): the same.
extern "C" void chase_camera_set_layout_offset(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(vec3_set, ADD32(ctx->r4, ChaseCamera::layout_offset), gpr(ctx->r5), gpr(ctx->r6), gpr(ctx->r7));
}

// chase_camera_reset(chase camera): resets it, at no distance. Leaves the sum of
// the two turns as it was.
extern "C" void chase_camera_reset(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, ChaseCamera::bytes);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(aimed_camera_reset, camera);
    MEM_W(ChaseCamera::align_once, camera) = 1;
    for (int axis = 0; axis < Vec3::bytes; axis += 4) {
        MEM_W(ChaseCamera::offset + axis, camera) = 0;
        MEM_W(ChaseCamera::layout_offset + axis, camera) = 0;
    }
    store_float(rdram, camera, ChaseCamera::set_height, 0.0f);
    store_float(rdram, camera, ChaseCamera::height, 0.0f);
    store_float(rdram, camera, ChaseCamera::own_turn, 0.0f);
    store_float(rdram, camera, ChaseCamera::look_back_turn, 0.0f);
    store_float(rdram, camera, ChaseCamera::distance_scale, 1.0f);
    store_float(rdram, camera, ChaseCamera::set_distance, 1.0f);
    store_float(rdram, camera, ChaseCamera::distance, 1.0f);
    frame.call(matrix_copy, ADD32(camera, ChaseCamera::direction), camera);
}

// chase_camera_set_distance(chase camera, distance): behind the target, world units.
extern "C" void chase_camera_set_distance(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, ChaseCamera::bytes);
    const float units = real(ctx->r5);
    store_float(rdram, camera, ChaseCamera::set_distance, units);
    store_float(rdram, camera, ChaseCamera::distance, units * load_float(rdram, camera, ChaseCamera::distance_scale));
}

// chase_camera_set_layout_distance_scale(chase camera, scale): the view layout's factor on distance and height.
extern "C" void chase_camera_set_layout_distance_scale(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, ChaseCamera::bytes);
    const float scale = real(ctx->r5);
    store_float(rdram, camera, ChaseCamera::distance_scale, scale);
    store_float(rdram, camera, ChaseCamera::distance, load_float(rdram, camera, ChaseCamera::set_distance) * scale);
    store_float(rdram, camera, ChaseCamera::height, load_float(rdram, camera, ChaseCamera::set_height) * scale);
}

// chase_camera_set_height(chase camera, height): above the target, world units.
extern "C" void chase_camera_set_height(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, ChaseCamera::bytes);
    const float units = real(ctx->r5);
    store_float(rdram, camera, ChaseCamera::set_height, units);
    store_float(rdram, camera, ChaseCamera::height, units * load_float(rdram, camera, ChaseCamera::distance_scale));
}

// chase_camera_go_behind_target(chase camera): goes straight behind the target next time.
extern "C" void chase_camera_go_behind_target(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(ChaseCamera::align_once, camera_argument(ctx, ChaseCamera::bytes)) = 1;
}

// trackside_camera_reset(aimed camera): resets the trackside camera.
extern "C" void trackside_camera_reset(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(aimed_camera_reset, gpr(ctx->r4));
}

// aimed_camera_measure_target_distance(aimed camera): keeps its direction. Only measures how far
// the target is along it, and takes the default angle of view.
extern "C" void aimed_camera_measure_target_distance(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, AimedCamera::bytes);
    const Frame frame(rdram, ctx, 0x28);
    const gpr view = frame.local(0x1C);
    frame.call(vec3_subtract, view, ADD32(MEM_W(AimedCamera::target, camera), Matrix::position), ADD32(camera, Camera::position));
    store_float(rdram, view, Vec3::z, load_float(rdram, view, Vec3::z) + load_float(rdram, camera, AimedCamera::look_height));
    store_float(rdram, camera, AimedCamera::target_distance, frame.call_float(vec3_dot, camera, view));
    use_default_angle(rdram, frame, camera);
}

// aimed_camera_turn_to_point(aimed camera, point): turns to a point, at the default angle
// of view. The left axis stays shorter than 1 when the view is not level.
// Straight up or down the distance and the angle keep their old values.
extern "C" void aimed_camera_turn_to_point(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, AimedCamera::bytes), point = ctx->r5;
    const Frame frame(rdram, ctx, 0x38);
    const gpr view = frame.local(0x2C), side = ADD32(camera, Camera::left);
    frame.call(vec3_subtract, view, point, ADD32(camera, Camera::position));
    if (load_float(rdram, view, Vec3::x) == 0.0f && load_float(rdram, view, Vec3::y) == 0.0f) {
        const auto set = [&](gpr axis, float x, float y, float z) {
            frame.call(vec3_set, axis, x, y, z);
        };
        const float sign = load_float(rdram, view, Vec3::z) > 0.0f ? 1.0f : -1.0f;
        set(ADD32(camera, Camera::up), 1.0f, 0.0f, 0.0f);
        set(camera, 0.0f, 0.0f, sign);
        set(side, 0.0f, -sign, 0.0f);
        return;
    }
    const float length = frame.call_float(wdc_length3, view);
    store_float(rdram, camera, AimedCamera::target_distance, length);
    frame.call(vec3_divide, camera, view, length);
    frame.call(vec3_cross, side, globals::world_up, camera);
    frame.call(vec3_cross, ADD32(camera, Camera::up), camera, side);
    use_default_angle(rdram, frame, camera);
}

// aimed_camera_turn_to_target(aimed camera): turns to its target.
extern "C" void aimed_camera_turn_to_target(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, AimedCamera::bytes);
    const Frame frame(rdram, ctx, 0x28);
    const gpr point = frame.local(0x1C);
    frame.call(vec3_copy, point, ADD32(MEM_W(AimedCamera::target, camera), Matrix::position));
    store_float(rdram, point, Vec3::z, load_float(rdram, point, Vec3::z) + load_float(rdram, camera, AimedCamera::look_height));
    frame.call(aimed_camera_turn_to_point, camera, point);
}

// trackside_camera_zoom(aimed camera): narrows the angle of view with the target's
// distance, from 10 units on, so that a far car stays large.
extern "C" void trackside_camera_zoom(uint8_t* rdram, recomp_context* ctx) {
    const gpr camera = camera_argument(ctx, AimedCamera::bytes);
    const Frame frame(rdram, ctx, 0x18);
    const float far = load_float(rdram, camera, AimedCamera::target_distance);
    store_float(rdram, camera, AimedCamera::target_distance, far <= 10.0f ? 9.0f : far - 1.0f);
    const float widest = globals::aimed_camera_default_angle(rdram);
    const float zoom = 0.25f + load_float(rdram, camera, AimedCamera::target_distance) * 0.125f;
    frame.call(camera_set_view_angle, camera, widest * 0.03f + widest * 0.97f / zoom);
}

// Flags of a trackside camera's key, see src/game_scene_camera.cpp.
namespace {
constexpr int aims = 0x40, rolls = 0x200, has_path = 0x1000;
}

// camera_path_measure(path, load address): fills in the length from each point to
// the next. The last point gets 0. The second argument is not used.
extern "C" void camera_path_measure(uint8_t* rdram, recomp_context* ctx) {
    const gpr path = ctx->r4;
    wdc_require_guest_range(path, 4, 4);
    const Frame frame(rdram, ctx, 0x30);
    const auto point = [&](int32_t i) { return ADD32(path, i * CameraPath::point_bytes + CameraPath::points); };
    int32_t i = 0;
    for (; i < int32_t(MEM_W(CameraPath::segments, path)); ++i)
        store_float(rdram, path, i * CameraPath::point_bytes + CameraPath::points + CameraPath::point_length, frame.call_float(wdc_distance3, point(i), point(i + 1)));
    store_float(rdram, path, int32_t(MEM_W(CameraPath::segments, path)) * CameraPath::point_bytes + CameraPath::points + CameraPath::point_length, 0.0f);
}

// camera_key_finish_loading(key, load address): finishes a camera key read from the
// cartridge. Turns the path's offset into a pointer, measures the path and
// turns the key's seconds into a speed, 0 for a key without a time. When the
// key also aims, the second half of the path is what it looks at.
extern "C" void camera_key_finish_loading(uint8_t* rdram, recomp_context* ctx) {
    const gpr key = ctx->r4, loaded = ctx->r5;
    wdc_require_guest_range(key, CameraKey::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const auto has = [&](int flag) { return (MEM_W(CameraKey::flags, key) & flag) != 0; };
    const auto path = [&] { return gpr(MEM_W(CameraKey::path, key)); };
    if (!has(has_path)) return;
    frame.call(relocate_pointer, ADD32(key, CameraKey::path), loaded);
    frame.call(camera_path_measure, path(), loaded);
    // The last point of a path that rolls the camera holds the angle instead.
    if (has(rolls)) MEM_W(CameraPath::segments, path()) = MEM_W(CameraPath::segments, path()) - 1;
    const int32_t count = has(aims) ? int32_t(MEM_W(CameraPath::segments, path())) >> 1 : int32_t(MEM_W(CameraPath::segments, path()));
    float total = 0.0f;
    for (int32_t i = 0; i < count; ++i) total += load_float(rdram, path(), i * CameraPath::point_bytes + CameraPath::points + CameraPath::point_length);
    const float seconds = load_float(rdram, key, CameraKey::speed);
    store_float(rdram, key, CameraKey::speed, seconds != 0.0f ? total / seconds : 0.0f);
}
