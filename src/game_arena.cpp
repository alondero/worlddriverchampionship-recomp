#include "game_visibility.h"
#include "guest_call.h"

extern "C" void heap_allocate(uint8_t*, recomp_context*); // descending heap allocator

// frame_arena_allocate(command bytes, packet bytes, shared bytes): allocates the
// frame arenas for a scene on the loading thread, after the previous scene's
// graphics have drained. Capacities are published in 8-byte units.
extern "C" void frame_arena_allocate(uint8_t* rdram, recomp_context* ctx) {
    using wdc::guest::address;
    constexpr gpr command_arena = address(0x8007ED50), command_capacity = address(0x8007ED54);
    constexpr gpr packet_capacity = address(0x8007ED90);
    constexpr gpr packet_arenas = address(0x800B3830); // one per buffered frame
    constexpr gpr shared_arena = address(0x800B3838);  // start, end
    uint32_t command_bytes = uint32_t(ctx->r4);
    uint32_t packet_bytes = uint32_t(ctx->r5);
    const int32_t shared_bytes = int32_t(ctx->r6);
    const wdc::guest::Frame frame(rdram, ctx, 0x18);

    const gpr shared = frame.call(heap_allocate, shared_bytes);
    MEM_W(0, shared_arena) = int32_t(shared);
    MEM_W(4, shared_arena) = int32_t(ADD32(shared, shared_bytes));
    if (const uint32_t packets = wdc::visibility::reserve_packet_arenas(packet_bytes)) {
        MEM_W(4, packet_arenas) = packets + packet_bytes;
        MEM_W(0, packet_arenas) = packets;
    } else {
        MEM_W(4, packet_arenas) = frame.call(heap_allocate, packet_bytes);
        MEM_W(0, packet_arenas) = frame.call(heap_allocate, packet_bytes);
    }

    uint32_t commands = wdc::visibility::reserve_command_arena(command_bytes);
    if (!commands) commands = uint32_t(frame.call(heap_allocate, command_bytes));
    MEM_W(0, command_arena) = commands;
    MEM_W(0, command_capacity) = command_bytes >> 3;
    MEM_W(0, packet_capacity) = packet_bytes >> 3;
}
