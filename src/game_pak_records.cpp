#include "game_menu.h"
#include "game_pak_notes.h"

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void text_copy_name_12(uint8_t*, recomp_context*); // to, from: copies up to 12 characters and ends them
void career_car_name(uint8_t*, recomp_context*); // car: name
void career_car_paint(uint8_t*, recomp_context*); // car: palette
void career_car_model(uint8_t*, recomp_context*); // car: model
void career_car_set_open_in_quick_race(uint8_t*, recomp_context*); // car, offered: Quick Race offers it
void career_team_events_finished(uint8_t*, recomp_context*); // team: events driven for it
void career_driver_name(uint8_t*, recomp_context*); // driver: name
void career_driver_events_finished(uint8_t*, recomp_context*); // driver: events driven
void career_driver_time_raced(uint8_t*, recomp_context*); // driver: seconds raced
void career_driver_points(uint8_t*, recomp_context*); // driver: ranking points
void career_driver_rank_from_points(uint8_t*, recomp_context*); // driver: rank, 1 to 30
void career_track_set_available(uint8_t*, recomp_context*); // track, available
void career_track_best_lap(uint8_t*, recomp_context*); // track: float32 best lap, seconds
void career_track_set_best_lap(uint8_t*, recomp_context*); // track, float32 seconds: sets the best lap
void career_track_best_lap_holder(uint8_t*, recomp_context*); // track: best lap's driver
void career_track_set_best_lap_holder(uint8_t*, recomp_context*); // track, name: sets the best lap's driver
void career_track_best_race(uint8_t*, recomp_context*); // track: float32 best race, seconds
void career_track_set_best_race(uint8_t*, recomp_context*); // track, float32 seconds: sets the best race
void career_track_best_race_holder(uint8_t*, recomp_context*); // track: best race's driver
void career_track_set_best_race_holder(uint8_t*, recomp_context*); // track, name: sets the best race's driver
void career_track_top_speed(uint8_t*, recomp_context*); // track: float32 top speed, m/s
void career_track_set_top_speed(uint8_t*, recomp_context*); // track, whole m/s: sets the top speed
void career_track_top_speed_holder(uint8_t*, recomp_context*); // track: top speed's driver
void career_track_set_top_speed_holder(uint8_t*, recomp_context*); // track, name: sets the top speed's driver
void pak_pack_track_records(uint8_t*, recomp_context*); // (): packs the track records
void pak_pack_quick_race_unlocks(uint8_t*, recomp_context*); // (): packs what Quick Race offers
void pak_pack_options(uint8_t*, recomp_context*); // (): packs the options
void career_continue_saved(uint8_t*, recomp_context*); // career: takes over the unpacked driver
void career_team_10_stopped_lending(uint8_t*, recomp_context*); // career: team 10 is closed
void career_history_with_team_3(uint8_t*, recomp_context*); // career: team 3's stage
void career_driver(uint8_t*, recomp_context*); // career: its driver
void career_own_car(uint8_t*, recomp_context*); // career: own car
void career_open_quick_race_teams(uint8_t*, recomp_context*); // career: opens each team with a car Quick Race offers
void career_own_team(uint8_t*, recomp_context*); // career: own team
void career_pack_cups(uint8_t*, recomp_context*); // career, GT1 out, GT2 out: packs the events' cups
void career_car_by_model(uint8_t*, recomp_context*); // career, model id: car
void career_track_by_id(uint8_t*, recomp_context*); // career, index: track
void career_load_built_in_ghost(uint8_t*, recomp_context*); // career, line: loads a built-in ghost, 1 to 6
void career_setup_loaded_replay(uint8_t*, recomp_context*); // career: sets up the loaded replay
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// Packing and unpacking the two notes. The pack functions write the request's
// buffer, which src/game_pak_requests.cpp then moves to the Controller Pak;
// the unpack functions read it after a transfer. src/game_pak_notes.h lists
// the layouts. Game thread; the career is the usual one.
namespace {
using namespace wdc::pak_notes;
using wdc::guest::Frame;
using wdc::guest::to_unsigned;
using wdc::menu::career;
using wdc::menu::series;

constexpr int tracks = 58, first_tracks = 30;
constexpr int gt2_cars = 17, gt1_cars = 18; // models 0 to 16, then 17 to 34

constexpr gpr race_setup = address(0x80099B54);      // the race a replay or ghost was made in
constexpr int car_model = 0x8;
constexpr gpr race_recording = address(0x8007DD00);  // u32, the last race; its first word is its size in bytes
constexpr gpr ghost_recording = address(0x8007DD04); // u32, the same for the Time Attack ghost

gpr note(uint8_t* rdram, int offset) { return ADD32(MEM_W(0, buffer), offset); }
gpr car(const Frame& frame, int model) { return frame.call(career_car_by_model, career, model); }
gpr track(const Frame& frame, int index) { return frame.call(career_track_by_id, career, index); }

// One bit for each item, the first highest.
template <typename Read>
int32_t pack(int count, Read read) {
    uint32_t mask = 0;
    for (int i = 0; i < count; ++i) mask = mask << 1 | (read(i) != 0);
    return int32_t(mask);
}
template <typename Visit>
void each_set(int32_t mask, int count, Visit visit) {
    for (int i = count - 1; i >= 0; --i, mask >>= 1)
        if (mask & 1) visit(i);
}
bool has_game(uint8_t* rdram, gpr notes) {
    return MEM_W(0, entry(notes, Notes::found, MEM_W(Notes::port, notes))) == GameNote;
}
void finish_load(uint8_t* rdram, gpr notes) { MEM_B(Notes::load_done, notes) = 1; }
}

// pak_unpack_track_records(notes): unpacks the track records. Without a game note it
// only ends the load.
extern "C" void pak_unpack_track_records(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x80);
    if (!has_game(rdram, notes)) {
        finish_load(rdram, notes);
        return;
    }
    const auto time = [&](int seconds, int hundredths) {
        return float(int32_t(MEM_H(seconds, track_record))) + float(int32_t(MEM_BU(hundredths, track_record))) / 100.0f;
    };
    const auto name = [&](int field) { return ADD32(track_record, field); };
    frame.call(sdk_rmonPrintf_empty, address(0x800A0B64), SavedTrack::bytes); // "record struct size %d"
    for (int i = 0; i < tracks; ++i) {
        frame.call(memory_copy, track_record, note(rdram, GameNote::records + i * SavedTrack::bytes), SavedTrack::bytes);
        const float lap = time(SavedTrack::lap_seconds, SavedTrack::lap_hundredths);
        const float race = time(SavedTrack::race_seconds, SavedTrack::race_hundredths);
        frame.call(career_track_set_best_lap, track(frame, i), lap);
        frame.call(career_track_set_best_lap_holder, track(frame, i), name(SavedTrack::lap_driver));
        frame.call(career_track_set_best_race, track(frame, i), race);
        frame.call(career_track_set_best_race_holder, track(frame, i), name(SavedTrack::race_driver));
        const gpr fastest = track(frame, i);
        frame.call(career_track_set_top_speed, fastest, int32_t(MEM_BU(SavedTrack::speed, track_record)));
        frame.call(career_track_set_top_speed_holder, track(frame, i), name(SavedTrack::speed_driver));
    }
    frame.call(sdk_rmonPrintf_empty, address(0x800A0B7C), tracks * SavedTrack::bytes); // "records extracted. size = %d"
}

// pak_unpack_quick_race_unlocks(notes): adds the note's cars and tracks to those that
// Quick Race offers, and ends the load. It takes nothing away.
extern "C" void pak_unpack_quick_race_unlocks(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const auto saved = [&](int field) { return int32_t(MEM_W(field, unlocks)); };
    const auto offer_car = [&](int model) { frame.call(career_car_set_open_in_quick_race, car(frame, model), 1); };
    const auto open_track = [&](int index) { frame.call(career_track_set_available, track(frame, index), 1); };
    frame.call(memory_copy, unlocks, note(rdram, GameNote::unlocks), Unlocks::bytes);
    each_set(saved(Unlocks::gt2_cars), gt2_cars, offer_car);
    each_set(saved(Unlocks::gt1_cars), gt1_cars, [&](int i) { offer_car(gt2_cars + i); });
    each_set(saved(Unlocks::first_tracks), first_tracks, open_track);
    each_set(saved(Unlocks::last_tracks), tracks - first_tracks, [&](int i) { open_track(first_tracks + i); });
    frame.call(career_open_quick_race_teams, career);
    frame.call(sdk_rmonPrintf_empty, address(0x800A0B9C), Unlocks::bytes); // "car & track data extracted. size = %d"
    finish_load(rdram, notes);
}

// pak_unpack_options(): unpacks the options.
extern "C" void pak_unpack_options(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(memory_copy, options, note(rdram, GameNote::options), GameNote::option_bytes);
    frame.call(sdk_rmonPrintf_empty, address(0x800A0BC4), GameNote::option_bytes); // "options  extracted. size = %d"
}

// pak_unpack_selected_driver(notes): continues the career of the selected slot's
// driver and ends the load. Without a game note it only ends the load.
extern "C" void pak_unpack_selected_driver(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    if (has_game(rdram, notes)) {
        const int32_t slot = MEM_W(Notes::slot, notes);
        frame.call(memory_copy, driver_record, note(rdram, slot * GameNote::driver_stride), SavedDriver::bytes);
        frame.call(career_continue_saved, career);
    }
    finish_load(rdram, notes);
}

// pak_pack_track_records(): packs the 58 track records. A name of 12 characters
// loses its final zero to the next field, which the reader allows for.
extern "C" void pak_pack_track_records(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x50);
    const auto pack_name = [&](int field, recomp_func_t* driver, int index) {
        frame.call(text_copy_name_12, ADD32(track_record, field), frame.call(driver, track(frame, index)));
    };
    const auto hundredths = [](float seconds) {
        return int8_t(to_unsigned((seconds - float(int16_t(int32_t(seconds)))) * 100.0f));
    };
    for (int i = 0; i < tracks; ++i) {
        const float lap = frame.call_float(career_track_best_lap, track(frame, i));
        const float race = frame.call_float(career_track_best_race, track(frame, i));
        pack_name(SavedTrack::lap_driver, career_track_best_lap_holder, i);
        pack_name(SavedTrack::race_driver, career_track_best_race_holder, i);
        pack_name(SavedTrack::speed_driver, career_track_top_speed_holder, i);
        MEM_H(SavedTrack::lap_seconds, track_record) = int16_t(int32_t(lap));
        MEM_H(SavedTrack::race_seconds, track_record) = int16_t(int32_t(race));
        MEM_B(SavedTrack::lap_hundredths, track_record) = hundredths(lap);
        MEM_B(SavedTrack::race_hundredths, track_record) = hundredths(race);
        MEM_B(SavedTrack::speed, track_record) = int8_t(to_unsigned(frame.call_float(career_track_top_speed, track(frame, i))));
        frame.call(memory_copy, note(rdram, GameNote::records + i * SavedTrack::bytes), track_record, SavedTrack::bytes);
    }
    frame.call(sdk_rmonPrintf_empty, address(0x800A0BE4), tracks * SavedTrack::bytes); // "records stored ... Record size is %d"
}

// pak_pack_quick_race_unlocks(): packs the cars and tracks that Quick Race offers. All
// drivers of a note share them.
extern "C" void pak_pack_quick_race_unlocks(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const auto offered = [&](int model) { return frame.call(career_car_companion_flag, car(frame, model)); };
    const auto open = [&](int index) { return frame.call(career_track_is_available, track(frame, index)); };
    MEM_W(Unlocks::gt2_cars, unlocks) = pack(gt2_cars, offered);
    MEM_W(Unlocks::gt1_cars, unlocks) = pack(gt1_cars, [&](int i) { return offered(gt2_cars + i); });
    MEM_W(Unlocks::first_tracks, unlocks) = pack(first_tracks, open);
    MEM_W(Unlocks::last_tracks, unlocks) = pack(tracks - first_tracks, [&](int i) { return open(first_tracks + i); });
    frame.call(memory_copy, note(rdram, GameNote::unlocks), unlocks, Unlocks::bytes);
}

// pak_pack_options(): packs the options.
extern "C" void pak_pack_options(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(memory_copy, note(rdram, GameNote::options), options, GameNote::option_bytes);
    frame.call(sdk_rmonPrintf_empty, address(0x800A0C18), GameNote::option_bytes); // "options stored ... Options size is %d"
}

// pak_pack_saved_game(notes): packs the whole saved game, with the current
// driver in the selected slot. The other slots keep what the pak held.
extern "C" void pak_pack_saved_game(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x48);
    const gpr gt1_cups = frame.local(0x40), gt2_cups = frame.local(0x3C);
    const auto driver = [&] { return frame.call(career_driver, career); };
    const auto own_car = [&] { return frame.call(career_own_car, career); };
    const auto available = [&](int model) { return frame.call(career_car_is_available, car(frame, model)); };
    const auto word = [&](int field, int32_t value) { MEM_W(field, driver_record) = value; };
    const auto byte = [&](int field, int32_t value) { MEM_B(field, driver_record) = int8_t(value); };
    frame.call(pak_pack_track_records);
    frame.call(pak_pack_options);
    frame.call(pak_pack_quick_race_unlocks);
    const int32_t offset = int32_t(MEM_W(Notes::slot, notes)) * GameNote::driver_stride;
    frame.call(text_copy_name_12, driver_record, frame.call(career_driver_name, driver()));
    word(SavedDriver::points, frame.call(career_driver_points, driver()));
    MEM_W(0, gt1_cups) = 0;
    MEM_W(0, gt2_cups) = 0;
    frame.call(career_pack_cups, career, gt1_cups, gt2_cups);
    word(SavedDriver::gt1_cups, MEM_W(0, gt1_cups));
    word(SavedDriver::gt2_cups, MEM_W(0, gt2_cups));
    byte(SavedDriver::car, frame.call(career_car_model, own_car()));
    byte(SavedDriver::paint, frame.call(career_car_paint, own_car()));
    MEM_H(SavedDriver::events, driver_record) = frame.call(career_driver_events_finished, driver());
    word(SavedDriver::race_seconds, frame.call(career_driver_time_raced, driver()));
    byte(SavedDriver::rank, frame.call(career_driver_rank_from_points, driver()));
    byte(SavedDriver::team_events, frame.call(career_team_events_finished, frame.call(career_own_team, career)));
    byte(SavedDriver::series, MEM_W(0, series));
    byte(SavedDriver::team_stages, int32_t(frame.call(career_team_10_stopped_lending, career)) << 4);
    const int32_t team3_stage = frame.call(career_history_with_team_3, career);
    byte(SavedDriver::team_stages, MEM_BU(SavedDriver::team_stages, driver_record) | team3_stage);
    word(SavedDriver::restarts, frame.call(career_restarts_left, career));
    word(SavedDriver::gt2_cars, pack(gt2_cars, available));
    word(SavedDriver::gt1_cars, pack(gt1_cars, [&](int i) { return available(gt2_cars + i); }));
    frame.call(memory_copy, note(rdram, offset), driver_record, SavedDriver::bytes);
    const gpr name = frame.call(career_driver_name, driver());
    const int32_t slot = MEM_W(Notes::slot, notes);
    frame.call(sdk_rmonPrintf_empty, address(0x800A0C4C), note(rdram, slot * GameNote::driver_stride), name); // "fill buffer ..."
}

// pak_pack_replay(notes): packs a replay: its race configuration, then the
// recording of the last race, or of the ghost on the ghost page.
extern "C" void pak_pack_replay(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const auto print = [&](uint32_t format, auto value) { frame.call(sdk_rmonPrintf_empty, address(format), value); };
    frame.call(memory_copy, note(rdram, 0), race_setup, race_setup_bytes);
    print(0x800A0C6C, frame.call(career_car_name, car(frame, MEM_W(car_model, race_setup)))); // "car saved in replay is %s"
    print(0x800A0C88, race_setup_bytes);                                                  // "raceInit size is %d"
    const bool ghost = MEM_BU(Notes::ghost, notes) != 0;
    const gpr recording = ghost ? ghost_recording : race_recording;
    const int32_t bytes = MEM_W(0, MEM_W(0, recording));
    print(ghost ? 0x800A0CA0 : 0x800A0CB4, bytes); // "replay size is %d"
    frame.call(memory_copy, note(rdram, race_setup_bytes), MEM_W(0, recording), bytes);
    print(0x800A0CC8, bytes + race_setup_bytes); // "total replay size is %d"
}

// pak_unpack_replay(notes): unpacks a replay as the last race, and ends the
// load. The ghost page then asks for the built-in ghost of line 0, which is none.
extern "C" void pak_unpack_replay(uint8_t* rdram, recomp_context* ctx) {
    const gpr notes = ctx->r4;
    wdc_require_guest_range(notes, Notes::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    frame.call(memory_copy, race_setup, note(rdram, 0), race_setup_bytes);
    const int32_t bytes = MEM_W(race_setup_bytes, MEM_W(0, buffer));
    frame.call(memory_copy, MEM_W(0, race_recording), note(rdram, race_setup_bytes), bytes);
    frame.call(sdk_rmonPrintf_empty, address(0x800A0CE4), bytes + race_setup_bytes); // "total replay size read in is %d"
    if (MEM_BU(Notes::ghost, notes) != 0) frame.call(career_load_built_in_ghost, career, 0);
    else frame.call(career_setup_loaded_replay, career);
    finish_load(rdram, notes);
}
