#include "game_netplay.h"
#include "atomic_file.h"
#include "car_dynamics.h"
#include "game_camera_modern.h"
#include "game_car.h"
#include "game_career_object.h"
#include "game_driving.h"
#include "game_laps.h"
#include "game_race_config.h"
#include "game_scenario.h"
#include "game_vfx.h"
#include "guest_context.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"
#include "haptics_telemetry.h"
#include "json/json.hpp"
#include "log.h"
#include "netplay.h"
#include "perf_metrics.h"
#include "race_display.h"
#include "race_hub.h"
#include "race_rules.h"
#include "race_telemetry.h"
#include "race_timebase.h"
#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <optional>

extern "C" {
void car_construct(uint8_t*, recomp_context*); // car: a new one
void career_track_course(uint8_t*, recomp_context*); // track: its course
void career_track_layout(uint8_t*, recomp_context*); // track: its layout
void career_track_direction(uint8_t*, recomp_context*); // track: whether it runs in reverse
void input_remove_hidden_actions(uint8_t*, recomp_context*); // snapshot: removes the presses that were taken
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: takes a press, 0 when there is none
void race_car_has_finished(uint8_t*, recomp_context*); // car: whether it finished
void race_leave(uint8_t*, recomp_context*); // asks to leave
void scene_apply_layout(uint8_t*, recomp_context*); // view layout: apply
}

namespace wdc::netrace {
namespace {
using career::RaceSetup;
using guest::address, guest::load_float, guest::store_float;
using layout::Car, layout::PadRecord, layout::Vec3, layout::Wheel;
namespace np = netplay;
namespace physics = dynamics;

constexpr uint32_t throttle_action = 0x10000, reverse_action = 0x20000, brake_action = 0x40000, up_action = 0x100000, down_action = 0x200000;
constexpr uint32_t accept_button = 0x10, start_button = 0x4000, leave_buttons = 0xC030;
constexpr uint32_t ticks_to_finish = 60 * np::ticks_per_second; // after the first person
constexpr double results_stay = 30;
constexpr double shift_kept = 0.80;           // for each sample: a tenth is left after a third of a second
constexpr uint32_t word_bytes = 4;
// The loader's first allocations, at the end of the heap: what a frame is drawn from.
constexpr uint32_t command_arena_bytes = 0x40000, packet_arena_bytes = 0x3C000, shared_arena_bytes = 0x8000; // src/game_race_load.cpp
constexpr uint32_t frame_arena_bytes = command_arena_bytes + packet_arena_bytes + shared_arena_bytes;

// What one step changes and the next one needs: of each car, and of the race. Left out
// is what belongs to one player's picture: tire marks, smoke, glow, lamps' timers, shadows,
// sounds and display lists. WDC_NET_TEST=repeat=N finds what is missing here.
struct Range { int from, to; };
constexpr Range car_ranges[] = {
    {Car::forward, Car::wheels}, {Car::braking, Car::brake_glow}, {Car::reversing, Car::palettes},
    {Car::lap, Car::hidden}, {Car::random, Car::bytes},
};
constexpr int wheel_pose = layout::Matrix::bytes;
struct Words { uint32_t address; uint32_t bytes; };
constexpr uint32_t outline_points = 9, outline_point_bytes = 8; // float32[2] each
constexpr uint32_t standings_bytes = 0x64; // of globals::race_standings
constexpr uint32_t contact_outlines_bytes = globals::car_contact_clipped.address - globals::car_contact_outline.address + outline_points * outline_point_bytes;
constexpr Words global_ranges[] = {
    {globals::race_standings.address, standings_bytes}, {globals::countdown_seconds_left.address, word_bytes}, {globals::cars_held.address, word_bytes},
    {globals::driver_samples.address, globals::driver_samples_last.address - globals::driver_samples.address + word_bytes},
    {globals::race_steps.address, word_bytes}, {globals::race_sample_count.address, word_bytes},
    // Two outlines. Clipping one with no points left still reads its first, from an
    // earlier contact (car_outline_clip, src/game_car_contact.cpp).
    {globals::car_contact_outline.address, contact_outlines_bytes},
};
constexpr uint32_t snapshot_bytes = [] {
    uint32_t bytes = physics::wheels * wheel_pose;
    for (const auto& range : car_ranges) bytes += uint32_t(range.to - range.from);
    bytes *= most_cars;
    for (const auto& words : global_ranges) bytes += words.bytes;
    return bytes;
}();
// What tells two races apart: no guest addresses, and small enough for every second.
constexpr Range checked_ranges[] = {
    {Car::forward, Car::old_body}, {Car::world_velocity, Car::road_piece}, {Car::lap, Car::gate_behind}, {Car::lap_times, Car::computer_drives + int(word_bytes)},
    {Car::random, Car::physics + physics::damping}, // the state, the wheels' angles, the axles and the springs
    {Car::physics + physics::gear, Car::physics + physics::neutral_ratio}, {Car::physics + physics::engine_speed, Car::bytes},
};

struct Result {
    int32_t place = 0;
    float seconds = 0, best_lap = 0, behind = 0;
    int32_t laps = 0;
    uint32_t finished = 0, left = 0;
};
// Simulation that is not in guest memory. Kept with every snapshot.
struct HostState {
    int32_t random = 0;             // the simulation's own numbers: pictures take from the game's
    uint32_t hidden[most_cars]{};   // presses that were taken, as in PadRecord
    uint32_t first_finish = np::never, over = np::never; // ticks
    uint32_t left = 0;              // cars whose drivers went away before the finish
    Result results[most_cars];      // from `over` on
};

struct Test {
    int cars = 0;                   // this many people without a network, all driven by the autopilot
    int repeat = 0;                 // after every tick, go back so many, repeat them and compare
    bool drive = false;             // the autopilot drives the own car
    bool quit = false;              // the program ends with the results
    std::filesystem::path trace;
    bool any() const { return cars != 0 || repeat != 0 || drive || quit || !trace.empty(); }
} test;

using Clock = std::chrono::steady_clock;
double milliseconds_since(Clock::time_point start) { return std::chrono::duration<double, std::milli>(Clock::now() - start).count(); }

std::mutex status_mutex;
Status shared_status;
std::atomic<bool> leave_asked{};

class Online final : public np::Simulation {
public:
    // The race that was announced, and who is who.
    np::Lobby lobby;
    int own_seat = 0;
    int cars = 0;
    std::array<int, most_cars> seat_of{};  // by car, -1 for the computer
    std::array<int, most_cars> car_of{};   // by seat, -1 without one
    std::array<std::string, most_cars> names;
    std::array<int, most_cars> models{};
    std::array<assists::Tuning, most_cars> driving{};
    std::array<tuning::Setup, most_cars> setups{};

    np::Rollback rollback;
    bool told_loaded = false, running = false, told_left = false, filed = false, tested = false, alone = false;
    np::Presses presses;
    double filed_at = 0;

    // Valid during a call of respond().
    uint8_t* rdram = nullptr;
    const guest::Frame* frame = nullptr;
    HostState state;

    // Measured, for the log and the tests.
    uint64_t corrections = 0, steps_again = 0, saves = 0;
    uint32_t longest = 0;
    double save_ms = 0, load_ms = 0, step_ms = 0, correct_ms = 0, worst_ms = 0;
    uint64_t steps = 0, mismatches = 0;
    std::array<float, most_cars> fastest{}, hardest{}; // tests: m/s, and contact with another car
    std::array<int, most_cars> leftmost{}, rightmost{}; // tests: stick units

    void begin(const np::Lobby& announced, int seat);
    void reset_simulation();

    void save(int place) override;
    void load(int place) override;
    void step(uint32_t tick, const np::Step& step) override;
    uint32_t checksum() override;
    void settled(uint32_t tick, uint32_t sum) override;

    bool network() const { return test.cars == 0; }
    uint32_t over_at() const { return state.over; }
    void repeat();                  // test.repeat
    void close_trace() { trace_.close(); }

private:
    struct Snapshot {
        std::vector<uint8_t> bytes;
        HostState state;
    };
    template <typename Use> void each_range(Use use) const;
    void finish(uint32_t tick, const np::Step& step);
    // For tests: from behind the eighth car to the end of what a race has loaded.
    // No step may write there.
    uint32_t guard_from() const { return globals::cars.address + most_cars * Car::bytes; }
    uint32_t guard_end() const { return uint32_t(globals::heap_end(rdram)) - frame_arena_bytes; }
    void guard(uint32_t tick);

    std::array<Snapshot, np::window + 1> snapshots_;
    std::array<np::Step, 64> history_; // for repeat()
    std::ofstream trace_;
    std::vector<uint8_t> memory_, guarded_;
};
Online online;
std::optional<np::Lobby> claimed;   // announced, not yet loaded
int claimed_seat = 0;
uint32_t last_race = 0;             // the last one claimed
bool test_race_taken = false;

uint8_t* at(uint8_t* rdram, uint32_t where) { return rdram + (where - guest::ram); }

// The extras of a driver: aids and setup, as src/netplay_protocol.h carries them for the
// other players. Everything from the network goes through the same limits as the settings.
constexpr uint8_t extras_version = 1;
constexpr size_t aids_bytes = 9;
void put16(std::vector<uint8_t>& out, int value) {
    out.push_back(uint8_t(value));
    out.push_back(uint8_t(value >> 8));
}
int get16(const uint8_t* from) { return int16_t(uint16_t(from[0] | from[1] << 8)); }

std::vector<uint8_t> extras(int car, const np::Settings& settings) {
    const auto aids = race_rules::configured();
    std::vector<uint8_t> out{extras_version, uint8_t(aids.abs), uint8_t(aids.traction), uint8_t(aids.stability), uint8_t(aids.handling)};
    put16(out, int(std::lround(aids.linearity * 1000)));
    put16(out, int(std::lround(aids.speed_sensitivity * 1000)));
    if (!settings.setups) return out;
    const auto setup = tuning::setup_for(car, hub::course(settings.track).value_or(hub::Course{}).venue);
    if (setup.stock()) return out;
    for (const auto& setting : tuning::settings()) put16(out, setting.of(setup));
    return out;
}
void read_extras(const np::Driver& driver, bool with_setup, assists::Tuning& aids, tuning::Setup& setup) {
    const auto& in = driver.extras;
    const auto settings = tuning::settings();
    aids = {};
    setup = {};
    if (in.size() < aids_bytes || in[0] != extras_version) return;
    aids.abs = assists::Level(in[1]);
    aids.traction = assists::Level(in[2]);
    aids.stability = assists::Level(in[3]);
    aids.handling = assists::Handling(in[4]);
    aids.linearity = float(get16(&in[5])) * 0.001f;
    aids.speed_sensitivity = float(get16(&in[7])) * 0.001f;
    aids = assists::normalize(aids);
    if (!with_setup || in.size() != aids_bytes + settings.size() * 2) return;
    for (size_t i = 0; i < settings.size(); ++i) settings[i].of(setup) = get16(&in[aids_bytes + i * 2]);
    setup = tuning::normalize(setup);
}

// The same on every computer, from the seed that the host drew.
struct Shuffler {
    uint32_t state;
    uint32_t next(uint32_t below) {
        state = state * 1664525u + 1013904223u;
        return uint32_t(uint64_t(state) * below >> 32);
    }
};

void Online::begin(const np::Lobby& announced, int seat) {
    *this = Online();
    lobby = announced;
    own_seat = seat;
    seat_of.fill(-1);
    car_of.fill(-1);
    for (int i = 0; i < np::max_players; ++i) {
        if (!(lobby.roster >> i & 1)) continue;
        const auto& driver = lobby.seats[size_t(i)].driver;
        car_of[size_t(i)] = cars;
        seat_of[size_t(cars)] = i;
        names[size_t(cars)] = driver.name;
        models[size_t(cars)] = driver.car;
        read_extras(driver, lobby.settings.setups, driving[size_t(cars)], setups[size_t(cars)]);
        ++cars;
    }
}

// Cars for the free places, from those that the arcade race would put against the
// first driver: models as fast and faster, of this race's class and not twice.
void choose_computers(uint8_t* rdram) {
    if (!online.lobby.settings.computers) return;
    constexpr int models = np::car_count, last_common = 32; // the two after it are the secret ones
    const auto model_at = [&](int rank) { return int(AT_W(ADD32(globals::car_pace_order, (rank % models) * 4))); };
    const gpr row = address(globals::arcade_car_rows.address + uint32_t(online.models[0]) * career::arcade_row_bytes);
    const int first = std::clamp(int(MEM_H(career::arcade_lineup, row)), 0, models - 1);
    for (int pass = 0; pass < 2 && online.cars < most_cars; ++pass) { // a class may have too few models
        for (int i = 0; i < models && online.cars < most_cars; ++i) {
            const int model = model_at(first + i);
            if (model < 0 || model > last_common || !np::allowed(online.lobby.settings.car_class, model)) continue;
            const auto end = online.models.begin() + online.cars;
            if (pass == 0 && std::find(online.models.begin(), end, model) != end) continue;
            online.models[size_t(online.cars++)] = model;
        }
    }
}

bool wanted() {
    if (test.cars != 0) {
        if (test_race_taken) return false;
        test_race_taken = true;
        np::Lobby lobby;
        const auto choices = np::service().choices();
        lobby.settings = choices.race;
        lobby.race = lobby.seed = 1;
        for (int i = 0; i < test.cars; ++i) {
            lobby.roster |= uint8_t(1 << i);
            auto& driver = lobby.seats[size_t(i)].driver;
            driver = {"Driver " + std::to_string(i + 1), uint8_t((choices.car + i) % np::car_count), 0, choices.manual, {}};
        }
        claimed = lobby;
        claimed_seat = 0;
        return true;
    }
    return np::service().with([](np::Session& session) {
        const auto& lobby = session.lobby();
        if (session.state() != np::Session::State::Open || lobby.phase != np::Phase::Loading || lobby.race == last_race ||
            session.race() != lobby.race || !(lobby.roster >> session.seat() & 1)) return false;
        claimed = lobby;
        claimed_seat = session.seat();
        last_race = lobby.race;
        if (close_page) close_page();
        return true;
    });
}
bool expected() {
    return test.cars != 0 || np::service().with([](np::Session& session) { return session.state() != np::Session::State::Idle; });
}

// Instead of career_setup_quick_race (src/game_race_setup.cpp): fills globals::next_race,
// whose fields are in RaceSetup, before the loader reads it. An arcade race in the
// ROM's terms, with one view. The career and its saves are only read.
void prepare(uint8_t* rdram, const recomp_context& ctx) {
    if (!claimed) return;
    online.begin(*claimed, claimed_seat);
    claimed.reset();
    choose_computers(rdram);
    const auto& settings = online.lobby.settings;
    const int own = online.car_of[size_t(online.own_seat)];

    race.active = true;
    race.own = own;
    race.people = race.manual = 0;
    race.weather = settings.weather;
    race.contact = settings.contact;
    for (int i = 0; i < online.cars; ++i) {
        const int seat = online.seat_of[size_t(i)];
        if (seat < 0) continue;
        race.people |= uint8_t(1 << i);
        if (online.lobby.seats[size_t(seat)].driver.manual) race.manual |= uint8_t(1 << i);
    }

    recomp_context call;
    wdc::copy_guest_context(call, ctx);
    const guest::Frame frame(rdram, &call, 0x20);
    const auto set = [&](int field, int32_t value) { MEM_W(field, globals::next_race) = value; };
    for (int field = 0; field < RaceSetup::bytes; field += 4) set(field, 0);
    const gpr track = career::track(globals::career, settings.track - 1);
    set(RaceSetup::humans, 1);
    set(RaceSetup::cars, online.cars);
    set(RaceSetup::mode, career::Arcade);
    set(RaceSetup::course, int32_t(frame.call(career_track_course, track)));
    set(RaceSetup::layout, int32_t(frame.call(career_track_layout, track)));
    set(RaceSetup::reversed, int32_t(frame.call(career_track_direction, track)));
    set(RaceSetup::mirrored, settings.mirrored);
    set(RaceSetup::laps, settings.laps);
    std::array<int, most_cars> slots{};
    for (int i = 0; i < online.cars; ++i) slots[size_t(i)] = i;
    Shuffler shuffler{online.lobby.seed};
    for (int i = online.cars - 1; i > 0; --i) std::swap(slots[size_t(i)], slots[shuffler.next(uint32_t(i) + 1)]);
    for (int i = 0; i < online.cars; ++i) {
        const int seat = online.seat_of[size_t(i)];
        set(RaceSetup::models + i * 4, online.models[size_t(i)]);
        set(RaceSetup::paints + i * 4, seat < 0 ? 0 : std::min<int>(online.lobby.seats[size_t(seat)].driver.paint, 2));
        set(RaceSetup::slots + i * 4, slots[size_t(i)]);
    }
    // The computers' pace for the first driver's car, as in an arcade race.
    const int column = std::clamp(int(laps::profile_column(settings.laps)), 2, 5) - 2;
    const gpr row = address(globals::arcade_car_rows.address + uint32_t(online.models[0]) * career::arcade_row_bytes);
    const int32_t pace = MEM_H(career::arcade_pace + column * career::arcade_column_bytes, row);
    set(RaceSetup::event, pace / 6);
    set(RaceSetup::round, pace % 6);

    // What an earlier race left behind is not the same everywhere.
    std::memset(at(rdram, globals::cars.address), 0, most_cars * Car::bytes);
    for (int i = 0; i < most_cars; ++i) frame.call(car_construct, car::object(i));
    std::memset(at(rdram, globals::car_contact_outline.address), 0, contact_outlines_bytes);
    globals::race_sample_count(rdram) = 0;
    globals::driver_samples(rdram) = 0;
    globals::driver_samples_last(rdram) = 0;
    log(LogLevel::Info, "[wdc:net] loading race %u: track=%d laps=%d cars=%d people=%02x own=%d\n", online.lobby.race, int(settings.track), int(settings.laps), online.cars, unsigned(race.people), own);
}
void latch_rules() { race_rules::begin_online(online.lobby.settings.pace, race_config::rains(online.lobby.settings.weather), online.driving, online.setups); }

template <typename Use> void Online::each_range(Use use) const {
    for (int i = 0; i < cars; ++i) {
        const uint32_t car = globals::cars.address + uint32_t(i) * Car::bytes;
        for (const auto& range : car_ranges) use(car + uint32_t(range.from), uint32_t(range.to - range.from));
        for (int wheel = 0; wheel < physics::wheels; ++wheel) use(car + uint32_t(Car::wheels + wheel * Wheel::bytes), uint32_t(wheel_pose));
    }
    for (const auto& words : global_ranges) use(words.address, words.bytes);
}
void Online::save(int place) {
    const auto start = Clock::now();
    auto& snapshot = snapshots_[size_t(place)];
    snapshot.bytes.resize(snapshot_bytes);
    uint8_t* to = snapshot.bytes.data();
    each_range([&](uint32_t from, uint32_t bytes) {
        std::memcpy(to, at(rdram, from), bytes);
        to += bytes;
    });
    snapshot.state = state;
    save_ms += milliseconds_since(start);
    ++saves;
}
void Online::load(int place) {
    const auto start = Clock::now();
    const auto& snapshot = snapshots_[size_t(place)];
    const uint8_t* from = snapshot.bytes.data();
    each_range([&](uint32_t to, uint32_t bytes) {
        std::memcpy(at(rdram, to), from, bytes);
        from += bytes;
    });
    state = snapshot.state;
    load_ms += milliseconds_since(start);
}

// Everything random or left over that a step might see is the same before each one.
void Online::reset_simulation() {
    // Below the caller's frame. A driver reads a byte there that no step writes first
    // (src/game_drivers.cpp, choose_offset).
    constexpr uint32_t depth = 0x1000;
    const uint32_t sp = uint32_t(frame->context()->r29);
    wdc_require_guest_range(sp - depth, depth);
    std::memset(at(rdram, sp - depth), 0, depth);
    store_float(rdram, globals::current_snapshot, timebase::snapshot_seconds, tick_seconds);
    AT_W(address(timebase::sample_seconds)) = int32_t(guest::word(tick_seconds));
}

void Online::step(uint32_t tick, const np::Step& step) {
    const auto start = Clock::now();
    history_[tick % history_.size()] = step;
    reset_simulation();
    if (test.repeat != 0 && !step.again) guarded_.assign(at(rdram, guard_from()), at(rdram, guard_end()));
    const int32_t picture_random = globals::random_seed(rdram);
    globals::random_seed(rdram) = tick == 0 ? picture_random : state.random;
    if (tick == 0) globals::random_seed(rdram) = int32_t(lobby.seed & 0x07FFFFFF) | 1;

    Control controls[most_cars];
    for (int i = 0; i < cars; ++i) {
        const int seat = seat_of[size_t(i)];
        if (seat < 0) continue;
        auto& control = controls[i];
        const auto& input = step.inputs[size_t(seat)];
        control.person = (step.people >> seat & 1) != 0;
        control.taken_over = (step.leaving >> seat & 1) != 0;
        if (control.taken_over) state.left |= 1u << i;
        if (!control.person) continue;
        control.steering = input.steering;
        control.throttle = float(input.throttle) * (1.0f / 255.0f);
        control.brake = float(input.brake) * (1.0f / 255.0f);
        control.actions = (input.throttle ? throttle_action : 0) | (input.brake ? brake_action : 0) |
            (input.buttons & np::Button::Reverse ? reverse_action : 0) | (input.buttons & np::Button::ShiftUp ? up_action : 0) |
            (input.buttons & np::Button::ShiftDown ? down_action : 0);
        control.hidden = state.hidden[i];
    }
    step_countdown(rdram);
    globals::race_steps(rdram) = globals::race_steps(rdram) + 1;
    vfx::muted = step.again; // the effects have seen this tick
    simulate(rdram, *frame, controls);
    vfx::muted = false;
    for (int i = 0; i < cars; ++i) state.hidden[i] = controls[i].hidden;
    if (test.any() && !step.again)
        for (int i = 0; i < cars; ++i) {
            fastest[size_t(i)] = std::max(fastest[size_t(i)], load_float(rdram, car::object(i), Car::speed));
            hardest[size_t(i)] = std::max(hardest[size_t(i)], load_float(rdram, car::object(i), Car::scrape));
            leftmost[size_t(i)] = std::min(leftmost[size_t(i)], int(controls[i].steering));
            rightmost[size_t(i)] = std::max(rightmost[size_t(i)], int(controls[i].steering));
        }
    state.random = globals::random_seed(rdram);
    globals::random_seed(rdram) = picture_random;
    finish(tick, step);
    if (test.repeat != 0 && !step.again) guard(tick);
    step_ms += milliseconds_since(start);
    ++steps;
}

// The race is over when nobody is left who could still finish, or some time after the
// first person did. Part of the simulation, so that everybody gets the same results.
void Online::finish(uint32_t tick, const np::Step& step) {
    if (state.over != np::never) return;
    bool driving = false, any = false;
    const auto has_finished = [&](int i) { return frame->call(race_car_has_finished, car::object(i)) != 0; };
    for (int i = 0; i < cars; ++i) {
        const int seat = seat_of[size_t(i)];
        if (seat < 0 || !(step.people >> seat & 1)) continue;
        any = true;
        if (has_finished(i)) { if (state.first_finish == np::never) state.first_finish = tick; }
        else driving = true;
    }
    if (any && driving && (state.first_finish == np::never || tick - state.first_finish < ticks_to_finish)) return;
    state.over = tick;
    const float leader = load_float(rdram, int32_t(AT_W(globals::race_standings)), Car::distance);
    for (int i = 0; i < cars; ++i) {
        const gpr car = car::object(i);
        auto& result = state.results[i];
        result.place = MEM_W(Car::place, car);
        result.seconds = load_float(rdram, car, Car::race_time);
        result.best_lap = load_float(rdram, car, Car::best_lap);
        result.laps = MEM_W(Car::lap, car);
        result.finished = has_finished(i);
        result.left = state.left >> i & 1;
        result.behind = result.finished ? 0 : std::max(leader - load_float(rdram, car, Car::distance), 0.0f);
    }
}

// FNV-1a over words. Guest memory is word-swapped, which is the same everywhere.
uint32_t Online::checksum() {
    uint32_t sum = 2166136261u;
    const auto add = [&](uint32_t value) { sum = (sum ^ value) * 16777619u; };
    for (int i = 0; i < cars; ++i)
        for (const auto& range : checked_ranges)
            for (int field = range.from; field < range.to; field += int(word_bytes)) {
                uint32_t value;
                std::memcpy(&value, at(rdram, globals::cars.address + uint32_t(i) * Car::bytes + uint32_t(field)), word_bytes);
                add(value);
            }
    add(uint32_t(state.random));
    add(state.first_finish);
    add(state.over);
    add(uint32_t(globals::race_steps(rdram)));
    return sum;
}
void Online::settled(uint32_t tick, uint32_t sum) {
    if (!test.trace.empty()) {
        if (!trace_.is_open()) trace_.open(test.trace / "steps.txt");
        trace_ << tick << ' ' << std::hex << sum << std::dec << '\n';
    }
    if (network()) np::service().with([&](np::Session& session) { session.check(np::now(), tick, sum); });
}

void Online::guard(uint32_t tick) {
    for (uint32_t i = 0; i < guarded_.size(); i += word_bytes) {
        if (std::memcmp(at(rdram, guard_from()) + i, &guarded_[i], word_bytes) == 0) continue;
        if (++mismatches < 40) log(LogLevel::Error, "[wdc:net] tick %u wrote to %08x, outside the cars\n", tick, guard_from() + i);
    }
}

// Fields of a car that a step writes for the picture and that no step reads.
bool of_picture(int field) {
    if (field == Car::paint_version) return true; // counts the switching of the lamps
    const int wheel = field - Car::wheels;
    return wheel >= 0 && wheel < physics::wheels * Wheel::bytes && wheel % Wheel::bytes == Wheel::slide_strength;
}

// For tests. Goes back, repeats the ticks with the same inputs and compares guest
// memory with what it was: the program's variables, cars, track and all else in the
// heap. Not what draws a frame and what follows it, where the RSP and the sound
// thread write at any time, and not the stack, where each step starts from zeros.
void Online::repeat() {
    const uint32_t now = rollback.tick(), back = uint32_t(test.repeat);
    if (test.repeat == 0 || now <= back) return;
    const uint32_t sp = uint32_t(frame->context()->r29);
    const uint32_t compared = uint32_t(globals::heap_end(rdram)) - frame_arena_bytes - guest::ram;
    memory_.assign(rdram, rdram + compared);
    const HostState before = state;
    load(int((now - back) % (np::window + 1)));
    for (uint32_t tick = now - back; tick < now; ++tick) {
        np::Step step = history_[tick % history_.size()];
        step.again = true;
        this->step(tick, step);
    }
    int shown = 0;
    for (uint32_t i = 0; i < compared; i += word_bytes) {
        if (std::memcmp(rdram + i, &memory_[i], word_bytes) == 0) continue;
        const uint32_t where = guest::ram + i;
        if (where < sp + 0x20 && where >= sp - 0x1000) continue; // the stack
        const uint32_t car = where - globals::cars.address;
        if (car < most_cars * Car::bytes && of_picture(int(car % Car::bytes))) continue;
        ++mismatches;
        uint32_t was, is;
        std::memcpy(&was, &memory_[i], word_bytes);
        std::memcpy(&is, rdram + i, word_bytes);
        std::memcpy(rdram + i, &was, word_bytes);
        if (shown++ < 12 && mismatches < 200)
            log(LogLevel::Error, "[wdc:net] tick %u repeated: %08x (car %u +%x) was %08x, is %08x\n", now, where, car < most_cars * Car::bytes ? car / Car::bytes : 99, car % Car::bytes, was, is);
    }
    if (std::memcmp(&before, &state, sizeof(state)) != 0) ++mismatches;
    state = before;
}

// The own controls of this sample, from the first pad's record in globals::current_snapshot.
np::Input own_input(uint8_t* rdram) {
    const gpr record = globals::current_snapshot;
    uint32_t actions = MEM_W(PadRecord::actions, record);
    int steering = MEM_B(PadRecord::raw_steering, record);
    float throttle = actions & throttle_action ? driving::throttle(rdram, record, 1.0f) : 0.0f;
    float front = 1, rear = 1;                   // scale_brakes keeps the least torque of 20
    if (actions & brake_action) driving::scale_brakes(rdram, record, front, rear);
    float brake = actions & brake_action ? rear : 0.0f;
    if (test.drive || test.cars != 0) {
        if (const auto hands = scenario::controls_for(rdram, race.own)) {
            steering = hands->steering;
            actions = hands->actions;
            throttle = actions & throttle_action ? 1.0f : 0.0f;
            brake = actions & brake_action ? 1.0f : 0.0f;
        }
    }
    const auto share = [](float value) { return value > 0 ? uint8_t(std::clamp(int(std::lround(value * 255)), 1, 255)) : uint8_t(0); };
    np::Input input;
    input.steering = int8_t(std::clamp(steering, -127, 127));
    input.throttle = share(throttle);
    input.brake = share(brake);
    input.buttons = uint8_t((actions & reverse_action ? np::Button::Reverse : 0) | (actions & up_action ? np::Button::ShiftUp : 0) |
        (actions & down_action ? np::Button::ShiftDown : 0));
    return input;
}

// Where the cars were shown, so that a correction does not make them jump.
struct Place { double at[3]; double heading; };
Place place_of(uint8_t* rdram, int number) {
    const gpr car = car::object(number);
    const auto real = [&](int field) { return double(load_float(rdram, car, field)); };
    return {{real(Car::position), real(Car::position + Vec3::y), real(Car::position + Vec3::z)}, std::atan2(real(Car::forward + Vec3::y), real(Car::forward))};
}
void correct(uint8_t* rdram) {
    Place before[most_cars];
    for (int i = 0; i < online.cars; ++i) before[i] = place_of(rdram, i);
    const auto start = Clock::now();
    const uint32_t again = online.rollback.correct(online);
    if (again == 0) return;
    const double took = milliseconds_since(start);
    online.correct_ms += took;
    online.worst_ms = std::max(online.worst_ms, took);
    online.longest = std::max(online.longest, again);
    online.steps_again += again;
    ++online.corrections;
    for (int i = 0; i < online.cars; ++i) {
        const Place now = place_of(rdram, i);
        const double by[] = {before[i].at[0] - now.at[0], before[i].at[1] - now.at[1], before[i].at[2] - now.at[2]};
        if (by[0] != 0 || by[1] != 0 || by[2] != 0 || before[i].heading != now.heading) race_display::motion().shift(uint32_t(i), by, before[i].heading - now.heading);
    }
}

void publish_status(uint8_t* rdram, double now) {
    Status status;
    status.active = true;
    status.waiting = !online.running;
    status.over = online.filed;
    status.leaving = globals::race_leaving(rdram) != 0;
    status.laps = online.lobby.settings.laps;
    if (online.filed) status.leaves_in = std::max(results_stay - (now - online.filed_at), 0.0);
    else if (online.state.first_finish != np::never && online.state.over == np::never)
        status.closes_in = std::max(double(ticks_to_finish) - double(online.rollback.tick() - online.state.first_finish), 0.0) / np::ticks_per_second;
    const guest::Frame& frame = *online.frame;
    const int finishers = [&] {
        int count = 0;
        for (int i = 0; i < online.cars; ++i) count += frame.call(race_car_has_finished, car::object(i)) != 0;
        return count;
    }();
    const float leader = load_float(rdram, int32_t(AT_W(globals::race_standings)), Car::distance);
    for (int i = 0; i < online.cars; ++i) {
        const gpr car = car::object(i);
        Racer racer;
        racer.name = online.names[size_t(i)];
        racer.car = online.models[size_t(i)];
        racer.own = i == race.own;
        racer.person = person(i);
        if (online.filed) {
            const auto& result = online.state.results[i];
            racer.place = result.place;
            racer.finished = result.finished != 0;
            racer.left = result.left != 0;
            racer.seconds = result.seconds;
            racer.best_lap = result.best_lap;
            racer.behind = result.behind;
            racer.laps = result.laps;
        } else {
            racer.place = MEM_W(Car::place, car);
            racer.finished = racer.place < finishers;
            racer.left = (online.state.left >> i & 1) != 0;
            racer.seconds = load_float(rdram, car, Car::race_time);
            racer.best_lap = load_float(rdram, car, Car::best_lap);
            racer.behind = racer.finished ? 0 : std::max(leader - load_float(rdram, car, Car::distance), 0.0f);
            racer.laps = MEM_W(Car::lap, car);
        }
        status.racers.push_back(std::move(racer));
    }
    std::ranges::stable_sort(status.racers, {}, &Racer::place);
    std::lock_guard lock(status_mutex);
    shared_status = std::move(status);
}

void tell_left() {
    if (std::exchange(online.told_left, true) || !online.network()) return;
    np::service().with([](np::Session& session) { session.left(np::now(), online.lobby.race); });
}
void log_measurements() {
    const auto& o = online;
    log(LogLevel::Info, "[wdc:net] %llu steps of %.3f ms; %llu snapshots of %.4f ms; %llu corrections, %llu steps repeated, at most %u at once, %.3f ms on average, %.3f ms at most\n",
        (unsigned long long)o.steps, o.steps ? o.step_ms / double(o.steps) : 0, (unsigned long long)o.saves, o.saves ? o.save_ms / double(o.saves) : 0,
        (unsigned long long)o.corrections, (unsigned long long)o.steps_again, o.longest, o.corrections ? o.correct_ms / double(o.corrections) : 0, o.worst_ms);
}
// The results as a test reads them. Times as the bits of their float32.
void write_test_results() {
    const auto& o = online;
    nlohmann::json racers = nlohmann::json::array();
    for (int i = 0; i < o.cars; ++i) {
        const auto& result = o.state.results[i];
        racers.push_back({{"name", o.names[size_t(i)]}, {"car", o.models[size_t(i)]}, {"place", result.place}, {"seconds", result.seconds}, {"bits", std::bit_cast<uint32_t>(result.seconds)},
            {"best_lap", result.best_lap}, {"best_lap_bits", std::bit_cast<uint32_t>(result.best_lap)}, {"finished", result.finished != 0}, {"left", result.left != 0}, {"laps", result.laps},
            {"fastest", o.fastest[size_t(i)]}, {"contact", o.hardest[size_t(i)]}, {"steered", {o.leftmost[size_t(i)], o.rightmost[size_t(i)]}}});
    }
    const nlohmann::json all{{"over", o.state.over}, {"own", race.own}, {"alone", o.alone}, {"racers", racers}, {"mismatches", o.mismatches},
        {"corrections", o.corrections}, {"steps_again", o.steps_again}, {"longest", o.longest}, {"snapshot_ms", o.saves ? o.save_ms / double(o.saves) : 0},
        {"step_ms", o.steps ? o.step_ms / double(o.steps) : 0}, {"correct_ms", o.corrections ? o.correct_ms / double(o.corrections) : 0}, {"worst_ms", o.worst_ms}};
    if (!test.trace.empty() && files::replace(test.trace / "online.json", all.dump(1) + "\n")) std::_Exit(4);
}

// One input sample of the race frame (src/game_race_frame.cpp), instead of its respond().
// The pads belong to the game; the race takes them as np::Input. Several steps or
// none may follow: the session keeps this race level with the host's.
float respond(uint8_t* rdram, const guest::Frame& frame) {
    online.rdram = rdram;
    online.frame = &frame;
    const double now = np::now();
    const gpr pads = globals::current_snapshot;
    frame.call(input_remove_hidden_actions, pads);
    const bool leaving = globals::race_leaving(rdram) != 0;
    if (leaving) frame.call(input_take_press, pads, int32_t(leave_buttons));
    scenario::drive(rdram);
    frame.call(scene_apply_layout);
    look(rdram, frame);
    race_display::motion().settle(shift_kept);

    int steps = 1;
    bool gone = false;
    if (!online.network()) {
        if (!std::exchange(online.running, true)) online.rollback.begin(online.lobby.roster, online.own_seat, 0, test.trace.empty() ? np::check_interval : 1);
        for (int i = 0; i < online.cars; ++i) {
            const int seat = online.seat_of[size_t(i)];
            if (seat < 0 || seat == online.own_seat) continue;
            np::Input input;
            if (const auto hands = scenario::controls_for(rdram, i)) {
                input.steering = int8_t(hands->steering);
                input.throttle = hands->actions & throttle_action ? 255 : 0;
                input.brake = hands->actions & brake_action ? 255 : 0;
                input.buttons = hands->actions & reverse_action ? np::Button::Reverse : 0;
            }
            online.rollback.add(seat, online.rollback.tick(), input);
        }
    } else if (!online.told_left) {
        np::service().with([&](np::Session& session) {
            if (!std::exchange(online.told_loaded, true)) session.loaded(online.lobby.race);
            if (session.race() != online.lobby.race || (session.state() == np::Session::State::Idle && !session.alone())) { gone = true; return; }
            if (!online.running) {
                if (!session.running()) return;
                online.running = true;
                online.rollback.begin(online.lobby.roster, online.own_seat, session.input_delay(), test.trace.empty() ? np::check_interval : 1);
                log(LogLevel::Info, "[wdc:net] race %u starts, %u ticks of input delay\n", online.lobby.race, session.input_delay());
            }
            session.feed(online.rollback);
            steps = session.pace();
        });
    }
    if (!online.running || gone) steps = 0;

    np::Input input = online.presses.take(own_input(rdram));
    int ran = 0;
    for (; ran < steps; ++ran) {
        correct(rdram);
        if (!online.rollback.advance(online, input).ran) break;
        online.presses.used(input);
        show_countdown(rdram, frame);
        show(rdram, frame);
        if (auto* effects = vfx::listening()) effects->stepped(rdram, tick_seconds);
        camera::modern::views().sample(rdram, tick_seconds);
        telemetry::sample(rdram);
        perf::step(std::chrono::duration<double>(Clock::now().time_since_epoch()).count());
        online.repeat();
        if (!online.told_left && online.network()) np::service().with([&](np::Session& session) { session.publish(now, online.rollback); });
    }
    // The others' late inputs count even while this race waits for some.
    if (ran == 0 && online.running) correct(rdram);
    haptics::sample(rdram, ran != 0, float(ran) * tick_seconds);

    const auto pressed = [&](uint32_t buttons) { return frame.call(input_take_press, pads, int32_t(buttons)) != 0; };
    if (!online.filed && online.state.over != np::never && online.rollback.confirmed() > online.state.over) {
        online.filed = true;
        online.filed_at = now;
        online.alone = online.network() && np::service().with([](np::Session& session) { return session.alone(); });
        log(LogLevel::Info, "[wdc:net] race %u is over at tick %u\n", online.lobby.race, online.state.over);
        log_measurements();
    }
    bool leaves = leave_asked.exchange(false) || gone;
    if (online.filed) {
        leaves |= now - online.filed_at > results_stay || (now - online.filed_at > 1 && pressed(accept_button | start_button));
        // Long enough for the others to get the last inputs.
        if (test.quit && !online.tested && now - online.filed_at > 2) {
            online.tested = true;
            online.close_trace();
            write_test_results();
            np::service().close();
            log(LogLevel::Info, "[wdc:net] test finished with %llu mismatches\n", (unsigned long long)online.mismatches);
            std::fflush(nullptr);
            std::_Exit(online.mismatches == 0 ? 0 : 5);
        }
    } else if (pressed(start_button) && open_page) {
        open_page();
    }
    if (leaves && !leaving) {
        tell_left();
        frame.call(race_leave);
    }
    const int32_t level = globals::race_fade(rdram) + globals::race_fade_step(rdram);
    globals::race_fade(rdram) = std::clamp(level, 0, 0xFF);
    scenario::race_step(rdram);
    publish_status(rdram, now);
    return float(ran) * tick_seconds;
}

void ended() {
    tell_left();
    if (!online.filed) log_measurements();
    race_display::motion().forget();
    race.active = false;
    race.own = 0;
    race.people = race.manual = 0;
    race_rules::race = {};
    {
        std::lock_guard lock(status_mutex);
        shared_status = {};
    }
    if (open_page && !test.quit) open_page();
}
}

Status status() {
    std::lock_guard lock(status_mutex);
    return shared_status;
}
void leave() { leave_asked = true; }
bool testing() { return test.any(); }

void install() {
    race.wanted = wanted;
    race.expected = expected;
    race.prepare = prepare;
    race.latch_rules = latch_rules;
    race.respond = respond;
    race.ended = ended;
    np::service().extras = extras;
}

bool configure_from_environment() {
    const char* const text = std::getenv("WDC_NET_TEST");
    if (!text) return true;
    std::string_view rest = text;
    while (!rest.empty()) {
        const auto comma = rest.find(',');
        const auto item = rest.substr(0, comma);
        rest = comma == std::string_view::npos ? std::string_view{} : rest.substr(comma + 1);
        const auto equals = item.find('=');
        const auto key = item.substr(0, equals), value = equals == std::string_view::npos ? std::string_view{} : item.substr(equals + 1);
        const auto number = [&](int least, int most, int& field) {
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), field);
            return error == std::errc{} && end == value.data() + value.size() && field >= least && field <= most;
        };
        bool good = false;
        if (key == "cars") good = number(1, most_cars, test.cars);
        else if (key == "repeat") good = number(1, int(np::window), test.repeat);
        else if (key == "drive") good = test.drive = true;
        else if (key == "quit") good = test.quit = true;
        else if (key == "trace") good = !value.empty(), test.trace = value;
        if (good) continue;
        log(LogLevel::Error, "[wdc:net] invalid WDC_NET_TEST; expected cars=1..8, repeat=1..15, drive, quit, trace=DIRECTORY\n");
        return false;
    }
    return true;
}
}
