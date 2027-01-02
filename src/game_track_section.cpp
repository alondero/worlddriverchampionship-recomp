#include "game_cheats.h"
#include "game_visibility.h"
#include "game_scene_room.h"
#include "game_track.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#ifndef WDC_ORACLE
#include "render3d.h"
#endif

extern "C" {
void scene_append_draw(uint8_t*, recomp_context*); // scene, draw record: append
void vec3_dot(uint8_t*, recomp_context*); // vector, vector: dot product
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void vec3_from_fixed_point(uint8_t*, recomp_context*); // out float[3], fixed s32[3]
void rsp_matrix_move(uint8_t*, recomp_context*); // matrix, scale bits, fixed s32[3]
void model_transform_rigid_points(uint8_t*, recomp_context*); // draw one submodel
void rsp_end_job_with_signal(uint8_t*, recomp_context*); // restore the previous matrix
void scene_memory_matrices(uint8_t*, recomp_context*); // count: arena matrices, 0x40 bytes each
void scene_memory_placed_models(uint8_t*, recomp_context*); // count, prop table: arena prop draws
void scene_memory_model_reference(uint8_t*, recomp_context*); // model: arena draw
void scene_memory_node(uint8_t*, recomp_context*); // type: arena draw record
}

// track_section_draw(section): queues one visible track section and its props.
// The camera depth picks a detail level (0 nearest), the level picks the
// material set and the texture detail. Game thread; a section is loaded track
// data and all globals are fixed USA addresses. A section that the frame has no
// memory for is left out.
namespace {
using layout::Matrix, layout::Node, layout::Scene;
using wdc::guest::address;
using wdc::track::PlacedModel, wdc::track::Section;

// A section's node of the draw list.
constexpr int section_node = 0x301;
constexpr int node_section = Node::content + layout::SectionContent::section, node_draw = Node::content + layout::SectionContent::draw;
constexpr int node_prop_draws = Node::content + layout::SectionContent::prop_draws, node_materials = Node::content + layout::SectionContent::materials;
constexpr int node_detail = Node::content + layout::SectionContent::drawn_detail;
// Sets of material tables in the track data, by distance.
constexpr int near_materials = wdc::track::materials, far_materials = near_materials + 2 * wdc::track::materials_bytes;

bool plain_mirror(uint8_t* rdram) {
    return MEM_W(Scene::secondary, globals::active_scene(rdram)) != 0 && !wdc::visibility::full_mirror();
}
int32_t detail_level(uint8_t* rdram, float depth) {
    const int32_t units = TRUNC_W_S(depth);
    const int32_t level = units < 48 ? 0 : units < 288 ? units / 48 : 6;
    if (globals::scene_players(rdram) == 2 && !wdc::visibility::split_in_full()) return MEM_W(level * 4, globals::track_split_levels);
    if (plain_mirror(rdram)) return MEM_W(level * 4, globals::track_secondary_levels);
    return level;
}

// The most first-pass memory a section takes, see src/game_scene_room.h.
uint32_t section_bytes(const uint8_t* rdram, gpr section, int props_drawn) {
    using namespace wdc::scene;
    const int count = MEM_BU(Section::prop_count, section);
    uint32_t bytes = node_bytes + reference_bytes + (count * model_draw_bytes + 15) + (count + 1) * matrix_bytes + job_bytes;
    const auto submodel = [&](gpr field) { bytes += model_bytes(rdram, field) + 2 * command_bytes; };
    submodel(ADD32(section, Section::model));
    for (int i = 0; i < props_drawn; ++i) submodel(ADD32(MEM_W(Section::props, section), i * PlacedModel::bytes + PlacedModel::model));
    return bytes;
}
}

extern "C" void track_section_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr section = ctx->r4;
    wdc_require_guest_range(section, Section::sound_count + 1, 4);
#ifndef WDC_ORACLE
    if (wdc::render3d::recording()) { // it has the whole course already
        ctx->r2 = 1;
        return;
    }
#endif
    const wdc::guest::Frame frame(rdram, ctx, 0x78);
    // A secondary view draws no props, unless the settings ask for a full mirror.
    const auto props = [&] { return !plain_mirror(rdram) ? int(MEM_BU(Section::prop_count, section)) : 0; };

    if (!wdc::scene::fits(rdram, frame, [&] { return section_bytes(rdram, section, props()); })) {
        ctx->r2 = 1;
        return;
    }
    const gpr draw = frame.call(scene_memory_node, section_node);
    wdc_require_guest_range(draw, node_detail + 4, 4);
    MEM_W(node_section, draw) = int32_t(section);
    MEM_W(node_draw, draw) = int32_t(frame.call(scene_memory_model_reference, ADD32(section, Section::model)));
    if (!plain_mirror(rdram))
        MEM_W(node_prop_draws, draw) = int32_t(frame.call(scene_memory_placed_models, int(MEM_BU(Section::prop_count, section)), int32_t(MEM_W(Section::props, section))));

    const gpr position = frame.local(0x60), offset = frame.local(0x54);
    frame.call(vec3_from_fixed_point, position, ADD32(section, Section::position));
    frame.call(vec3_subtract, offset, position, int32_t(globals::scene_camera(rdram)) + layout::Camera::position);
    const float depth = frame.call_float(vec3_dot, offset, int32_t(globals::scene_camera(rdram)));

    const int32_t level = wdc::visibility::track_detail(detail_level(rdram, depth));
    const int32_t threshold = wdc::cheats::enabled(wdc::cheats::Cheat::RetroGraphics) ? 0 : int32_t(globals::track_material_threshold(rdram));
    MEM_W(node_materials, draw) = int32_t(globals::track(rdram)) + (level < threshold ? near_materials : far_materials);
    MEM_W(node_detail, draw) = 0x100u << (level & 31);

    gpr matrix = frame.call(scene_memory_matrices, int(MEM_BU(Section::prop_count, section)) + 1);
    frame.call(rsp_matrix_move, matrix, int32_t(globals::track_section_matrix(rdram)), ADD32(section, Section::position));
    if (props() > 0)
        for (int i = 0; i < int(MEM_BU(Section::prop_count, section)); ++i)
            frame.call(rsp_matrix_move, ADD32(matrix, (i + 1) * Matrix::bytes), int32_t(globals::track_prop_matrix(rdram)),
                       ADD32(MEM_W(Section::props, section), i * PlacedModel::bytes + PlacedModel::position));

    // Load the next matrix, then draw its submodel.
    const auto submodel = [&](gpr model) {
        wdc::scene::command(rdram, 0x0403F830, uint32_t(matrix) & 0xFFFFFF);
        wdc::scene::command(rdram, 0x0A000830, 0x087008B0);
        matrix = ADD32(matrix, Matrix::bytes);
        frame.call(model_transform_rigid_points, model);
    };
    submodel(MEM_W(node_draw, draw));
    if (props() > 0)
        for (int i = 0; i < int(MEM_BU(Section::prop_count, section)); ++i) submodel(ADD32(MEM_W(node_prop_draws, draw), i * wdc::scene::model_draw_bytes));
    frame.call(rsp_end_job_with_signal);
    frame.call(scene_append_draw, int32_t(globals::active_scene(rdram)), draw);
    ctx->r2 = 1;
}
