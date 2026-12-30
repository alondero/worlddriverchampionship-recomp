#include "game_framerate.h"
#include "game_warp.h"
#include "guest_call.h"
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
// dispatcher through 8007D848 on the game thread. The attract sequence lives
// here: 0x259 idle title frames, a fade, then one of four demos in turn.
namespace {
using wdc::guest::address;

constexpr gpr samples_waiting = address(wdc::timebase::samples_waiting);
constexpr gpr fixed_updates = address(0x80092EB8);   // nonzero: two updates a frame, no pad sample
constexpr gpr pads = address(wdc::timebase::current_snapshot);
constexpr gpr slow_updates = address(0x80092E14);    // u8: one menu update in 16
constexpr gpr update_counter = address(0x80094F94);
constexpr gpr menu = address(0x80092EE8), title_page = address(0x80099828);
constexpr gpr menu_active = address(0x80092EBC), demo_starting = address(0x80092EC0); // u8
constexpr gpr demo = address(0x80092EC4), idle_frames = address(0x80092ECC);
constexpr gpr race_config = address(0x80092360), saved_config = address(0x80092E18);
constexpr gpr race_kind = address(0x800923E4), career = address(0x80097D00);
constexpr gpr effects_volume = address(0x8009297C), music_volume = address(0x800927A4);
constexpr gpr volume_settings = address(0x80099970); // s32 sound, s32 music
constexpr gpr display = address(0x8007D75C), next_display = address(0x8007D758);
constexpr gpr profiler = address(0x8007D790);
constexpr gpr menu_scene = address(0x800ABE40), swap_callback = address(0x8004E6E8);
constexpr gpr update_label = address(0x8009DDAC), draw_label = address(0x8009DDBC);
constexpr int32_t exit_page = 0x2D, title = 0x2C;
constexpr int fade_frames = 7, demo_fade_frames = 11, title_fade_frames = 21, title_idle_frames = 601;

// Linear fade over seven frames, in 1/8 steps of the level.
int32_t faded(int32_t level, int32_t left) { return int32_t(uint32_t(level) * fade_frames * uint32_t(left)) >> 3; }
int32_t frames_left(int32_t frame) { return frame < fade_frames ? fade_frames - frame : 0; }

// Runs the menu once for each waiting input sample, or a fixed two times.
// Returns how many times.
int32_t update(uint8_t* rdram, const wdc::guest::Frame& frame) {
    const auto sample_waiting = [&] { return frame.call(input_take_oldest_sample) != 0; };
    if (MEM_W(0, fixed_updates) == 0 && !sample_waiting()) return 0;
    int fixed_left = 2;
    for (int32_t updates = 1;; ++updates) {
        if (MEM_W(0, fixed_updates) == 0) frame.call(input_remove_hidden_actions, pads);
        frame.call(profiler_start_span, 2, 0xFF, 0, 0x88, update_label);
        frame.call(scene_apply_layout);
        frame.call(menu_move_scene);
        frame.call(menu_handle_buttons);
        frame.call(profiler_start_span, 2, 0, 0x88, 0xFF, draw_label);
        bool due = true;
        if (MEM_BU(0, slow_updates) != 0) {
            const int32_t counter = (MEM_W(0, update_counter) + 1) & 0xF;
            MEM_W(0, update_counter) = counter;
            due = counter == 0;
        }
        if (due) frame.call(screen_update, menu);
        if (MEM_W(0, fixed_updates) != 0) {
            if (--fixed_left == 0) return updates;
        } else if (!sample_waiting()) {
            return updates;
        }
    }
}

void fade_volume(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (int32_t(frame.call(screen_page, menu)) == exit_page) {
        const auto exit_frame = [&] { return int32_t(frame.call(screen_transition_frame, menu)); };
        const int32_t left = exit_frame() < fade_frames ? fade_frames - exit_frame() : 0;
        MEM_W(0, effects_volume) = faded(MEM_W(4, volume_settings), left);
        MEM_W(0, music_volume) = faded(MEM_W(0, volume_settings), left);
    }
    if (MEM_BU(0, demo_starting) != 0) {
        const int32_t idle = MEM_W(0, idle_frames), volume = faded(idle, frames_left(idle));
        MEM_W(0, effects_volume) = volume;
        MEM_W(0, music_volume) = volume;
    }
}

// The fade into a demo, then its race setup. Even demos replay the last race.
void start_demo(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (const int32_t idle = MEM_W(0, idle_frames); idle < demo_fade_frames) frame.call(menu_fade_title_to_demo, idle);
    if (!wdc::framerate::counts_picture()) return;
    MEM_W(0, idle_frames) = MEM_W(0, idle_frames) + 1;
    if (int32_t(MEM_W(0, idle_frames)) < demo_fade_frames) return;
    const int32_t kind = MEM_W(0, demo);
    if (kind == 0 || kind == 2) {
        frame.call(memory_copy, race_config, saved_config, 0xA0);
    } else if (kind == 1 || kind == 3) {
        frame.call(career_load_built_in_replay, career, kind == 1 ? 1 : 2);
        MEM_W(0, race_kind) = kind == 1 ? 0x12 : 0x13;
    }
    MEM_B(0, menu_active) = 0;
    MEM_B(0, demo_starting) = 0;
    MEM_W(0, idle_frames) = 0;
}

void wait_on_title(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (int32_t(MEM_W(0, title_page)) == title) {
        if (int32_t(MEM_W(0, idle_frames)) < title_fade_frames) {
            const int32_t kind = MEM_W(0, demo);
            if (kind == 0 || kind == 2) frame.call(menu_fade_title_in_from_white);
            else if (kind == 1 || kind == 3) frame.call(menu_fade_title_in_from_black);
        }
        if (wdc::framerate::counts_picture()) MEM_W(0, idle_frames) = MEM_W(0, idle_frames) + 1;
        if (int32_t(MEM_W(0, idle_frames)) >= title_idle_frames) {
            MEM_B(0, demo_starting) = 1;
            MEM_W(0, demo) = int32_t(uint32_t(MEM_W(0, demo)) + 1) % 4;
            MEM_W(0, idle_frames) = 0;
        }
    }
    if (int32_t(frame.call(screen_page, menu)) == exit_page && int32_t(frame.call(screen_transition_frame, menu)) >= 10)
        frame.call(menu_fade_to_race);
}
}

extern "C" void menu_run_frame(uint8_t* rdram, recomp_context* ctx) {
    const wdc::guest::Frame frame(rdram, ctx, 0x28);
    while (MEM_W(0, samples_waiting) == 0) frame.call(retrace_wait);
    wdc::framerate::begin_menu_picture(update(rdram, frame));
    frame.call(display_select_descriptor, int32_t(MEM_W(0, next_display)));
    frame.call(swap_call_once, swap_callback);
    frame.call(cars_forget_light_positions);
    wdc::warp::leave_menu(rdram);
    if (MEM_BU(0, menu_active) == 0) {
        frame.call(menu_leave_for_race);
        return;
    }

    fade_volume(rdram, frame);
    frame.call(frame_begin_scene_list);
    frame.call(scene_queue_geometry, menu_scene);
    frame.call(frame_run_scene_list);
    frame.call(frame_begin_list);
    const gpr size = MEM_W(0, display);
    frame.call(frame_set_scissor, 0, 0, int32_t(MEM_W(0, size)), int32_t(MEM_W(4, size)));
    frame.call(frame_fill_picture, 0, 0, 0);
    frame.call(scene_draw_nodes, menu_scene);
    frame.call(frame_set_scissor, 0, 0, 0x140, 0x1E0);
    frame.call(screen_draw_page, menu);
    if (MEM_BU(0, demo_starting) != 0) start_demo(rdram, frame);
    else wait_on_title(rdram, frame);
    if (MEM_W(0, profiler) != 0) {
        frame.call(frame_set_scissor, 0, 0, 0x140, 0x1E0);
        frame.call(profiler_draw_bar);
    }
    frame.call(frame_submit);
}
