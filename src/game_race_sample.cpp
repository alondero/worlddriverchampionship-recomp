#include "car_dynamics.h"
#include "game_car.h"
#include "guest_memory.h"
#include "race_timebase.h"
#include <initializer_list>

extern "C" {
void stick_curve_both_axes(uint8_t*, recomp_context*); // pad: curve and dead zone of the pedals
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: which are down, and release them
void drivers_run_all(uint8_t*, recomp_context*); // computer drivers: steer and set wheel torques
void race_advance_running_clocks(uint8_t*, recomp_context*); // standings: run the clocks
void race_update_gate_crossings(uint8_t*, recomp_context*); // car: gates
void race_update_distance_and_gap(uint8_t*, recomp_context*); // car: distance driven
void race_update_order_and_places(uint8_t*, recomp_context*); // car: places
void race_complete_lap(uint8_t*, recomp_context*); // car: completed lap
void race_car_has_finished(uint8_t*, recomp_context*); // car: whether it finished
void tire_smoke_move(uint8_t*, recomp_context*); // smoke, position: move the puffs
void race_leave(uint8_t*, recomp_context*); // asks to leave
void tire_update_marks_and_smoke(uint8_t*, recomp_context*); // car: tire marks and smoke
void scene_look_back(uint8_t*, recomp_context*); // view, on: look back
void scene_update_cameras(uint8_t*, recomp_context*); // view, repeated: move its camera
void scene_choose_view(uint8_t*, recomp_context*); // view, kind: choose
void random_next(uint8_t*, recomp_context*);
void physics_count_sample(uint8_t*, recomp_context*);
void drivetrain_apply_human_input(uint8_t*, recomp_context*); // pads, pad, car: controls to torque and steering
void car_simulate_step(uint8_t*, recomp_context*); // car: one step
void car_store_sample_results(uint8_t*, recomp_context*); // car: publish the results of the steps
void wall_window_follow_car(uint8_t*, recomp_context*); // car: which walls are near
void car_contacts_resolve_all(uint8_t*, recomp_context*); // contacts between cars
void frame_request_full_clears(uint8_t*, recomp_context*); // clears the whole picture in the next 3 frames
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void profiler_open_span_color(uint8_t*, recomp_context*); // profiler: save the track's state
void profiler_return_to_color(uint8_t*, recomp_context*); // profiler: track, state: restore
void car_set_brake_lights(uint8_t*, recomp_context*); // car, on: brake lights
void car_set_brake_glow(uint8_t*, recomp_context*); // car: brake glow
void car_set_reversing_lights(uint8_t*, recomp_context*); // car, on: reversing lights
void car_place_unsimulated_on_ground(uint8_t*, recomp_context*); // car: set down on the ground
void car_measure_displacement_and_speed(uint8_t*, recomp_context*); // car: speed
void car_spin_unsimulated_wheels(uint8_t*, recomp_context*); // car: roll wheels
void car_pose_unsimulated_wheels(uint8_t*, recomp_context*); // car: pose wheels
void car_store_pose_before_sample(uint8_t*, recomp_context*); // car: remember its pose
void car_find_unsimulated_ground(uint8_t*, recomp_context*); // car: find the ground
void car_move_along(uint8_t*, recomp_context*); // car, direction, metres: move
void car_find_driving_line_place(uint8_t*, recomp_context*); // car: place on the driving line
}

namespace {
using namespace wdc::dynamics;
using wdc::car::object;
using wdc::guest::Frame;

// Pads: four of 0x7C bytes, then the sample's length.
constexpr int pad_count = wdc::timebase::snapshot_records, pad_bytes = wdc::timebase::record_bytes,
    seconds = wdc::timebase::snapshot_seconds;
constexpr int throttle = 0x18, brake = 0x1C, steering = 0x20;     // float32
constexpr int stick_x = 0x24, stick_y = 0x25, stick_steering = 0x26; // s8
constexpr int32_t view_button = 0x100, look_back_button = 0x400, hud_button = 0x1000, leave_buttons = 0xC030;
constexpr int32_t reverse_action = 0x20000, brake_action = 0x40000;

constexpr gpr race_mode = address(0x800923E4);                    // s32
constexpr int time_attack = 5, target_speed = 7, information = 0xA, credits = 0xB, ending = 0xF, ending_gt1 = 0x10,
    intro = 0x11, demo = 0x12, last_demo = 0x13;

constexpr gpr car_count = address(0x80080D90), human_count = address(0x80080D94); // s32
constexpr gpr player_cars = address(0x800ABE30);                  // s32[2]
constexpr gpr simulated = address(0x8007DF40);                    // s32: 0 when cars are only placed on the ground
constexpr gpr held = address(0x80092CC8);                         // s32: cars wait for the start
constexpr gpr leaving = address(0x8007DF44), brightness = address(0x8007E0AC); // s32
constexpr gpr mirrored = address(0x8007E588);                     // s32: the track is drawn reversed
constexpr gpr recording = address(0x8007DF94);                    // s32: 2 playing back
constexpr gpr view_count = address(0x8007E574);                   // s32
constexpr gpr random_state = address(0x8007E700);                 // u32
constexpr gpr samples = address(0x8007E750);                      // s32
constexpr gpr standings = address(0x8007DDB0);

// Views: a main view and a mirror for each player.
constexpr gpr views = address(0x800ABE40);
constexpr int view_bytes = 0x1418;
constexpr int view_kind = 0x74, view_hidden = 0x7C, view_car = 0x2E0; // s32, s32, u32
constexpr int hud_level = 0x2E8, playback_hud = 0x2EC, playback_level = 0x2F0; // s32
constexpr int camera_mode = 0x1400, trackside = 2;                // s32
constexpr int from_behind = 3;                                    // a view kind; 0 and 1 are on the bonnet

// Car record fields.
constexpr int body_forward = 0x14, body_position = 0x44, old_body = 0x54; // the 4x4 body matrix starts at 0x14
constexpr int wheel_angle = 0x50;                                 // float32[4], in the physics
constexpr int top_speed = 0x3DC;                                  // float32
constexpr int wheel_car = 0x110, wheel_bytes = 0x84;              // u32 in each wheel's draw record
constexpr int place = 0xA24, race_time = 0xAC0;
constexpr int computer_drives = 0xAC8;                            // s32
constexpr int driver_state = 0xAC8, driver_state_bytes = 0x4C, driver_path = 0xB14, driver_path_bytes = 0x54;
constexpr int smoke = 0xB78, car_random = 0xBA0;                  // u32
constexpr int engine_revolutions = 0x1898;                        // radians/second
constexpr int record_flags = 0x189C;                              // u8

constexpr int profile_track = 2;
constexpr gpr frame_label = address(0x8009A450), computer_label = address(0x8009A45C);
constexpr gpr physics_label = address(0x8009A460), frame_again_label = address(0x8009A464); // "AI", "Rob"

class Sample {
public:
    Sample(uint8_t* rdram, const Frame& frame, gpr pads) : rdram(rdram), frame(frame), pads(pads) {}

    void run() const {
        const int32_t profile = frame.call(profiler_open_span_color, profile_track);
        frame.call(profiler_start_span, profile_track, 0, 0, 0xFF, frame_label);
        for (int32_t i = 0; i < pad_count; ++i) read_pad(i);
        each_car([&](gpr car) { frame.call(car_store_pose_before_sample, car); });
        frame.call(race_advance_running_clocks, standings);
        for (int32_t player = 0; player < 2; ++player) choose_view(player);
        for (int32_t player = 0; player < 2; ++player) {
            const gpr car = player_car(player);
            frame.call(car_set_brake_lights, car, int((MEM_W(0, pad(player)) & brake_action) != 0));
            frame.call(car_set_reversing_lights, car, int((MEM_W(0, pad(player)) & reverse_action) != 0));
        }
        if (mode() == ending) roll_to_a_stop();
        if (get(simulated) != 0) drive_computer_cars();

        frame.call(profiler_start_span, profile_track, 0xFF, 0xFF, 0, physics_label);
        frame.call(physics_count_sample);
        for (int32_t i = 0; i < get(car_count); ++i) {
            if (get(simulated) != 0 && i < get(human_count) && MEM_W(computer_drives, player_car(i)) == 0)
                frame.call(drivetrain_apply_human_input, pads, pad(i), player_car(i));
            hold(object(i));
        }
        const int32_t shared_random = get(random_state);
        each_car([&](gpr car) { if (get(simulated) != 0) simulate(car); });
        MEM_W(0, random_state) = shared_random;
        if (mode() != time_attack) frame.call(car_contacts_resolve_all);

        frame.call(profiler_start_span, profile_track, 0, 0, 0xFF, frame_again_label);
        // A car's speed is what it moved since car_store_pose_before_sample noted its place.
        each_car([&](gpr car) { publish(car); });
        each_car([&](gpr car) { frame.call(race_update_gate_crossings, car); });
        each_car([&](gpr car) { frame.call(race_update_distance_and_gap, car); });
        each_car([&](gpr car) { frame.call(race_update_order_and_places, car); });
        each_car([&](gpr car) { frame.call(race_complete_lap, car); });
        for (int32_t i = 0; i < get(view_count); ++i) move_camera(view(i));
        frame.call(profiler_return_to_color, profile_track, profile);
    }

private:
    uint8_t* rdram;
    const Frame& frame;
    gpr pads;

    int32_t get(gpr global) const { return MEM_W(0, global); }
    int32_t mode() const { return get(race_mode); }
    gpr pad(int32_t index) const { return ADD32(pads, index * pad_bytes); }
    gpr view(int32_t index) const { return ADD32(views, index * view_bytes); }
    gpr player_car(int32_t player) const { return object(MEM_W(player * 4, player_cars)); }
    float sample_seconds() const { return load_float(rdram, pads, seconds); }
    float first_car_time() const { return load_float(rdram, object(0), race_time); }
    // The intro and demos play a controller recording. The other presentations
    // have no driver at all.
    bool film() const { return mode() >= intro && mode() <= last_demo; }
    bool presentation() const {
        return film() || mode() == information || mode() == credits || mode() == ending || mode() == ending_gt1;
    }
    bool pressed(gpr which, int32_t buttons) const { return frame.call(input_take_press, which, buttons) != 0; }

    // A callee may change the number of cars, so it is read every time.
    template <typename Body> void each_car(Body body) const {
        for (int32_t i = 0; i < get(car_count); ++i) body(object(i));
    }

    // Any main button leaves a presentation, and a demo ends after a minute.
    void read_pad(int32_t index) const {
        const gpr which = pad(index);
        frame.call(stick_curve_both_axes, which);
        if (!presentation()) return;
        if (!film()) {
            for (int field : {stick_x, stick_y, stick_steering}) MEM_B(field, which) = 0;
            for (int field : {throttle, brake, steering}) store_float(rdram, which, field, 0.0f);
        }
        const bool may_leave = film() || mode() == credits || mode() == information || get(brightness) != 0;
        if (index == 0 && get(leaving) == 0 && may_leave &&
            (pressed(which, leave_buttons) || ((mode() == demo || mode() == last_demo) && first_car_time() > 60.0f)))
            frame.call(race_leave);
        if (!film()) MEM_W(0, which) = brake_action;
    }

    void choose_view(int32_t player) const {
        const gpr which = pad(player), main = view(player * 2);
        if (get(mirrored) != 0) {
            MEM_B(stick_steering, which) = -MEM_B(stick_steering, which);
            store_float(rdram, which, steering, -load_float(rdram, which, steering));
        }
        if (pressed(which, hud_button) && !presentation()) {
            const int32_t shown = MEM_W(MEM_W(playback_hud, main) != 0 ? playback_level : hud_level, main);
            const int32_t next = shown < 2 ? shown + 1 : 0;
            const bool playback = get(recording) == 2;
            MEM_W(hud_level, main) = next;
            if (playback) MEM_W(playback_level, main) = next;
            MEM_W(playback_hud, main) = playback;
            frame.call(frame_request_full_clears);
        }
        if (pressed(which, view_button) && !presentation()) {
            const int32_t kind = MEM_W(view_kind, main);
            const int32_t next = kind == 0 ? 1 : kind == 1 ? from_behind : get(view_count) == 2 ? 0 : 1;
            frame.call(scene_choose_view, main, next);
        }
        frame.call(scene_look_back, main, int32_t(MEM_W(0, which) & look_back_button));
    }

    // The championship ending: 7 seconds at 5.3 m/s, then slowing to a stop at
    // 15, with the brake lights on from 11. The car is moved, not simulated.
    void roll_to_a_stop() const {
        const gpr car = object(0);
        const float time = first_car_time();
        float pace = 0.0f;
        if (time < 7.0f) {
            pace = 1.0f;
            frame.call(car_set_brake_lights, car, 0);
        } else if (time < 15.0f) {
            pace = (15.0f - time) * 0.125f;
            frame.call(car_set_brake_lights, car, int(time > 11.0f));
        } else {
            frame.call(car_set_brake_lights, car, 1);
        }
        const float metres = 5.3f * pace * sample_seconds();
        frame.call(car_move_along, car, ADD32(car, body_forward), std::bit_cast<int32_t>(metres));
        // 2500 to 2795 rpm in radians/second above an idle of 800 rpm.
        const float flutter = float(int32_t(frame.call(random_next) & 0x127));
        store_float(rdram, car, engine_revolutions, (flutter + 2500.0f) * 0.104719758f * pace + 83.7758026f);
    }

    // The target speed event has one car, driven by a person, and shows how
    // fast the computer would go. A copy of the car is driven by the computer
    // for a moment, and what its driver decided is kept in the real car.
    void drive_computer_cars() const {
        frame.call(profiler_start_span, profile_track, 0, 0x80, 0x80, computer_label);
        const gpr car = object(0), twin = object(1);
        if (mode() == target_speed) {
            MEM_W(0, car_count) = 2;
            frame.call(copy_bytes, twin, car, int32_t(wdc::car::car_bytes));
            MEM_B(record_flags, twin) = MEM_BU(record_flags, twin) & 0xFE;
            MEM_W(computer_drives, twin) = 1;
            MEM_W(computer_drives, car) = 0;
        }
        frame.call(drivers_run_all);
        if (mode() == target_speed) {
            frame.call(copy_bytes, ADD32(car, driver_state), ADD32(twin, driver_state), driver_state_bytes);
            frame.call(copy_bytes, ADD32(car, driver_path), ADD32(twin, driver_path), driver_path_bytes);
            for (int wheel = 0; wheel < wheels; ++wheel) MEM_W(wheel_car + wheel * wheel_bytes, twin) = twin;
            MEM_W(computer_drives, car) = 0;
            MEM_W(0, car_count) = 1;
        }
    }

    // Before the start a car stands in neutral with its brakes on; when it is
    // let go it is in first gear.
    void hold(gpr car) const {
        const gpr physics = ADD32(car, in_car_record);
        if (get(held) != 0) {
            for (int wheel = 0; wheel < wheels; ++wheel) {
                store_float(rdram, physics, drive_torque + wheel * 4, 0.0f);
                store_float(rdram, physics, brake_torque + wheel * 4, 2000.0f);
            }
            frame.call(car_set_brake_lights, car, 1);
            MEM_W(gear, physics) = -1;
        } else if (MEM_W(gear, physics) == -1) {
            MEM_W(gear, physics) = 0;
        }
    }

    // A person's car takes four steps in a sample, a computer's one.
    // Each car has its own random numbers, so one car's steps do not disturb another's.
    void simulate(gpr car) const {
        MEM_W(0, random_state) = MEM_W(car_random, car);
        frame.call(wall_window_follow_car, car);
        const bool computer = MEM_W(computer_drives, car) != 0;
        const int steps = computer ? 1 : 4;
        store_float(rdram, step_seconds, 0, computer ? sample_seconds() : sample_seconds() * 0.25f);
        for (int step = 0; step < steps; ++step) frame.call(car_simulate_step, car);
        frame.call(car_store_sample_results, car);
        MEM_W(car_random, car) = MEM_W(0, random_state);
    }

    // What follows from a car's new position.
    void publish(gpr car) const {
        if (get(simulated) == 0) {
            frame.call(car_find_unsimulated_ground, car);
            frame.call(car_place_unsimulated_on_ground, car);
        }
        frame.call(car_measure_displacement_and_speed, car);
        if (get(simulated) == 0) {
            frame.call(car_spin_unsimulated_wheels, car);
            frame.call(car_pose_unsimulated_wheels, car);
        }
        frame.call(car_find_driving_line_place, car);
        frame.call(tire_update_marks_and_smoke, car);
        if (MEM_W(smoke, car) != 0) frame.call(tire_smoke_move, int32_t(MEM_W(smoke, car)), ADD32(car, body_position));
        frame.call(car_set_brake_glow, car);
    }

    // Playback, and the winner once it has finished, are shown from trackside.
    void move_camera(gpr which) const {
        if (MEM_W(view_hidden, which) == 0) {
            const auto won = [&] {
                const gpr car = MEM_W(view_car, which);
                return frame.call(race_car_has_finished, car) != 0 && MEM_W(place, int32_t(MEM_W(view_car, which))) == 0;
            };
            if (get(recording) == 2 || won()) MEM_W(camera_mode, which) = trackside;
        }
        frame.call(scene_update_cameras, which, 0);
    }
};
}

// race_simulate_sample(pads): one simulation sample of a race, on the game thread.
// `pads` is a snapshot of the controllers with the time it covers.
extern "C" void race_simulate_sample(uint8_t* rdram, recomp_context* ctx) {
    const gpr pads = ctx->r4;
    wdc_require_guest_range(pads, 0x1F4, 4);
    const Frame frame(rdram, ctx, 0x68);
    Sample(rdram, frame, pads).run();
}

// random_next(): the next pseudo-random number, 27 bits, in v0.
extern "C" void random_next(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t next = uint32_t(MEM_W(0, random_state)) * 0x41A7u & 0x07FFFFFFu;
    MEM_W(0, random_state) = next;
    ctx->r2 = next;
}

// physics_count_sample(): counts physics samples.
extern "C" void physics_count_sample(uint8_t* rdram, recomp_context* ctx) { MEM_W(0, samples) = MEM_W(0, samples) + 1; }
