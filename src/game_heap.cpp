#include "guest_call.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include "guest_memory.h"

extern "C" {
void unpack_place_fixed_buffers(uint8_t*, recomp_context*); // end: places the 0x7D00 bytes compressed files are read through, returns their start
void unpack_stream_forget_buffers(uint8_t*, recomp_context*); // forgets the second such buffer, which the heap supplies
void rsp_leave_idle(uint8_t*, recomp_context*); // waits for the graphics tasks
void recording_place_buffers(uint8_t*, recomp_context*); // end: places the two input recordings of 0x37B0 bytes, returns their start
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The shared memory pool: all RAM between the game's variables and the buffers
// at the top of the first 4 MiB. The frame buffers lie at its start; everything
// else is taken from its end downwards and only ever freed all at once, when a
// scene begins. Nothing checks that the two do not meet.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr int32_t least_pool = 0x248000;

constexpr uint32_t aligned(uint32_t bytes) { return (bytes + 0xF) & ~0xFu; }
}

// heap_free_bytes(): bytes left between the frame buffers and the allocations.
extern "C" void heap_free_bytes(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = SUB32(globals::heap_free_end(rdram), globals::heap_frame_buffer_bytes(rdram));
}

// heap_reserve_frame_buffers(width, height, bytes per pixel, buffers): reserves the frame
// buffers and returns the first one's address, always the start of the pool.
extern "C" void heap_reserve_frame_buffers(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t width = ctx->r4, height = ctx->r5, pixel_bytes = ctx->r6, buffers = ctx->r7;
    globals::heap_frame_buffer_bytes(rdram) = aligned(width * height * pixel_bytes) * buffers;
    ctx->r2 = globals::heap_start(rdram);
}

// heap_free_all(): frees every allocation once the graphics tasks that may
// still read them are done. The frame buffers stay.
extern "C" void heap_free_all(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(rsp_leave_idle);
    globals::heap_free_end(rdram) = globals::heap_end(rdram) - globals::heap_start(rdram);
}

// heap_allocate(bytes): allocates below the last allocation, in units of 16
// bytes. Never fails: a caller that asks for too much gets the frame buffers.
extern "C" void heap_allocate(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t offset = uint32_t(globals::heap_free_end(rdram)) - aligned(ctx->r4);
    globals::heap_free_end(rdram) = offset;
    ctx->r2 = ADD32(globals::heap_start(rdram), offset);
}

// heap_setup(): lays the pool out at boot, below the fixed buffers.
// Allocating needs heap_free_all first.
extern "C" void heap_setup(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    globals::heap_end(rdram) = int32_t(globals::heap_usable_end);
    globals::heap_end(rdram) = frame.call(recording_place_buffers, globals::heap_usable_end);
    const gpr end = frame.call(unpack_place_fixed_buffers, globals::heap_end(rdram));
    globals::heap_end(rdram) = end;
    globals::heap_start(rdram) = int32_t(globals::variables_end);
    if (int32_t(SUB32(end, globals::variables_end)) < least_pool) frame.call(sdk_rmonPrintf_empty, rom_text::error_shared_memory_pool_too_small);
    frame.call(unpack_stream_forget_buffers);
}
