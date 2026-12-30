#include "guest_call.h"
#include "guest_memory.h"
#include "race_display.h"
#include "race_timebase.h"

extern "C" {
void rdp_wait(uint8_t*, recomp_context*); // wait for the display processor
void display_unblank(uint8_t*, recomp_context*); // osViBlack(0)
void memory_fill(uint8_t*, recomp_context*); // address, byte value, bytes: fill
void sound_stop_all(uint8_t*, recomp_context*); // stop the sound voices
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void profiler_end_frame(uint8_t*, recomp_context*); // profiler: end of frame
void sdk_osWritebackDCacheAll(uint8_t*, recomp_context*); // osWritebackDCacheAll
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
void osSendMesg_recomp(uint8_t*, recomp_context*);
void osViGetCurrentFramebuffer_recomp(uint8_t*, recomp_context*);
void osViSetMode_recomp(uint8_t*, recomp_context*);
void osViSetSpecialFeatures_recomp(uint8_t*, recomp_context*);
void wdc_render_swap_buffer(uint8_t*, recomp_context*); // src/race_display.cpp
void wdc_render_swap_wait(uint8_t*, recomp_context*);
uint32_t wdc_framerate_preswap(); // src/game_framerate.cpp
}

// framebuffer_swap(), game thread: waits for the finished picture, presents
// it on a retrace and advances the framebuffer and display-mode globals (u32,
// fixed USA addresses). VI waits and the swap go through src/race_display.cpp,
// which times the pictures of a race at the display's rate.
namespace {
using wdc::guest::address;

constexpr gpr draw_buffer = address(0x8007D750), next_draw_buffer = address(0x8007D754);
constexpr gpr shown_buffer = address(0x8007D74C);
constexpr gpr drawn_mode = address(0x8007D75C); // display descriptor of the drawn picture
constexpr gpr queued_mode = address(0x8007D760), shown_mode = address(0x8007D764);
constexpr gpr picture_visible = address(0x8007D768);
constexpr gpr halted = address(0x8007D76C); // set by the reset button's thread
constexpr gpr unblank_delay = address(0x8007D770);
constexpr gpr before_swap = address(0x8007D844);  // one-shot callback
constexpr gpr mode_changing = address(0x8007D84C);
constexpr gpr frame_ready = address(0x8007EDB8);
constexpr gpr worker_running = address(wdc::timebase::worker_running);

constexpr uint32_t retrace_queue = wdc::timebase::retraces, worker_queue = wdc::timebase::worker_wakes;
}

extern "C" void framebuffer_swap(uint8_t* rdram, recomp_context* ctx) {
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    const auto wait_retrace = [&] { frame.call(wdc_render_swap_wait, retrace_queue, 0, 1); };
    const auto present = [&] { frame.call(wdc_render_swap_buffer, int32_t(MEM_W(0, draw_buffer))); };

    if (MEM_W(0, frame_ready) == 0) {
        frame.call(sdk_osWritebackDCacheAll);
        MEM_W(0, draw_buffer) = MEM_W(0, next_draw_buffer);
        return;
    }
    frame.call(profiler_start_span, 2, 0, 0, 0, 0x8007EE88);
    frame.call(rdp_wait);
    if (MEM_W(0, before_swap) != 0) {
        frame.call(LOOKUP_FUNC(MEM_W(0, before_swap)));
        MEM_W(0, before_swap) = 0;
    }
    frame.call(sdk_osWritebackDCacheAll);
    // Not for every picture at a display's rate: the pads then stay unread until the
    // sample they belong to.
    if (MEM_W(0, worker_running) != 0 && !wdc::race_display::drawing()) frame.call(osSendMesg_recomp, worker_queue, wdc::timebase::wake_read_early, 0);
    frame.call(profiler_start_span, 3, 0x20, 0x20, 0x20, 0x8009A000);
    frame.call(profiler_start_span, 4, 0x20, 0x20, 0x20, 0x8009A010);
    frame.call(profiler_start_span, 2, 0x20, 0x20, 0x20, 0x8009A020);

    if (MEM_W(0, shown_mode) != MEM_W(0, queued_mode)) {
        MEM_W(0, shown_mode) = MEM_W(0, queued_mode);
        // A full queue holds a stale retrace. Drop it before the real wait.
        if (MEM_W(0x8, address(retrace_queue)) >= MEM_W(0x10, address(retrace_queue))) wait_retrace();
        wait_retrace();
        frame.call(osViSetMode_recomp, int32_t(MEM_W(0, shown_mode)) + 0x24);
        frame.call(osViSetSpecialFeatures_recomp, 0x02); // gamma off
        frame.call(osViSetSpecialFeatures_recomp, 0x80); // dither filter off
        frame.call(osViSetSpecialFeatures_recomp, 0x20); // divot off
        present();
        wait_retrace();
        MEM_W(0, mode_changing) = 0;
    } else {
        // Faster menus skip the wait the ROM uses to hold 30 fps: post its
        // message without blocking. The waits after the swap stay the ROM's.
        if (wdc_framerate_preswap()) frame.call(osSendMesg_recomp, retrace_queue, 0, 0);
        wait_retrace();
        present();
        wait_retrace();
        if (int32_t(frame.call(osViGetCurrentFramebuffer_recomp)) != int32_t(MEM_W(0, draw_buffer))) wait_retrace();
    }
    MEM_W(0, queued_mode) = MEM_W(0, drawn_mode);
    MEM_W(0, shown_buffer) = MEM_W(0, draw_buffer);

    // The ROM stays here, silencing the audio ring, until something clears the
    // word. What sets it is not known.
    while (MEM_W(0, halted) != 0) {
        MEM_W(0, address(0x8009297C)) = 0;
        MEM_W(0, address(0x800927A4)) = 0;
        frame.call(sound_stop_all);
        frame.call(memory_fill, 0x803F0400, 0, 0x4000);
        frame.call(sdk_rmonPrintf_empty, 0x8009A030);
    }
    if (MEM_W(0, unblank_delay) != 0) MEM_W(0, unblank_delay) = MEM_W(0, unblank_delay) - 1;
    else if (MEM_W(0, picture_visible) == 0) frame.call(display_unblank);
    frame.call(profiler_end_frame);
    MEM_W(0, draw_buffer) = MEM_W(0, next_draw_buffer);
}
