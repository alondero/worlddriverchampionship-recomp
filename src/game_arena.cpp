#include "game_frame_list.h"
#include "game_visibility.h"
#include "guest_call.h"
#include "guest_globals.h"

extern "C" void heap_allocate(uint8_t*, recomp_context*); // descending heap allocator

// frame_arena_allocate(command bytes, packet bytes, shared bytes): allocates the
// frame arenas for a scene on the loading thread, after the previous scene's
// graphics have drained. Capacities are published in 8-byte units.
extern "C" void frame_arena_allocate(uint8_t* rdram, recomp_context* ctx) {
    using wdc::frame_list::Output, wdc::frame_list::packet_arena;
    uint32_t command_bytes = uint32_t(ctx->r4);
    uint32_t packet_bytes = uint32_t(ctx->r5);
    const int32_t shared_bytes = int32_t(ctx->r6);
    const wdc::guest::Frame frame(rdram, ctx, 0x18);

    const gpr shared = frame.call(heap_allocate, shared_bytes);
    MEM_W(Output::start, globals::rdp_output) = int32_t(shared);
    MEM_W(Output::end, globals::rdp_output) = int32_t(ADD32(shared, shared_bytes));
    if (const uint32_t packets = wdc::visibility::reserve_packet_arenas(packet_bytes)) {
        AT_W(packet_arena(1)) = packets + packet_bytes;
        AT_W(packet_arena(0)) = packets;
    } else {
        AT_W(packet_arena(1)) = frame.call(heap_allocate, packet_bytes);
        AT_W(packet_arena(0)) = frame.call(heap_allocate, packet_bytes);
    }

    uint32_t commands = wdc::visibility::reserve_command_arena(command_bytes);
    if (!commands) commands = uint32_t(frame.call(heap_allocate, command_bytes));
    globals::scene_commands_start(rdram) = commands;
    globals::scene_commands_capacity(rdram) = command_bytes >> 3;
    globals::packet_capacity(rdram) = packet_bytes >> 3;
}
