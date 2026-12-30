#include "game_cheats.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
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
using layout::Command, layout::Display;
using wdc::guest::address;

enum Label : uint32_t {
    AudioStart = rom_text::rob_2.address, AudioEnd = rom_text::rob_3.address, WaitForRsp = rom_text::wait_for_rsp_to_finish_calculating.address,
    Misc = rom_text::misc.address, Drawing = rom_text::drawing.address, DrawingRdp = rom_text::drawing_2.address,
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
        const gpr cursor = globals::frame_commands(rdram);
        wdc_require_guest_range(cursor, Command::bytes, 4);
        globals::frame_commands(rdram) = int32_t(ADD32(cursor, Command::bytes));
        MEM_W(Command::first, cursor) = word0;
        MEM_W(Command::second, cursor) = word1;
    };

    if (wdc::cheats::clear_scene(globals::clear_scene(rdram) != 0)) {
        const gpr display = globals::display(rdram);
        wdc_require_guest_range(display, 8, 4);
        frame.call(frame_set_scissor, 0, 0, MEM_W(Display::width, display), MEM_W(Display::height, display));
        frame.call(frame_show_coverage);
        globals::clear_frames(rdram) = 3;
    }
    frame.call(frame_motion_blur);
    profile(2, 0xFF, 0, 0, AudioStart);
    globals::frame_commands(rdram) = frame.call(audio_build_commands, globals::frame_commands(rdram));
    frame.call(audio_retire_buffer_and_mix);
    profile(2, 0xFF, 0xFF, 0xFF, AudioEnd);
    command(0x0E000000, uint32_t(globals::rsp_empty_sublist) & 0xFFFFFF);
    command(0x02000000, 0);
    const gpr task = frame.call(frame_describe_task, globals::frame_commands_start(rdram), globals::frame_commands(rdram));

    // Arena use, in 8-byte units, for the profiler's other bank.
    const int bank = (uint32_t(globals::profiler_bank(rdram)) ^ 1) * 4;
    const uint32_t command_bytes = globals::frame_commands(rdram) - globals::frame_commands_start(rdram);
    AT_W(ADD32(globals::command_statistics, bank)) = int32_t(command_bytes) >> 3;
    const uint32_t arena = AT_W(ADD32(globals::packet_arenas, globals::packet_bank(rdram) * 4));
    const uint32_t packet_free = (uint32_t(globals::packet_cursor(rdram)) & ~7u) - arena;
    AT_W(ADD32(globals::packet_statistics, bank)) =
        uint32_t(globals::packet_capacity(rdram)) - uint32_t(int32_t(packet_free) >> 3);

    profile(2, 0, 0, 0, WaitForRsp);
    frame.call(graphics_wait_task);
    if (const int32_t callback = globals::before_swap_rdp_callback(rdram)) frame.call(LOOKUP_FUNC(callback));
    globals::before_swap_rdp_callback(rdram) = 0;
    frame.call(framebuffer_swap);
    profile(2, 0xC8, 0, 0xC8, Misc);
    profile(3, 0xC8, 0x64, 0, Drawing);
    profile(4, 0xC8, 0, 0, DrawingRdp);
    frame.call(sdk_osWritebackDCacheAll);
    frame.call(osSpTaskLoad_recomp, task);
    frame.call(wdc_sp_start_task, task);
    globals::graphics_task_running(rdram) = 1;
    globals::packet_bank(rdram) = globals::packet_bank(rdram) ^ 1;
}
