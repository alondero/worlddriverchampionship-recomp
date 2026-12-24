#include "guest_call.h"

extern "C" {
void func_800006E0(uint8_t*, recomp_context*); // display modes: describe, select mode 0
void func_80019E20(uint8_t*, recomp_context*); // address, bytes: clear
void func_800380A4(uint8_t*, recomp_context*); // patches cache hints into three drawing routines
void func_8003C8E0(uint8_t*, recomp_context*); // starts the crash handler's thread
void func_8003CA10(uint8_t*, recomp_context*); // lays out the memory above the heap
void osCreatePiManager_recomp(uint8_t*, recomp_context*);
void osCreateThread_recomp(uint8_t*, recomp_context*);
void osCreateViManager_recomp(uint8_t*, recomp_context*);
void osSetThreadPri_recomp(uint8_t*, recomp_context*);
void osStartThread_recomp(uint8_t*, recomp_context*);
void osViBlack_recomp(uint8_t*, recomp_context*);
void osViSetMode_recomp(uint8_t*, recomp_context*);
}

// USA func_800027CC(), thread 1: prepares memory, the picture (black until the
// first swap) and the cartridge, starts the game thread and becomes the idle
// thread. The ROM idles in an empty loop; the port's scheduler needs a call.
extern "C" void func_800027CC(uint8_t* rdram, recomp_context* ctx) {
    using wdc::guest::address;
    constexpr gpr frame_buffers = address(0x8007D748), display = address(0x8007D75C); // descriptor: s32 width, height
    constexpr gpr screen_blanked = address(0x8007D84C);
    constexpr gpr cartridge_queue = address(0x800A8FB0), cartridge_messages = address(0x800A8FC8);
    constexpr gpr game_thread = address(0x800A3D90);
    constexpr uint32_t game_entry = 0x8000277C, game_stack = 0x800A3F40, game_stack_bytes = 0x2000;
    constexpr int vi_mode = 0x24, buffer_count = 2, bytes_per_pixel = 2;
    constexpr int vi_priority = 254, pi_priority = 150, game_priority = 10, idle_priority = 0;

    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    frame.call(func_8003CA10);
    frame.call(func_800006E0);
    const gpr mode = MEM_W(0, display);
    frame.call(func_80019E20, int32_t(MEM_W(0, frame_buffers)),
               int32_t(uint32_t(MEM_W(0, mode)) * uint32_t(MEM_W(4, mode)) * bytes_per_pixel * buffer_count));
    frame.call(osCreateViManager_recomp, vi_priority);
    frame.call(osViSetMode_recomp, int32_t(MEM_W(0, display)) + vi_mode);
    frame.call(osViBlack_recomp, 1);
    MEM_W(0, screen_blanked) = 1;
    frame.call(osCreatePiManager_recomp, pi_priority, cartridge_queue, cartridge_messages, 64);
    frame.call(func_800380A4);
    frame.call(func_8003C8E0);
    frame.call(osCreateThread_recomp, game_thread, 3, address(game_entry), 0, address(game_stack + game_stack_bytes), game_priority);
    frame.call(osStartThread_recomp, game_thread);
    frame.call(osSetThreadPri_recomp, 0, idle_priority);
    for (;;) pause_self(rdram);
}
