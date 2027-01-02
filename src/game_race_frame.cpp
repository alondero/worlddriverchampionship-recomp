#include "blank_screen.h"
#include "game_car.h"
#include "game_camera_modern.h"
#include "game_career_object.h"
#include "game_photo_mode.h"
#include "game_replay_director.h"
#include "game_scenario.h"
#include "ghost_verifier.h"
#include "game_split_screen.h"
#include "perf_metrics.h"
#include "game_framerate.h"
#include "game_vfx.h"
#include "haptics_telemetry.h"
#include "race_display.h"
#include "race_rules.h"
#include "race_telemetry.h"
#include "race_timebase.h"
#include "game_netplay.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <chrono>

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
// frame_callback on the game thread. Runs the simulation once for each waiting input
// sample, draws, files the results when the race ends and leaves when the
// screen has faded out.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

namespace timebase = wdc::timebase;
using wdc::career::Result;
using layout::Car;
using layout::Options;
using layout::PadRecord;

constexpr int track_length = 0x60;                // float32, a lap in metres: road_length of the road group in src/game_track.h
constexpr int red = 0x0, green = 0x4, blue = 0x8; // of race_fade_color

int32_t get(uint8_t* rdram, gpr global) { return AT_W(global); }

// Closes the race's recording and keeps the rules it was made with.
void end_recording(uint8_t* rdram, const wdc::guest::Frame& frame) {
    frame.call(replay_end_recording, globals::race_recorder);
    wdc::race_rules::keep(rdram, globals::race_recording(rdram));
}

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
    if (wdc::netrace::race.active) return wdc::netrace::race.respond(rdram, frame);
    float elapsed = 0.0f;
    frame.call(input_remove_hidden_actions, globals::current_snapshot);
    if (get(rdram, globals::race_leaving) != 0)
        for (int pad = 0; pad < 2; ++pad) frame.call(input_take_press, ADD32(globals::current_snapshot, pad * PadRecord::bytes), 0xC030);
    wdc::scenario::drive(rdram);
    const bool paused = get(rdram, globals::race_held) == 0 && frame.call(replay_record_play_or_hold_sample, globals::current_snapshot) != 0;
    const auto running = [&] { return get(rdram, globals::race_held) == 0 && !paused; };
    wdc::split_screen::follow_settings(rdram);
    frame.call(scene_apply_layout);
    if (get(rdram, globals::race_held) == 0 && get(rdram, globals::replay_activity) == 2) frame.call(replay_read_controls, globals::current_snapshot);
    if (running()) frame.call(countdown_sample);
    if (!wdc::photo::holds_menu()) frame.call(pause_menu_handle_input);
    frame.call(results_handle_buttons);
    if (running()) {
        globals::race_steps(rdram) = get(rdram, globals::race_steps) + 1;
        frame.call(race_simulate_sample, globals::current_snapshot);
        elapsed = load_float(rdram, globals::current_snapshot, timebase::snapshot_seconds);
        wdc::camera::modern::views().sample(rdram, elapsed);
        wdc::telemetry::sample(rdram);
        if (auto* effects = wdc::vfx::listening()) effects->stepped(rdram, elapsed);
        wdc::perf::step(std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count());
    }
    wdc::haptics::sample(rdram, running(), elapsed);
    const int32_t level = int32_t(uint32_t(get(rdram, globals::race_fade)) + uint32_t(get(rdram, globals::race_fade_step)));
    globals::race_fade(rdram) = level >= 0x100 ? 0xFF : level < 0 ? 0 : level;
    wdc::scenario::race_step(rdram);
    wdc::verifier::race_step();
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
    const int32_t level = get(rdram, globals::race_fade), left = level < 63 ? 63 - level : 0;
    const auto faded = [&](int32_t setting) { return int32_t(uint32_t(setting) * 7 * uint32_t(left)) >> 6; };
    globals::effects_volume(rdram) = faded(MEM_W(Options::effects_volume, globals::options));
    globals::music_volume(rdram) = faded(MEM_W(Options::music_volume, globals::options));
    if (0xFF - level < get(rdram, globals::picture_blur)) globals::picture_blur(rdram) = 0xFF - level;
}

// A result for every car: finishers' times, and an estimate for the rest from
// the distance left at the fastest of their speeds.
void file_results(uint8_t* rdram, const wdc::guest::Frame& frame) {
    if (get(rdram, globals::replay_activity) == 1) end_recording(rdram, frame);
    const auto finished = [&](gpr car) { return frame.call(race_car_has_finished, car) != 0; };
    float pace = 0.0f;
    for (int i = 0; i < get(rdram, globals::race_car_count); ++i) {
        const gpr car = wdc::car::object(i);
        if (!finished(car) && pace < load_float(rdram, car, Car::speed)) pace = load_float(rdram, car, Car::speed);
    }
    if (pace < globals::race_slow_speed(rdram)) pace = globals::race_slow_speed_minimum(rdram);
    const float race_length = load_float(rdram, globals::track(rdram), track_length) * float(get(rdram, globals::race_lap_count));

    for (int i = 0; i < get(rdram, globals::race_car_count); ++i) {
        const gpr car = wdc::car::object(i), result = address(globals::race_results.address + uint32_t(i) * Result::bytes);
        if (finished(car)) {
            MEM_W(Result::seconds, result) = MEM_W(Car::race_time, car);
            MEM_W(Result::best_lap, result) = MEM_W(Car::best_lap, car);
            for (int lap = 0; lap < get(rdram, globals::race_lap_count); ++lap) MEM_W(lap * 4, result) = MEM_W(Car::lap_times + lap * 4, car);
            MEM_W(Result::top_speed, result) = MEM_W(Car::top_speed, car);
            const float seconds = load_float(rdram, car, Car::race_time);
            store_float(rdram, result, Result::average_speed, race_length / (seconds == 0.0f ? 1.0f : seconds));
        } else if (race_length < load_float(rdram, car, Car::distance)) {
            MEM_W(Result::seconds, result) = MEM_W(Car::race_time, car);
        } else {
            store_float(rdram, result, Result::seconds,
                (race_length - load_float(rdram, car, Car::distance)) / pace + load_float(rdram, car, Car::race_time));
        }
        const int32_t place = int32_t(uint32_t(AT_W(address(globals::race_standings.address + uint32_t(i) * 4))) - globals::cars.address) /
            int32_t(Car::bytes);
        AT_W(address(globals::race_finishing_cars.address + uint32_t(i) * 4)) = place;
        MEM_W(Result::place, address(globals::race_results.address + uint32_t(place) * Result::bytes)) = i;
    }
    frame.call(results_open);
    globals::race_results_ready(rdram) = 1;
}

// The screen is covered: end the recordings, silence everything, wait for the
// graphics and hand over to the next scene.
void leave(uint8_t* rdram, const wdc::guest::Frame& frame) {
    wdc::race_display::release("end of the race");
    if (get(rdram, globals::replay_activity) == 1) end_recording(rdram, frame);
    else if (get(rdram, globals::replay_activity) == 2) frame.call(replay_end_playback, globals::race_recorder);
    if (get(rdram, globals::next_race_kind) == 5) frame.call(replay_end_playback, globals::ghost_recorder);
    globals::effects_volume(rdram) = 0;
    globals::music_volume(rdram) = 0;
    frame.call(sound_stop_all);
    // At least three frames, so every framebuffer holds the fade's colour.
    for (int shown = 0;; ++shown) {
        wdc::scene::clear_screen(rdram, frame, MEM_W(red, globals::race_fade_color), MEM_W(green, globals::race_fade_color), MEM_W(blue, globals::race_fade_color), [] {});
        if (shown >= 2 && get(rdram, globals::next_frame_buffer_index) == 1) break;
    }
    frame.call(rsp_leave_idle);
    frame.call(memory_fill, globals::output_ring, 0, 0x4000);
    frame.call(input_worker_end);
    if (wdc::netrace::race.active) wdc::netrace::race.ended();
    frame.call(frame_callback_set, get(rdram, globals::race_next_callback));
}

void draw(uint8_t* rdram, const wdc::guest::Frame& frame) {
    frame.call(display_select_descriptor, get(rdram, globals::requested_display));
    if (get(rdram, globals::race_leaving) != 0) fade_out(rdram);
    frame.call(race_draw_frame);
}

// After the drawing of the last sample taken.
void follow_up(uint8_t* rdram, const wdc::guest::Frame& frame) {
    frame.call(course_voices_update_all);
    if (!wdc::netrace::race.active && get(rdram, globals::results_page) == 0 && frame.call(race_is_over) != 0) file_results(rdram, frame);
    if (get(rdram, globals::race_leaving) != 0 && get(rdram, globals::race_fade) == 0xFF) leave(rdram, frame);
}

// A replay in the director's hands. Real time still comes in input samples, and
// each gets its response; how many of them run a step of the race, and whether
// more do, is the director's. Returns whether any came.
// `remember` keeps the race as it was before a step, for the pictures between.
template <typename Take, typename Remember>
bool direct(uint8_t* rdram, const wdc::guest::Frame& frame, unsigned taken, unsigned steps, Take take, Remember remember, float& elapsed, float& step, float& step_shown) {
    namespace director = wdc::director;
    unsigned i = 0;
    for (; i < taken || i < steps || director::hurries(rdram); ++i) {
        const bool runs = (i < steps || director::hurries(rdram)) && get(rdram, globals::race_held) == 0;
        if (i < taken) take();
        if (runs) {
            begin_frame(frame);
            remember();
        } else {
            // A cut of the cameras lasts until their next sample.
            frame.call(pause_apply_at_frame_start);
            frame.call(results_update_at_frame_start);
        }
        director::respond(runs);
        const float seconds = respond(rdram, frame);
        director::responded();
        if (!runs) continue;
        elapsed += step - step_shown;
        step = seconds;
        step_shown = 0.0f;
    }
    return i != 0;
}

// The same frame for a display that shows more pictures than the race has
// samples. Each picture shows the moment it is presented at, between the last
// two samples, and takes the next sample only when that moment is past the last
// one. All that belongs to a sample happens once for each, in the order above.
void draw_between_samples(uint8_t* rdram, const wdc::guest::Frame& frame, bool directed) {
    // How the track's animations share the last step: its seconds, and the
    // part of them already shown. Lost with a restart, at most 1/30 second.
    static float step = 0.0f, step_shown = 0.0f;

    auto picture = wdc::race_display::next_picture(rdram);
    float elapsed = 0.0f;
    bool responded = picture.samples != 0;
    if (directed) {
        const auto plan = wdc::director::plan(wdc::framerate::picture_samples());
        const auto take = [&] {
            while (get(rdram, globals::samples_waiting) == 0) wdc::race_display::wait(rdram);
            frame.call(input_take_oldest_sample);
        };
        responded = direct(rdram, frame, picture.samples, plan.samples, take, [&] { wdc::race_display::remember(rdram); }, elapsed, step, step_shown);
        wdc::race_display::show(picture.shown = plan.shown);
    } else for (unsigned i = 0; i < picture.samples; ++i) {
        begin_frame(frame);
        while (get(rdram, globals::samples_waiting) == 0) wdc::race_display::wait(rdram);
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
    if (responded) follow_up(rdram, frame);
}
}

extern "C" void race_run_frame(uint8_t* rdram, recomp_context* ctx) {
    wdc_warp_race(rdram, ctx);
    const wdc::guest::Frame frame(rdram, ctx, 0x40);
    wdc::photo::frame(rdram, frame);
    const bool directed = wdc::director::begin_frame(rdram, frame);
    if (wdc::race_display::active(rdram)) return draw_between_samples(rdram, frame, directed);
    if (!directed) begin_frame(frame);
    while (get(rdram, globals::samples_waiting) == 0) frame.call(retrace_wait);
    float elapsed = 0.0f;
    if (directed) {
        float step = 0.0f, step_shown = 0.0f;
        while (frame.call(input_take_oldest_sample) != 0)
            direct(rdram, frame, 1, wdc::director::plan(1.0).samples, [] {}, [] {}, elapsed, step, step_shown);
        elapsed += step;
    } else {
        while (frame.call(input_take_oldest_sample) != 0) elapsed += respond(rdram, frame);
    }
    animate(frame, elapsed);
    draw(rdram, frame);
    follow_up(rdram, frame);
}
