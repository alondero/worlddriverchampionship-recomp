#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

// HD texture packs in <data directory>/texture-packs: each folder or .rtz file
// there is a pack. packs.json beside them keeps the player's order and which
// ones are off. docs/configuration.md tells players and pack makers the rest.
namespace wdc::texture_packs {
struct Pack {
    std::string name;            // of the folder or file, UTF-8
    std::filesystem::path path;
    bool enabled = true;
    std::string problem;         // why it cannot be used, empty if it can
    bool refused = false;        // the problem is the renderer's, found while loading
    bool usable() const { return enabled && problem.empty(); }
    bool operator==(const Pack&) const = default;
};

// What is wrong with the contents of a pack's rt64.json, or nothing. Every path
// in it must stay inside the pack.
std::string check_database(std::string_view json);
// The packs in `directory`, the saved order first and new ones after them by
// name. Links and hidden files are left out.
std::vector<Pack> scan(const std::filesystem::path& directory);
bool save(const std::filesystem::path& directory, const std::vector<Pack>& packs);

// The player's own. Safe from any thread. Every change is saved and raises
// `revision`, which the renderer watches.
void open(const std::filesystem::path& data_directory);
void rescan();
std::filesystem::path directory();
std::vector<Pack> packs();
void set_enabled(const std::string& name, bool enabled);
void move(const std::string& name, int places); // negative: earlier, so it wins over more packs
// The renderer could not open it. Turning the pack off and on tries again.
void report_problem(const std::string& name, std::string problem);
uint64_t revision();
// The packs that mods bring (src/mod_manager.h), the strongest first. The player's
// own win over them. Raises `revision` if something changed.
void set_mod_packs(std::vector<Pack> packs);
std::vector<Pack> mod_packs();
// The usable packs in the order RT64 wants: a later one wins. Mods' come first.
std::vector<Pack> load_order();

// Writes each texture that the game draws to <data directory>/texture-dump, until
// the game closes. WDC_DUMP_TEXTURES=1 starts with it on.
bool dumping();
void set_dumping(bool on);
std::filesystem::path dump_directory();
}
