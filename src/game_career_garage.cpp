#include "game_career_records.h"

extern "C" {
void func_800565A0(uint8_t*, recomp_context*); // car: rank that unlocks it
void func_800565BC(uint8_t*, recomp_context*); // car, available: set
void func_800565E0(uint8_t*, recomp_context*); // car: available
void func_800565EC(uint8_t*, recomp_context*); // car: open in the quick race and versus lists
void func_8005663C(uint8_t*, recomp_context*); // car: forgets its results
void func_80056418(uint8_t*, recomp_context*); // car: specification, 2 to 0 for C to A
void func_8006F63C(uint8_t*, recomp_context*); // debug print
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
constexpr gpr unknown_team = address(0x8009E7D8); // "error IFaceTeam::SetProperties\n"
}

// USA func_80056390(car, model, open): prepares a car of a new career. `open` offers
// it in the quick race and versus lists from the start.
extern "C" void func_80056390(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    MEM_W(CarRecord::model, car) = ctx->r5;
    MEM_B(CarRecord::available, car) = 0;
    MEM_B(CarRecord::companion, car) = ctx->r6;
    MEM_W(CarRecord::palette, car) = 0;
    MEM_W(CarRecord::podiums, car) = 0;
    MEM_W(CarRecord::events, car) = 0;
}

// USA func_800563BC(car): its name.
extern "C" void func_800563BC(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::name);
}

// USA func_800563D8(car): its paint, 0 to 2.
extern "C" void func_800563D8(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(CarRecord::palette, car_record(ctx->r4));
}

// USA func_800563E4(car, paint): sets its paint.
extern "C" void func_800563E4(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(CarRecord::palette, car_record(ctx->r4)) = ctx->r5;
}

// USA func_800563F0(car): its model.
extern "C" void func_800563F0(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(CarRecord::model, car_record(ctx->r4));
}

// USA func_800563FC(car): the id of its team.
extern "C" void func_800563FC(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::team);
}

// USA func_80056418(car): its specification: 2, 1, 0 for C, B, A.
extern "C" void func_80056418(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::specification);
}

// USA func_80056434(car): its top speed as a bar of 0 to 10.
extern "C" void func_80056434(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::top_speed);
}

// USA func_80056450(car): its acceleration as a bar of 0 to 10.
extern "C" void func_80056450(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::acceleration);
}

// USA func_8005646C(car): its handling as a bar of 0 to 10.
extern "C" void func_8005646C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::handling);
}

// USA func_80056488(car): its weight as a bar of 0 to 10.
extern "C" void func_80056488(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::weight_bar);
}

// USA func_800564A4(car): the text of its engine.
extern "C" void func_800564A4(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::engine);
}

// USA func_800564C0(car): the text of its torque.
extern "C" void func_800564C0(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::torque);
}

// USA func_800564DC(car): the text of its power.
extern "C" void func_800564DC(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::power);
}

// USA func_800564F8(car): the text of its gearbox.
extern "C" void func_800564F8(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::gearbox);
}

// USA func_80056514(car): the text of its wheelbase.
extern "C" void func_80056514(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::wheelbase);
}

// USA func_80056530(car): the text of its track width.
extern "C" void func_80056530(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::track);
}

// USA func_8005654C(car): the text of its weight.
extern "C" void func_8005654C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::weight);
}

// USA func_80056568(car): the text of its tires.
extern "C" void func_80056568(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::tires);
}

// USA func_80056584(car): the text of its brakes.
extern "C" void func_80056584(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::brakes);
}

// USA func_800565A0(car): the driver rank that unlocks it.
extern "C" void func_800565A0(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = model_word(rdram, ctx->r4, CarModel::unlock_rank);
}

// USA func_800565BC(car, available): sets whether the team lends it. A car once
// lent stays open in the quick race and versus lists.
extern "C" void func_800565BC(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    const int32_t available = ctx->r5 & 0xFF;
    MEM_B(CarRecord::available, car) = available;
    if (available != 0) MEM_B(CarRecord::companion, car) = 1;
}

// USA func_800565F8(car, open): opens it in the quick race and versus lists.
extern "C" void func_800565F8(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(CarRecord::companion, car_record(ctx->r4)) = ctx->r5;
}

// USA func_80056610(car): whether more than half of its events ended on
// the podium. The owner then asks a leaving driver to stay.
extern "C" void func_80056610(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    ctx->r2 = int32_t(MEM_W(CarRecord::events, car)) < int32_t(uint32_t(MEM_W(CarRecord::podiums, car)) * 2);
}

// USA func_8005663C(car): forgets its results.
extern "C" void func_8005663C(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    MEM_W(CarRecord::podiums, car) = 0;
    MEM_W(CarRecord::events, car) = 0;
}

// USA func_8005664C(car): counts an event finished on the podium.
extern "C" void func_8005664C(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    MEM_W(CarRecord::podiums, car) = MEM_W(CarRecord::podiums, car) + 1;
    MEM_W(CarRecord::events, car) = MEM_W(CarRecord::events, car) + 1;
}

// USA func_8005666C(car): counts an event finished off the podium.
extern "C" void func_8005666C(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = car_record(ctx->r4);
    MEM_W(CarRecord::events, car) = MEM_W(CarRecord::events, car) + 1;
}

// USA func_80056680(team, id, car records, available): prepares a team of a new career.
// Boss Racing starts with two cars; its third is the Interceptor.
extern "C" void func_80056680(uint8_t* rdram, recomp_context* ctx) {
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
        frame.call(func_8006F63C, unknown_team);
        return;
    }
    const Garage garage = garages[id];
    const auto car = [&](int index) { return int32_t(cars + uint32_t(index) * CarRecord::bytes); };
    for (int i = 0; i < garage.cars; ++i) MEM_W(car_slot(i), team) = car(garage.first + i);
    if (id == boss_racing) MEM_W(car_slot(2), team) = car(interceptor);
    MEM_W(TeamRecord::car_class, team) = garage.cars;
}

// USA func_800568B4(team): closes it and its cars, and forgets their results.
extern "C" void func_800568B4(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    MEM_B(TeamRecord::available, team) = 0;
    MEM_B(TeamRecord::raced, team) = 0;
    MEM_W(TeamRecord::events, team) = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(TeamRecord::car_class, team)); ++i) {
        frame.call(func_800565BC, MEM_W(car_slot(i), team), 0);
        frame.call(func_8005663C, MEM_W(car_slot(i), team));
    }
}

// USA func_80056930(team): its name.
extern "C" void func_80056930(uint8_t* rdram, recomp_context* ctx) {
    const int32_t id = MEM_W(TeamRecord::id, team_record(ctx->r4));
    wdc_require_guest_index(id, TeamRecord::count);
    ctx->r2 = MEM_W(0, item(team_names, id));
}

// USA func_8005694C(team): its owner's name.
extern "C" void func_8005694C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t id = MEM_W(TeamRecord::id, team_record(ctx->r4));
    wdc_require_guest_index(id, TeamRecord::count);
    ctx->r2 = MEM_W(0, item(owner_names, id));
}

// USA func_80056968(team): its id, 0 to 14.
extern "C" void func_80056968(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TeamRecord::id, team_record(ctx->r4));
}

// USA func_80056980(team): whether it lends any car.
extern "C" void func_80056980(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    bool any = false;
    for (int32_t i = 0; !any && i < int32_t(MEM_W(TeamRecord::car_class, team)); ++i)
        any = frame.call(func_800565E0, MEM_W(car_slot(i), team)) != 0;
    ctx->r2 = any;
}

// USA func_800569FC(team, available): sets whether the quick race lists offer it.
extern "C" void func_800569FC(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(TeamRecord::available, team_record(ctx->r4)) = ctx->r5;
}

// USA func_80056A14(team, driver rank): lends each car the rank has earned, one rank
// early once the driver has finished two events for the team. The last car lent
// leaves the message that offers it.
extern "C" void func_80056A14(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const int32_t rank = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(TeamRecord::message, team) = NoMessage;
    for (int32_t i = 0; i < int32_t(MEM_W(TeamRecord::car_class, team)); ++i) {
        const auto car = [&] { return MEM_W(car_slot(i), team); };
        int32_t unlock = frame.call(func_800565A0, car());
        if (int32_t(MEM_W(TeamRecord::events, team)) >= 2) ++unlock;
        if (unlock < rank || frame.call(func_800565E0, car()) != 0) continue;
        frame.call(func_800565BC, car(), 1);
        switch (int32_t(frame.call(func_80056418, car()))) {
        case 0: MEM_W(TeamRecord::message, team) = BestCar; break;
        case 1: MEM_W(TeamRecord::message, team) = NewCar; break;
        case 2: MEM_W(TeamRecord::message, team) = Welcome; break;
        }
    }
}

// USA func_80056B18(team): offers it in the quick race lists if any of its cars is
// open there. It never closes a team.
extern "C" void func_80056B18(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(MEM_W(TeamRecord::car_class, team)); ++i)
        if (frame.call(func_800565EC, MEM_W(car_slot(i), team)) != 0) MEM_B(TeamRecord::available, team) = 1;
}

// USA func_80056B9C(team, cars): sets how many cars Boss Racing lends, up to three.
// Other teams ignore it.
extern "C" void func_80056B9C(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const int32_t cars = ctx->r5;
    if (int32_t(MEM_W(TeamRecord::id, team)) == boss_racing && cars < 4) MEM_W(TeamRecord::car_class, team) = cars;
}

// USA func_80056BC0(team, index): selects a car and returns its record. An index past
// the last car returns the first, but is still kept.
extern "C" void func_80056BC0(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    const int32_t index = ctx->r5;
    MEM_W(TeamRecord::selected, team) = index;
    if (index >= int32_t(MEM_W(TeamRecord::car_class, team))) ctx->r2 = MEM_W(car_slot(0), team);
    else ctx->r2 = MEM_W(car_slot(index), team);
}

// USA func_80056BEC(team): selects the next car, or the first after the last. Returns it.
extern "C" void func_80056BEC(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    int32_t selected = MEM_W(TeamRecord::selected, team) + 1;
    const int32_t cars = MEM_W(TeamRecord::car_class, team);
    if (selected >= cars) selected -= cars;
    MEM_W(TeamRecord::selected, team) = selected;
    ctx->r2 = MEM_W(car_slot(selected), team);
}

// USA func_80056C24(team): selects the previous car, or the last before the first.
// Returns it.
extern "C" void func_80056C24(uint8_t* rdram, recomp_context* ctx) {
    const gpr team = team_record(ctx->r4);
    int32_t selected = MEM_W(TeamRecord::selected, team) - 1;
    if (selected < 0) selected += int32_t(MEM_W(TeamRecord::car_class, team));
    MEM_W(TeamRecord::selected, team) = selected;
    ctx->r2 = MEM_W(car_slot(selected), team);
}

// USA func_80056C58(team): which of its cars is selected.
extern "C" void func_80056C58(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TeamRecord::selected, team_record(ctx->r4));
}

// USA func_80056C64(team): its news for the driver, or 8 for none.
extern "C" void func_80056C64(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TeamRecord::message, team_record(ctx->r4));
}

// USA func_80056C70(team): forgets its news. An uncalled reader of the raced flag
// follows at 80056C80.
extern "C" void func_80056C70(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(TeamRecord::message, team_record(ctx->r4)) = NoMessage;
}

// USA func_80056C8C(team, raced): sets whether the driver has raced for it since
// joining. Nothing reads this.
extern "C" void func_80056C8C(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(TeamRecord::raced, team_record(ctx->r4)) = ctx->r5;
}

// USA func_80056CA4(team): events finished for it since joining.
extern "C" void func_80056CA4(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TeamRecord::events, team_record(ctx->r4));
}

// USA func_80056CB0(team, events): sets the events finished for it.
extern "C" void func_80056CB0(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(TeamRecord::events, team_record(ctx->r4)) = ctx->r5;
}
