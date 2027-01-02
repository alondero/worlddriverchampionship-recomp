#include "game_warp.h"
#include "game_career_object.h"
#include "game_laps.h"
#include "game_netplay.h"
#include "log.h"
#include "guest_context.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include <atomic>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <utility>

extern "C" {
void career_setup_quick_race(uint8_t*, recomp_context*);
void career_setup_versus_race(uint8_t*, recomp_context*);
void race_exit_scene(uint8_t*, recomp_context*);
void race_leave(uint8_t*, recomp_context*);
void career_quick_race_car(uint8_t*, recomp_context*);
void career_car_team_id(uint8_t*, recomp_context*);
void career_team_by_id(uint8_t*, recomp_context*);
void career_race_ghost(uint8_t*, recomp_context*); // career: races the loaded ghost
void career_watch_ghost(uint8_t*, recomp_context*); // career: shows the loaded ghost
void career_setup_loaded_replay(uint8_t*, recomp_context*); // career: sets up the loaded replay
}

namespace {
// Publish pending + repeat together: SDL and scripted VI requests may race.
// Low word is pending; high word retains the last requested setup.
std::atomic<uint64_t> requests{};
constexpr unsigned recording_request = 1u << 31; // not a track: the race is in `recording`
constexpr unsigned online_request = 1u << 30;    // not a track: src/game_netplay.cpp has the race. Never pending
std::mutex recording_mutex;
wdc::warp::RecordingRequest recording;
unsigned take_request() {
    if (wdc::netrace::race.wanted && wdc::netrace::race.wanted()) return online_request;
    return unsigned(requests.fetch_and(0xFFFFFFFF00000000ULL, std::memory_order_relaxed));
}
// Initialized before guest/VI threads start; read-only afterward.
unsigned scheduled_vi = 0, scheduled_request = 0;
// Only the game thread owns these variables.
unsigned loading = 0;
wdc::warp::RecordingRequest loading_recording;
int building_laps = 0;
bool awaiting_race = false;
void claim_recording() {
    if (loading != recording_request) return;
    std::lock_guard lock(recording_mutex);
    loading_recording = recording;
}
bool valid(wdc::warp::Request r) {
    using wdc::warp::Mode;
    return r.track >= 1 && r.track <= 58 && r.car >= 0 && r.car <= 34 &&
        (r.mode == Mode::Practice || r.mode == Mode::TimeAttack || r.mode == Mode::Arcade || r.mode == Mode::Versus) &&
        (r.laps == 0 || (r.mode == Mode::Arcade && r.laps >= 2 && r.laps <= 5) || ((r.mode == Mode::TimeAttack || r.mode == Mode::Versus) && r.laps >= 1 && r.laps <= 20));
}
unsigned pack(wdc::warp::Request r) {
    return unsigned(r.track) | (unsigned(r.car) << 6) | (unsigned(r.mode) << 12) | (unsigned(r.laps) << 16) | (unsigned(r.gearbox) << 21);
}
wdc::warp::Request unpack(unsigned r) {
    return {int(r & 63), int((r >> 6) & 63), wdc::warp::Mode((r >> 12) & 15), int((r >> 16) & 31), wdc::warp::Gearbox((r >> 21) & 3)};
}
bool number(std::string_view s, int& value) {
    if (s.empty() || s.front() < '0' || s.front() > '9') return false;
    auto [end, error] = std::from_chars(s.data(), s.data() + s.size(), value);
    return error == std::errc{} && end == s.data() + s.size();
}
}

bool wdc::warp::parse(std::string_view text, Request& result) {
    std::string_view parts[4];
    int count = 0;
    for (;;) {
        if (count == 4) return false;
        const auto colon = text.find(':');
        parts[count++] = text.substr(0, colon);
        if (parts[count - 1].empty()) return false;
        if (colon == std::string_view::npos) break;
        text.remove_prefix(colon + 1);
    }
    Request r;
    if (!number(parts[0], r.track) || (count > 1 && !number(parts[1], r.car))) return false;
    if (count > 2) {
        if (parts[2] == "practice") r.mode = Mode::Practice;
        else if (parts[2] == "arcade") r.mode = Mode::Arcade;
        else if (parts[2] == "time-attack") r.mode = Mode::TimeAttack;
        else if (parts[2] == "versus") r.mode = Mode::Versus;
        else return false;
    }
    if ((count > 3 && !number(parts[3], r.laps)) || !valid(r)) return false;
    result = r;
    return true;
}
bool wdc::warp::request(Request r) {
    if (!valid(r)) return false;
    const auto value = pack(r);
    requests.store((uint64_t(value) << 32) | value, std::memory_order_relaxed);
    return true;
}
void wdc::warp::request(RecordingRequest value) {
    {
        std::lock_guard lock(recording_mutex);
        recording = std::move(value);
    }
    auto state = requests.load(std::memory_order_relaxed);
    while (!requests.compare_exchange_weak(state, (state & 0xFFFFFFFF00000000ULL) | recording_request, std::memory_order_release)) {}
}
void wdc::warp::repeat() {
    auto state = requests.load(std::memory_order_relaxed);
    while (state >> 32) {
        const auto next = (state & 0xFFFFFFFF00000000ULL) | (state >> 32);
        if (requests.compare_exchange_weak(state, next, std::memory_order_relaxed)) break;
    }
}
bool wdc::warp::configure_from_environment() {
    if (const char* at = std::getenv("WDC_WARP_AT")) {
        const std::string_view text(at);
        const auto colon = text.find(':');
        int vi = 0;
        Request r;
        if (colon == std::string_view::npos || !number(text.substr(0, colon), vi) || vi < 1 ||
            !parse(text.substr(colon + 1), r)) {
            wdc::log(wdc::LogLevel::Error, "[wdc:warp] invalid WDC_WARP_AT; expected vi:track[:car[:mode[:laps]]], vi 1..2147483647\n");
            return false;
        }
        scheduled_vi = unsigned(vi);
        scheduled_request = pack(r);
    }
    const char* value = std::getenv("WDC_WARP");
    if (!value) return true;
    Request r;
    if (!parse(value, r)) {
        wdc::log(wdc::LogLevel::Error, "[wdc:warp] invalid WDC_WARP; expected track[:car[:practice|arcade|time-attack|versus[:laps]]], track 1..58, car 0..34, arcade laps 2..5, time-attack and versus laps 1..20 (0 = default)\n");
        return false;
    }
    return request(r);
}
void wdc::warp::vi_tick(unsigned vi) {
    if (scheduled_vi && vi == scheduled_vi) request(unpack(scheduled_request));
}

// USA guest-memory bridge, render/game dispatcher thread only, before the
// menu consumes its exit flag (src/game_menu_frame.cpp) or a race frame starts
// (src/game_race_frame.cpp).
// All addresses are fixed within 8 MiB RDRAM, N64 big-endian via MEM_W/B.
// frame_callback: u32 active render callback; race_leaving: u32 fade-out request.
// menu_active: u8 menu-active flag, cleared by the native menu exit path.
// No SDL calls or guest pointers cross threads: publishers only write atomics.
// Requests wait through boot, loaders and fades; never replace a running
// callback or bypass its native graphics/audio cleanup. Bad/null inputs do
// nothing. Replace address hooks with named scene APIs when decompiled.
void wdc::warp::leave_menu(uint8_t* rdram) {
    if (!rdram || loading || globals::frame_callback(rdram) != int32_t(entry::menu_run_frame)) return;
    race_gearbox = Gearbox::Usual;
    loading = take_request();
    if (!loading) return;
    claim_recording();
    // The cleanup reads the mode to choose its return menu. The loader hook
    // builds the rest after cleanup, so the current scene retains its config.
    MEM_W(career::RaceSetup::mode, globals::next_race) = loading == online_request ? int(Mode::Arcade) : loading == recording_request ?
        wdc::ghosts::race_of(loading_recording.recording.setup).mode : int(unpack(loading).mode);
    globals::menu_active(rdram) = 0;
}

// Port hook at the start of a race frame: a requested warp leaves for the race loader.
extern "C" void wdc_warp_race(uint8_t* rdram, recomp_context* ctx) {
    if (!rdram || !ctx || globals::frame_callback(rdram) != int32_t(entry::race_run_frame)) return;
    using wdc::career::RaceSetup;
    if (awaiting_race) {
        wdc::log(wdc::LogLevel::Info, "[wdc:warp] race ready: car=%d mode=%d laps=%d\n",
            MEM_W(RaceSetup::models, globals::next_race), MEM_W(RaceSetup::mode, globals::next_race),
            MEM_W(RaceSetup::laps, globals::next_race));
        awaiting_race = false;
    }
    if (loading || globals::race_leaving(rdram)) return;
    loading = take_request();
    if (!loading) return;
    claim_recording();
    recomp_context call;
    wdc::copy_guest_context(call, *ctx);
    call.r4 = int32_t(entry::race_load);
    race_exit_scene(rdram, &call);
    race_leave(rdram, &call);
}

// Loader entry, after the old scene's cleanup and before any config reads.
// next_race: 0xA0-byte race config; saved_race: same-size Quick Race restart
// snapshot. u32 fields/ids, except float words filled by the original setup.
// The original career_setup_quick_race constructs the car grid, track metadata, AI
// profile and cached config. Its career inputs at 80097D00 +1054/+1068/+106C
// (u32 rank/course/model), +10FC/+1075 (u8 mirror/ghost) are borrowed for the
// call and restored before returning, including rank and one-shot mirror.
// No unlock flag or save buffer is changed. The setup holds no gearbox (0): race_gearbox has the one of the request.
// Loading is owned until this hook completes; requests arriving meanwhile
// remain pending. Native constructor uses a copy of the live guest context,
// preserving every register and the valid guest stack. No memory is retained.
// The Quick Race menu owns the volatile selected-car pair at menu_selected_team and menu_selected_car.
// Native setup publishes the career-backed list and selected record as a
// pair (notably 8005A4D0..8005A508); renderers assume both are already valid.
// Reproduce that lifecycle while the warp still borrows the requested
// career model, without changing the persistent career record. Both words are
// aligned u32 KSEG0 values in the same game-thread store. The native helpers
// are leaf accessors and run on a copied context, so hook registers are
// unchanged. A malformed career/list remains a native data error rather than
// being hidden here.
void publish_quick_race_selection(uint8_t* rdram, const recomp_context& ctx) {
    recomp_context call;
    wdc::copy_guest_context(call, ctx);
    call.r4 = int32_t(globals::career.address);
    career_quick_race_car(rdram, &call);
    const gpr record = call.r2;
    globals::menu_selected_car(rdram) = int32_t(record);
    call.r4 = int32_t(record);
    career_car_team_id(rdram, &call);
    call.r4 = int32_t(globals::career.address);
    call.r5 = call.r2;
    career_team_by_id(rdram, &call);
    globals::menu_selected_team(rdram) = int32_t(call.r2);
}

// The ROM's own setups for a ghost or replay that was loaded from the Controller Pak.
// The one race that was asked for; the player's own choice of car stays.
void load_recording(uint8_t* rdram, const recomp_context& ctx) {
    using wdc::career::Object;
    const auto& [recorded, watch] = loading_recording;
    if (!wdc::warp::place_recording || !wdc::warp::place_recording(rdram, recorded)) return;
    const auto race = wdc::ghosts::race_of(recorded.setup);
    const int32_t own_car = MEM_W(Object::quick_car, globals::career);
    MEM_W(Object::quick_car, globals::career) = race.car;
    recomp_context call;
    wdc::copy_guest_context(call, ctx);
    call.r4 = int32_t(globals::career.address);
    const bool ghost = recorded.kind == wdc::ghosts::Kind::Ghost;
    (!ghost ? career_setup_loaded_replay : watch ? career_watch_ghost : career_race_ghost)(rdram, &call);
    publish_quick_race_selection(rdram, ctx);
    MEM_W(Object::quick_car, globals::career) = own_car;
    awaiting_race = true;
}

// Two players in the same car in two paints. Their choice and the wins stay as they were.
void setup_versus(uint8_t* rdram, recomp_context& call, const wdc::warp::Request& r) {
    using wdc::career::Object, wdc::career::VersusCar;
    int32_t before[2 * VersusCar::bytes / 4];
    const auto word = [&](size_t i) -> int32_t& { return MEM_W(Object::versus_cars + int(i) * 4, globals::career); };
    for (size_t i = 0; i < std::size(before); ++i) before[i] = word(i);
    for (int i = 0; i < 2; ++i) {
        MEM_W(Object::versus_cars + i * VersusCar::bytes + VersusCar::model, globals::career) = r.car;
        MEM_W(Object::versus_cars + i * VersusCar::bytes + VersusCar::paint, globals::career) = i;
    }
    career_setup_versus_race(rdram, &call);
    for (size_t i = 0; i < std::size(before); ++i) word(i) = before[i];
    if (r.laps) MEM_W(wdc::career::RaceSetup::laps, globals::next_race) = r.laps;
}

// Port hook at the start of the race loader: builds the configuration of the requested race.
extern "C" void wdc_warp_load(uint8_t* rdram, recomp_context* ctx) {
    if (!rdram || !ctx || !loading) return;
    wdc::warp::race_gearbox = wdc::warp::Gearbox::Usual;
    if (loading == recording_request) {
        load_recording(rdram, *ctx);
        loading = 0;
        return;
    }
    if (loading == online_request) {
        wdc::netrace::race.prepare(rdram, *ctx);
        publish_quick_race_selection(rdram, *ctx);
        loading = 0;
        return;
    }
    const auto r = unpack(loading);
    using wdc::career::Object, wdc::career::RaceSetup;
    const int32_t offsets[] = {Object::pace_rank, Object::quick_track, Object::quick_car};
    int32_t saved[3];
    for (int i = 0; i < 3; ++i) saved[i] = MEM_W(offsets[i], globals::career);
    const auto mirror = MEM_BU(Object::mirror_once, globals::career), ghost = MEM_BU(Object::ghost_ready, globals::career);
    MEM_W(Object::quick_track, globals::career) = r.track - 1;
    MEM_W(Object::quick_car, globals::career) = r.car;
    MEM_B(Object::mirror_once, globals::career) = 0;
    MEM_B(Object::ghost_ready, globals::career) = 0;
    for (int offset = 0; offset < RaceSetup::bytes; offset += 4) MEM_W(offset, globals::next_race) = 0;
    MEM_W(RaceSetup::mode, globals::next_race) = int(r.mode);
    recomp_context call;
    wdc::copy_guest_context(call, *ctx);
    call.r4 = int32_t(globals::career.address);
    building_laps = r.laps;
    if (r.mode == wdc::warp::Mode::Versus) setup_versus(rdram, call, r);
    else career_setup_quick_race(rdram, &call);
    building_laps = 0;
    publish_quick_race_selection(rdram, *ctx);
    for (int i = 0; i < 3; ++i) MEM_W(offsets[i], globals::career) = saved[i];
    MEM_B(Object::mirror_once, globals::career) = mirror;
    // The port may have found a ghost for this track, and then saved_race is its.
    const bool found_ghost = MEM_BU(Object::ghost_ready, globals::career) != 0;
    if (!found_ghost) MEM_B(Object::ghost_ready, globals::career) = ghost;
    if (r.mode != wdc::warp::Mode::Versus) MEM_W(RaceSetup::paints, globals::next_race) = MEM_W(RaceSetup::transmissions, globals::next_race) = 0;
    wdc::warp::race_gearbox = r.gearbox;
    // Keep native retry/time-attack cache consistent with the forced gearbox.
    if (r.mode != wdc::warp::Mode::Practice && !found_ghost)
        for (int offset = 0; offset < RaceSetup::bytes; offset += 4)
            MEM_W(offset, globals::saved_race) = MEM_W(offset, globals::next_race);
    wdc::log(wdc::LogLevel::Info, "[wdc:warp] loading track=%d car=%d mode=%d laps=%d\n",
        r.track, r.car, int(r.mode), MEM_W(RaceSetup::laps, globals::next_race));
    loading = 0;
    awaiting_race = true;
}
// Race setup, before the course lap count is stored. The saved Quick Race count
// may replace it for Arcade and Time Attack; an explicit warp count then wins.
int32_t wdc::warp::race_laps(uint8_t* rdram, int32_t course_laps) {
    return building_laps ? building_laps : wdc::laps::quick_race(rdram, course_laps);
}

// Boot presentation runs synchronously before the dispatcher (src/game_boot.cpp).
// Only pending development requests bypass its warning/Pak dialogs and logo
// delay. This reads only the host atomic; no guest memory or settings change.
bool wdc::warp::boot_pending() {
    return unsigned(requests.load(std::memory_order_relaxed)) != 0 || (wdc::netrace::race.expected && wdc::netrace::race.expected());
}
