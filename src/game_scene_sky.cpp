#include "game_framerate.h"
#include "game_scene_room.h"
#include "game_track.h"
#include "game_visibility.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#ifndef WDC_ORACLE
#include "render3d.h"
#endif

extern "C" {
void scene_append_draw(uint8_t*, recomp_context*); // scene, node: append to the draw list
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void rsp_matrix_move(uint8_t*, recomp_context*); // out, RSP matrix, 16.16 offset: a moved copy
void tire_mark_draw(uint8_t*, recomp_context*); // strip: draws one tire mark
void model_transform_rigid_points(uint8_t*, recomp_context*); // draw: transform a rigid model's points
void rsp_end_job_with_signal(uint8_t*, recomp_context*); // (): ends an RSP job
void scene_memory_matrix(uint8_t*, recomp_context*); // (): arena matrix, 0x40 bytes
void scene_memory_model_reference(uint8_t*, recomp_context*); // address of a model field: arena draw
void scene_memory_node(uint8_t*, recomp_context*); // node type -> arena draw-list node
}

// What a scene draws of the course beside its sections and objects: the sky and
// the tire marks. Also the test src/game_track_list.cpp drops unseen sections
// with. Game thread; fixed USA addresses.
namespace {
using namespace wdc::scene;
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;

using layout::Camera, layout::Matrix, layout::Node, layout::Vec3;

// Draw-list nodes.
constexpr int node_sky = 0x102, node_mark = 0x304;
constexpr int node_draw = Node::content + layout::MeshContent::draw, node_materials = Node::content + layout::MeshContent::materials;
constexpr int node_fogged = Node::content + layout::MeshContent::fogged, node_shade = Node::content + layout::MeshContent::shade;

constexpr int point_x = 0, point_y = 2, point_z = 4; // s16, of a model

// Tire marks: 48 strips of 0x498 bytes, see src/game_tire_marks.cpp.
constexpr int strips = 0x200, strip_bytes = 0x498, strip_count = 48;
constexpr int strip_position = 0x4;                  // s32[3], 16.16 world units
constexpr int strip_polygons = 0x1C;                 // s32
constexpr int strip_age = 0x490;                     // u32 frames since it ended, plus one; 0 while a wheel draws it
constexpr uint32_t oldest = 0x800;
constexpr int matrix_integers = 0x18;                // s16[3], whole units of an RSP matrix's offset

constexpr float units_per_point = 1.0f / 32;

// Where a point can be outside the view. x and y are seen when within +-w.
enum Outside : uint32_t { Right = 0x01, Below = 0x02, Behind = 0x04, Left = 0x10, Above = 0x20 };

// The most first-pass memory the sky or a tire mark takes. `field` holds the model's address.
uint32_t drawing_bytes(const uint8_t* rdram, gpr field) {
    return node_bytes + reference_bytes + matrix_bytes + 3 * command_bytes + job_bytes + model_bytes(rdram, field);
}
}

// sky_draw(track): draws the sky around the camera.
extern "C" void sky_draw(uint8_t* rdram, recomp_context* ctx) {
    if (globals::draw_sky(rdram) == 0) return;
#ifndef WDC_ORACLE
    if (wdc::render3d::recording()) return wdc::render3d::record_sky();
#endif
    const gpr track = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (!fits(rdram, frame, [&] { return drawing_bytes(rdram, ADD32(MEM_W(wdc::track::data, track), wdc::track::sky)); })) return;
    const gpr node = frame.call(scene_memory_node, node_sky);
    frame.call(scene_append_draw, int32_t(globals::active_scene(rdram)), node);
    rsp_load_matrix(rdram, rsp_model, globals::sky_matrix);
    rsp_load_matrix(rdram, rsp_view, globals::scene_view_matrix(rdram));
    rsp_multiply(rdram, rsp_model, rsp_view, rsp_product);
    const gpr draw = frame.call(scene_memory_model_reference, ADD32(MEM_W(wdc::track::data, track), wdc::track::sky));
    MEM_W(node_draw, node) = int32_t(draw);
    frame.call(model_transform_rigid_points, draw);
    frame.call(rsp_end_job_with_signal);
}

// view_volume_prepare(): prepares view_volume_test_box for points in 1/32 world units.
extern "C" void view_volume_prepare(uint8_t* rdram, recomp_context*) {
    for (int offset = 0; offset < Matrix::position; offset += 4)
        store_float(rdram, globals::view_volume, offset, load_float(rdram, globals::view_projection_matrix, offset) * units_per_point);
}

// view_volume_test_box(s16[3] corners, float32[3] position, count): 1 when all the
// corners are beyond one side of the view or behind the camera, else 0.
extern "C" void view_volume_test_box(uint8_t* rdram, recomp_context* ctx) {
    const gpr corners = ctx->r4, position = ctx->r5;
    const int32_t count = ctx->r6;
    wdc_require_guest_range(position, Vec3::bytes, 4);
    wdc_require_guest_array(corners, count, point_bytes, 2);
    float offset[3], m[4][4];
    for (int i = 0; i < 3; ++i)
        offset[i] = load_float(rdram, position, i * 4) - load_float(rdram, globals::scene_camera(rdram), Camera::position + i * 4);
    for (int column = 0; column < 4; ++column) {
        const auto from = [&](int row) { return load_float(rdram, globals::view_projection_matrix, row * Matrix::row_bytes + column * 4); };
        store_float(rdram, globals::view_volume, Matrix::position + column * 4,
            from(3) + (offset[0] * from(0) + offset[1] * from(1) + offset[2] * from(2)));
        for (int row = 0; row < 4; ++row) m[row][column] = load_float(rdram, globals::view_volume, row * Matrix::row_bytes + column * 4);
    }
    uint32_t outside = Right | Below | Behind | Left | Above;
    for (int32_t i = 0; i < count; ++i) {
        const gpr corner = ADD32(corners, i * point_bytes);
        const float x = float(MEM_H(point_x, corner)), y = float(MEM_H(point_y, corner)), z = float(MEM_H(point_z, corner));
        const auto along = [&](int column) { return m[3][column] + (x * m[0][column] + y * m[1][column] + z * m[2][column]); };
        const float across = along(0), height = along(1);
        float w = along(3);
        if (!(w < 0.01f)) outside &= ~Behind;
        else if (w < 0.0f) w = -w;
        if (across < w) outside &= ~Right;
        if (height < w) outside &= ~Above;
        if (-w < height) outside &= ~Below;
        if (-w < across) outside &= ~Left;
        if (outside == 0) {
            ctx->r2 = 0;
            return;
        }
    }
    ctx->r2 = 1;
}

// tire_mark_draw(strip): draws one tire mark within 128 world units, or
// further with a longer draw distance. It
// fades through 32 shades in the 2048 frames after it ended.
extern "C" void tire_mark_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr strip = ctx->r4;
    wdc_require_guest_range(strip, strip_bytes, 4);
    if (uint32_t(MEM_W(strip_age, strip)) >= oldest) return;
#ifndef WDC_ORACLE
    if (wdc::render3d::recording()) return; // it has marks of its own
#endif
    const Frame frame(rdram, ctx, 0x80);
    const gpr placed = frame.local(0x40);
    frame.call(rsp_matrix_move, placed, int32_t(globals::track_section_matrix(rdram)), ADD32(strip, strip_position));
    uint32_t distance_squared = 0;
    for (int axis = 0; axis < 3; ++axis) {
        const int32_t units = MEM_H(matrix_integers + axis * 2, placed);
        distance_squared += uint32_t(units * units);
    }
    if (wdc::visibility::effect_too_far(distance_squared)) return;

    if (!fits(rdram, frame, [&] { return drawing_bytes(rdram, strip); })) return;
    const gpr node = frame.call(scene_memory_node, node_mark);
    frame.call(scene_append_draw, int32_t(globals::active_scene(rdram)), node);
    const gpr matrix = frame.call(scene_memory_matrix);
    frame.call(memory_copy, matrix, placed, matrix_bytes);
    rsp_load_matrix(rdram, rsp_view, globals::scene_view_matrix(rdram));
    rsp_load_matrix(rdram, rsp_model, matrix);
    rsp_multiply(rdram, rsp_model, rsp_view, rsp_product);
    const gpr draw = frame.call(scene_memory_model_reference, strip);
    MEM_W(node_draw, node) = int32_t(draw);
    MEM_W(node_materials, node) = int32_t(globals::mark_materials);
    MEM_W(node_fogged, node) = 0;
    MEM_W(node_shade, node) = 31 - (uint32_t(MEM_W(strip_age, strip)) >> 6);
    frame.call(model_transform_rigid_points, draw);
    frame.call(rsp_end_job_with_signal);
}

// tire_marks_age_and_draw(marks): ages the ended strips and draws all of them. Only in
// a race for one player, and not in the mirror, unless the settings ask for more. Ages count 30 a second.
extern "C" void tire_marks_age_and_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr marks = ctx->r4;
    if ((MEM_W(layout::Scene::secondary, globals::active_scene(rdram)) != 0 && !wdc::visibility::full_mirror()) || !wdc::visibility::full_views(globals::scene_count(rdram))) return;
    if (globals::draw_tire_marks(rdram) == 0 || globals::draw_track(rdram) == 0) return;
    wdc_require_guest_range(marks, strips + strip_count * strip_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto strip = [&](int i) { return ADD32(marks, strips + i * strip_bytes); };
    if (wdc::framerate::counts_picture() && int32_t(globals::active_scene(rdram)) == int32_t(globals::scenes.address))
        for (int i = 0; i < strip_count; ++i)
            if (const int32_t age = MEM_W(strip_age, strip(i)); age != 0) MEM_W(strip_age, strip(i)) = age + 1;
    for (int i = 0; i < strip_count; ++i)
        if (MEM_W(strip_polygons, strip(i)) != 0) frame.call(tire_mark_draw, strip(i));
}
