#include "game_scenario.h"
#include "game_career_object.h"
#include "log.h"
#include "game_vfx.h"
#include "game_visibility.h"
#include "guest_layouts.h"
#include "haptics_modern.h"
#include "perf_metrics.h"
#include "ports.h"
#include "race_telemetry.h"
#include "race_globals.h"
#include "savestate.h"
#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <locale>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace wdc::scenario {
namespace {
namespace race = wdc::render::race;
constexpr unsigned max_budget = 360000;
enum class Start { Boot, Menu, Race, Checkpoint };
// What ends a row before its polls are over.
enum Until : int { Polls, Results, Menu, Racing };
struct Run {
    unsigned end;
    uint16_t buttons;
    float x, y;
    bool drives = false; // the autopilot steers, and holds A or B
    int until = Polls;
};
// Done once the first port was read this often, in the order of the file.
struct HostEvent {
    unsigned polls;
    std::string line;
};
struct Position { double x, y, z; };
struct DistancePeriod {
    int scale;
    unsigned samples = 0;
    uint32_t min_frame_arena_gap = std::numeric_limits<uint32_t>::max();
    uint32_t min_secondary_frame_arena_gap = std::numeric_limits<uint32_t>::max();
};
struct Race {
    uint32_t course, layout, car, mode, laps;
    uint32_t last_sample = 0;
    unsigned samples = 0;
    // The pause menu holds the race, see race_held in race_timebase.h. Frames
    // that began held, and the steps taken during those and after them.
    unsigned pauses = 0, held_frames = 0, held_samples = 0, resumed_samples = 0;
    bool held = false;
    double max_displacement = 0, rival_displacement = 0; // of the first two cars, metres
    unsigned peak_visibility_list_count = 0;
    unsigned peak_visibility_filled_slots = 0;
    uint32_t min_frame_arena_gap = std::numeric_limits<uint32_t>::max();
    uint32_t min_secondary_frame_arena_gap = std::numeric_limits<uint32_t>::max();
    std::optional<Position> origin, rival_origin;
    unsigned peak_second_view_nodes = 0; // the second player's display list
    std::vector<DistancePeriod> distance_periods;
    // From the race panel's snapshots, src/race_telemetry.h. Metres, m/s, degrees.
    uint64_t last_picture = 0;
    unsigned panel_pictures = 0, mirror_pictures = 0, peak_gear = 0, map_points = 0;
    double peak_speed = 0, peak_drift = 0, least_view_angle = 180, peak_view_angle = 0;
    // Where the cars are after the last step, along the course, and the step that let them go.
    double distance = 0, rival_distance = 0;
    unsigned start_sample = 0;
    // Of the player's car, looked at after every step. Seconds for its first 150 m, 0
    // before it got there, its speed then, and the closing speed of its hardest hit against a wall.
    double launch_time = 0, launch_speed = 0, launch_from = 0, last_distance = 0, peak_wall_impact = 0;
    unsigned steps_driven = 0, path_steps = 0;
    // As the results have them, 0 before the race's end: of the player's car and of the second one.
    bool running = false; // without the results of an earlier race
    int total_ms = 0, rival_total_ms = 0, best_lap_ms = 0;
    // Checksums of where the first two cars were in each step from the start to their last lap's end.
    std::array<uint32_t, 2> path{2166136261u, 2166136261u};
    // The same for the first 20 seconds, which does not depend on when a script ends. 0 before.
    std::array<uint32_t, 2> early_path{};
    int weather = 0;
    // Looks at a held race whose cars and cameras are not as at the first one of that pause.
    unsigned held_changes = 0;
    uint32_t held_sum = 0;
    // While a recording plays: the cars that the first view turned to, a bit for each, and the
    // state after every step. A step that comes again after a rewind must end in the same one.
    uint32_t watched_cars = 0;
    std::vector<uint32_t> step_sums;
    int64_t last_summed = -1;
    unsigned repeated_steps = 0, changed_steps = 0;
    // The feedback for player 1's controller and wheel: the strongest, and the strongest while the race was held.
    haptics::Motors peak_motors;
    double peak_force = 0, held_feedback = 0;
    vfx::Counts effects;     // src/game_vfx.h
};
struct DrawDistanceChange { unsigned after_polls; int distance; };

// Initialized before runtime threads start and immutable thereafter.
std::vector<Run> runs; // of port 1, whose reads count
std::array<std::vector<Run>, ports::count> others; // of the other ports, by port; the first stays empty
unsigned max_vis;
Start start;
bool capture_window;
std::optional<DrawDistanceChange> draw_distance_change;
std::atomic<bool> started{};
std::atomic<bool> race_active{};
std::atomic<int> reached{Polls}; // where the game is, an Until
std::array<std::atomic<bool>, ports::count> autopilot{};
// A race replay starts at a sample of the race, not at a picture, so that it meets the
// same steps at every frame rate and speed of the computer.
constexpr unsigned replay_sample = 1;
std::atomic<unsigned> race_samples{};
std::atomic<unsigned> polls{}, vis{}, tasks{}, presentations{};

// The SDL thread owns delivery of the host setting.
bool draw_distance_delivered;

// The controller worker owns its cursor. The dispatcher owns observations.
std::size_t input_run;
struct Cursor { std::size_t run = 0; unsigned polls = 0; };
std::array<Cursor, ports::count> other_cursors;
unsigned menu_ticks, tail_ticks;
std::vector<HostEvent> host_events;
size_t host_done = 0;
uint32_t last_callback;
bool in_race;
std::atomic<bool> waiting_for_capture; // set by the game thread
float least_resolution = 0, peak_resolution = 0; // multipliers in use during races, 0 for none
std::vector<Race> races;

// What race_step sums up: `count` records of `stride` bytes. Left out is what drawing,
// sounds and the input worker keep there for themselves, which also differs between two
// runs of the original rate: in a car the brake light's time at +2E4, the lamps' colours
// at +444, shadow and sounds from +5E0 and display lists from +B60; in a scene the last
// picture's camera and lists up to +6F and the glows from +2D8.
struct Traced { const char* name; uint32_t address, bytes, count = 1, stride = 0; };
constexpr uint32_t car_bytes = 0x18A0, max_cars = 8;
constexpr uint32_t playing_back = 2; // of replay_activity
constexpr Traced traced[] = {
    {"pads", globals::current_snapshot.address, 0x1F0}, {"random", globals::random_seed.address, 4}, {"poses", globals::cars.address, 0x2E4, max_cars, car_bytes},
    {"places", globals::cars.address + 0x2E8, 0x158, max_cars, car_bytes}, {"controls", globals::cars.address + 0x480, 0x160, max_cars, car_bytes},
    {"clocks", globals::cars.address + 0xA10, 0x150, max_cars, car_bytes}, {"physics", globals::cars.address + 0xBA0, 0xD00, max_cars, car_bytes},
    {"cameras", globals::scenes.address + 0x70, 0x268, 4, 0x1418}, {"fade", globals::race_leaving.address, 8}};

// Cars that are not in the race and views of players who are not there keep what the last
// scene left there, which depends on how long it ran.
bool in_use(const uint8_t* rdram, const Traced& part, uint32_t record) {
    if (part.count == max_cars) return int32_t(record) < globals::race_car_count(rdram);
    return part.count == 1 || int32_t(record) < 2 * globals::scene_players(rdram); // each has a view and a mirror
}
uint32_t checksum(const uint8_t* rdram, const Traced& part, uint32_t sum = 2166136261u) {
    for (uint32_t record = 0; record < part.count; ++record)
        if (in_use(rdram, part, record))
        for (uint32_t at = 0; at < part.bytes; at += 4)
            sum = (sum ^ race::word(rdram, part.address + record * part.stride + at)) * 16777619u;
    return sum;
}
// Of the cars, or also of the cameras.
uint32_t state_of(const uint8_t* rdram, bool cameras) {
    uint32_t sum = 2166136261u;
    for (const auto& part : traced) {
        const std::string_view name = part.name;
        if (name != "pads" && name != "fade" && (cameras || name != "cameras")) sum = checksum(rdram, part, sum);
    }
    return sum;
}

bool bad_script() {
    wdc::log(wdc::LogLevel::Error, "[wdc:scenario] invalid scenario input file\n");
    return false;
}

void finish(unsigned consumed) {
    std::ofstream result("scenario-native.json");
    result.imbue(std::locale::classic());
    result << "{\"schema\":1,\"input_polls\":" << consumed
           << ",\"vis\":" << vis.load() << ",\"menu_ticks\":" << menu_ticks
           << ",\"graphics_tasks\":" << tasks.load() << ",\"presentations\":" << presentations.load()
           << ",\"races\":[";
    const char* separator = "";
    for (const auto& entry : races) {
        result << separator << "{\"course\":" << entry.course << ",\"layout\":" << entry.layout
               << ",\"car\":" << entry.car << ",\"mode\":" << entry.mode << ",\"laps\":" << entry.laps
               << ",\"samples\":" << entry.samples << ",\"displacement\":" << entry.max_displacement
               << ",\"rival_displacement\":" << entry.rival_displacement << ",\"second_view_nodes\":" << entry.peak_second_view_nodes
               << ",\"pauses\":" << entry.pauses << ",\"held_frames\":" << entry.held_frames
               << ",\"held_samples\":" << entry.held_samples << ",\"resumed_samples\":" << entry.resumed_samples
               << ",\"peak_visibility_list_count\":" << entry.peak_visibility_list_count
               << ",\"peak_visibility_filled_slots\":" << entry.peak_visibility_filled_slots
               << ",\"frame_arena_gap\":" << entry.min_frame_arena_gap
               << ",\"secondary_frame_arena_gap\":" << entry.min_secondary_frame_arena_gap
               << ",\"panel_pictures\":" << entry.panel_pictures << ",\"mirror_pictures\":" << entry.mirror_pictures
               << ",\"peak_gear\":" << entry.peak_gear << ",\"map_points\":" << entry.map_points
               << ",\"peak_speed\":" << entry.peak_speed << ",\"peak_drift\":" << entry.peak_drift
               << ",\"least_view_angle\":" << entry.least_view_angle << ",\"peak_view_angle\":" << entry.peak_view_angle
               << ",\"distance\":" << entry.distance << ",\"rival_distance\":" << entry.rival_distance
               << ",\"launch_time\":" << entry.launch_time << ",\"launch_speed\":" << entry.launch_speed << ",\"peak_wall_impact\":" << entry.peak_wall_impact << ",\"start_sample\":" << entry.start_sample << ",\"weather\":" << entry.weather
               << ",\"total_ms\":" << entry.total_ms << ",\"rival_total_ms\":" << entry.rival_total_ms << ",\"best_lap_ms\":" << entry.best_lap_ms
               << ",\"held_changes\":" << entry.held_changes << ",\"watched_cars\":" << std::popcount(entry.watched_cars)
               << ",\"repeated_steps\":" << entry.repeated_steps << ",\"changed_steps\":" << entry.changed_steps
               << ",\"path\":" << entry.path[0] << ",\"rival_path\":" << entry.path[1]
               << ",\"early_path\":" << entry.early_path[0] << ",\"rival_early_path\":" << entry.early_path[1]
               << ",\"rumble_low\":" << entry.peak_motors.low << ",\"rumble_high\":" << entry.peak_motors.high
               << ",\"rumble_left\":" << entry.peak_motors.left << ",\"rumble_right\":" << entry.peak_motors.right
               << ",\"wheel_force\":" << entry.peak_force << ",\"held_feedback\":" << entry.held_feedback
               << ",\"sparks\":" << entry.effects.sparks << ",\"wall_hits\":" << entry.effects.wall_hits << ",\"car_hits\":" << entry.effects.car_hits
               << ",\"exhaust_pops\":" << entry.effects.exhaust_pops << ",\"spray\":" << entry.effects.spray << ",\"rain_drops\":" << entry.effects.rain_drops << ",\"mod_cars\":" << entry.effects.mod_cars << ",\"mod_props\":" << entry.effects.mod_props
               << ",\"mark_strips\":" << entry.effects.mark_strips << ",\"mark_pieces\":" << entry.effects.mark_pieces
               << ",\"hottest_brake\":" << entry.effects.hottest_brake
               << ",\"draw_distance_periods\":[";
        const char* period_separator = "";
        for (const auto& period : entry.distance_periods) {
            result << period_separator << "{\"scale\":" << period.scale << ",\"samples\":" << period.samples;
            if (period.min_frame_arena_gap != std::numeric_limits<uint32_t>::max())
                result << ",\"frame_arena_gap\":" << period.min_frame_arena_gap
                       << ",\"secondary_frame_arena_gap\":" << period.min_secondary_frame_arena_gap;
            result << '}';
            period_separator = ",";
        }
        result << "]}";
        separator = ",";
    }
    const auto performance = perf::snapshot(std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count());
    result << "],\"fps\":" << performance.pictures.fps << ",\"gpu_ms\":" << performance.gpu_ms
           << ",\"steps_per_second\":" << performance.steps_per_second
           << ",\"least_resolution\":" << least_resolution << ",\"peak_resolution\":" << peak_resolution << "}\n";
    result.close();
    if (!result) {
        wdc::log(wdc::LogLevel::Error, "[wdc:scenario] could not write scenario-native.json\n");
        std::_Exit(4);
    }
    std::fflush(nullptr);
    if (!capture_window) std::_Exit(0);
    waiting_for_capture = true;
}

// Drives one car along the course's own line: to a point ahead of it, no faster than
// the bends allow. Only from the state of the race, so every run drives the same.
constexpr float full_stick = 70.0f; // where stick_units_to_fraction reaches 1
struct Hands { int steering; uint32_t actions; };     // stick units to the right, driving actions of PadRecord
struct Driver { int still = 0, backwards = 0; int32_t step = -1; } drivers[4], car_drivers[8];
Hands hands_for(const uint8_t* rdram, const telemetry::Track& track, uint32_t car, Driver& driver) {
    constexpr uint32_t accelerate = 0x10000, reverse = 0x20000, brake = 0x40000;
    const auto real = [&](uint32_t address) { return std::bit_cast<float>(race::word(rdram, address)); };
    const auto point = [&](uint32_t address) { return telemetry::Point{real(address), real(address + 4)}; };
    const auto& line = track.line;
    const size_t points = line.size();
    const auto distance = [](telemetry::Point a, telemetry::Point b) { return std::hypot(a.x - b.x, a.y - b.y); };
    const auto here = point(car + layout::Car::position), forward = point(car + layout::Car::forward);
    const float speed = real(car + layout::Car::speed), heading = std::atan2(forward.y, forward.x);

    size_t nearest = 0;
    for (size_t i = 1; i < points; ++i)
        if (distance(line[i], here) < distance(line[nearest], here)) nearest = i;
    // The line has a direction; the cars of a reversed course have the line of that course.
    const auto ahead_by = [&](float metres) {
        size_t i = nearest;
        for (size_t n = 0; n < points; ++n) {
            const size_t next = (i + 1) % points;
            const float length = distance(line[i], line[next]);
            if (metres <= length) {
                const float part = length > 0 ? metres / length : 0;
                return telemetry::Point{std::lerp(line[i].x, line[next].x, part), std::lerp(line[i].y, line[next].y, part)};
            }
            metres -= length;
            i = next;
        }
        return line[i];
    };
    float ahead, left;
    telemetry::place_from(here, heading, ahead_by(std::clamp(7.0f + speed * 0.5f, 9.0f, 32.0f)), ahead, left);
    const float angle = std::atan2(left, ahead);

    constexpr float grip = 7.0f, braking = 5.5f, gauge = 12.0f; // m/s2, m/s2, m
    float allowed = 200.0f;
    for (float metres = 0; metres < 260.0f; metres += 8.0f) {
        const auto a = ahead_by(metres), b = ahead_by(metres + gauge), c = ahead_by(metres + 2 * gauge);
        const float turn = std::abs(std::remainder(std::atan2(c.y - b.y, c.x - b.x) - std::atan2(b.y - a.y, b.x - a.x), 6.2831853f));
        const float corner = turn > 1e-3f ? std::sqrt(grip * gauge / turn) : 200.0f;
        allowed = std::min(allowed, std::sqrt(corner * corner + 2 * braking * metres));
    }

    if (driver.step % 150 == 0)
        wdc::log(wdc::LogLevel::Debug, "[wdc:scenario] driving: step=%d at %.0f,%.0f, %.0f m/s of %.0f, angle %.2f, %.1f m from the line\n",
            driver.step, here.x, here.y, speed, allowed, angle, distance(line[nearest], here));

    // Against a wall it goes back for a while, turned the other way.
    const bool held = race::word(rdram, globals::cars_held.address) != 0;
    driver.still = held || speed > 1.5f ? 0 : driver.still + 1;
    if (driver.still > 45) { driver.backwards = 50; driver.still = 0; }
    const auto stick = [&](float steering) { return int(std::lround(std::clamp(steering, -1.0f, 1.0f) * full_stick)); };
    if (driver.backwards > 0) {
        --driver.backwards;
        return {stick(angle * 2.0f), reverse | accelerate}; // the engine only pulls back with both
    }
    return {stick(-angle * 2.0f), speed > allowed + 2.0f ? brake : speed < allowed ? accelerate : 0};
}

// What the features of the port show and do, for scenarios that turn them on.
void observe_features(const uint8_t* rdram, Race& entry) {
    if (const auto s = telemetry::latest(1e9); s.number != entry.last_picture) {
        entry.last_picture = s.number;
        if (telemetry::replaces_panel.load(std::memory_order_relaxed) && s.shown) ++entry.panel_pictures;
        if (s.mirror_bottom > 0) ++entry.mirror_pictures;
        if (s.track) entry.map_points = unsigned(s.track->line.size());
        entry.peak_gear = std::max(entry.peak_gear, unsigned(std::max(s.gear, 0)));
        entry.peak_drift = std::max(entry.peak_drift, double(s.drift));
        const double angle = s.view_angle * 180.0 / 3.14159265;
        if (angle > 0 && entry.start_sample != 0) {
            entry.least_view_angle = std::min(entry.least_view_angle, angle);
            entry.peak_view_angle = std::max(entry.peak_view_angle, angle);
        }
    }
    const auto feedback = haptics::read(0);
    const auto keep = [](float& most, float now) { most = std::max(most, now); };
    keep(entry.peak_motors.low, feedback.motors.low);
    keep(entry.peak_motors.high, feedback.motors.high);
    keep(entry.peak_motors.left, feedback.motors.left);
    keep(entry.peak_motors.right, feedback.motors.right);
    entry.peak_force = std::max(entry.peak_force, std::abs(double(feedback.force.torque)));
    if (entry.held && race::word(rdram, globals::race_held.address) != 0) // held since the last look
        entry.held_feedback = std::max({entry.held_feedback, double(feedback.motors.low), double(feedback.motors.high), double(feedback.motors.left),
            double(feedback.motors.right), std::abs(double(feedback.force.torque))});
    entry.weather = int(race::word(rdram, globals::weather_number.address));
    entry.effects = vfx::counts;
    if (entry.start_sample == 0 && entry.samples > 0 && race::word(rdram, globals::cars_held.address) == 0) entry.start_sample = entry.samples;
    const unsigned cars = std::min(race::word(rdram, globals::race_car_count.address), 8u);
    for (unsigned i = 0; i < cars; ++i) {
        const double along = std::bit_cast<float>(race::word(rdram, globals::cars.address + i * layout::Car::bytes + layout::Car::distance));
        if (!std::isfinite(along)) continue;
        if (i == 0) entry.distance = along;
        else if (i == 1 || along > entry.rival_distance) entry.rival_distance = along;
    }
    if (const float used = perf::snapshot(0).resolution; used > 0) {
        least_resolution = least_resolution == 0 ? used : std::min(least_resolution, used);
        peak_resolution = std::max(peak_resolution, used);
    }
}

// Read-only USA RDRAM observations on the dispatcher before its indirect
// call at 80001D98. race_globals.h documents the word-swapped u32 globals.
// next_race is the native race setup. Its u32 first human model (+08),
// course/layout (+70/+74), lap count (+80) and mode (+84) come from career_setup_quick_race.
// With one human, roster slot zero owns the body matrix at first_car_body. Its
// aligned f32 translation (+30/+34/+38) is measured in world units. Sample
// only after the race loader, on finite positions, with a live roster.
// Ordinary race reads stay inside 8 MiB. The visibility entries use the
// host-reserved extended list documented below; no guest pointers survive the tick.
void observe_race(const uint8_t* rdram) {
    const auto sample = race::word(rdram, globals::race_steps.address);
    if (!in_race) {
        auto& entry = races.emplace_back(
            race::word(rdram, globals::next_race.address + 0x70), race::word(rdram, globals::next_race.address + 0x74),
            race::word(rdram, globals::next_race.address + 8), race::word(rdram, globals::next_race_kind.address),
            race::word(rdram, globals::next_race.address + 0x80));
        entry.last_sample = sample;
        wdc::log(wdc::LogLevel::Info, "[wdc:scenario] race course=%u layout=%u car=%u mode=%u laps=%u\n",
                     entry.course, entry.layout, entry.car, entry.mode, entry.laps);
    }
    auto& entry = races.back();
    const unsigned samples = sample >= entry.last_sample ? sample - entry.last_sample : 0;
    entry.samples += samples;
    entry.last_sample = sample;
    observe_features(rdram, entry);

    // The race frame takes over a pause or its end when it starts, after this
    // look. So the frame between two held looks ran held from start to end, and
    // the frame after the last held look may step again.
    const bool held = race::word(rdram, globals::race_held.address) != 0;
    if (held && !entry.held) ++entry.pauses;
    if (held) ++entry.held_frames;
    if (held && entry.held) entry.held_samples += samples;
    else if (entry.pauses && !held) entry.resumed_samples += samples;
    if (held) {
        const uint32_t sum = state_of(rdram, true);
        if (!entry.held) entry.held_sum = sum;
        else if (sum != entry.held_sum) ++entry.held_changes;
    }
    entry.held = held;
    if (race::word(rdram, globals::replay_activity.address) == playing_back) {
        const uint32_t car = (race::word(rdram, globals::scenes.address + layout::Scene::car) - globals::cars.address) / car_bytes;
        if (car < max_cars && globals::cars.address + car * car_bytes == race::word(rdram, globals::scenes.address + layout::Scene::car)) entry.watched_cars |= 1u << car;
    }

    // The visibility list count is game-owned at track_visible_sections. Its entries were
    // relocated to the port's Expansion Pak region; at this dispatcher
    // boundary they describe the most recently culled frame. Read both peaks
    // without retaining guest pointers. Out-of-range counts are loader noise.
    constexpr uint32_t visibility_capacity = wdc::visibility::max_track_sections;
    const auto count = race::word(rdram, globals::track_visible_sections.address);
    if (count <= visibility_capacity) {
        entry.peak_visibility_list_count = std::max<unsigned>(entry.peak_visibility_list_count, count);
        unsigned filled = 0;
        for (uint32_t index = 0; index < count; ++index)
            filled += race::word(rdram, globals::track_section_list.address + index * 4) != 0;
        entry.peak_visibility_filled_slots = std::max(entry.peak_visibility_filled_slots, filled);
    }

    // scene_commands is the ascending command cursor and scene_data the descending
    // matrix/packet cursor for the ROM's race frame arena. They move toward
    // each other within one game-owned allocation; positive space between them
    // is headroom, while zero here means a collision happened or was observed
    // after the cursors crossed. Sampled at the dispatcher boundary only.
    const uint32_t ascending = race::word(rdram, globals::scene_commands.address);
    const uint32_t descending = race::word(rdram, globals::scene_data.address);
    const uint32_t gap = descending >= ascending ? descending - ascending : 0;
    entry.min_frame_arena_gap = std::min(entry.min_frame_arena_gap, gap);

    // frame_commands/packet_cursor are the same cursor directions for the secondary
    // packet arena used by HUD and other small raw-list packets.
    const uint32_t secondary_ascending = race::word(rdram, globals::frame_commands.address);
    const uint32_t secondary_descending = race::word(rdram, globals::packet_cursor.address);
    const uint32_t secondary_gap = secondary_descending >= secondary_ascending
        ? secondary_descending - secondary_ascending : 0;
    entry.min_secondary_frame_arena_gap = std::min(entry.min_secondary_frame_arena_gap, secondary_gap);
    if (draw_distance_change) {
        const auto scale = int(wdc::visibility::distance_scale());
        if (entry.distance_periods.empty() || entry.distance_periods.back().scale != scale) {
            // The previous frame's cursors can still belong to the old setting.
            entry.distance_periods.push_back({scale});
        } else {
            auto& period = entry.distance_periods.back();
            period.samples += samples;
            period.min_frame_arena_gap = std::min(period.min_frame_arena_gap, gap);
            period.min_secondary_frame_arena_gap = std::min(period.min_secondary_frame_arena_gap, secondary_gap);
        }
    }
    const auto moved = [&](uint32_t place, std::optional<Position>& origin, double& furthest) {
        const auto axis = [&](uint32_t at) { return double(std::bit_cast<float>(race::word(rdram, place + at))); };
        const double x = axis(0), y = axis(4), z = axis(8);
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return;
        if (!origin) origin = Position{x, y, z};
        furthest = std::max(furthest, std::hypot(x - origin->x, y - origin->y, z - origin->z));
    };
    const uint32_t humans = race::word(rdram, globals::next_race.address + career::RaceSetup::humans);
    if (humans != 1 && humans != 2) return;
    moved(globals::first_car_body.address + 0x30, entry.origin, entry.max_displacement);
    if (race::word(rdram, globals::race_car_count.address) > 1)
        moved(globals::cars.address + layout::Car::bytes + layout::Car::position, entry.rival_origin, entry.rival_displacement);
    if (humans == 2) {
        // The list that the second player's view was drawn from last. A link outside RDRAM ends the walk.
        unsigned nodes = 0;
        uint32_t node = race::word(rdram, globals::scenes.address + 2 * layout::Scene::bytes + layout::Scene::first_node);
        for (; nodes < 4096 && node >= guest::ram && node < guest::ram_end - 16 && node % 4 == 0; ++nodes) node = race::word(rdram, node);
        entry.peak_second_view_nodes = std::max(entry.peak_second_view_nodes, nodes);
    }
}
}

bool configure() {
    const char* path = std::getenv("WDC_SCENARIO_INPUT");
    if (!path) return true;
    capture_window = std::getenv("WDC_SCENARIO_CAPTURE") != nullptr;
    std::ifstream script(path);
    script.imbue(std::locale::classic());
    std::string magic, gate;
    int budget;
    if (!(script >> magic >> gate >> budget) || (magic != "WDC_SCENARIO_1" && magic != "WDC_SCENARIO_2" && magic != "WDC_SCENARIO_3" && magic != "WDC_SCENARIO_4") ||
        budget <= 0 || unsigned(budget) > max_budget) return bad_script();
    max_vis = unsigned(budget);
    if (gate == "boot") start = Start::Boot;
    else if (gate == "menu") start = Start::Menu;
    else if (gate == "race") start = Start::Race;
    else if (gate == "checkpoint") start = Start::Checkpoint;
    else return bad_script();
    if (magic == "WDC_SCENARIO_2") {
#ifdef WDC_PLAYER
        int after, distance;
        if (!(script >> after >> distance) || after <= 0 ||
            (distance != visibility::unlimited_draw_distance && (distance < 1 || distance > 8)))
            return bad_script();
        draw_distance_change = DrawDistanceChange{unsigned(after), distance};
#else
        return bad_script();
#endif
    }

    std::array<unsigned, ports::count> ends{};
    const bool many = magic == "WDC_SCENARIO_4";
    while (script >> std::ws && script.peek() != EOF) {
        int port = 0, count, buttons, drives = 0, until = Polls;
        float x, y;
        if (many && (!(script >> port) || port < 0 || port >= ports::count)) return bad_script();
        unsigned& end = ends[size_t(port)];
        if (!(script >> count >> buttons >> x >> y) || ((many || magic == "WDC_SCENARIO_3") && !(script >> drives >> until)) || until < Polls || until > Racing || count <= 0 || unsigned(count) > max_budget - end ||
            buttons < 0 || buttons > UINT16_MAX || !std::isfinite(x) || !std::isfinite(y) ||
            std::abs(x) > 1 || std::abs(y) > 1) return bad_script();
        end += unsigned(count);
        (port == 0 ? runs : others[size_t(port)]).push_back({end, static_cast<uint16_t>(buttons), x, y, drives != 0, until});
    }
    if (script.bad() || runs.empty() || (draw_distance_change && draw_distance_change->after_polls >= ends[0]))
        return bad_script();
    if (const char* file = std::getenv("WDC_SCENARIO_HOST")) {
        std::ifstream events(file);
        events.imbue(std::locale::classic());
        for (HostEvent event; events >> event.polls >> std::ws && std::getline(events, event.line);) host_events.push_back(event);
        if (host_events.empty()) return bad_script();
    }
    ports::scripted = 1;
    for (size_t port = 1; port < others.size(); ++port)
        if (!others[port].empty()) ports::scripted |= 1u << port;
    started.store(start == Start::Boot);
    return true;
}

void race_sample() {
    if (start != Start::Race || !enabled()) return;
    if (race_samples.fetch_add(1, std::memory_order_acq_rel) + 1 != replay_sample) return;
    if (!started.exchange(true, std::memory_order_release))
        wdc::log(wdc::LogLevel::Info, "[wdc:scenario] controller replay started\n");
}

// WDC_SCENARIO_TRACE=<directory> writes what decides the rest of a race: a line for each
// step with checksums, and RDRAM whole after the steps in WDC_SCENARIO_DUMP=<step>,...
// A line for each picture at a display's rate tells when it is due, in seconds, and where it
// shows the first car and the first view's camera.
// tools/compare_race_traces.py compares the runs of two frame rates.
const char* trace_directory() {
    static const char* const directory = enabled() ? std::getenv("WDC_SCENARIO_TRACE") : nullptr;
    return directory;
}
void race_picture(const uint8_t* rdram, double due) {
    if (!trace_directory()) return;
    static std::ofstream trace(std::filesystem::path(trace_directory()) / "pictures.txt");
    const auto camera = race::word(rdram, globals::scenes.address + 0x2DC);
    trace << std::fixed << due << ' ' << race::word(rdram, globals::race_steps.address) << std::defaultfloat;
    for (uint32_t place : {globals::cars.address + 0x44, camera + 0x30})
        for (uint32_t axis = 0; axis < 12; axis += 4)
            trace << ' ' << (place < wdc::guest::ram || place > wdc::guest::ram_end - 0x100 ? 0.0f : std::bit_cast<float>(race::word(rdram, place + axis)));
    trace << '\n';
}
// Does a step of a recording that is played again end as it did the first time?
void observe_playback(const uint8_t* rdram, Race& entry) {
    const int64_t step = int32_t(race::word(rdram, globals::race_steps.address));
    if (race::word(rdram, globals::replay_activity.address) != playing_back || step < 0 || step == entry.last_summed) return;
    entry.last_summed = step;
    const uint32_t sum = state_of(rdram, false);
    if (size_t(step) >= entry.step_sums.size()) return entry.step_sums.resize(size_t(step) + 1, sum);
    ++entry.repeated_steps;
    if (entry.step_sums[size_t(step)] != sum && ++entry.changed_steps <= 3) wdc::log(wdc::LogLevel::Error, "[wdc:scenario] step %d is another the second time\n", int(step));
}
// What the player's car did in this step. The same thread as observe_race.
void observe_step(const uint8_t* rdram, Race& entry) {
    using layout::Car;
    const auto real = [&](uint32_t field) { return double(std::bit_cast<float>(race::word(rdram, globals::cars.address + field))); };
    entry.peak_speed = std::max(entry.peak_speed, real(Car::speed));
    entry.peak_wall_impact = std::max(entry.peak_wall_impact, std::abs(real(Car::wall_impact)));
    if (race::word(rdram, globals::cars_held.address) != 0) return;
    for (uint32_t i = 0; i < entry.path.size() && i < race::word(rdram, globals::race_car_count.address); ++i) {
        const uint32_t car = globals::cars.address + i * Car::bytes;
        if (entry.laps > 0 && race::word(rdram, car + Car::lap_times + uint32_t(entry.laps - 1) * 4) != 0) continue;
        for (uint32_t axis = 0; axis < 3; ++axis) entry.path[i] = (entry.path[i] ^ race::word(rdram, car + Car::position + axis * 4)) * 16777619u;
    }
    if (++entry.path_steps == 600) entry.early_path = entry.path;
    if (entry.launch_time != 0) return;
    constexpr double launch_metres = 150, steps_each_second = 30;
    const double distance = real(Car::distance);
    if (entry.steps_driven++ == 0) entry.launch_from = distance;
    else if (const double over = distance - entry.launch_from - launch_metres; over >= 0 && distance > entry.last_distance) {
        entry.launch_time = (entry.steps_driven - 1 - over / (distance - entry.last_distance)) / steps_each_second;
        entry.launch_speed = real(Car::speed);
    }
    entry.last_distance = distance;
}
void race_step(const uint8_t* rdram) {
    if (enabled() && in_race && !races.empty()) {
        observe_step(rdram, races.back());
        observe_playback(rdram, races.back());
    }
    const char* const directory = trace_directory();
    if (!directory) return;
    static std::ofstream trace(std::filesystem::path(directory) / "steps.txt");
    static const std::string dumps = "," + std::string(std::getenv("WDC_SCENARIO_DUMP") ? std::getenv("WDC_SCENARIO_DUMP") : "") + ",";
    const uint32_t step = race::word(rdram, globals::race_steps.address);
    trace << step;
    for (const auto& part : traced) {
        trace << ' ' << part.name << '=' << std::hex << checksum(rdram, part) << std::dec;
    }
    trace << '\n' << std::flush;
    if (dumps.find("," + std::to_string(step) + ",") == std::string::npos) return;
    std::ofstream(std::filesystem::path(directory) / ("step-" + std::to_string(step) + ".rdram"), std::ios::binary)
        .write(reinterpret_cast<const char*>(rdram), 0x800000);
}

void drive(uint8_t* rdram) {
    // Without runs of its own a player's car goes with the first one's.
    const auto drives = [](uint32_t player) { return autopilot[others[player].empty() ? 0 : player].load(std::memory_order_relaxed); };
    if (!drives(0) && !drives(1)) return;
    const auto track = telemetry::track_of(rdram);
    if (!track) return;
    const int32_t step = int32_t(race::word(rdram, globals::race_steps.address));
    const uint32_t humans = std::min(race::word(rdram, globals::next_race.address + career::RaceSetup::humans), 2u);
    for (uint32_t player = 0; player < humans; ++player) {
        if (!drives(player)) continue;
        const uint32_t index = race::word(rdram, globals::player_cars.address + player * 4);
        if (index >= max_cars) return;
        const uint32_t car = globals::cars.address + index * car_bytes;
        Driver& driver = drivers[player];
        if (step < driver.step) driver = {};
        driver.step = step;
        const Hands hands = hands_for(rdram, *track, car, driver);
        const gpr record = int32_t(globals::current_snapshot.address + player * layout::PadRecord::bytes);
        constexpr uint32_t driving_actions = 0x00FF0000;
        MEM_W(layout::PadRecord::actions, record) = (uint32_t(MEM_W(layout::PadRecord::actions, record)) & ~driving_actions) | hands.actions;
        MEM_B(layout::PadRecord::raw_steering, record) = hands.steering;
        guest::store_float(rdram, record, layout::PadRecord::steering, float(hands.steering) / full_stick);
    }
}

std::optional<Controls> controls_for(const uint8_t* rdram, int number) {
    const auto track = telemetry::track_of(rdram);
    if (!track || number < 0 || number >= int(std::size(car_drivers))) return std::nullopt;
    Driver& driver = car_drivers[number];
    const int32_t step = int32_t(race::word(rdram, globals::race_steps.address));
    if (step < driver.step) driver = {};
    driver.step = step;
    const Hands hands = hands_for(rdram, *track, globals::cars.address + uint32_t(number) * car_bytes, driver);
    return Controls{hands.steering, hands.actions};
}

bool enabled() { return !runs.empty(); }
unsigned input_polls() { return polls.load(std::memory_order_acquire); }

std::optional<int> take_draw_distance_change() {
    if (!draw_distance_change || draw_distance_delivered ||
        polls.load(std::memory_order_acquire) < draw_distance_change->after_polls ||
        !race_active.load(std::memory_order_acquire))
        return std::nullopt;
    draw_distance_delivered = true;
    return draw_distance_change->distance;
}

// N64ModernRuntime calls get_input on the controller worker while filling
// the pad array. A run lasts a count of actual reads of its port, independent
// of rendering, keyboard focus and the wall clock. The SDK still converts
// normalized stick values and writes the guest pads.
bool read_input(int port, uint16_t* buttons, float* x, float* y) {
    *buttons = 0;
    *x = *y = 0;
    if (!ports::has_controller(port)) return false;
    if (port != 0) {
        // Its own sequence, which waits for the same start. Neutral when it is over.
        const auto& own = others[size_t(port)];
        auto& cursor = other_cursors[size_t(port)];
        if (!started.load(std::memory_order_acquire) || cursor.run == own.size()) return true;
        const auto& run = own[cursor.run];
        *buttons = run.buttons;
        *x = run.x;
        *y = run.y;
        autopilot[size_t(port)].store(run.drives, std::memory_order_relaxed);
        ++cursor.polls;
        if (run.until != Polls && reached.load(std::memory_order_acquire) == run.until) cursor.polls = run.end;
        if (cursor.polls == run.end) ++cursor.run;
        return true;
    }
    if (!started.load(std::memory_order_acquire) || input_run == runs.size()) return true;
    const auto& run = runs[input_run];
    *buttons = run.buttons;
    *x = run.x;
    *y = run.y;
    autopilot[0].store(run.drives, std::memory_order_relaxed);
    auto consumed = polls.load(std::memory_order_relaxed) + 1;
    if (run.until != Polls && reached.load(std::memory_order_acquire) == run.until) consumed = run.end;
    if (consumed == run.end) ++input_run;
    polls.store(consumed, std::memory_order_release);
    return true;
}

void dispatcher_tick(const uint8_t* rdram) {
    if (!enabled() || !rdram) return;
    if (waiting_for_capture) {
        // The game stands still, so a capture shows the last step however slow the drawing is.
        const auto until = std::chrono::steady_clock::now() + std::chrono::minutes(10); // should nobody take it
        for (std::error_code error; !std::filesystem::exists("capture.done", error);) {
            if (std::chrono::steady_clock::now() > until) {
                wdc::log(wdc::LogLevel::Error, "[wdc:scenario] nobody took the last picture\n");
                std::fflush(nullptr);
                std::_Exit(3);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        std::_Exit(0);
    }
    const auto callback = race::word(rdram, globals::frame_callback.address);
    if (callback != last_callback) {
        wdc::log(wdc::LogLevel::Info, "[wdc:scenario] dispatcher callback=%08x\n", callback);
        last_callback = callback;
    }
    const auto mode = race::word(rdram, globals::next_race_kind.address);
    const bool menu = callback == entry::menu_run_frame;
    const bool racing = race::active(rdram) && mode < 0x11 && race::word(rdram, globals::race_car_count.address);
    if (draw_distance_change) race_active.store(racing, std::memory_order_release);
    if (menu) ++menu_ticks;
    if (racing) observe_race(rdram);
    const auto page = race::word(rdram, globals::results_page.address);
    if (racing && page == 0 && !races.empty()) races.back().running = true;
    if (racing && page != 0 && !races.empty() && races.back().running && races.back().total_ms == 0) {
        const auto ms = [&](int car, int field) {
            return int(std::lround(std::bit_cast<float>(race::word(rdram, globals::race_results.address + car * career::Result::bytes + field)) * 1000.0f));
        };
        auto& entry = races.back();
        entry.total_ms = ms(0, career::Result::seconds);
        entry.best_lap_ms = ms(0, career::Result::best_lap);
        if (race::word(rdram, globals::race_car_count.address) > 1) entry.rival_total_ms = ms(1, career::Result::seconds);
        wdc::log(wdc::LogLevel::Info, "[wdc:scenario] race over: total=%d ms best lap=%d ms second car=%d ms\n", entry.total_ms, entry.best_lap_ms, entry.rival_total_ms);
    }
    reached.store(menu ? Menu : racing ? page != 0 ? Results : Racing : Polls, std::memory_order_release);
    in_race = racing;
    if (callback != race::race_callback) race_samples.store(0, std::memory_order_release);
    if ((start == Start::Menu && menu) ||
        (start == Start::Checkpoint && racing && state::restore_generation())) {
        if (!started.exchange(true, std::memory_order_release))
            wdc::log(wdc::LogLevel::Info, "[wdc:scenario] controller replay started\n");
    }
    const auto consumed = polls.load(std::memory_order_acquire);
    for (; host_action && host_done < host_events.size() && host_events[host_done].polls <= consumed; ++host_done)
        host_action(host_events[host_done].line);
    // Let the final poll pass through the input worker and at least one
    // complete dispatcher iteration before publishing the observations.
    if (consumed == runs.back().end && ++tail_ticks >= 3) finish(consumed);
}

void vi_tick(unsigned vi) {
    if (!enabled()) return;
    vis.store(vi, std::memory_order_relaxed);
    if (vi < max_vis || waiting_for_capture) return;
    wdc::log(wdc::LogLevel::Error, "[wdc:scenario] VI budget exhausted at %u (%u/%u input polls)\n",
                 vi, polls.load(), runs.back().end);
    std::fflush(nullptr);
    std::_Exit(3);
}

void graphics_task() {
    if (enabled()) tasks.fetch_add(1, std::memory_order_relaxed);
}
void presentation() {
    if (enabled()) presentations.fetch_add(1, std::memory_order_relaxed);
}
}
