#include "ghost_format.h"
#include "sha256.h"
#include "ui/game_names.h"
#include "json/json.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace wdc::ghosts {
namespace {
constexpr std::string_view magic = "WDCGHOST";
constexpr size_t digest_bytes = 32, header_bytes = 16;

// Words of the race setup, as RaceSetup of src/game_career_object.h.
enum Word { Humans = 0, Cars = 1, Models = 2, Paints = 10, Slots = 18, Transmissions = 26, Place = 28, Layout, Mirrored, Reversed, Laps, ModeWord,
    Replay, Event = 37, Round, CatchUp };
constexpr int manual_gearbox = 2; // 1 is automatic, 0 was never chosen
constexpr int grid = 8, most_laps = 20, events = 20, rounds = 6, layouts = 3;

int32_t word(const Setup& setup, int index) {
    const uint8_t* at = setup.data() + index * 4;
    return int32_t(uint32_t(at[0]) << 24 | uint32_t(at[1]) << 16 | uint32_t(at[2]) << 8 | at[3]);
}
void put(std::vector<uint8_t>& out, uint32_t value) {
    for (int i = 0; i < 4; ++i) out.push_back(uint8_t(value >> (i * 8)));
}
uint32_t take(std::span<const uint8_t> data, size_t at) {
    return uint32_t(data[at]) | uint32_t(data[at + 1]) << 8 | uint32_t(data[at + 2]) << 16 | uint32_t(data[at + 3]) << 24;
}
void append(std::vector<uint8_t>& out, std::span<const uint8_t> data) { out.insert(out.end(), data.begin(), data.end()); }
std::string plain(std::string text, size_t most) {
    std::erase_if(text, [](char c) { return c < ' ' || c > '~'; });
    if (text.size() > most) text.resize(most);
    return text;
}
const char* gearbox(const Race& race) { return race.manual ? "manual" : "automatic"; }
}

Race race_of(const Setup& setup) {
    return {word(setup, ModeWord), word(setup, Models), word(setup, Paints), word(setup, Humans), word(setup, Cars), word(setup, Place),
        word(setup, Layout), word(setup, Reversed) != 0, word(setup, Mirrored) != 0, word(setup, Laps), word(setup, Transmissions) == manual_gearbox};
}

std::string problem_with(const Setup& setup) {
    const auto within = [&](int index, int least, int most) { return word(setup, index) >= least && word(setup, index) <= most; };
    if (!within(ModeWord, Arcade, TimeAttack)) return "it is not an arcade race, a versus race or a time attack";
    if (!within(Cars, 1, grid) || !within(Humans, 1, 4) || word(setup, Humans) > word(setup, Cars)) return "its number of cars is wrong";
    for (int i = 0; i < word(setup, Cars); ++i)
        if (!within(Models + i, 0, int(ui::car_names.size()) - 1) || !within(Paints + i, 0, 2) || !within(Slots + i, 0, grid - 1)) return "it has an unknown car";
    if (!within(Transmissions, 0, manual_gearbox) || !within(Transmissions + 1, 0, manual_gearbox)) return "it has an unknown gearbox";
    if (!within(Place, 0, int(ui::track_names.size()) - 1) || !within(Layout, 0, layouts - 1) || !within(Mirrored, 0, 1) || !within(Reversed, 0, 1))
        return "it has an unknown track";
    if (!within(Laps, 1, most_laps)) return "its number of laps is wrong";
    if (!within(Event, 0, events - 1) || !within(Round, 0, rounds - 1)) return "its rivals are wrong";
    return {};
}

std::string problem_with_stream(std::span<const uint8_t> stream) {
    if (stream.size() <= 4) return "its recording is empty";
    if (stream.size() > most_stream_bytes) return "its recording is too long";
    const uint32_t length = uint32_t(stream[0]) << 24 | uint32_t(stream[1]) << 16 | uint32_t(stream[2]) << 8 | stream[3];
    if (length != stream.size()) return "its recording is not complete";
    return {};
}

std::vector<uint8_t> encode(const Recording& r) {
    const Race race = race_of(r.setup);
    const auto rules = r.rules.empty() ? nlohmann::json() : nlohmann::json::parse(r.rules, nullptr, false);
    if (!r.rules.empty() && !rules.is_object()) return {};
    const nlohmann::json description{{"kind", r.kind == Kind::Ghost ? "ghost" : "replay"}, {"rom", rom_sha256}, {"player", plain(r.player, 32)},
        {"created", r.created}, {"total_ms", r.total_ms}, {"best_lap_ms", r.best_lap_ms}, {"lap_ms", r.lap_ms}, {"authentic", r.authentic()},
        {"cheats", r.cheats}, {"rules", rules},
        // For those who read the file without the game's setup.
        {"track", describe_track(race)}, {"course", race.place}, {"layout", race.layout}, {"reversed", race.reversed}, {"mirrored", race.mirrored},
        {"car", race.car}, {"laps", race.laps}, {"transmission", gearbox(race)}};
    const std::string text = description.dump();
    std::vector<uint8_t> out(magic.begin(), magic.end());
    put(out, version);
    put(out, uint32_t(text.size()));
    out.insert(out.end(), text.begin(), text.end());
    append(out, r.setup);
    put(out, uint32_t(r.stream.size()));
    append(out, r.stream);
    append(out, sha256(out));
    return out;
}

std::string decode(std::span<const uint8_t> file, Recording& result) {
    if (file.size() < magic.size() || std::memcmp(file.data(), magic.data(), magic.size()) != 0) return "it is not a recorded race";
    if (file.size() > most_file_bytes) return "it is too large";
    if (file.size() < header_bytes) return "it is not complete";
    if (const uint32_t found = take(file, 8); found != version) return "it needs version " + std::to_string(found) + " of the format";
    const size_t text_bytes = take(file, 12);
    if (text_bytes > most_description_bytes || file.size() < header_bytes + text_bytes + setup_bytes + 4 + digest_bytes) return "it is not complete";
    const size_t setup_at = header_bytes + text_bytes, stream_at = setup_at + setup_bytes + 4, stream_bytes = take(file, stream_at - 4);
    if (stream_bytes > most_stream_bytes || file.size() != stream_at + stream_bytes + digest_bytes) return "it is not complete";
    const auto content = file.first(file.size() - digest_bytes);
    if (!std::ranges::equal(sha256(content), file.last(digest_bytes))) return "it was changed or damaged";

    Recording r;
    std::ranges::copy(file.subspan(setup_at, setup_bytes), r.setup.begin());
    const auto stream = file.subspan(stream_at, stream_bytes);
    r.stream.assign(stream.begin(), stream.end());
    if (auto problem = problem_with(r.setup); !problem.empty()) return problem;
    if (auto problem = problem_with_stream(r.stream); !problem.empty()) return problem;
    try {
        const auto j = nlohmann::json::parse(file.begin() + header_bytes, file.begin() + ptrdiff_t(setup_at));
        if (j.at("rom").get<std::string>() != rom_sha256) return "it was made with another version of the game";
        const auto kind = j.at("kind").get<std::string>();
        if (kind != "ghost" && kind != "replay") return "it is an unknown kind of recording";
        r.kind = kind == "ghost" ? Kind::Ghost : Kind::Replay;
        r.player = plain(j.at("player").get<std::string>(), 32);
        r.created = j.at("created").get<int64_t>();
        r.total_ms = j.at("total_ms").get<int32_t>();
        r.best_lap_ms = j.at("best_lap_ms").get<int32_t>();
        r.lap_ms = j.at("lap_ms").get<std::vector<int32_t>>();
        r.cheats = j.at("cheats").get<std::vector<std::string>>();
        if (const auto& rules = j.at("rules"); rules.is_object()) r.rules = rules.dump();
        else if (!rules.is_null()) return "its rules cannot be read";
        if (j.at("authentic").get<bool>() != r.authentic()) return "it does not agree with itself on how it was driven";
        const Race race = race_of(r.setup);
        if (j.at("course") != race.place || j.at("layout") != race.layout || j.at("reversed") != race.reversed || j.at("mirrored") != race.mirrored ||
            j.at("car") != race.car || j.at("laps") != race.laps || j.at("transmission") != gearbox(race)) return "its description is of another race";
    } catch (const std::exception&) {
        return "its description cannot be read";
    }
    if (r.total_ms <= 0 || r.best_lap_ms < 0 || r.best_lap_ms > r.total_ms + 10 || r.lap_ms.size() != size_t(race_of(r.setup).laps) ||
        std::ranges::any_of(r.lap_ms, [](int32_t ms) { return ms <= 0; })) return "its times are wrong";
    result = std::move(r);
    return {};
}

std::string time_text(int32_t ms) {
    char text[32];
    std::snprintf(text, sizeof text, "%d:%02d.%03d", ms / 60000, ms / 1000 % 60, ms % 1000);
    return text;
}
std::string describe_track(const Race& race) {
    const bool known = race.place >= 0 && size_t(race.place) < ui::track_names.size();
    return (known ? std::string(ui::track_names[size_t(race.place)]) : "Track") + " " + char('A' + std::clamp(race.layout, 0, layouts - 1)) + (race.reversed ? " reversed" : "") +
        (race.mirrored ? " mirrored" : "");
}
}
