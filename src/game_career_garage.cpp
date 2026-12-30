#include "game_career_records.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void career_car_unlock_rank(uint8_t*, recomp_context*); // car: rank that unlocks it
void career_car_set_available(uint8_t*, recomp_context*); // car, available: set
void career_car_is_available(uint8_t*, recomp_context*); // car: available
void career_car_companion_flag(uint8_t*, recomp_context*); // car: open in the quick race and versus lists
void career_car_reset_results(uint8_t*, recomp_context*); // car: forgets its results
void career_car_specification(uint8_t*, recomp_context*); // car: specification, 2 to 0 for C to A
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
}

// The career's cars and teams. Layouts: src/game_career_records.h.
namespace {
using namespace wdc::career;
using wdc::guest::Frame;

gpr car_record(gpr car) {
    wdc_require_guest_range(car, CarRecord::bytes, 4);
    return car;
}
gpr team_record(gpr team) {
    wdc_require_guest_range(team, TeamRecord::bytes, 4);
    return team;
}
// A word of the car's model.
gpr model_word(uint8_t* rdram, gpr car, int field) {
    const int32_t model = MEM_W(Car::model, car_record(car));
    wdc_require_guest_index(model, CarModel::count);
    return MEM_W(field, item(CarModel::table, model, CarModel::bytes));
}
gpr car_slot(int32_t index) { return TeamRecord::cars + index * 4; }

// The cars of each team, as runs of car records.
struct Garage { uint8_t first, cars; };
constexpr Garage garages[TeamRecord::count] = {
    {6, 3}, {0, 3}, {9, 3}, {3, 3}, {14, 2}, {12, 2}, {16, 1},
    {17, 3}, {20, 3}, {23, 3}, {26, 2}, {28, 2}, {30, 2}, {32, 1}, {33, 1}};
constexpr int boss_racing = 12, interceptor = 34; // the team's third car, lent later
}

// career_car_prepare(car, model, open): prepares a car of a new career. `open` offers
// it in the quick race and versus lists from the start.
extern "C" void career_car_prepare(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    MEM_W(CarRecord::model, car) = ctx->r5;
    MEM_B(CarRecord::available, car) = 0;
    MEM_B(CarRecord::companion, car) = ctx->r6;
    MEM_W(CarRecord::palette, car) = 0;
    MEM_W(CarRecord::podiums, car) = 0;
    MEM_W(CarRecord::events, car) = 0;
}

// career_car_name(car): its name.
extern "C" void career_car_name(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::name);
}

// career_car_paint(car): its paint, 0 to 2.
extern "C" void career_car_paint(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(CarRecord::palette, car_record(ctx->r4));
}

// career_car_set_paint(car, paint): sets its paint.
extern "C" void career_car_set_paint(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(CarRecord::palette, car_record(ctx->r4)) = ctx->r5;
}

// career_car_model(car): its model.
extern "C" void career_car_model(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(CarRecord::model, car_record(ctx->r4));
}

// career_car_team_id(car): the id of its team.
extern "C" void career_car_team_id(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::team);
}

// career_car_specification(car): its specification: 2, 1, 0 for C, B, A.
extern "C" void career_car_specification(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::specification);
}

// career_car_top_speed_bar(car): its top speed as a bar of 0 to 10.
extern "C" void career_car_top_speed_bar(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::top_speed);
}

// career_car_acceleration_bar(car): its acceleration as a bar of 0 to 10.
extern "C" void career_car_acceleration_bar(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::acceleration);
}

// career_car_handling_bar(car): its handling as a bar of 0 to 10.
extern "C" void career_car_handling_bar(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::handling);
}

// career_car_weight_bar(car): its weight as a bar of 0 to 10.
extern "C" void career_car_weight_bar(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::weight_bar);
}

// career_car_engine_text(car): the text of its engine.
extern "C" void career_car_engine_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::engine);
}

// career_car_torque_text(car): the text of its torque.
extern "C" void career_car_torque_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::torque);
}

// career_car_power_text(car): the text of its power.
extern "C" void career_car_power_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::power);
}

// career_car_gearbox_text(car): the text of its gearbox.
extern "C" void career_car_gearbox_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::gearbox);
}

// career_car_wheelbase_text(car): the text of its wheelbase.
extern "C" void career_car_wheelbase_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::wheelbase);
}

// career_car_track_width_text(car): the text of its track width.
extern "C" void career_car_track_width_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::track);
}

// career_car_weight_text(car): the text of its weight.
extern "C" void career_car_weight_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::weight);
}

// career_car_tires_text(car): the text of its tires.
extern "C" void career_car_tires_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::tires);
}

// career_car_brakes_text(car): the text of its brakes.
extern "C" void career_car_brakes_text(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::brakes);
}

// career_car_unlock_rank(car): the driver rank that unlocks it.
extern "C" void career_car_unlock_rank(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::unlock_rank);
}

// career_car_set_available(car, available): sets whether the team lends it. A car once
// lent stays open in the quick race and versus lists.
extern "C" void career_car_set_available(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    const int32_t available = ctx->r5 & 0xFF;
    MEM_B(CarRecord::available, car) = available;
    if (available != 0) MEM_B(CarRecord::companion, car) = 1;
}

// career_car_set_open_in_quick_race(car, open): opens it in the quick race and versus lists.
extern "C" void career_car_set_open_in_quick_race(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(CarRecord::companion, car_record(ctx->r4)) = ctx->r5;
}

// career_car_owner_wants_driver(car): whether more than half of its events ended on
// the podium. The owner then asks a leaving driver to stay.
extern "C" void career_car_owner_wants_driver(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    ctx->r2 = int32_t(MEM_W(CarRecord::events, car)) < int32_t(uint32_t(MEM_W(CarRecord::podiums, car)) * 2);
}

// career_car_reset_results(car): forgets its results.
extern "C" void career_car_reset_results(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    MEM_W(CarRecord::podiums, car) = 0;
    MEM_W(CarRecord::events, car) = 0;
}

// career_car_count_podium(car): counts an event finished on the podium.
extern "C" void career_car_count_podium(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    MEM_W(CarRecord::podiums, car) = MEM_W(CarRecord::podiums, car) + 1;
    MEM_W(CarRecord::events, car) = MEM_W(CarRecord::events, car) + 1;
}

// career_car_count_other_finish(car): counts an event finished off the podium.
extern "C" void career_car_count_other_finish(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    MEM_W(CarRecord::events, car) = MEM_W(CarRecord::events, car) + 1;
}

// career_team_prepare(team, id, car records, available): prepares a team of a new career.
// Boss Racing starts with two cars; its third is the Interceptor.
extern "C" void career_team_prepare(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const int32_t id = ctx->r5;
    const uint32_t cars = uint32_t(ctx->r6);
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(TeamRecord::available, team) = ctx->r7;
    MEM_W(TeamRecord::id, team) = id;
    MEM_W(TeamRecord::message, team) = NoMessage;
    MEM_B(TeamRecord::raced, team) = 0;
    MEM_W(TeamRecord::events, team) = 0;
    MEM_W(TeamRecord::selected, team) = 0;
    if (id < 0 || id >= TeamRecord::count) {
        frame.call(sdk_rmonPrintf_empty, rom_text::error_ifaceteam_setproperties);
        return;
    }
    const Garage garage = garages[id];
    const auto car = [&](int index) { return int32_t(cars + uint32_t(index) * CarRecord::bytes); };
    for (int i = 0; i < garage.cars; ++i) MEM_W(car_slot(i), team) = car(garage.first + i);
    if (id == boss_racing) MEM_W(car_slot(2), team) = car(interceptor);
    MEM_W(TeamRecord::car_class, team) = garage.cars;
}

// career_team_close(team): closes it and its cars, and forgets their results.
extern "C" void career_team_close(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    MEM_B(TeamRecord::available, team) = 0;
    MEM_B(TeamRecord::raced, team) = 0;
    MEM_W(TeamRecord::events, team) = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(TeamRecord::car_class, team)); ++i) {
        frame.call(career_car_set_available, MEM_W(car_slot(i), team), 0);
        frame.call(career_car_reset_results, MEM_W(car_slot(i), team));
    }
}

// career_team_name(team): its name.
extern "C" void career_team_name(uint8_t* rdram, recomp_context* ctx) {
    const int32_t id = MEM_W(TeamRecord::id, team_record(ctx->r4));
    wdc_require_guest_index(id, TeamRecord::count);
    ctx->r2 = MEM_W(0, item(globals::team_names.address, id));
}

// career_team_owner_name(team): its owner's name.
extern "C" void career_team_owner_name(uint8_t* rdram, recomp_context* ctx) {
    const int32_t id = MEM_W(TeamRecord::id, team_record(ctx->r4));
    wdc_require_guest_index(id, TeamRecord::count);
    ctx->r2 = MEM_W(0, item(globals::team_owner_names.address, id));
}

// career_team_id(team): its id, 0 to 14.
extern "C" void career_team_id(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TeamRecord::id, team_record(ctx->r4));
}

// career_team_lends_car(team): whether it lends any car.
extern "C" void career_team_lends_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    bool any = false;
    for (int32_t i = 0; !any && i < int32_t(MEM_W(TeamRecord::car_class, team)); ++i)
        any = frame.call(career_car_is_available, MEM_W(car_slot(i), team)) != 0;
    ctx->r2 = any;
}

// career_team_set_available(team, available): sets whether the quick race lists offer it.
extern "C" void career_team_set_available(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(TeamRecord::available, team_record(ctx->r4)) = ctx->r5;
}

// career_team_lend_cars_for_rank(team, driver rank): lends each car the rank has earned, one rank
// early once the driver has finished two events for the team. The last car lent
// leaves the message that offers it.
extern "C" void career_team_lend_cars_for_rank(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const int32_t rank = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(TeamRecord::message, team) = NoMessage;
    for (int32_t i = 0; i < int32_t(MEM_W(TeamRecord::car_class, team)); ++i) {
        const auto car = [&] { return MEM_W(car_slot(i), team); };
        int32_t unlock = frame.call(career_car_unlock_rank, car());
        if (int32_t(MEM_W(TeamRecord::events, team)) >= 2) ++unlock;
        if (unlock < rank || frame.call(career_car_is_available, car()) != 0) continue;
        frame.call(career_car_set_available, car(), 1);
        switch (int32_t(frame.call(career_car_specification, car()))) {
        case 0: MEM_W(TeamRecord::message, team) = BestCar; break;
        case 1: MEM_W(TeamRecord::message, team) = NewCar; break;
        case 2: MEM_W(TeamRecord::message, team) = Welcome; break;
        }
    }
}

// career_team_open_if_car_open(team): offers it in the quick race lists if any of its cars is
// open there. It never closes a team.
extern "C" void career_team_open_if_car_open(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(MEM_W(TeamRecord::car_class, team)); ++i)
        if (frame.call(career_car_companion_flag, MEM_W(car_slot(i), team)) != 0) MEM_B(TeamRecord::available, team) = 1;
}

// career_team_set_boss_car_count(team, cars): sets how many cars Boss Racing lends, up to three.
// Other teams ignore it.
extern "C" void career_team_set_boss_car_count(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const int32_t cars = ctx->r5;
    if (int32_t(MEM_W(TeamRecord::id, team)) == boss_racing && cars < 4) MEM_W(TeamRecord::car_class, team) = cars;
}

// career_team_select_car(team, index): selects a car and returns its record. An index past
// the last car returns the first, but is still kept.
extern "C" void career_team_select_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const int32_t index = ctx->r5;
    MEM_W(TeamRecord::selected, team) = index;
    if (index >= int32_t(MEM_W(TeamRecord::car_class, team))) ctx->r2 = MEM_W(car_slot(0), team);
    else ctx->r2 = MEM_W(car_slot(index), team);
}

// career_team_select_next_car(team): selects the next car, or the first after the last. Returns it.
extern "C" void career_team_select_next_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    int32_t selected = MEM_W(TeamRecord::selected, team) + 1;
    const int32_t cars = MEM_W(TeamRecord::car_class, team);
    if (selected >= cars) selected -= cars;
    MEM_W(TeamRecord::selected, team) = selected;
    ctx->r2 = MEM_W(car_slot(selected), team);
}

// career_team_select_previous_car(team): selects the previous car, or the last before the first.
// Returns it.
extern "C" void career_team_select_previous_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    int32_t selected = MEM_W(TeamRecord::selected, team) - 1;
    if (selected < 0) selected += int32_t(MEM_W(TeamRecord::car_class, team));
    MEM_W(TeamRecord::selected, team) = selected;
    ctx->r2 = MEM_W(car_slot(selected), team);
}

// career_team_selected_car_index(team): which of its cars is selected.
extern "C" void career_team_selected_car_index(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TeamRecord::selected, team_record(ctx->r4));
}

// career_team_message(team): its news for the driver, or 8 for none.
extern "C" void career_team_message(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TeamRecord::message, team_record(ctx->r4));
}

// career_team_forget_message(team): forgets its news. An uncalled reader of the raced flag
// follows at 80056C80.
extern "C" void career_team_forget_message(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(TeamRecord::message, team_record(ctx->r4)) = NoMessage;
}

// career_team_set_raced(team, raced): sets whether the driver has raced for it since
// joining. Nothing reads this.
extern "C" void career_team_set_raced(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(TeamRecord::raced, team_record(ctx->r4)) = ctx->r5;
}

// career_team_events_finished(team): events finished for it since joining.
extern "C" void career_team_events_finished(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TeamRecord::events, team_record(ctx->r4));
}

// career_team_set_events_finished(team, events): sets the events finished for it.
extern "C" void career_team_set_events_finished(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(TeamRecord::events, team_record(ctx->r4)) = ctx->r5;
}
