#include "game_career_object.h"
#include "game_menu.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void career_car_team_id(uint8_t*, recomp_context*); // car: the id of its team
void career_car_set_available(uint8_t*, recomp_context*); // car, available: sets whether the team lends it
void career_car_is_available(uint8_t*, recomp_context*); // car: whether the team lends it
void career_car_owner_wants_driver(uint8_t*, recomp_context*); // car: whether most of its events ended on the podium
void career_team_set_available(uint8_t*, recomp_context*); // team, available: sets whether the quick race lists offer it
void career_team_lend_cars_for_rank(uint8_t*, recomp_context*); // team, driver rank: lends each car the rank has earned
void career_team_open_if_car_open(uint8_t*, recomp_context*); // team: offers it in the quick race lists if any car is open there
void career_team_set_boss_car_count(uint8_t*, recomp_context*); // team, cars: sets how many cars Boss Racing lends
void career_team_select_car(uint8_t*, recomp_context*); // team, index: selects a car and returns its record
void career_team_message(uint8_t*, recomp_context*); // team: its news for the driver, or 8 for none
void career_team_forget_message(uint8_t*, recomp_context*); // team: forgets its news
void career_driver_rank_from_points(uint8_t*, recomp_context*); // driver: rank, 30 down to 1
void career_driver_set_cups_won(uint8_t*, recomp_context*); // driver, s32[3]: sets the cups won
void career_track_set_available(uint8_t*, recomp_context*); // track, available: sets whether the menus offer it
void career_event_offer(uint8_t*, recomp_context*); // event: offers it
void career_event_offer_for_cups(uint8_t*, recomp_context*); // event, s32[3] cups: offers it if they are enough
void career_event_keep_better_cup(uint8_t*, recomp_context*); // event, medal: keeps a cup better than the one won
void career_event_best_cup(uint8_t*, recomp_context*); // event: the best cup won: 0 is gold, 3 none
void career_gt1_events_offered(uint8_t*, recomp_context*); // career: any GT1 event available
void career_lend_earned_cars(uint8_t*, recomp_context*); // career: lends the cars the driver has earned
void career_open_quick_race_teams(uint8_t*, recomp_context*); // career: opens the teams with a car the quick race offers
void career_own_team_id(uint8_t*, recomp_context*); // career: own team's id
void career_offer_event(uint8_t*, recomp_context*); // career, event id: offers it
void career_car_by_model(uint8_t*, recomp_context*); // career, model: car
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// What the driver has earned: cars from the teams, the news they send, cups and
// events, and the button codes that give all of it away. src/game_career_garage.cpp
// and src/game_career_events.cpp hold the rules for one record.
namespace {
using namespace wdc::career;
using wdc::guest::Frame;

constexpr int rival_teams[] = {4, 10}; // joining the first closes the second
constexpr int choosy_team = 3;         // lends no more cars once the driver has left it
constexpr int boss_racing = 12;
constexpr int gt1_events = 10;
constexpr int most_restarts = 9;

int team_stage(uint8_t* rdram, gpr career) { return MEM_BU(Object::team3_stage, career); }

// An item for the news page: who sends it, then what it says, which completes it.
void sender(uint8_t* rdram, gpr career, int32_t from) {
    const int32_t count = MEM_W(Object::news_count, career);
    wdc_require_guest_index(count, Object::news_room);
    MEM_W(Object::news + count * NewsItem::bytes + NewsItem::team, career) = from;
}
void message(uint8_t* rdram, gpr career, int32_t text) {
    const int32_t count = MEM_W(Object::news_count, career);
    MEM_W(Object::news + count * NewsItem::bytes + NewsItem::message, career) = text;
    MEM_W(Object::news_count, career) = count + 1;
}
int32_t cup(const Frame& frame, gpr career, int id) { return frame.call(career_event_best_cup, event(career, id)); }

// Packs the cups of ten events, two bits each, the first event lowest.
void pack_cups(uint8_t* rdram, const Frame& frame, gpr career, int first, gpr packed) {
    for (int i = series_events - 1; i >= 0; --i) {
        const int32_t medal = cup(frame, career, first + i);
        if (medal > 0 && medal <= 3) AT_W(packed) = AT_W(packed) | medal;
        if (i > 0) AT_W(packed) = AT_W(packed) << 2;
    }
}
void say(const Frame& frame, uint32_t text) { frame.call(sdk_rmonPrintf_empty, address(text)); }
void lend(const Frame& frame, gpr career, int model) {
    frame.call(career_car_set_available, frame.call(career_car_by_model, career, model), 1);
}
bool toggle(uint8_t* rdram, gpr career, int flag) {
    const bool on = MEM_BU(flag, career) == 0;
    MEM_B(flag, career) = on;
    return on;
}
}

// career_retire_from_event(career): retires from a championship event. The driver counts as
// last, and still gets the cars that the rank has earned.
extern "C" void career_retire_from_event(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(Object::standings, career) = grid_size - 1;
    frame.call(career_lend_earned_cars, career);
}

// career_collect_team_news(career): collects the news for the page that follows an event or a
// change of team. When the driver leaves a team, that is its owner's goodbye. After an
// event it is what the teams of the open series offer, or else the own team's word on
// the result.
extern "C" void career_collect_team_news(uint8_t* rdram, recomp_context* ctx) {
    constexpr int car_offer_page = 0x12;
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(Object::news_count, career) = 0;
    MEM_W(Object::news_read, career) = 0;
    if (int32_t(globals::menu_page(rdram)) == car_offer_page) {
        sender(rdram, career, frame.call(career_own_team_id, career));
        const bool good = frame.call(career_car_owner_wants_driver, MEM_W(Object::own_car, career)) != 0;
        message(rdram, career, good ? PleaseStay : Goodbye);
        return;
    }

    const bool gt2 = int32_t(globals::career_series(rdram)) == Gt2;
    for (int id = gt2 ? 0 : gt2_teams; id < (gt2 ? gt2_teams : TeamRecord::count); ++id) {
        const int32_t offer = frame.call(career_team_message, team(career, id));
        if (offer == NoMessage) continue;
        sender(rdram, career, id);
        message(rdram, career, offer);
        frame.call(career_team_forget_message, team(career, id));
    }
    frame.call(sdk_rmonPrintf_empty, rom_text::message_count_number, MEM_W(Object::news_count, career));
    if (MEM_W(Object::news_count, career) != 0) return;

    const int32_t own = frame.call(career_own_team_id, career);
    sender(rdram, career, own);
    frame.call(sdk_rmonPrintf_empty, rom_text::team_id_is_number, own);
    const int32_t mode = MEM_W(RaceSetup::mode, globals::next_race);
    const bool raced = mode == Championship || mode == Gt2Ending || mode == Gt1Ending;
    message(rdram, career, raced && MEM_W(Object::standings, career) == 0 ? Won : Lost);
}

// career_take_car_and_join_team(career, car): the driver takes a car and joins its team. Joining
// team 4 closes team 10, and joining team 3 opens the rest of its cars.
extern "C" void career_take_car_and_join_team(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4), own_car = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(Object::own_car, career) = own_car;
    const int32_t id = frame.call(career_car_team_id, own_car);
    MEM_W(Object::own_team, career) = id;
    frame.call(sdk_rmonPrintf_empty, rom_text::new_team_is_number, id, career);
    if (id == rival_teams[0]) MEM_B(Object::team10_closed, career) = 1;
    if (id == choosy_team && team_stage(rdram, career) == NeverJoined) MEM_B(Object::team3_stage, career) = Joined;
}

// career_lend_earned_cars(career): lends the cars that the driver's rank has earned, those of
// GT1 only once it is open. Team 3 lends one car to a driver who has not joined it and
// none to one who has left. Team 10 lends none after the driver joined team 4.
extern "C" void career_lend_earned_cars(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    const int32_t rank = frame.call(career_driver_rank_from_points, career);
    const auto willing = [&] {
        if (team_stage(rdram, career) == NeverJoined &&
            frame.call(career_car_is_available, frame.call(career_team_select_car, team(career, choosy_team), 0)) == 0) return true;
        return team_stage(rdram, career) == Joined;
    };
    for (int id = 0; id < gt2_teams; ++id)
        if (id != choosy_team || willing()) frame.call(career_team_lend_cars_for_rank, team(career, id), rank);
    if (frame.call(career_gt1_events_offered, career) != 0)
        for (int id = gt2_teams; id < TeamRecord::count; ++id)
            if (id != rival_teams[1] || MEM_BU(Object::team10_closed, career) == 0)
                frame.call(career_team_lend_cars_for_rank, team(career, id), rank);
    frame.call(career_open_quick_race_teams, career);
}

// career_open_quick_race_teams(career): opens each team that has a car the quick race offers.
extern "C" void career_open_quick_race_teams(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    for (int id = 0; id < TeamRecord::count; ++id) frame.call(career_team_open_if_car_open, team(career, id));
}

// career_offer_event(career, id): offers an event, 0 to 19.
extern "C" void career_offer_event(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(career_event_offer, event(ctx->r4, ctx->r5));
}

// career_restore_cups(career, GT1 cups, GT2 cups): gives the events the cups of a saved
// driver, packed as career_pack_cups does.
extern "C" void career_restore_cups(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    int32_t gt1 = ctx->r5, gt2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    for (int i = 0; i < series_events; ++i, gt1 >>= 2) frame.call(career_event_keep_better_cup, event(career, gt1_events + i), gt1 & 3);
    for (int i = 0; i < series_events; ++i, gt2 >>= 2) frame.call(career_event_keep_better_cup, event(career, i), gt2 & 3);
}

// career_pack_cups(career, u32* GT1 cups, u32* GT2 cups): packs the events' cups for a
// saved driver: two bits each, the first event lowest. 0 is gold, 3 none.
extern "C" void career_pack_cups(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4, gt1 = ctx->r5, gt2 = ctx->r6;
    wdc_require_guest_range(gt1, 4, 4);
    wdc_require_guest_range(gt2, 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    AT_W(gt1) = 0;
    AT_W(gt2) = 0;
    pack_cups(rdram, frame, career, gt1_events, gt1);
    pack_cups(rdram, frame, career, 0, gt2);
}

// career_count_cups_and_offer_events(career): counts the cups won and offers the events they have earned.
// Cups of GT2 open events of GT2 only, and the same for GT1. The driver's record gets
// the sum.
extern "C" void career_count_cups_and_offer_events(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    const gpr cups = frame.local(0x48), all_cups = frame.local(0x54); // s32[3]: gold, silver, bronze
    const auto count = [&](int first) {
        for (int i = 0; i < series_events; ++i)
            if (const int32_t medal = cup(frame, career, first + i); medal >= 0 && medal < 3)
                MEM_W(medal * 4, cups) = MEM_W(medal * 4, cups) + 1;
    };
    const auto offer = [&](int first) {
        for (int i = 0; i < series_events; ++i) frame.call(career_event_offer_for_cups, event(career, first + i), cups);
    };
    const auto gt1_open = [&] { return frame.call(career_gt1_events_offered, career) != 0; };
    wdc::guest::copy_words(rdram, cups, globals::no_seconds, 12);
    count(0);
    offer(0);
    wdc::guest::copy_words(rdram, all_cups, cups, 12);
    for (int medal = 0; medal < 3; ++medal) MEM_W(medal * 4, cups) = 0;
    if (gt1_open()) count(gt1_events);
    if (gt1_open()) offer(gt1_events);
    for (int medal = 0; medal < 3; ++medal)
        MEM_W(medal * 4, all_cups) = MEM_W(medal * 4, all_cups) + MEM_W(medal * 4, cups);
    frame.call(career_driver_set_cups_won, career, all_cups);
}

// career_code_gt1_cars(career): the code for the GT1 cars: lends models 17 to 33 and opens
// their teams. The Falcon Interceptor has its own code.
extern "C" void career_code_gt1_cars(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    say(frame, rom_text::cheat_gt1_cars.address); // "cheat gt1 cars\n"
    for (int model = challenger + 1; model < interceptor; ++model) lend(frame, career, model);
    for (int id = gt2_teams; id < TeamRecord::count; ++id) frame.call(career_team_set_available, team(career, id), 1);
}

// career_code_gt2_cars(career): the code for the GT2 cars: lends models 0 to 16 and opens
// their teams. It also opens team 7, the first of GT1.
extern "C" void career_code_gt2_cars(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    say(frame, rom_text::cheat_gt2_cars.address); // "cheat gt2 cars\n"
    for (int model = 0; model <= challenger; ++model) lend(frame, career, model);
    for (int id = 0; id <= gt2_teams; ++id) frame.call(career_team_set_available, team(career, id), 1);
}

// career_code_gt1_events(career): the code for the GT1 events.
extern "C" void career_code_gt1_events(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    say(frame, rom_text::cheat_gt1_events.address); // "cheat gt1 events\n"
    for (int id = gt1_events; id < all_events; ++id) frame.call(career_offer_event, career, id);
}

// career_code_gt2_events(career): the code for the GT2 events.
extern "C" void career_code_gt2_events(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    say(frame, rom_text::cheat_gt2_events.address); // "cheat gt2 events\n"
    for (int id = 0; id < gt1_events; ++id) frame.call(career_offer_event, career, id);
}

// career_code_all_tracks(career): the code for the tracks.
extern "C" void career_code_all_tracks(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    say(frame, rom_text::cheat_tracks.address); // "cheat tracks\n"
    for (int id = 0; id < TrackInfo::count; ++id) frame.call(career_track_set_available, track(career, id), 1);
}

// career_code_falcon_interceptor(career): the code for the Falcon Interceptor, Boss Racing's third car.
extern "C" void career_code_falcon_interceptor(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    say(frame, rom_text::cheat_interceptor.address); // "cheat interceptor\n"
    lend(frame, career, interceptor);
    frame.call(career_team_set_boss_car_count, team(career, boss_racing), 3);
}

// career_code_falcon_challenger(career): the code for the EXR Challenger, team 6's only car. The
// menus call it Falcon Challenger.
extern "C" void career_code_falcon_challenger(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    say(frame, rom_text::cheat_challenger.address); // "cheat challenger\n"
    lend(frame, career, challenger);
    frame.call(career_team_set_available, team(career, 6), 1);
}

// career_code_infinite_restarts(career): the code for infinite restarts, on or off. On also fills the
// restarts.
extern "C" void career_code_infinite_restarts(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sdk_rmonPrintf_empty, rom_text::cheat_infinite_restarts, career); // "cheat infinite restarts\n"
    if (toggle(rdram, career, Object::infinite_restarts)) MEM_W(Object::restarts, career) = most_restarts;
}

// career_code_mirrored_championship(career): the code for a mirrored championship, on or off.
extern "C" void career_code_mirrored_championship(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    say(frame, rom_text::cheat_mirror_championship.address); // "cheat mirror championship\n"
    toggle(rdram, career, Object::mirror_races);
}

// career_code_race_select(career): the code to choose the round of a championship event, on or off.
extern "C" void career_code_race_select(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    say(frame, rom_text::cheat_race_select.address); // "cheat race Select\n"
    toggle(rdram, career, Object::race_select);
}

// career_code_win_sequences(career): the code that adds the win sequences to the options page.
extern "C" void career_code_win_sequences(uint8_t* rdram, recomp_context* ctx) {
    const gpr career = object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    say(frame, rom_text::cheat_open_win_sequence.address); // "cheat open win sequence\n"
    MEM_B(Object::ending, career) = 1;
}

// career_code_prints_only(): the code "cheat disable team specials". It only prints that.
extern "C" void career_code_prints_only(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    say(frame, rom_text::cheat_disable_team_specials.address);
}
