#include "game_car.h"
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
void vec3_copy(uint8_t*, recomp_context*); // vector copy: destination, source
void vec3_dot(uint8_t*, recomp_context*); // dot product, returns float
void vec3_subtract(uint8_t*, recomp_context*); // vector subtract: out, a, b
void vec3_distance_squared(uint8_t*, recomp_context*); // squared distance, returns float
void course_sound_request(uint8_t*, recomp_context*); // publish a positional sound
void car_queue_draw(uint8_t*, recomp_context*); // submit one car
void model_transform_articulated_points(uint8_t*, recomp_context*); // mesh, position
void rsp_end_job_with_signal(uint8_t*, recomp_context*);
void scene_memory_articulated_model_reference(uint8_t*, recomp_context*); // object -> mesh packet
void scene_memory_node(uint8_t*, recomp_context*); // node type -> draw-list node
}

namespace {
using layout::Node;
using wdc::guest::address;
using wdc::track::CourseObject, wdc::track::Joint, wdc::track::PointGroup;

// Types of draw list nodes, and the fields of an object's.
constexpr int object_node = 0x305, late_cars_node = 0x307;
constexpr int node_object = Node::content + layout::ObjectContent::object, node_draw = Node::content + layout::ObjectContent::draw;
constexpr int node_detail = Node::content + layout::ObjectContent::drawn_detail;
using wdc::guest::Frame;

// Detail bands are 48 world units deep; the last covers everything beyond.
int detail_band(int32_t depth) {
    if (depth < 48) return 0;
    if (depth < 288) return depth / 48;
    return 6;
}

// The most first-pass memory that a joint of an articulated model and those
// below it take, see src/game_scene_points.cpp. The ROM's stack has 64 levels.
uint32_t joint_bytes(const uint8_t* rdram, gpr joint, int levels = 64) {
    using namespace wdc::scene;
    wdc_require_guest_index(levels, 65);
    wdc_require_guest_range(joint, Joint::bytes, 4);
    const int32_t below = MEM_W(Joint::child_count, joint), own = MEM_W(Joint::group_count, joint);
    // Its matrix for its children: the copy, three commands, then a load or two for each child.
    uint32_t bytes = matrix_bytes + 3 * command_bytes;
    for (int32_t i = 0; i < own; ++i) {
        const uint32_t points = MEM_HU(PointGroup::count, ADD32(MEM_W(Joint::groups, joint), i * PointGroup::bytes));
        bytes += matrix_bytes + 5 * command_bytes + batch_bytes(points + 3, points_at_once);
    }
    for (int32_t i = 0; i < below; ++i)
        bytes += 2 * command_bytes + joint_bytes(rdram, MEM_W(i * 4, MEM_W(Joint::children, joint)), levels - 1);
    return bytes;
}
uint32_t object_bytes(const uint8_t* rdram, gpr object) {
    using namespace wdc::scene;
    const uint32_t points = count_at(rdram, MEM_W(CourseObject::model, object), layout::Model::point_count);
    return node_bytes + reference_bytes + points * transformed_bytes + matrix_bytes + command_bytes + job_bytes +
        joint_bytes(rdram, MEM_W(CourseObject::root_joint, object));
}
}

// scene_draw_cars(): submits every simulated car, then closes the car list.
extern "C" void scene_draw_cars(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    if (!wdc::visibility::hide_menu_cars(rdram))
        for (int32_t i = 0; i < globals::race_car_count(rdram); ++i)
            frame.call(car_queue_draw, wdc::car::object(i));
    const gpr finalizer = frame.call(scene_memory_node, late_cars_node);
    frame.call(scene_append_draw, globals::active_scene(rdram), finalizer);
}

// course_object_draw(object): submits one freestanding course object when it is
// within 384 world units of the camera, where its root joint is. One that the frame has no memory for
// is heard but not drawn.
extern "C" void course_object_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4;
    wdc_require_guest_range(object, CourseObject::bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    const auto position = [&] { return gpr(MEM_W(CourseObject::root_joint, object)); };
    const auto eye = [&] { return ADD32(globals::scene_camera(rdram), layout::Camera::position); };
    const float distance_squared = frame.call_float(vec3_distance_squared, position(), eye());
    if (!(distance_squared < wdc::visibility::scenery_cutoff(384.0f * 384.0f))) return;

    if (const gpr sound = MEM_W(CourseObject::sound, object)) {
        frame.call(vec3_copy, ADD32(sound, wdc::track::CourseSound::position), position());
        frame.call(course_sound_request, MEM_W(CourseObject::sound, object));
    }
#ifndef WDC_ORACLE
    if (wdc::render3d::recording()) return wdc::render3d::record_object(object);
#endif
    if (!wdc::scene::fits(rdram, frame, [&] { return object_bytes(rdram, object); })) return;
    const gpr node = frame.call(scene_memory_node, object_node);
    wdc_require_guest_range(node, node_detail + 4, 4);
    frame.call(scene_append_draw, globals::active_scene(rdram), node);
    const gpr offset = frame.local(0x28);
    frame.call(vec3_subtract, offset, position(), eye());
    const int32_t depth = TRUNC_W_S(frame.call_float(vec3_dot, offset, globals::scene_camera(rdram)));
    MEM_W(node_detail, node) = 0x100 << wdc::visibility::track_detail(detail_band(depth));
    const gpr mesh = frame.call(scene_memory_articulated_model_reference, object);
    MEM_W(node_draw, node) = int32_t(mesh);
    frame.call(model_transform_articulated_points, mesh, position());
    MEM_W(node_object, node) = int32_t(object);
    frame.call(rsp_end_job_with_signal);
}
