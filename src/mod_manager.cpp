#include "mod_manager.h"
#include "atomic_file.h"
#include "log.h"
#include "pack_files.h"
#include "json/json.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>
#include <set>

namespace wdc::mods {
namespace {
namespace fs = std::filesystem;
using nlohmann::json;
using pack_files::from_utf8, pack_files::lower, pack_files::stays_inside, pack_files::utf8;
constexpr const char* description_file = "mod.json";
constexpr const char* order_file = "mods.json";
constexpr int newest_schema = 1;
constexpr size_t largest_description = 1u << 20;
constexpr size_t most_entries = 4096;       // of one kind in one mod

// What a mod may set of the picture: options of graphics.json with their limits.
struct ThemeOption { const char* key; double least, most; };
constexpr ThemeOption camera_options[] = {
    {"fov_offset", -15, 25}, {"speed_fov", 0, 100}, {"chase_distance", 60, 160}, {"chase_height", -60, 150}, {"chase_pitch", -10, 10},
    {"chase_stiffness", 50, 300}, {"camera_sway", 0, 100}, {"camera_shake", 0, 100}, {"mirror", 0, 1}, {"mirror_size", 0, 2}, {"mirror_fov", -10, 30},
};
constexpr ThemeOption hud_options[] = {
    {"hud_style", 0, 1}, {"hud_radar", 0, 1}, {"hud_delta", 0, 1}, {"hud_telemetry_bars", 0, 1}, {"hud", 0, 2},
};

struct Damaged { std::string why; };
[[noreturn]] void refuse(std::string why) { throw Damaged{std::move(why)}; }

// One line without control characters, not longer than `most` bytes.
std::string tidy(std::string text, size_t most, bool lines = false) {
    std::erase_if(text, [&](char c) { return (static_cast<unsigned char>(c) < 32 && !(lines && c == '\n')) || c == 127; });
    if (text.size() > most) {
        while (most > 0 && (static_cast<unsigned char>(text[most]) & 0xC0) == 0x80) --most; // whole characters only
        text.resize(most);
    }
    return text;
}
std::string text_of(const json& object, const char* key, size_t most, bool needed, bool lines = false) {
    const auto found = object.find(key);
    if (found == object.end()) {
        if (needed) refuse(std::string("Its mod.json has no ") + key);
        return {};
    }
    if (!found->is_string()) refuse(std::string("Its mod.json has a wrong ") + key);
    auto text = tidy(found->get<std::string>(), most, lines);
    if (needed && text.empty()) refuse(std::string("Its mod.json has no ") + key);
    return text;
}
double number(const json& value, const std::string& what, double least, double most) {
    const double result = value.is_boolean() ? double(value.get<bool>()) : value.is_number() ? value.get<double>() : NAN;
    if (!(result >= least && result <= most)) refuse("Its mod.json has a wrong " + what);
    return result;
}
int whole(const json& value, const std::string& what, int least, int most) {
    const double result = number(value, what, least, most);
    if (result != std::floor(result)) refuse("Its mod.json has a wrong " + what);
    return int(result);
}
std::optional<int> whole_number(std::string_view text, int limit) {
    if (text.empty() || text.size() > 8 || !std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; })) return std::nullopt;
    const int value = std::stoi(std::string(text));
    return value < limit ? std::optional(value) : std::nullopt;
}
bool good_id(std::string_view id) {
    return !id.empty() && id.size() <= 64 && id[0] != '.' && std::ranges::all_of(id, [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.'; });
}

// A file or folder of the mod. No step to it may be a link: it could lead anywhere.
fs::path inside(const fs::path& folder, const json& value, bool& is_folder) {
    if (!value.is_string()) refuse("Its mod.json has a wrong file name");
    const auto name = value.get<std::string>();
    if (name.empty() || !stays_inside(name)) refuse("Its mod.json names a file outside the mod: " + tidy(name, 80));
    fs::path path = folder;
    std::error_code error;
    std::string slashes = name;
    std::ranges::replace(slashes, '\\', '/');
    for (const auto& step : from_utf8(slashes)) {
        if (step.empty() || step == ".") continue;
        path /= step;
        if (fs::is_symlink(fs::symlink_status(path, error))) refuse("It uses a link: " + tidy(name, 80));
    }
    if (!pack_files::really_inside(folder, path)) refuse("Its mod.json names a file outside the mod: " + tidy(name, 80));
    const auto status = fs::status(path, error);
    is_folder = fs::is_directory(status);
    if (!is_folder && !fs::is_regular_file(status)) refuse("It has no file " + tidy(name, 80));
    return path;
}
fs::path model_file(const fs::path& folder, const json& value) {
    bool is_folder = false;
    auto path = inside(folder, value, is_folder);
    const auto extension = lower(utf8(path.extension()));
    if (is_folder || (extension != ".glb" && extension != ".gltf")) refuse("It has a model that is not a .glb or .gltf file: " + tidy(value.get<std::string>(), 80));
    return path;
}
const json& object_of(const json& value, const char* what) {
    if (!value.is_object() || value.size() > most_entries) refuse(std::string("Its mod.json has a wrong ") + what);
    return value;
}
const json& list_of(const json& value, const char* what) {
    if (!value.is_array() || value.size() > most_entries) refuse(std::string("Its mod.json has a wrong ") + what);
    return value;
}
std::map<std::string, Range> ranges_of(const json& object, const char* key) {
    std::map<std::string, Range> result;
    const auto found = object.find(key);
    if (found == object.end()) return result;
    for (const auto& [id, value] : object_of(*found, key).items()) {
        const auto range = value.is_string() ? parse_range(value.get<std::string>()) : std::nullopt;
        if (!good_id(id) || !range) refuse(std::string("Its mod.json has a wrong entry in ") + key + ": " + tidy(id, 64));
        result[id] = *range;
    }
    return result;
}
Prop read_prop(const fs::path& folder, const json& value) {
    Prop prop;
    if (!value.is_object()) {
        prop.model = model_file(folder, value);
        return prop;
    }
    if (!value.contains("model")) refuse("Its mod.json has a prop without a model");
    prop.model = model_file(folder, value["model"]);
    if (const auto turn = value.find("turn"); turn != value.end()) {
        prop.vary = turn->is_string() && turn->get<std::string>() == "vary";
        if (!prop.vary) prop.turn = float(number(*turn, "turn", -360, 360));
    }
    if (const auto scale = value.find("scale"); scale != value.end()) prop.scale = float(number(*scale, "scale", 0.01, 100));
    return prop;
}
void read_props(const fs::path& folder, const json& all, Provides& provides) {
    for (const auto& [track_text, props] : object_of(all, "props").items()) {
        const auto track = whole_number(track_text, tracks);
        if (!track) refuse("Its mod.json has no track " + tidy(track_text, 20));
        for (const auto& [name, value] : object_of(props, "props").items()) {
            const auto bad = [&, &shown = name] { refuse("Its mod.json has a wrong prop: " + tidy(shown, 40)); };
            if (name.starts_with("shape-")) {
                const auto digits = name.substr(6);
                if (digits.size() != 8 || digits.find_first_not_of("0123456789abcdef") != std::string::npos) bad();
                provides.shapes[{*track, uint32_t(std::stoul(digits, nullptr, 16))}] = read_prop(folder, value);
                continue;
            }
            std::optional<int> id;
            if (name.starts_with("object-")) {
                if (const auto at = whole_number(std::string_view(name).substr(7), 256)) id = object_id(*at);
            } else if (const auto dot = name.find('.'); dot != std::string::npos) {
                const auto section = whole_number(std::string_view(name).substr(0, dot), 4096), index = whole_number(std::string_view(name).substr(dot + 1), 256);
                if (section && index) id = prop_id(*section, *index);
            }
            if (!id) bad();
            provides.props[{*track, *id}] = read_prop(folder, value);
        }
    }
}
Theme read_theme(const json& all, std::span<const ThemeOption> options, const char* what, std::vector<std::string>& notes) {
    Theme theme;
    for (const auto& [key, value] : object_of(all, what).items()) {
        const auto known = std::ranges::find_if(options, [&, &name = key](const ThemeOption& option) { return name == option.key; });
        if (known == options.end()) notes.push_back(std::string("This version has no ") + what + " option " + tidy(key, 40) + ".");
        else theme[key] = number(value, key, known->least, known->most);
    }
    return theme;
}
std::vector<Tuning> read_tunings(const json& all) {
    std::vector<Tuning> result;
    for (const auto& value : list_of(all, "tunings")) {
        if (!value.is_object()) refuse("Its mod.json has wrong tunings");
        Tuning made;
        made.name = text_of(value, "name", 40, true);
        if (value.contains("car")) made.car = whole(value["car"], "car", 0, car_models - 1);
        if (!value.contains("setup")) refuse("Its mod.json has a tuning without a setup");
        for (const auto& [key, amount] : object_of(value["setup"], "setup").items()) {
            const auto settings = tuning::settings();
            const auto setting = std::ranges::find_if(settings, [&, &name = key](const tuning::Setting& s) { return name == s.id; });
            if (setting == settings.end()) refuse("Its mod.json has a setup with an unknown value: " + tidy(key, 40));
            setting->of(made.setup) = whole(amount, key, setting->least, setting->most);
        }
        result.push_back(std::move(made));
    }
    return result;
}
std::vector<Livery> read_liveries(const fs::path& folder, const json& all) {
    std::vector<Livery> result;
    for (const auto& value : list_of(all, "liveries")) {
        if (!value.is_object() || !value.contains("car") || !value.contains("image")) refuse("Its mod.json has wrong liveries");
        Livery made;
        made.car = whole(value["car"], "car", 0, car_models - 1);
        if (value.contains("paint")) made.paint = whole(value["paint"], "paint", 0, 255);
        bool is_folder = false;
        made.image = inside(folder, value["image"], is_folder);
        const auto extension = lower(utf8(made.image.extension()));
        if (is_folder || (extension != ".png" && extension != ".jpg" && extension != ".jpeg")) refuse("It has a livery that is not a PNG or JPEG file");
        result.push_back(std::move(made));
    }
    return result;
}
std::vector<fs::path> read_folders(const fs::path& folder, const json& all, const char* what, std::string_view archive) {
    std::vector<fs::path> result;
    for (const auto& value : list_of(all, what)) {
        bool is_folder = false;
        auto path = inside(folder, value, is_folder);
        if (!is_folder && (archive.empty() || lower(utf8(path.extension())) != archive)) refuse(std::string("It has ") + what + " that are not a folder: " + tidy(value.get<std::string>(), 80));
        result.push_back(std::move(path));
    }
    return result;
}
void read_provides(const fs::path& folder, const json& all, Mod& mod) {
    for (const auto& [kind, value] : object_of(all, "provides").items()) {
        if (kind == "cars") {
            for (const auto& [car, file] : object_of(value, "cars").items()) {
                const auto model = whole_number(car, car_models);
                if (!model) refuse("Its mod.json has no car " + tidy(car, 20));
                mod.provides.cars[*model] = model_file(folder, file);
            }
        } else if (kind == "props") read_props(folder, value, mod.provides);
        else if (kind == "textures") mod.provides.textures = read_folders(folder, value, "textures", ".rtz");
        else if (kind == "audio") mod.provides.audio = read_folders(folder, value, "audio", {});
        else if (kind == "liveries") mod.provides.liveries = read_liveries(folder, value);
        else if (kind == "tunings") mod.provides.tunings = read_tunings(value);
        else if (kind == "camera") mod.provides.camera = read_theme(value, camera_options, "camera", mod.notes);
        else if (kind == "hud") mod.provides.hud = read_theme(value, hud_options, "display", mod.notes);
        else mod.notes.push_back("This version has no use for its " + tidy(kind, 40) + ".");
    }
}
void read_description(const json& all, Mod& mod) {
    const auto schema = all["schema"];
    if (!schema.is_number_integer() || schema.get<int64_t>() < 1) refuse("Its mod.json has a wrong schema");
    mod.name = text_of(all, "name", 80, false); // first, so that the rest can be said of it
    if (mod.name.empty()) mod.name = mod.folder;
    if (schema.get<int64_t>() > newest_schema) refuse("It is made for a newer version of the game");
    mod.id = text_of(all, "id", 64, true);
    if (!good_id(mod.id)) refuse("Its mod.json has a wrong id: use small letters, digits, '-', '_' and '.'");
    text_of(all, "name", 80, true);
    mod.version_text = text_of(all, "version", 40, true);
    const auto version = parse_version(mod.version_text);
    if (!version) refuse("Its mod.json has a wrong version");
    mod.version = *version;
    mod.author = text_of(all, "author", 120, false);
    mod.description = text_of(all, "description", 2000, false, true);
    if (const auto text = text_of(all, "game", 80, false); !text.empty()) {
        const auto range = parse_range(text);
        if (!range) refuse("Its mod.json has a wrong game");
        mod.game = *range;
    }
    mod.dependencies = ranges_of(all, "dependencies");
    mod.conflicts = ranges_of(all, "conflicts");
    static constexpr std::array known{"schema", "id", "name", "version", "author", "description", "game", "dependencies", "conflicts", "provides", "$schema"};
    for (const auto& [key, value] : all.items())
        if (std::ranges::find(known, key) == known.end()) mod.notes.push_back("Its mod.json has " + tidy(key, 40) + ", which means nothing here.");
    if (const auto provides = all.find("provides"); provides != all.end()) read_provides(mod.path, *provides, mod);
}

uint64_t file_stamp(const fs::path& file) {
    std::error_code error;
    const auto time = fs::last_write_time(file, error);
    if (error) return 0;
    const auto size = fs::is_regular_file(file, error) ? fs::file_size(file, error) : 0;
    return uint64_t(time.time_since_epoch().count()) * 31 + uint64_t(error ? 0 : size);
}
uint64_t stamp_of(const Mod& mod) {
    uint64_t stamp = file_stamp(mod.path / description_file);
    const auto add = [&](const fs::path& file) { stamp = stamp * 0x100000001B3ull ^ file_stamp(file); };
    for (const auto& [car, file] : mod.provides.cars) add(file);
    for (const auto& [id, prop] : mod.provides.props) add(prop.model);
    for (const auto& [id, prop] : mod.provides.shapes) add(prop.model);
    for (const auto& livery : mod.provides.liveries) add(livery.image);
    for (const auto& folder : mod.provides.textures) {
        add(folder);
        add(folder / "rt64.json");
    }
    for (const auto& folder : mod.provides.audio) {
        // pack.json may name any file of the pack.
        std::vector<fs::path> files;
        std::error_code error;
        for (fs::recursive_directory_iterator it(folder, error), end; !error && it != end && files.size() < most_entries; it.increment(error)) files.push_back(it->path());
        std::ranges::sort(files); // a folder has no order of its own
        add(folder);
        for (const auto& file : files) add(file);
    }
    return stamp;
}

// Everything below is under this lock.
std::mutex mutex;
fs::path data_root;
Version game_version;
std::vector<Mod> found_mods;                // as they are in the folder, in the player's order
std::vector<Mod> current;                   // the same with what is wrong between them
std::vector<size_t> in_use;                 // into current, the strongest first
struct Broken { std::string problem; uint64_t stamp; };
std::map<fs::path, Broken> broken;
uint64_t changes = 0;
bool models_are_drawn = false;

struct Ranked { size_t rank; Prop prop; };
std::map<int, fs::path> cars;
std::map<std::pair<int, int>, Ranked> props;
std::map<std::pair<int, uint32_t>, Ranked> shapes;
std::map<std::pair<int, int>, std::pair<size_t, fs::path>> liveries; // by car and paint

fs::path folder_locked() { return data_root / "mods"; }

void drop_broken(Mod& mod) {
    const auto drops = [&](const fs::path& file, const std::string& what) {
        const auto found = broken.find(file);
        if (found == broken.end()) return false;
        mod.notes.push_back(what + " is not used. " + found->second.problem + ".");
        return true;
    };
    auto& own = mod.provides;
    std::erase_if(own.cars, [&](const auto& entry) { return drops(entry.second, "Car " + std::to_string(entry.first)); });
    const auto dropped = [&](const auto& entry) { return drops(entry.second.model, utf8(entry.second.model.filename())); };
    std::erase_if(own.props, dropped);
    std::erase_if(own.shapes, dropped);
    std::erase_if(own.liveries, [&](const Livery& livery) { return drops(livery.image, utf8(livery.image.filename())); });
    // A model that stands in many places needs to be named once.
    std::vector<std::string> once;
    for (auto& text : mod.notes) if (std::ranges::find(once, text) == once.end()) once.push_back(std::move(text));
    mod.notes = std::move(once);
}
void rebuild_locked() {
    current = found_mods;
    for (auto& mod : current) drop_broken(mod);
    in_use = resolve(current, game_version);
    cars.clear();
    props.clear();
    shapes.clear();
    liveries.clear();
    for (size_t rank = 0; rank < in_use.size(); ++rank) {
        const auto& own = current[in_use[rank]].provides;
        for (const auto& [car, file] : own.cars) cars.try_emplace(car, file);
        for (const auto& [id, prop] : own.props) props.try_emplace(id, rank, prop);
        for (const auto& [id, prop] : own.shapes) shapes.try_emplace(id, rank, prop);
        for (const auto& livery : own.liveries) liveries.try_emplace({livery.car, livery.paint}, rank, livery.image);
    }
    ++changes;
}
void say_locked() {
    for (const auto& mod : current)
        if (mod.enabled && !mod.problem.empty()) wdc::log(wdc::LogLevel::Warn, "[wdc:mods] %s is not used: %s\n", mod.folder.c_str(), mod.problem.c_str());
    std::string names;
    for (const size_t at : in_use) names += (names.empty() ? "" : ", ") + current[at].name + " " + current[at].version_text;
    if (!current.empty()) wdc::log(wdc::LogLevel::Info, "[wdc:mods] in use: %s\n", names.empty() ? "none" : names.c_str());
}

// Taken before the other lock, so that the consumer sees the changes in order.
std::mutex consumer_mutex;
std::function<void(const Used&)> consumer;
void tell_consumer_locked() {
    if (!consumer) return;
    Used used;
    {
        std::lock_guard lock(mutex);
        for (const size_t at : in_use) {
            const auto& mod = current[at];
            for (const auto& folder : mod.provides.textures) used.textures.push_back({mod.folder, folder, mod.stamp});
            for (const auto& folder : mod.provides.audio) used.audio.push_back({mod.folder, folder, mod.stamp});
        }
    }
    consumer(used);
}
template <typename Change> void change(Change apply) {
    std::lock_guard order(consumer_mutex);
    {
        std::lock_guard lock(mutex);
        if (!apply()) return;
        rebuild_locked();
        say_locked();
    }
    tell_consumer_locked();
}
}

std::optional<Version> parse_version(std::string_view text) {
    text = text.substr(0, text.find_first_of("-+"));
    Version version;
    for (int& part : version.part) {
        const auto dot = text.find('.');
        const auto value = whole_number(text.substr(0, dot), 1'000'000);
        if (!value) return std::nullopt;
        part = *value;
        if (dot == std::string_view::npos) return version;
        text.remove_prefix(dot + 1);
    }
    return std::nullopt; // a fourth number
}
bool Range::contains(const Version& version) const {
    return std::ranges::all_of(bounds, [&](const Bound& bound) {
        switch (bound.kind) {
        case Bound::Kind::Less: return version < bound.version;
        case Bound::Kind::AtMost: return version <= bound.version;
        case Bound::Kind::Equal: return version == bound.version;
        case Bound::Kind::AtLeast: return version >= bound.version;
        case Bound::Kind::More: return version > bound.version;
        }
        return false;
    });
}
std::optional<Range> parse_range(std::string_view text) {
    Range range{{}, std::string(text)};
    bool any = false;
    while (!text.empty()) {
        if (text[0] == ' ') {
            text.remove_prefix(1);
            continue;
        }
        const auto part = text.substr(0, text.find(' '));
        text.remove_prefix(part.size());
        any = true;
        if (part == "*") continue;
        static constexpr std::pair<std::string_view, Bound::Kind> signs[] = {
            {">=", Bound::Kind::AtLeast}, {"<=", Bound::Kind::AtMost}, {">", Bound::Kind::More}, {"<", Bound::Kind::Less}, {"=", Bound::Kind::Equal}, {"", Bound::Kind::Equal}};
        const auto sign = std::ranges::find_if(signs, [&](const auto& entry) { return part.starts_with(entry.first); });
        const auto version = parse_version(part.substr(sign->first.size()));
        if (!version) return std::nullopt;
        range.bounds.push_back({sign->second, *version});
    }
    return any ? std::optional(range) : std::nullopt;
}
uint32_t shape_add(uint32_t shape, uint8_t byte) {
    static constexpr auto table = [] {
        std::array<uint32_t, 256> made{};
        for (uint32_t i = 0; i < 256; ++i) {
            made[i] = i;
            for (int bit = 0; bit < 8; ++bit) made[i] = made[i] & 1 ? 0xEDB88320u ^ made[i] >> 1 : made[i] >> 1;
        }
        return made;
    }();
    shape = ~shape;
    return ~(table[(shape ^ byte) & 0xFF] ^ shape >> 8);
}

std::optional<Mod> read(const fs::path& folder) {
    Mod mod;
    mod.folder = mod.name = utf8(folder.filename());
    mod.path = folder;
    const auto file = folder / description_file;
    std::error_code error;
    const auto status = fs::symlink_status(file, error);
    if (!fs::exists(status)) return std::nullopt;
    try {
        if (!fs::is_regular_file(status)) refuse("Its mod.json cannot be read");
        const auto bytes = files::read(file, largest_description);
        if (!bytes) refuse("Its mod.json cannot be read");
        const auto all = json::parse(bytes->begin(), bytes->end(), nullptr, false, true);
        if (!all.is_object()) refuse("Its mod.json is damaged");
        if (!all.contains("schema")) { // one of the runtime's
            if (all.contains("game_id")) return std::nullopt;
            refuse("Its mod.json has no schema");
        }
        read_description(all, mod);
    } catch (const Damaged& damaged) {
        mod.damage = damaged.why;
    } catch (const std::exception&) {
        mod.damage = "Its mod.json is damaged";
    }
    if (!mod.damage.empty()) mod.provides = {};
    mod.stamp = stamp_of(mod);
    return mod;
}
std::vector<Mod> scan(const fs::path& directory) {
    std::vector<Mod> found;
    std::error_code error;
    for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
        std::error_code ignored;
        if (!fs::is_directory(it->symlink_status(ignored)) || utf8(it->path().filename()).starts_with('.')) continue;
        if (auto mod = read(it->path())) found.push_back(std::move(*mod));
    }
    std::ranges::sort(found, {}, &Mod::folder);

    const auto bytes = files::read(directory / order_file, largest_description);
    const auto saved = bytes ? json::parse(bytes->begin(), bytes->end(), nullptr, false) : json();
    if (!saved.is_object() || !saved.contains("mods") || !saved["mods"].is_array()) return found;
    std::vector<Mod> ordered;
    for (const auto& entry : saved["mods"]) {
        if (!entry.is_object()) continue;
        const auto folder = entry.find("folder"), enabled = entry.find("enabled");
        if (folder == entry.end() || !folder->is_string()) continue;
        const auto mod = std::ranges::find(found, folder->get<std::string>(), &Mod::folder);
        if (mod == found.end()) continue;
        mod->enabled = enabled == entry.end() || !enabled->is_boolean() || enabled->get<bool>();
        ordered.push_back(std::move(*mod));
        found.erase(mod);
    }
    std::ranges::move(found, std::back_inserter(ordered));
    return ordered;
}
bool save(const fs::path& directory, const std::vector<Mod>& mods) {
    auto list = json::array();
    for (const auto& mod : mods) list.push_back({{"folder", mod.folder}, {"enabled", mod.enabled}});
    const json kept{{"version", 1}, {"mods", list}};
    const auto error = files::replace(directory / order_file, kept.dump(2, ' ', false, json::error_handler_t::replace) + "\n");
    if (error) wdc::log(wdc::LogLevel::Error, "[wdc:mods] could not save the order of the mods: %s\n", error.message().c_str());
    return !error;
}

std::vector<size_t> resolve(std::vector<Mod>& mods, const Version& game) {
    std::map<std::string, size_t> by_id;
    for (size_t i = 0; i < mods.size(); ++i) {
        auto& mod = mods[i];
        mod.problem = mod.damage;
        if (!mod.enabled || !mod.problem.empty()) continue;
        if (!mod.game.contains(game)) mod.problem = "It is for version " + mod.game.text + " of the game";
        else if (const auto [at, added] = by_id.try_emplace(mod.id, i); !added) mod.problem = "It is there twice: " + mods[at->second].folder + " has the same id";
    }
    // Leaving one mod out can only ever leave out more, so this ends.
    const auto find = [&](const std::string& id) -> Mod* {
        const auto at = by_id.find(id);
        return at == by_id.end() ? nullptr : &mods[at->second];
    };
    const auto check_dependencies = [&] {
        for (bool again = true; again;) {
            again = false;
            for (auto& mod : mods) {
                if (!mod.usable()) continue;
                for (const auto& [id, range] : mod.dependencies) {
                    const Mod* other = find(id);
                    if (other && other->usable() && range.contains(other->version)) continue;
                    const auto known = std::ranges::find(mods, id, &Mod::id);
                    mod.problem = known == mods.end() ? "It needs the mod " + id + ", which is not here" :
                        !range.contains(known->version) ? "It needs version " + range.text + " of " + known->name :
                        !known->enabled ? "It needs " + known->name + ", which is off" : "It needs " + known->name + ", which cannot be used";
                    again = true;
                    break;
                }
            }
        }
    };
    const auto against = [](const Mod& mod, const Mod& other) {
        const auto at = mod.conflicts.find(other.id);
        return at != mod.conflicts.end() && at->second.contains(other.version);
    };
    const auto drop_one = [&] { // the weakest of the strongest pair that do not go together
        for (size_t weak = 0; weak < mods.size(); ++weak)
            for (size_t strong = 0; strong < weak && mods[weak].usable(); ++strong)
                if (mods[strong].usable() && (against(mods[weak], mods[strong]) || against(mods[strong], mods[weak]))) {
                    mods[weak].problem = "It does not go together with " + mods[strong].name;
                    return true;
                }
        return false;
    };
    do check_dependencies();
    while (drop_one());

    std::vector<size_t> order, left;
    for (size_t i = 0; i < mods.size(); ++i) if (mods[i].usable()) left.push_back(i);
    while (!left.empty()) {
        auto next = std::ranges::find_if(left, [&](size_t candidate) {
            return std::ranges::none_of(left, [&](size_t other) { return other != candidate && mods[other].dependencies.contains(mods[candidate].id); });
        });
        if (next == left.end()) next = left.begin(); // they need each other
        order.push_back(*next);
        left.erase(next);
    }

    std::map<int, size_t> car_from;
    std::set<std::pair<int, int>> taken_props;
    std::set<std::pair<int, uint32_t>> taken_shapes;
    for (const size_t at : order) {
        auto& mod = mods[at];
        for (const auto& [car, file] : mod.provides.cars)
            if (const auto [winner, added] = car_from.try_emplace(car, at); !added) mod.notes.push_back("Car " + std::to_string(car) + " comes from " + mods[winner->second].name + " instead.");
        size_t lost = 0;
        for (const auto& [id, prop] : mod.provides.props) lost += !taken_props.insert(id).second;
        for (const auto& [id, prop] : mod.provides.shapes) lost += !taken_shapes.insert(id).second;
        if (lost) mod.notes.push_back(std::to_string(lost) + (lost == 1 ? " of its props comes" : " of its props come") + " from a mod above it instead.");
    }
    return order;
}

void open(const fs::path& data_directory, std::string_view version) {
    change([&] {
        data_root = data_directory;
        game_version = parse_version(version).value_or(Version{});
        std::error_code error; // A player needs the folder to find where mods go.
        fs::create_directories(folder_locked(), error);
        broken.clear();
        found_mods = scan(folder_locked());
        return true;
    });
}
void rescan() {
    change([] {
        auto found = scan(folder_locked());
        const bool mended = std::erase_if(broken, [](const auto& entry) { return file_stamp(entry.first) != entry.second.stamp; }) != 0;
        if (found == found_mods && !mended) return false;
        found_mods = std::move(found);
        return true;
    });
}
fs::path directory() {
    std::lock_guard lock(mutex);
    return folder_locked();
}
std::vector<Mod> list() {
    std::lock_guard lock(mutex);
    return current;
}
void set_enabled(const std::string& folder, bool enabled) {
    change([&] {
        const auto mod = std::ranges::find(found_mods, folder, &Mod::folder);
        if (mod == found_mods.end() || mod->enabled == enabled) return false;
        mod->enabled = enabled;
        std::erase_if(broken, [&](const auto& entry) { return std::mismatch(mod->path.begin(), mod->path.end(), entry.first.begin(), entry.first.end()).first == mod->path.end(); });
        save(folder_locked(), found_mods);
        return true;
    });
}
void move(const std::string& folder, int places) {
    change([&] {
        const auto mod = std::ranges::find(found_mods, folder, &Mod::folder);
        if (mod == found_mods.end()) return false;
        const auto from = mod - found_mods.begin();
        const auto to = std::clamp<std::ptrdiff_t>(from + places, 0, std::ptrdiff_t(found_mods.size()) - 1);
        if (to == from) return false;
        if (to < from) std::rotate(found_mods.begin() + to, mod, mod + 1);
        else std::rotate(mod, mod + 1, found_mods.begin() + to + 1);
        save(folder_locked(), found_mods);
        return true;
    });
}
void report_problem(const fs::path& file, std::string problem) {
    std::lock_guard lock(mutex);
    wdc::log(wdc::LogLevel::Warn, "[wdc:mods] %s is not used: %s\n", utf8(file.filename()).c_str(), problem.c_str());
    while (problem.ends_with('.')) problem.pop_back();
    if (!broken.try_emplace(file, std::move(problem), file_stamp(file)).second) return;
    rebuild_locked();
}
void set_models_drawn(bool drawn) {
    std::lock_guard lock(mutex);
    if (std::exchange(models_are_drawn, drawn) != drawn) ++changes;
}
bool models_drawn() {
    std::lock_guard lock(mutex);
    return models_are_drawn;
}
uint64_t revision() {
    std::lock_guard lock(mutex);
    return changes;
}

std::optional<fs::path> car_model(int model_id) {
    std::lock_guard lock(mutex);
    const auto found = cars.find(model_id);
    return found == cars.end() ? std::nullopt : std::optional(found->second);
}
std::optional<Prop> prop(int track, int prop, std::optional<uint32_t> shape) {
    std::lock_guard lock(mutex);
    const auto by_number = props.find({track, prop});
    const auto by_shape = shape ? shapes.find({track, *shape}) : shapes.end();
    if (by_number != props.end() && (by_shape == shapes.end() || by_number->second.rank <= by_shape->second.rank)) return by_number->second.prop;
    if (by_shape != shapes.end()) return by_shape->second.prop;
    return std::nullopt;
}
std::optional<fs::path> prop_model(int track, int number) {
    const auto found = prop(track, number);
    return found ? std::optional(found->model) : std::nullopt;
}
bool has_props(int track) {
    std::lock_guard lock(mutex);
    const auto any = [&](const auto& all) {
        const auto first = all.lower_bound({track, 0});
        return first != all.end() && first->first.first == track;
    };
    return any(props) || any(shapes);
}
std::optional<fs::path> car_livery(int model_id, int paint) {
    std::lock_guard lock(mutex);
    const auto own = liveries.find({model_id, paint}), every = liveries.find({model_id, -1});
    if (own != liveries.end() && (every == liveries.end() || own->second.first <= every->second.first)) return own->second.second;
    return every == liveries.end() ? std::nullopt : std::optional(every->second.second);
}
std::vector<Tuning> tunings(int model_id) {
    std::lock_guard lock(mutex);
    std::vector<Tuning> result;
    for (const size_t at : in_use)
        for (const auto& tuning : current[at].provides.tunings)
            if (tuning.car < 0 || tuning.car == model_id) result.push_back(tuning);
    return result;
}
void set_consumer(std::function<void(const Used&)> use) {
    std::lock_guard order(consumer_mutex);
    consumer = std::move(use);
    tell_consumer_locked();
}
}
