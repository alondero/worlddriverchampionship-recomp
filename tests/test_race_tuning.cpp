// What the race settings change in recovered game code: the computer drivers'
// speed and their catching up, and the table of a scene's fog. Synthetic RDRAM,
// no ROM. With stock settings the oracle tests compare both with the ROM.
#undef NDEBUG
#include "game_drivers.h"
#include "game_track.h"
#include "guest_memory.h"
#include "race_rules.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

extern "C" {
void driver_drive_car(uint8_t*, recomp_context*);
void driver_start(uint8_t*, recomp_context*);
void scene_build_fog_table(uint8_t*, recomp_context*);

// Callees with no part in these cases.
#define IGNORED(name) void name(uint8_t*, recomp_context*) {}
IGNORED(cartridge_read) IGNORED(sdk_rmonPrintf_empty) IGNORED(driver_path_find_nearest_point) IGNORED(driver_path_start) IGNORED(driver_path_evaluate_curve)
IGNORED(driver_react_to_car_ahead) IGNORED(driver_check_way_to_line)
IGNORED(car_set_brake_lights) IGNORED(car_set_reversing_lights) IGNORED(gearbox_select_gear)
IGNORED(profiler_start_span) IGNORED(profiler_open_span_color) IGNORED(profiler_return_to_color)
void driver_path_advance_point(uint8_t*, recomp_context* ctx) { ctx->r2 = 1; }
void driver_path_measure_offset(uint8_t*, recomp_context* ctx) { ctx->f0.fl = 0; }
void engine_update_speed_and_torque(uint8_t*, recomp_context* ctx) { ctx->f0.fl = 0; }
// The camera and the end of its view lie on the map, at the places a case set.
void triangle_contains_point_from_above(uint8_t*, recomp_context* ctx) { ctx->r2 = 1; }
void triangle_blend_values(uint8_t*, recomp_context*);
}

namespace {
using namespace wdc::driver;
using wdc::guest::Frame;
namespace rules = wdc::race_rules;
std::vector<uint8_t> ram(0x800000);
uint8_t* const rdram = ram.data();
float map_places[2][2]; // column and row of the camera and of the end of the view
int blended = 0;

recomp_context context() {
    recomp_context ctx{};
    ctx.r29 = address(0x80700000);
    return ctx;
}

struct Driven { float throttle, pace; bool catching_up, easing; };
// A driver at 31 s that is this far ahead of the player, or behind.
Driven drive(float lead, bool player_last) {
    std::fill(ram.begin(), ram.end(), 0);
    const gpr player = wdc::car::object(0), driver = wdc::car::object(1);
    globals::next_race_kind(rdram) = 3;
    MEM_W(0, globals::next_race) = 1; // human players
    MEM_W(Car::computer_drives, driver) = 1;
    MEM_W(car_number, driver) = 1;
    MEM_W(Car::place, player) = lead > 0 ? 7 : 0;
    MEM_W(Car::place, driver) = 1;
    store_float(rdram, player, Car::distance, 1000);
    store_float(rdram, driver, Car::distance, 1000 + lead);
    MEM_W(samples_driven, driver) = 930;
    MEM_W(aim, driver) = 1;
    store_float(rdram, driver, line_speed, 50);
    globals::driver_samples_last(rdram) = player_last ? 200 : 0;
    constexpr float values[] = {0.95f, 0, 0.95f, 0.8f, 0, 0.8f, 0, 0.8f, 1.4f}; // pace, throttle, then to catch up
    for (int plan = 0; plan < cars; ++plan)
        for (int i = 0; i < 9; ++i) store_float(rdram, globals::driver_plans, (plan * 9 + i) * 4, values[i]);
    recomp_context ctx = context();
    ctx.r4 = driver;
    driver_drive_car(rdram, &ctx);
    return {load_float(rdram, driver, throttle), load_float(rdram, driver, pace), MEM_BU(catching_up, driver) != 0, MEM_BU(easing_off, driver) != 0};
}

void catching_up_and_waiting() {
    rules::race = {};
    const Driven behind = drive(-100, false), ahead = drive(300, true);
    assert(behind.catching_up && behind.throttle == 1.4f && behind.pace == 1.0f);
    assert(ahead.easing && std::fabs(ahead.pace - 0.95f * 0.9f) < 1e-6f);
    rules::race.rules.catch_up = false;
    const Driven left = drive(-100, false), away = drive(300, true);
    assert(!left.catching_up && left.throttle == 0.8f && left.pace == 0.95f);
    assert(!away.easing && away.pace == 0.95f && away.throttle == 0.8f);
}

void pace_of_the_line() {
    const auto speed = [](int percent) {
        rules::race = {};
        rules::race.rules.pace = percent;
        std::fill(ram.begin(), ram.end(), 0);
        const gpr driver = wdc::car::object(1), data = address(0x80310000), stretch = address(0x80311000);
        globals::track(rdram) = int32_t(data);
        for (int line = 0; line < lines; ++line) MEM_W(first_stretch + line * line_bytes, data) = int32_t(stretch);
        MEM_W(car_number, driver) = 1;
        store_float(rdram, globals::driver_model_pace, 0, 0.9f);
        store_float(rdram, driver, path + path_speed, 60);
        recomp_context ctx = context();
        ctx.r4 = driver;
        driver_start(rdram, &ctx);
        return load_float(rdram, driver, line_speed);
    };
    assert(speed(100) == 60 * 0.9f);
    assert(std::fabs(speed(80) - 60 * 0.9f * 0.8f) < 1e-4f && std::fabs(speed(130) - 60 * 0.9f * 1.3f) < 1e-4f);
}

// The table after a walk over a map of 16 x 16 cells, all as clear as `clear`.
constexpr gpr scene = address(0x80300000), track_data = address(0x80310000), air = address(0x80320000);
std::vector<int> fog(bool weather_fog, uint8_t clear, float from, float to) {
    std::fill(ram.begin(), ram.end(), 0);
    globals::active_scene(rdram) = int32_t(scene);
    globals::track(rdram) = int32_t(track_data);
    globals::viewport(rdram) = int32_t(address(0x80330000));
    globals::weather(rdram) = int32_t(address(globals::weathers.address));
    MEM_W(layout::Weather::flags, globals::weathers) = weather_fog ? layout::has_fog : 0;
    globals::fog_allowed(rdram) = 1;
    globals::scene_commands(rdram) = int32_t(address(0x80340000));
    MEM_W(wdc::track::fog_picture, track_data) = int32_t(air);
    MEM_W(wdc::track::fog_picture_width, track_data) = 16;
    MEM_W(wdc::track::fog_picture_height, track_data) = 16;
    for (int i = 0; i < 16 * 16; ++i) MEM_B(i, air) = clear;
    MEM_B(16 * 16 - 1, air) = 1; // off every ray, to show a write over the map
    for (int i = 0; i < 256; ++i) MEM_B(layout::Scene::fog_table + i, scene) = 0xAA;
    store_float(rdram, scene, layout::Scene::draw_range, 600);
    map_places[0][0] = from;
    map_places[1][0] = to;
    map_places[0][1] = map_places[1][1] = 8;
    blended = 0;
    recomp_context ctx = context();
    ctx.r4 = scene;
    ctx.r5 = address(0x80350000);
    ctx.r6 = address(0x80350010);
    scene_build_fog_table(rdram, &ctx);
    std::vector<int> table(256);
    for (int i = 0; i < 256; ++i) table[i] = MEM_BU(layout::Scene::fog_table + i, scene);
    return table;
}
bool map_is(uint8_t clear) {
    for (int i = 0; i < 16 * 16 - 1; ++i)
        if (MEM_BU(i, air) != clear) return false;
    return MEM_BU(16 * 16 - 1, air) == 1;
}

void fog_leaves_the_map_alone() {
    rules::race = {};
    rules::race.repair_fog = true;
    const auto table = fog(true, 0xE0, 8, 40); // leaves the map after a quarter of the way
    assert(map_is(0xE0));
    assert(std::is_sorted(table.begin(), table.end()) && table[0] < table[60] && table[60] != 0xAA);
    assert(std::all_of(table.begin() + 70, table.end(), [&](int amount) { return amount == table[69]; }));
    rules::race.repair_fog = false;            // the ROM writes the map
    fog(true, 0xE0, 8, 40);
    assert(!map_is(0xE0));
}

void chosen_weather() {
    using wdc::race_config::air;
    for (int number = 0; number < 6; ++number) assert(!air(number, number).any());
    assert(air(0, 2).night && !air(0, 2).fog && air(0, 3).night && air(0, 3).fog && air(0, 1).fog && !air(0, 1).night);
    assert(air(0, 4).morning && !air(2, 3).night && air(2, 3).fog && !air(2, 0).any() && !air(1, 0).any());

    rules::race = {};
    assert(fog(false, 0xFF, 1, 2) == std::vector<int>(256, 0));
    rules::race.air = air(0, 2);
    const auto night = fog(false, 0xFF, 1, 2);
    const int red = MEM_BU(layout::Scene::fog_color, scene);
    rules::race.air = air(0, 3);
    const auto both = fog(false, 0xFF, 1, 2);
    assert(red < 32 && night.front() > 40 && night.front() < 110 && night.back() > 200);
    assert(MEM_BU(layout::Scene::fog_amount, scene) == both.back());
    for (int i = 0; i < 256; ++i) assert(both[i] >= night[i] && (i == 0 || night[i] >= night[i - 1]));
    assert(map_is(0xFF));
}
}

extern "C" void triangle_blend_values(uint8_t*, recomp_context* ctx) {
    const gpr out = wdc::guest::argument(rdram, ctx, 8);
    for (int i = 0; i < 2; ++i) store_float(rdram, out, i * 4, map_places[blended][i]);
    ++blended;
}

int main() {
    catching_up_and_waiting();
    pace_of_the_line();
    fog_leaves_the_map_alone();
    chosen_weather();
    std::puts("race tuning tests passed");
}
