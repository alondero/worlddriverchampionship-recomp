#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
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
constexpr int valid_count = 0x08, message_count = 0x10; // s32, of an OSMesgQueue: what it holds, and its room
}

extern "C" void framebuffer_swap(uint8_t* rdram, recomp_context* ctx) {
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    const auto wait_retrace = [&] { frame.call(wdc_render_swap_wait, globals::retraces.address, 0, 1); };
    const auto present = [&] { frame.call(wdc_render_swap_buffer, int32_t(globals::draw_frame_buffer(rdram))); };

    if (globals::graphics_task_running(rdram) == 0) {
        frame.call(sdk_osWritebackDCacheAll);
        globals::draw_frame_buffer(rdram) = globals::next_draw_frame_buffer(rdram);
        return;
    }
    frame.call(profiler_start_span, 2, 0, 0, 0, globals::profiler_wait_label.address);
    frame.call(rdp_wait);
    if (globals::before_swap_callback(rdram) != 0) {
        frame.call(LOOKUP_FUNC(globals::before_swap_callback(rdram)));
        globals::before_swap_callback(rdram) = 0;
    }
    frame.call(sdk_osWritebackDCacheAll);
    // Not for every picture at a display's rate: the pads then stay unread until the
    // sample they belong to.
    if (globals::sample_worker_running(rdram) != 0 && !wdc::race_display::drawing()) frame.call(osSendMesg_recomp, globals::sample_worker_wakes.address, wdc::timebase::wake_read_early, 0);
    frame.call(profiler_start_span, 3, 0x20, 0x20, 0x20, rom_text::wait_for_vblank.address);
    frame.call(profiler_start_span, 4, 0x20, 0x20, 0x20, rom_text::wait_for_vblank_2.address);
    frame.call(profiler_start_span, 2, 0x20, 0x20, 0x20, rom_text::wait_for_vblank_3.address);

    if (globals::shown_display(rdram) != globals::queued_display(rdram)) {
        globals::shown_display(rdram) = globals::queued_display(rdram);
        // A full queue holds a stale retrace. Drop it before the real wait.
        if (MEM_W(valid_count, globals::retraces) >= MEM_W(message_count, globals::retraces)) wait_retrace();
        wait_retrace();
        frame.call(osViSetMode_recomp, int32_t(globals::shown_display(rdram)) + layout::Display::vi_mode);
        frame.call(osViSetSpecialFeatures_recomp, 0x02); // gamma off
        frame.call(osViSetSpecialFeatures_recomp, 0x80); // dither filter off
        frame.call(osViSetSpecialFeatures_recomp, 0x20); // divot off
        present();
        wait_retrace();
        globals::screen_blanked(rdram) = 0;
    } else {
        // Faster menus skip the wait the ROM uses to hold 30 fps: post its
        // message without blocking. The waits after the swap stay the ROM's.
        if (wdc_framerate_preswap()) frame.call(osSendMesg_recomp, globals::retraces.address, 0, 0);
        wait_retrace();
        present();
        wait_retrace();
        if (int32_t(frame.call(osViGetCurrentFramebuffer_recomp)) != int32_t(globals::draw_frame_buffer(rdram))) wait_retrace();
    }
    globals::queued_display(rdram) = globals::display(rdram);
    globals::shown_frame_buffer(rdram) = globals::draw_frame_buffer(rdram);

    // The ROM stays here, silencing the audio ring, until something clears the
    // word. What sets it is not known.
    while (globals::game_halted(rdram) != 0) {
        globals::effects_volume(rdram) = 0;
        globals::music_volume(rdram) = 0;
        frame.call(sound_stop_all);
        frame.call(memory_fill, globals::output_ring.address, 0, 0x4000);
        frame.call(sdk_rmonPrintf_empty, rom_text::woohoo.address);
    }
    if (globals::black_frames(rdram) != 0) globals::black_frames(rdram) = globals::black_frames(rdram) - 1;
    else if (globals::picture_visible(rdram) == 0) frame.call(display_unblank);
    frame.call(profiler_end_frame);
    globals::draw_frame_buffer(rdram) = globals::next_draw_frame_buffer(rdram);
}
