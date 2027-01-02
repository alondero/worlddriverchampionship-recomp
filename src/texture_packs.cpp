#include "texture_packs.h"
#include "atomic_file.h"
#include "log.h"
#include "pack_files.h"
#include "json/json.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>

namespace wdc::texture_packs {
namespace {
namespace fs = std::filesystem;
constexpr const char* order_file = "packs.json";
constexpr const char* database_file = "rt64.json";
constexpr std::uintmax_t largest_database = 64u << 20;

std::mutex mutex;
fs::path data_root;
std::vector<Pack> current, from_mods;
uint64_t changes = 0;
bool dump = false;

using pack_files::stays_inside, pack_files::utf8;
std::string check_folder(const fs::path& folder) {
    std::error_code error;
    const auto database = folder / database_file;
    const auto status = fs::symlink_status(database, error);
    if (!fs::exists(status)) return {}; // its files are named after the textures
    if (!fs::is_regular_file(status) || fs::file_size(database, error) > largest_database || error)
        return "Its rt64.json cannot be read";
    std::ifstream in(database, std::ios::binary);
    const std::string bytes{std::istreambuf_iterator<char>(in), {}};
    return in.bad() ? "Its rt64.json cannot be read" : check_database(bytes);
}
std::string check_archive(const fs::path& file) {
    char magic[4]{};
    std::ifstream in(file, std::ios::binary);
    if (!in.read(magic, sizeof magic) || std::memcmp(magic, "PK", 2)) return "It is not a texture pack file";
    return {};
}
void changed_locked() {
    ++changes;
    if (!data_root.empty()) save(data_root / "texture-packs", current);
}
}

std::string check_database(std::string_view text) {
    const auto json = nlohmann::json::parse(text, nullptr, false);
    if (!json.is_object()) return "Its rt64.json is damaged";
    const auto textures = json.find("textures");
    if (textures == json.end()) return {};
    if (!textures->is_array()) return "Its rt64.json is damaged";
    for (const auto& texture : *textures) {
        if (!texture.is_object()) return "Its rt64.json is damaged";
        const auto path = texture.find("path");
        if (path == texture.end()) continue;
        if (!path->is_string()) return "Its rt64.json is damaged";
        if (!stays_inside(path->get<std::string>())) return "Its rt64.json names a file outside the pack";
    }
    return {};
}

std::vector<Pack> scan(const fs::path& directory) {
    std::vector<Pack> found;
    std::error_code error;
    for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
        std::error_code ignored;
        const auto status = it->symlink_status(ignored);
        const auto name = utf8(it->path().filename());
        if (name.starts_with('.')) continue;
        if (fs::is_directory(status)) {
            found.push_back({name, it->path(), true, check_folder(it->path()), false});
        } else if (fs::is_regular_file(status)) {
            const auto extension = pack_files::lower(utf8(it->path().extension()));
            if (extension == ".rtz") found.push_back({name, it->path(), true, check_archive(it->path()), false});
        }
    }
    std::ranges::sort(found, {}, &Pack::name);

    nlohmann::json saved;
    if (std::ifstream in(directory / order_file, std::ios::binary); in) saved = nlohmann::json::parse(in, nullptr, false);
    if (!saved.is_object() || !saved.contains("packs") || !saved["packs"].is_array()) return found;
    std::vector<Pack> ordered;
    for (const auto& entry : saved["packs"]) {
        if (!entry.is_object()) continue;
        const auto name = entry.find("name"), enabled = entry.find("enabled");
        if (name == entry.end() || !name->is_string()) continue;
        const auto pack = std::ranges::find(found, name->get<std::string>(), &Pack::name);
        if (pack == found.end()) continue;
        pack->enabled = enabled == entry.end() || !enabled->is_boolean() || enabled->get<bool>();
        ordered.push_back(std::move(*pack));
        found.erase(pack);
    }
    std::ranges::move(found, std::back_inserter(ordered));
    return ordered;
}
bool save(const fs::path& directory, const std::vector<Pack>& packs) {
    auto list = nlohmann::json::array();
    for (const auto& pack : packs) list.push_back({{"name", pack.name}, {"enabled", pack.enabled}});
    const nlohmann::json kept{{"version", 1}, {"packs", list}};
    const auto error = files::replace(directory / order_file, kept.dump(2, ' ', false, nlohmann::json::error_handler_t::replace) + "\n");
    if (error) wdc::log(wdc::LogLevel::Error, "[wdc:textures] could not save the order of the texture packs: %s\n", error.message().c_str());
    return !error;
}

void open(const fs::path& data_directory) {
    {
        std::lock_guard lock(mutex);
        data_root = data_directory;
        const char* value = std::getenv("WDC_DUMP_TEXTURES");
        dump = value && !std::strcmp(value, "1");
        std::error_code error; // A player needs the folder to find where packs go.
        fs::create_directories(data_root / "texture-packs", error);
    }
    rescan();
}
void rescan() {
    std::lock_guard lock(mutex);
    auto found = scan(data_root / "texture-packs");
    for (auto& pack : found) {
        const auto old = std::ranges::find(current, pack.name, &Pack::name);
        if (old == current.end() || !old->refused || !pack.problem.empty()) continue;
        pack.problem = old->problem;
        pack.refused = true;
    }
    if (found == current) return;
    current = std::move(found);
    ++changes;
}
fs::path directory() {
    std::lock_guard lock(mutex);
    return data_root / "texture-packs";
}
std::vector<Pack> packs() {
    std::lock_guard lock(mutex);
    return current;
}
void set_enabled(const std::string& name, bool enabled) {
    std::lock_guard lock(mutex);
    const auto pack = std::ranges::find(current, name, &Pack::name);
    if (pack == current.end() || pack->enabled == enabled) return;
    pack->enabled = enabled;
    if (enabled && pack->refused) {
        pack->problem.clear();
        pack->refused = false;
    }
    changed_locked();
}
void move(const std::string& name, int places) {
    std::lock_guard lock(mutex);
    const auto pack = std::ranges::find(current, name, &Pack::name);
    if (pack == current.end()) return;
    const auto from = pack - current.begin();
    const auto to = std::clamp<std::ptrdiff_t>(from + places, 0, std::ptrdiff_t(current.size()) - 1);
    if (to == from) return;
    if (to < from) std::rotate(current.begin() + to, pack, pack + 1);
    else std::rotate(pack, pack + 1, current.begin() + to + 1);
    changed_locked();
}
void report_problem(const std::string& name, std::string problem) {
    std::lock_guard lock(mutex);
    auto pack = std::ranges::find(current, name, &Pack::name);
    if (pack == current.end()) {
        pack = std::ranges::find(from_mods, name, &Pack::name);
        if (pack == from_mods.end()) return;
    }
    pack->problem = std::move(problem);
    pack->refused = true;
}
uint64_t revision() {
    std::lock_guard lock(mutex);
    return changes;
}
void set_mod_packs(std::vector<Pack> packs) {
    for (auto& pack : packs)
        if (pack.problem.empty()) pack.problem = std::filesystem::is_directory(pack.path) ? check_folder(pack.path) : check_archive(pack.path);
    std::lock_guard lock(mutex);
    if (packs == from_mods) return;
    from_mods = std::move(packs);
    ++changes;
}
std::vector<Pack> mod_packs() {
    std::lock_guard lock(mutex);
    return from_mods;
}
std::vector<Pack> load_order() {
    std::lock_guard lock(mutex);
    std::vector<Pack> order;
    for (auto pack = from_mods.rbegin(); pack != from_mods.rend(); ++pack)
        if (pack->usable()) order.push_back(*pack);
    for (auto pack = current.rbegin(); pack != current.rend(); ++pack)
        if (pack->usable()) order.push_back(*pack);
    return order;
}
bool dumping() {
    std::lock_guard lock(mutex);
    return dump;
}
void set_dumping(bool on) {
    std::lock_guard lock(mutex);
    dump = on;
}
fs::path dump_directory() {
    std::lock_guard lock(mutex);
    return data_root / "texture-dump";
}
}
