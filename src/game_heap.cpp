#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void func_80002194(uint8_t*, recomp_context*); // end: places the 0x7D00 bytes compressed files are read through, returns their start
void func_800021E8(uint8_t*, recomp_context*); // forgets the second such buffer, which the heap supplies
void func_800252D0(uint8_t*, recomp_context*); // waits for the graphics tasks
void func_80003D84(uint8_t*, recomp_context*); // end: places the two input recordings of 0x37B0 bytes, returns their start
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
}

// The shared memory pool: all RAM between the game's variables and the buffers
// at the top of the first 4 MiB. The frame buffers lie at its start; everything
// else is taken from its end downwards and only ever freed all at once, when a
// scene begins. Nothing checks that the two do not meet.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr gpr pool_start = address(0x800924A0), pool_end = address(0x800924A4); // guest addresses
constexpr gpr frame_buffer_bytes = address(0x800924A8); // s32, reserved at the start
constexpr gpr free_end = address(0x800924AC);           // s32, first byte in use, counted from pool_start

constexpr gpr variables_end = address(0x800E3880), usable_end = address(0x803DFFC0);
constexpr int32_t least_pool = 0x248000;
constexpr gpr too_small = address(0x8009CF80); // "ERROR! Shared memory pool too small!\n"

constexpr uint32_t aligned(uint32_t bytes) { return (bytes + 0xF) & ~0xFu; }
}

// USA func_8003C940(): bytes left between the frame buffers and the allocations.
extern "C" void func_8003C940(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = SUB32(MEM_W(0, free_end), MEM_W(0, frame_buffer_bytes));
}

// USA func_8003C95C(width, height, bytes per pixel, buffers): reserves the frame
// buffers and returns the first one's address, always the start of the pool.
extern "C" void func_8003C95C(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t width = ctx->r4, height = ctx->r5, pixel_bytes = ctx->r6, buffers = ctx->r7;
    MEM_W(0, frame_buffer_bytes) = aligned(width * height * pixel_bytes) * buffers;
    ctx->r2 = MEM_W(0, pool_start);
}

// USA func_8003C9A4(): frees every allocation once the graphics tasks that may
// still read them are done. The frame buffers stay.
extern "C" void func_8003C9A4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800252D0);
    MEM_W(0, free_end) = MEM_W(0, pool_end) - MEM_W(0, pool_start);
}

// USA func_8003C9DC(bytes): allocates below the last allocation, in units of 16
// bytes. Never fails: a caller that asks for too much gets the frame buffers.
extern "C" void func_8003C9DC(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t offset = uint32_t(MEM_W(0, free_end)) - aligned(ctx->r4);
    MEM_W(0, free_end) = offset;
    ctx->r2 = ADD32(MEM_W(0, pool_start), offset);
}

// USA func_8003CA10(): lays the pool out at boot, below the fixed buffers.
// Allocating needs func_8003C9A4 first.
extern "C" void func_8003CA10(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, pool_end) = int32_t(usable_end);
    MEM_W(0, pool_end) = frame.call(func_80003D84, usable_end);
    const gpr end = frame.call(func_80002194, MEM_W(0, pool_end));
    MEM_W(0, pool_end) = end;
    MEM_W(0, pool_start) = int32_t(variables_end);
    if (int32_t(SUB32(end, variables_end)) < least_pool) frame.call(func_8006F63C, too_small);
    frame.call(func_800021E8);
}
