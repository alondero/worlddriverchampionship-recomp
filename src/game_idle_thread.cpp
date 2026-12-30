#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"

extern "C" {
void display_describe_modes(uint8_t*, recomp_context*); // display modes: describe, select mode 0
void memory_clear(uint8_t*, recomp_context*); // address, bytes: clear
void cache_patch_polygon_functions(uint8_t*, recomp_context*); // patches cache hints into three drawing routines
void fault_start_thread(uint8_t*, recomp_context*); // starts the crash handler's thread
void heap_setup(uint8_t*, recomp_context*); // lays out the memory above the heap
void osCreatePiManager_recomp(uint8_t*, recomp_context*);
void osCreateThread_recomp(uint8_t*, recomp_context*);
void osCreateViManager_recomp(uint8_t*, recomp_context*);
void osSetThreadPri_recomp(uint8_t*, recomp_context*);
void osStartThread_recomp(uint8_t*, recomp_context*);
void osViBlack_recomp(uint8_t*, recomp_context*);
void osViSetMode_recomp(uint8_t*, recomp_context*);
}

// boot_then_idle_thread(), thread 1: prepares memory, the picture (black until the
// first swap) and the cartridge, starts the game thread and becomes the idle
// thread. The ROM idles in an empty loop; the port's scheduler needs a call.
extern "C" void boot_then_idle_thread(uint8_t* rdram, recomp_context* ctx) {
    using wdc::guest::address;
    using layout::Display;
    constexpr uint32_t game_entry = entry::game_thread_entry, game_stack_bytes = 0x2000;
    constexpr int buffer_count = 2, bytes_per_pixel = 2;
    constexpr int vi_priority = 254, pi_priority = 150, game_priority = 10, idle_priority = 0;

    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    frame.call(heap_setup);
    frame.call(display_describe_modes);
    const gpr mode = globals::display(rdram);
    frame.call(memory_clear, int32_t(globals::frame_buffers(rdram)),
               int32_t(uint32_t(MEM_W(Display::width, mode)) * uint32_t(MEM_W(Display::height, mode)) * bytes_per_pixel * buffer_count));
    frame.call(osCreateViManager_recomp, vi_priority);
    frame.call(osViSetMode_recomp, int32_t(globals::display(rdram)) + Display::vi_mode);
    frame.call(osViBlack_recomp, 1);
    globals::screen_blanked(rdram) = 1;
    frame.call(osCreatePiManager_recomp, pi_priority, globals::cartridge_queue, globals::cartridge_queue_messages, 64);
    frame.call(cache_patch_polygon_functions);
    frame.call(fault_start_thread);
    frame.call(osCreateThread_recomp, globals::game_thread, 3, address(game_entry), 0, address(globals::game_stack.address + game_stack_bytes), game_priority);
    frame.call(osStartThread_recomp, globals::game_thread);
    frame.call(osSetThreadPri_recomp, 0, idle_priority);
    for (;;) pause_self(rdram);
}
