#pragma once
#include "audio_mixer_modern.h"
#include <array>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Music and engine sounds that replace the game's, in <data directory>/audio-packs.
// Each folder there is a pack, of which one plays. Only the port's own mixer uses
// them. docs/configuration.md tells players and pack makers the format.
namespace wdc::audio_packs {
using audio::Sound;
inline constexpr int songs = 19, car_models = 35;

enum class Load { Any, On, Off };   // heard always, while the engine pulls, or while it does not
// A recording of an engine at one speed, which loops.
struct Band {
    std::filesystem::path file;
    float rpm = 0;
    Load load = Load::Any;
    Sound sound;                    // once it is loaded
};
struct Engine {
    float volume = 1;
    std::vector<Band> loops;        // by rising rpm
    std::vector<Band> exhaust;      // the same, louder from behind
    std::optional<Band> turbo;      // its rpm is where it whistles as recorded
    std::filesystem::path shift_up, shift_down; // empty: the game's own
    Sound shift_up_sound, shift_down_sound;
};
struct Pack {
    std::string name;               // of the folder, UTF-8
    std::filesystem::path path;
    std::map<int, std::filesystem::path> music; // by song, 0 to 18
    std::map<std::string, Engine> engines;      // "default", "gt1", "gt2" or a car's number
    std::string problem;            // why it cannot be used, empty if it can
};

// Reads a folder: music/<song number>.ogg, .flac or .wav, and pack.json for the rest.
Pack read(const std::filesystem::path& folder);
std::vector<Pack> scan(const std::filesystem::path& directory);
// The engine for a car model, 0 to 34, of GT2 or GT1: the car's own, its class's or the default.
const Engine* engine_for(const std::map<std::string, Engine>& engines, int model, bool gt2);

// How loud and fast each of `bands` plays at an engine speed and a load of 0 to 1.
// The two recordings around the speed cross at equal power.
struct Part { size_t band = 0; float gain = 0, speed = 1; };
std::vector<Part> blend(const std::vector<Band>& bands, float rpm, float load);

// The player's choice. Safe from any thread; kept in audio-packs/selected.json.
void open(const std::filesystem::path& data_directory);
std::filesystem::path directory();
std::vector<Pack> rescan();         // reads the folder again, also the chosen pack
std::string selected();             // empty for none
void select(const std::string& name);
std::string problem();              // of the files of the chosen pack
// The packs that mods bring (src/mod_manager.h), the strongest first. A song or an
// engine that the chosen pack has wins over theirs. Returns what is wrong with each.
std::vector<std::string> set_mod_packs(const std::vector<std::filesystem::path>& folders);

// For the game thread, which never waits: files load in a thread of their own.
bool replaces(int song);
Sound music(int song);              // null until it is loaded; asks for it
using Engines = std::shared_ptr<const std::map<std::string, Engine>>;
Engines engines();                  // null until they are loaded
}
