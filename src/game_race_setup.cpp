#include "game_laps.h"
#include "game_warp.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include "guest_memory.h"

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // destination, source, bytes: copy words
void career_car_name(uint8_t*, recomp_context*); // car: name
void career_car_paint(uint8_t*, recomp_context*); // car: manual gearbox
void career_car_model(uint8_t*, recomp_context*); // car: model id
void career_track_course(uint8_t*, recomp_context*); // track: course
void career_track_layout(uint8_t*, recomp_context*); // track: layout
void career_track_direction(uint8_t*, recomp_context*); // track: variant
void career_track_laps(uint8_t*, recomp_context*); // track: lap count
void career_track_best_race(uint8_t*, recomp_context*); // track: float32 at race config +0x90
void career_car_by_model(uint8_t*, recomp_context*); // career, model id: car
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
}

// career_setup_quick_race(career): builds the 0xA0-byte race configuration for the
// Quick Race modes, on the game thread. The mode is already in the
// configuration. Arcade and a ghost Time Attack also use the saved copy the
// menu restarts from.
namespace {
using wdc::guest::address;

constexpr uint32_t config_bytes = 0xA0;
// Configuration u32 fields; the car, gearbox and grid arrays have 8 entries.
constexpr int humans = 0x00, entrants = 0x04, car_model = 0x08, car_manual = 0x28, grid_slot = 0x48;
constexpr int ghost_slot = 0x68;
constexpr int course = 0x70, layout = 0x74, mirrored = 0x78, variant = 0x7C, lap_count = 0x80, race_mode = 0x84;
constexpr int profile_quotient = 0x94, profile_remainder = 0x98;
constexpr int grid_size = 8;

// Career fields.
constexpr int cars = 0xB4C, car_bytes = 20, tracks = 0xE08, track_bytes = 8;
constexpr int arcade_rank = 0x1054, selected_track = 0x1068, selected_car = 0x106C; // u32
constexpr int ghost_ready = 0x1075, mirror_once = 0x10FC;                           // u8

// s16[9] per player model: the first opponent, then a profile column for each
// race length of 2, 3, 4 and 5 laps at +2, +6, +10 and +14.
constexpr int arcade_row_bytes = 18;

int32_t profile(uint8_t* rdram, gpr row, int32_t laps) {
    const int32_t column = wdc::laps::profile_column(laps);
    return column >= 2 && column <= 5 ? int32_t(MEM_H(2 + (column - 2) * 4, row)) : 0;
}
}

extern "C" void career_setup_quick_race(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    wdc_require_guest_range(career, 0x1100, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x50);
    const auto car = [&] { return ADD32(career, cars + int32_t(MEM_W(selected_car, career)) * car_bytes); };
    const auto track = [&] { return ADD32(career, tracks + int32_t(MEM_W(selected_track, career)) * track_bytes); };
    const auto name = [&](int32_t model) { return frame.call(career_car_name, frame.call(career_car_by_model, career, model)); };
    const auto player = [&](int32_t entries) {
        MEM_W(car_model, globals::next_race) = MEM_W(selected_car, career);
        MEM_W(car_manual, globals::next_race) = int32_t(frame.call(career_car_paint, car()));
        MEM_W(grid_slot, globals::next_race) = 0;
        MEM_W(entrants, globals::next_race) = entries;
        MEM_W(humans, globals::next_race) = entries;
    };

    player(1);
    MEM_W(course, globals::next_race) = int32_t(frame.call(career_track_course, track()));
    MEM_W(layout, globals::next_race) = int32_t(frame.call(career_track_layout, track()));
    MEM_W(mirrored, globals::next_race) = MEM_BU(mirror_once, career) != 0;
    if (MEM_W(mirrored, globals::next_race) != 0) MEM_B(mirror_once, career) = 0;
    MEM_W(variant, globals::next_race) = int32_t(frame.call(career_track_direction, track()));
    MEM_W(0x88, globals::next_race) = 0;
    const int32_t course_laps = int32_t(frame.call(career_track_laps, track()));
    MEM_W(lap_count, globals::next_race) = wdc::warp::race_laps(rdram, course_laps);
    MEM_W(0x8C, globals::next_race) = 0;
    const float track_value = frame.call_float(career_track_best_race, track());
    wdc::guest::store_float(rdram, globals::next_race, 0x90, track_value);

    switch (int32_t(MEM_W(race_mode, globals::next_race))) {
    case int(wdc::warp::Mode::Practice):
        MEM_W(lap_count, globals::next_race) = 0;
        return;
    case int(wdc::warp::Mode::TimeAttack):
        if (MEM_BU(ghost_ready, career) != 0) {
            // Race the ghost's saved setup, with the chosen car against it.
            frame.call(sdk_rmonPrintf_empty, rom_text::about_to_race_raceinitsave_car_is_text.address, name(MEM_W(car_model, globals::saved_race)));
            frame.call(memory_copy, globals::next_race, globals::saved_race, config_bytes);
            MEM_W(grid_slot + 4, globals::next_race) = 0;
            MEM_W(car_model + 4, globals::next_race) = MEM_W(car_model, globals::saved_race);
            MEM_W(car_manual + 4, globals::next_race) = MEM_W(car_manual, globals::saved_race);
            MEM_W(ghost_slot + 4, globals::next_race) = MEM_W(ghost_slot, globals::saved_race);
            player(2);
            MEM_W(0x88, globals::next_race) = 0;
            frame.call(sdk_rmonPrintf_empty, rom_text::ghost_should_be_racing.address);
        }
        break;
    case int(wdc::warp::Mode::Arcade): {
        const auto row = [&] { return address(globals::arcade_car_rows.address + uint32_t(MEM_W(selected_car, career)) * arcade_row_bytes); };
        int32_t rank = MEM_H(0, row());
        if (rank > 26) rank = 26;
        MEM_W(arcade_rank, career) = rank;
        // The seven opponents from that rank on, without the player's model.
        gpr candidate = address(globals::car_pace_order.address + uint32_t(rank) * 4);
        for (int i = 1; i < grid_size; candidate = ADD32(candidate, 4)) {
            const int32_t own = int32_t(frame.call(career_car_model, car()));
            const int32_t model = MEM_W(0, candidate);
            if (model == own) continue;
            MEM_W(car_model + i * 4, globals::next_race) = model;
            MEM_W(car_manual + i * 4, globals::next_race) = 0;
            ++i;
        }
        for (int i = 0; i < grid_size; ++i) MEM_W(grid_slot + i * 4, globals::next_race) = grid_size - 1 - i;
        for (int i = 0; i < grid_size; ++i) {
            const int32_t entrant = MEM_W(grid_slot + i * 4, globals::next_race);
            const gpr entrant_name = name(MEM_W(car_model, ADD32(globals::next_race, entrant * 4)));
            frame.call(sdk_rmonPrintf_empty, rom_text::number_text_4.address, i + 1, entrant_name);
        }
        MEM_W(entrants, globals::next_race) = grid_size;
        const int32_t value = profile(rdram, row(), MEM_W(lap_count, globals::next_race));
        MEM_W(profile_quotient, globals::next_race) = value / 6;
        MEM_W(profile_remainder, globals::next_race) = value % 6;
        frame.call(memory_copy, globals::saved_race, globals::next_race, config_bytes);
        break;
    }
    default:
        break;
    }
    frame.call(sdk_rmonPrintf_empty, rom_text::car_racing_should_be_text.address, name(MEM_W(car_model, globals::saved_race)));
}
