#include "blank_screen.h"
#include "game_car.h"
#include "game_scenario.h"
#include "race_display.h"
#include "race_timebase.h"

extern "C" {
void display_select_descriptor(uint8_t*, recomp_context*); // display descriptor: select
void frame_callback_set(uint8_t*, recomp_context*); // render callback: set
void retrace_wait(uint8_t*, recomp_context*); // waits for a video interrupt
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: release them
void replay_end_recording(uint8_t*, recomp_context*); // recording: finish
void replay_end_playback(uint8_t*, recomp_context*); // playback: finish
void race_car_has_finished(uint8_t*, recomp_context*); // car: whether it finished
void race_draw_frame(uint8_t*, recomp_context*); // draws a picture and submits it
void race_simulate_sample(uint8_t*, recomp_context*); // pads: one simulation sample
void replay_read_controls(uint8_t*, recomp_context*); // pads: replay controls
void race_advance_animated_textures(uint8_t*, recomp_context*); // f12 seconds: animate the track
void race_move_course_objects(uint8_t*, recomp_context*); // f12 seconds: animate textures
void race_advance_color_cycles(uint8_t*, recomp_context*); // f12 seconds: animate effects
void replay_record_play_or_hold_sample(uint8_t*, recomp_context*); // pads: whether the race is held
void race_is_over(uint8_t*, recomp_context*); // whether the race is over
void scenes_begin_frame(uint8_t*, recomp_context*); // each view: begin frame
void scene_apply_layout(uint8_t*, recomp_context*); // view layout: apply
void memory_fill(uint8_t*, recomp_context*); // out, value, bytes: fill
void course_voices_update_all(uint8_t*, recomp_context*); // positional sound update
void sound_stop_all(uint8_t*, recomp_context*); // stops every sound
void rsp_leave_idle(uint8_t*, recomp_context*); // waits for the graphics tasks
void input_remove_hidden_actions(uint8_t*, recomp_context*); // records: remove hidden actions
void input_take_oldest_sample(uint8_t*, recomp_context*); // takes the oldest input sample; 0 without one
void input_worker_end(uint8_t*, recomp_context*); // stops the input worker
void pause_menu_handle_input(uint8_t*, recomp_context*); // HUD update
void pause_apply_at_frame_start(uint8_t*, recomp_context*); // HUD: begin frame
void results_handle_buttons(uint8_t*, recomp_context*); // race information update
void results_update_at_frame_start(uint8_t*, recomp_context*); // race information: begin frame
void results_open(uint8_t*, recomp_context*); // publishes the results
void countdown_sample(uint8_t*, recomp_context*); // countdown and race clock
// Starts a fade out for a pending warp, on a copy of the context. src/game_warp.cpp.
void wdc_warp_race(uint8_t*, recomp_context*);
}

// race_run_frame(): one race frame, called by the dispatcher through
// 8007D848 on the game thread. Runs the simulation once for each waiting input
// sample, draws, files the results when the race ends and leaves when the
// screen has faded out.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

namespace timebase = wdc::timebase;
constexpr gpr pads = address(timebase::current_snapshot);
constexpr gpr samples_waiting = address(timebase::samples_waiting), steps = address(timebase::race_steps);
constexpr gpr held = address(timebase::race_held);
constexpr gpr recording = address(0x8007DF94);   // 0 none, 1 recording, 2 playing back
constexpr gpr recorder = address(0x8007DFA8), ghost = address(0x8007E028);
constexpr gpr race_mode = address(0x800923E4);
constexpr gpr fading = address(0x8007DF44), fade = address(0x8007DF48), fade_step = address(0x8007DF4C);
constexpr gpr fade_color = address(0x8007DF50);  // s32 red, green, blue
constexpr gpr next_callback = address(0x8007E0A8), brightness = address(0x8007E0AC);
constexpr gpr effects_volume = address(0x8009297C), music_volume = address(0x800927A4);
constexpr gpr volume_settings = address(0x80099970); // s32 sound, s32 music
constexpr gpr next_display = address(0x8007D758);
constexpr gpr results_page = address(0x80092CB0), results_ready = address(0x8007DF88);
constexpr gpr car_count = address(0x80080D90), laps = address(0x8007DDF4), track = address(0x800821B0);
constexpr gpr slow_speed = address(0x8009A48C), slow_speed_minimum = address(0x8009A490);
constexpr uint32_t standings = 0x8007DDB0;       // car pointers in finishing order
constexpr uint32_t results = 0x8007E0B0, result_bytes = 0x8C;
constexpr uint32_t finishing_cars = 0x8007E510;  // s32 car index per place
constexpr uint32_t output_ring = 0x803F0400;

// Car record fields.
constexpr int speed = 0x3A4, top_speed = 0x3DC, distance = 0xA28, lap_times = 0xA44, penalty = 0xABC, race_time = 0xAC0;

int32_t get(uint8_t* rdram, gpr global) { return MEM_W(0, global); }

// What a frame does once before its samples: a camera cut ends, and the HUD and
// the race's texts begin anew.
void begin_frame(const wdc::guest::Frame& frame) {
    frame.call(scenes_begin_frame);
    frame.call(pause_apply_at_frame_start);
    frame.call(results_update_at_frame_start);
}

// The response to the input sample that was just taken: one step of the
// simulation, none while the race is held. Returns the step's seconds.
float respond(uint8_t* rdram, const wdc::guest::Frame& frame) {
    float elapsed = 0.0f;
    frame.call(input_remove_hidden_actions, pads);
    if (get(rdram, fading) != 0)
        for (int pad = 0; pad < 2; ++pad) frame.call(input_take_press, ADD32(pads, pad * timebase::record_bytes), 0xC030);
    const bool paused = get(rdram, held) == 0 && frame.call(replay_record_play_or_hold_sample, pads) != 0;
    const auto running = [&] { return get(rdram, held) == 0 && !paused; };
    frame.call(scene_apply_layout);
    if (get(rdram, held) == 0 && get(rdram, recording) == 2) frame.call(replay_read_controls, pads);
    if (running()) frame.call(countdown_sample);
    frame.call(pause_menu_handle_input);
    frame.call(results_handle_buttons);
    if (running()) {
        MEM_W(0, steps) = get(rdram, steps) + 1;
        frame.call(race_simulate_sample, pads);
        elapsed = load_float(rdram, pads, timebase::snapshot_seconds);
    }
    const int32_t level = int32_t(uint32_t(get(rdram, fade)) + uint32_t(get(rdram, fade_step)));
    MEM_W(0, fade) = level >= 0x100 ? 0xFF : level < 0 ? 0 : level;
    wdc::scenario::race_step(rdram);
    return elapsed;
}

// Moves the track's own animations.
void animate(const wdc::guest::Frame& frame, float seconds) {
    if (seconds == 0.0f) return;
    frame.call(race_advance_animated_textures, seconds);
    frame.call(race_move_course_objects, seconds);
    frame.call(race_advance_color_cycles, seconds);
}

// Fades sound over the first quarter of the screen's fade.
void fade_out(uint8_t* rdram) {
    const int32_t level = get(rdram, fade), left = level < 63 ? 63 - level : 0;
    const auto faded = [&](int32_t setting) { return int32_t(uint32_t(setting) * 7 * uint32_t(left)) >> 6; };
    MEM_W(0, effects_volume) = faded(MEM_W(4, volume_settings));
    MEM_W(0, music_volume) = faded(MEM_W(0, volume_settings));
    if (0xFF - level < get(rdram, brightness)) MEM_W(0, brightness) = 0xFF - level;
}

// A result for every car: finishers' times, and an estimate for the rest from
// the distance left at the fastest of their speeds.
void file_results(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (get(rdram, recording) == 1) frame.call(replay_end_recording, recorder);
    const auto finished = [&](gpr car) { return frame.call(race_car_has_finished, car) != 0; };
    float pace = 0.0f;
    for (int i = 0; i < get(rdram, car_count); ++i) {
        const gpr car = wdc::car::object(i);
        if (!finished(car) && pace < load_float(rdram, car, speed)) pace = load_float(rdram, car, speed);
    }
    if (pace < load_float(rdram, slow_speed)) pace = load_float(rdram, slow_speed_minimum);
    const float race_length = load_float(rdram, MEM_W(0, track), 0x60) * float(get(rdram, laps));

    for (int i = 0; i < get(rdram, car_count); ++i) {
        const gpr car = wdc::car::object(i), result = address(results + uint32_t(i) * result_bytes);
        if (finished(car)) {
            MEM_W(0x78, result) = MEM_W(race_time, car);
            MEM_W(0x7C, result) = MEM_W(penalty, car);
            for (int lap = 0; lap < get(rdram, laps); ++lap) MEM_W(lap * 4, result) = MEM_W(lap_times + lap * 4, car);
            MEM_W(0x88, result) = MEM_W(top_speed, car);
            const float seconds = load_float(rdram, car, race_time);
            store_float(rdram, result, 0x84, race_length / (seconds == 0.0f ? 1.0f : seconds));
        } else if (race_length < load_float(rdram, car, distance)) {
            MEM_W(0x78, result) = MEM_W(race_time, car);
        } else {
            store_float(rdram, result, 0x78,
                (race_length - load_float(rdram, car, distance)) / pace + load_float(rdram, car, race_time));
        }
        const int32_t place = int32_t(uint32_t(MEM_W(0, address(standings + uint32_t(i) * 4))) - wdc::car::cars) /
            int32_t(wdc::car::car_bytes);
        MEM_W(0, address(finishing_cars + uint32_t(i) * 4)) = place;
        MEM_W(0x80, address(results + uint32_t(place) * result_bytes)) = i;
    }
    frame.call(results_open);
    MEM_W(0, results_ready) = 1;
}

// The screen is covered: end the recordings, silence everything, wait for the
// graphics and hand over to the next scene.
void leave(uint8_t* rdram, const wdc::guest::Frame& frame) {
    wdc::race_display::release("end of the race");
    if (get(rdram, recording) == 1) frame.call(replay_end_recording, recorder);
    else if (get(rdram, recording) == 2) frame.call(replay_end_playback, recorder);
    if (get(rdram, race_mode) == 5) frame.call(replay_end_playback, ghost);
    MEM_W(0, effects_volume) = 0;
    MEM_W(0, music_volume) = 0;
    frame.call(sound_stop_all);
    // At least three frames, so every framebuffer holds the fade's colour.
    for (int shown = 0;; ++shown) {
        wdc::scene::clear_screen(rdram, frame, MEM_W(0, fade_color), MEM_W(4, fade_color), MEM_W(8, fade_color), [] {});
        if (shown >= 2 && get(rdram, wdc::scene::display_settled) == 1) break;
    }
    frame.call(rsp_leave_idle);
    frame.call(memory_fill, address(output_ring), 0, 0x4000);
    frame.call(input_worker_end);
    frame.call(frame_callback_set, get(rdram, next_callback));
}

void draw(uint8_t* rdram, const wdc::guest::Frame& frame) {
    frame.call(display_select_descriptor, get(rdram, next_display));
    if (get(rdram, fading) != 0) fade_out(rdram);
    frame.call(race_draw_frame);
}

// After the drawing of the last sample taken.
void follow_up(uint8_t* rdram, const wdc::guest::Frame& frame) {
    frame.call(course_voices_update_all);
    if (get(rdram, results_page) == 0 && frame.call(race_is_over) != 0) file_results(rdram, frame);
    if (get(rdram, fading) != 0 && get(rdram, fade) == 0xFF) leave(rdram, frame);
}

// The same frame for a display that shows more pictures than the race has
// samples. Each picture shows the moment it is presented at, between the last
// two samples, and takes the next sample only when that moment is past the last
// one. All that belongs to a sample happens once for each, in the order above.
void draw_between_samples(uint8_t* rdram, const wdc::guest::Frame& frame) {
    // How the track's animations share the last step: its seconds, and the
    // part of them already shown. Lost with a restart, at most 1/30 second.
    static float step = 0.0f, step_shown = 0.0f;

    const auto picture = wdc::race_display::next_picture(rdram);
    float elapsed = 0.0f;
    for (unsigned i = 0; i < picture.samples; ++i) {
        begin_frame(frame);
        while (get(rdram, samples_waiting) == 0) wdc::race_display::wait(rdram);
        wdc::race_display::remember(rdram);
        frame.call(input_take_oldest_sample);
        elapsed += step - step_shown;
        step = respond(rdram, frame);
        step_shown = 0.0f;
    }
    const float now_shown = step * float(picture.shown);
    animate(frame, elapsed + (now_shown - step_shown));
    step_shown = now_shown;
    draw(rdram, frame);
    if (picture.samples != 0) follow_up(rdram, frame);
}
}

extern "C" void race_run_frame(uint8_t* rdram, recomp_context* ctx) {
    wdc_warp_race(rdram, ctx);
    const wdc::guest::Frame frame(rdram, ctx, 0x40);
    if (wdc::race_display::active(rdram)) return draw_between_samples(rdram, frame);
    begin_frame(frame);
    while (get(rdram, samples_waiting) == 0) frame.call(retrace_wait);
    float elapsed = 0.0f;
    while (frame.call(input_take_oldest_sample) != 0) elapsed += respond(rdram, frame);
    animate(frame, elapsed);
    draw(rdram, frame);
    follow_up(rdram, frame);
}
