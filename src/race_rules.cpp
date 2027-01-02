#include "race_rules.h"
#include "guest_memory.h"
#include "atomic_file.h"
#include "log.h"
#include "race_globals.h"
#include "json/json.hpp"
#include <algorithm>
#include <fstream>
#include <mutex>
#include <vector>

namespace wdc::race_rules {
namespace {
std::mutex mutex;                    // `chosen` only; the rest belongs to the game thread
assists::Tuning chosen;

struct Kept { uint64_t recording; Rules rules; };
std::vector<Kept> kept;              // the newest last
constexpr std::size_t most_kept = 256;
std::filesystem::path file;          // empty: not saved

// A ghost keeps as much of a recording as this (src/game_career_races.cpp), so
// no more of it tells recordings apart.
constexpr uint32_t ghost_bytes = layout::recording_bytes, length_bytes = 4;

// FNV-1a over the recording in word-swapped RDRAM: a u32 length, itself
// included, then the runs. 0 when it is no recording.
uint64_t identify(const uint8_t* rdram, uint32_t recording) {
    if (recording < guest::ram || (recording & 3) || recording - guest::ram > guest::ram_bytes - ghost_bytes) return 0;
    const uint32_t length = render::race::word(rdram, recording);
    if (length <= length_bytes || length > 2 * ghost_bytes) return 0;
    uint64_t hash = 0xCBF29CE484222325u;
    for (uint32_t i = 0; i < std::min(length, ghost_bytes); ++i)
        hash = (hash ^ rdram[(recording - guest::ram + i) ^ 3]) * 0x100000001B3u;
    return hash ? hash : 1;
}

Rules rules_of(const uint8_t* rdram, uint32_t recording) {
    const uint64_t id = identify(rdram, recording);
    const auto found = std::find_if(kept.begin(), kept.end(), [&](const Kept& entry) { return entry.recording == id; });
    return id != 0 && found != kept.end() ? found->rules : Rules{};
}

// The race's own car and, unless a ghost drives it, the second person's.
void take(const Rules& rules) {
    race.rules = rules;
    race.cars[0] = rules.driving;
    race.setups[0] = rules.setups[0];
    if (!race.ghost) {
        race.cars[1] = rules.driving;
        race.setups[1] = rules.setups[1];
    } else {
        race.rules.countdown = race.ghost_countdown;
    }
    race.tuned = !race.cars[0].stock() || !race.cars[1].stock();
}

nlohmann::json to_json(const Rules& r) {
    nlohmann::json j{{"abs", int(r.driving.abs)}, {"traction", int(r.driving.traction)},
        {"stability", int(r.driving.stability)}, {"handling", int(r.driving.handling)}, {"linearity", r.driving.linearity},
        {"speed_sensitivity", r.driving.speed_sensitivity}, {"pace", r.pace}, {"catch_up", r.catch_up}, {"countdown", int(r.countdown)}};
    if (r.own_plans) j["own_plans"] = true;
    if (r.wet) j["wet"] = true;
    for (size_t i = 0; i < r.setups.size(); ++i)
        for (const auto& setting : tuning::settings())
            if (const int value = setting.of(r.setups[i])) j["setups"][std::to_string(i)][setting.id] = value;
    return j;
}
Rules from_json(const nlohmann::json& j) {
    const auto small = [&](const char* key) { return uint8_t(std::clamp(j.at(key).get<int>(), 0, 255)); };
    Rules r;
    r.driving.abs = assists::Level(small("abs"));
    r.driving.traction = assists::Level(small("traction"));
    r.driving.stability = assists::Level(small("stability"));
    r.driving.handling = assists::Handling(small("handling"));
    r.driving.linearity = j.at("linearity").get<float>();
    r.driving.speed_sensitivity = j.at("speed_sensitivity").get<float>();
    r.driving = assists::normalize(r.driving);
    race_config::Choices c;
    c.pace = std::clamp(j.at("pace").get<int>(), 0, 1000);
    c.countdown = race_config::Countdown(small("countdown"));
    c = race_config::normalize(c);
    r.pace = c.pace;
    r.countdown = c.countdown;
    r.catch_up = j.at("catch_up").get<bool>();
    r.own_plans = j.value("own_plans", false);
    r.wet = j.value("wet", false);
    if (const auto setups = j.find("setups"); setups != j.end())
        for (size_t i = 0; i < r.setups.size(); ++i)
            if (const auto own = setups->find(std::to_string(i)); own != setups->end()) {
                for (const auto& setting : tuning::settings()) setting.of(r.setups[i]) = own->value(setting.id, 0);
                r.setups[i] = tuning::normalize(r.setups[i]);
            }
    return r;
}
nlohmann::json to_json(const Kept& entry) {
    auto j = to_json(entry.rules);
    j["recording"] = std::to_string(entry.recording);
    return j;
}
Kept kept_from_json(const nlohmann::json& j) { return {std::stoull(j.at("recording").get<std::string>()), from_json(j)}; }

void save() {
    if (file.empty()) return;
    nlohmann::json recordings = nlohmann::json::array();
    for (const Kept& entry : kept) recordings.push_back(to_json(entry));
    if (const auto error = files::replace(file, nlohmann::json{{"version", 1}, {"recordings", recordings}}.dump(1) + "\n")) wdc::log(wdc::LogLevel::Warn, "[wdc] could not save the rules of recordings: %s\n", error.message().c_str());
}
}

void configure(const assists::Tuning& tuning) {
    std::lock_guard lock(mutex);
    chosen = assists::normalize(tuning);
}

void reset() {
    race = {};
    abs_active = traction_active = false;
    race_config::take_restart_request();
}

void begin_recording(const Entry& entry) {
    const auto choices = race_config::chosen();
    Rules rules{{}, {}, choices.pace, choices.catch_up, choices.countdown, race_config::rains(choices.weather), entry.models[1] != -1};
    for (size_t i = 0; i < rules.setups.size(); ++i) rules.setups[i] = tuning::setup_for(entry.models[i], entry.track);
    tuning::raced(entry.models[0]);
    {
        std::lock_guard lock(mutex);
        rules.driving = chosen;
    }
    take(rules);
}

void begin_online(int pace, bool wet, const std::array<assists::Tuning, 8>& driving, const std::array<tuning::Setup, 8>& setups) {
    race.rules = {};
    race.rules.pace = pace;
    race.rules.wet = wet;
    race.rules.catch_up = false;
    race.ghost = race.ghost_wet = false;
    race.tuned = false;
    for (size_t i = 0; i < driving.size(); ++i) {
        race.cars[i] = driving[i];
        race.setups[i] = setups[i];
        race.tuned |= !driving[i].stock();
    }
}
assists::Tuning configured() {
    std::lock_guard lock(mutex);
    return chosen;
}

void begin_playback(const uint8_t* rdram, uint32_t recording, bool ghost) {
    const Rules rules = rules_of(rdram, recording);
    if (!ghost) return take(rules);
    // A ghost's pads were recorded from the start of its own countdown, so the
    // race against it begins with the same one.
    race.ghost = true;
    race.ghost_countdown = rules.countdown;
    race.ghost_wet = rules.wet;
    race.cars[1] = rules.driving;
    race.setups[1] = rules.setups[0];
}

void keep(const uint8_t* rdram, uint32_t recording) {
    const uint64_t id = identify(rdram, recording);
    if (id == 0) return;
    const auto removed = std::erase_if(kept, [&](const Kept& entry) { return entry.recording == id; });
    if (!race.rules.stock()) {
        kept.push_back({id, race.rules});
        if (kept.size() > most_kept) kept.erase(kept.begin());
    } else if (removed == 0) {
        return;
    }
    save();
}

std::string to_text(const Rules& rules) { return rules.stock() ? std::string{} : to_json(rules).dump(); }
Rules from_text(const std::string& text) { return text.empty() ? Rules{} : from_json(nlohmann::json::parse(text)); }
void adopt(const uint8_t* rdram, uint32_t recording, const std::string& text) {
    const uint64_t id = identify(rdram, recording);
    if (id == 0) return;
    Rules rules;
    try {
        rules = from_text(text);
    } catch (const std::exception& e) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] the rules of a recording cannot be used: %s\n", e.what());
    }
    std::erase_if(kept, [&](const Kept& entry) { return entry.recording == id; });
    if (rules.stock()) return;
    kept.push_back({id, rules});
    if (kept.size() > most_kept) kept.erase(kept.begin());
}

void open(const std::filesystem::path& path) {
    kept.clear();
    file = path;
    std::ifstream in(path);
    if (!in) return;
    try {
        const auto j = nlohmann::json::parse(in);
        if (j.at("version").get<int>() != 1) throw std::runtime_error("unsupported version");
        for (const auto& entry : j.at("recordings")) kept.push_back(kept_from_json(entry));
        if (kept.size() > most_kept) kept.erase(kept.begin(), kept.end() - most_kept);
    } catch (const std::exception& e) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] rules of recordings: %s; they are not saved in this session\n", e.what());
        kept.clear();
        file.clear();
    }
}

std::string describe(const Rules& rules) {
    std::string text;
    const auto add = [&](const std::string& part) { text += (text.empty() ? "" : ", ") + part; };
    const auto level = [&](const char* name, assists::Level value) {
        if (value != assists::Level::Off) add(std::string(name) + (value == assists::Level::High ? " high" : " low"));
    };
    level("ABS", rules.driving.abs);
    level("TCS", rules.driving.traction);
    level("ESC", rules.driving.stability);
    if (rules.driving.handling == assists::Handling::Balanced) add("balanced handling");
    if (!rules.setups[0].stock()) add("car setup");
    if (rules.pace != 100) add("rivals " + std::to_string(rules.pace) + "%");
    if (!rules.catch_up) add("no catch-up");
    if (rules.wet) add("wet road");
    if (rules.driving.linearity != 1.0f || rules.driving.speed_sensitivity != 1.0f) add("steering curve");
    return text;
}
}
