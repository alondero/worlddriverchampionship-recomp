#include "game_car.h"
#include "game_framerate.h"
#include "guest_memory.h"
#include "race_timebase.h"

#include <initializer_list>

extern "C" {
void func_80003620(uint8_t*, recomp_context*); // pad: dead zone and curve of its stick
void func_80003658(uint8_t*, recomp_context*); // pad, buttons: takes a press, 0 when there is none
void func_80003DA4(uint8_t*, recomp_context*); // recorder, pads: records a sample
void func_80003E74(uint8_t*, recomp_context*); // recorder, pads: plays a sample back into them
void func_80007FE4(uint8_t*, recomp_context*); // car: whether it has finished
void func_8000C164(uint8_t*, recomp_context*); // counts the players' brake lights down
void func_8000E1F4(uint8_t*, recomp_context*); // scene, repeated: moves its camera
void func_8000F9A4(uint8_t*, recomp_context*); // scene, view: choose
void func_800120A0(uint8_t*, recomp_context*); // chase camera, angle: turn around the car at once
void func_8002AC60(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void func_8002AD30(uint8_t*, recomp_context*); // profiler: track; returns its state
void func_8002AD88(uint8_t*, recomp_context*); // profiler: track, state: restore
void func_8004C1F4(uint8_t*, recomp_context*); // ends the replay: to its menu, or out of the credits
}

// What the pads do in a replay, and what each input sample of a race does to
// the recording. Game thread, once per sample; src/game_race_frame.cpp calls it.
namespace {
using namespace wdc::guest;

constexpr uint32_t scenes = 0x800ABE40, scene_bytes = 0x1418;
constexpr gpr scene_count = address(0x8007E574);
constexpr gpr race_mode = address(0x800923E4), results_page = address(0x80092CB0); // s32
constexpr int time_attack = 5, information = 0xA, credits = 0xB, ending = 0xF, ending_gt1 = 0x10, intro = 0x11,
    demo = 0x12, last_demo = 0x13; // race modes
constexpr gpr human_count = address(0x80080D94), player_cars = address(0x800ABE30); // s32, s32[2]
constexpr int players = 2;

// Playback, all s32, src/game_replay_run.cpp.
constexpr gpr activity = address(0x8007DF94);
constexpr gpr slow_motion = address(0x8007DF98);     // samples left out after each one, 0..6
constexpr gpr samples_left_out = address(0x8007DF9C); // of those, still to come
constexpr gpr paused = address(0x8007DFA0), single_step = address(0x8007DFA4);
constexpr int recording = 1, playing_back = 2, slowest = 6;
constexpr gpr recorder = address(0x8007DFA8), ghost_recorder = address(0x8007E028);
constexpr gpr pads = address(wdc::timebase::current_snapshot), race_held = address(wdc::timebase::race_held);

constexpr int pad_bytes = wdc::timebase::record_bytes, pad_count = wdc::timebase::snapshot_records;
constexpr int stick_x = 0x18; // float32, -1 to 1
constexpr int right = 0x1, down = 0x2, left = 0x4, up = 0x8, button_a = 0x10, c_up = 0x100;

// Scene and car fields.
constexpr int view_field = 0x74, chase_camera = 0x11C, chase_angle = 0x218, chosen_view_left = 0x2B8;
constexpr int brake_light_left = 0x2E4;              // s32, samples
enum View { bonnet_with_mirror, bonnet, chasing = 3, ahead, on_left, on_right };
constexpr float half_turn = 3.1415927f;
constexpr int view_samples = 600;                    // until the replay picks views by itself again

// A recording has one entry for each stock sample, so it plays the same at either
// rate. At native 60 fps the second step of a stock sample repeats what the first
// took from it, kept apart for the recorder and the ghost's. Fields of a controller
// record, src/game_input_recording.cpp.
constexpr int actions = 0x00, steering = 0x20, raw_steering = 0x26; // u32, float32, s8
constexpr uint32_t recorded_actions = 0x00FF0000;
constexpr int recorded = 0x74;                       // s32 mask in a recorder: the players it has
struct Played { uint32_t actions; int32_t steering; int8_t raw; } played[2][players];

void play(uint8_t* rdram, const Frame& frame, gpr from, bool first) {
    if (first) frame.call(func_80003E74, from, pads);
    Played* const kept = played[from == ghost_recorder];
    for (int player = 0; player < players; ++player) {
        if ((MEM_W(recorded, from) & (1 << player)) == 0) continue;
        const gpr pad = ADD32(pads, player * pad_bytes);
        const uint32_t held = MEM_W(actions, pad);
        if (first) {
            kept[player] = {held & recorded_actions, int32_t(MEM_W(steering, pad)), int8_t(MEM_B(raw_steering, pad))};
            continue;
        }
        MEM_W(actions, pad) = (held & ~recorded_actions) | kept[player].actions;
        MEM_W(steering, pad) = kept[player].steering;
        MEM_B(raw_steering, pad) = kept[player].raw;
    }
}

struct Controls {
    uint8_t* rdram;
    const Frame& frame;

    int32_t get(gpr global) const { return MEM_W(0, global); }
    static gpr scene(int32_t index) { return address(scenes + uint32_t(index) * scene_bytes); }
    static gpr own_scene(int player) { return scene(player * 2); } // the other one is its mirror
    bool pressed(gpr pad, int button) const { return frame.call(func_80003658, pad, button) != 0; }
    void view(gpr of, int kind) const { frame.call(func_8000F9A4, of, kind); }
    void turn(gpr of, float angle) const { frame.call(func_800120A0, ADD32(of, chase_camera), angle); }

    // From the bonnet to behind the car, ahead of it, its left, its right.
    void next_view(gpr of) const {
        switch (int32_t(MEM_W(view_field, of))) {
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
        default: view(of, get(scene_count) == 2 ? bonnet_with_mirror : bonnet); break;
        }
        MEM_W(chosen_view_left, of) = view_samples;
    }
    void choose_views(gpr first_pad) const {
        for (int player = 0; player < players; ++player)
            if (pressed(ADD32(first_pad, player * pad_bytes), c_up)) next_view(own_scene(player));
        for (int player = 0; player < players; ++player) {
            const gpr pad = ADD32(first_pad, player * pad_bytes), of = own_scene(player);
            if (load_float(rdram, pad, stick_x) == 0.0f) continue;
            turn(of, load_float(rdram, of, chase_angle) + load_float(rdram, pad, stick_x) * 0.5f * wdc::framerate::animation_scale());
            if (MEM_W(chosen_view_left, of) > 0) MEM_W(chosen_view_left, of) = view_samples;
        }
    }
    // The D-pad: up faster, down slower and then paused, right one sample, left
    // pauses or goes on.
    void choose_speed(gpr pad) const {
        if (pressed(pad, up)) {
            if (get(paused) != 0) {
                MEM_W(0, paused) = 0;
                MEM_W(0, slow_motion) = slowest;
            } else if (get(slow_motion) > 0) {
                MEM_W(0, slow_motion) = get(slow_motion) - 1;
            }
        }
        if (pressed(pad, down)) {
            if (get(slow_motion) == slowest) MEM_W(0, paused) = 1;
            else MEM_W(0, slow_motion) = get(slow_motion) + 1;
        }
        if (pressed(pad, right)) MEM_W(0, single_step) = 1;
        if (pressed(pad, left)) MEM_W(0, paused) = get(paused) ^ 1;
    }
    bool is_demo() const {
        const int32_t mode = get(race_mode);
        return mode == intro || mode == demo || mode == last_demo;
    }
    bool takes_controls() const {
        const int32_t mode = get(race_mode);
        return !is_demo() && mode != information && mode != credits && mode != ending && mode != ending_gt1;
    }
};
}

// USA func_8000BA30(pads): a sample of the replay's controls, then the cameras
// of all scenes. Both players choose their view; the first one the speed.
extern "C" void func_8000BA30(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr label = address(0x8009A470); // "Do frame"
    const gpr first_pad = ctx->r4;
    wdc_require_guest_range(first_pad, pad_count * pad_bytes, 4);
    const Frame frame(rdram, ctx, 0x40);
    const Controls controls{rdram, frame};
    const int32_t profile = frame.call(func_8002AD30, 2);
    frame.call(func_8002AC60, 2, 0, 0, 0xFF, label);
    for (int i = 0; i < pad_count; ++i) frame.call(func_80003620, ADD32(first_pad, i * pad_bytes));

    const bool takes_controls = controls.takes_controls();
    if (takes_controls) controls.choose_views(first_pad);
    if (takes_controls && controls.get(results_page) == 0) {
        controls.choose_speed(first_pad);
    } else {
        for (gpr control : {slow_motion, samples_left_out, paused, single_step}) MEM_W(0, control) = 0;
    }
    for (int32_t i = 0; i < controls.get(scene_count); ++i) frame.call(func_8000E1F4, Controls::scene(i), 1);
    frame.call(func_8002AD88, 2, profile);
}

// USA func_8000C164(): counts down the time that the players' brake lights stay
// on. The input worker starts it (src/game_input.cpp).
extern "C" void func_8000C164(uint8_t* rdram, recomp_context*) {
    for (int player = 0; player < players; ++player) {
        const gpr car = wdc::car::object(MEM_W(player * 4, player_cars));
        if (MEM_W(brake_light_left, car) != 0) MEM_W(brake_light_left, car) = MEM_W(brake_light_left, car) - 1;
    }
}

// USA func_8000C2AC(pads): passes the sample to the recorder, or replaces it by
// the recorded one, and returns 0. Returns another number when the sample must
// be left out: the race is held, or its replay is paused or in slow motion. A
// button A in a replay ends it.
extern "C" void func_8000C2AC(uint8_t* rdram, recomp_context* ctx) {
    const gpr first_pad = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const Controls controls{rdram, frame};
    const auto playing = [&] { return controls.get(activity) == playing_back; };
    if (playing() && !controls.is_demo() && controls.get(results_page) == 0 && controls.pressed(first_pad, button_a))
        frame.call(func_8004C1F4);

    int32_t left_out;
    if (!playing()) {
        left_out = controls.get(race_held);
    } else {
        if (controls.get(paused) != 0) {
            left_out = controls.get(single_step) == 0;
        } else {
            left_out = controls.get(samples_left_out);
            MEM_W(0, samples_left_out) = left_out == 0 ? controls.get(slow_motion) : left_out - 1;
        }
        MEM_W(0, single_step) = 0;
    }
    if (left_out == 0) {
        const bool first = wdc::framerate::starts_stock_sample(controls.get(address(wdc::timebase::race_steps)) + 1);
        if (controls.get(activity) != recording) {
            if (playing()) play(rdram, frame, recorder, first);
        } else if (first) {
            frame.call(func_80003DA4, recorder, pads);
        }
        if (controls.get(race_mode) == time_attack) play(rdram, frame, ghost_recorder, first);
        frame.call(func_8000C164);
    }
    ctx->r2 = left_out;
}

// USA func_8000C480(): whether the race is over: every player finished, or the
// first car in a time attack or a race without players.
extern "C" void func_8000C480(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t needed = MEM_W(0, human_count) != 0 ? MEM_W(0, human_count) : 1;
    if (MEM_W(0, race_mode) == time_attack) needed = 1;
    int32_t finished = 0;
    while (finished < needed && frame.call(func_80007FE4, wdc::car::object(finished)) != 0) ++finished;
    ctx->r2 = finished == needed;
}
