#include "game_scenario.h"
#include "log.h"
#include "game_visibility.h"
#include "guest_layouts.h"
#include "perf_metrics.h"
#include "race_telemetry.h"
#include "race_globals.h"
#include "savestate.h"
#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include <algorithm>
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
#include <vector>

namespace wdc::scenario {
namespace {
namespace race = wdc::render::race;
constexpr unsigned max_budget = 36000;
enum class Start { Boot, Menu, Race, Checkpoint };
struct Run {
    unsigned end;
    uint16_t buttons;
    float x, y;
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
    double max_displacement = 0;
    unsigned peak_visibility_list_count = 0;
    unsigned peak_visibility_filled_slots = 0;
    uint32_t min_frame_arena_gap = std::numeric_limits<uint32_t>::max();
    uint32_t min_secondary_frame_arena_gap = std::numeric_limits<uint32_t>::max();
    std::optional<Position> origin;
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
    unsigned steps_driven = 0;
    int weather = 0;
};
struct DrawDistanceChange { unsigned after_polls; int distance; };

// Initialized before runtime threads start and immutable thereafter.
std::vector<Run> runs;
unsigned max_vis;
Start start;
bool capture_window;
std::optional<DrawDistanceChange> draw_distance_change;
std::atomic<bool> started{};
std::atomic<bool> race_active{};
// A race replay starts at a sample of the race, not at a picture, so that it meets the
// same steps at every frame rate and speed of the computer.
constexpr unsigned replay_sample = 1;
std::atomic<unsigned> race_samples{};
std::atomic<unsigned> polls{}, vis{}, tasks{}, presentations{};

// The SDL thread owns delivery of the host setting.
bool draw_distance_delivered;

// The controller worker owns its cursor. The dispatcher owns observations.
std::size_t input_run;
unsigned menu_ticks, tail_ticks;
uint32_t last_callback;
bool in_race, waiting_for_capture;
float least_resolution = 0, peak_resolution = 0; // multipliers in use during races, 0 for none
std::vector<Race> races;

// What race_step sums up: `count` records of `stride` bytes. Left out is what drawing,
// sounds and the input worker keep there for themselves, which also differs between two
// runs of the original rate: in a car the brake light's time at +2E4, the lamps' colours
// at +444, shadow and sounds from +5E0 and display lists from +B60; in a scene the last
// picture's camera and lists up to +6F and the glows from +2D8.
struct Traced { const char* name; uint32_t address, bytes, count = 1, stride = 0; };
constexpr uint32_t car_bytes = 0x18A0, max_cars = 8;
constexpr Traced traced[] = {
    {"pads", globals::current_snapshot.address, 0x1F0}, {"random", globals::random_seed.address, 4}, {"poses", globals::cars.address, 0x2E4, max_cars, car_bytes},
    {"places", globals::cars.address + 0x2E8, 0x158, max_cars, car_bytes}, {"controls", globals::cars.address + 0x480, 0x160, max_cars, car_bytes},
    {"clocks", globals::cars.address + 0xA10, 0x150, max_cars, car_bytes}, {"physics", globals::cars.address + 0xBA0, 0xD00, max_cars, car_bytes},
    {"cameras", globals::scenes.address + 0x70, 0x268, 4, 0x1418}, {"fade", globals::race_leaving.address, 8}};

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
    entry.weather = int(race::word(rdram, globals::weather_number.address));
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
    entry.held = held;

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
    if (race::word(rdram, globals::next_race.address) != 1) return;
    const double x = std::bit_cast<float>(race::word(rdram, globals::first_car_body.address + 0x30));
    const double y = std::bit_cast<float>(race::word(rdram, globals::first_car_body.address + 0x34));
    const double z = std::bit_cast<float>(race::word(rdram, globals::first_car_body.address + 0x38));
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return;
    if (!entry.origin) entry.origin = Position{x, y, z};
    const double displacement = std::hypot(x - entry.origin->x, y - entry.origin->y, z - entry.origin->z);
    entry.max_displacement = std::max(entry.max_displacement, displacement);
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
    if (!(script >> magic >> gate >> budget) || (magic != "WDC_SCENARIO_1" && magic != "WDC_SCENARIO_2") ||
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

    unsigned end = 0;
    while (script >> std::ws && script.peek() != EOF) {
        int count, buttons;
        float x, y;
        if (!(script >> count >> buttons >> x >> y) || count <= 0 || unsigned(count) > max_budget - end ||
            buttons < 0 || buttons > UINT16_MAX || !std::isfinite(x) || !std::isfinite(y) ||
            std::abs(x) > 1 || std::abs(y) > 1) return bad_script();
        end += unsigned(count);
        runs.push_back({end, static_cast<uint16_t>(buttons), x, y});
    }
    if (script.bad() || runs.empty() || (draw_distance_change && draw_distance_change->after_polls >= end))
        return bad_script();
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
// What the player's car did in this step. The same thread as observe_race.
void observe_step(const uint8_t* rdram, Race& entry) {
    using layout::Car;
    const auto real = [&](uint32_t field) { return double(std::bit_cast<float>(race::word(rdram, globals::cars.address + field))); };
    entry.peak_speed = std::max(entry.peak_speed, real(Car::speed));
    entry.peak_wall_impact = std::max(entry.peak_wall_impact, std::abs(real(Car::wall_impact)));
    if (race::word(rdram, globals::cars_held.address) != 0 || entry.launch_time != 0) return;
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
    if (enabled() && in_race && !races.empty()) observe_step(rdram, races.back());
    const char* const directory = trace_directory();
    if (!directory) return;
    static std::ofstream trace(std::filesystem::path(directory) / "steps.txt");
    static const std::string dumps = "," + std::string(std::getenv("WDC_SCENARIO_DUMP") ? std::getenv("WDC_SCENARIO_DUMP") : "") + ",";
    const uint32_t step = race::word(rdram, globals::race_steps.address);
    trace << step;
    for (const auto& part : traced) {
        uint32_t sum = 2166136261u;
        for (uint32_t record = 0; record < part.count; ++record)
            for (uint32_t at = 0; at < part.bytes; at += 4)
                sum = (sum ^ race::word(rdram, part.address + record * part.stride + at)) * 16777619u;
        trace << ' ' << part.name << '=' << std::hex << sum << std::dec;
    }
    trace << '\n' << std::flush;
    if (dumps.find("," + std::to_string(step) + ",") == std::string::npos) return;
    std::ofstream(std::filesystem::path(directory) / ("step-" + std::to_string(step) + ".rdram"), std::ios::binary)
        .write(reinterpret_cast<const char*>(rdram), 0x800000);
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
// the pad array. A run lasts a count of actual port-one reads, independent
// of rendering, keyboard focus and the wall clock. The SDK still converts
// normalized stick values and writes the guest pads.
bool read_input(int port, uint16_t* buttons, float* x, float* y) {
    *buttons = 0;
    *x = *y = 0;
    if (port != 0) return false;
    if (!started.load(std::memory_order_acquire) || input_run == runs.size()) return true;
    const auto& run = runs[input_run];
    *buttons = run.buttons;
    *x = run.x;
    *y = run.y;
    const auto consumed = polls.load(std::memory_order_relaxed) + 1;
    if (consumed == run.end) ++input_run;
    polls.store(consumed, std::memory_order_release);
    return true;
}

void dispatcher_tick(const uint8_t* rdram) {
    if (!enabled() || !rdram) return;
    if (waiting_for_capture) {
        std::error_code error;
        if (std::filesystem::exists("capture.done", error)) std::_Exit(0);
        return;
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
    in_race = racing;
    if (callback != race::race_callback) race_samples.store(0, std::memory_order_release);
    if ((start == Start::Menu && menu) ||
        (start == Start::Checkpoint && racing && state::restore_generation())) {
        if (!started.exchange(true, std::memory_order_release))
            wdc::log(wdc::LogLevel::Info, "[wdc:scenario] controller replay started\n");
    }
    const auto consumed = polls.load(std::memory_order_acquire);
    // Let the final poll pass through the input worker and at least one
    // complete dispatcher iteration before publishing the observations.
    if (consumed == runs.back().end && ++tail_ticks >= 3) finish(consumed);
}

void vi_tick(unsigned vi) {
    if (!enabled()) return;
    vis.store(vi, std::memory_order_relaxed);
    if (vi < max_vis) return;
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
