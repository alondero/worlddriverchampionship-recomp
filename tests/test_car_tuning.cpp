// Car setups without the game: their limits, their arithmetic and their file.
#include "game_tuning.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>
#include <random>
#include <stdexcept>

using namespace wdc::tuning;
namespace fs = std::filesystem;
namespace {
void require(bool condition, const std::string& message) { if (!condition) throw std::runtime_error(message); }
bool near(float a, float b, float part = 1e-5f) { return std::fabs(a - b) <= std::fabs(b) * part; }

Car example() {
    return {{95000, 100000}, {4500, 5000}, {1.0f, 1.1f}, {0.25f, 0.27f}, {-0.26f, -0.26f}, 0.32f, 3.9f, 1.0f, 6,
        {3.2f, 2.2f, 1.7f, 1.35f, 1.0f, 0.7f, 0}, {63, 90, 116, 153, 206, 900}};
}
constexpr Engine engine{394850, 681};

bool sound(const Car& c) {
    for (size_t axle = 0; axle < 2; ++axle)
        for (const float value : {c.spring[axle], c.damping[axle], c.downforce[axle], c.brake[axle], -c.wheel_height[axle]})
            if (!std::isfinite(value) || value <= 0) return false;
    for (const float value : {c.drag, c.final_ratio, c.steering_lock}) if (!std::isfinite(value) || value <= 0) return false;
    for (int i = 0; i < c.gear_count; ++i) if (!std::isfinite(c.ratio[size_t(i)]) || c.ratio[size_t(i)] <= 0) return false;
    for (int i = 1; i < c.gear_count; ++i) if (!(c.ratio[size_t(i)] < c.ratio[size_t(i - 1)])) return false;
    for (int i = 1; i + 1 < c.gear_count; ++i) if (!(c.shift[size_t(i)] > c.shift[size_t(i - 1)])) return false;
    return true;
}

void limits() {
    for (const int value : {std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}) {
        Setup wild;
        for (const auto& setting : settings()) setting.of(wild) = value;
        const Setup tame = normalize(wild);
        for (const auto& setting : settings()) require(setting.of(tame) == (value < 0 ? setting.least : setting.most), std::string(setting.id) + " is not limited");
        require(apply(wild, example()).spring == apply(tame, example()).spring, "apply takes a setup out of its limits");
    }
    std::mt19937 random(165);
    for (int i = 0; i < 20000; ++i) {
        Setup setup;
        for (const auto& setting : settings()) {
            const int span = setting.most - setting.least;
            setting.of(setup) = random() % 3 ? setting.least + int(random() % unsigned(span + 1)) : random() % 2 ? setting.least : setting.most;
        }
        const Car car = apply(setup, example());
        require(sound(car), "a setup makes an impossible car");
        const auto summary = summarize(car, engine);
        require(std::isfinite(summary.fastest) && summary.fastest > 30 && summary.fastest < 150, "a top speed of " + std::to_string(summary.fastest));
    }
    for (const auto wanted : {Preset::Technical, Preset::Fast, Preset::Loose})
        require(normalize(preset(wanted)) == preset(wanted) && !preset(wanted).stock(), "a preset is out of its limits");
    require(preset(Preset::Stock).stock(), "the stock preset is not stock");
}

void arithmetic() {
    const Car stock = example(), same = apply({}, stock);
    require(same.spring == stock.spring && same.shift == stock.shift && same.drag == stock.drag && same.brake == stock.brake && same.ratio == stock.ratio, "a stock setup changes the car");

    Setup air;
    air.front_downforce = 40;
    air.rear_downforce = 20;
    Car car = apply(air, stock);
    require(near(car.downforce[0], 1.4f) && near(car.downforce[1], 1.32f), "the downforce is wrong");
    require(near(car.drag, 0.32f + 0.62f * 1.2256f * 0.1f), "the drag does not follow the downforce");
    require(summarize(car, engine).fastest < summarize(stock, engine).fastest, "downforce costs no speed");
    require(summarize(apply(preset(Preset::Fast), stock), engine).fastest > summarize(stock, engine).fastest, "the fast preset is not faster");

    Setup gearing;
    gearing.final_drive = 25;
    car = apply(gearing, stock);
    for (size_t i = 0; i < 5; ++i) require(near(car.shift[i] * car.ratio[i] * car.final_ratio, stock.shift[i] * stock.ratio[i] * stock.final_ratio), "a gear is left at another engine speed");
    gearing = {};
    gearing.gear = {-10, 10, 10, 10, 10, 10, 10};
    require(sound(apply(gearing, stock)), "the gears lose their order");
    gearing.gear = {0, 0, 0, 0, 0, 0, 10};
    require(apply(gearing, stock).ratio[6] == 0, "a gear that the car lacks changes");

    Setup brakes;
    brakes.brake_balance = 10;
    car = apply(brakes, stock);
    require(near(front_share(car.brake), front_share(stock.brake) + 0.1f) && near(car.brake[0] + car.brake[1], 0.52f), "the balance is wrong");
    brakes.brake_balance = 25;
    brakes.brake_pressure = -30;
    car = apply(brakes, stock);
    require(near(front_share(car.brake), std::min(front_share(stock.brake) + 0.25f, most_balance)) && near(car.brake[0] + car.brake[1], 0.52f * 0.7f), "the pressure is wrong");
    Setup height;
    height.ride_height = 20;
    require(near(apply(height, stock).wheel_height[1], -0.28f), "the ride height is wrong");

    const auto summary = summarize(stock, engine);
    for (size_t i = 1; i < 5; ++i) require(summary.top_speed[i] > summary.top_speed[i - 1], "a higher gear is slower");
    require(summary.top_speed[6] == 0 && summarize({}, {}).fastest == 0, "a missing gear has a speed");
    require(!model({}, 0) && !model(std::vector<uint8_t>(0x200000), 3) && !model(std::vector<uint8_t>(0x200000), -1), "an empty cartridge has cars");
}

void storage(const fs::path& scratch) {
    const auto file = scratch / "car-setups.json", broken = scratch / "car-setups.broken.json";
    open(scratch);
    require(setup_for(3, 2).stock() && !own_setup(3, every_track), "a new store is not empty");
    Setup one = preset(Preset::Technical), two = preset(Preset::Fast);
    one.gear[2] = -4;
    set(3, every_track, one);
    set(3, 2, two);
    set(7, 1, {});          // stock on one track only is a choice too
    set(7, every_track, one);
    set(35, every_track, one);
    set(3, 10, one);
    save();
    open(scratch);
    require(setup_for(3, 2) == two && setup_for(3, 4) == one && setup_for(7, 1).stock() && setup_for(7, 0) == one, "the setups were not kept");
    require(own_setup(3, 2) == two && !own_setup(3, 4) && setup_for(35, 0).stock() && setup_for(-1, -1).stock(), "a setup is in the wrong place");
    forget(3, 2);
    require(setup_for(3, 2) == one, "a track's setup stays");
    forget(3, every_track);
    save();
    open(scratch);
    require(setup_for(3, 2).stock() && setup_for(7, 0) == one, "the wrong setup was forgotten");

    const auto write = [&](const std::string& text) { std::ofstream(file, std::ios::binary) << text; };
    write(R"({"version":1,"cars":{"4":{"setup":{"front_spring":9999,"rear_spring":-9999,"who":1,"gear_2":2.9}}}})");
    open(scratch);
    require(setup_for(4, 0).front_spring == 40 && setup_for(4, 0).rear_spring == -30 && setup_for(4, 0).gear[1] == 2, "a file's values are not limited");
    for (const char* text : {"", "{", "[]", R"({"version":2,"cars":{}})", R"({"version":1,"cars":{"99":{}}})", R"({"version":1,"cars":{"1":{"setup":{"front_spring":"x"}}}})",
             R"({"version":1,"cars":{"1":{"tracks":{"-1":{}}}}})"}) {
        fs::remove(broken);
        write(text);
        open(scratch);
        require(setup_for(1, 0).stock() && fs::exists(broken) && !fs::exists(file), std::string("a broken file was taken or lost: ") + text);
        set(1, every_track, one);
        save();
        open(scratch);
        require(setup_for(1, 0) == one, "nothing can be saved after a broken file");
    }
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const fs::path scratch = argv[1];
    try {
        fs::remove_all(scratch);
        fs::create_directories(scratch);
        limits();
        arithmetic();
        storage(scratch);
        fs::remove_all(scratch);
        std::puts("car tuning tests passed");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
