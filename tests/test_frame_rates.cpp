#undef NDEBUG
#include "guest_globals.h"
#include "car_dynamics.h"
#include "game_driving.h"
#include "game_car.h"
#include "game_framerate.h"
#include "game_hud.h"
#include "haptics_telemetry.h"
#include "game_split_screen.h"
#include "display_rate.h"
#include "game_scenario.h"
#include "race_display.h"
#include "game_photo_mode.h"
#include "game_replay_director.h"
#include "race_timebase.h"
#include "replay_director.h"
#include "replay_hooks.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstring>
#include <utility>
#include <vector>

// The same race at many display rates against the ROM's 30 fps: the start, every car,
// recordings and the rev needle. Runs the port's race frame on synthetic RDRAM, with
// test doubles for what it calls. After each step the whole race must be the stock one.
// Needs no ROM.
namespace {
using namespace wdc::guest;
namespace timebase = wdc::timebase;
namespace dynamics = wdc::dynamics;

constexpr gpr pads = globals::current_snapshot;
constexpr int practice = 8, time_attack = 5;
std::vector<uint8_t> memory(8 * 1024 * 1024);
uint8_t* const rdram = memory.data();
using wdc::render::DisplayRate;
constexpr DisplayRate stock_rate{};
constexpr DisplayRate rates[] = {{31, 1}, {50, 1}, {60000, 1001}, {60, 1}, {90, 1}, {120, 1}, {144, 1}, {240, 1}, {1000, 1}};
DisplayRate rate;       // stock_rate draws the ROM's own frames
uint64_t slot = 0;      // the picture's place in the grid of the rate
int samples_left = 0;   // for this picture
int slow = 1;           // draws only every so many pictures
uint64_t taken = 0;     // samples since the race began

int32_t get(uint32_t at) { return MEM_W(0, address(at)); }
void set(uint32_t at, int32_t value) { MEM_W(0, address(at)) = value; }
void set(uint32_t at, float value) { store_float(rdram, address(at), 0, value); }

// What the controllers say in a sample. A recorded one holds for a whole stock sample.
bool noise = false;     // the live controllers, while a recording plays
struct Controls { uint32_t actions; int8_t steering; bool operator==(const Controls&) const = default; };
Controls held(int sample, int player) {
    return {uint32_t(sample / 5 * 7 + player * 3) % 256 << 16, int8_t(sample * (player ? -3 : 2) % 80)};
}

std::vector<std::array<Controls, 2>> driven;            // what each step drove with
std::vector<float> step_lengths[2];                     // of each car's physics steps
float camera_turn = 0.0f, shown_needle = 0.0f, animated = 0.0f;
double moment = 0;                                      // of the race the picture shows, in samples
int drawings = 0;
void (*after_step)() = nullptr;

void call(recomp_func_t* function, gpr a0 = 0, gpr a1 = 0, gpr a2 = 0, gpr a3 = 0) {
    recomp_context ctx{};
    ctx.r29 = address(0x807FF000);
    ctx.r4 = a0; ctx.r5 = a1; ctx.r6 = a2; ctx.r7 = a3;
    function(rdram, &ctx);
    assert(ctx.r29 == address(0x807FF000));
}
gpr physics(gpr car) { return ADD32(car, dynamics::in_car_record); }
constexpr int physics_bytes = int(wdc::car::car_bytes) - dynamics::in_car_record, wheel_angle = 0x50;
bool in_wheel_angles(int at) { return at >= wheel_angle && at < wheel_angle + 16; }
bool in_pose(int at) { return at < 12 || (at >= dynamics::rotation && at < dynamics::rotation + 64); }
void scramble(gpr car) {
    for (int at = 0; at < physics_bytes; at += 4)
        if (!in_wheel_angles(at) && !in_pose(at)) MEM_W(at, physics(car)) = uint32_t(MEM_W(at, physics(car))) * 1664525u + 1013904223u;
}
std::vector<int32_t> words(gpr from, int bytes) {
    std::vector<int32_t> out;
    for (int at = 0; at < bytes; at += 4) out.push_back(MEM_W(at, from));
    return out;
}
void place(gpr car, int step) {
    const float turn = 0.05f * float(step), c = std::cos(turn), s = std::sin(turn);
    const float pose[16] = {c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, 1.5f * float(step), 0.25f * float(step), 2, 1};
    for (int i = 0; i < 16; ++i) store_float(rdram, physics(car), dynamics::rotation + i * 4, pose[i]);
    for (int i = 0; i < 3; ++i) store_float(rdram, physics(car), i * 4, pose[12 + i]);
}
}

extern "C" {
void race_run_frame(uint8_t*, recomp_context*); // one race frame
void hud_draw_race(uint8_t*, recomp_context*); // the race HUD
void recording_flush(uint8_t*, recomp_context*); // recorder: write out what it holds back
void recording_setup_recorder(uint8_t*, recomp_context*); // recorder, buffer, bytes, 0: use
void recording_rewind_recorder(uint8_t*, recomp_context*); // recorder: rewind
void recording_record_step(uint8_t*, recomp_context*); // recorder, pads: record a sample
void recording_reserve_length(uint8_t*, recomp_context*); // stream: leave room for the length
void recording_write_length(uint8_t*, recomp_context*); // stream: write the length
void recording_open(uint8_t*, recomp_context*); // stream: open for playback

// Takes the next input sample.
void input_take_oldest_sample(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = samples_left > 0;
    if (samples_left-- <= 0) return;
    const uint64_t length = timebase::sample_counts(1), clock = ++taken * length;
    store_float(rdram, pads, timebase::snapshot_seconds, float(double(length * 64 / 3) / 1e9));
    MEM_W(timebase::snapshot_time, pads) = int32_t(uint32_t(clock >> 32));
    MEM_W(timebase::snapshot_time + 4, pads) = int32_t(uint32_t(clock));
    for (int player = 0; player < 2; ++player) {
        const gpr pad = ADD32(pads, player * timebase::record_bytes);
        const int sample = noise ? int(taken * 37 + 11) : get(globals::race_steps.address) + 1;
        const Controls live = held(sample, player);
        MEM_W(0, pad) = live.actions | uint32_t(taken) % 4;
        MEM_B(0x26, pad) = live.steering;
        store_float(rdram, pad, 0x20, live.steering / 80.0f);
    }
}
void stick_units_to_fraction(uint8_t*, recomp_context* ctx) { ctx->f0.fl = float(int8_t(ctx->r5)) / 80.0f; }
// Looks back or not: once a step for each player. Notes what the step drives with.
void scene_look_back(uint8_t* rdram, recomp_context* ctx) {
    if (ctx->r4 != address(0x800ABE40)) return;
    std::array<Controls, 2> controls;
    for (int player = 0; player < 2; ++player) {
        const gpr pad = ADD32(pads, player * timebase::record_bytes);
        controls[player] = {uint32_t(MEM_W(0, pad)) & 0x00FF0000, int8_t(MEM_B(0x26, pad))};
        assert(load_float(rdram, pad, 0x20) == controls[player].steering / 80.0f);
        assert((MEM_W(0, pad) & 3) == int32_t(taken % 4)); // the rest stays live
    }
    driven.push_back(controls);
}
// One physics step: moves the car and changes every other word of its physics.
void car_simulate_step(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    const int which = car == wdc::car::object(1);
    step_lengths[which].push_back(load_float(rdram, globals::car_step_seconds));
    scramble(car);
    place(car, int(step_lengths[which].size()));
}
// Publishes a car's pose. Turns the wheels, and spoils the rest of its physics.
void car_store_sample_results(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    copy_words(rdram, ADD32(car, 0x14), ADD32(physics(car), dynamics::rotation), 64);
    for (int wheel = 0; wheel < 4; ++wheel) {
        const int at = wheel_angle + wheel * 4;
        store_float(rdram, physics(car), at, load_float(rdram, physics(car), at) + 0.25f);
    }
    scramble(car);
}
void car_store_pose_before_sample(uint8_t* rdram, recomp_context* ctx) { copy_words(rdram, ADD32(ctx->r4, 0x54), ADD32(ctx->r4, 0x14), 64); }
void chase_camera_turn(uint8_t*, recomp_context* ctx) { camera_turn = std::bit_cast<float>(uint32_t(ctx->r5)); }
void frame_callback_is_set(uint8_t*, recomp_context* ctx) { ctx->r2 = 1; }
void race_advance_animated_textures(uint8_t*, recomp_context* ctx) { animated += ctx->f12.fl; }
void race_draw_frame(uint8_t* rdram, recomp_context*) {
    ++drawings;
    call(hud_draw_race);
    shown_needle = load_float(rdram, address(0x800ABE40), 0x2C4 + 0x14);
}

#define NOTHING(name) void name(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
NOTHING(display_select_descriptor) NOTHING(frame_callback_set) NOTHING(retrace_wait) NOTHING(stick_as_dpad)
NOTHING(stick_curve_both_axes) NOTHING(input_take_press) NOTHING(replay_end_recording) NOTHING(replay_end_playback)
NOTHING(drivers_run_all) NOTHING(race_advance_running_clocks) NOTHING(race_update_gate_crossings) NOTHING(race_update_distance_and_gap)
NOTHING(race_update_order_and_places) NOTHING(race_complete_lap) NOTHING(race_car_has_finished) NOTHING(tire_smoke_move)
NOTHING(race_leave) NOTHING(race_move_course_objects) NOTHING(race_advance_color_cycles)
NOTHING(tire_update_marks_and_smoke) NOTHING(scene_update_cameras) NOTHING(scenes_begin_frame)
NOTHING(scene_choose_view) NOTHING(scene_apply_layout) NOTHING(chase_camera_set_distance) NOTHING(chase_camera_set_height)
NOTHING(drivetrain_apply_human_input) NOTHING(memory_fill) NOTHING(memory_copy) NOTHING(vec3_dot)
NOTHING(vec3_direction_between) NOTHING(math_table_sine) NOTHING(math_table_cosine) NOTHING(wall_window_follow_car)
NOTHING(car_contacts_resolve_all) NOTHING(course_voices_update_all) NOTHING(sound_stop_all) NOTHING(sound_queue_one_shot)
NOTHING(frame_begin_scene_list) NOTHING(frame_run_scene_list) NOTHING(frame_request_full_clears) NOTHING(frame_fill_picture)
NOTHING(frame_set_scissor) NOTHING(frame_begin_list) NOTHING(frame_submit) NOTHING(rsp_leave_idle)
NOTHING(profiler_start_span) NOTHING(profiler_open_span_color) NOTHING(profiler_return_to_color) NOTHING(input_remove_hidden_actions)
NOTHING(input_worker_end) NOTHING(sprite_sheet_load) NOTHING(hud_draw_needle) NOTHING(sprite_draw_part)
NOTHING(sprite_draw_whole) NOTHING(sprite_end_drawing) NOTHING(hud_draw_time) NOTHING(hud_text_width)
NOTHING(hud_draw_text) NOTHING(hud_draw_centered_text) NOTHING(hud_choose_view_contents) NOTHING(car_set_brake_lights)
NOTHING(car_set_brake_glow) NOTHING(car_set_reversing_lights) NOTHING(car_place_unsimulated_on_ground) NOTHING(car_measure_displacement_and_speed)
NOTHING(car_spin_unsimulated_wheels) NOTHING(car_pose_unsimulated_wheels) NOTHING(car_find_unsimulated_ground) NOTHING(car_move_along)
NOTHING(car_find_driving_line_place) NOTHING(pause_menu_handle_input) NOTHING(pause_apply_at_frame_start) NOTHING(results_handle_buttons)
NOTHING(results_update_at_frame_start) NOTHING(results_open) NOTHING(race_replay_end_early) NOTHING(sdk_rmonPrintf_empty)
NOTHING(wdc_warp_race) NOTHING(input_convert_stick) NOTHING(input_apply_hidden_actions) NOTHING(driver_start)
#undef NOTHING
}
// What the HUD needs of src/game_hud.cpp, without its display list.
bool wdc::hud::native_layout(uint8_t*) { return false; }
uint64_t wdc::hud::race_panel(uint8_t*, uint64_t panel) { return panel; }
void wdc::hud::race_begin(uint8_t*, Side) {}
void wdc::hud::race_end(uint8_t*) {}
bool wdc::hud::view_center_begin(uint8_t*, uint64_t) { return false; }
namespace wdc::camera { float width_scale() { return 1.0f; } }
void wdc::scenario::race_step(const uint8_t*) { if (after_step) after_step(); }
void wdc::scenario::drive(uint8_t*) {}
void wdc::haptics::sample(uint8_t*, bool, float) {}

// Pictures on the even grid of the rate, which src/race_clock.h decides in the game.
namespace wdc::race_display {
bool active(uint8_t*) { return rate.supported(); }
Picture next_picture(uint8_t*) {
    const double last = rate.samples_at(slot);
    const uint64_t had = rate.samples_for(slot);
    slot += uint64_t(slow);
    samples_left = int(rate.samples_for(slot) - had);
    moment = rate.samples_at(slot);
    framerate::set_picture(samples_left != 0, moment - last);
    return {unsigned(samples_left), rate.share_shown(slot)};
}
void wait(uint8_t*) { assert(!"a sample is always waiting here"); }
void remember(const uint8_t*) { assert(samples_left > 0 || director::directing); }
void release(const char*) {}
void show(double) {}
}
namespace wdc::photo {
void frame(uint8_t*, const guest::Frame&) {}
bool holds_menu() { return false; }
}

// A director in the test's hands, with the real one's clock and hooks.
namespace wdc::director {
Playhead playhead;
double speed = 1;
int single_steps = 0, run_to = -1;
bool stopped = false;
bool begin_frame(uint8_t*, const guest::Frame&) { return directing = speed != 1 || single_steps != 0 || stopped || run_to >= 0; }
Plan plan(double passed) {
    if (single_steps != 0) return {unsigned(std::exchange(single_steps, 0)), 1};
    if (stopped || run_to >= 0) return {0, 1};
    const auto step = playhead.advance(passed, speed);
    return {step.samples, step.shown};
}
bool hurries(const uint8_t*) { return int(driven.size()) < run_to; }
void respond(bool step) { holding = !step; }
void responded() { holding = false; }
}

namespace {
constexpr uint32_t seconds_left = 0x80092CC0, cars_held = 0x80092CC8, blinking = 0x80092D34;
constexpr uint32_t recorder = 0x8007DFA8, ghost = 0x8007E028, activity = 0x8007DF94;
constexpr uint32_t slow_motion = 0x8007DF98, paused = 0x8007DFA0, single_step = 0x8007DFA4;

// A race that has just loaded, with the player's car and the computer's.
void load(DisplayRate at, int mode = practice) {
    std::fill(memory.begin(), memory.end(), uint8_t(0));
    set(0x800923E4, mode);
    wdc::framerate::configure(at.supported());
    wdc::framerate::start_worker(0x8000C0D0, 1);
    rate = at;
    slot = 0;
    slow = 1;
    moment = 0;
    animated = 0;
    drawings = 0;
    after_step = nullptr;
    taken = 0;
    noise = false;
    driven.clear();
    for (auto& lengths : step_lengths) lengths.clear();
    set(globals::race_steps.address, -1);
    set(globals::samples_waiting.address, 1);
    set(0x8007E574, 2);          // views
    set(0x80080D90, 2);          // cars
    set(0x80080D94, 1);          // people
    set(0x800ABE34, 1);          // the second player's car
    set(0x8007DF40, 1);          // cars are simulated
    set(0x8007E570, int32_t(0x800ABE40)); // the scene the HUD draws, of car 0
    MEM_W(0x2E0, address(0x800ABE40)) = int32_t(wdc::car::object(0));
    set(0x8007D75C, int32_t(0x80200000)); // display descriptor
    for (int car = 0; car < 2; ++car) {
        const gpr at = wdc::car::object(car);
        for (int i = 0; i < physics_bytes; i += 4)
            if (!in_wheel_angles(i)) MEM_W(i, physics(at)) = i * 2654435761u;
        place(at, 0);
        copy_words(rdram, ADD32(at, 0x14), ADD32(physics(at), dynamics::rotation), 64);
        MEM_W(0xAC8, at) = car;  // whether the computer drives
    }
}
// One picture, or as many as the display shows for a number of input samples.
void picture() {
    samples_left = 1;
    call(race_run_frame);
}
void run(int samples) {
    if (!rate.supported()) {
        while (samples-- > 0) { picture(); ++moment; }
        return;
    }
    const uint64_t end = rate.last_slot(rate.samples_for(slot) + uint64_t(samples));
    while (slot < end) picture();
}

// The countdown: its clock, blinking and camera, and the step in which the cars go.
struct Moment { uint32_t clock; int32_t counted, held; float turn; bool operator==(const Moment&) const = default; };
std::vector<Moment> moments;
Moment countdown_now() { return {uint32_t(get(seconds_left)), get(blinking), get(cars_held), camera_turn}; }
void check_countdown(DisplayRate at) {
    static std::vector<Moment> stock;
    for (int hold_at : {-1, 40, 41}) {
        load(at);
        set(seconds_left, 7.0f);
        set(cars_held, 1);
        store_float(rdram, address(0x800DF430), 0, 3.0f); // where the camera comes from
        moments.clear();
        after_step = [] { if (get(globals::race_held.address) == 0) moments.push_back(countdown_now()); };
        run(hold_at < 0 ? 100 : hold_at);
        // Held for a while: nothing moves, whatever is drawn.
        const Moment before = countdown_now();
        const int steps = get(globals::race_steps.address);
        set(globals::race_held.address, 1);
        run(3);
        assert(countdown_now() == before && get(globals::race_steps.address) == steps);
        set(globals::race_held.address, 0);
        while (moments.size() < 220) run(1);
        moments.resize(220);
        if (stock.empty()) stock = moments;
        assert(moments == stock);
    }
    assert(stock.front().held == 1 && stock.back().held == 0 && stock.back().clock == 0);
}

// Every step of a race leaves both cars' whole records as the stock step does, and a
// second has 30 of them. The player's car takes four physics steps in each, the
// computer's one. Pictures in between, and slow ones, change nothing.
std::vector<std::vector<int32_t>> records;
void check_cars(DisplayRate at) {
    static std::vector<std::vector<int32_t>> stock;
    static std::vector<float> lengths[2];
    for (int every : {1, 7}) {
        if (!at.supported() && every != 1) continue;
        load(at);
        slow = every;
        records.clear();
        after_step = [] {
            assert(step_lengths[0].size() == records.size() / 2 * 4 + 4 && step_lengths[1].size() == records.size() / 2 + 1);
            for (int car : {0, 1}) records.push_back(words(wdc::car::object(car), wdc::car::car_bytes));
        };
        picture(); // its animations may end the last race's step
        const float animated_before = animated;
        const double shown_before = moment;
        run(210);
        assert(records.size() >= 400);
        if (at.supported()) {
            const double seconds = double(slot) * at.seconds();
            assert(std::abs(double(records.size()) / 2 - seconds * 30) <= 1);
            assert(drawings == int(slot) / every);
            // The track's own animations keep the race's time and show the picture's moment.
            assert(std::abs(animated - animated_before - (moment - shown_before) / 30) < 0.001);
        }
        records.resize(400);
        for (auto& each : step_lengths) each.resize(each.size() < 800 ? 200 : 800);
        if (stock.empty()) {
            stock = records;
            for (int i : {0, 1}) lengths[i] = step_lengths[i];
        }
        assert(records == stock && step_lengths[0] == lengths[0] && step_lengths[1] == lengths[1]);
    }
}

// Two people race: both cars take the player's four steps, whatever the rate and the layout.
void check_two_players(DisplayRate at) {
    static std::vector<std::vector<int32_t>> stock;
    for (const auto layout : {wdc::split_screen::Layout::Stacked, wdc::split_screen::Layout::SideBySide}) {
        load(at);
        wdc::split_screen::chosen = layout;
        set(0x8007E574, 4);                              // two views and their mirrors
        set(globals::scene_players.address, 2);
        set(0x80080D94, 2);                              // people
        MEM_W(0xAC8, wdc::car::object(1)) = 0;
        MEM_W(0x2E0, address(0x800AE670)) = int32_t(wdc::car::object(1));
        wdc::split_screen::begin_race(0);
        records.clear();
        after_step = [] {
            assert(step_lengths[0].size() == step_lengths[1].size());
            for (int car : {0, 1}) records.push_back(words(wdc::car::object(car), wdc::car::car_bytes));
        };
        run(210);
        assert(records.size() >= 400);
        records.resize(400);
        if (stock.empty()) stock = records;
        assert(records == stock);
    }
    wdc::split_screen::chosen = wdc::split_screen::Layout::Console;
}

constexpr int recorded_samples = 300, stream = 0x60, stream_bytes = 0x3000;
void open(uint32_t which, int players, uint32_t buffer) {
    const gpr at = address(which);
    MEM_W(0x74, at) = MEM_W(0x78, at) = players;
    call(recording_setup_recorder, at, address(buffer), stream_bytes);
    call(recording_rewind_recorder, at);
}
void finish(uint32_t which) {
    call(recording_flush, address(which));
    call(recording_write_length, address(which + stream));
}
// Until the race has taken this many steps, and no more.
void run_steps(size_t steps) {
    while (driven.size() < steps) picture();
    assert(driven.size() == steps);
}
// Records a race and returns the stream.
std::vector<int32_t> record(DisplayRate at) {
    constexpr uint32_t buffer = 0x80300000;
    load(at);
    open(recorder, 3, buffer);
    call(recording_reserve_length, address(recorder + stream));
    set(activity, 1);
    run_steps(recorded_samples);
    assert(MEM_W(0x70, address(recorder)) == recorded_samples);
    finish(recorder);
    return words(address(buffer), stream_bytes);
}
// Recordings are the same at every rate, so a replay or ghost from one plays at another.
// It gives each step its recorded controls, whatever the controllers do, and also when
// it is slowed down, paused and moved step by step.
void check_recordings(DisplayRate at) {
    static const auto tape = record(stock_rate);
    assert(record(at) == tape);
    for (bool controlled : {false, true}) {
        load(at);
        open(recorder, 3, 0x80300000);
        for (int i = 0; i < stream_bytes; i += 4) MEM_W(i, address(0x80300000)) = tape[i / 4];
        call(recording_open, address(recorder + stream));
        set(activity, 2);
        noise = true;
        for (int shown = 0; int(driven.size()) < 200; ++shown) { // samples
            if (controlled) {
                if (shown == 21) set(slow_motion, 1);
                if (shown == 60) set(paused, 1);
                if (shown == 67 || shown == 70 || shown == 71) set(single_step, 1);
                if (shown == 80) { set(paused, 0); set(slow_motion, 6); }
                if (shown == 131) set(slow_motion, 0);
            }
            const size_t before = driven.size();
            const uint64_t had = taken;
            while (taken == had) picture();
            if (controlled && shown >= 60 && shown < 80)
                assert(driven.size() - before == size_t(shown == 67 || shown == 70 || shown == 71));
        }
        for (int step = 0; step < int(driven.size()); ++step)
            for (int player = 0; player < 2; ++player) assert(driven[step][player] == held(step, player));
    }
    // A time attack records the first player while the second one's ghost plays.
    static std::vector<int32_t> lap;
    load(at, time_attack);
    // The ghost's recording: the second player's controls of 50 samples later.
    open(ghost, 2, 0x80310000);
    call(recording_reserve_length, address(ghost + stream));
    for (int sample = 0; sample < recorded_samples; ++sample) {
        const Controls controls = held(sample + 50, 1);
        MEM_W(0, ADD32(pads, timebase::record_bytes)) = controls.actions;
        MEM_B(0x26, ADD32(pads, timebase::record_bytes)) = controls.steering;
        call(recording_record_step, address(ghost), pads);
    }
    finish(ghost);
    call(recording_rewind_recorder, address(ghost));
    call(recording_open, address(ghost + stream));
    open(recorder, 1, 0x80300000);
    call(recording_reserve_length, address(recorder + stream));
    set(activity, 1);
    run_steps(200);
    for (int step = 0; step < 200; ++step)
        assert(driven[step][0] == held(step, 0) && driven[step][1] == held(step + 50, 1));
    finish(recorder);
    if (lap.empty()) lap = words(address(0x80300000), stream_bytes);
    assert(words(address(0x80300000), stream_bytes) == lap);
}

// The director plays the same recording at any speed, step by step and in one go, and
// from a kept moment again: every step drives with its own controls and ends in the same race.
void play(DisplayRate at, const std::vector<int32_t>& tape) {
    load(at);
    open(recorder, 3, 0x80300000);
    for (int i = 0; i < stream_bytes; i += 4) MEM_W(i, address(0x80300000)) = tape[i / 4];
    call(recording_open, address(recorder + stream));
    set(activity, 2);
    noise = true;
    wdc::director::playhead = {};
    records.clear();
    after_step = [] {                   // also called for a sample that is held
        if (records.size() == 2 * driven.size()) return;
        for (int car : {0, 1}) records.push_back(words(wdc::car::object(car), wdc::car::car_bytes));
    };
}
void check_director(DisplayRate at) {
    namespace director = wdc::director;
    static const auto tape = record(stock_rate);
    static std::vector<std::vector<int32_t>> stock;
    const auto controlled = [] {
        for (int step = 0; step < int(driven.size()); ++step)
            for (int player = 0; player < 2; ++player) assert(driven[step][player] == held(step, player));
    };
    for (const double speed : director::speeds) {
        play(at, tape);
        director::speed = speed;
        const uint64_t began = taken;
        const size_t steps = speed < 1 ? 40 : 200;
        while (driven.size() < steps) picture();
        // As many as the speed says, to within the pictures at both ends.
        assert(std::abs(double(taken - began) * speed - double(driven.size())) <= 2 * std::max(speed, 1.0) + 1);
        controlled();
        // Each rate and speed ends every step in the same race.
        if (stock.empty()) stock = records;
        const size_t both = std::min(stock.size(), records.size());
        assert(std::equal(records.begin(), records.begin() + std::ptrdiff_t(both), stock.begin()));
        if (records.size() > stock.size()) stock = records;
    }
    director::speed = 1;
    play(at, tape);
    run_steps(50);
    director::stopped = true;
    for (int i = 0; i < 20; ++i) picture();
    assert(driven.size() == 50);
    for (int i = 0; i < 3; ++i) { director::single_steps = 1; picture(); picture(); }
    assert(driven.size() == 53);
    director::run_to = 173;
    picture();
    assert(driven.size() == 173);
    director::run_to = -1;
    director::stopped = false;
    controlled();

    // 300 steps with a moment kept every 60, back to 120 and on to 300 again.
    play(at, tape);
    director::Keyframes moments_kept;
    struct Clocks { uint64_t taken, slot; double moment; };
    while (driven.size() < 300) {
        if (const int step = int(driven.size()); step % 60 == 0 && moments_kept.nearest(step) != step) {
            const Clocks clocks{taken, slot, moment};
            const auto* bytes = reinterpret_cast<const uint8_t*>(&clocks);
            moments_kept.add(step, memory, {bytes, sizeof(clocks)});
        }
        picture();
    }
    const auto forward = records;
    assert(forward.size() == 600 && moments_kept.size() == 5 && moments_kept.nearest(130) == 120);
    std::vector<uint8_t> image, extra;
    assert(moments_kept.restore(120, image, extra));
    std::copy(image.begin(), image.end(), memory.begin());
    Clocks clocks;
    std::memcpy(&clocks, extra.data(), sizeof(clocks));
    taken = clocks.taken, slot = clocks.slot, moment = clocks.moment;
    driven.resize(120);
    records.resize(240);
    for (int car : {0, 1}) step_lengths[car].resize(car == 0 ? 480 : 120);
    while (driven.size() < 300) picture();
    controlled();
    assert(records == forward);
    director::directing = false;
    noise = false;
}

// The rev needle moves with the picture's time, so it turns as fast as the stock one.
void check_needle(DisplayRate at) {
    static std::vector<float> stock;
    load(at);
    set(0x8007DF40, 0);       // the engine is set below
    set(0x8009B16C, 4.0f);    // the dial's sweep, and the needle's range
    set(0x8009B170, 1.0f);
    set(0x8009B174, 0.0001f);
    set(0x8009B178, 0.0625f); // its movement in a sample, back and forth
    set(0x8009B17C, 0.03125f);
    MEM_W(0x2C4 + 0x14, address(0x800ABE40)) = std::bit_cast<int32_t>(-1.0f);
    after_step = [] {
        const int step = get(globals::race_steps.address);
        store_float(rdram, wdc::car::object(0), 0x1898, step == 0 || step >= 60 ? 1000.0f : 9000.0f);
    };
    if (!at.supported()) {
        for (int sample = 0; sample < 120; ++sample) {
            picture();
            stock.push_back(shown_needle);
        }
        assert(stock[0] != stock[1] && stock[59] != stock[119]);
        return;
    }
    for (;;) {
        picture();
        const int last = int(std::ceil(moment - 1e-9)) - 1; // the sample it shows a part of
        if (last >= 119) break;
        if (last < 1) continue;
        // At full speed through the sample until it is where the stock one ends.
        const double way = stock[last] - stock[last - 1], speed = way < 0 ? 0.0625 : 0.03125;
        const double expected = stock[last - 1] + std::copysign(std::min(std::abs(way), speed * (moment - last)), way);
        // A new target counts for the whole picture, so it can be off by the turn in one.
        assert(std::abs(shown_needle - expected) <= 0.09375 * 30 * at.seconds() + 0.0001);
        if (last == 59) assert(std::abs(shown_needle - expected) < 0.0001);
    }
}
}

int main() {
    for (auto check : {check_countdown, check_cars, check_two_players, check_recordings, check_director, check_needle}) {
        check(stock_rate);
        for (const auto at : rates) check(at);
    }
}
