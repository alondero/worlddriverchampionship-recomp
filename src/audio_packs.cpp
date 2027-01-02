#include "audio_packs.h"
#include "atomic_file.h"
#include "audio_files.h"
#include "log.h"
#include "pack_files.h"
#include "json/json.hpp"
#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <fstream>
#include <functional>
#include <mutex>
#include <numbers>
#include <thread>

namespace wdc::audio_packs {
namespace {
namespace fs = std::filesystem;
using pack_files::stays_inside, pack_files::utf8;
constexpr const char* description = "pack.json";
constexpr const char* choice_file = "selected.json";
constexpr std::uintmax_t largest_description = 1u << 20;
constexpr size_t most_bands = 16, kept_songs = 2;

struct Damaged { std::string why; };

fs::path file_in(const fs::path& folder, const nlohmann::json& value) {
    if (!value.is_string()) throw Damaged{"Its pack.json is damaged"};
    const auto name = value.get<std::string>();
    if (!stays_inside(name)) throw Damaged{"Its pack.json names a file outside the pack"};
    auto path = folder / pack_files::from_utf8(name);
    std::error_code error;
    if (!fs::is_regular_file(path, error) || !audio::is_audio_file(path)) throw Damaged{"It has no sound file " + name};
    return path;
}
float number(const nlohmann::json& object, const char* key, float least, float most, std::optional<float> otherwise = {}) {
    const auto found = object.find(key);
    if (found == object.end() && otherwise) return *otherwise;
    if (found == object.end() || !found->is_number()) throw Damaged{"Its pack.json is damaged"};
    const double value = found->get<double>();
    if (!(value >= least && value <= most)) throw Damaged{std::string("Its pack.json has a wrong ") + key};
    return float(value);
}
Band read_band(const fs::path& folder, const nlohmann::json& json) {
    if (!json.is_object() || !json.contains("file")) throw Damaged{"Its pack.json is damaged"};
    Band band;
    band.file = file_in(folder, json["file"]);
    band.rpm = number(json, "rpm", 300, 20000);
    const std::string load = json.contains("load") && json["load"].is_string() ? json["load"].get<std::string>() : "any";
    if (load != "any" && load != "on" && load != "off") throw Damaged{"Its pack.json has a wrong load"};
    band.load = load == "on" ? Load::On : load == "off" ? Load::Off : Load::Any;
    return band;
}
std::vector<Band> read_bands(const fs::path& folder, const nlohmann::json& engine, const char* key) {
    std::vector<Band> bands;
    const auto list = engine.find(key);
    if (list == engine.end()) return bands;
    if (!list->is_array() || list->size() > most_bands) throw Damaged{"Its pack.json is damaged"};
    for (const auto& band : *list) bands.push_back(read_band(folder, band));
    std::ranges::stable_sort(bands, {}, &Band::rpm);
    return bands;
}
Engine read_engine(const fs::path& folder, const nlohmann::json& json) {
    if (!json.is_object()) throw Damaged{"Its pack.json is damaged"};
    Engine engine;
    engine.volume = number(json, "volume", 0, 4, 1.0f);
    engine.loops = read_bands(folder, json, "loops");
    engine.exhaust = read_bands(folder, json, "exhaust");
    if (engine.loops.empty()) throw Damaged{"Its pack.json has an engine without loops"};
    if (json.contains("turbo")) engine.turbo = read_band(folder, json["turbo"]);
    if (json.contains("shift_up")) engine.shift_up = file_in(folder, json["shift_up"]);
    if (json.contains("shift_down")) engine.shift_down = file_in(folder, json["shift_down"]);
    return engine;
}
int whole_number(const std::string& text, int limit) {
    if (text.empty() || text.size() > 2 || !std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; })) return -1;
    const int value = std::stoi(text);
    return value < limit ? value : -1;
}

// Everything below is under this lock.
std::mutex mutex;
fs::path root;
std::string choice, trouble;
Pack current;
std::vector<Pack> from_mods;                    // the strongest first
Engines loaded_engines;
std::deque<std::pair<int, Sound>> loaded_songs; // newest last
std::map<int, bool> asked;                      // songs on their way, or that failed
uint64_t generation = 0;                        // of the choice: older work is thrown away

// Decoding a song takes up to a second, so a thread of its own does it.
class Worker {
public:
    ~Worker() {
        {
            std::lock_guard lock(mutex_);
            ends_ = true;
            work_.clear();
        }
        wake_.notify_all();
        if (thread_.joinable()) thread_.join();
    }
    void add(std::function<void()> work) {
        std::lock_guard lock(mutex_);
        if (!thread_.joinable()) thread_ = std::thread([this] { run(); });
        work_.push_back(std::move(work));
        wake_.notify_all();
    }
private:
    void run() {
        std::unique_lock lock(mutex_);
        for (;;) {
            wake_.wait(lock, [&] { return ends_ || !work_.empty(); });
            if (ends_) return;
            const auto next = std::move(work_.front());
            work_.pop_front();
            lock.unlock();
            next();
            lock.lock();
        }
    }
    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<std::function<void()>> work_;
    std::thread thread_;
    bool ends_ = false;
};
Worker worker;

Sound load(const fs::path& file, uint64_t of) {
    std::string problem;
    Sound sound;
    try {
        sound = audio::read_file(file, problem);
    } catch (const std::exception&) { // out of memory
        problem = "cannot be read";
    }
    if (sound) return sound;
    const auto message = utf8(file.filename()) + " " + problem;
    wdc::log(wdc::LogLevel::Warn, "[wdc:audio-pack] %s\n", message.c_str());
    std::lock_guard lock(mutex);
    if (of == generation) trouble = message;
    return {};
}
void load_engines(std::map<std::string, Engine> all, uint64_t of) {
    std::map<fs::path, Sound> files; // cars may share them
    const auto get = [&](const fs::path& file) -> Sound {
        if (file.empty()) return {};
        const auto [at, added] = files.try_emplace(file);
        if (added) at->second = load(file, of);
        return at->second;
    };
    for (auto& [name, engine] : all) {
        for (auto* bands : {&engine.loops, &engine.exhaust}) {
            for (auto& band : *bands) band.sound = get(band.file);
            std::erase_if(*bands, [](const Band& band) { return !band.sound; });
        }
        if (engine.turbo && !(engine.turbo->sound = get(engine.turbo->file))) engine.turbo.reset();
        engine.shift_up_sound = get(engine.shift_up);
        engine.shift_down_sound = get(engine.shift_down);
    }
    std::erase_if(all, [](const auto& entry) { return entry.second.loops.empty(); });
    std::lock_guard lock(mutex);
    if (of != generation) return;
    loaded_engines = std::make_shared<const std::map<std::string, Engine>>(std::move(all));
    wdc::log(wdc::LogLevel::Info, "[wdc:audio-pack] engines loaded: %zu\n", loaded_engines->size());
}
void choose_locked() {
    ++generation;
    current = {};
    trouble.clear();
    loaded_engines.reset();
    loaded_songs.clear();
    asked.clear();
    if (!choice.empty() && !root.empty() && stays_inside(choice)) {
        const auto folder = root / pack_files::from_utf8(choice);
        std::error_code error;
        if (fs::is_directory(folder, error)) {
            current = read(folder);
            trouble = current.problem;
            wdc::log(wdc::LogLevel::Info, "[wdc:audio-pack] %s: %zu songs, %zu engines%s%s\n", choice.c_str(), current.music.size(),
                current.engines.size(), trouble.empty() ? "" : "; ", trouble.c_str());
            if (!current.problem.empty()) current = {};
        } else {
            trouble = "The pack is missing";
        }
    }
    for (const auto& pack : from_mods) {    // what is there already is stronger
        if (!pack.problem.empty()) continue;
        current.music.insert(pack.music.begin(), pack.music.end());
        current.engines.insert(pack.engines.begin(), pack.engines.end());
    }
    if (!current.engines.empty()) worker.add([all = current.engines, of = generation] { load_engines(all, of); });
}
}

Pack read(const fs::path& folder) {
    Pack pack{.name = utf8(folder.filename()), .path = folder};
    std::error_code error;
    for (fs::directory_iterator it(folder / "music", error), end; !error && it != end; it.increment(error)) {
        const int song = whole_number(utf8(it->path().stem()), songs);
        std::error_code ignored;
        if (song >= 0 && it->is_regular_file(ignored) && audio::is_audio_file(it->path())) pack.music[song] = it->path();
    }
    const auto file = folder / description;
    if (!fs::exists(file, error)) {
        if (pack.music.empty()) pack.problem = "It has no music folder and no pack.json";
        return pack;
    }
    try {
        if (fs::file_size(file, error) > largest_description || error) throw Damaged{"Its pack.json cannot be read"};
        std::ifstream in(file, std::ios::binary);
        const auto json = nlohmann::json::parse(in, nullptr, false);
        if (!json.is_object()) throw Damaged{"Its pack.json is damaged"};
        if (const auto music = json.find("music"); music != json.end()) {
            if (!music->is_object()) throw Damaged{"Its pack.json is damaged"};
            for (const auto& [key, value] : music->items()) {
                const int song = whole_number(key, songs);
                if (song < 0) throw Damaged{"Its pack.json has no song " + key};
                pack.music[song] = file_in(folder, value);
            }
        }
        if (const auto engines = json.find("engines"); engines != json.end()) {
            if (!engines->is_object()) throw Damaged{"Its pack.json is damaged"};
            for (const auto& [key, value] : engines->items()) {
                if (key != "default" && key != "gt1" && key != "gt2" && whole_number(key, car_models) < 0) throw Damaged{"Its pack.json has no car " + key};
                pack.engines[key] = read_engine(folder, value);
            }
        }
    } catch (const Damaged& damaged) {
        pack.problem = damaged.why;
    }
    return pack;
}
std::vector<Pack> scan(const fs::path& directory) {
    std::vector<Pack> found;
    std::error_code error;
    for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
        std::error_code ignored;
        if (fs::is_directory(it->symlink_status(ignored)) && !utf8(it->path().filename()).starts_with('.')) found.push_back(read(it->path()));
    }
    std::ranges::sort(found, {}, &Pack::name);
    return found;
}
const Engine* engine_for(const std::map<std::string, Engine>& engines, int model, bool gt2) {
    for (const auto& key : {std::to_string(model), std::string(gt2 ? "gt2" : "gt1"), std::string("default")})
        if (const auto found = engines.find(key); found != engines.end()) return &found->second;
    return nullptr;
}

std::vector<Part> blend(const std::vector<Band>& bands, float rpm, float load) {
    std::vector<Part> parts;
    if (!(rpm > 0)) return parts;
    load = std::isfinite(load) ? std::clamp(load, 0.0f, 1.0f) : 0.0f;
    constexpr float quarter = std::numbers::pi_v<float> / 2;
    for (const Load kind : {Load::Any, Load::On, Load::Off}) {
        const float share = kind == Load::Any ? 1 : kind == Load::On ? std::sin(load * quarter) : std::cos(load * quarter);
        size_t below = bands.size(), above = bands.size();
        for (size_t i = 0; i < bands.size(); ++i) {
            if (bands[i].load != kind) continue;
            if (bands[i].rpm <= rpm) below = i;
            else if (above == bands.size()) above = i;
        }
        const auto add = [&](size_t i, float gain) {
            if (i < bands.size() && gain * share > 0.001f) parts.push_back({i, gain * share, rpm / bands[i].rpm});
        };
        if (below == bands.size() || above == bands.size()) {
            add(std::min(below, above), 1);
            continue;
        }
        const float way = std::log(rpm / bands[below].rpm) / std::log(bands[above].rpm / bands[below].rpm);
        add(below, std::cos(way * quarter));
        add(above, std::sin(way * quarter));
    }
    return parts;
}

void open(const fs::path& data_directory) {
    std::lock_guard lock(mutex);
    root = data_directory / "audio-packs";
    std::error_code error; // A player needs the folder to find where packs go.
    fs::create_directories(root, error);
    choice.clear();
    if (std::ifstream in(root / choice_file, std::ios::binary); in) {
        const auto json = nlohmann::json::parse(in, nullptr, false);
        if (json.is_object() && json.contains("pack") && json["pack"].is_string()) choice = json["pack"].get<std::string>();
    }
    choose_locked();
}
fs::path directory() {
    std::lock_guard lock(mutex);
    return root;
}
std::vector<Pack> rescan() {
    const auto found = scan(directory());
    std::lock_guard lock(mutex);
    if (!choice.empty() && !trouble.empty()) choose_locked(); // it may be mended
    return found;
}
std::string selected() {
    std::lock_guard lock(mutex);
    return choice;
}
void select(const std::string& name) {
    std::lock_guard lock(mutex);
    if (choice == name) return;
    choice = name;
    choose_locked();
    if (root.empty()) return;
    const nlohmann::json kept{{"version", 1}, {"pack", choice}};
    if (const auto error = files::replace(root / choice_file, kept.dump(2, ' ', false, nlohmann::json::error_handler_t::replace) + "\n")) wdc::log(wdc::LogLevel::Error, "[wdc:audio-pack] could not save the choice: %s\n", error.message().c_str());
}
std::string problem() {
    std::lock_guard lock(mutex);
    return trouble;
}
std::vector<std::string> set_mod_packs(const std::vector<fs::path>& folders) {
    std::vector<Pack> packs;
    std::vector<std::string> problems;
    for (const auto& folder : folders) problems.push_back(packs.emplace_back(read(folder)).problem);
    std::lock_guard lock(mutex);
    if (packs.empty() && from_mods.empty()) return problems;
    from_mods = std::move(packs);
    choose_locked();
    return problems;
}

bool replaces(int song) {
    std::lock_guard lock(mutex);
    if (const auto failed = asked.find(song); failed != asked.end() && !failed->second) return false;
    return current.music.contains(song);
}
Sound music(int song) {
    std::lock_guard lock(mutex);
    for (const auto& [number, sound] : loaded_songs) if (number == song) return sound;
    const auto file = current.music.find(song);
    if (file == current.music.end() || !asked.try_emplace(song, true).second) return {};
    worker.add([path = file->second, song, of = generation] {
        auto sound = load(path, of);
        std::lock_guard inner(mutex);
        if (of != generation) return;
        if (!sound) {
            asked[song] = false; // the game's own plays
            return;
        }
        asked.erase(song);
        loaded_songs.emplace_back(song, std::move(sound));
        if (loaded_songs.size() > kept_songs) loaded_songs.pop_front();
    });
    return {};
}
Engines engines() {
    std::lock_guard lock(mutex);
    return loaded_engines;
}
}
