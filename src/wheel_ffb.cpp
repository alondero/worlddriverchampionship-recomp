#include "wheel_ffb.h"
#include "json/json.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>

namespace wdc::wheel {
namespace {
float finite(float value) { return std::isfinite(value) ? value : 0.0f; }
constexpr int lowest = -32768, highest = 32767;
}

float aligning_torque(const Steering& steering) {
    float side = 0, most = 0, demand = 0;
    for (size_t i = 0; i < 2; ++i) {
        side += finite(steering.tires.lateral[i]);
        most += std::max(finite(steering.tires.available[i]), 0.0f);
        demand = std::max(demand, std::fabs(finite(steering.tires.demand[i])));
    }
    const float moving = std::clamp((finite(steering.speed) - 0.5f) / 6.0f, 0.0f, 1.0f);
    if (most < 1.0f || moving == 0) return 0;
    // Caster gives the distance that stays; the tire's own is gone when it slides.
    const float trail = 0.3f + 0.7f * std::clamp(1.0f - demand / 2.2f, 0.0f, 1.0f);
    return std::clamp(-side / most * trail * 2.0f * moving, -1.0f, 1.0f);
}
haptics::Force force_for(const Steering& steering) {
    const float moving = std::clamp(finite(steering.speed) / 6.0f, 0.0f, 1.0f);
    return {std::clamp(aligning_torque(steering) + 0.35f * moving * std::clamp(finite(steering.jolt), -1.0f, 1.0f), -1.0f, 1.0f),
        0.15f * (1.0f - moving), 0.25f - 0.12f * moving};
}

float Filter::advance(float target, float seconds) {
    constexpr float time = 0.03f;
    target = std::clamp(finite(target), -1.0f, 1.0f);
    if (seconds > 0) value_ += (target - value_) * (1.0f - std::exp(-seconds / time));
    return value_;
}
float shaped(float torque, const Tuning& tuning) {
    float value = std::clamp(finite(torque), -1.0f, 1.0f) * std::clamp(finite(tuning.gain), 0.0f, 1.0f);
    const float least = std::clamp(finite(tuning.least), 0.0f, 0.3f), size = std::fabs(value);
    // From nothing it rises quickly to the least, so the middle has no step.
    if (least > 0) value = std::copysign(least * std::min(size / 0.02f, 1.0f) + (1.0f - least) * size, value);
    return std::clamp(tuning.reversed ? -value : value, -1.0f, 1.0f);
}

float pedal(const Axis& axis, int raw) {
    if (axis.index < 0 || axis.low == axis.high) return 0;
    constexpr float slack = 0.02f; // at both ends, where worn pedals do not get
    const float way = float(raw - axis.low) / float(axis.high - axis.low);
    return std::clamp((way - slack) / (1.0f - 2 * slack), 0.0f, 1.0f);
}
float steer(const Axis& axis, int raw, float range, float rotation) {
    if (axis.index < 0 || axis.low == axis.high) return 0;
    const float way = 1.0f - 2.0f * float(raw - axis.low) / float(axis.high - axis.low);
    range = std::isfinite(range) ? std::clamp(range, 90.0f, 1800.0f) : 900.0f;
    rotation = std::isfinite(rotation) ? std::clamp(rotation, 90.0f, 1800.0f) : 900.0f;
    return std::clamp(way * range / rotation, -1.0f, 1.0f);
}

Bindings usual_bindings(int axes) {
    Bindings b;
    b.steering = {"", axes > 0 ? 0 : -1, highest, lowest};
    // Pedals rest at their highest value. A fourth axis means the second is the clutch.
    if (axes >= 4) b.throttle = {"", 2, highest, lowest}, b.brake = {"", 3, highest, lowest};
    else if (axes == 3) b.throttle = {"", 1, highest, lowest}, b.brake = {"", 2, highest, lowest};
    return b;
}

bool found_axis(int first, int now, Axis& axis, bool centered) {
    if (std::abs(now - first) < (centered ? 12000 : 24000)) return false;
    const bool up = now > first;
    if (centered) {
        axis.low = up ? lowest : highest;
        axis.high = up ? highest : lowest;
    } else {
        axis.low = std::abs(first) < 8000 ? 0 : first < 0 ? lowest : highest;
        axis.high = up ? highest : lowest;
    }
    return true;
}

bool load(const std::filesystem::path& file, Bindings& bindings) {
    std::ifstream in(file);
    if (!in) return false;
    try {
        const auto all = nlohmann::json::parse(in);
        Bindings read;
        const auto axis = [&](const char* key, Axis& to) {
            const auto& from = all.at(key);
            to = {from.at("device").get<std::string>(), std::clamp(from.at("axis").get<int>(), -1, 255),
                std::clamp(from.at("low").get<int>(), lowest, highest), std::clamp(from.at("high").get<int>(), lowest, highest)};
        };
        axis("steering", read.steering);
        axis("throttle", read.throttle);
        axis("brake", read.brake);
        const auto& buttons = all.at("buttons");
        for (size_t i = 0; i < read.buttons.size(); ++i) read.buttons[i] = std::clamp(buttons.at(i).get<int>(), -1, 255);
        bindings = read;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
bool save(const std::filesystem::path& file, const Bindings& b) {
    const auto axis = [](const Axis& from) {
        return nlohmann::json{{"device", from.device}, {"axis", from.index}, {"low", from.low}, {"high", from.high}};
    };
    std::ofstream out(file, std::ios::trunc);
    out << nlohmann::json{{"version", 1}, {"steering", axis(b.steering)}, {"throttle", axis(b.throttle)},
        {"brake", axis(b.brake)}, {"buttons", b.buttons}}.dump(2) << '\n';
    out.close();
    return bool(out);
}
}
