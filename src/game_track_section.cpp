#include "game_cheats.h"
#include "game_visibility.h"
#include "game_scene_room.h"
#include "guest_memory.h"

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
using wdc::guest::address;

constexpr gpr active_scene = address(0x8007E570);
constexpr gpr camera = address(0x8007ED6C); // float32: +0x00 forward, +0x30 position
constexpr gpr detail_mode = address(0x8007E580);
constexpr gpr section_scale = address(0x8007E924), prop_scale = address(0x8007E928);
constexpr gpr material_threshold = address(0x8007E930);
constexpr uint32_t secondary_levels = 0x8007E934, split_levels = 0x8007E950; // s32[7]
constexpr gpr material_table = address(0x800821B0);

int32_t detail_level(uint8_t* rdram, float depth) {
    const int32_t units = TRUNC_W_S(depth);
    const int32_t level = units < 48 ? 0 : units < 288 ? units / 48 : 6;
    if (MEM_W(0, detail_mode) == 2) return MEM_W(level * 4, address(split_levels));
    if (MEM_W(0x7C, MEM_W(0, active_scene)) != 0) return MEM_W(level * 4, address(secondary_levels));
    return level;
}

// The most first-pass memory a section takes, see src/game_scene_room.h.
uint32_t section_bytes(const uint8_t* rdram, gpr section, int props_drawn) {
    using namespace wdc::scene;
    const int count = MEM_BU(0x1E, section);
    uint32_t bytes = node_bytes + reference_bytes + (count * model_draw_bytes + 15) + (count + 1) * matrix_bytes + job_bytes;
    const auto submodel = [&](gpr field) { bytes += model_bytes(rdram, field) + 2 * command_bytes; };
    submodel(ADD32(section, 0x8));
    for (int i = 0; i < props_drawn; ++i) submodel(ADD32(MEM_W(0x18, section), i * 0x10));
    return bytes;
}
}

extern "C" void track_section_draw(uint8_t* rdram, recomp_context* ctx) {
    const gpr section = ctx->r4;
    wdc_require_guest_range(section, 0x20, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x78);
    // A secondary view draws no props.
    const auto props = [&] { return MEM_W(0x7C, MEM_W(0, active_scene)) == 0 ? int(MEM_BU(0x1E, section)) : 0; };

    if (!wdc::scene::fits(rdram, frame, [&] { return section_bytes(rdram, section, props()); })) {
        ctx->r2 = 1;
        return;
    }
    const gpr draw = frame.call(scene_memory_node, 0x301);
    wdc_require_guest_range(draw, 0x1C, 4);
    MEM_W(0x8, draw) = int32_t(section);
    MEM_W(0xC, draw) = int32_t(frame.call(scene_memory_model_reference, ADD32(section, 0x8)));
    if (MEM_W(0x7C, MEM_W(0, active_scene)) == 0)
        MEM_W(0x10, draw) = int32_t(frame.call(scene_memory_placed_models, int(MEM_BU(0x1E, section)), int32_t(MEM_W(0x18, section))));

    const gpr position = frame.local(0x60), offset = frame.local(0x54);
    frame.call(vec3_from_fixed_point, position, ADD32(section, 0xC));
    frame.call(vec3_subtract, offset, position, int32_t(MEM_W(0, camera)) + 0x30);
    const float depth = frame.call_float(vec3_dot, offset, int32_t(MEM_W(0, camera)));

    const int32_t level = wdc::visibility::track_detail(detail_level(rdram, depth));
    const int32_t threshold = wdc::cheats::enabled(wdc::cheats::Cheat::RetroGraphics) ? 0 : int32_t(MEM_W(0, material_threshold));
    MEM_W(0x14, draw) = int32_t(MEM_W(0, material_table)) + (level < threshold ? 0xF4 : 0x144);
    MEM_W(0x18, draw) = 0x100u << (level & 31);

    gpr matrix = frame.call(scene_memory_matrices, int(MEM_BU(0x1E, section)) + 1);
    frame.call(rsp_matrix_move, matrix, int32_t(MEM_W(0, section_scale)), ADD32(section, 0xC));
    if (props() > 0)
        for (int i = 0; i < int(MEM_BU(0x1E, section)); ++i)
            frame.call(rsp_matrix_move, ADD32(matrix, (i + 1) * 0x40), int32_t(MEM_W(0, prop_scale)),
                       ADD32(MEM_W(0x18, section), i * 0x10 + 4));

    // Load the next matrix, then draw its submodel.
    const auto submodel = [&](gpr model) {
        wdc::scene::command(rdram, 0x0403F830, uint32_t(matrix) & 0xFFFFFF);
        wdc::scene::command(rdram, 0x0A000830, 0x087008B0);
        matrix = ADD32(matrix, 0x40);
        frame.call(model_transform_rigid_points, model);
    };
    submodel(MEM_W(0xC, draw));
    if (props() > 0)
        for (int i = 0; i < int(MEM_BU(0x1E, section)); ++i) submodel(ADD32(MEM_W(0x10, draw), i * 8));
    frame.call(rsp_end_job_with_signal);
    frame.call(scene_append_draw, int32_t(MEM_W(0, active_scene)), draw);
    ctx->r2 = 1;
}
