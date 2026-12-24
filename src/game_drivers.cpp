#include "game_drivers.h"

extern "C" {
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes: read
void func_8000440C(uint8_t*, recomp_context*); // car, stretch: nearest line point
void func_800045F4(uint8_t*, recomp_context*); // path, car, stretch, index: start a path
void func_80004894(uint8_t*, recomp_context*); // path: works out its curve from its control points
void func_800049A8(uint8_t*, recomp_context*); // path: next line point; whether a new stretch starts
void func_80004B68(uint8_t*, recomp_context*); // car, pedal, steering: to wheel torques
void func_800053B8(uint8_t*, recomp_context*); // car: what to do about the car ahead
void func_80005CA8(uint8_t*, recomp_context*); // car: whether it can go back to the line
void func_80005EDC(uint8_t*, recomp_context*); // car: drives it
void func_80007448(uint8_t*, recomp_context*); // car, stretch, index: metres right of the line, f0
void func_80016780(uint8_t*, recomp_context*); // physics, pad or 0: shift gears
void func_80017530(uint8_t*, recomp_context*); // wheel speed, physics, gear, throttle: wheel torque, f0
void func_8001A320(uint8_t*, recomp_context*); // out, source: copies x and y
void func_8001A3E8(uint8_t*, recomp_context*); // out, a, b: 2D difference
void func_8001A480(uint8_t*, recomp_context*); // a, b: 2D dot product, f0
void func_8001A520(uint8_t*, recomp_context*); // 2D vector: normalize
void func_8001A524(uint8_t*, recomp_context*); // out, 2D vector: normalized
void func_8001A5CC(uint8_t*, recomp_context*); // 2D vector: length squared, f0
void func_800301F0(uint8_t*, recomp_context*); // car, on: brake lights
void func_800302B4(uint8_t*, recomp_context*); // car, on: reversing lights
}

// The computer drivers. Each follows a racing line (src/game_driver_path.cpp),
// moves off it to pass others (src/game_driver_traffic.cpp), and has a pace
// and a throttle that a table in the ROM sets for every race of the
// championship and every car. Game thread, once per simulation sample.
namespace {
using namespace wdc::driver;
using wdc::guest::Frame;
namespace physics = wdc::dynamics;

constexpr gpr driver_samples = address(0x8007DD10); // u16, wraps
constexpr gpr samples_last = address(0x8007DD14);   // u16, for how long the first player has been last
constexpr uint32_t model_pace = 0x8007DD18;         // float32[35], a model's speed on a racing line
constexpr gpr track = address(0x800821B0);          // track data pointer first
constexpr gpr track_number = address(0x800923D0);   // s32
constexpr gpr race_mode = address(0x800923E4);      // s32
constexpr gpr event = address(0x800923F4), event_race = address(0x800923F8); // s32, 0..19 and 0..5
constexpr gpr held = address(0x80092CC8);           // s32: cars wait for the start
constexpr gpr race_over = address(0x8007DF88);      // s32: the results are filed

constexpr int race = 2, arcade = 3, two_player = 4, target_speed = 7, demo = 0x12, last_demo = 0x13;
constexpr int black_forest = 9;

// One driver's plan for a race: float32 factors, and s32 samples since the
// start until which they apply. A catch-up throttle of 0 or less turns
// catching up off.
constexpr gpr plans = address(0x800AB2C0); // [8]
constexpr int pace_first = 0x00, pace_first_end = 0x04, pace_after = 0x08;
constexpr int throttle_first = 0x0C, throttle_first_end = 0x10, throttle_middle = 0x14, throttle_middle_samples = 0x18,
    throttle_last = 0x1C, throttle_catch_up = 0x20;
constexpr int plan_bytes = 0x24, race_plans_bytes = cars * plan_bytes;
constexpr int races_per_event = 6;
constexpr uint32_t plans_rom = 0xAA2B0, plans_rom_end = 0xB29B0;

constexpr float lane_step = 0.1f;            // metres per sample
constexpr float widest_offset = 4.5f;
constexpr float slowest_target = 14.3053f;   // 32 mph
constexpr int catch_up_after = 900, stuck_check_mask = 0x7F, longest_try = 120, steer_in_samples = 110;

// The modes whose computer drivers follow the plans.
bool planned(int32_t mode) {
    return mode == race || mode == arcade || mode == two_player || mode == demo || mode == last_demo;
}

float line_speed_of(uint8_t* rdram, gpr car) {
    const int32_t model = model_of(rdram, car);
    wdc_require_guest_index(model, model_count);
    return load_float(rdram, address(model_pace + model * 4)) * load_float(rdram, car, path + path_speed);
}

class Driver {
public:
    Driver(uint8_t* rdram, const Frame& frame, gpr car)
        : rdram(rdram), frame(frame), car(car), direction(frame.local(0x48)), to_aim(frame.local(0x38)),
          target(frame.local(0x8C)), heading(frame.local(0x80)), traffic(frame.local(0x5B)) {}

    void run() {
        target_speed_now = real(line_speed);
        find_rival();
        frame.call(func_8001A524, ADD32(car, travel), ADD32(car, car_velocity));
        notice_being_stuck();
        find_direction();
        choose_offset();
        steer_to_aim();
        notice_facing_back();
        steer_in();
        store(steering, steer);
        const bool over = MEM_W(0, race_over) != 0;
        if (!over) follow_plan();
        if (target_speed_now < slowest_target) target_speed_now = slowest_target;
        catch_up(over);
        spare_fastest_models();
        choose_pedal();
        if (MEM_W(0, race_mode) == target_speed) step_back_when_passed();
        advance_aim();
        if (get(state) == BackUp) back_up();
        else if (get(state) == PullAway) pull_away();
        frame.call(func_80004B68, car, get(pedal), steer);
        if (get(samples_driven) < INT32_MAX - 1) MEM_W(samples_driven, car) = get(samples_driven) + 1;
    }

private:
    uint8_t* rdram;
    const Frame& frame;
    gpr car;
    gpr direction, to_aim, target, heading;       // float32 vectors on the guest stack
    gpr traffic;                                  // u8, what func_800053B8 said; see choose_offset
    gpr rival = 0;                                // the player in the better place
    float lead = 0.0f;                            // over the rival, metres
    float target_speed_now = 0.0f, steer = 0.0f;
    float to_go = 0.0f;                           // to the aim point along the curve
    float facing = 0.0f;                          // cosine of the angle to the aim point

    int32_t get(int field) const { return MEM_W(field, car); }
    float real(int field) const { return load_float(rdram, car, field); }
    void store(int field, float value) const { store_float(rdram, car, field, value); }
    void lights(int braking, int reversing) const {
        frame.call(func_800301F0, car, braking);
        frame.call(func_800302B4, car, reversing);
    }
    gpr aim_point() const { return ADD32(car, path + curve + get(aim) * 8); }
    gpr plan() const {
        const int32_t number = get(car_number);
        wdc_require_guest_index(number, cars);
        return ADD32(plans, number * plan_bytes);
    }
    // A driver takes turns with the others at what it does not do every sample.
    int turn() const { return MEM_HU(0, driver_samples) + get(car_number); }
    void enter(State next) const {
        MEM_H(state_samples, car) = 0;
        MEM_W(state, car) = next;
    }
    bool sliding() const { return !(absolute(real(travel + 4)) < 0.42f); } // sideways, by 25 degrees

    void find_rival() {
        const gpr first = wdc::car::object(0), second = wdc::car::object(1);
        const bool second_leads = MEM_W(0, humans) == 2 && int32_t(MEM_W(place, first)) >= int32_t(MEM_W(place, second));
        rival = second_leads ? second : first;
        lead = real(distance) - load_float(rdram, rival, distance);
    }

    // A car that moved less than 2 m in 128 samples changes direction.
    void notice_being_stuck() {
        if ((turn() & stuck_check_mask) != stuck_check_mask) return;
        const gpr covered = frame.local(0x50);
        frame.call(func_8001A3E8, covered, ADD32(car, body_position), ADD32(car, last_position));
        if (frame.call_float(func_8001A5CC, covered) < 4.0f) enter(get(state) == BackUp ? PullAway : BackUp);
        frame.call(func_8001A320, ADD32(car, last_position), ADD32(car, body_position));
    }

    void find_direction() {
        frame.call(func_8001A3E8, direction, aim_point(), ADD32(aim_point(), -8));
        frame.call(func_8001A520, direction);
    }

    // Moves the car's place across the road. While it recovers, `traffic` keeps
    // what the stack held, and choose_pedal still looks at it.
    void choose_offset() {
        if (get(state) != FollowLine && get(state) != Overtake) {
            store(offset, 0.0f);
            MEM_W(swerve, car) = 0;
            return;
        }
        constexpr int pass_it = 4;
        MEM_B(0, traffic) = frame.call(func_800053B8, car);
        if (MEM_BU(0, traffic) == pass_it) {
            MEM_W(state, car) = Overtake;
            if (get(swerve) == -1 && real(offset) > -widest_offset) store(offset, real(offset) - lane_step);
            else if (get(swerve) == 1 && real(offset) < widest_offset) store(offset, real(offset) + lane_step);
            return;
        }
        if (!(0.001f < absolute(real(offset))) || (turn() & 1) != 1 || frame.call(func_80005CA8, car) == 0) return;
        const float before = real(offset);
        if (before == 0.0f) return;
        const float after = before < 0.0f ? before + lane_step : before - lane_step;
        const bool reached = before < 0.0f ? after >= 0.0f : after <= 0.0f;
        store(offset, reached ? 0.0f : after);
        if (reached) {
            MEM_W(swerve, car) = 0;
            MEM_W(state, car) = FollowLine;
        }
    }

    void steer_to_aim() {
        const float right[] = {load_float(rdram, direction, 4), -load_float(rdram, direction)};
        for (int axis = 0; axis < 2; ++axis)
            store_float(rdram, to_aim, axis * 4, load_float(rdram, aim_point(), axis * 4) + right[axis] * real(offset) -
                real(body_position + axis * 4));
        to_go = frame.call_float(func_8001A480, to_aim, direction);
        frame.call(func_8001A524, target, to_aim);
        store_float(rdram, target, 8, 0.0f);
        frame.call(func_8001A524, heading, ADD32(car, body_forward));
        store_float(rdram, heading, 8, 0.0f);
        const gpr turning = frame.local(0x74); // up: the sine of the angle to the left
        frame.call(physics::cross, turning, heading, target);
        facing = frame.call_float(func_8001A480, target, heading);

        const int32_t model = model_of(rdram, car);
        const bool gt1 = model >= first_gt1;
        const float strength = real(speed) * (gt1 ? 0.045f : 0.05f), strongest = gt1 ? 1.72f : 1.75f;
        steer = (strength < strongest ? strength : strongest) * load_float(rdram, turning, 8);
        if (fastest(model) && 0.0005f < absolute(steer)) steer = steer * 0.65f;
        // Less when the car turns that way fast already.
        const float yaw_rate = real(physics::in_car_record + physics::angular_velocity + 8);
        if ((steer < -0.01f && yaw_rate < -0.35f) || (0.01f < steer && 0.35f < yaw_rate)) steer = steer * 0.85f;
        if (steer > 0.5f) steer = 0.5f;
        else if (steer < -0.5f) steer = -0.5f;
    }

    void notice_facing_back() {
        if (get(state) != FollowLine && get(state) != Overtake) return;
        lights(0, 0);
        if (!(facing < -0.1736f)) return; // 100 degrees
        store(stuck_steering, steer);
        enter(BackUp);
        frame.call(func_800301F0, car, 1);
    }

    // Cars leave the grid straight.
    void steer_in() {
        if (get(samples_driven) < steer_in_samples && 0.02f < absolute(steer))
            steer = steer * (float(get(samples_driven)) / float(steer_in_samples));
    }

    void follow_plan() {
        if (!planned(MEM_W(0, race_mode))) {
            store(pace, 1.0f);
            store(throttle, 1.0f);
            return;
        }
        const gpr own = plan();
        const auto word = [&](int field) { return int32_t(MEM_W(field, own)); };
        const int32_t samples = get(samples_driven);
        store(pace, load_float(rdram, own, word(pace_first_end) >= samples ? pace_first : pace_after));
        // Cars far ahead wait for a player who has been last for a while.
        const bool easing = MEM_HU(0, samples_last) > 150 && lead > 200.0f;
        if (easing) store(pace, real(pace) * 0.9f);
        MEM_B(easing_off, car) = easing;
        target_speed_now = target_speed_now * real(pace);
        const int32_t middle_end = int32_t(uint32_t(word(throttle_middle_samples)) + uint32_t(word(throttle_first_end)));
        store(throttle, load_float(rdram, own, word(throttle_first_end) >= samples ? throttle_first :
            middle_end >= samples ? throttle_middle : throttle_last));
        if (easing) store(throttle, real(throttle) * 0.9f);
    }

    // Behind a player by more than 60 m a driver forgets its pace and may use
    // more throttle.
    void catch_up(bool over) {
        if (over) {
            store(pace, 1.0f);
            store(throttle, 1.0f);
            MEM_B(catching_up, car) = 0;
            return;
        }
        if (get(state) == BackUp || get(state) == PullAway) return;
        const bool behind = get(samples_driven) > catch_up_after && load_float(rdram, plan(), throttle_catch_up) > 0.0f &&
            MEM_W(computer_drives, rival) == 0 && int32_t(MEM_W(place, rival)) < get(place) && lead < -60.0f;
        if (behind) {
            store(pace, 1.0f);
            target_speed_now = real(line_speed);
            const float extra = load_float(rdram, plan(), throttle_catch_up);
            if (planned(MEM_W(0, race_mode)) && !(extra < real(throttle))) store(throttle, extra);
        }
        MEM_B(catching_up, car) = behind;
    }

    // The two fastest models take slow stretches at the line's own speed, or
    // 1.2 times that in the Black Forest, whatever their pace.
    void spare_fastest_models() {
        if (!fastest(model_of(rdram, car))) return;
        const float own_speed = real(path + path_speed);
        if (MEM_W(0, track_number) == black_forest) {
            if (own_speed < mph(60)) target_speed_now = own_speed * 1.2f;
        } else if (own_speed < mph(40)) {
            target_speed_now = own_speed;
        }
    }

    void choose_pedal() const {
        constexpr int lift_off = 0, brake_now = 2;
        const float now = real(speed);
        if (target_speed_now + 2.0f < now || MEM_BU(0, traffic) == brake_now) {
            MEM_W(pedal, car) = Brake;
            lights(1, 0);
            return;
        }
        const bool coast = target_speed_now + 0.2f < now || 0.42f < absolute(real(travel + 4)) || MEM_BU(0, traffic) == lift_off;
        MEM_W(pedal, car) = coast ? Coast : Accelerate;
        lights(0, 0);
    }

    // In the target speed event the driver follows a car a person drives. When
    // that goes backwards, 40 m from the aim, the aim goes back too.
    void step_back_when_passed() const {
        if (!(absolute(to_go) > 40.0f && real(moved) < 0.0f)) return;
        frame.call(physics::print, address(0x8009A170)); // "decrementing!"
        MEM_W(aim, car) = get(aim) - 1;
        if (get(aim) != 0) return;
        if (get(path + stretch) != 0 && previous_line_point()) store(line_speed, line_speed_of(rdram, car));
        MEM_W(aim, car) = curve_points - 1;
    }
    // The opposite of func_800049A8: whether another stretch's speed applies.
    bool previous_line_point() const {
        const gpr own = ADD32(car, path);
        const auto before = [&](gpr& line, int32_t& index) {
            if (--index >= 0) return false;
            line = stretch_at(rdram, line, previous_stretch);
            index = MEM_W(point_count, line) - 1;
            return true;
        };
        gpr line = stretch_at(rdram, own, stretch);
        int32_t index = MEM_W(stretch_point, own);
        const bool entered = before(line, index);
        MEM_W(stretch, own) = line;
        MEM_W(stretch_point, own) = index;
        if (entered) store_float(rdram, own, path_speed, mph(load_float(rdram, line, stretch_mph)));
        for (int control = 3; control > 0; --control) {
            const gpr at = ADD32(own, controls + control * 8);
            frame.call(func_8001A320, at, ADD32(at, -8));
        }
        for (int i = 0; i < 3; ++i) before(line, index);
        frame.call(func_8001A320, ADD32(own, controls), point(line, index));
        frame.call(func_80004894, own);
        return entered;
    }

    // Aims further ahead at speed.
    void advance_aim() const {
        if (!(absolute(to_go) < 4.5f + real(speed) * 0.525f) &&
            !(frame.call_float(func_8001A480, direction, target) < 0.0f)) return;
        MEM_W(aim, car) = get(aim) + 1;
        if (get(aim) < curve_points) return;
        if ((frame.call(func_800049A8, ADD32(car, path)) & 0xFF) != 0) store(line_speed, line_speed_of(rdram, car));
        MEM_W(aim, car) = 1;
    }

    void count_try() const { MEM_H(state_samples, car) = MEM_HU(state_samples, car) + 1; }

    void back_up() {
        lights(0, 1);
        MEM_W(pedal, car) = sliding() ? Coast : Reverse;
        steer = steer < 0.0f ? 0.5f : -0.5f;
        if (facing > 0.25f || MEM_HU(state_samples, car) > longest_try) {
            enter(PullAway);
            frame.call(func_800302B4, car, 0);
            frame.call(func_800301F0, car, 1);
        }
        count_try();
    }
    void pull_away() {
        lights(0, 0);
        MEM_W(pedal, car) = sliding() ? Coast : Accelerate;
        steer = steer < 0.0f ? -0.2f : 0.2f;
        if (facing > 0.5f) MEM_W(state, car) = FollowLine;
        else if (MEM_HU(state_samples, car) > longest_try) enter(BackUp);
        count_try();
    }
};

// How much of the engine's torque a driver uses: less for the GT1 models in
// reverse, and for every model at low speed once it is 50 m into the race.
float torque_share(uint8_t* rdram, gpr car, int32_t with) {
    const int32_t model = model_of(rdram, car);
    if (with == Reverse) return model < first_gt1 ? 1.0f : fastest(model) ? 0.35f : 0.5f;
    if (!(load_float(rdram, car, distance) > 50.0f)) return 1.0f;
    const float now = load_float(rdram, car, speed);
    float share = 1.0f;
    if (fastest(model)) share = now < mph(40) ? 0.5f : now < mph(50) ? 0.7f : 1.0f;
    else if (now < mph(30)) share = 0.5f;
    // None at all in every 32nd sample.
    return share != 1.0f && (MEM_HU(0, driver_samples) & 0x1F) == 0 ? 0.0f : share;
}
}

// USA func_800040E0(): drives every car a computer drives, and counts how long
// the first player has been last in a race of eight, from 30 seconds on.
extern "C" void func_800040E0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i) frame.call(func_80005EDC, wdc::car::object(i));
    MEM_H(0, driver_samples) = MEM_HU(0, driver_samples) + 1;
    const int32_t mode = MEM_W(0, race_mode);
    if (mode != race && mode != arcade && mode != demo && mode != last_demo) return;
    const uint16_t last_for = MEM_HU(0, samples_last);
    if (MEM_W(place, wdc::car::object(0)) != cars - 1) MEM_H(0, samples_last) = 0;
    else if (int32_t(MEM_W(samples_driven, wdc::car::object(cars - 1))) > catch_up_after && last_for < UINT16_MAX)
        MEM_H(0, samples_last) = last_for + 1;
}

// USA func_80004AAC(f12 from, f14 to, a2 float32 step): `from` moved towards
// `to` by at most a step, in f0. Nothing calls it.
extern "C" void func_80004AAC(uint8_t*, recomp_context* ctx) {
    const float from = ctx->f12.fl, to = ctx->f14.fl, step = std::bit_cast<float>(uint32_t(ctx->r6));
    const float change = to - from;
    ctx->f0.fl = absolute(change) < step ? to : (change < 0.0f ? -1.0f : 1.0f) * step + from;
}

// USA func_80004B68(car, pedal, float32 steering): shifts gears and gives the
// physics its steering, drive and brake torques, N m. Only the rear wheels
// drive. The ROM also has a smaller share for a car that pulls away, in a
// branch no pedal can reach.
extern "C" void func_80004B68(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, body = ADD32(car, physics::in_car_record);
    const int32_t with = ctx->r5;
    const float steer = std::bit_cast<float>(uint32_t(ctx->r6));
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const auto store = [&](int field, int wheel, float value) { store_float(rdram, body, field + wheel * 4, value); };
    const auto store_axle = [&](int field, int first_wheel, float value) {
        store(field, first_wheel, value);
        store(field, first_wheel + 1, value);
    };
    frame.call(func_80016780, body, 0);
    store(physics::wall_impact, 0, 0.0f);
    store(physics::steer_angle, 0, steer);
    store_axle(physics::drive_torque, 0, 0.0f);
    float rear = 0.0f;
    if (with == Accelerate || with == Reverse) {
        const auto wheel_speed = [&](int wheel) { return load_float(rdram, body, physics::wheel_speed + wheel * 4); };
        const float torque = frame.call_float(func_80017530, (wheel_speed(3) + wheel_speed(2)) * 0.5f, body,
            int32_t(MEM_W(physics::gear, body)), load_float(rdram, car, throttle));
        const float share = torque_share(rdram, car, with);
        const float shared = share == 0.0f ? 0.0f : (with == Reverse ? -torque : torque) * share; // no share of any torque is 0
        rear = shared * 0.5f + 100.0f;
    }
    store_axle(physics::drive_torque, 2, rear);
    store_axle(physics::brake_torque, 0, with == Brake ? 1000.0f : 20.0f);
    store_axle(physics::brake_torque, 2, with == Brake ? 3000.0f : 100.0f);
}

// USA func_80004FF8(): prepares the drivers for a race: numbers the cars and
// reads their plans for this race of the championship. With two players the
// third and fourth car both get the second one's plan, because the copy that
// means to move two plans up reads what it has just written.
extern "C" void func_80004FF8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    MEM_H(0, driver_samples) = 0;
    MEM_H(0, samples_last) = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(0, car_count)); ++i) MEM_W(car_number, wdc::car::object(i)) = i;
    const uint32_t number = uint32_t(MEM_W(0, event)) * races_per_event + uint32_t(MEM_W(0, event_race));
    frame.call(func_80002060, plans, plans_rom + number * race_plans_bytes, plans_rom_end, race_plans_bytes);
    if (MEM_W(0, race_mode) == two_player)
        frame.call(physics::copy_bytes, ADD32(plans, 2 * plan_bytes), ADD32(plans, plan_bytes), 2 * plan_bytes);
}

// USA func_80005114(car): puts a computer driver on the car, at the start of a
// race or once its player has finished. The car's number chooses one of three
// racing lines. The driver begins at the line's first stretch, or before it
// when that is over 40 m away, and moves onto the line from where it is.
extern "C" void func_80005114(uint8_t* rdram, recomp_context* ctx) {
    constexpr int8_t line_of[cars] = {2, 1, 0, 2, 2, 1, 0, 2};
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const int32_t number = MEM_W(car_number, car);
    wdc_require_guest_index(number, cars);
    const Frame frame(rdram, ctx, 0x30);
    const auto store = [&](int field, float value) { store_float(rdram, car, field, value); };
    MEM_W(pedal, car) = Accelerate;
    MEM_W(state, car) = FollowLine;
    MEM_W(samples_driven, car) = 0;
    MEM_H(state_samples, car) = 0;
    MEM_B(catching_up, car) = 0;
    MEM_B(easing_off, car) = 0;
    MEM_W(line_number, car) = line_of[number];

    const gpr data = MEM_W(0, track), to_line = frame.local(0x1C);
    wdc_require_guest_range(data, first_stretch + lines * line_bytes, 4);
    gpr line = stretch_at(rdram, ADD32(data, line_of[number] * line_bytes), first_stretch);
    int32_t index = 0;
    frame.call(func_8001A3E8, to_line, point(line, index), ADD32(car, body_position));
    if (frame.call_float(func_8001A5CC, to_line) > 40.0f * 40.0f) {
        line = stretch_at(rdram, line, previous_stretch);
        index = MEM_W(point_count, line) - 1;
    }
    frame.call(func_800045F4, ADD32(car, path), car, line, index);
    index = frame.call(func_8000440C, car, line);
    const float right = frame.call_float(func_80007448, car, line, index);
    store(offset, right);
    MEM_W(swerve, car) = right < 0.0f ? 1 : right > 0.0f ? -1 : 0;
    store(travel, 0.0f);
    store(travel + 4, 0.0f);
    MEM_W(aim, car) = 1;
    store(steering, 0.0f);
    store(stuck_steering, 0.0f);
    store(pace, 1.0f);
    store(throttle, 1.0f);
    store(line_speed, line_speed_of(rdram, car));
    frame.call(func_8001A320, ADD32(car, last_position), ADD32(car, body_position));
}

// USA func_80005EDC(car): one sample of a computer driver. Does nothing for a
// player's car, or before the start.
extern "C" void func_80005EDC(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x98);
    if (MEM_W(computer_drives, car) == 0 || MEM_W(0, held) != 0) return;
    Driver(rdram, frame, car).run();
}
