#include "game_menu.h"

extern "C" {
void text_set_baby(uint8_t*, recomp_context*); // text, slot, string: set
void career_car_specification(uint8_t*, recomp_context*); // car: class
void career_car_engine_text(uint8_t*, recomp_context*); // car: engine
void career_car_torque_text(uint8_t*, recomp_context*); // car: torque
void career_car_power_text(uint8_t*, recomp_context*); // car: power
void career_car_gearbox_text(uint8_t*, recomp_context*); // car: gearbox
void career_car_wheelbase_text(uint8_t*, recomp_context*); // car: wheelbase
void career_car_track_width_text(uint8_t*, recomp_context*); // car: track
void career_car_weight_text(uint8_t*, recomp_context*); // car: weight
void career_car_tires_text(uint8_t*, recomp_context*); // car: tires
void career_car_brakes_text(uint8_t*, recomp_context*); // car: brakes
void career_car_unlock_rank(uint8_t*, recomp_context*); // car: rank that unlocks it
void career_team_name(uint8_t*, recomp_context*); // team: name
void career_team_id(uint8_t*, recomp_context*); // team: id
void career_team_events_finished(uint8_t*, recomp_context*); // team: events finished for it since joining
void career_team_10_stopped_lending(uint8_t*, recomp_context*); // career: team 10's rank is hidden
void career_history_with_team_3(uint8_t*, recomp_context*); // career: team 3's progress
void career_own_team_id(uint8_t*, recomp_context*); // career: own team's id
void career_own_team(uint8_t*, recomp_context*); // career: own team
void details_load_team_helmet_and_logo(uint8_t*, recomp_context*); // page, team: load its badge
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// details_set_car(page, team, car): the texts of a car's details page. A
// locked car also shows the rank that unlocks it. Game thread; all three are
// guest records. The strings are the ROM's.
namespace {
using namespace wdc::menu;
constexpr int texts = 0x248, first_shown = 0x7C0, last_shown = 0x7C4, columns = 0x7C8, scroll = 0x7CC, text_count = 0x7D0;
constexpr int unlock_text = 0x18, team_text = 9, first_value = 0xF;
constexpr gpr availability = address(0x800A158C), next_rank = address(0x800A159C), rank = address(0x800A15A4);
constexpr gpr hidden_rank = address(0x800A15AC), hidden_rank_2 = address(0x800A15B4); // both "rank --"
// Captions of texts 1 to 14; the team's name takes the place of one.
constexpr uint32_t captions[] = {
    0x800A15BC, 0x800A15C8, 0x800A15D8, 0x800A15E4, 0x800A15EC, 0x800A15F4, 0x800A15FC, 0x800A1604,
    0, 0x800A1610, 0x800A161C, 0x800A1624, 0x800A162C, 0x800A1634};
constexpr recomp_func_t* values[] = {career_car_engine_text, career_car_torque_text, career_car_power_text, career_car_gearbox_text, career_car_wheelbase_text,
    career_car_track_width_text, career_car_weight_text, career_car_tires_text, career_car_brakes_text};
}

extern "C" void details_set_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr page = ctx->r4, team = ctx->r5, car = ctx->r6;
    wdc_require_guest_range(page, text_count + 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto text = [&](int index) { return ADD32(page, texts + index * Menu::label_bytes); };
    const auto set = [&](int index, gpr string) { frame.call(text_set_baby, text(index), index, string); };
    MEM_W(scroll, page) = 0;
    MEM_W(columns, page) = 9;
    MEM_W(text_count, page) = 25;
    MEM_W(first_shown, page) = MEM_W(last_shown, page);

    if (!offers_car(rdram, frame, car)) {
        const gpr line = frame.local(0x30);
        set(0, availability);
        const auto team_id = [&] { return int32_t(frame.call(career_team_id, team)); };
        const int32_t id = team_id();
        // The own team's next car needs one rank more once two are earned.
        if (int32_t(frame.call(career_own_team_id, career)) == id &&
            int32_t(frame.call(career_team_events_finished, frame.call(career_own_team, career))) >= 2)
            frame.call(sdk_sprintf, line, next_rank, frame.call(career_car_unlock_rank, car) + 1);
        else
            frame.call(sdk_sprintf, line, rank, frame.call(career_car_unlock_rank, car));
        if (team_id() == 10 && frame.call(career_team_10_stopped_lending, career) != 0) frame.call(sdk_sprintf, line, hidden_rank);
        if (team_id() == 3) {
            const auto progress = [&] { return int32_t(frame.call(career_history_with_team_3, career)); };
            if ((progress() == 0 && int32_t(frame.call(career_car_specification, car)) < 2) || progress() == 2)
                frame.call(sdk_sprintf, line, hidden_rank_2);
        }
        set(unlock_text, line);
    }
    for (int i = 1; i < first_value; ++i)
        set(i, i == team_text ? frame.call(career_team_name, team) : address(captions[i - 1]));
    for (int i = 0; i < int(std::size(values)); ++i) set(first_value + i, frame.call(values[i], car));
    for (int32_t i = 0; i < int32_t(MEM_W(text_count, page)); ++i) color(frame, text(i), light);
    frame.call(details_load_team_helmet_and_logo, page, MEM_W(0, selected_team));
}
