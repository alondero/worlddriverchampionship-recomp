#include "game_career_records.h"
#include "guest_globals.h"

extern "C" {
void text_copy_name_12(uint8_t*, recomp_context*); // out, name: copy up to 12 characters
void career_driver_rank_from_points(uint8_t*, recomp_context*); // driver: rank
void career_track_set_qualified(uint8_t*, recomp_context*); // track, qualified: set
void career_event_restart(uint8_t*, recomp_context*); // event: back to its first round
}

// The career's driver, tracks and events. Layouts: src/game_career_records.h.
namespace {
using namespace wdc::career;
using wdc::guest::Frame;

constexpr int32_t most_points = 100000000;

gpr driver_record(gpr driver) {
    wdc_require_guest_range(driver, Driver::bytes, 4);
    return driver;
}
gpr track_record(gpr track) {
    wdc_require_guest_range(track, TrackRecord::bytes, 4);
    return track;
}
gpr event_record(gpr event) {
    wdc_require_guest_range(event, EventRecord::bytes, 4);
    return event;
}
// The table entry of a track record.
gpr track_info(uint8_t* rdram, gpr track) {
    const int32_t id = MEM_W(TrackRecord::layout, track_record(track));
    wdc_require_guest_index(id, TrackInfo::count);
    return item(TrackInfo::table, id, TrackInfo::bytes);
}
int32_t event_id(uint8_t* rdram, gpr event) {
    const int32_t id = MEM_W(EventRecord::id, event_record(event));
    wdc_require_guest_index(id, EventRecord::count);
    return id;
}
void set_points(uint8_t* rdram, gpr driver, int32_t points) {
    MEM_W(Driver::points, driver) = points > most_points ? most_points - 1 : points;
}
int32_t rank_of(uint8_t* rdram, gpr driver) {
    const int32_t points = MEM_W(Driver::points, driver_record(driver));
    int reached = 0;
    while (reached < ranks && points >= int32_t(MEM_W(0, item(globals::career_rank_points.address, reached)))) ++reached;
    return ranks + 1 - reached;
}
}

// career_driver_start(driver, name): starts a career under a name, cut to 12 characters.
extern "C" void career_driver_start(uint8_t* rdram, recomp_context* ctx) {
    const gpr driver = driver_record(ctx->r4), name = ctx->r5;
    int length = 0;
    for (; length < Driver::name_length; ++length) {
        wdc_require_guest_range(ADD32(name, length), 1);
        const uint8_t letter = MEM_BU(length, name);
        if (letter == 0) break;
        MEM_B(length, driver) = letter;
    }
    MEM_B(length, driver) = 0;
    MEM_W(Driver::points, driver) = 0;
    for (int cup = 0; cup < 3; ++cup) MEM_W(Driver::cups + cup * 4, driver) = 0;
    MEM_W(Driver::seconds, driver) = 0;
    MEM_W(Driver::events, driver) = 0;
    MEM_W(Driver::rank, driver) = ranks;
}

// career_driver_name(driver): its name, the record's first field.
extern "C" void career_driver_name(uint8_t*, recomp_context* ctx) {
    ctx->r2 = int32_t(ctx->r4 + Driver::name);
}

// career_driver_events_finished(driver): events finished.
extern "C" void career_driver_events_finished(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Driver::events, driver_record(ctx->r4));
}

// career_driver_set_events_finished(driver, events): sets the events finished.
extern "C" void career_driver_set_events_finished(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Driver::events, driver_record(ctx->r4)) = ctx->r5;
}

// career_driver_time_raced(driver): total time raced, in seconds.
extern "C" void career_driver_time_raced(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Driver::seconds, driver_record(ctx->r4));
}

// career_driver_add_time_raced(driver, float32 seconds): adds whole seconds to the time raced.
extern "C" void career_driver_add_time_raced(uint8_t* rdram, recomp_context* ctx) {
    const gpr driver = driver_record(ctx->r4);
    const float seconds = std::bit_cast<float>(uint32_t(ctx->r5));
    MEM_W(Driver::seconds, driver) = MEM_W(Driver::seconds, driver) + TRUNC_W_S(seconds);
}

// career_driver_points(driver): career points.
extern "C" void career_driver_points(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Driver::points, driver_record(ctx->r4));
}

// career_driver_set_points(driver, points): sets the career points. More than 100000000
// become 99999999.
extern "C" void career_driver_set_points(uint8_t* rdram, recomp_context* ctx) {
    set_points(rdram, driver_record(ctx->r4), ctx->r5);
}

// career_driver_add_points(driver, points): adds career points, with the same limit.
extern "C" void career_driver_add_points(uint8_t* rdram, recomp_context* ctx) {
    const gpr driver = driver_record(ctx->r4);
    set_points(rdram, driver, int32_t(uint32_t(MEM_W(Driver::points, driver)) + uint32_t(ctx->r5)));
}

// career_driver_rank_from_points(driver): rank from the career points, 30 down to 1.
extern "C" void career_driver_rank_from_points(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = rank_of(rdram, ctx->r4);
}

// career_driver_store_rank(driver): stores the current rank in the record.
extern "C" void career_driver_store_rank(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Driver::rank, driver_record(ctx->r4)) = rank_of(rdram, ctx->r4);
}

// career_driver_next_rank_points(driver): career points of the next rank, or 0 at rank 1.
extern "C" void career_driver_next_rank_points(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t rank = frame.call(career_driver_rank_from_points, ctx->r4);
    ctx->r2 = rank == 1 ? 0 : MEM_W(0, item(globals::career_rank_points.address, ranks + 1 - rank));
}

// career_driver_cups_won(driver, medal): cups won: 0 is gold, 1 silver, 2 bronze.
extern "C" void career_driver_cups_won(uint8_t* rdram, recomp_context* ctx) {
    const int32_t medal = ctx->r5;
    wdc_require_guest_index(medal, 3);
    ctx->r2 = MEM_W(Driver::cups + medal * 4, driver_record(ctx->r4));
}

// career_driver_set_cups_won(driver, s32[3]): sets the cups won.
extern "C" void career_driver_set_cups_won(uint8_t* rdram, recomp_context* ctx) {
    const gpr driver = driver_record(ctx->r4), cups = ctx->r5;
    wdc_require_guest_range(cups, 12, 4);
    wdc::guest::copy_words(rdram, ADD32(driver, Driver::cups), cups, 12);
}

// career_track_prepare(track, id): prepares a track of a new career.
extern "C" void career_track_prepare(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = track_record(ctx->r4);
    const int32_t id = ctx->r5;
    wdc_require_guest_index(id, TrackInfo::count);
    MEM_W(TrackRecord::layout, track) = id;
    MEM_B(TrackRecord::qualified, track) = 0;
    MEM_B(TrackRecord::available, track) = MEM_BU(TrackInfo::open, item(TrackInfo::table, id, TrackInfo::bytes));
}

// career_track_course_name(track): its course's name.
extern "C" void career_track_course_name(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(0, item(globals::track_records.address, MEM_W(TrackInfo::course, track_info(rdram, ctx->r4)), course_bytes));
}

// career_track_course(track): its course.
extern "C" void career_track_course(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TrackInfo::course, track_info(rdram, ctx->r4));
}

// career_track_id(track): its id, 0 to 57.
extern "C" void career_track_id(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TrackRecord::layout, track_record(ctx->r4));
}

// career_track_layout(track): its layout: 0 to 2 are A to C.
extern "C" void career_track_layout(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TrackInfo::layout, track_info(rdram, ctx->r4));
}

// career_track_direction(track): whether it runs in reverse.
extern "C" void career_track_direction(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(TrackInfo::reversed, track_info(rdram, ctx->r4));
}

// career_track_set_available(track, available): sets whether the menus offer it.
extern "C" void career_track_set_available(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(TrackRecord::available, track_record(ctx->r4)) = ctx->r5;
}

// career_track_laps(track): laps of its races.
extern "C" void career_track_laps(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TrackInfo::laps, track_info(rdram, ctx->r4));
}

// career_track_best_lap(track): its best lap, float32 in seconds.
extern "C" void career_track_best_lap(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = wdc::guest::load_float(rdram, track_info(rdram, ctx->r4), TrackInfo::lap_seconds);
}

// career_track_set_best_lap(track, float32): sets its best lap.
extern "C" void career_track_set_best_lap(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(TrackInfo::lap_seconds, track_info(rdram, ctx->r4)) = ctx->r5;
}

// career_track_best_lap_holder(track): who holds its best lap.
extern "C" void career_track_best_lap_holder(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = ADD32(track_info(rdram, ctx->r4), TrackInfo::lap_holder);
}

// career_track_set_best_lap_holder(track, name): sets who holds its best lap.
extern "C" void career_track_set_best_lap_holder(uint8_t* rdram, recomp_context* ctx) {
    const gpr holder = ADD32(track_info(rdram, ctx->r4), TrackInfo::lap_holder), name = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(text_copy_name_12, holder, name);
}

// career_track_best_race(track): its best race time, float32 in seconds.
extern "C" void career_track_best_race(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = wdc::guest::load_float(rdram, track_info(rdram, ctx->r4), TrackInfo::race_seconds);
}

// career_track_set_best_race(track, float32): sets its best race time.
extern "C" void career_track_set_best_race(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(TrackInfo::race_seconds, track_info(rdram, ctx->r4)) = ctx->r5;
}

// career_track_best_race_holder(track): who holds its best race time.
extern "C" void career_track_best_race_holder(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = ADD32(track_info(rdram, ctx->r4), TrackInfo::race_holder);
}

// career_track_set_best_race_holder(track, name): sets who holds its best race time.
extern "C" void career_track_set_best_race_holder(uint8_t* rdram, recomp_context* ctx) {
    const gpr holder = ADD32(track_info(rdram, ctx->r4), TrackInfo::race_holder), name = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(text_copy_name_12, holder, name);
}

// career_track_top_speed(track): its top speed, float32 in m/s.
extern "C" void career_track_top_speed(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = wdc::guest::load_float(rdram, track_info(rdram, ctx->r4), TrackInfo::top_speed);
}

// career_track_set_top_speed(track, s32): sets its top speed, whole m/s.
extern "C" void career_track_set_top_speed(uint8_t* rdram, recomp_context* ctx) {
    wdc::guest::store_float(rdram, track_info(rdram, ctx->r4), TrackInfo::top_speed, float(int32_t(ctx->r5)));
}

// career_track_top_speed_holder(track): who holds its top speed.
extern "C" void career_track_top_speed_holder(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = ADD32(track_info(rdram, ctx->r4), TrackInfo::speed_holder);
}

// career_track_set_top_speed_holder(track, name): sets who holds its top speed.
extern "C" void career_track_set_top_speed_holder(uint8_t* rdram, recomp_context* ctx) {
    const gpr holder = ADD32(track_info(rdram, ctx->r4), TrackInfo::speed_holder), name = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(text_copy_name_12, holder, name);
}

// career_track_set_qualified(track, qualified): sets whether qualifying for its race is done.
extern "C" void career_track_set_qualified(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(TrackRecord::qualified, track_record(ctx->r4)) = ctx->r5;
}

// career_track_is_qualified(track): whether qualifying for its race is done.
extern "C" void career_track_is_qualified(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(TrackRecord::qualified, track_record(ctx->r4));
}

// career_event_prepare(event, id, track records, available): prepares an event of a new career.
extern "C" void career_event_prepare(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t id = ctx->r5;
    wdc_require_guest_index(id, EventRecord::count);
    const gpr info = item(EventInfo::table, id, EventInfo::bytes);
    MEM_B(EventRecord::available, event) = ctx->r7;
    MEM_W(EventRecord::id, event) = id;
    MEM_W(EventRecord::best, event) = 3;
    MEM_W(EventRecord::round, event) = 0;
    MEM_W(EventRecord::prize, event) = MEM_W(EventInfo::prize, info);
    MEM_W(EventRecord::rounds, event) = MEM_W(EventInfo::rounds, info);
    for (int i = 0; i < EventRecord::longest; ++i)
        MEM_W(EventRecord::tracks + i * 4, event) =
            uint32_t(ctx->r6) + uint32_t(MEM_W(EventInfo::tracks + i * 4, info)) * TrackRecord::bytes;
}

// career_event_close(event): closes it, forgets its cup and returns to its first round.
extern "C" void career_event_close(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(EventRecord::best, event) = 3;
    MEM_B(EventRecord::available, event) = 0;
    frame.call(career_event_restart, event);
}

// career_event_restart(event): returns to its first round, with no qualifying done.
extern "C" void career_event_restart(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(EventRecord::round, event) = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(EventRecord::rounds, event)); ++i)
        frame.call(career_track_set_qualified, MEM_W(EventRecord::tracks + i * 4, event), 0);
}

// career_event_name(event): its name.
extern "C" void career_event_name(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(0, item(globals::event_names.address, event_id(rdram, ctx->r4)));
}

// career_event_id(event): its id: 0 to 9 are GT2, 10 to 19 GT1.
extern "C" void career_event_id(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(EventRecord::id, event_record(ctx->r4));
}

// career_event_offer(event): offers it.
extern "C" void career_event_offer(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(EventRecord::available, event_record(ctx->r4)) = 1;
}

// career_event_offer_for_cups(event, s32[3]): offers it to a driver with these gold, silver and
// bronze cups if they are enough. A better cup counts as a lower one.
extern "C" void career_event_offer_for_cups(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = ctx->r4, cups = ctx->r5;
    const gpr needed = item(globals::event_needed_cups.address, event_id(rdram, event), 12);
    wdc_require_guest_range(cups, 12, 4);
    uint32_t spare = 0;
    for (int medal = 0; medal < 3; ++medal) {
        const uint32_t owned = spare + uint32_t(MEM_W(medal * 4, cups));
        const int32_t wanted = MEM_W(medal * 4, needed);
        if (int32_t(owned) < wanted) return;
        spare = owned - uint32_t(wanted);
    }
    MEM_B(EventRecord::available, event) = 1;
}

// career_event_round_track(event, round): the track of a round.
extern "C" void career_event_round_track(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t round = ctx->r5;
    wdc_require_guest_index(round, EventRecord::longest);
    ctx->r2 = MEM_W(EventRecord::tracks + round * 4, event);
}

// career_event_current_track(event): the track of the current round.
extern "C" void career_event_current_track(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t round = MEM_W(EventRecord::round, event);
    wdc_require_guest_index(round, EventRecord::longest);
    ctx->r2 = MEM_W(EventRecord::tracks + round * 4, event);
}

// career_event_next_round(event): moves to the next round, or from the last to the first.
extern "C" void career_event_next_round(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t next = MEM_W(EventRecord::round, event) + 1;
    MEM_W(EventRecord::round, event) = next < int32_t(MEM_W(EventRecord::rounds, event)) ? next : 0;
}

// career_event_round_count(event): its number of rounds.
extern "C" void career_event_round_count(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(EventRecord::rounds, event_record(ctx->r4));
}

// career_event_current_round(event): the current round, from 0.
extern "C" void career_event_current_round(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(EventRecord::round, event_record(ctx->r4));
}

// career_event_is_last_round(event): whether the current round is the last.
extern "C" void career_event_is_last_round(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    ctx->r2 = MEM_W(EventRecord::rounds, event) == MEM_W(EventRecord::round, event) + 1;
}

// career_event_qualifying_time(event): the first rival's qualifying lap in the current round, float32
// seconds.
extern "C" void career_event_qualifying_time(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t id = event_id(rdram, event), round = MEM_W(EventRecord::round, event);
    wdc_require_guest_index(round, EventRecord::longest);
    ctx->f0.fl = float(int32_t(MEM_W(round * 4, item(globals::event_qualifying_seconds.address, id, EventRecord::longest * 4))));
}

// career_event_career_points(event, place): career points for a place in one race. 0 is first.
extern "C" void career_event_career_points(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t place = ctx->r5;
    wdc_require_guest_index(place, 8);
    ctx->r2 = int32_t(uint32_t(MEM_W(0, item(globals::career_race_points.address, place))) * uint32_t(MEM_W(EventRecord::prize, event)));
}

// career_event_pole_points(event): career points for the pole position.
extern "C" void career_event_pole_points(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(12, item(globals::event_bonuses.address, event_id(rdram, ctx->r4), bonus_bytes));
}

// career_event_standings_points(event, place): points a place adds to the event's standings. The event
// does not matter.
extern "C" void career_event_standings_points(uint8_t* rdram, recomp_context* ctx) {
    const int32_t place = ctx->r5;
    wdc_require_guest_index(place, 8);
    ctx->r2 = MEM_W(0, item(globals::event_race_points.address, place));
}

// career_event_cup_points(event, medal): career points for the cup: 0 is gold, 2 bronze.
extern "C" void career_event_cup_points(uint8_t* rdram, recomp_context* ctx) {
    const int32_t medal = ctx->r5;
    wdc_require_guest_index(medal, 3);
    ctx->r2 = MEM_W(medal * 4, item(globals::event_bonuses.address, event_id(rdram, ctx->r4), bonus_bytes));
}

// career_event_keep_better_cup(event, medal): keeps a cup better than the one already won.
extern "C" void career_event_keep_better_cup(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t medal = ctx->r5;
    if (medal < int32_t(MEM_W(EventRecord::best, event))) MEM_W(EventRecord::best, event) = medal;
}

// career_event_best_cup(event): the best cup won: 0 is gold, 3 none. An uncalled copy of the
// cups it needs follows at 80057630.
extern "C" void career_event_best_cup(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(EventRecord::best, event_record(ctx->r4));
}
