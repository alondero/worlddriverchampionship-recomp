#include "car_dynamics.h"
#include "game_car.h"
#include "game_track.h"
#include "guest_memory.h"
#include "race_timebase.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"

// Laps, race time and places. The track has a ring of gates across the road,
// one of them the start/finish line. A car remembers the gates ahead of and
// behind it, so turning round and crossing a gate twice does not count.
// Distances are metres and times seconds, both float32. Game thread, once per
// simulation sample unless a comment says otherwise.
extern "C" {
void driver_start(uint8_t*, recomp_context*); // car: starts its driving state
void segments_cross(uint8_t*, recomp_context*); // a, b, from, to: whether two segments cross
void vec2_subtract(uint8_t*, recomp_context*); // out, a, b: 2D difference
void vec2_dot(uint8_t*, recomp_context*); // a, b: 2D dot product, f0
void vec2_midpoint(uint8_t*, recomp_context*); // out, a, b: 2D middle
void vec2_normalize_in_place(uint8_t*, recomp_context*); // 2D vector: normalize
void vec2_length_squared(uint8_t*, recomp_context*); // 2D vector: length squared, f0
void vec2_turn_right(uint8_t*, recomp_context*); // out, 2D vector: turn right
void race_advance_car_clocks(uint8_t*, recomp_context*);
void race_update_distance_and_gap(uint8_t*, recomp_context*);
void race_update_road_order(uint8_t*, recomp_context*);
void race_update_places(uint8_t*, recomp_context*);
void race_update_order_and_places(uint8_t*, recomp_context*);
void race_test_gate_crossing(uint8_t*, recomp_context*);
}

namespace {
using namespace wdc::dynamics;
using wdc::guest::Frame, wdc::guest::high_word, wdc::guest::low_word;

using layout::Car;
using layout::Recorder;
using wdc::track::Gate;

constexpr gpr sample_seconds = address(wdc::timebase::sample_seconds);
// In the track's data.
constexpr int track_length = wdc::track::road + wdc::track::road_length, track_gates = wdc::track::first_gate, track_bytes = track_gates + 4;
// In a road piece, and in each of its segments: the distance it starts at.
constexpr int line_start = wdc::track::piece_start, segments = wdc::track::nodes, segment_bytes = wdc::track::node_bytes, segment_start = 0x10;

// The race's standings, one object at race_standings.
constexpr int by_place = 0x00;         // u32[8], cars by distance driven
constexpr int by_road = 0x20;          // u32[8], cars by position on the road around the first car
constexpr int finished_count = 0x40, lap_limit = 0x44, has_limit = 0x48; // s32
constexpr int start_gate = 0x4C;       // u32
constexpr int start_middle = 0x50, start_direction = 0x58; // [2], across the line in driving direction
constexpr int start_radius = 0x60;     // squared
constexpr int standings_bytes = 0x64, places = 8;

// The fields of a gate that only a race uses.
constexpr int gate_flags = 0x20;       // u32: 1 start/finish line
constexpr int gate_mark = 0x2A;        // s16, -1 at the start of a race

constexpr int lap_times = 30;

gpr track_data(uint8_t* rdram) {
    const gpr data = globals::track(rdram);
    wdc_require_guest_range(data, track_bytes, 4);
    return data;
}
// A gate pointer kept in a car, the track or another gate.
gpr load_gate(uint8_t* rdram, gpr from, int field) {
    const gpr gate = MEM_W(field, from);
    wdc_require_guest_range(gate, Gate::bytes, 4);
    return gate;
}
float length_of_lap(uint8_t* rdram) { return load_float(rdram, track_data(rdram), track_length); }
bool is_line(uint8_t* rdram, gpr gate) { return MEM_W(gate_flags, gate) & 1; }
// Where a car keeps the time of a lap.
int time_of(int32_t which) {
    wdc_require_guest_index(which, lap_times);
    return Car::lap_times + which * 4;
}
int32_t car_number(gpr car) { return int32_t(uint32_t(car) - globals::cars.address) / int32_t(Car::bytes); }

// Moves one car of a sorted table to where its key puts it, no higher than
// `first`. Each car keeps its own index in `index_field`.
void settle(uint8_t* rdram, gpr table, int32_t index, int32_t first, int key, int index_field) {
    const auto slot = [&](int32_t at) {
        wdc_require_guest_index(at, places);
        return ADD32(table, at * 4);
    };
    const auto car_at = [&](int32_t at) -> gpr {
        const gpr car = AT_W(slot(at));
        wdc_require_guest_range(car, Car::bytes, 4);
        return car;
    };
    const auto put = [&](int32_t at, gpr car) {
        AT_W(slot(at)) = car;
        MEM_W(index_field, car) = at;
    };
    const gpr car = car_at(index);
    const auto value = [&](gpr which) { return load_float(rdram, which, key); };
    for (; index > first; --index) {
        const gpr above = car_at(index - 1);
        if (!(value(above) < value(car))) break;
        put(index, above);
    }
    for (; index < int32_t(globals::race_car_count(rdram)) - 1; ++index) {
        const gpr below = car_at(index + 1);
        if (!(value(car) < value(below))) break;
        put(index, below);
    }
    put(index, car);
}
}

// race_advance_car_clocks(car): adds the sample to its lap and race times.
extern "C" void race_advance_car_clocks(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Car::bytes, 4);
    if (globals::cars_held(rdram) != 0) return;
    const Reals car(rdram, ctx->r4);
    const int32_t current_lap = MEM_W(Car::lap, ctx->r4);
    car[time_of(current_lap)] += load_float(rdram, sample_seconds);
    car[Car::race_time] += load_float(rdram, sample_seconds);
}

// race_advance_running_clocks(standings): runs the clocks of the cars still racing.
extern "C" void race_advance_running_clocks(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, standings_bytes, 4);
    const gpr table = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = MEM_W(finished_count, table); i < int32_t(globals::race_car_count(rdram)); ++i) {
        wdc_require_guest_index(i, places);
        frame.call(race_advance_car_clocks, int32_t(MEM_W(i * 4, table)));
    }
}

// race_update_gate_crossings(car): notices a gate crossed since the last sample, in
// either direction. A lap counts when the gate that was due is the line.
extern "C" void race_update_gate_crossings(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Car::bytes, 4);
    const gpr car = ctx->r4, from = ADD32(car, Car::old_position), to = ADD32(car, Car::position);
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(lap_limit, globals::race_standings) == MEM_W(Car::lap, car)) return;
    if (frame.call(race_test_gate_crossing, int32_t(MEM_W(Car::gate_ahead, car)), from, to) != 0) {
        frame.call(print, rom_text::crossed_next_gate);
        const gpr gate = load_gate(rdram, car, Car::gate_ahead);
        MEM_W(Car::gate_behind, car) = gate;
        MEM_W(Car::gate_ahead, car) = MEM_W(Gate::next, gate);
        if (MEM_W(Car::due_gate, car) == int32_t(gate)) {
            frame.call(print, rom_text::crossed_true_next_gate);
            MEM_W(Car::due_gate, car) = MEM_W(Car::gate_ahead, car);
            if (is_line(rdram, load_gate(rdram, car, Car::gate_behind))) {
                frame.call(print, rom_text::crossed_start_finish);
                MEM_W(Car::lap, car) = MEM_W(Car::lap, car) + 1;
            }
            MEM_W(Car::line_lap, car) = MEM_W(Car::lap, car);
        } else if (is_line(rdram, gate)) {
            MEM_W(Car::line_lap, car) = MEM_W(Car::lap, car);
        }
    } else if (frame.call(race_test_gate_crossing, int32_t(MEM_W(Car::gate_behind, car)), from, to) != 0) {
        const gpr gate = load_gate(rdram, car, Car::gate_behind);
        if (is_line(rdram, gate)) MEM_W(Car::line_lap, car) = MEM_W(Car::lap, car) - 1;
        else if (MEM_W(Car::due_gate, car) == int32_t(gate)) MEM_W(Car::line_lap, car) = MEM_W(Car::lap, car);
        frame.call(print, rom_text::crossed_prev_gate);
        const gpr crossed = load_gate(rdram, car, Car::gate_behind);
        MEM_W(Car::gate_ahead, car) = crossed;
        MEM_W(Car::gate_behind, car) = MEM_W(Gate::previous, crossed);
    }
}

// race_reset_lap_state(car): back to before the start line. Once per race.
extern "C" void race_reset_lap_state(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Car::bytes, 4);
    const gpr car = ctx->r4, gate = load_gate(rdram, track_data(rdram), track_gates);
    MEM_W(Car::gate_ahead, car) = gate;
    MEM_W(Car::gate_behind, car) = MEM_W(Gate::previous, gate);
    MEM_W(Car::lap, car) = 0;
    MEM_W(Car::timed_laps, car) = 0;
    MEM_W(Car::line_lap, car) = -1;
    store_float(rdram, car, Car::lap_times, 0.0f);
    store_float(rdram, car, Car::race_time, 0.0f);
    store_float(rdram, car, Car::best_lap, 0.0f);
    MEM_W(Car::due_gate, car) = MEM_W(Gate::next, gate);
}

// race_update_distance_and_gap(car): how far it has driven. Near the start line that is
// measured from the line itself, elsewhere along the driving line.
extern "C" void race_update_distance_and_gap(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Car::bytes, 4);
    const gpr record = ctx->r4;
    const Reals car(rdram, record);
    const Frame frame(rdram, ctx, 0x38);
    if (MEM_W(Car::road_piece, record) == 0) return;
    const gpr from_line = frame.local(0x30);
    frame.call(vec2_subtract, from_line, car.at(Car::position), ADD32(globals::race_standings, start_middle));
    const float before = car[Car::distance];
    float driven;
    if (frame.call_float(vec2_length_squared, from_line) < load_float(rdram, globals::race_standings, start_radius)) {
        driven = frame.call_float(vec2_dot, from_line, ADD32(globals::race_standings, start_direction));
        if (MEM_W(Car::gate_ahead, record) == MEM_W(Car::due_gate, record) && driven < 0.0f) driven += length_of_lap(rdram);
        driven += float(int32_t(MEM_W(Car::lap, record))) * length_of_lap(rdram);
    } else {
        const gpr driving_line = MEM_W(Car::road_piece, record);
        const int32_t number = MEM_W(Car::road_segment, record);
        wdc_require_guest_range(driving_line, segments, 4);
        wdc_require_guest_index(number, INT32_MAX);
        wdc_require_guest_array(ADD32(driving_line, segments), int64_t(number) + 1, segment_bytes, 4);
        const gpr segment = ADD32(driving_line, segments + number * segment_bytes);
        driven = car[Car::along_segment] + load_float(rdram, segment, segment_start) + load_float(rdram, driving_line, line_start) +
            float(int32_t(MEM_W(Car::line_lap, record))) * length_of_lap(rdram);
    }
    const float length = length_of_lap(rdram), half = length * 0.5f;
    car[Car::moved_on_road] = driven - before;
    while (half < car[Car::moved_on_road]) car[Car::moved_on_road] -= length;
    while (car[Car::moved_on_road] < -half) car[Car::moved_on_road] += length;
    car[Car::distance] = driven;
    car[Car::gap] = driven - load_float(rdram, wdc::car::object(0), Car::distance);
    while (car[Car::gap] < -half) car[Car::gap] += length;
    while (half < car[Car::gap]) car[Car::gap] -= length;
}

// race_update_road_order(standings, index): keeps the order on the road sorted.
extern "C" void race_update_road_order(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, standings_bytes, 4);
    settle(rdram, ADD32(ctx->r4, by_road), ctx->r5, 0, Car::gap, Car::road_order);
}

// race_update_places(standings, index): keeps the places sorted. Cars that have
// finished keep theirs.
extern "C" void race_update_places(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, standings_bytes, 4);
    const int32_t index = ctx->r5, finished = MEM_W(finished_count, ctx->r4);
    if (index >= finished) settle(rdram, ctx->r4, index, finished, Car::distance, Car::place);
}

// race_update_order_and_places(car): updates both orders for it.
extern "C" void race_update_order_and_places(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Car::bytes, 4);
    const gpr car = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(race_update_road_order, globals::race_standings, int32_t(MEM_W(Car::road_order, car)));
    frame.call(race_update_places, globals::race_standings, int32_t(MEM_W(Car::place, car)));
}

// race_complete_lap(car): settles the time of a lap it has just completed. The
// last lap ends its race and hands it to the computer driver. Without a lap
// limit the oldest lap time makes room for the next.
extern "C" void race_complete_lap(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Car::bytes, 4);
    const gpr record = ctx->r4;
    const Reals car(rdram, record);
    const Frame frame(rdram, ctx, 0x40);
    if (MEM_W(Car::timed_laps, record) == MEM_W(Car::lap, record)) return;
    const auto last_time = [&] { return float(car[time_of(MEM_W(Car::timed_laps, record))]); };
    if (car[Car::best_lap] == 0.0f || last_time() < car[Car::best_lap]) {
        frame.call(print, rom_text::best_lap);
        car[Car::best_lap] = last_time();
    }
    const int32_t completed = MEM_W(Car::lap, record);
    const double time = last_time();
    const auto report = [&](gpr text, int32_t number) {
        const double total = car[Car::race_time];
        // The doubles start on an even word, so the fourth argument is unused.
        // The first text has no field for the third and prints wrong times.
        frame.call(print, text, car_number(record), number, completed, high_word(time), low_word(time),
            high_word(total), low_word(total));
    };
    const int32_t limit = MEM_W(lap_limit, globals::race_standings);
    if (MEM_W(has_limit, globals::race_standings) == 0) {
        report(rom_text::car_number_laptime_real_racetime_real, completed);
        if (int32_t(MEM_W(Car::lap, record)) >= int32_t(MEM_W(lap_limit, globals::race_standings))) {
            const int32_t kept = MEM_W(lap_limit, globals::race_standings) - 1;
            MEM_W(Car::lap, record) = kept;
            MEM_W(Car::line_lap, record) = kept;
            for (int32_t i = 0; i < kept; ++i) car[time_of(i)] = car[time_of(i + 1)];
        }
    } else if (limit == completed) {
        report(rom_text::car_number_finish_in_position_number_laptime_real, MEM_W(Car::place, record) + 1);
        MEM_W(finished_count, globals::race_standings) = MEM_W(finished_count, globals::race_standings) + 1;
        if (MEM_W(Car::computer_drives, record) == 0) {
            MEM_W(Recorder::active, globals::race_recorder) = MEM_W(Recorder::active, globals::race_recorder) & ~(1 << car_number(record));
            MEM_W(Car::computer_drives, record) = 1;
            MEM_B(Car::gearbox_flags, record) = MEM_BU(Car::gearbox_flags, record) & 0xFE;
            frame.call(driver_start, record);
        }
    } else {
        report(rom_text::car_number_lap_number_laptime_real_racetime_real, completed + 1);
    }
    const int32_t now = MEM_W(Car::lap, record);
    MEM_W(Car::timed_laps, record) = now;
    car[time_of(now)] = 0.0f;
}

// race_setup_standings(standings, laps): prepares a race once its track and cars
// are loaded. No laps means an endless race that keeps three lap times.
extern "C" void race_setup_standings(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, standings_bytes, 4);
    const gpr table = ctx->r4;
    const int32_t laps = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    const gpr first = load_gate(rdram, track_data(rdram), track_gates);
    gpr gate = first;
    do {
        if (is_line(rdram, gate)) MEM_W(start_gate, table) = gate;
        MEM_H(gate_mark, gate) = -1;
        gate = load_gate(rdram, gate, Gate::next);
    } while (gate != first);

    const gpr start = load_gate(rdram, table, start_gate), direction = ADD32(table, start_direction);
    frame.call(vec2_midpoint, ADD32(table, start_middle), ADD32(start, Gate::end), ADD32(start, Gate::other_end));
    const gpr line_gate = load_gate(rdram, table, start_gate);
    frame.call(vec2_subtract, direction, ADD32(line_gate, Gate::other_end), ADD32(line_gate, Gate::end));
    store_float(rdram, table, start_radius, frame.call_float(vec2_length_squared, direction));
    frame.call(vec2_turn_right, direction, direction);
    frame.call(vec2_normalize_in_place, direction);
    MEM_W(finished_count, table) = 0;
    MEM_W(lap_limit, table) = laps != 0 ? laps : 3;
    MEM_W(has_limit, table) = laps != 0;

    // Adds the cars one at a time, each sorted among those before it.
    const int32_t cars = globals::race_car_count(rdram);
    globals::race_car_count(rdram) = 0;
    if (cars <= 0) return;
    gpr car = wdc::car::object(0);
    do {
        frame.call(race_update_distance_and_gap, car);
        store_float(rdram, car, Car::moved_on_road, 0.0f);
        const int32_t index = globals::race_car_count(rdram);
        wdc_require_guest_index(index, places);
        MEM_W(Car::place, car) = index;
        MEM_W(by_place + index * 4, table) = car;
        MEM_W(Car::road_order, car) = index;
        MEM_W(by_road + index * 4, table) = car;
        globals::race_car_count(rdram) = index + 1;
        frame.call(race_update_order_and_places, car);
        car = ADD32(car, Car::bytes);
    } while (int32_t(globals::race_car_count(rdram)) < cars);
}

// race_test_gate_crossing(gate, from, to): whether a move crosses it, seen from above.
extern "C" void race_test_gate_crossing(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Gate::bytes, 4);
    wdc_require_guest_range(ctx->r5, 8, 4);
    wdc_require_guest_range(ctx->r6, 8, 4);
    const gpr gate = ctx->r4, from = ctx->r5, to = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(segments_cross, ADD32(gate, Gate::end), ADD32(gate, Gate::other_end), from, to);
}

// race_car_has_finished(car): whether it has finished.
extern "C" void race_car_has_finished(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Car::bytes, 4);
    ctx->r2 = int32_t(MEM_W(Car::place, ctx->r4)) < int32_t(MEM_W(finished_count, globals::race_standings));
}
