#include "game_cheats.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void graphics_wait_task(uint8_t*, recomp_context*); // wait for the previous RSP task
void framebuffer_swap(uint8_t*, recomp_context*); // swap framebuffers
void frame_show_coverage(uint8_t*, recomp_context*); // follows the debug clear
void frame_set_scissor(uint8_t*, recomp_context*); // clear: x, y, width, height
void frame_motion_blur(uint8_t*, recomp_context*); // blend the previous frame
void frame_describe_task(uint8_t*, recomp_context*); // command start, end -> OSTask
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void audio_retire_buffer_and_mix(uint8_t*, recomp_context*); // retire audio builds
void audio_build_commands(uint8_t*, recomp_context*); // audio build: command cursor -> cursor
void sdk_osWritebackDCacheAll(uint8_t*, recomp_context*); // osWritebackDCacheAll
void osSpTaskLoad_recomp(uint8_t*, recomp_context*);
void wdc_sp_start_task(uint8_t*, recomp_context*);
}

namespace {
using wdc::guest::address;
constexpr gpr active_display = address(0x8007D75C);
constexpr gpr clear_scene = address(0x8007D824);     // u32 debug flag
constexpr gpr before_swap = address(0x8007D840);     // one-shot callback
constexpr gpr command_cursor = address(0x8007ED84), command_start = address(0x8007ED88);
constexpr gpr packet_capacity = address(0x8007ED90), packet_bank = address(0x8007ED94);
constexpr gpr sublist = address(0x8007EDA8);
constexpr gpr task_running = address(0x8007EDB8), frame_phase = address(0x8007EDBC);
constexpr gpr statistics_bank = address(0x8007FD30);
constexpr gpr packet_cursor = address(0x8007FE74);
constexpr gpr packet_arenas = address(0x800B3830);
constexpr gpr command_statistics = address(0x800B4BB0), packet_statistics = address(0x800B4BC0);

enum Label : uint32_t {
    AudioStart = 0x8009AB20, AudioEnd = 0x8009AB24, WaitForRsp = 0x8009AB28,
    Misc = 0x8009AB4C, Drawing = 0x8009AB54, DrawingRdp = 0x8009AB5C,
};
}

// frame_submit(): finishes the frame's BOSS command list, waits for the
// previous task, swaps and submits. Game thread; it owns both arena cursors.
extern "C" void frame_submit(uint8_t* rdram, recomp_context* ctx) {
    const wdc::guest::Frame frame(rdram, ctx, 0x38);
    const auto profile = [&](int track, int red, int green, int blue, Label label) {
        frame.call(profiler_start_span, track, red, green, blue, address(label));
    };
    const auto command = [&](uint32_t word0, uint32_t word1) {
        const gpr cursor = MEM_W(0, command_cursor);
        wdc_require_guest_range(cursor, 8, 4);
        MEM_W(0, command_cursor) = int32_t(ADD32(cursor, 8));
        MEM_W(0, cursor) = word0;
        MEM_W(4, cursor) = word1;
    };

    if (wdc::cheats::clear_scene(MEM_W(0, clear_scene) != 0)) {
        const gpr display = MEM_W(0, active_display);
        wdc_require_guest_range(display, 8, 4);
        frame.call(frame_set_scissor, 0, 0, MEM_W(0, display), MEM_W(4, display));
        frame.call(frame_show_coverage);
        MEM_W(0, frame_phase) = 3;
    }
    frame.call(frame_motion_blur);
    profile(2, 0xFF, 0, 0, AudioStart);
    MEM_W(0, command_cursor) = frame.call(audio_build_commands, MEM_W(0, command_cursor));
    frame.call(audio_retire_buffer_and_mix);
    profile(2, 0xFF, 0xFF, 0xFF, AudioEnd);
    command(0x0E000000, uint32_t(sublist) & 0xFFFFFF);
    command(0x02000000, 0);
    const gpr task = frame.call(frame_describe_task, MEM_W(0, command_start), MEM_W(0, command_cursor));

    // Arena use, in 8-byte units, for the profiler's other bank.
    const int bank = (uint32_t(MEM_W(0, statistics_bank)) ^ 1) * 4;
    const uint32_t command_bytes = MEM_W(0, command_cursor) - MEM_W(0, command_start);
    MEM_W(0, ADD32(command_statistics, bank)) = int32_t(command_bytes) >> 3;
    const uint32_t arena = MEM_W(0, ADD32(packet_arenas, MEM_W(0, packet_bank) * 4));
    const uint32_t packet_free = (uint32_t(MEM_W(0, packet_cursor)) & ~7u) - arena;
    MEM_W(0, ADD32(packet_statistics, bank)) =
        uint32_t(MEM_W(0, packet_capacity)) - uint32_t(int32_t(packet_free) >> 3);

    profile(2, 0, 0, 0, WaitForRsp);
    frame.call(graphics_wait_task);
    if (const int32_t callback = MEM_W(0, before_swap)) frame.call(LOOKUP_FUNC(callback));
    MEM_W(0, before_swap) = 0;
    frame.call(framebuffer_swap);
    profile(2, 0xC8, 0, 0xC8, Misc);
    profile(3, 0xC8, 0x64, 0, Drawing);
    profile(4, 0xC8, 0, 0, DrawingRdp);
    frame.call(sdk_osWritebackDCacheAll);
    frame.call(osSpTaskLoad_recomp, task);
    frame.call(wdc_sp_start_task, task);
    MEM_W(0, task_running) = 1;
    MEM_W(0, packet_bank) = MEM_W(0, packet_bank) ^ 1;
}
