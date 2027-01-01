#pragma once
#include "ghost_format.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <vector>

// The port's own saves: one file for each driver, one for what all drivers
// share, and one for each ghost and replay. There is no limit to their number.
// src/game_native_saves.cpp fills them from the running game; the Controller Pak
// file stays as it is, and its notes can be taken over.
//
// Bytes that come from the game keep its own save layout (src/game_pak_notes.h)
// and byte order. Any thread; each call takes the lock. Nothing here knows the
// game's memory. A file that cannot be read is renamed to *.broken and never
// written over.
namespace wdc::saves {
inline constexpr size_t driver_bytes = 0x30, records = 58, record_bytes = 0x2C, option_bytes = 0x18, unlock_bytes = 0x10;
inline constexpr size_t pak_bytes = 32768;
inline constexpr int cup_events = 10;

using Driver = std::array<uint8_t, driver_bytes>;
// What the Pak's note holds besides the drivers.
struct Shared {
    std::array<uint8_t, records * record_bytes> track_records{};
    std::array<uint8_t, option_bytes> options{};
    std::array<uint8_t, unlock_bytes> unlocks{};
    bool operator==(const Shared&) const = default;
};
struct DriverInfo {
    std::string name;
    int32_t points = 0, events = 0, seconds = 0;
    int rank = 0, car = 0;
    std::array<int, 2 * cup_events> cups{};  // GT2's events, then GT1's: 0 gold, 1 silver, 2 bronze, 3 none
    int won(int cup) const;                  // how many of them
};
DriverInfo describe(const Driver& driver);
// Clears what a name's end leaves over from the name before it, so that equal
// saves have equal bytes.
Driver tidy(Driver driver);
Shared tidy(Shared shared);
// The better of each record, all that either has unlocked, and the first's options.
Shared merge(const Shared& own, const Shared& other);

struct Profile {
    std::string id{};
    Driver driver{};
    int64_t created = 0, saved = 0;     // Unix seconds
    DriverInfo info() const { return describe(driver); }
};

struct PakContent {
    std::vector<Driver> drivers;        // up to three
    Shared shared;
};
// The saved game in a Controller Pak image, or why there is none.
std::string read_pak(std::span<const uint8_t> image, PakContent& result);

struct LibraryEntry {
    std::string file;                   // its name in the folder
    ghosts::Recording recording;        // without its stream
    ghosts::Race race;
    bool elsewhere = false;             // someone else drove it, or another computer
};

class Store {
public:
    void open(const std::filesystem::path& data_dir);
    bool is_open() const;

    std::vector<Profile> profiles() const;           // the last saved first
    std::optional<Profile> profile(const std::string& id) const;
    std::string create(const Driver& driver);        // its id; empty if it could not be saved
    bool update(const std::string& id, const Driver& driver); // writes only what changed
    bool remove(const std::string& id);
    std::string last_profile() const;
    void set_last_profile(const std::string& id);

    std::optional<Shared> shared() const;
    bool save_shared(const Shared& shared);          // writes only what changed

    struct Imported {
        std::string problem;
        int drivers = 0, known = 0;     // new profiles, and drivers that there already were
    };
    Imported import_pak(const std::filesystem::path& file);

    // The newest first.
    std::vector<LibraryEntry> library(ghosts::Kind kind) const;
    // Its file; empty if it could not be saved. One from elsewhere is a rival, and never
    // takes the place of a player's own best. The same one is not kept twice.
    std::string add(const ghosts::Recording& recording, bool elsewhere = false);
    // Takes a ghost or replay file from anywhere into the library.
    struct ImportedRace {
        std::string file, problem;          // one of them is empty
        ghosts::Kind kind = ghosts::Kind::Ghost;
        int32_t total_ms = 0;
    };
    ImportedRace import_race(const std::filesystem::path& file);
    std::optional<ghosts::Recording> load(ghosts::Kind kind, const std::string& file, std::string* problem = nullptr) const;
    bool remove(ghosts::Kind kind, const std::string& file);
    // The fastest ghost of a track over this many laps, in any car.
    std::optional<LibraryEntry> fastest(const ghosts::Race& race) const;
    std::filesystem::path folder(ghosts::Kind kind) const;
    uint64_t changes() const;           // goes up with each change, for pages that show a list

private:
    mutable std::mutex mutex;
    std::filesystem::path root;
    std::vector<Profile> drivers;
    std::optional<Shared> common;
    std::string last;
    std::vector<LibraryEntry> races[2];
    uint64_t generation = 0;

    std::filesystem::path profile_file(const std::string& id) const;
    bool write_profile(const Profile& profile);
    bool write_shared();
    void read_library(ghosts::Kind kind);
};
Store& store();

// Whether a name is one that this port gives to its own files.
bool safe_id(const std::string& id);
}
