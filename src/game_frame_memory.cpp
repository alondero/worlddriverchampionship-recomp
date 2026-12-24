#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void func_8001A6E4(uint8_t*, recomp_context*); // matrix, out: the RSP's form
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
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
constexpr Memory calc{address(0x8007ED40), address(0x8007FE70)}; // first pass: what to draw, and where
constexpr Memory draw{address(0x8007ED84), address(0x8007FE74)}; // second pass: the picture
constexpr gpr calc_start = address(0x8007ED50), calc_commands = address(0x8007ED54); // size in commands of 8 bytes
constexpr gpr draw_commands = address(0x8007ED90), draw_buffer = address(0x8007ED94);
constexpr gpr draw_starts = address(0x800B3830); // u32[]: the frame being drawn uses `draw_buffer`
constexpr gpr matrix_count = address(0x8007FE78); // s32, matrices of the first pass; nothing reads it

constexpr int command_bytes = 8, matrix_bytes = 0x40, reference_bytes = 0x10, node_bytes = 0x30, model_draw_bytes = 8,
    placed_model_bytes = 0x10, node_type = 0x4;

// Takes `bytes` off the end and returns their address.
int32_t take(uint8_t* rdram, const Frame& frame, const Memory& memory, uint32_t bytes, uint32_t complaint,
             uint32_t keep = ~0u) {
    const uint32_t taken = (uint32_t(MEM_W(0, memory.free)) - bytes) & keep;
    MEM_W(0, memory.free) = taken;
    if (uint32_t(MEM_W(0, memory.commands)) < taken) return taken;
    frame.call(func_8006F63C, address(complaint));
    return MEM_W(0, memory.free);
}
constexpr uint32_t whole_16 = ~0xFu; // for sizes that are no multiple of 16

// A draw record's reference to one object: 16 bytes, the object's address first.
void take_reference(uint8_t* rdram, recomp_context* ctx, uint32_t complaint) {
    const int32_t object = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const gpr reference = take(rdram, frame, calc, reference_bytes, complaint);
    MEM_W(0, reference) = object;
    ctx->r2 = reference;
}

// An even number of commands, so that the memory stays aligned to 16 bytes.
uint32_t command_room(gpr count) { return ((uint32_t(count) + 1) & 0xFFFE) * command_bytes; }
}

// USA func_8002CE10(bytes): first pass, any size.
extern "C" void func_8002CE10(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t bytes = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, bytes, 0x8009ADF0, whole_16);
}

// USA func_8002CE70(): a light, 16 bytes. Uncalled.
extern "C" void func_8002CE70(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, 0x10, 0x8009AE18);
}

// USA func_8002CEC8(): a matrix, 0x40 bytes.
extern "C" void func_8002CEC8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t matrix = take(rdram, frame, calc, matrix_bytes, 0x8009AE3C);
    MEM_W(0, matrix_count) = MEM_W(0, matrix_count) + 1;
    ctx->r2 = matrix;
}

// USA func_8002CF30(float32 matrix): a copy of it in the RSP's form.
extern "C" void func_8002CF30(uint8_t* rdram, recomp_context* ctx) {
    const gpr matrix = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t copy = take(rdram, frame, calc, matrix_bytes, 0x8009AE5C);
    MEM_W(0, matrix_count) = MEM_W(0, matrix_count) + 1;
    frame.call(func_8001A6E4, matrix, copy);
    ctx->r2 = MEM_W(0, calc.free);
}

// USA func_8002CFB4(count): that many matrices.
extern "C" void func_8002CFB4(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t matrices = take(rdram, frame, calc, count * matrix_bytes, 0x8009AE7C);
    MEM_W(0, matrix_count) = MEM_W(0, matrix_count) + count;
    ctx->r2 = matrices;
}

// USA func_8002D02C(): a highlight, 16 bytes. Uncalled.
extern "C" void func_8002D02C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, 0x10, 0x8009AE9C);
}

// USA func_8002D084(): the two vectors that reflections are made with, 0x20 bytes.
extern "C" void func_8002D084(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, 0x20, 0x8009AEC0);
}

// USA func_8002D0DC(): a viewport, 16 bytes.
extern "C" void func_8002D0DC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, 0x10, 0x8009AEE4);
}

// USA func_8002D134(count): a display list for the first pass. Uncalled.
extern "C" void func_8002D134(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t bytes = command_room(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, bytes, 0x8009AF04);
}

// USA func_8002D198(count): a display list of `count` commands, second pass.
extern "C" void func_8002D198(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t bytes = command_room(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, draw, bytes, 0x8009AF30);
}

// USA func_8002D1FC(count, placed models): model draws of 8 bytes, each set to
// the next placed model. Those are 16 bytes: a model's address and its place.
extern "C" void func_8002D1FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t count = ctx->r4, models = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const gpr draws = take(rdram, frame, calc, uint32_t(count) * model_draw_bytes, 0x8009AF5C, whole_16);
    for (int32_t i = count - 1; i >= 0; --i) MEM_W(i * model_draw_bytes, draws) = models + i * placed_model_bytes;
    ctx->r2 = draws;
}

// USA func_8002D2B0(object), func_8002D314, func_8002D378, func_8002D3DC: a
// draw's reference to one model, one reflecting model, one articulated model
// and one stamp. Returns it; the other 12 bytes are for the drawing code.
extern "C" void func_8002D2B0(uint8_t* rdram, recomp_context* ctx) { take_reference(rdram, ctx, 0x8009AF88); }
// USA func_8002D314(object): see func_8002D2B0.
extern "C" void func_8002D314(uint8_t* rdram, recomp_context* ctx) { take_reference(rdram, ctx, 0x8009AFB0); }
// USA func_8002D378(object): see func_8002D2B0.
extern "C" void func_8002D378(uint8_t* rdram, recomp_context* ctx) { take_reference(rdram, ctx, 0x8009AFDC); }
// USA func_8002D3DC(object): see func_8002D2B0.
extern "C" void func_8002D3DC(uint8_t* rdram, recomp_context* ctx) { take_reference(rdram, ctx, 0x8009B008); }

// USA func_8002D440(count, type): several nodes for a scene's draw list, all of
// one type. Uncalled.
extern "C" void func_8002D440(uint8_t* rdram, recomp_context* ctx) {
    const int32_t count = ctx->r4, type = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const gpr nodes = take(rdram, frame, calc, uint32_t(count) * node_bytes, 0x8009B034, whole_16);
    for (int32_t i = count - 1; i >= 0; --i) MEM_W(i * node_bytes + node_type, nodes) = type;
    ctx->r2 = nodes;
}

// USA func_8002D4F4(type): a node for a scene's draw list, 0x30 bytes. The rest
// of it depends on the type.
extern "C" void func_8002D4F4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t type = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const gpr node = take(rdram, frame, calc, node_bytes, 0x8009B060);
    MEM_W(node_type, node) = type;
    ctx->r2 = node;
}

// USA func_8002D558(count): triangles as BOSS takes them, 0x40 bytes each.
extern "C" void func_8002D558(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, draw, count * 0x40, 0x8009B088);
}

// USA func_8002D5B4(count): the same with four corners, 0x50 bytes each.
extern "C" void func_8002D5B4(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, draw, count * 0x50, 0x8009B0B0);
}

// USA func_8002D618(): a packet without a polygon, 16 bytes.
extern "C" void func_8002D618(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, draw, 0x10, 0x8009B0D8);
}

// USA func_8002D670(count): points as the RSP transforms them, 16 bytes each.
extern "C" void func_8002D670(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, count * 0x10, 0x8009B0FC);
}

// USA func_8002D6CC(count): texture coordinates, 4 bytes each, by the eight.
extern "C" void func_8002D6CC(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = take(rdram, frame, calc, ((count + 7) & 0xFFF8) * 4, 0x8009B128);
}

// USA func_8002D730(): empties the first pass's memory.
extern "C" void func_8002D730(uint8_t* rdram, recomp_context*) {
    MEM_W(0, matrix_count) = 0;
    MEM_W(0, calc.free) = (uint32_t(MEM_W(0, calc_commands)) * command_bytes + uint32_t(MEM_W(0, calc_start))) & whole_16;
}

// USA func_8002D768(): empties the second pass's memory in the current buffer.
extern "C" void func_8002D768(uint8_t* rdram, recomp_context*) {
    const uint32_t start = MEM_W(0, ADD32(draw_starts, uint32_t(MEM_W(0, draw_buffer)) * 4));
    MEM_W(0, draw.free) = (start + uint32_t(MEM_W(0, draw_commands)) * command_bytes) & whole_16;
}

// USA func_8002D7B0(address, bytes): claims the data cache's lines for memory
// that is about to be overwritten, so that they are not read first. `bytes` must
// be a multiple of 16, a line. The port has no cache to claim, and its build
// removes the cache instructions, so this and func_8002D7D0 do nothing.
extern "C" void func_8002D7B0(uint8_t*, recomp_context*) {
}
// USA func_8002D7D0(address): the same for six lines, 0x60 bytes.
extern "C" void func_8002D7D0(uint8_t*, recomp_context*) {
}
