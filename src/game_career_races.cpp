#include "game_career_object.h"
#include <algorithm>
#include <iterator>

extern "C" {
void cartridge_unpack_file(uint8_t*, recomp_context*); // out, packed file, stream or 0: unpacks a file
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void career_car_name(uint8_t*, recomp_context*); // car: its name
void career_car_paint(uint8_t*, recomp_context*); // car: its paint
void career_car_model(uint8_t*, recomp_context*); // car: its model
void career_track_course(uint8_t*, recomp_context*); // track: its course
void career_track_layout(uint8_t*, recomp_context*); // track: its layout, 0 to 2
void career_track_direction(uint8_t*, recomp_context*); // track: whether it runs in reverse
void career_event_restart(uint8_t*, recomp_context*); // event: returns to its first round
void career_event_id(uint8_t*, recomp_context*); // event: its id
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_car_by_model(uint8_t*, recomp_context*); // career, model: car
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// Sets up races other than those of src/game_race_setup.cpp (quick races) and
// src/game_championship.cpp (championship rounds): the field of a championship
// event, versus races, ghosts, replays, the test drive and the endings. The
// menu loads the race from `next_race` when it closes.
namespace {
using namespace wdc::career;
using wdc::guest::Frame;
using wdc::guest::store_float;

// The versus options, among the options that the Controller Pak keeps.
constexpr gpr lap_choice = address(0x80099983);     // u8, 0 to 11
constexpr gpr computer_cars = address(0x80099984), catch_up = address(0x80099985); // u8
constexpr gpr lap_counts = address(0x80099AF4);     // s32[12]: 1 to 10, 15, 20
constexpr int lap_choices = 12;

constexpr gpr is_replay = address(0x800923E8);      // `replay` of `next_race`
constexpr gpr race_recording = address(0x8007DD00); // the last race's inputs; the first word is their size
constexpr gpr ghost_recording = address(0x8007DD04);
constexpr int32_t recording_room = 0x37B0;

// Recordings in the ROM, each with the race it was made in.
struct BuiltIn { uint32_t recording, race; };
constexpr BuiltIn ghosts[] = {                      // Venom B, Rage C, Furio A, Mystic, Phantom, McCloud B
    {0x9A7020, 0x80097934}, {0x9A7A80, 0x800979D4}, {0x9A8B50, 0x80097A74},
    {0x9AAF20, 0x80097B14}, {0x9AD520, 0x80097BB4}, {0x9AEA70, 0x80097C54}};
constexpr BuiltIn replays[] = {{0x9A20D0, 0x80097754}, {0x9A3470, 0x800977F4}, {0x9A5F20, 0x80097894}};

int32_t get(uint8_t* rdram, int field) { return MEM_W(field, next_race); }
void set(uint8_t* rdram, int field, int32_t value) { MEM_W(field, next_race) = value; }
int32_t laps_chosen(uint8_t* rdram) { return MEM_W(MEM_BU(0, lap_choice) * 4, lap_counts); }

void copy_race(const Frame& frame, gpr to, gpr from) { frame.call(memory_copy, to, from, RaceSetup::bytes); }
void load(uint8_t* rdram, const Frame& frame, const BuiltIn& source, gpr race) {
    frame.call(cartridge_unpack_file, MEM_W(0, race_recording), source.recording, 0);
    copy_race(frame, race, address(source.race));
}
// The last race becomes the ghost. A longer recording is cut to the room there is.
void keep_recording(uint8_t* rdram, const Frame& frame) {
    const gpr recording = MEM_W(0, race_recording);
    wdc_require_guest_range(recording, 4, 4);
    frame.call(memory_copy, MEM_W(0, ghost_recording), recording, std::min(int32_t(MEM_W(0, recording)), recording_room));
}
// A race of one car without rivals, for the test drive and the endings.
void drive_alone(uint8_t* rdram, int course, int layout, int32_t mode, bool replay) {
    set(rdram, RaceSetup::cars, 1);
    set(rdram, RaceSetup::course, course);
    set(rdram, RaceSetup::layout, layout);
    set(rdram, RaceSetup::mirrored, 0);
    set(rdram, RaceSetup::reversed, 0);
    set(rdram, RaceSetup::laps, 0);
    set(rdram, RaceSetup::mode, mode);
    set(rdram, RaceSetup::replay, replay);
}
gpr arcade_row(int32_t model) {
    wdc_require_guest_index(model, CarModel::count);
    return item(arcade_rows, model, arcade_row_bytes);
}
// The rivals' pace for a model. The arcade race's columns are for 2 to 5 laps; the
// nearest of them serves the other choices.
int32_t rivals_pace(uint8_t* rdram, int32_t model, int32_t laps) {
    if (!((laps >= 1 && laps <= 10) || laps == 15 || laps == 20)) return 0;
    return MEM_H(arcade_pace + (std::clamp(laps, 2, 5) - 2) * arcade_column_bytes, arcade_row(model));
}
}

// career_start_championship_event(career): starts a championship event at its first round. The seven
// rivals are neighbours in the order of pace, from the event's own place in it, without
// the player's model. The player is last on the grid and in the standings.
extern "C" void career_start_championship_event(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr first_rivals = address(0x800961E0); // s32[20], a place in `pace_order` for each event
    constexpr gpr starts_at = address(0x800A1098);    // "lineup start index is %d\n"
    constexpr int rivals = grid_size - 1, last_start = 25;
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    const auto own_car = [&] { return MEM_W(Object::own_car, career); };
    const auto own_model = [&] { return int32_t(frame.call(career_car_model, own_car())); };
    const auto start = [&] { return int32_t(MEM_W(Object::lineup_start, career)); };
    const auto enter = [&](int index, int32_t model) {
        const int entry = Object::entrants + index * Object::entrant_bytes;
        MEM_W(entry, career) = model;
        MEM_W(entry + 4, career) = 0;
    };

    frame.call(career_event_restart, frame.call(career_current_event, career));
    set(rdram, RaceSetup::humans, 1);
    set(rdram, RaceSetup::models, own_model());
    set(rdram, RaceSetup::paints, frame.call(career_car_paint, own_car()));
    enter(0, own_model());

    const int32_t id = frame.call(career_event_id, frame.call(career_current_event, career));
    wdc_require_guest_index(id, all_events);
    MEM_W(Object::lineup_start, career) = MEM_W(id * 4, first_rivals);
    int own_place = 0;
    while (own_place < CarModel::count && own_model() != int32_t(MEM_W(0, item(pace_order, own_place)))) ++own_place;
    // The own car leaves a gap in the field, which a slower car fills.
    if (own_place >= start() && own_place < start() + rivals && start() > 0)
        MEM_W(Object::lineup_start, career) = start() - 1;
    if (start() > last_start) MEM_W(Object::lineup_start, career) = last_start;
    frame.call(sdk_rmonPrintf_empty, starts_at, start());

    for (int entrant = 1, next = 0; entrant < grid_size; ++next) {
        const int32_t own = own_model();
        const gpr candidate = item(pace_order, int32_t(uint32_t(start()) + next));
        wdc_require_guest_range(candidate, 4, 4);
        const int32_t model = MEM_W(0, candidate);
        if (model == own) continue;
        set(rdram, RaceSetup::models + entrant * 4, model);
        enter(entrant++, model);
    }
    for (int i = 0; i < grid_size; ++i) {
        MEM_W(Object::standings + i * 4, career) = grid_size - 1 - i;
        MEM_W(Object::grid + i * 4, career) = grid_size - 1 - i;
    }
}

// career_setup_test_drive(): sets up a test drive in the car already chosen: the Black Forest,
// without laps or rivals.
extern "C" void career_setup_test_drive(uint8_t* rdram, recomp_context*) {
    set(rdram, RaceSetup::humans, 1);
    set(rdram, RaceSetup::slots, 0);
    drive_alone(rdram, 9, 0, TestDrive, false);
    store_float(rdram, next_race, RaceSetup::qualifying, 0.0f);
    store_float(rdram, next_race, RaceSetup::total, 0.0f);
}

// career_versus_laps(): laps of a versus race.
extern "C" void career_versus_laps(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = laps_chosen(rdram);
}

// career_change_versus_laps(career, fewer): the next longer or shorter versus race: 1 to 10, 15
// or 20 laps. The career does not matter.
extern "C" void career_change_versus_laps(uint8_t* rdram, recomp_context* ctx) {
    const int choice = MEM_BU(0, lap_choice);
    if ((ctx->r5 & 0xFF) != 0) {
        if (choice > 0) MEM_B(0, lap_choice) = choice - 1;
    } else if (choice < lap_choices - 1) {
        MEM_B(0, lap_choice) = choice + 1;
    }
}

// career_setup_versus_race(career): sets up a versus race. The player with fewer wins starts
// in front. The option for computer cars adds two that are a little faster than the
// player's car with the higher model number. That car also sets their pace.
extern "C" void career_setup_versus_race(uint8_t* rdram, recomp_context* ctx) {
    constexpr int players = 2, most_cars = 4, faster_by = 2, last_rank = 33;
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    const auto chosen = [&](int player) { return int32_t(MEM_W(Object::versus_cars + player * 8, career)); };
    const auto higher_model = [&] { return std::max(chosen(0), chosen(1)); };
    const auto on_track = [&](recomp_func_t* ask) {
        return int32_t(frame.call(ask, track(career, MEM_W(Object::quick_track, career))));
    };

    set(rdram, RaceSetup::humans, players);
    set(rdram, RaceSetup::cars, players);
    for (int i = 0; i < players; ++i) {
        set(rdram, RaceSetup::models + i * 4, chosen(i));
        set(rdram, RaceSetup::paints + i * 4, MEM_W(Object::versus_cars + i * 8 + 4, career));
    }
    const auto wins = [&](int player) { return int32_t(MEM_W(Object::versus_wins + player * 4, career)); };
    const bool second_in_front = wins(0) < wins(1);
    set(rdram, RaceSetup::slots, second_in_front ? 1 : 0);
    set(rdram, RaceSetup::slots + 4, second_in_front ? 0 : 1);

    if (MEM_BU(0, computer_cars) != 0) {
        const int32_t rank = std::min<int32_t>(MEM_H(0, arcade_row(higher_model())) + faster_by, last_rank);
        MEM_W(Object::pace_rank, career) = rank;
        // The last model of the order is taken even when a player has it.
        gpr candidate = item(pace_order, rank);
        for (int i = players; i < most_cars; candidate = ADD32(candidate, 4)) {
            const int32_t model = MEM_W(0, candidate);
            if ((model == chosen(0) || model == chosen(1)) && model != interceptor) continue;
            set(rdram, RaceSetup::slots + i * 4, i);
            set(rdram, RaceSetup::models + i * 4, model);
            set(rdram, RaceSetup::paints + i * 4, 0);
            ++i;
        }
        set(rdram, RaceSetup::cars, most_cars);
    }

    set(rdram, RaceSetup::course, on_track(career_track_course));
    set(rdram, RaceSetup::layout, on_track(career_track_layout));
    const bool mirrored = MEM_BU(Object::mirror_once, career) != 0;
    set(rdram, RaceSetup::mirrored, mirrored);
    if (mirrored) MEM_B(Object::mirror_once, career) = 0;
    set(rdram, RaceSetup::reversed, on_track(career_track_direction));
    set(rdram, RaceSetup::replay, 0);
    set(rdram, RaceSetup::mode, Versus);
    set(rdram, RaceSetup::laps, laps_chosen(rdram));
    store_float(rdram, next_race, RaceSetup::qualifying, 0.0f);
    store_float(rdram, next_race, RaceSetup::total, 0.0f);
    set(rdram, RaceSetup::catch_up, MEM_BU(0, catch_up));

    const int32_t pace = rivals_pace(rdram, higher_model(), get(rdram, RaceSetup::laps));
    set(rdram, RaceSetup::event, pace / 6);
    set(rdram, RaceSetup::round, pace % 6);
    copy_race(frame, saved_race, next_race);
}

// career_keep_race_as_ghost(career): keeps the last race as the ghost: its recording, and its
// setup reduced to the one car.
extern "C" void career_keep_race_as_ghost(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr saved_car = address(0x800A10C0); // "new raceInitSave car is %s\n"
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    keep_recording(rdram, frame);
    copy_race(frame, saved_race, next_race);
    MEM_W(RaceSetup::cars, saved_race) = 1;
    MEM_W(RaceSetup::humans, saved_race) = 1;
    MEM_B(Object::ghost_ready, career) = 1;
    const gpr car = frame.call(career_car_by_model, career, MEM_W(RaceSetup::models, saved_race));
    frame.call(sdk_rmonPrintf_empty, saved_car, frame.call(career_car_name, car));
}

// career_load_built_in_ghost(career, line): loads one of the six built-in ghosts, 1 to 6, as the
// last race. Other lines load nothing.
extern "C" void career_load_built_in_ghost(uint8_t* rdram, recomp_context* ctx) {
    const int32_t line = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (line >= 1 && line <= int32_t(std::size(ghosts))) load(rdram, frame, ghosts[line - 1], saved_race);
}

// career_race_ghost(career): races the loaded ghost: car 1 is the ghost, and car 0 the
// one selected for quick races. Both start from the pole.
extern "C" void career_race_ghost(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    keep_recording(rdram, frame);
    copy_race(frame, next_race, saved_race);
    set(rdram, RaceSetup::slots + 4, 0);
    for (int field : {RaceSetup::models, RaceSetup::paints, RaceSetup::transmissions})
        set(rdram, field + 4, MEM_W(field, saved_race));
    set(rdram, RaceSetup::slots, 0);
    set(rdram, RaceSetup::models, MEM_W(Object::quick_car, career));
    set(rdram, RaceSetup::paints, frame.call(career_car_paint, car(career, MEM_W(Object::quick_car, career))));
    set(rdram, RaceSetup::cars, 2);
    set(rdram, RaceSetup::humans, 2);
    set(rdram, RaceSetup::replay, 0);
    MEM_B(Object::ghost_ready, career) = 1;
    MEM_B(Object::ghost_watched, career) = 0;
}

// career_watch_ghost(career): shows the loaded ghost as a replay.
extern "C" void career_watch_ghost(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    copy_race(frame, next_race, saved_race);
    MEM_W(0, is_replay) = 1;
    MEM_B(Object::ghost_ready, career) = 1;
    MEM_B(Object::ghost_watched, career) = 1;
}

// career_forget_ghost(career): there is no ghost to race or to watch.
extern "C" void career_forget_ghost(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    MEM_B(Object::ghost_ready, career) = 0;
    MEM_B(Object::ghost_watched, career) = 0;
}

// career_ghost_is_watched(career): whether the ghost is shown as a replay.
extern "C" void career_ghost_is_watched(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr watched = address(0x800A10DC); // "m_bViewingGhost is %d\n"
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sdk_rmonPrintf_empty, watched, MEM_BU(Object::ghost_watched, career));
    ctx->r2 = MEM_BU(Object::ghost_watched, career);
}

// career_end_ghost_replay(career): the replay of the ghost is over.
extern "C" void career_end_ghost_replay(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(Object::ghost_watched, object(ctx->r4)) = 0;
}

// career_load_built_in_replay(career, line): sets up one of the three built-in replays, 1 to 3. The
// title screen shows the first two as demos.
extern "C" void career_load_built_in_replay(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const int32_t line = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (line >= 1 && line <= int32_t(std::size(replays))) load(rdram, frame, replays[line - 1], next_race);
    MEM_W(0, is_replay) = 1;
    MEM_B(Object::replay_loaded, career) = 1;
}

// career_setup_loaded_replay(career): sets up the replay loaded from the Controller Pak, and
// prints what it holds.
extern "C" void career_setup_loaded_replay(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr mode_is = address(0x800A1158);         // "raceType is %d\n"
    constexpr gpr event_is = address(0x800A1168);        // "event number is %d\n"
    constexpr gpr round_is = address(0x800A117C);        // "race in event is %d\n"
    constexpr gpr car_is = address(0x800A1194);          // "car is %s\n"
    constexpr gpr transmission_is = address(0x800A11A0); // "transmission is %d\n"
    constexpr gpr listed = address(0x800A11B4);          // "%d %s\n"
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    const auto print = [&](gpr format, int field) { frame.call(sdk_rmonPrintf_empty, format, get(rdram, field)); };
    copy_race(frame, next_race, saved_race);
    set(rdram, RaceSetup::replay, 1);
    MEM_B(Object::replay_loaded, career) = 1;
    print(mode_is, RaceSetup::mode);
    print(event_is, RaceSetup::event);
    print(round_is, RaceSetup::round);
    frame.call(sdk_rmonPrintf_empty, car_is, frame.call(career_car_name, car(career, get(rdram, RaceSetup::models))));
    print(transmission_is, RaceSetup::transmissions);
    for (int i = 0; i < get(rdram, RaceSetup::cars); ++i) {
        const gpr model = ADD32(next_race, RaceSetup::models + uint32_t(get(rdram, RaceSetup::slots + i * 4)) * 4);
        wdc_require_guest_range(model, 4, 4);
        const gpr name = frame.call(career_car_name, frame.call(career_car_by_model, career, MEM_W(0, model)));
        frame.call(sdk_rmonPrintf_empty, listed, i + 1, name);
    }
}

// career_setup_win_sequence(career, series): sets up the winner's ending: the GT win sequence
// for 0, the World Driver Championship's for anything else. The career does not matter.
extern "C" void career_setup_win_sequence(uint8_t* rdram, recomp_context* ctx) {
    const bool champion = int32_t(ctx->r5) != 0;
    set(rdram, RaceSetup::humans, 0);
    set(rdram, RaceSetup::slots, 7);
    drive_alone(rdram, champion ? 12 : 11, 0, champion ? Gt1Ending : Gt2Ending, false);
}

// career_setup_credits(): sets up the credits: the Mystic going around Lisbon, as a replay.
extern "C" void career_setup_credits(uint8_t* rdram, recomp_context*) {
    set(rdram, RaceSetup::humans, 0);
    set(rdram, RaceSetup::models, mystic);
    set(rdram, RaceSetup::slots, 0);
    drive_alone(rdram, 4, 2, Credits, true);
}
