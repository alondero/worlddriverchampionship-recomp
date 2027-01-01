#include "game_car.h"
#include "guest_memory.h"
#include "race_timebase.h"
#include "replay_hooks.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"

#include <initializer_list>
#include <utility>

extern "C" {
void stick_curve_both_axes(uint8_t*, recomp_context*); // pad: dead zone and curve of its stick
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: takes a press, 0 when there is none
void recording_record_step(uint8_t*, recomp_context*); // recorder, pads: records a sample
void recording_play_step(uint8_t*, recomp_context*); // recorder, pads: plays a sample back into them
void race_car_has_finished(uint8_t*, recomp_context*); // car: whether it has finished
void replay_count_down_brake_lights(uint8_t*, recomp_context*); // counts the players' brake lights down
void scene_update_cameras(uint8_t*, recomp_context*); // scene, repeated: moves its camera
void scene_choose_view(uint8_t*, recomp_context*); // scene, view: choose
void chase_camera_turn(uint8_t*, recomp_context*); // chase camera, angle: turn around the car at once
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void profiler_open_span_color(uint8_t*, recomp_context*); // profiler: track; returns its state
void profiler_return_to_color(uint8_t*, recomp_context*); // profiler: track, state: restore
void race_replay_end_early(uint8_t*, recomp_context*); // ends the replay: to its menu, or out of the credits
}

// What the pads do in a replay, and what each input sample of a race does to
// the recording. Game thread, once per sample; src/game_race_frame.cpp calls it.
namespace {
using namespace wdc::guest;

using layout::Car;
using layout::ChaseCamera;
using layout::PadRecord;
using layout::Scene;

constexpr int time_attack = 5, information = 0xA, credits = 0xB, ending = 0xF, ending_gt1 = 0x10, intro = 0x11,
    demo = 0x12, last_demo = 0x13; // race modes
constexpr int players = 2;

// Playback, all s32, src/game_replay_run.cpp.
constexpr int recording = 1, playing_back = 2, slowest = 6;

constexpr int pad_count = wdc::timebase::snapshot_records;
constexpr int right = 0x1, down = 0x2, left = 0x4, up = 0x8, button_a = 0x10, c_up = 0x100;

// Of a scene: how far the player turned its chase camera. Then Scene::view_kind.
constexpr int chase_angle = Scene::chase_camera + ChaseCamera::own_turn;
enum View { bonnet_with_mirror, bonnet, chasing = 3, ahead, on_left, on_right };
constexpr float half_turn = 3.1415927f;
constexpr int view_samples = 600;                    // until the replay picks views by itself again

struct Controls {
    uint8_t* rdram;
    const Frame& frame;

    int32_t get(gpr global) const { return AT_W(global); }
    static gpr scene(int32_t index) { return address(globals::scenes.address + uint32_t(index) * Scene::bytes); }
    static gpr own_scene(int player) { return scene(player * 2); } // the other one is its mirror
    bool pressed(gpr pad, int button) const { return frame.call(input_take_press, pad, button) != 0; }
    void view(gpr of, int kind) const { frame.call(scene_choose_view, of, kind); }
    void turn(gpr of, float angle) const { frame.call(chase_camera_turn, ADD32(of, Scene::chase_camera), angle); }

    // From the bonnet to behind the car, ahead of it, its left, its right.
    void next_view(gpr of) const {
        switch (int32_t(MEM_W(Scene::view_kind, of))) {
        case bonnet_with_mirror:
            view(of, chasing);
            turn(of, 0.0f);
            break;
        case chasing:
            // Someone who already turned the camera skips its view of the front.
            if (load_float(rdram, of, chase_angle) != 0.0f) view(of, ahead);
            else turn(of, half_turn);
            break;
        case ahead: view(of, on_left); break;
        case on_left: view(of, on_right); break;
        default: view(of, get(globals::scene_count) == 2 ? bonnet_with_mirror : bonnet); break;
        }
        MEM_W(Scene::hold, of) = view_samples;
    }
    void choose_views(gpr first_pad) const {
        for (int player = 0; player < players; ++player)
            if (pressed(ADD32(first_pad, player * PadRecord::bytes), c_up)) next_view(own_scene(player));
        for (int player = 0; player < players; ++player) {
            const gpr pad = ADD32(first_pad, player * PadRecord::bytes), of = own_scene(player);
            if (load_float(rdram, pad, PadRecord::stick_x) == 0.0f) continue;
            turn(of, load_float(rdram, of, chase_angle) + load_float(rdram, pad, PadRecord::stick_x) * 0.5f);
            if (MEM_W(Scene::hold, of) > 0) MEM_W(Scene::hold, of) = view_samples;
        }
    }
    // The D-pad: up faster, down slower and then paused, right one sample, left
    // pauses or goes on.
    void choose_speed(gpr pad) const {
        namespace director = wdc::director;
        if (director::takes_pad) {
            for (const auto [button, wish] : {std::pair{up, director::faster}, {down, director::slower}, {right, director::step_on}, {left, director::play_or_pause}})
                if (pressed(pad, button)) director::pad_wishes |= wish;
            return;
        }
        if (pressed(pad, up)) {
            if (get(globals::replay_held) != 0) {
                globals::replay_held(rdram) = 0;
                globals::replay_slow_motion(rdram) = slowest;
            } else if (get(globals::replay_slow_motion) > 0) {
                globals::replay_slow_motion(rdram) = get(globals::replay_slow_motion) - 1;
            }
        }
        if (pressed(pad, down)) {
            if (get(globals::replay_slow_motion) == slowest) globals::replay_held(rdram) = 1;
            else globals::replay_slow_motion(rdram) = get(globals::replay_slow_motion) + 1;
        }
        if (pressed(pad, right)) globals::replay_single_step(rdram) = 1;
        if (pressed(pad, left)) globals::replay_held(rdram) = get(globals::replay_held) ^ 1;
    }
    bool is_demo() const {
        const int32_t mode = get(globals::next_race_kind);
        return mode == intro || mode == demo || mode == last_demo;
    }
    bool takes_controls() const {
        const int32_t mode = get(globals::next_race_kind);
        return !is_demo() && mode != information && mode != credits && mode != ending && mode != ending_gt1;
    }
};
}

// replay_read_controls(pads): a sample of the replay's controls, then the cameras
// of all scenes. Both players choose their view; the first one the speed.
extern "C" void replay_read_controls(uint8_t* rdram, recomp_context* ctx) {
    const gpr first_pad = ctx->r4;
    wdc_require_guest_range(first_pad, pad_count * PadRecord::bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    const Controls controls{rdram, frame};
    const int32_t profile = frame.call(profiler_open_span_color, 2);
    frame.call(profiler_start_span, 2, 0, 0, 0xFF, rom_text::do_frame_3);
    for (int i = 0; i < pad_count; ++i) frame.call(stick_curve_both_axes, ADD32(first_pad, i * PadRecord::bytes));

    const bool takes_controls = controls.takes_controls();
    if (takes_controls) controls.choose_views(first_pad);
    if (takes_controls && controls.get(globals::results_page) == 0) {
        controls.choose_speed(first_pad);
    } else {
        for (gpr control : {globals::replay_slow_motion, globals::replay_samples_left_out, globals::replay_held, globals::replay_single_step}) AT_W(control) = 0;
    }
    // While the director holds the race, its cameras stand still too: they move with the race's samples.
    const bool still = wdc::director::directing && wdc::director::holding;
    for (int32_t i = 0; !still && i < controls.get(globals::scene_count); ++i) frame.call(scene_update_cameras, Controls::scene(i), 1);
    frame.call(profiler_return_to_color, 2, profile);
}

// replay_count_down_brake_lights(): counts down the time that the players' brake lights stay
// on. The input worker starts it (src/game_input.cpp).
extern "C" void replay_count_down_brake_lights(uint8_t* rdram, recomp_context*) {
    for (int player = 0; player < players; ++player) {
        const gpr car = wdc::car::object(MEM_W(player * 4, globals::player_cars));
        if (MEM_W(Car::brake_light_timer, car) != 0) MEM_W(Car::brake_light_timer, car) = MEM_W(Car::brake_light_timer, car) - 1;
    }
}

// replay_record_play_or_hold_sample(pads): passes the sample to the recorder, or replaces it by
// the recorded one, and returns 0. Returns another number when the sample must
// be left out: the race is held, or its replay is paused or in slow motion. A
// button A in a replay ends it.
extern "C" void replay_record_play_or_hold_sample(uint8_t* rdram, recomp_context* ctx) {
    const gpr first_pad = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const Controls controls{rdram, frame};
    const auto playing = [&] { return controls.get(globals::replay_activity) == playing_back; };
    if (playing() && !controls.is_demo() && controls.get(globals::results_page) == 0 && controls.pressed(first_pad, button_a))
        frame.call(race_replay_end_early);

    int32_t left_out;
    if (!playing()) {
        left_out = controls.get(globals::race_held);
    } else if (wdc::director::directing) {
        left_out = wdc::director::holding;
    } else {
        if (controls.get(globals::replay_held) != 0) {
            left_out = controls.get(globals::replay_single_step) == 0;
        } else {
            left_out = controls.get(globals::replay_samples_left_out);
            globals::replay_samples_left_out(rdram) = left_out == 0 ? controls.get(globals::replay_slow_motion) : left_out - 1;
        }
        globals::replay_single_step(rdram) = 0;
    }
    if (left_out == 0) {
        if (controls.get(globals::replay_activity) == recording) frame.call(recording_record_step, globals::race_recorder, globals::current_snapshot);
        else if (playing()) frame.call(recording_play_step, globals::race_recorder, globals::current_snapshot);
        if (controls.get(globals::next_race_kind) == time_attack) frame.call(recording_play_step, globals::ghost_recorder, globals::current_snapshot);
        frame.call(replay_count_down_brake_lights);
    }
    ctx->r2 = left_out;
}

// race_is_over(): whether the race is over: every player finished, or the
// first car in a time attack or a race without players.
extern "C" void race_is_over(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t needed = globals::race_human_count(rdram) != 0 ? globals::race_human_count(rdram) : 1;
    if (globals::next_race_kind(rdram) == time_attack) needed = 1;
    int32_t finished = 0;
    while (finished < needed && frame.call(race_car_has_finished, wdc::car::object(finished)) != 0) ++finished;
    ctx->r2 = finished == needed;
}
