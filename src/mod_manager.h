#pragma once
#include "game_tuning.h"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Mods in <data directory>/mods: each folder there with a mod.json that has a
// "schema" is one. mods.json beside them keeps the player's order and which ones
// are off. Everything in a mod is data, and nothing of it changes a race by itself,
// so recordings stay valid. docs/modding.md tells modders and players the rest.
//
// The runtime's own experimental code mods (.nrm, or a folder with a mod.json for
// it) live in the same folder; they are not looked at here.
namespace wdc::mods {
// A version has up to three numbers. What follows a '-' or '+' does not count.
struct Version {
    int part[3] = {0, 0, 0};
    auto operator<=>(const Version&) const = default;
};
std::optional<Version> parse_version(std::string_view text);
// Such as ">=1.2 <2", "1.0.3" or "*". All of its parts have to hold.
struct Bound {
    enum class Kind { Less, AtMost, Equal, AtLeast, More } kind;
    Version version;
    bool operator==(const Bound&) const = default;
};
struct Range {
    std::vector<Bound> bounds;
    std::string text;
    bool contains(const Version& version) const;
    bool operator==(const Range&) const = default;
};
std::optional<Range> parse_range(std::string_view text);

// Props have numbers that stay the same in the verified game: section * 256 + the
// place in the section's list, from `prop_id`, or `object_id` for the objects that
// move. A mod may also name a model by its `shape`, wherever it stands on a track.
inline constexpr int car_models = 35, tracks = 13, objects_start = 1 << 24;
constexpr int prop_id(int section, int index) { return section * 256 + index; }
constexpr int object_id(int number) { return objects_start + number; }
// CRC-32 of the model's points, then its polygons, in the cartridge's byte order.
uint32_t shape_add(uint32_t shape, uint8_t byte); // starts with 0
struct Prop {
    std::filesystem::path model;
    float turn = 0;             // degrees to the left seen from above; what it replaces turned to the camera
    bool vary = false;          // each one stands at a turn of its own instead
    float scale = 1;
    bool operator==(const Prop&) const = default;
};
struct Livery {                 // of a car that a mod's model replaces
    int car = 0, paint = -1;    // -1 for every paint of the car
    std::filesystem::path image; // for the material that is called "livery"
    bool operator==(const Livery&) const = default;
};
struct Tuning {                 // a setup to choose in the garage
    std::string name;
    int car = -1;               // -1 for every car
    tuning::Setup setup;
    bool operator==(const Tuning&) const = default;
};
using Theme = std::map<std::string, double>; // options of graphics.json

struct Provides {
    std::map<int, std::filesystem::path> cars;
    std::map<std::pair<int, int>, Prop> props;        // by track and number
    std::map<std::pair<int, uint32_t>, Prop> shapes;  // by track and shape
    std::vector<std::filesystem::path> textures, audio; // folders, or .rtz files for textures
    std::vector<Livery> liveries;
    std::vector<Tuning> tunings;
    Theme camera, hud;
    bool operator==(const Provides&) const = default;
};
struct Mod {
    std::string folder;         // its name in the folder, UTF-8
    std::filesystem::path path;
    std::string id, name, version_text, author, description;
    Version version;
    Range game;                 // versions of this port
    std::map<std::string, Range> dependencies, conflicts; // by id
    Provides provides;
    bool enabled = true;
    std::string damage;         // what is wrong with its own files, empty if nothing
    std::string problem;        // why it is not used although it is on: the above, or the other mods
    std::vector<std::string> notes; // what is used differently from what it says, for the player
    uint64_t stamp = 0;         // changes when one of its files does
    bool usable() const { return enabled && problem.empty(); }
    bool operator==(const Mod&) const = default;
};

// Reads the mod in a folder. Nothing if it is not one of these mods.
std::optional<Mod> read(const std::filesystem::path& folder);
// The mods in `directory`, the saved order first and new ones after them by name.
std::vector<Mod> scan(const std::filesystem::path& directory);
bool save(const std::filesystem::path& directory, const std::vector<Mod>& mods);
// Sets `problem` and the notes about overrides of every mod, and returns the usable
// ones, the strongest first. The order is the player's, but a mod comes before
// those that it depends on.
std::vector<size_t> resolve(std::vector<Mod>& mods, const Version& game);

// The player's own. Safe from any thread. Every change is saved and raises
// `revision`, which the renderer watches.
void open(const std::filesystem::path& data_directory, std::string_view game_version);
void rescan();                  // also notices files that changed
std::filesystem::path directory();
std::vector<Mod> list();        // in the player's order
void set_enabled(const std::string& folder, bool enabled);
void move(const std::string& folder, int places); // negative: earlier, so it wins over more mods
// A file that a query gave could not be loaded. It is not given again until it
// changes or its mod is turned off and on; the next mod's, or the game's own, is
// used instead. Raises `revision`, so ask again.
void report_problem(const std::filesystem::path& file, std::string problem);
uint64_t revision();
// Whether the renderer in use draws car and prop models. It says so; the Mods page
// tells the player if it does not. Any thread. False until then.
void set_models_drawn(bool drawn);
bool models_drawn();

std::optional<std::filesystem::path> car_model(int model_id);
std::optional<std::filesystem::path> prop_model(int track, int prop);
// The same with how it stands. A number wins over a shape within one mod.
std::optional<Prop> prop(int track, int prop, std::optional<uint32_t> shape = {});
bool has_props(int track);      // false: no need to work out shapes
std::optional<std::filesystem::path> car_livery(int model_id, int paint);
std::vector<Tuning> tunings(int model_id); // for a car, those for any car too

// Called with what is in use after every change, also by `open`, on the thread
// that made it. src/mod_packs.cpp passes it on to the texture and sound packs.
struct Pack {
    std::string mod;            // its folder's name
    std::filesystem::path path;
    uint64_t stamp;             // of the mod, see there
    bool operator==(const Pack&) const = default;
};
struct Used { std::vector<Pack> textures, audio; }; // the strongest first
void set_consumer(std::function<void(const Used&)> consumer);
}
