#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// A recorded race as a file, a ghost (.wdcghost) or a replay (.wdcreplay): the
// race's setup, the players' controls and what they led to. The race runs the same
// each time, so this is all that it takes to show it, race it or check its times.
//
// The file: "WDCGHOST", u32 version, u32 length of the description, the
// description as JSON, the 0xA0 bytes of race setup, u32 length of the
// recording, the recording, then the SHA-256 of all before it. The numbers are
// little-endian; setup and recording are in the N64's byte order. The digest finds
// damage. Only playing the race (tools: wdc_verify_ghost) shows that its times are true.
// Nothing here knows the game's memory.
namespace wdc::ghosts {
inline constexpr uint32_t version = 1;
inline constexpr size_t setup_bytes = 0xA0;
inline constexpr size_t most_stream_bytes = 2 * 0x37B0; // both recording buffers of the game
inline constexpr size_t most_description_bytes = 64 * 1024;
inline constexpr size_t most_file_bytes = most_stream_bytes + most_description_bytes + 1024;
// The only ROM that these races run on.
inline constexpr std::string_view rom_sha256 = "e8e3734c5d2453c3a4bc940862545e2b84bdd65299e432548276fd71bccdfd97";

using Setup = std::array<uint8_t, setup_bytes>;

enum class Kind : uint8_t { Ghost, Replay };
enum Mode : int { Arcade = 3, Versus = 4, TimeAttack = 5 };

// What a setup says, for lists and matching.
struct Race {
    int mode = 0, car = 0, paint = 0, players = 0, cars = 0;
    int place = 0, layout = 0;      // the ROM's track number, and the course on it
    bool reversed = false, mirrored = false;
    int laps = 0;
    bool manual = false;
    bool operator==(const Race&) const = default;
    bool same_track(const Race& other) const {
        return place == other.place && layout == other.layout && reversed == other.reversed && mirrored == other.mirrored;
    }
};
struct Recording {
    Kind kind = Kind::Ghost;
    std::string player;             // ASCII, as the game's names
    int64_t created = 0;            // Unix seconds
    int32_t total_ms = 0, best_lap_ms = 0;
    std::vector<int32_t> lap_ms;
    std::string rules;              // JSON of src/race_rules.h; empty for the stock game
    std::vector<std::string> cheats; // that were on and change more than the picture
    Setup setup{};
    std::vector<uint8_t> stream;    // starts with its own length, big-endian
    bool authentic() const { return rules.empty() && cheats.empty(); }
    bool operator==(const Recording&) const = default;
};

Race race_of(const Setup& setup);
// Why the game must not load this setup or recording, or nothing.
std::string problem_with(const Setup& setup);
std::string problem_with_stream(std::span<const uint8_t> stream);

// Nothing when its rules are not JSON.
std::vector<uint8_t> encode(const Recording& recording);
// Why it cannot be used, or nothing. `result` changes only on success.
std::string decode(std::span<const uint8_t> file, Recording& result);

std::string time_text(int32_t ms);   // 1:23.456
std::string describe_track(const Race& race); // "Hawaii B reversed"
}
