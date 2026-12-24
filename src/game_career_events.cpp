#include "game_career_records.h"

extern "C" {
void func_80051DD0(uint8_t*, recomp_context*); // out, name: copy up to 12 characters
void func_80056DE0(uint8_t*, recomp_context*); // driver: rank
void func_80057270(uint8_t*, recomp_context*); // track, qualified: set
void func_8005738C(uint8_t*, recomp_context*); // event: back to its first round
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
    while (reached < ranks && points >= int32_t(MEM_W(0, item(rank_points, reached)))) ++reached;
    return ranks + 1 - reached;
}
}

// USA func_80056CBC(driver, name): starts a career under a name, cut to 12 characters.
extern "C" void func_80056CBC(uint8_t* rdram, recomp_context* ctx) {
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

// USA func_80056D24(driver): its name, the record's first field.
extern "C" void func_80056D24(uint8_t*, recomp_context* ctx) {
    ctx->r2 = int32_t(ctx->r4 + Driver::name);
}

// USA func_80056D30(driver): events finished.
extern "C" void func_80056D30(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Driver::events, driver_record(ctx->r4));
}

// USA func_80056D3C(driver, events): sets the events finished.
extern "C" void func_80056D3C(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Driver::events, driver_record(ctx->r4)) = ctx->r5;
}

// USA func_80056D48(driver): total time raced, in seconds.
extern "C" void func_80056D48(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Driver::seconds, driver_record(ctx->r4));
}

// USA func_80056D54(driver, float32 seconds): adds whole seconds to the time raced.
extern "C" void func_80056D54(uint8_t* rdram, recomp_context* ctx) {
    const gpr driver = driver_record(ctx->r4);
    const float seconds = std::bit_cast<float>(uint32_t(ctx->r5));
    MEM_W(Driver::seconds, driver) = MEM_W(Driver::seconds, driver) + TRUNC_W_S(seconds);
}

// USA func_80056D7C(driver): career points.
extern "C" void func_80056D7C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(Driver::points, driver_record(ctx->r4));
}

// USA func_80056D88(driver, points): sets the career points. More than 100000000
// become 99999999.
extern "C" void func_80056D88(uint8_t* rdram, recomp_context* ctx) {
    set_points(rdram, driver_record(ctx->r4), ctx->r5);
}

// USA func_80056DB0(driver, points): adds career points, with the same limit.
extern "C" void func_80056DB0(uint8_t* rdram, recomp_context* ctx) {
    const gpr driver = driver_record(ctx->r4);
    set_points(rdram, driver, int32_t(uint32_t(MEM_W(Driver::points, driver)) + uint32_t(ctx->r5)));
}

// USA func_80056DE0(driver): rank from the career points, 30 down to 1.
extern "C" void func_80056DE0(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = rank_of(rdram, ctx->r4);
}

// USA func_80056E3C(driver): stores the current rank in the record.
extern "C" void func_80056E3C(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(Driver::rank, driver_record(ctx->r4)) = rank_of(rdram, ctx->r4);
}

// USA func_80056E9C(driver): career points of the next rank, or 0 at rank 1.
extern "C" void func_80056E9C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t rank = frame.call(func_80056DE0, ctx->r4);
    ctx->r2 = rank == 1 ? 0 : MEM_W(0, item(rank_points, ranks + 1 - rank));
}

// USA func_80056EE0(driver, medal): cups won: 0 is gold, 1 silver, 2 bronze.
extern "C" void func_80056EE0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t medal = ctx->r5;
    wdc_require_guest_index(medal, 3);
    ctx->r2 = MEM_W(Driver::cups + medal * 4, driver_record(ctx->r4));
}

// USA func_80056EF4(driver, s32[3]): sets the cups won.
extern "C" void func_80056EF4(uint8_t* rdram, recomp_context* ctx) {
    const gpr driver = driver_record(ctx->r4), cups = ctx->r5;
    wdc_require_guest_range(cups, 12, 4);
    wdc::guest::copy_words(rdram, ADD32(driver, Driver::cups), cups, 12);
}

// USA func_80056F20(track, id): prepares a track of a new career.
extern "C" void func_80056F20(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = track_record(ctx->r4);
    const int32_t id = ctx->r5;
    wdc_require_guest_index(id, TrackInfo::count);
    MEM_W(TrackRecord::layout, track) = id;
    MEM_B(TrackRecord::qualified, track) = 0;
    MEM_B(TrackRecord::available, track) = MEM_BU(TrackInfo::open, item(TrackInfo::table, id, TrackInfo::bytes));
}

// USA func_80056F4C(track): its course's name.
extern "C" void func_80056F4C(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(0, item(courses, MEM_W(TrackInfo::course, track_info(rdram, ctx->r4)), course_bytes));
}

// USA func_80056F88(track): its course.
extern "C" void func_80056F88(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TrackInfo::course, track_info(rdram, ctx->r4));
}

// USA func_80056FAC(track): its id, 0 to 57.
extern "C" void func_80056FAC(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TrackRecord::layout, track_record(ctx->r4));
}

// USA func_80056FB8(track): its layout: 0 to 2 are A to C.
extern "C" void func_80056FB8(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TrackInfo::layout, track_info(rdram, ctx->r4));
}

// USA func_80056FDC(track): whether it runs in reverse.
extern "C" void func_80056FDC(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(TrackInfo::reversed, track_info(rdram, ctx->r4));
}

// USA func_8005700C(track, available): sets whether the menus offer it.
extern "C" void func_8005700C(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(TrackRecord::available, track_record(ctx->r4)) = ctx->r5;
}

// USA func_80057024(track): laps of its races.
extern "C" void func_80057024(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(TrackInfo::laps, track_info(rdram, ctx->r4));
}

// USA func_80057048(track): its best lap, float32 in seconds.
extern "C" void func_80057048(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = wdc::guest::load_float(rdram, track_info(rdram, ctx->r4), TrackInfo::lap_seconds);
}

// USA func_8005706C(track, float32): sets its best lap.
extern "C" void func_8005706C(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(TrackInfo::lap_seconds, track_info(rdram, ctx->r4)) = ctx->r5;
}

// USA func_80057098(track): who holds its best lap.
extern "C" void func_80057098(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = ADD32(track_info(rdram, ctx->r4), TrackInfo::lap_holder);
}

// USA func_800570C0(track, name): sets who holds its best lap.
extern "C" void func_800570C0(uint8_t* rdram, recomp_context* ctx) {
    const gpr holder = ADD32(track_info(rdram, ctx->r4), TrackInfo::lap_holder), name = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80051DD0, holder, name);
}

// USA func_80057100(track): its best race time, float32 in seconds.
extern "C" void func_80057100(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = wdc::guest::load_float(rdram, track_info(rdram, ctx->r4), TrackInfo::race_seconds);
}

// USA func_80057124(track, float32): sets its best race time.
extern "C" void func_80057124(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(TrackInfo::race_seconds, track_info(rdram, ctx->r4)) = ctx->r5;
}

// USA func_80057150(track): who holds its best race time.
extern "C" void func_80057150(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = ADD32(track_info(rdram, ctx->r4), TrackInfo::race_holder);
}

// USA func_80057178(track, name): sets who holds its best race time.
extern "C" void func_80057178(uint8_t* rdram, recomp_context* ctx) {
    const gpr holder = ADD32(track_info(rdram, ctx->r4), TrackInfo::race_holder), name = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80051DD0, holder, name);
}

// USA func_800571B8(track): its top speed, float32 in m/s.
extern "C" void func_800571B8(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = wdc::guest::load_float(rdram, track_info(rdram, ctx->r4), TrackInfo::top_speed);
}

// USA func_800571DC(track, s32): sets its top speed, whole m/s.
extern "C" void func_800571DC(uint8_t* rdram, recomp_context* ctx) {
    wdc::guest::store_float(rdram, track_info(rdram, ctx->r4), TrackInfo::top_speed, float(int32_t(ctx->r5)));
}

// USA func_80057208(track): who holds its top speed.
extern "C" void func_80057208(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = ADD32(track_info(rdram, ctx->r4), TrackInfo::speed_holder);
}

// USA func_80057230(track, name): sets who holds its top speed.
extern "C" void func_80057230(uint8_t* rdram, recomp_context* ctx) {
    const gpr holder = ADD32(track_info(rdram, ctx->r4), TrackInfo::speed_holder), name = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80051DD0, holder, name);
}

// USA func_80057270(track, qualified): sets whether qualifying for its race is done.
extern "C" void func_80057270(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(TrackRecord::qualified, track_record(ctx->r4)) = ctx->r5;
}

// USA func_80057288(track): whether qualifying for its race is done.
extern "C" void func_80057288(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_BU(TrackRecord::qualified, track_record(ctx->r4));
}

// USA func_80057294(event, id, track records, available): prepares an event of a new career.
extern "C" void func_80057294(uint8_t* rdram, recomp_context* ctx) {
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

// USA func_80057364(event): closes it, forgets its cup and returns to its first round.
extern "C" void func_80057364(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(EventRecord::best, event) = 3;
    MEM_B(EventRecord::available, event) = 0;
    frame.call(func_8005738C, event);
}

// USA func_8005738C(event): returns to its first round, with no qualifying done.
extern "C" void func_8005738C(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(EventRecord::round, event) = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(EventRecord::rounds, event)); ++i)
        frame.call(func_80057270, MEM_W(EventRecord::tracks + i * 4, event), 0);
}

// USA func_800573F8(event): its name.
extern "C" void func_800573F8(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(0, item(event_names, event_id(rdram, ctx->r4)));
}

// USA func_80057414(event): its id: 0 to 9 are GT2, 10 to 19 GT1.
extern "C" void func_80057414(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(EventRecord::id, event_record(ctx->r4));
}

// USA func_8005742C(event): offers it.
extern "C" void func_8005742C(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(EventRecord::available, event_record(ctx->r4)) = 1;
}

// USA func_8005743C(event, s32[3]): offers it to a driver with these gold, silver and
// bronze cups if they are enough. A better cup counts as a lower one.
extern "C" void func_8005743C(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = ctx->r4, cups = ctx->r5;
    const gpr needed = item(needed_cups, event_id(rdram, event), 12);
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

// USA func_800574B8(event, round): the track of a round.
extern "C" void func_800574B8(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t round = ctx->r5;
    wdc_require_guest_index(round, EventRecord::longest);
    ctx->r2 = MEM_W(EventRecord::tracks + round * 4, event);
}

// USA func_800574CC(event): the track of the current round.
extern "C" void func_800574CC(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t round = MEM_W(EventRecord::round, event);
    wdc_require_guest_index(round, EventRecord::longest);
    ctx->r2 = MEM_W(EventRecord::tracks + round * 4, event);
}

// USA func_800574E4(event): moves to the next round, or from the last to the first.
extern "C" void func_800574E4(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t next = MEM_W(EventRecord::round, event) + 1;
    MEM_W(EventRecord::round, event) = next < int32_t(MEM_W(EventRecord::rounds, event)) ? next : 0;
}

// USA func_80057508(event): its number of rounds.
extern "C" void func_80057508(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(EventRecord::rounds, event_record(ctx->r4));
}

// USA func_80057514(event): the current round, from 0.
extern "C" void func_80057514(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(EventRecord::round, event_record(ctx->r4));
}

// USA func_80057520(event): whether the current round is the last.
extern "C" void func_80057520(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    ctx->r2 = MEM_W(EventRecord::rounds, event) == MEM_W(EventRecord::round, event) + 1;
}

// USA func_80057544(event): the first rival's qualifying lap in the current round, float32
// seconds.
extern "C" void func_80057544(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t id = event_id(rdram, event), round = MEM_W(EventRecord::round, event);
    wdc_require_guest_index(round, EventRecord::longest);
    ctx->f0.fl = float(int32_t(MEM_W(round * 4, item(qualifying_seconds, id, EventRecord::longest * 4))));
}

// USA func_80057580(event, place): career points for a place in one race. 0 is first.
extern "C" void func_80057580(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t place = ctx->r5;
    wdc_require_guest_index(place, 8);
    ctx->r2 = int32_t(uint32_t(MEM_W(0, item(race_points, place))) * uint32_t(MEM_W(EventRecord::prize, event)));
}

// USA func_800575AC(event): career points for the pole position.
extern "C" void func_800575AC(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(12, item(event_bonuses, event_id(rdram, ctx->r4), bonus_bytes));
}

// USA func_800575C8(event, place): points a place adds to the event's standings. The event
// does not matter.
extern "C" void func_800575C8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t place = ctx->r5;
    wdc_require_guest_index(place, 8);
    ctx->r2 = MEM_W(0, item(event_points, place));
}

// USA func_800575E4(event, medal): career points for the cup: 0 is gold, 2 bronze.
extern "C" void func_800575E4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t medal = ctx->r5;
    wdc_require_guest_index(medal, 3);
    ctx->r2 = MEM_W(medal * 4, item(event_bonuses, event_id(rdram, ctx->r4), bonus_bytes));
}

// USA func_80057608(event, medal): keeps a cup better than the one already won.
extern "C" void func_80057608(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = event_record(ctx->r4);
    const int32_t medal = ctx->r5;
    if (medal < int32_t(MEM_W(EventRecord::best, event))) MEM_W(EventRecord::best, event) = medal;
}

// USA func_80057624(event): the best cup won: 0 is gold, 3 none. An uncalled copy of the
// cups it needs follows at 80057630.
extern "C" void func_80057624(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = MEM_W(EventRecord::best, event_record(ctx->r4));
}
