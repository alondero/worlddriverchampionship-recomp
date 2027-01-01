#include "native_saves.h"
#include "atomic_file.h"
#include "log.h"
#include "pack_files.h"
#include "sha256.h"
#include "ui/game_names.h"
#include "json/json.hpp"
#include <algorithm>
#include <chrono>
#include <cstring>

namespace wdc::saves {
namespace {
constexpr int file_version = 1;
constexpr size_t most_json_bytes = 1 << 20;
// SavedDriver and SavedTrack of src/game_pak_notes.h.
constexpr size_t name_bytes = 12, points_at = 0xC, gt1_cups_at = 0x10, gt2_cups_at = 0x14, seconds_at = 0x18, events_at = 0x28, car_at = 0x2A, rank_at = 0x2C;
constexpr size_t lap_driver_at = 0, race_driver_at = 0xC, speed_driver_at = 0x18, lap_seconds_at = 0x24, race_seconds_at = 0x26, lap_hundredths_at = 0x28,
    race_hundredths_at = 0x29, speed_at = 0x2A;
// The note in the Pak: three drivers 0x40 apart, the records, the options, the unlocks.
constexpr size_t driver_stride = 0x40, slots = 3, records_at = 0xC0, options_at = 0xAB8, unlocks_at = 0xAD0, note_bytes = 0xB00;

uint32_t word(std::span<const uint8_t> data, size_t at) {
    return uint32_t(data[at]) << 24 | uint32_t(data[at + 1]) << 16 | uint32_t(data[at + 2]) << 8 | data[at + 3];
}
uint16_t half(std::span<const uint8_t> data, size_t at) { return uint16_t(data[at] << 8 | data[at + 1]); }
void tidy_name(uint8_t* name) { std::fill(std::find(name, name + name_bytes, 0), name + name_bytes, uint8_t(0)); }

template <typename List, typename Value, typename Member>
bool contains(const List& list, const Value& value, Member member) { return std::ranges::find(list, value, member) != std::ranges::end(list); }
int64_t now() { return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count(); }

void from_hex(const std::string& text, std::span<uint8_t> out) {
    if (text.size() != out.size() * 2) throw std::runtime_error("wrong length");
    const auto digit = [](char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        throw std::runtime_error("wrong digit");
    };
    for (size_t i = 0; i < out.size(); ++i) out[i] = uint8_t(digit(text[2 * i]) << 4 | digit(text[2 * i + 1]));
}
std::string slug(std::string_view text) {
    std::string result;
    for (const char c : text) {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
        if (letter) result += c >= 'A' && c <= 'Z' ? char(c + 32) : c;
        else if (!result.empty() && result.back() != '-') result += '-';
    }
    while (!result.empty() && result.back() == '-') result.pop_back();
    return result;
}
constexpr std::string_view rival_prefix = "rival-"; // of the files that came from elsewhere
std::string time_digits(int32_t ms) {
    auto text = ghosts::time_text(ms);
    std::ranges::replace(text, ':', '.');
    return text;
}
const char* extension(ghosts::Kind kind) { return kind == ghosts::Kind::Ghost ? ".wdcghost" : ".wdcreplay"; }

void set_aside(const std::filesystem::path& file, const char* why) {
    auto broken = file;
    broken += ".broken";
    std::error_code error;
    for (int i = 2; std::filesystem::exists(broken, error); ++i) {
        broken = file;
        broken += ".broken" + std::to_string(i);
    }
    std::filesystem::rename(file, broken, error);
    wdc::log(wdc::LogLevel::Warn, "[wdc] %s: %s; the file is now %s\n", pack_files::utf8(file.filename()).c_str(), why, pack_files::utf8(broken.filename()).c_str());
}
std::vector<std::filesystem::path> files_in(const std::filesystem::path& folder, const std::string& ending) {
    std::vector<std::filesystem::path> result;
    std::error_code error;
    for (std::filesystem::directory_iterator at(folder, error), end; !error && at != end; at.increment(error)) {
        std::error_code ignored;
        if (at->is_regular_file(ignored) && at->path().extension() == ending) result.push_back(at->path());
    }
    std::ranges::sort(result);
    return result;
}
}

bool safe_id(const std::string& id) {
    return !id.empty() && id.size() <= 64 && id.front() != '-' && std::ranges::all_of(id, [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; });
}

int DriverInfo::won(int cup) const { return int(std::ranges::count(cups, cup)); }

DriverInfo describe(const Driver& driver) {
    DriverInfo info;
    for (size_t i = 0; i < name_bytes && driver[i]; ++i) info.name += driver[i] >= ' ' && driver[i] <= '~' ? char(driver[i]) : '?';
    info.points = int32_t(word(driver, points_at));
    info.events = int16_t(half(driver, events_at));
    info.seconds = int32_t(word(driver, seconds_at));
    info.rank = driver[rank_at];
    info.car = driver[car_at];
    for (int i = 0; i < cup_events; ++i) {
        info.cups[size_t(i)] = int(word(driver, gt2_cups_at) >> (2 * i) & 3);
        info.cups[size_t(cup_events + i)] = int(word(driver, gt1_cups_at) >> (2 * i) & 3);
    }
    return info;
}
Driver tidy(Driver driver) {
    tidy_name(driver.data());
    return driver;
}
Shared tidy(Shared shared) {
    for (size_t i = 0; i < records; ++i)
        for (const size_t name : {lap_driver_at, race_driver_at, speed_driver_at}) tidy_name(shared.track_records.data() + i * record_bytes + name);
    return shared;
}
Shared merge(const Shared& own, const Shared& other) {
    Shared result = own;
    for (size_t i = 0; i < records; ++i) {
        uint8_t* mine = result.track_records.data() + i * record_bytes;
        const uint8_t* theirs = other.track_records.data() + i * record_bytes;
        const auto time = [](const uint8_t* record, size_t seconds, size_t hundredths) {
            return int(half({record, record_bytes}, seconds)) * 100 + record[hundredths];
        };
        const auto take = [&](size_t name, size_t seconds, size_t hundredths) {
            const int new_time = time(theirs, seconds, hundredths), old_time = time(mine, seconds, hundredths);
            if (new_time == 0 || (old_time != 0 && new_time >= old_time)) return;
            std::copy_n(theirs + name, name_bytes, mine + name);
            std::copy_n(theirs + seconds, 2, mine + seconds);
            mine[hundredths] = theirs[hundredths];
        };
        take(lap_driver_at, lap_seconds_at, lap_hundredths_at);
        take(race_driver_at, race_seconds_at, race_hundredths_at);
        if (theirs[speed_at] > mine[speed_at]) {
            std::copy_n(theirs + speed_driver_at, name_bytes, mine + speed_driver_at);
            mine[speed_at] = theirs[speed_at];
        }
    }
    for (size_t i = 0; i < unlock_bytes; ++i) result.unlocks[i] |= other.unlocks[i];
    return result;
}

std::string read_pak(std::span<const uint8_t> image, PakContent& result) {
    // The libultra file system: inode tables in pages 1 and 2, 16 files of 32 bytes
    // in pages 3 and 4. A note's name is in the Pak's own letters.
    constexpr size_t page = 256, files = 16, directory = 3 * page;
    constexpr uint16_t last_page = 1;
    constexpr uint8_t game_code[] = {'N', 'W', 'O', 'E'};
    if (image.size() != pak_bytes) return "it is not a Controller Pak file of 32 KB";
    const auto follow = [&](size_t table, uint16_t start) -> std::vector<uint8_t> {
        std::vector<uint8_t> data;
        for (uint16_t at = start; at >= 5 && at < 128; at = half(image, table + at * 2u)) {
            data.insert(data.end(), image.begin() + at * page, image.begin() + (at + 1) * page);
            if (half(image, table + at * 2u) == last_page) return data;
            if (data.size() >= image.size()) break; // a chain that leads back into itself
        }
        return {};
    };
    for (size_t i = 0; i < files; ++i) {
        const auto entry = image.subspan(directory + i * 32, 32);
        if (!std::ranges::equal(entry.first(4), game_code)) continue;
        auto note = follow(page, half(entry, 6));
        if (note.empty()) note = follow(2 * page, half(entry, 6)); // the second copy of the table
        if (note.size() != note_bytes) continue; // a replay has more pages
        PakContent content;
        for (size_t slot = 0; slot < slots; ++slot) {
            Driver driver;
            std::copy_n(note.begin() + ptrdiff_t(slot * driver_stride), driver_bytes, driver.begin());
            if (driver[0] != 0) content.drivers.push_back(tidy(driver));
        }
        std::copy_n(note.begin() + records_at, content.shared.track_records.size(), content.shared.track_records.begin());
        std::copy_n(note.begin() + options_at, option_bytes, content.shared.options.begin());
        std::copy_n(note.begin() + unlocks_at, unlock_bytes, content.shared.unlocks.begin());
        content.shared = tidy(content.shared);
        result = std::move(content);
        return {};
    }
    return "it has no saved game of World Driver Championship";
}

std::filesystem::path Store::profile_file(const std::string& id) const { return root / "saves" / "profiles" / (id + ".json"); }
std::filesystem::path Store::folder(ghosts::Kind kind) const { return root / (kind == ghosts::Kind::Ghost ? "ghosts" : "replays"); }

void Store::open(const std::filesystem::path& data_dir) {
    std::lock_guard lock(mutex);
    root = data_dir;
    drivers.clear();
    common.reset();
    last.clear();
    ++generation;
    const auto parse = [](const std::filesystem::path& file) {
        const auto data = files::read(file, most_json_bytes);
        if (!data) throw std::runtime_error("cannot be read");
        auto j = nlohmann::json::parse(data->begin(), data->end());
        if (j.at("version").get<int>() != file_version) throw std::runtime_error("is of an unknown version");
        return j;
    };
    for (const auto& file : files_in(root / "saves" / "profiles", ".json")) {
        try {
            const auto j = parse(file);
            Profile profile{.id = pack_files::utf8(file.stem())};
            if (!safe_id(profile.id)) throw std::runtime_error("has a name that is not allowed");
            from_hex(j.at("driver").get<std::string>(), profile.driver);
            if (profile.driver[0] == 0 || profile.driver[car_at] >= ui::car_names.size()) throw std::runtime_error("is not a driver");
            profile.created = j.value("created", int64_t(0));
            profile.saved = j.value("saved", int64_t(0));
            drivers.push_back(std::move(profile));
        } catch (const std::exception& e) {
            set_aside(file, e.what());
        }
    }
    const auto shared_file = root / "saves" / "shared.json";
    std::error_code error;
    if (std::filesystem::exists(shared_file, error)) {
        try {
            const auto j = parse(shared_file);
            Shared shared;
            from_hex(j.at("track_records").get<std::string>(), shared.track_records);
            from_hex(j.at("options").get<std::string>(), shared.options);
            from_hex(j.at("unlocks").get<std::string>(), shared.unlocks);
            common = shared;
            last = j.value("last_profile", std::string{});
        } catch (const std::exception& e) {
            set_aside(shared_file, e.what());
        }
    }
    read_library(ghosts::Kind::Ghost);
    read_library(ghosts::Kind::Replay);
}
bool Store::is_open() const {
    std::lock_guard lock(mutex);
    return !root.empty();
}

std::vector<Profile> Store::profiles() const {
    std::lock_guard lock(mutex);
    auto result = drivers;
    std::ranges::stable_sort(result, [](const Profile& a, const Profile& b) { return a.saved > b.saved; });
    return result;
}
std::optional<Profile> Store::profile(const std::string& id) const {
    std::lock_guard lock(mutex);
    const auto found = std::ranges::find(drivers, id, &Profile::id);
    return found == drivers.end() ? std::nullopt : std::optional(*found);
}
bool Store::write_profile(const Profile& profile) {
    const auto info = profile.info();
    const nlohmann::json j{{"version", file_version}, {"created", profile.created}, {"saved", profile.saved}, {"driver", hex(profile.driver)},
        // For those who read the file. The game uses only "driver".
        {"name", info.name}, {"points", info.points}, {"rank", info.rank}, {"events", info.events}, {"gold", info.won(0)}, {"silver", info.won(1)},
        {"bronze", info.won(2)}, {"seconds", info.seconds}, {"car", size_t(info.car) < ui::car_names.size() ? ui::car_names[size_t(info.car)] : "?"}};
    const auto error = files::replace(profile_file(profile.id), j.dump(1) + "\n");
    if (error) wdc::log(wdc::LogLevel::Error, "[wdc] could not save the driver %s: %s\n", info.name.c_str(), error.message().c_str());
    return !error;
}
std::string Store::create(const Driver& driver) {
    std::lock_guard lock(mutex);
    if (root.empty()) return {};
    const std::string base = [&] {
        const auto name = slug(describe(driver).name);
        return name.empty() ? std::string("driver") : name;
    }();
    Profile profile{base, tidy(driver), now(), now()};
    std::error_code error;
    for (int i = 2; contains(drivers, profile.id, &Profile::id) || std::filesystem::exists(profile_file(profile.id), error); ++i)
        profile.id = base + "-" + std::to_string(i);
    if (!write_profile(profile)) return {};
    drivers.push_back(profile);
    ++generation;
    return profile.id;
}
bool Store::update(const std::string& id, const Driver& driver) {
    std::lock_guard lock(mutex);
    const auto found = std::ranges::find(drivers, id, &Profile::id);
    if (found == drivers.end()) return false;
    Profile changed{id, tidy(driver), found->created, now()};
    if (changed.driver == found->driver) return true;
    if (!write_profile(changed)) return false;
    *found = changed;
    ++generation;
    return true;
}
bool Store::remove(const std::string& id) {
    std::lock_guard lock(mutex);
    const auto found = std::ranges::find(drivers, id, &Profile::id);
    if (found == drivers.end()) return false;
    std::error_code error;
    std::filesystem::remove(profile_file(id), error);
    if (error) return false;
    drivers.erase(found);
    ++generation;
    if (last == id) {
        last.clear();
        write_shared();
    }
    return true;
}
std::string Store::last_profile() const {
    std::lock_guard lock(mutex);
    return last;
}
void Store::set_last_profile(const std::string& id) {
    std::lock_guard lock(mutex);
    if (last == id) return;
    last = id;
    write_shared();
    ++generation;
}

std::optional<Shared> Store::shared() const {
    std::lock_guard lock(mutex);
    return common;
}
bool Store::write_shared() {
    if (root.empty() || !common) return false;
    const nlohmann::json j{{"version", file_version}, {"last_profile", last}, {"track_records", hex(common->track_records)}, {"options", hex(common->options)},
        {"unlocks", hex(common->unlocks)}};
    const auto error = files::replace(root / "saves" / "shared.json", j.dump(1) + "\n");
    if (error) wdc::log(wdc::LogLevel::Error, "[wdc] could not save the records: %s\n", error.message().c_str());
    return !error;
}
bool Store::save_shared(const Shared& shared) {
    std::lock_guard lock(mutex);
    const Shared next = tidy(shared);
    if (common && *common == next) return true;
    const auto before = common;
    common = next;
    if (write_shared()) return true;
    common = before;
    return false;
}

Store::Imported Store::import_pak(const std::filesystem::path& file) {
    const auto image = files::read(file, pak_bytes);
    if (!image) return {.problem = "the file cannot be read"};
    PakContent content;
    if (auto problem = read_pak(*image, content); !problem.empty()) return {.problem = std::move(problem)};
    Imported result;
    for (const Driver& driver : content.drivers) {
        bool known;
        {
            std::lock_guard lock(mutex);
            known = contains(drivers, driver, &Profile::driver);
        }
        if (known) ++result.known;
        else if (!create(driver).empty()) ++result.drivers;
        else return {.problem = "a driver could not be saved"};
    }
    const auto own = shared();
    if (!save_shared(own ? merge(*own, content.shared) : content.shared)) return {.problem = "the records could not be saved"};
    return result;
}

void Store::read_library(ghosts::Kind kind) {
    auto& entries = races[size_t(kind)];
    entries.clear();
    for (const auto& file : files_in(folder(kind), extension(kind))) {
        const auto data = files::read(file, ghosts::most_file_bytes);
        LibraryEntry entry;
        entry.file = pack_files::utf8(file.filename());
        const auto problem = data ? ghosts::decode(*data, entry.recording) : std::string("it cannot be read");
        if (!problem.empty() || entry.recording.kind != kind) {
            wdc::log(wdc::LogLevel::Warn, "[wdc] %s is left out: %s\n", entry.file.c_str(), problem.empty() ? "it is in the wrong folder" : problem.c_str());
            continue;
        }
        entry.recording.stream.clear();
        entry.recording.stream.shrink_to_fit();
        entry.race = ghosts::race_of(entry.recording.setup);
        entry.elsewhere = entry.file.starts_with(rival_prefix);
        entries.push_back(std::move(entry));
    }
}
std::vector<LibraryEntry> Store::library(ghosts::Kind kind) const {
    std::lock_guard lock(mutex);
    auto result = races[size_t(kind)];
    std::ranges::stable_sort(result, [](const LibraryEntry& a, const LibraryEntry& b) { return a.recording.created > b.recording.created; });
    return result;
}
Store::ImportedRace Store::import_race(const std::filesystem::path& file) {
    const auto data = files::read(file, ghosts::most_file_bytes);
    if (!data) return {.problem = "the file cannot be read"};
    ghosts::Recording recording;
    if (auto problem = ghosts::decode(*data, recording); !problem.empty()) return {.problem = std::move(problem)};
    ImportedRace result{add(recording, true), {}, recording.kind, recording.total_ms};
    if (result.file.empty()) result.problem = "it cannot be saved";
    return result;
}
std::string Store::add(const ghosts::Recording& recording, bool elsewhere) {
    std::lock_guard lock(mutex);
    if (root.empty() || !ghosts::problem_with(recording.setup).empty() || !ghosts::problem_with_stream(recording.stream).empty()) return {};
    LibraryEntry entry{{}, recording, ghosts::race_of(recording.setup), elsewhere};
    if (elsewhere)
        for (const auto& known : races[size_t(recording.kind)]) {
            if (known.recording.total_ms != recording.total_ms || known.recording.setup != recording.setup) continue;
            const auto data = files::read(folder(recording.kind) / pack_files::from_utf8(known.file), ghosts::most_file_bytes);
            ghosts::Recording same;
            if (data && ghosts::decode(*data, same).empty() && same == recording) return known.file;
        }
    const std::string base = (elsewhere ? std::string(rival_prefix) : std::string()) + slug(ghosts::describe_track(entry.race)) + "-" + std::to_string(entry.race.laps) + "-laps-" +
        slug(ui::car_names[size_t(entry.race.car)]) + "-" + time_digits(recording.total_ms);
    const auto directory = folder(recording.kind);
    std::error_code error;
    entry.file = base + extension(recording.kind);
    for (int i = 2; std::filesystem::exists(directory / entry.file, error); ++i) entry.file = base + "-" + std::to_string(i) + extension(recording.kind);
    const auto data = ghosts::encode(recording);
    if (data.empty()) {
        wdc::log(wdc::LogLevel::Error, "[wdc] the rules of a recording cannot be read, and it is not kept\n");
        return {};
    }
    if (const auto failed = files::replace(directory / entry.file, data); failed) {
        wdc::log(wdc::LogLevel::Error, "[wdc] could not save the recording %s: %s\n", entry.file.c_str(), failed.message().c_str());
        return {};
    }
    entry.recording.stream.clear();
    races[size_t(recording.kind)].push_back(entry);
    ++generation;
    return entry.file;
}
std::optional<ghosts::Recording> Store::load(ghosts::Kind kind, const std::string& file, std::string* problem) const {
    const auto fail = [&](std::string why) -> std::optional<ghosts::Recording> {
        if (problem) *problem = std::move(why);
        return std::nullopt;
    };
    std::lock_guard lock(mutex);
    // Only files that are on the list, so no name leads out of the folder.
    if (!contains(races[size_t(kind)], file, &LibraryEntry::file)) return fail("it is not in the library");
    const auto data = files::read(folder(kind) / pack_files::from_utf8(file), ghosts::most_file_bytes);
    if (!data) return fail("the file cannot be read");
    ghosts::Recording recording;
    if (auto why = ghosts::decode(*data, recording); !why.empty()) return fail(std::move(why));
    return recording;
}
bool Store::remove(ghosts::Kind kind, const std::string& file) {
    std::lock_guard lock(mutex);
    auto& entries = races[size_t(kind)];
    const auto found = std::ranges::find(entries, file, &LibraryEntry::file);
    if (found == entries.end()) return false;
    std::error_code error;
    std::filesystem::remove(folder(kind) / pack_files::from_utf8(file), error);
    if (error) return false;
    entries.erase(found);
    ++generation;
    return true;
}
std::optional<LibraryEntry> Store::fastest(const ghosts::Race& race) const {
    std::lock_guard lock(mutex);
    const LibraryEntry* best = nullptr;
    for (const auto& entry : races[size_t(ghosts::Kind::Ghost)])
        if (entry.race.same_track(race) && entry.race.laps == race.laps && (!best || entry.recording.total_ms < best->recording.total_ms)) best = &entry;
    return best ? std::optional(*best) : std::nullopt;
}
uint64_t Store::changes() const {
    std::lock_guard lock(mutex);
    return generation;
}
Store& store() {
    static Store own;
    return own;
}
}
