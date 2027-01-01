#include "game_tuning.h"
#include "log.h"
#include "json/json.hpp"
#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <fstream>
#include <map>
#include <mutex>
#include <stdexcept>

namespace wdc::tuning {
namespace {
constexpr int gear_range = 10;
constexpr Setting all[] = {
    {"front_spring", -30, 40, &Setup::front_spring}, {"rear_spring", -30, 40, &Setup::rear_spring},
    {"front_damper", -30, 40, &Setup::front_damper}, {"rear_damper", -30, 40, &Setup::rear_damper},
    // The wheels touch the ground 180 to 330 mm below the centre of mass.
    {"ride_height", -30, 30, &Setup::ride_height},
    {"front_downforce", -25, 40, &Setup::front_downforce}, {"rear_downforce", -25, 40, &Setup::rear_downforce},
    {"final_drive", -20, 25, &Setup::final_drive},
    {"gear_1", -gear_range, gear_range, nullptr, 0}, {"gear_2", -gear_range, gear_range, nullptr, 1},
    {"gear_3", -gear_range, gear_range, nullptr, 2}, {"gear_4", -gear_range, gear_range, nullptr, 3},
    {"gear_5", -gear_range, gear_range, nullptr, 4}, {"gear_6", -gear_range, gear_range, nullptr, 5},
    {"gear_7", -gear_range, gear_range, nullptr, 6},
    {"brake_balance", -25, 25, &Setup::brake_balance}, {"brake_pressure", -30, 30, &Setup::brake_pressure},
    {"steering_lock", -20, 25, &Setup::steering_lock},
};
constexpr float air_density = 1.2256f, wheel_radius = 0.3f, rev_limit = 1256.6371f, tire_stiffness = 7000.0f; // N for each unit of slip
constexpr float rolling_resistance = 120.0f + 2 * 20.0f / wheel_radius; // and the front wheels' own

float scaled(float value, int percent) { return percent == 0 ? value : value * (1.0f + float(percent) * 0.01f); }

struct Kept {
    std::optional<Setup> everywhere;
    std::map<int, Setup> by_track;
};
std::mutex mutex;
std::filesystem::path file;
std::map<int, Kept> kept;
bool changed = false;
std::atomic<int> last = 0;

nlohmann::json to_json(const Setup& setup) {
    auto j = nlohmann::json::object();
    for (const auto& setting : all) if (setting.of(setup) != 0) j[setting.id] = setting.of(setup);
    return j;
}
Setup from_json(const nlohmann::json& j) {
    Setup setup;
    for (const auto& setting : all)
        if (const auto found = j.find(setting.id); found != j.end())
            setting.of(setup) = int(std::clamp(found->get<double>(), -1000.0, 1000.0));
    return normalize(setup);
}
int number(const std::string& text, int count) {
    const bool digits = !text.empty() && text.size() <= 2 && std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; });
    const int value = digits ? std::stoi(text) : count;
    if (value >= count) throw std::runtime_error("unknown number " + text);
    return value;
}
std::map<int, Kept> read(std::istream& in) {
    const auto j = nlohmann::json::parse(in);
    if (j.at("version").get<int>() != 1) throw std::runtime_error("unsupported version");
    std::map<int, Kept> result;
    for (const auto& [model, entry] : j.at("cars").items()) {
        Kept& car = result[number(model, models)];
        if (entry.contains("setup")) car.everywhere = from_json(entry.at("setup"));
        if (entry.contains("tracks"))
            for (const auto& [track, setup] : entry.at("tracks").items()) car.by_track[number(track, tracks)] = from_json(setup);
    }
    return result;
}
bool known(int model, int track) { return model >= 0 && model < models && track >= every_track && track < tracks; }
}

std::span<const Setting> settings() { return all; }

Setup normalize(Setup setup) {
    for (const auto& setting : all) setting.of(setup) = std::clamp(setting.of(setup), setting.least, setting.most);
    return setup;
}

Setup preset(Preset preset) {
    Setup s;
    switch (preset) {
    case Preset::Stock: break;
    case Preset::Technical:
        s.front_downforce = s.rear_downforce = 35;
        s.front_spring = s.rear_spring = 15;
        s.front_damper = s.rear_damper = 15;
        s.final_drive = 8;
        s.steering_lock = 5;
        break;
    case Preset::Fast:
        s.front_downforce = s.rear_downforce = -25;
        s.final_drive = -8;
        s.ride_height = -15;
        break;
    case Preset::Loose:
        s.front_downforce = 10;
        s.rear_downforce = -15;
        s.front_spring = -10;
        s.rear_spring = 25;
        s.brake_balance = -6;
        s.steering_lock = 12;
        break;
    }
    return s;
}

float front_share(const std::array<float, 2>& axles) {
    const float sum = axles[0] + axles[1];
    return sum > 0.0f ? axles[0] / sum : 0.5f;
}

Car apply(const Setup& wanted, Car car) {
    const Setup setup = normalize(wanted);
    const Car stock = car;
    car.spring = {scaled(car.spring[0], setup.front_spring), scaled(car.spring[1], setup.rear_spring)};
    car.damping = {scaled(car.damping[0], setup.front_damper), scaled(car.damping[1], setup.rear_damper)};
    // The ROM's dampers also feel the car's speed along its own slope
    // (suspension_damper_force), so a nose that dives under braking pulls itself
    // down further. Much more damper than the spring can take runs out of travel.
    for (size_t axle = 0; axle < 2; ++axle) {
        constexpr float stiffest = 1.4f; // of the damper, with the car's own spring
        const float spring = stock.spring[axle] > 0.0f ? car.spring[axle] / stock.spring[axle] : 1.0f;
        if (spring < 1.0f) car.damping[axle] = std::min(car.damping[axle], stock.damping[axle] * spring * spring * stiffest);
    }
    if (setup.ride_height != 0) for (float& height : car.wheel_height) height -= float(setup.ride_height) * 0.001f;

    car.downforce = {scaled(car.downforce[0], setup.front_downforce), scaled(car.downforce[1], setup.rear_downforce)};
    if (car.downforce != stock.downforce) {
        const float added = car.downforce[0] + car.downforce[1] - stock.downforce[0] - stock.downforce[1];
        car.drag = std::max(stock.drag + added * air_density * 0.1f, stock.drag * 0.5f);
    }

    const bool regeared = setup.final_drive != 0 || std::ranges::any_of(setup.gear, [](int percent) { return percent != 0; });
    if (regeared) {
        const int count = std::clamp(car.gear_count, 0, gears);
        car.final_ratio = scaled(car.final_ratio, setup.final_drive);
        for (int i = 0; i < count; ++i) {
            float& ratio = car.ratio[size_t(i)];
            ratio = scaled(ratio, setup.gear[size_t(i)]);
            constexpr float closest = 0.95f;
            if (i > 0) ratio = std::min(ratio, car.ratio[size_t(i - 1)] * closest);
        }
        for (int i = 0; i + 1 < count; ++i) {
            const size_t at = size_t(i);
            const float before = stock.ratio[at] * stock.final_ratio, now = car.ratio[at] * car.final_ratio;
            if (now > 0.0f) car.shift[at] = stock.shift[at] * (before / now);
            constexpr float closest = 1.02f;
            if (i > 0) car.shift[at] = std::max(car.shift[at], car.shift[at - 1] * closest);
        }
    }

    if (setup.brake_balance != 0) {
        const float all_brakes = car.brake[0] + car.brake[1];
        const float share = std::clamp(front_share(car.brake) + float(setup.brake_balance) * 0.01f, least_balance, most_balance);
        car.brake = {all_brakes * share, all_brakes * (1.0f - share)};
    }
    for (float& brake : car.brake) brake = scaled(brake, setup.brake_pressure);
    car.steering_lock = scaled(car.steering_lock, setup.steering_lock);
    return car;
}

Summary summarize(const Car& car, const Engine& engine) {
    Summary summary;
    if (!(engine.speed > 0.0f) || !(car.drag > 0.0f)) return summary;
    for (int i = 0; i < std::clamp(car.gear_count, 0, gears); ++i) {
        const float ratio = car.ratio[size_t(i)] * car.final_ratio;
        if (!(ratio > 0.0f)) continue;
        // The engine's torque is a parabola (src/game_engine.cpp), and the air's
        // resistance grows with the square of the speed: they meet once.
        // The rear wheels have to slip to push that hard.
        const auto resistance = [&](float speed) { return car.drag * speed * speed + rolling_resistance; };
        const auto engine_speed = [&](float speed) { return speed * (1.0f + resistance(speed) / (2 * tire_stiffness)) / wheel_radius * ratio; };
        const auto pulls = [&](float speed) {
            const float turning = engine_speed(speed) / engine.speed;
            const float torque = engine.power / engine.speed * (1.0f + turning - turning * turning);
            return engine_speed(speed) < rev_limit && torque * ratio / wheel_radius > resistance(speed);
        };
        float low = 0, high = rev_limit / ratio * wheel_radius;
        if (!pulls(high))
            for (int step = 0; step < 24; ++step) (pulls((low + high) * 0.5f) ? low : high) = (low + high) * 0.5f;
        summary.top_speed[size_t(i)] = high;
        summary.fastest = std::max(summary.fastest, high);
    }
    return summary;
}

std::optional<Model> model(std::span<const uint8_t> rom, int number) {
    // car_handling (src/guest_globals.h) as the cartridge holds it, and the words
    // of a row in the order of Handling in src/game_car_setup.cpp.
    constexpr size_t table = 0x918D0, words = 40;
    enum Word { FrontHeight = 4, RearHeight = 5, FrontSpring = 6, FrontDamping, RearSpring, RearDamping, Power = 14, PeakSpeed, Drag,
        FrontDownforce, RearDownforce, GearCount = 22, FirstGear = 23, Final = 30, FirstShift = 31, Lock = 37, FrontBrake, RearBrake };
    if (number < 0 || number >= models || rom.size() < table + size_t(models) * words * 4) return std::nullopt;
    const auto word = [&](int index) {
        const uint8_t* at = rom.data() + table + (size_t(number) * words + size_t(index)) * 4;
        return uint32_t(at[0]) << 24 | uint32_t(at[1]) << 16 | uint32_t(at[2]) << 8 | at[3];
    };
    const auto real = [&](int index) { return std::bit_cast<float>(word(index)); };
    Model result;
    Car& car = result.car;
    car.wheel_height = {real(FrontHeight), real(RearHeight)};
    car.spring = {real(FrontSpring), real(RearSpring)};
    car.damping = {real(FrontDamping), real(RearDamping)};
    car.downforce = {real(FrontDownforce), real(RearDownforce)};
    car.brake = {real(FrontBrake), real(RearBrake)};
    car.drag = real(Drag);
    car.final_ratio = real(Final);
    car.steering_lock = real(Lock);
    car.gear_count = int32_t(word(GearCount));
    for (int i = 0; i < gears; ++i) car.ratio[size_t(i)] = real(FirstGear + i);
    for (int i = 0; i + 1 < gears; ++i) car.shift[size_t(i)] = real(FirstShift + i);
    result.engine = {real(Power), real(PeakSpeed)};
    const bool plausible = car.gear_count >= 4 && car.gear_count <= gears && car.drag > 0.0f && car.drag < 10.0f && result.engine.speed > 100.0f && result.engine.speed < 5000.0f;
    if (!plausible) return std::nullopt;
    return result;
}

void open(const std::filesystem::path& data_dir) {
    std::lock_guard lock(mutex);
    kept.clear();
    changed = false;
    file = data_dir / "car-setups.json";
    std::ifstream in(file);
    if (!in) return;
    try {
        kept = read(in);
    } catch (const std::exception& e) {
        in.close();
        std::error_code error;
        std::filesystem::rename(file, data_dir / "car-setups.broken.json", error);
        wdc::log(wdc::LogLevel::Warn, "[wdc] car setups: %s; the file is now car-setups.broken.json\n", e.what());
    }
}
Setup setup_for(int model, int track) {
    std::lock_guard lock(mutex);
    const auto car = kept.find(model);
    if (car == kept.end()) return {};
    const auto own = car->second.by_track.find(track);
    return own != car->second.by_track.end() ? own->second : car->second.everywhere.value_or(Setup{});
}
std::optional<Setup> own_setup(int model, int track) {
    std::lock_guard lock(mutex);
    const auto car = kept.find(model);
    if (car == kept.end()) return std::nullopt;
    if (track == every_track) return car->second.everywhere;
    const auto own = car->second.by_track.find(track);
    return own != car->second.by_track.end() ? std::optional(own->second) : std::nullopt;
}
void set(int model, int track, const Setup& setup) {
    if (!known(model, track)) return;
    std::lock_guard lock(mutex);
    if (track == every_track) kept[model].everywhere = normalize(setup);
    else kept[model].by_track[track] = normalize(setup);
    changed = true;
}
void forget(int model, int track) {
    std::lock_guard lock(mutex);
    const auto car = kept.find(model);
    if (car == kept.end()) return;
    if (track == every_track) kept.erase(car);
    else car->second.by_track.erase(track);
    changed = true;
}
void save() {
    std::lock_guard lock(mutex);
    if (!changed || file.empty()) return;
    auto cars = nlohmann::json::object();
    for (const auto& [model, car] : kept) {
        auto entry = nlohmann::json::object();
        if (car.everywhere && !car.everywhere->stock()) entry["setup"] = to_json(*car.everywhere);
        for (const auto& [track, setup] : car.by_track) entry["tracks"][std::to_string(track)] = to_json(setup);
        if (!entry.empty()) cars[std::to_string(model)] = std::move(entry);
    }
    auto temporary = file;
    temporary += ".tmp";
    std::error_code error;
    {
        std::ofstream out(temporary, std::ios::trunc);
        out << nlohmann::json{{"version", 1}, {"cars", cars}}.dump(1) << '\n';
        out.close();
        if (!out) error = std::make_error_code(std::errc::io_error);
    }
    if (!error) std::filesystem::rename(temporary, file, error);
    if (error) wdc::log(wdc::LogLevel::Warn, "[wdc] could not save the car setups: %s\n", error.message().c_str());
    else changed = false;
}
int last_model() { return last; }
void raced(int model) { if (known(model, every_track)) last = model; }
}
