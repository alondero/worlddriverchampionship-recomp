#include "game_career_object.h"
#include "game_framerate.h"
#include "game_menu_hooks.h"
#include "game_warp.h"
#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "guest_memory.h"
#include "race_timebase.h"

extern "C" {
void display_select_descriptor(uint8_t*, recomp_context*); // display descriptor: select
void swap_call_once(uint8_t*, recomp_context*); // swap callback: set
void retrace_wait(uint8_t*, recomp_context*); // waits for a video interrupt
void scene_apply_layout(uint8_t*, recomp_context*); // scene viewports and projection
void scene_queue_geometry(uint8_t*, recomp_context*); // scene: begin
void scene_draw_nodes(uint8_t*, recomp_context*); // scene: draw
void cars_forget_light_positions(uint8_t*, recomp_context*); // car poses for this frame
void memory_copy(uint8_t*, recomp_context*); // out, source, bytes: copy
void frame_begin_scene_list(uint8_t*, recomp_context*); // begins the command list
void frame_run_scene_list(uint8_t*, recomp_context*); // display list preamble
void frame_fill_picture(uint8_t*, recomp_context*); // red, green, blue: clear
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void frame_begin_list(uint8_t*, recomp_context*); // depth buffer setup
void frame_submit(uint8_t*, recomp_context*); // submit
void profiler_start_span(uint8_t*, recomp_context*); // colour, label: profiler marker
void profiler_draw_bar(uint8_t*, recomp_context*); // profiler overlay
void input_remove_hidden_actions(uint8_t*, recomp_context*); // records: remove hidden actions
void input_take_oldest_sample(uint8_t*, recomp_context*); // takes the oldest input sample; 0 without one
void menu_handle_buttons(uint8_t*, recomp_context*); // menu scene update
void menu_move_scene(uint8_t*, recomp_context*); // preview car update
void menu_fade_title_to_demo(uint8_t*, recomp_context*); // frame: fade to the demo
void menu_fade_to_race(uint8_t*, recomp_context*); // fade out to a race
void menu_fade_title_in_from_black(uint8_t*, recomp_context*); // title fade, odd demos
void menu_fade_title_in_from_white(uint8_t*, recomp_context*); // title fade, even demos
void menu_leave_for_race(uint8_t*, recomp_context*); // leaves the menu
void screen_update(uint8_t*, recomp_context*); // menu: update
void screen_transition_frame(uint8_t*, recomp_context*); // menu: frames into its exit
void screen_page(uint8_t*, recomp_context*); // menu: current page
void screen_draw_page(uint8_t*, recomp_context*); // menu: draw
void career_load_built_in_replay(uint8_t*, recomp_context*); // career, kind: demo race setup
}

// menu_run_frame(): one frame of the title and menus, called by the
// dispatcher through frame_callback on the game thread. The attract sequence lives
// here: 0x259 idle title frames, a fade, then one of four demos in turn.
namespace {
using wdc::guest::address;

constexpr gpr swap_callback = address(entry::menu_work_between_frames);
constexpr int32_t exit_page = 0x2D, title = 0x2C;
constexpr int fade_frames = 7, demo_fade_frames = 11, title_fade_frames = 21, title_idle_frames = 601;

// Linear fade over seven frames, in 1/8 steps of the level.
int32_t faded(int32_t level, int32_t left) { return int32_t(uint32_t(level) * fade_frames * uint32_t(left)) >> 3; }
int32_t frames_left(int32_t frame) { return frame < fade_frames ? fade_frames - frame : 0; }

// Runs the menu once for each waiting input sample, or a fixed two times.
// Returns how many times.
int32_t update(uint8_t* rdram, const wdc::guest::Frame& frame) {
    const auto sample_waiting = [&] { return frame.call(input_take_oldest_sample) != 0; };
    if (globals::menu_fixed_updates(rdram) == 0 && !sample_waiting()) return 0;
    int fixed_left = 2;
    for (int32_t updates = 1;; ++updates) {
        if (globals::menu_fixed_updates(rdram) == 0) frame.call(input_remove_hidden_actions, globals::current_snapshot);
        frame.call(profiler_start_span, 2, 0xFF, 0, 0x88, rom_text::derek_update);
        frame.call(scene_apply_layout);
        frame.call(menu_move_scene);
        wdc::menu_modern::hooks::call(wdc::menu_modern::hooks::before_buttons, rdram, frame);
        frame.call(menu_handle_buttons);
        frame.call(profiler_start_span, 2, 0, 0x88, 0xFF, rom_text::derek_update_2);
        bool due = true;
        if (globals::menu_slow_updates(rdram) != 0) {
            const int32_t counter = (globals::menu_update_counter(rdram) + 1) & 0xF;
            globals::menu_update_counter(rdram) = counter;
            due = counter == 0;
        }
        if (due) {
            frame.call(screen_update, globals::menu_screen);
            wdc::menu_modern::hooks::call(wdc::menu_modern::hooks::updated, rdram, frame);
        }
        if (globals::menu_fixed_updates(rdram) != 0) {
            if (--fixed_left == 0) return updates;
        } else if (!sample_waiting()) {
            return updates;
        }
    }
}

void fade_volume(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (int32_t(frame.call(screen_page, globals::menu_screen)) == exit_page) {
        const auto exit_frame = [&] { return int32_t(frame.call(screen_transition_frame, globals::menu_screen)); };
        const int32_t left = exit_frame() < fade_frames ? fade_frames - exit_frame() : 0;
        globals::effects_volume(rdram) = faded(MEM_W(layout::Options::effects_volume, globals::options), left);
        globals::music_volume(rdram) = faded(MEM_W(layout::Options::music_volume, globals::options), left);
    }
    if (globals::menu_demo_starting(rdram) != 0) {
        const int32_t idle = globals::menu_idle_frames(rdram), volume = faded(idle, frames_left(idle));
        globals::effects_volume(rdram) = volume;
        globals::music_volume(rdram) = volume;
    }
}

// The fade into a demo, then its race setup. Even demos replay the last race.
void start_demo(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (const int32_t idle = globals::menu_idle_frames(rdram); idle < demo_fade_frames) frame.call(menu_fade_title_to_demo, idle);
    if (!wdc::framerate::counts_picture()) return;
    globals::menu_idle_frames(rdram) = globals::menu_idle_frames(rdram) + 1;
    if (int32_t(globals::menu_idle_frames(rdram)) < demo_fade_frames) return;
    const int32_t kind = globals::menu_demo(rdram);
    if (kind == 0 || kind == 2) {
        frame.call(memory_copy, globals::next_race, globals::introduction_race_setup, wdc::career::RaceSetup::bytes);
    } else if (kind == 1 || kind == 3) {
        frame.call(career_load_built_in_replay, globals::career, kind == 1 ? 1 : 2);
        globals::next_race_kind(rdram) = kind == 1 ? 0x12 : 0x13;
    }
    globals::menu_active(rdram) = 0;
    globals::menu_demo_starting(rdram) = 0;
    globals::menu_idle_frames(rdram) = 0;
}

void wait_on_title(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (int32_t(globals::menu_page(rdram)) == title) {
        if (int32_t(globals::menu_idle_frames(rdram)) < title_fade_frames) {
            const int32_t kind = globals::menu_demo(rdram);
            if (kind == 0 || kind == 2) frame.call(menu_fade_title_in_from_white);
            else if (kind == 1 || kind == 3) frame.call(menu_fade_title_in_from_black);
        }
        if (wdc::framerate::counts_picture()) globals::menu_idle_frames(rdram) = globals::menu_idle_frames(rdram) + 1;
        if (int32_t(globals::menu_idle_frames(rdram)) >= title_idle_frames) {
            globals::menu_demo_starting(rdram) = 1;
            globals::menu_demo(rdram) = int32_t(uint32_t(globals::menu_demo(rdram)) + 1) % 4;
            globals::menu_idle_frames(rdram) = 0;
        }
    }
    if (int32_t(frame.call(screen_page, globals::menu_screen)) == exit_page && int32_t(frame.call(screen_transition_frame, globals::menu_screen)) >= 10)
        frame.call(menu_fade_to_race);
}
}

extern "C" void menu_run_frame(uint8_t* rdram, recomp_context* ctx) {
    const wdc::guest::Frame frame(rdram, ctx, 0x28);
    while (globals::samples_waiting(rdram) == 0) frame.call(retrace_wait);
    wdc::framerate::begin_menu_picture(update(rdram, frame));
    frame.call(display_select_descriptor, int32_t(globals::requested_display(rdram)));
    frame.call(swap_call_once, swap_callback);
    frame.call(cars_forget_light_positions);
    wdc::warp::leave_menu(rdram);
    if (globals::menu_active(rdram) == 0) {
        wdc::menu_modern::hooks::call(wdc::menu_modern::hooks::left, rdram, frame);
        frame.call(menu_leave_for_race);
        return;
    }

    fade_volume(rdram, frame);
    frame.call(frame_begin_scene_list);
    frame.call(scene_queue_geometry, globals::scenes);
    frame.call(frame_run_scene_list);
    frame.call(frame_begin_list);
    const gpr size = globals::display(rdram);
    frame.call(frame_set_scissor, 0, 0, int32_t(MEM_W(layout::Display::width, size)), int32_t(MEM_W(layout::Display::height, size)));
    frame.call(frame_fill_picture, 0, 0, 0);
    frame.call(scene_draw_nodes, globals::scenes);
    frame.call(frame_set_scissor, 0, 0, 0x140, 0x1E0);
    frame.call(screen_draw_page, globals::menu_screen);
    if (globals::menu_demo_starting(rdram) != 0) start_demo(rdram, frame);
    else wait_on_title(rdram, frame);
    if (globals::profiler_shown(rdram) != 0) {
        frame.call(frame_set_scissor, 0, 0, 0x140, 0x1E0);
        frame.call(profiler_draw_bar);
    }
    frame.call(frame_submit);
}
