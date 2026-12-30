#include "game_framerate.h"
#include "guest_call.h"

extern "C" {
void audio_update_voices_and_plan(uint8_t*, recomp_context*);     // ring write offset, sample count: mix
void wdc_ai_get_length(uint8_t*, recomp_context*); // bytes the DAC has left
void wdc_ai_get_status(uint8_t*, recomp_context*);
void wdc_ai_set_buffer(uint8_t*, recomp_context*); // address, bytes
void do_break(uint32_t vram);
}

// audio_retire_buffer_and_mix(), once per submitted frame on the game thread: frees the
// sample buffers no build has used for three frames, keeps the DAC looping
// over its ring, and mixes ahead of the play position. With more pictures, only
// those that count: a buffer must stay for the three audio plans.
// Globals are fixed USA addresses in runtime-owned RDRAM.
namespace {
using wdc::guest::address;

constexpr uint32_t free_buffers = 0x800D5890; // s32[32], -1 past the end
// u8[32]: set by the mixer and from the list below, cleared here every frame.
constexpr uint32_t buffer_used = 0x800D5910;
constexpr uint32_t idle_frames = 0x800D5930;  // u32[32], consecutive
constexpr uint32_t busy_list = 0x800D59B0;    // s32[10], buffer indices in use
constexpr uint32_t buffer_owner = 0x800D59D8; // u32[32]
constexpr gpr free_cursor = address(0x800D588C);
constexpr int buffer_count = 32, busy_count = 10;

constexpr uint32_t ring = 0x803F0400, ring_bytes = 0x4000;
constexpr gpr rate_index = address(0x8009289C); // u8
constexpr gpr write_offset = address(0x800928C0), previous_offset = address(0x800928C4);

// 0x55EE Hz over the update rate: stereo samples in one mixing step.
int32_t step_samples(uint8_t* rdram, uint32_t vram) {
    const int32_t updates = int32_t(MEM_BU(0, rate_index)) * 2 / 5;
    if (updates == 0) do_break(vram);
    return 0x55EE / updates;
}
}

extern "C" void audio_retire_buffer_and_mix(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < busy_count; ++i)
        MEM_B(0, address(buffer_used + uint32_t(MEM_W(i * 4, address(busy_list))))) = 1;

    int freed = 0;
    for (int i = 0; i < buffer_count; ++i) {
        const gpr idle = address(idle_frames + i * 4);
        if (MEM_BU(i, address(buffer_used)) != 0) {
            MEM_W(0, idle) = 0;
            continue;
        }
        MEM_W(0, idle) = MEM_W(0, idle) + 1;
        if (uint32_t(MEM_W(0, idle)) < 3) continue;
        MEM_W(i * 4, address(buffer_owner)) = 0;
        MEM_W(freed++ * 4, address(free_buffers)) = i;
    }
    for (int i = freed; i < buffer_count; ++i) MEM_W(i * 4, address(free_buffers)) = -1;
    for (int i = 0; i < buffer_count; ++i) MEM_B(i, address(buffer_used)) = 0;
    MEM_W(0, free_cursor) = 0;

    // A negative status means the DAC already has a second buffer queued.
    if (int32_t(frame.call(wdc_ai_get_status)) >= 0) frame.call(wdc_ai_set_buffer, ring, ring_bytes);

    const uint32_t left = uint32_t(frame.call(wdc_ai_get_length));
    int32_t room = int32_t((0x3F00 - left) & (ring_bytes - 1)) - int32_t(MEM_W(0, write_offset));
    if (room < 0) room += ring_bytes;
    if (room > 0x2000) room = 0x2000;
    MEM_W(0, previous_offset) = MEM_W(0, write_offset);

    int32_t samples = ((room + 0x1F) & 0xFFE0) >> 2;
    int32_t step = step_samples(rdram, 0x800431B0);
    if (step >= samples) return;
    uint32_t offset = MEM_W(0, write_offset);
    do {
        MEM_W(0, write_offset) = offset;
        frame.call(audio_update_voices_and_plan, offset, step);
        const int32_t mixed = step;
        step = step_samples(rdram, 0x80043230);
        offset = (uint32_t(MEM_W(0, write_offset)) + uint32_t(mixed) * 4) & (ring_bytes - 1);
        samples -= mixed;
    } while (step < samples);
    MEM_W(0, write_offset) = offset;
}
