#include "game_native_saves.h"
#include "game_screen.h"
#include "game_car.h"
#include "game_career_object.h"
#include "game_cheats.h"
#include "game_menu.h"
#include "game_pak_notes.h"
#include "game_save_hooks.h"
#include "game_warp.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "log.h"
#include "native_saves.h"
#include "race_rules.h"
#include "savestate.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <mutex>
#include <optional>

extern "C" {
void replay_end_recording(uint8_t*, recomp_context*); // recorder: writes out what it holds back
void career_continue_saved(uint8_t*, recomp_context*); // career: takes over the unpacked driver
void career_driver(uint8_t*, recomp_context*); // career: its driver
void career_driver_is_employed(uint8_t*, recomp_context*); // career: whether a team employs the driver
void career_driver_name(uint8_t*, recomp_context*); // driver: name
void pak_pack_saved_game(uint8_t*, recomp_context*); // notes: packs the whole saved game
void pak_pack_track_records(uint8_t*, recomp_context*); // (): packs the track records
void pak_pack_options(uint8_t*, recomp_context*); // (): packs the options
void pak_pack_quick_race_unlocks(uint8_t*, recomp_context*); // (): packs what Quick Race offers
void pak_unpack_track_records(uint8_t*, recomp_context*); // notes: unpacks the track records
void pak_unpack_options(uint8_t*, recomp_context*); // (): unpacks the options
void pak_unpack_quick_race_unlocks(uint8_t*, recomp_context*); // notes: unpacks the cars and tracks on offer
}

// The ROM's own code packs and unpacks a save. It works on the buffer of the
// Controller Pak's requests, so for the call that pointer leads to
// native_save_buffer, and the page's state to native_save_page; both lie in
// memory that the game does not use. No request runs meanwhile: the menus are
// not on a page of the Controller Pak. Game thread, except where it says otherwise.
namespace wdc::saves::game {
namespace {
using guest::Frame;
namespace screen = wdc::screen;
using pak_notes::GameNote, pak_notes::Notes;
using career::Object, career::RaceSetup, career::Result;

std::mutex mutex;
std::string active, waiting;                // ids of profiles

// What the game packed last. Its times lose a hundredth now and then between the
// record and the save, so only what differs from here has really changed.
struct Packed {
    std::optional<Driver> driver;           // one that a team employs; the ROM can continue no other
    Shared shared;
};
Packed known;
uint64_t restored = 0;

template <size_t Count>
void read(uint8_t* rdram, gpr from, std::array<uint8_t, Count>& to) {
    for (size_t i = 0; i < Count; ++i) to[i] = uint8_t(MEM_BU(int(i), from));
}
template <typename Bytes>
void write(uint8_t* rdram, gpr to, const Bytes& from) {
    for (size_t i = 0; i < from.size(); ++i) MEM_B(int(i), to) = int8_t(from[i]);
}
gpr buffer(int offset = 0) { return ADD32(globals::native_save_buffer, offset); }

// Runs `work` while the Pak's pack functions use the port's buffer and page.
template <typename Work>
void with_buffer(uint8_t* rdram, Work work) {
    for (int i = 0; i < pak_notes::game_note_bytes; i += 4) MEM_W(i, buffer()) = 0;
    for (int i = 0; i < Notes::bytes; i += 4) MEM_W(i, globals::native_save_page) = 0; // port and slot 0, and a game note on it
    static_assert(pak_notes::GameNote == 0);
    const int32_t own = globals::pak_request_buffer(rdram);
    globals::pak_request_buffer(rdram) = int32_t(buffer());
    work();
    globals::pak_request_buffer(rdram) = own;
}
Packed pack(uint8_t* rdram, const Frame& frame) {
    Packed result;
    with_buffer(rdram, [&] {
        if (frame.call(career_driver_is_employed, globals::career) != 0) {
            frame.call(pak_pack_saved_game, globals::native_save_page);
            read(rdram, buffer(), result.driver.emplace());
            result.driver = tidy(*result.driver);
            if ((*result.driver)[0] == 0) result.driver.reset(); // no name
        } else {
            frame.call(pak_pack_track_records);
            frame.call(pak_pack_options);
            frame.call(pak_pack_quick_race_unlocks);
        }
        read(rdram, buffer(GameNote::records), result.shared.track_records);
        read(rdram, buffer(GameNote::options), result.shared.options);
        read(rdram, buffer(GameNote::unlocks), result.shared.unlocks);
    });
    result.shared = tidy(result.shared);
    return result;
}
void unpack(uint8_t* rdram, const Frame& frame, const Shared& shared) {
    with_buffer(rdram, [&] {
        write(rdram, buffer(GameNote::records), shared.track_records);
        write(rdram, buffer(GameNote::options), shared.options);
        write(rdram, buffer(GameNote::unlocks), shared.unlocks);
        frame.call(pak_unpack_track_records, globals::native_save_page);
        frame.call(pak_unpack_options);
        frame.call(pak_unpack_quick_race_unlocks, globals::native_save_page);
    });
}
void unpack(uint8_t* rdram, const Frame& frame, const Driver& driver) {
    write(rdram, globals::driver_record, driver);
    frame.call(career_continue_saved, globals::career);
    screen::set_page_lines(rdram, screen::ChampionshipPage, 5, 3); // as the ROM does once a career goes on
}

void set_active(const std::string& id) {
    {
        std::lock_guard lock(mutex);
        active = id;
    }
    if (!id.empty()) store().set_last_profile(id);
}
// The profile of a driver that came from elsewhere than this store.
std::string find(const Driver& driver, bool by_name) {
    const auto profiles = store().profiles();
    const auto same = std::ranges::find(profiles, driver, &Profile::driver);
    if (same != profiles.end()) return same->id;
    if (by_name)
        for (const auto& profile : profiles)
            if (profile.info().name == describe(driver).name) return profile.id;
    return {};
}

// What the game has now over what the store has: a part that the game did not change stays.
Shared changed(const Shared& now) {
    Shared result = store().shared().value_or(now);
    for (size_t at = 0; at < result.track_records.size(); at += record_bytes) {
        const auto of = [at](const auto& from) { return std::span(from.track_records).subspan(at, record_bytes); };
        if (!std::ranges::equal(of(now), of(known.shared))) std::ranges::copy(of(now), result.track_records.begin() + ptrdiff_t(at));
    }
    if (now.options != known.shared.options) result.options = now.options;
    if (now.unlocks != known.shared.unlocks) result.unlocks = now.unlocks;
    return result;
}
void save(uint8_t* rdram, const Frame& frame) {
    if (!hooks::native || !store().is_open()) return;
    const Packed now = pack(rdram, frame);
    if (const auto generation = state::restore_generation(); generation != restored) {
        // A save state brought back another moment, maybe of another driver.
        restored = generation;
        set_active(now.driver ? find(*now.driver, true) : std::string{});
        known = now;
    }
    if (!(now.shared == known.shared) || !store().shared()) store().save_shared(changed(now.shared));
    if (now.driver && now.driver != known.driver) {
        const auto id = active_profile();
        if (id.empty() || !store().update(id, *now.driver)) set_active(store().create(*now.driver));
    } else if (now.driver && active_profile().empty()) {
        set_active(store().create(*now.driver));
    }
    known = now;
}

void continue_with(uint8_t* rdram, const Frame& frame, const std::string& id) {
    const auto profile = store().profile(id);
    if (!profile) return;
    unpack(rdram, frame, profile->driver);
    set_active(id);
    known = pack(rdram, frame);
    // The game packs the same bytes again, or it has read something differently.
    const bool same = known.driver == profile->driver;
    log(same ? LogLevel::Info : LogLevel::Warn, "[wdc:saves] career continues: %s, %s\n", id.c_str(), same ? "as it was saved" : "but not quite as it was saved");
    if (!same && known.driver)
        for (size_t i = 0; i < driver_bytes; ++i)
            if ((*known.driver)[i] != profile->driver[i]) log(LogLevel::Debug, "[wdc:saves] byte %02zx: %02x was %02x\n", i, (*known.driver)[i], profile->driver[i]);
}

void menus_began(uint8_t* rdram, const Frame& frame) {
    if (!hooks::native || !store().is_open()) return;
    restored = state::restore_generation();
    // The Controller Pak was read just now. What it has more is taken over.
    const Packed pak = pack(rdram, frame);
    if (const auto own = store().shared()) {
        const Shared all = merge(*own, pak.shared);
        unpack(rdram, frame, all);
        store().save_shared(all);
    }
    known = pack(rdram, frame);
    if (!store().shared()) store().save_shared(known.shared);
    if (const auto last = store().last_profile(); !last.empty()) continue_with(rdram, frame, last);
}

bool pak_page(int32_t page) {
    using namespace screen;
    for (const int one : {LoadGame, SaveGame, SaveRecords, LoadGhost, SaveGhost, LoadReplay, SaveReplay})
        if (page == one) return true;
    return false;
}
void menu_updated(uint8_t* rdram, const Frame& frame) {
    constexpr int updates = 30; // between two looks at the career
    static int count = 0;
    const int32_t page = globals::menu_page(rdram);
    if (pak_page(page)) return;
    std::string next;
    {
        std::lock_guard lock(mutex);
        if (page == screen::MainPage || page == screen::TitlePage) next.swap(waiting);
    }
    if (!next.empty()) {
        save(rdram, frame);
        continue_with(rdram, frame, next);
    } else if (++count % updates == 0) {
        save(rdram, frame);
    }
}
void career_began(uint8_t*) {
    set_active({});
    known.driver.reset();
}
void career_loaded(uint8_t* rdram, const Frame& frame) {
    if (!hooks::native || !store().is_open()) return;
    known = pack(rdram, frame);
    set_active(known.driver ? find(*known.driver, false) : std::string{});
    save(rdram, frame);
}

std::string driver_name(uint8_t* rdram, const Frame& frame) {
    const gpr name = frame.call(career_driver_name, frame.call(career_driver, globals::career));
    std::string result;
    for (int i = 0; i < 12; ++i) {
        const auto letter = char(MEM_BU(i, name));
        if (letter < ' ' || letter > '~') break;
        result += letter;
    }
    return result.find_first_not_of(' ') == std::string::npos ? "Player" : result;
}
ghosts::Setup read_setup(uint8_t* rdram, gpr from) {
    ghosts::Setup setup;
    static_assert(ghosts::setup_bytes == RaceSetup::bytes);
    read(rdram, from, setup);
    return setup;
}
int32_t milliseconds(uint8_t* rdram, gpr record, int field) {
    const float seconds = guest::load_float(rdram, record, field);
    return std::isfinite(seconds) && seconds > 0 && seconds < 36000 ? int32_t(std::lround(seconds * 1000.0f)) : 0;
}
// Adds what the game recorded and how the race was set up. False when it does not fit.
bool with_recording(uint8_t* rdram, const Frame& frame, ghosts::Recording& r) {
    const gpr stream = globals::race_recording(rdram);
    wdc_require_guest_range(stream, 4, 4);
    const int32_t bytes = MEM_W(layout::Recording::bytes_used, stream);
    // A ghost keeps one buffer's worth of it, and a recording that filled its room ends before the race.
    const int32_t room = (r.kind == ghosts::Kind::Ghost ? 1 : 2) * layout::recording_bytes;
    constexpr int longest_sample = 16;
    if (bytes <= 4 || bytes > room - longest_sample) {
        log(LogLevel::Warn, "[wdc:saves] the race is too long for a recording\n");
        return false;
    }
    wdc_require_guest_range(stream, uint32_t(bytes), 4);
    for (int32_t i = 0; i < bytes; ++i) r.stream.push_back(uint8_t(MEM_BU(i, stream)));
    r.player = driver_name(rdram, frame);
    r.created = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    r.rules = race_rules::to_text(race_rules::race.rules);
    if (cheats::enabled(cheats::Cheat::EvilRob) && globals::boost_enabled(rdram) != 0) r.cheats.push_back("evilrob");
    r.setup = read_setup(rdram, globals::next_race);
    const auto set = [&](int field, uint8_t value) { for (int i = 0; i < 4; ++i) r.setup[size_t(field + i)] = i == 3 ? value : 0; };
    set(RaceSetup::replay, 0);
    if (r.kind == ghosts::Kind::Ghost) { // alone, as the ROM keeps it
        set(RaceSetup::cars, 1);
        set(RaceSetup::humans, 1);
    }
    return true;
}
// The race that is over, or nothing when it was not finished or does not fit its recording.
std::optional<ghosts::Recording> finished(uint8_t* rdram, const Frame& frame) {
    ghosts::Recording r;
    const gpr own = career::result(0);
    const int32_t mode = MEM_W(RaceSetup::mode, globals::next_race), laps = MEM_W(RaceSetup::laps, globals::next_race);
    r.kind = mode == career::TimeAttack ? ghosts::Kind::Ghost : ghosts::Kind::Replay;
    // The result is cut to hundredths, and a tie costs one. The car has the clock itself.
    r.total_ms = milliseconds(rdram, car::object(0), layout::Car::race_time);
    r.best_lap_ms = milliseconds(rdram, own, Result::best_lap);
    constexpr int32_t most_laps = Result::seconds / 4;
    if (r.total_ms == 0 || laps < 1 || laps > most_laps) return std::nullopt;
    for (int32_t lap = 0; lap < laps; ++lap) {
        r.lap_ms.push_back(milliseconds(rdram, own, lap * 4));
        if (r.lap_ms.back() == 0) return std::nullopt;
    }
    if (!with_recording(rdram, frame, r)) return std::nullopt;
    return r;
}
void race_driven(uint8_t* rdram, const Frame& frame) {
    if (!hooks::native || !store().is_open()) return;
    const bool ghost = MEM_W(RaceSetup::mode, globals::next_race) == career::TimeAttack;
    if (!ghost && !hooks::save_replays) return;
    const auto race = finished(rdram, frame);
    if (!race) return;
    if (ghost) {
        // The best of each car, and apart from that the best without aids or changes.
        const auto mine = ghosts::race_of(race->setup);
        for (const auto& entry : store().library(ghosts::Kind::Ghost))
            if (!entry.elsewhere && entry.race.same_track(mine) && entry.race.laps == mine.laps && entry.race.car == mine.car &&
                entry.recording.authentic() == race->authentic() && entry.recording.total_ms <= race->total_ms) return;
    }
    if (const auto file = store().add(*race); !file.empty()) {
        log(LogLevel::Info, "[wdc:saves] saved %s: %s by %s\n", file.c_str(), ghosts::time_text(race->total_ms).c_str(), race->player.c_str());
        if (ghost && hooks::new_best) hooks::new_best(file, *race);
    }
}

// Puts a recording where the ROM has one that it loaded: `stream_at` is one of its two buffers.
bool place(uint8_t* rdram, const ghosts::Recording& recording, gpr stream_at, size_t room) {
    if (recording.stream.size() > room) return false;
    wdc_require_guest_range(stream_at, int(room), 4);
    write(rdram, stream_at, recording.stream);
    write(rdram, globals::saved_race, recording.setup);
    race_rules::adopt(rdram, uint32_t(stream_at), recording.rules);
    return true;
}
bool load_ghost(uint8_t* rdram, const Frame&) {
    if (!hooks::native || !hooks::auto_ghost || !store().is_open()) return false;
    const auto best = store().fastest(ghosts::race_of(read_setup(rdram, globals::next_race)));
    if (!best) return false;
    std::string problem;
    const auto ghost = store().load(ghosts::Kind::Ghost, best->file, &problem);
    if (!ghost || !place(rdram, *ghost, globals::ghost_recording(rdram), layout::recording_bytes)) {
        log(LogLevel::Warn, "[wdc:saves] the ghost %s cannot be raced: %s\n", best->file.c_str(), problem.c_str());
        return false;
    }
    MEM_B(Object::ghost_ready, globals::career) = 1;
    log(LogLevel::Info, "[wdc:saves] ghost to race: %s\n", best->file.c_str());
    return true;
}
bool prepare(uint8_t* rdram, const ghosts::Recording& recording) {
    if (!place(rdram, recording, globals::race_recording(rdram), ghosts::most_stream_bytes)) return false;
    log(LogLevel::Info, "[wdc:saves] loading a recording of %s\n", ghosts::time_text(recording.total_ms).c_str());
    return true;
}
}

void install() {
    hooks::menus_began = menus_began;
    hooks::menu_updated = menu_updated;
    hooks::career_began = career_began;
    hooks::career_loaded = career_loaded;
    hooks::race_filed = save;
    hooks::race_driven = race_driven;
    hooks::load_ghost = load_ghost;
    warp::place_recording = prepare;
}
std::string watch_so_far(uint8_t* rdram, recomp_context* ctx) {
    if (globals::replay_activity(rdram) != 1) return "no race is being recorded";
    const Frame frame(rdram, ctx, 0x20);
    frame.call(replay_end_recording, globals::race_recorder);
    race_rules::keep(rdram, globals::race_recording(rdram));
    ghosts::Recording r;
    r.kind = ghosts::Kind::Replay;
    return with_recording(rdram, frame, r) ? play(r, true) : "it does not fit";
}
std::string active_profile() {
    std::lock_guard lock(mutex);
    return active;
}
void continue_profile(const std::string& id) {
    std::lock_guard lock(mutex);
    waiting = id == active ? std::string{} : id;
}
std::string waiting_profile() {
    std::lock_guard lock(mutex);
    return waiting;
}
std::string play(const ghosts::Recording& recording, bool watch) {
    if (auto problem = ghosts::problem_with(recording.setup); !problem.empty()) return problem;
    if (auto problem = ghosts::problem_with_stream(recording.stream); !problem.empty()) return problem;
    if (!watch && (recording.kind != ghosts::Kind::Ghost || recording.stream.size() > size_t(layout::recording_bytes))) return "it can only be watched";
    warp::request({recording, watch});
    return {};
}
std::string play(ghosts::Kind kind, const std::string& file, bool watch) {
    std::string problem;
    const auto recording = store().load(kind, file, &problem);
    return recording ? play(*recording, watch) : problem;
}
}
