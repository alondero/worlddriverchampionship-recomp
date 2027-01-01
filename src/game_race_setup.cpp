#include "game_save_hooks.h"
#include "game_laps.h"
#include "game_race_config.h"
#include "game_warp.h"
#include "game_career_object.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include "guest_memory.h"

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // destination, source, bytes: copy words
void career_car_name(uint8_t*, recomp_context*); // car: name
void career_car_paint(uint8_t*, recomp_context*); // car: paint
void career_car_model(uint8_t*, recomp_context*); // car: model id
void career_track_course(uint8_t*, recomp_context*); // track: course
void career_track_layout(uint8_t*, recomp_context*); // track: layout
void career_track_direction(uint8_t*, recomp_context*); // track: variant
void career_track_laps(uint8_t*, recomp_context*); // track: lap count
void career_track_best_race(uint8_t*, recomp_context*); // track: float32, its best race
void career_car_by_model(uint8_t*, recomp_context*); // career, model id: car
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
}

// career_setup_quick_race(career): builds the race configuration for the
// Quick Race modes, on the game thread. The mode is already in the
// configuration. Arcade and a ghost Time Attack also use the saved copy the
// menu restarts from.
namespace {
using wdc::guest::address;
using wdc::career::grid_size;
using wdc::career::Object;
using wdc::career::RaceSetup;

constexpr int ghost = 1 * 4;         // the ghost's entry in the setup's arrays of s32

// The pace of an arcade row for a race of 2, 3, 4 or 5 laps.
int32_t profile(uint8_t* rdram, gpr row, int32_t laps) {
    const int32_t column = wdc::laps::profile_column(laps);
    return column >= 2 && column <= 5 ? int32_t(MEM_H(wdc::career::arcade_pace + (column - 2) * wdc::career::arcade_column_bytes, row)) : 0;
}
}

extern "C" void career_setup_quick_race(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    wdc_require_guest_range(career, Object::mirror_once + 4, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x50);
    const auto car = [&] { return ADD32(career, Object::cars + int32_t(MEM_W(Object::quick_car, career)) * wdc::career::CarRecord::bytes); };
    const auto track = [&] { return ADD32(career, Object::tracks + int32_t(MEM_W(Object::quick_track, career)) * wdc::career::TrackRecord::bytes); };
    const auto name = [&](int32_t model) { return frame.call(career_car_name, frame.call(career_car_by_model, career, model)); };
    const auto player = [&](int32_t entries) {
        MEM_W(RaceSetup::models, globals::next_race) = MEM_W(Object::quick_car, career);
        MEM_W(RaceSetup::paints, globals::next_race) = int32_t(frame.call(career_car_paint, car()));
        MEM_W(RaceSetup::slots, globals::next_race) = 0;
        MEM_W(RaceSetup::cars, globals::next_race) = entries;
        MEM_W(RaceSetup::humans, globals::next_race) = entries;
    };

    player(1);
    MEM_W(RaceSetup::course, globals::next_race) = int32_t(frame.call(career_track_course, track()));
    MEM_W(RaceSetup::layout, globals::next_race) = int32_t(frame.call(career_track_layout, track()));
    MEM_W(RaceSetup::mirrored, globals::next_race) = MEM_BU(Object::mirror_once, career) != 0 || wdc::race_config::mirrored_quick_race();
    if (MEM_BU(Object::mirror_once, career) != 0) MEM_B(Object::mirror_once, career) = 0;
    MEM_W(RaceSetup::reversed, globals::next_race) = int32_t(frame.call(career_track_direction, track()));
    MEM_W(RaceSetup::replay, globals::next_race) = 0;
    const int32_t course_laps = int32_t(frame.call(career_track_laps, track()));
    MEM_W(RaceSetup::laps, globals::next_race) = wdc::warp::race_laps(rdram, course_laps);
    MEM_W(RaceSetup::qualifying, globals::next_race) = 0;
    const float track_value = frame.call_float(career_track_best_race, track());
    wdc::guest::store_float(rdram, globals::next_race, RaceSetup::total, track_value);

    switch (int32_t(MEM_W(RaceSetup::mode, globals::next_race))) {
    case int(wdc::warp::Mode::Practice):
        MEM_W(RaceSetup::laps, globals::next_race) = 0;
        return;
    case int(wdc::warp::Mode::TimeAttack):
        if (MEM_BU(Object::ghost_ready, career) != 0 || (wdc::saves::hooks::load_ghost && wdc::saves::hooks::load_ghost(rdram, frame))) {
            // Race the ghost's saved setup, with the chosen car against it.
            frame.call(sdk_rmonPrintf_empty, rom_text::about_to_race_raceinitsave_car_is_text.address, name(MEM_W(RaceSetup::models, globals::saved_race)));
            frame.call(memory_copy, globals::next_race, globals::saved_race, RaceSetup::bytes);
            MEM_W(RaceSetup::slots + ghost, globals::next_race) = 0;
            MEM_W(RaceSetup::models + ghost, globals::next_race) = MEM_W(RaceSetup::models, globals::saved_race);
            MEM_W(RaceSetup::paints + ghost, globals::next_race) = MEM_W(RaceSetup::paints, globals::saved_race);
            MEM_W(RaceSetup::transmissions + ghost, globals::next_race) = MEM_W(RaceSetup::transmissions, globals::saved_race);
            player(2);
            MEM_W(RaceSetup::replay, globals::next_race) = 0;
            frame.call(sdk_rmonPrintf_empty, rom_text::ghost_should_be_racing.address);
        }
        break;
    case int(wdc::warp::Mode::Arcade): {
        const auto row = [&] { return address(globals::arcade_car_rows.address + uint32_t(MEM_W(Object::quick_car, career)) * wdc::career::arcade_row_bytes); };
        int32_t rank = MEM_H(wdc::career::arcade_lineup, row());
        if (rank > 26) rank = 26;
        MEM_W(Object::pace_rank, career) = rank;
        // The seven opponents from that rank on, without the player's model.
        gpr candidate = address(globals::car_pace_order.address + uint32_t(rank) * 4);
        for (int i = 1; i < grid_size; candidate = ADD32(candidate, 4)) {
            const int32_t own = int32_t(frame.call(career_car_model, car()));
            const int32_t model = AT_W(candidate);
            if (model == own) continue;
            MEM_W(RaceSetup::models + i * 4, globals::next_race) = model;
            MEM_W(RaceSetup::paints + i * 4, globals::next_race) = 0;
            ++i;
        }
        for (int i = 0; i < grid_size; ++i) MEM_W(RaceSetup::slots + i * 4, globals::next_race) = grid_size - 1 - i;
        for (int i = 0; i < grid_size; ++i) {
            const int32_t entrant = MEM_W(RaceSetup::slots + i * 4, globals::next_race);
            const gpr entrant_name = name(MEM_W(RaceSetup::models, ADD32(globals::next_race, entrant * 4)));
            frame.call(sdk_rmonPrintf_empty, rom_text::number_text_4.address, i + 1, entrant_name);
        }
        MEM_W(RaceSetup::cars, globals::next_race) = grid_size;
        const int32_t value = profile(rdram, row(), MEM_W(RaceSetup::laps, globals::next_race));
        MEM_W(RaceSetup::event, globals::next_race) = value / 6;
        MEM_W(RaceSetup::round, globals::next_race) = value % 6;
        frame.call(memory_copy, globals::saved_race, globals::next_race, RaceSetup::bytes);
        break;
    }
    default:
        break;
    }
    frame.call(sdk_rmonPrintf_empty, rom_text::car_racing_should_be_text.address, name(MEM_W(RaceSetup::models, globals::saved_race)));
}
