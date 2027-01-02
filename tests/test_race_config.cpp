#undef NDEBUG
#include "race_rules.h"
#include "recomp.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace config = wdc::race_config;
namespace rules = wdc::race_rules;
using wdc::assists::Level;

namespace {
void limits() {
    config::Choices c;
    assert(config::normalize(c) == c);
    c.weather = 99;
    c.pace = 500;
    c.countdown = config::Countdown(7);
    assert(config::normalize(c) == (config::Choices{0, 130, true, config::Countdown::Full, false}));
    c.pace = 83;
    assert(config::normalize(c).pace == 85);
    c.pace = -5;
    assert(config::normalize(c).pace == 70);
}

void weather() {
    config::configure({});
    for (int32_t authored = 0; authored < 6; ++authored) assert(config::weather(authored, 3) == authored);
    config::Choices c;
    c.weather = 4;
    config::configure(c);
    assert(config::weather(0, 3) == 3 && config::weather(0, 9) == 3);
    assert(config::weather(0, 10) == 0 && config::weather(5, 0x11) == 5); // scenes that are no races
    // Rain is the ROM's day or night, and a wet road that a recording keeps.
    for (const auto& [choice, number] : {std::pair{config::rain_by_day, 0}, {config::rain_by_night, 2}}) {
        c.weather = choice;
        assert(config::normalize(c) == c && config::rains(choice));
        config::configure(c);
        assert(config::weather(5, 3) == number && config::weather(5, 10) == 5);
        rules::reset();
        rules::begin_recording();
        assert(rules::race.rules.wet && !rules::race.rules.stock() && !rules::stock_pace() && rules::pace() == rules::wet_pace);
        const auto again = rules::from_text(rules::to_text(rules::race.rules));
        assert(again == rules::race.rules && rules::describe(again) == "wet road");
    }
    assert(!config::air(3, 3).any() && config::air(3, 3, true).rain && config::air(0, 2, true).night);
    assert(config::air_amount({.rain = true}, 300) > config::air_amount({.rain = true}, 30));
    // Rain at night is dark, whatever time the course was painted for.
    for (int32_t authored = 0; authored < 6; ++authored) {
        const auto at_night = config::air(authored, 2, true), by_day = config::air(authored, 0, true);
        assert(config::air_color(at_night).green < 40 && config::air_color(by_day).green > 100);
        assert(at_night.night || config::air_amount(at_night, 0) == 0);
        assert(config::air_amount(by_day, 0) > 0);
    }
    c.weather = 1;
    config::configure(c);
    rules::reset();
    rules::begin_recording();
    assert(!rules::race.rules.wet && rules::race.rules.stock() && rules::stock_pace());
    rules::reset();
    config::configure({});
}

// How many 30 Hz samples pass before the clock falls below the second that says RACE!.
int samples_held(config::Countdown countdown) {
    int samples = 0;
    for (float clock = config::countdown_seconds(countdown); clock >= 1.0f; clock -= 1.0f / 30) ++samples;
    return samples;
}
void countdown() {
    assert(std::abs(samples_held(config::Countdown::Full) - 180) <= 1);
    assert(std::abs(samples_held(config::Countdown::Short) - 90) <= 1);
    assert(samples_held(config::Countdown::Instant) <= 1);
}

void restart_request() {
    assert(!config::take_restart_request());
    config::request_restart();
    rules::reset(); // a new race drops it
    assert(!config::take_restart_request());
    config::request_restart();
    assert(config::take_restart_request() && !config::take_restart_request());
}

std::vector<uint8_t> memory(8 * 1024 * 1024);
constexpr uint32_t first = 0x80200000, second = 0x80300000;
void record(uint32_t at, uint8_t fill) {
    uint8_t* rdram = memory.data();
    MEM_W(0, int32_t(at)) = 400;
    for (int i = 4; i < 400; ++i) MEM_B(i, int32_t(at)) = int8_t(fill + i);
}

// A race takes its rules when it loads, and a recording is played with its own.
void recordings() {
    const auto file = std::filesystem::temp_directory_path() / "wdc-race-config-test.json";
    std::filesystem::remove(file);
    rules::open(file);
    record(first, 1);
    record(second, 9);

    wdc::assists::Tuning aids;
    aids.abs = Level::High;
    rules::configure(aids);
    config::Choices c;
    c.pace = 120;
    c.countdown = config::Countdown::Short;
    config::configure(c);
    rules::reset();
    assert(rules::race.rules.stock() && !rules::race.tuned);
    rules::begin_recording();
    assert(rules::race.tuned && rules::race.rules.pace == 120 && rules::race.cars[1].abs == Level::High);
    config::configure({});              // changes while it runs do not reach it
    rules::configure({});
    assert(rules::race.rules.pace == 120);
    rules::keep(memory.data(), first);
    const auto kept = rules::race.rules;

    rules::reset();
    rules::begin_playback(memory.data(), first, false);
    assert(rules::race.rules == kept);
    rules::reset();
    rules::begin_playback(memory.data(), second, false);
    assert(rules::race.rules.stock());  // nothing known: as the ROM

    rules::open(file);                  // another session
    rules::reset();
    rules::begin_playback(memory.data(), first, true); // a ghost beside a stock drive
    rules::begin_recording();
    assert(rules::race.cars[0].stock() && rules::race.cars[1].abs == Level::High && rules::race.tuned);
    assert(rules::race.rules.countdown == config::Countdown::Short);
    std::ofstream(file, std::ios::trunc) << "not json";
    rules::open(file);
    rules::reset();
    rules::begin_playback(memory.data(), first, false);
    assert(rules::race.rules.stock());
    rules::race.rules = kept;
    rules::keep(memory.data(), first);  // a file that it cannot read is left alone
    std::string text;
    std::getline(std::ifstream(file), text);
    assert(text == "not json");
    std::filesystem::remove(file);
    // Addresses and lengths outside a recording are no recording.
    rules::keep(memory.data(), 0);
    rules::keep(memory.data(), 0x807FFFFC);
    rules::reset();
}

// Each player drives the car's own setup; a recording keeps it, a ghost its maker's.
void setups() {
    namespace tuning = wdc::tuning;
    const auto folder = std::filesystem::temp_directory_path() / "wdc-race-setups-test";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    tuning::open(folder);
    rules::open(folder / "race-rules.json");
    tuning::Setup tall, soft;
    tall.final_drive = -20;
    soft.front_spring = -30;
    soft.gear[3] = 7;
    tuning::set(4, tuning::every_track, tall);
    tuning::set(9, 2, soft);
    rules::reset();
    rules::begin_recording({{4, 9}, 2});
    assert(rules::race.setups[0] == tall && rules::race.setups[1] == soft && !rules::race.rules.stock());
    using Car = layout::Car;
    const auto physics = [](uint32_t car) { return gpr(int32_t(globals::cars.address + car * Car::bytes + Car::physics)); };
    assert(*rules::setup(physics(0)) == tall && *rules::setup(physics(1)) == soft && !rules::setup(physics(2)) && !rules::setup(physics(0) + 4));
    rules::keep(memory.data(), first);

    tuning::set(4, tuning::every_track, {});
    tuning::set(9, 2, {});
    rules::open(folder / "race-rules.json"); // another session, other setups
    rules::reset();
    rules::begin_playback(memory.data(), first, false);
    assert(rules::race.setups[0] == tall && rules::race.setups[1] == soft);
    assert(rules::race.rules.own_plans && rules::from_text(rules::to_text(rules::race.rules)).own_plans);
    rules::reset();
    rules::begin_playback(memory.data(), first, true);
    rules::begin_recording({{9, -1}, 2});
    assert(!rules::race.rules.own_plans);
    assert(!rules::setup(physics(0)) && *rules::setup(physics(1)) == tall);
    rules::reset();
    rules::begin_playback(memory.data(), second, false); // as the ROM drove it
    assert(!rules::setup(physics(0)) && !rules::setup(physics(1)));
    rules::reset();
    std::filesystem::remove_all(folder);
}
}

int main() {
    limits();
    weather();
    countdown();
    restart_request();
    recordings();
    setups();
    std::cout << "race config tests passed\n";
}
