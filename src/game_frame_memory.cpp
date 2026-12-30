#include "guest_call.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include "guest_memory.h"

extern "C" {
void matrix_to_rsp(uint8_t*, recomp_context*); // matrix, out: the RSP's form
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The memory a frame's display lists point into. Both passes of a frame have
// one: the list grows up from its start, and what its commands and draw records
// use is taken from its end downwards, so nothing is ever freed. Each kind of
// data has its own function, which returns the address. When the two meet it only
// prints a complaint: the caller gets the memory anyway. Game thread.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

struct Memory { gpr commands, free; }; // u32 addresses: the list's end, the lowest taken byte
constexpr Memory calc{globals::scene_commands, globals::scene_data}; // first pass: what to draw, and where
constexpr Memory draw{globals::frame_commands, globals::packet_cursor}; // second pass: the picture

constexpr int command_bytes = 8, matrix_bytes = 0x40, reference_bytes = 0x10, node_bytes = 0x30, model_draw_bytes = 8,
    placed_model_bytes = 0x10;
constexpr int reference_object = 0x0, node_type = 0x4; // u32, s32

// Takes `bytes` off the end and returns their address.
int32_t take(uint8_t* rdram, const Frame& frame, const Memory& memory, uint32_t bytes, uint32_t complaint,
             uint32_t keep = ~0u) {
    const uint32_t taken = (uint32_t(AT_W(memory.free)) - bytes) & keep;
    AT_W(memory.free) = taken;
    if (uint32_t(AT_W(memory.commands)) < taken) return taken;
    frame.call(sdk_rmonPrintf_empty, address(complaint));
    return AT_W(memory.free);
}
constexpr uint32_t whole_16 = ~0xFu; // for sizes that are no multiple of 16

// A draw record's reference to one object: 16 bytes, the object's address first.
void take_reference(uint8_t* rdram, recomp_context* ctx, uint32_t complaint) {
    const int32_t object = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const gpr reference = take(rdram, frame, calc, reference_bytes, complaint);
    MEM_W(reference_object, reference) = object;
    ctx->r2 = reference;
}

// An even number of commands, so that the memory stays aligned to 16 bytes.
uint32_t command_room(gpr count) { return ((uint32_t(count) + 1) & 0xFFFE) * command_bytes; }
}

// scene_memory_allocate(bytes): first pass, any size.
extern "C" void scene_memory_allocate(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t bytes = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, bytes, rom_text::allocating_calc_space_too_far_back.address, whole_16);
}

// scene_memory_light(): a light, 16 bytes. Uncalled.
extern "C" void scene_memory_light(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, 0x10, rom_text::allocating_a_light_too_far_back.address);
}

// scene_memory_matrix(): a matrix, 0x40 bytes.
extern "C" void scene_memory_matrix(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t matrix = take(rdram, frame, calc, matrix_bytes, rom_text::allocating_a_mtx_too_far_back.address);
    globals::scene_matrix_count(rdram) = globals::scene_matrix_count(rdram) + 1;
    ctx->r2 = matrix;
}

// scene_memory_copy_matrix(float32 matrix): a copy of it in the RSP's form.
extern "C" void scene_memory_copy_matrix(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t copy = take(rdram, frame, calc, matrix_bytes, rom_text::allocating_a_mtx_too_far_back_2.address);
    globals::scene_matrix_count(rdram) = globals::scene_matrix_count(rdram) + 1;
    frame.call(matrix_to_rsp, matrix, copy);
    ctx->r2 = AT_W(calc.free);
}

// scene_memory_matrices(count): that many matrices.
extern "C" void scene_memory_matrices(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t matrices = take(rdram, frame, calc, count * matrix_bytes, rom_text::allocating_a_mtx_too_far_back_3.address);
    globals::scene_matrix_count(rdram) = globals::scene_matrix_count(rdram) + count;
    ctx->r2 = matrices;
}

// scene_memory_highlight(): a highlight, 16 bytes. Uncalled.
extern "C" void scene_memory_highlight(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, 0x10, rom_text::allocating_a_hilite_too_far_back.address);
}

// scene_memory_reflection_vectors(): the two vectors that reflections are made with, 0x20 bytes.
extern "C" void scene_memory_reflection_vectors(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, 0x20, rom_text::allocating_a_lookat_too_far_back.address);
}

// scene_memory_viewport(): a viewport, 16 bytes.
extern "C" void scene_memory_viewport(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, 0x10, rom_text::allocating_a_vp_too_far_back.address);
}

// scene_memory_display_list(count): a display list for the first pass. Uncalled.
extern "C" void scene_memory_display_list(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t bytes = command_room(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, bytes, rom_text::allocating_some_gfx_too_far_back_calc.address);
}

// draw_memory_display_list(count): a display list of `count` commands, second pass.
extern "C" void draw_memory_display_list(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t bytes = command_room(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, draw, bytes, rom_text::allocating_some_gfx_too_far_back_draw.address);
}

// scene_memory_placed_models(count, placed models): model draws of 8 bytes, each set to
// the next placed model. Those are 16 bytes: a model's address and its place.
extern "C" void scene_memory_placed_models(uint8_t* rdram, recomp_context* ctx) {
    const int32_t count = ctx->r4, models = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const gpr draws = take(rdram, frame, calc, uint32_t(count) * model_draw_bytes, rom_text::allocating_some_gtobjects_too_far_back.address, whole_16);
    for (int32_t i = count - 1; i >= 0; --i) MEM_W(i * model_draw_bytes, draws) = models + i * placed_model_bytes;
    ctx->r2 = draws;
}

// scene_memory_model_reference(object), scene_memory_reflecting_model_reference, scene_memory_articulated_model_reference, scene_memory_stamp_reference: a
// draw's reference to one model, one reflecting model, one articulated model
// and one stamp. Returns it; the other 12 bytes are for the drawing code.
extern "C" void scene_memory_model_reference(uint8_t* rdram, recomp_context* ctx) { take_reference(rdram, ctx, rom_text::allocating_a_gtobject_too_far_back.address); }
// scene_memory_reflecting_model_reference(object): see scene_memory_model_reference.
extern "C" void scene_memory_reflecting_model_reference(uint8_t* rdram, recomp_context* ctx) { take_reference(rdram, ctx, rom_text::allocating_a_gtenvmapobject_too_far_back.address); }
// scene_memory_articulated_model_reference(object): see scene_memory_model_reference.
extern "C" void scene_memory_articulated_model_reference(uint8_t* rdram, recomp_context* ctx) { take_reference(rdram, ctx, rom_text::allocating_a_gtskinobject_too_far_back.address); }
// scene_memory_stamp_reference(object): see scene_memory_model_reference.
extern "C" void scene_memory_stamp_reference(uint8_t* rdram, recomp_context* ctx) { take_reference(rdram, ctx, rom_text::allocating_a_gtstampobject_too_far_back.address); }

// scene_memory_nodes(count, type): several nodes for a scene's draw list, all of
// one type. Uncalled.
extern "C" void scene_memory_nodes(uint8_t* rdram, recomp_context* ctx) {
    const int32_t count = ctx->r4, type = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const gpr nodes = take(rdram, frame, calc, uint32_t(count) * node_bytes, rom_text::allocating_some_gttodraws_too_far_back.address, whole_16);
    for (int32_t i = count - 1; i >= 0; --i) MEM_W(i * node_bytes + node_type, nodes) = type;
    ctx->r2 = nodes;
}

// scene_memory_node(type): a node for a scene's draw list, 0x30 bytes. The rest
// of it depends on the type.
extern "C" void scene_memory_node(uint8_t* rdram, recomp_context* ctx) {
    const int32_t type = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const gpr node = take(rdram, frame, calc, node_bytes, rom_text::allocating_a_gttodraw_too_far_back.address);
    MEM_W(node_type, node) = type;
    ctx->r2 = node;
}

// draw_memory_triangles(count): triangles as BOSS takes them, 0x40 bytes each.
extern "C" void draw_memory_triangles(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, draw, count * 0x40, rom_text::allocating_some_ztxtris_too_far_back.address);
}

// draw_memory_quads(count): the same with four corners, 0x50 bytes each.
extern "C" void draw_memory_quads(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, draw, count * 0x50, rom_text::allocating_some_ztxquads_too_far_back.address);
}

// draw_memory_empty_packet(): a packet without a polygon, 16 bytes.
extern "C" void draw_memory_empty_packet(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, draw, 0x10, rom_text::allocating_a_znull_too_far_back.address);
}

// scene_memory_points(count): points as the RSP transforms them, 16 bytes each.
extern "C" void scene_memory_points(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, count * 0x10, rom_text::allocating_some_zvtxdests_too_far_back.address);
}

// scene_memory_texture_coordinates(count): texture coordinates, 4 bytes each, by the eight.
extern "C" void scene_memory_texture_coordinates(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, ((count + 7) & 0xFFF8) * 4, rom_text::allocating_some_ztxtrs_too_far_back.address);
}

// scene_memory_empty(): empties the first pass's memory.
extern "C" void scene_memory_empty(uint8_t* rdram, recomp_context*) {
    globals::scene_matrix_count(rdram) = 0;
    AT_W(calc.free) = (uint32_t(globals::scene_commands_capacity(rdram)) * command_bytes + uint32_t(globals::scene_commands_start(rdram))) & whole_16;
}

// draw_memory_empty(): empties the second pass's memory in the current buffer.
extern "C" void draw_memory_empty(uint8_t* rdram, recomp_context*) {
    const uint32_t start = AT_W(ADD32(globals::packet_arenas, uint32_t(globals::packet_bank(rdram)) * 4));
    AT_W(draw.free) = (start + uint32_t(globals::packet_capacity(rdram)) * command_bytes) & whole_16;
}

// cache_claim_lines(address, bytes): claims the data cache's lines for memory
// that is about to be overwritten, so that they are not read first. `bytes` must
// be a multiple of 16, a line. The port has no cache to claim, and its build
// removes the cache instructions, so this and cache_claim_six_lines do nothing.
extern "C" void cache_claim_lines(uint8_t*, recomp_context*) {
}
// cache_claim_six_lines(address): the same for six lines, 0x60 bytes.
extern "C" void cache_claim_six_lines(uint8_t*, recomp_context*) {
}
