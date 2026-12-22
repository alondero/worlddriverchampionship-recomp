#include "game_cheats.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void func_800005F4(uint8_t*, recomp_context*); // wait for the previous RSP task
void func_800013DC(uint8_t*, recomp_context*); // swap framebuffers
void func_800244D0(uint8_t*, recomp_context*); // follows the debug clear
void func_800245AC(uint8_t*, recomp_context*); // clear: x, y, width, height
void func_80024944(uint8_t*, recomp_context*); // blend the previous frame
void func_80024F08(uint8_t*, recomp_context*); // command start, end -> OSTask
void func_8002AC60(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void func_80042FA8(uint8_t*, recomp_context*); // retire audio builds
void func_80043274(uint8_t*, recomp_context*); // audio build: command cursor -> cursor
void func_8006F1E0(uint8_t*, recomp_context*); // osWritebackDCacheAll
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

// USA func_80024FCC(): finishes the frame's BOSS command list, waits for the
// previous task, swaps and submits. Game thread; it owns both arena cursors.
extern "C" void func_80024FCC(uint8_t* rdram, recomp_context* ctx) {
    const wdc::guest::Frame frame(rdram, ctx, 0x38);
    const auto profile = [&](int track, int red, int green, int blue, Label label) {
        frame.call(func_8002AC60, track, red, green, blue, address(label));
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
        frame.call(func_800245AC, 0, 0, MEM_W(0, display), MEM_W(4, display));
        frame.call(func_800244D0);
        MEM_W(0, frame_phase) = 3;
    }
    frame.call(func_80024944);
    profile(2, 0xFF, 0, 0, AudioStart);
    MEM_W(0, command_cursor) = frame.call(func_80043274, MEM_W(0, command_cursor));
    frame.call(func_80042FA8);
    profile(2, 0xFF, 0xFF, 0xFF, AudioEnd);
    command(0x0E000000, uint32_t(sublist) & 0xFFFFFF);
    command(0x02000000, 0);
    const gpr task = frame.call(func_80024F08, MEM_W(0, command_start), MEM_W(0, command_cursor));

    // Arena use, in 8-byte units, for the profiler's other bank.
    const int bank = (uint32_t(MEM_W(0, statistics_bank)) ^ 1) * 4;
    const uint32_t command_bytes = MEM_W(0, command_cursor) - MEM_W(0, command_start);
    MEM_W(0, ADD32(command_statistics, bank)) = int32_t(command_bytes) >> 3;
    const uint32_t arena = MEM_W(0, ADD32(packet_arenas, MEM_W(0, packet_bank) * 4));
    const uint32_t packet_free = (uint32_t(MEM_W(0, packet_cursor)) & ~7u) - arena;
    MEM_W(0, ADD32(packet_statistics, bank)) =
        uint32_t(MEM_W(0, packet_capacity)) - uint32_t(int32_t(packet_free) >> 3);

    profile(2, 0, 0, 0, WaitForRsp);
    frame.call(func_800005F4);
    if (const int32_t callback = MEM_W(0, before_swap)) frame.call(LOOKUP_FUNC(callback));
    MEM_W(0, before_swap) = 0;
    frame.call(func_800013DC);
    profile(2, 0xC8, 0, 0xC8, Misc);
    profile(3, 0xC8, 0x64, 0, Drawing);
    profile(4, 0xC8, 0, 0, DrawingRdp);
    frame.call(func_8006F1E0);
    frame.call(osSpTaskLoad_recomp, task);
    frame.call(wdc_sp_start_task, task);
    MEM_W(0, task_running) = 1;
    MEM_W(0, packet_bank) = MEM_W(0, packet_bank) ^ 1;
}
