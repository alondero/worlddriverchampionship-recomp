// The driving aids in the recovered physics: a car with round numbers on flat
// ground, integrated as the game does it. Needs no ROM. The engine and the
// gearbox are left out: a wheel gets the torque that a case asks for.
#undef NDEBUG
#include "car_dynamics.h"
#include "race_rules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>

extern "C" {
void car_state_derivative(uint8_t*, recomp_context*);
void steering_update_angle(uint8_t*, recomp_context*);
void tire_force(uint8_t*, recomp_context*);
void wheel_angular_acceleration(uint8_t*, recomp_context*);

void sdk_sinf(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::sin(ctx->f12.fl); }
void sdk_cosf(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::cos(ctx->f12.fl); }
void sdk_sqrtf(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::sqrt(ctx->f12.fl); }
void random_next(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
// Level ground at height 0: (car, probe, from, up, contact, compression).
void ground_probe_cast(uint8_t* rdram, recomp_context* ctx) {
    using namespace wdc::dynamics;
    const Reals plane(rdram, ADD32(ctx->r4, probe_plane + int32_t(ctx->r5) * plane_bytes));
    plane[0] = plane[4] = plane[plane_distance] = 0.0f;
    plane[8] = 1.0f;
    store_float(rdram, wdc::guest::argument(rdram, ctx, 6), 0, -load_float(rdram, ctx->r6, 8));
}
}

namespace {
using namespace wdc::dynamics;
using wdc::assists::Level, wdc::assists::Handling, wdc::assists::Tuning;
constexpr float step = 1.0f / 120, brake_factor = 0.25f, radius = 0.3f, mass_kg = 1200;
constexpr gpr record = address(globals::cars.address), car = ADD32(record, in_car_record);
constexpr gpr polygon = address(0x80400000), stack = address(0x80700000);

struct Moment {
    float seconds, speed, along, across, yaw_rate, heading, travelled;
    float slip[4];
};
struct Pedals { float drive = 0; bool brake = false; float steering = 0; };

class Drive {
public:
    Drive(const Tuning& tuning, float speed) : ram(0x800000) {
        rdram = ram.data();
        wdc::race_rules::race = {};
        wdc::race_rules::race.cars[0] = tuning;
        wdc::race_rules::race.tuned = !tuning.stock();
        globals::car_integrated(rdram) = int32_t(car);
        for (int i = 0; i <= 256; ++i) store_float(rdram, globals::quarter_wave, i * 4, std::sin(float(i) / 256 * 1.5707964f));
        MEM_B(polygon_surface, polygon) = 2;
        store_float(rdram, globals::surface_grip, 2 * 4, 1.0f);
        store_float(rdram, globals::surface_drag, 2 * 4, 1.0f);
        for (int row = 0; row < 16; ++row) store_float(rdram, globals::steering_lock_by_speed, row * 4, std::max(0.5f / float(1 + row), 0.045f));
        const auto set = [&](int at, float value) { store_float(rdram, car, at, value); };
        set(mass, mass_kg);
        set(inverse_mass, 1 / mass_kg);
        set(inverse_inertia, 1 / 600.0f);
        set(inverse_inertia + 0x14, 1 / 1200.0f);
        set(inverse_inertia + 0x28, 1 / 1400.0f);
        set(inverse_yaw_inertia, 1 / 1400.0f);
        set(wheel_inertia, 7);
        set(engine_inertia, 0.2f);
        set(gearbox_inertia, 0.08f);
        set(final_ratio, 4);
        MEM_W(gear, car) = 2;
        for (int i = 0; i < 7; ++i) set(gear_ratio + i * 4, 1.5f);
        set(front_grip, 2);
        set(rear_grip, 2.1f);
        set(steering_lock, 1);
        set(drag, 0.4f);
        set(front_downforce, 0.8f);
        set(rear_downforce, 0.8f);
        for (int i = 0; i < wheels; ++i) {
            const int arm = wheel_offset + i * 12;
            set(arm, i < 2 ? 1.1f : -1.2f);
            set(arm + 4, i & 1 ? -0.7f : 0.7f);
            set(arm + 8, -0.3f);
            set(spring_rate + i * 4, 120000);
            set(damping + i * 4, 5000);
            set(slip_stiffness + i * 4, 7000);
            set(wheel_radius + i * 4, radius);
            set(grip_force + i * 4, 6000);
            set(wheel_speed + i * 4, speed / radius);
            MEM_W(probe_polygon + i * 4, car) = int32_t(polygon);
        }
        set(position + 8, 0.3f);
        set(velocity, speed);
    }
    void set(int at, float value) { store_float(rdram, car, at, value); }
    float get(int at) const { return load_float(rdram, car, at); }

    Moment advance(const Pedals& pedals) {
        recomp_context ctx{};
        ctx.r29 = stack;
        derive(car, address(0x80500000));                   // the matrix of the car's axes, for the steering
        ctx.r4 = car;
        ctx.r5 = int32_t(std::bit_cast<uint32_t>(pedals.steering));
        ctx.r6 = pedals.brake;
        steering_update_angle(rdram, &ctx);
        for (int i = 0; i < wheels; ++i) {
            const float pressed = std::max(get(grip_force + (i & 2) * 4), get(grip_force + (i | 1) * 4)) * brake_factor;
            set(brake_torque + i * 4, pedals.brake ? pressed : i < 2 ? 20.0f : 0.0f);
            set(drive_torque + i * 4, i < 2 ? 0.0f : pedals.drive * 0.5f);
        }
        // The fourth-order method of src/game_integrator.cpp.
        float start[16], rate[4][16];
        for (int i = 0; i < 16; ++i) start[i] = get(i * 4);
        const gpr trial = address(0x80500100), out = address(0x80500200);
        constexpr float part[] = {0, 0.5f, 0.5f, 1};
        for (int stage = 0; stage < 4; ++stage) {
            for (int i = 0; i < 16; ++i) store_float(rdram, trial, i * 4, start[i] + (stage ? rate[stage - 1][i] * part[stage] * step : 0));
            derive(trial, out);
            for (int i = 0; i < 16; ++i) rate[stage][i] = load_float(rdram, out, i * 4);
        }
        for (int i = 0; i < 16; ++i) set(i * 4, start[i] + (rate[0][i] + 2 * rate[1][i] + 2 * rate[2][i] + rate[3][i]) * step / 6);
        now += step;
        const Moment m = look();
        travelled += m.speed * step;
        return m;
    }
    // The acceleration of a rear wheel that slides to the side at 20 m/s, with
    // more torque than its load can hold.
    float spinning_up(float load) {
        constexpr int wheel = 2;
        const gpr out = address(0x80500300);
        store_float(rdram, globals::wheel_longitudinal_speed, wheel * 4, 20);
        store_float(rdram, globals::wheel_lateral_speed, wheel * 4, 2);
        set(wheel_speed + wheel * 4, 20 / radius);
        set(drive_torque + wheel * 4, 50000);
        recomp_context ctx{};
        ctx.r29 = stack;
        ctx.r4 = out;
        ctx.r5 = ADD32(out, 4);
        ctx.r7 = wheel;
        store_float(rdram, stack, 0x10, load);
        MEM_W(0x14, stack) = int32_t(car);
        store_float(rdram, stack, 0x18, 1);
        tire_force(rdram, &ctx);
        ctx = {};
        ctx.r29 = stack;
        ctx.r4 = car;
        ctx.r5 = wheel;
        wheel_angular_acceleration(rdram, &ctx);
        return ctx.f0.fl;
    }
    Moment look() const {
        Moment m{};
        const float c = std::cos(get(yaw)), s = std::sin(get(yaw)), x = get(velocity), y = get(velocity + 4);
        m = {now, std::hypot(x, y), x * c + y * s, y * c - x * s, get(angular_velocity + 8), get(yaw), travelled, {}};
        for (int i = 0; i < wheels; ++i) m.slip[i] = get(wheel_speed + i * 4) * radius / std::max(m.along, 0.1f) - 1;
        return m;
    }

private:
    void derive(gpr state, gpr out) {
        recomp_context ctx{};
        ctx.r29 = stack;
        ctx.r5 = state;                                     // f12, the time, takes the first register
        ctx.r6 = out;
        car_state_derivative(rdram, &ctx);
    }
    std::vector<uint8_t> ram;
    uint8_t* rdram = nullptr;
    float now = 0, travelled = 0;
};

Tuning with(Level abs, Level traction, Level stability) {
    Tuning t;
    t.abs = abs;
    t.traction = traction;
    t.stability = stability;
    return t;
}
float drift(const Moment& m) { return std::fabs(std::atan2(m.across, m.along)); }

struct Stop { float distance, least_slip, most_slip, turned, drift; };
// The brake slammed at 60 m/s, straight or with some steering, down to 9 m/s:
// below 8 m/s ABS starts to let the wheels go.
Stop stop(const Tuning& tuning, float steering) {
    Drive drive(tuning, 60);
    for (int i = 0; i < 60; ++i) drive.advance({});
    drive.set(velocity, 60);
    const float from = drive.look().travelled;
    Stop result{0, 0, -1, 0, 0};
    for (int i = 0; i < 120 * 20; ++i) {
        const Moment m = drive.advance({0, true, steering});
        if (m.speed < 9) break;
        if (i > 30)
            for (int wheel = 0; wheel < 2; ++wheel) {
                result.least_slip = std::min(result.least_slip, m.slip[wheel]);
                result.most_slip = std::max(result.most_slip, m.slip[wheel]);
            }
        result.distance = m.travelled - from;
        result.turned = std::fabs(m.heading + std::atan2(m.across, m.along)); // where it moves, not where it points
        result.drift = std::max(result.drift, drift(m));
    }
    return result;
}

void brakes() {
    const Stop off = stop(with(Level::Off, Level::Off, Level::Off), 0);
    const Stop low = stop(with(Level::Low, Level::Off, Level::Off), 0), high = stop(with(Level::High, Level::Off, Level::Off), 0);
    std::printf("brakes from 60 m/s: off %.1f m (slip %.2f), low %.1f m (%.2f), high %.1f m (%.2f to %.2f)\n",
        off.distance, off.least_slip, low.distance, low.least_slip, high.distance, high.least_slip, high.most_slip);
    assert(off.least_slip <= -0.9f);                                       // the ROM's wheels lock
    assert(low.least_slip > -0.35f && high.least_slip > -0.25f && high.most_slip < -0.05f);
    assert(low.distance <= off.distance && high.distance <= off.distance);
    // Never better brakes than the ROM's tyre has: only the time until it locks is won.
    assert(high.distance > off.distance * 0.75f);
    const Stop slides = stop(with(Level::Off, Level::Off, Level::Off), -0.5f), steers = stop(with(Level::High, Level::Off, Level::Off), -0.5f);
    std::printf("and steering: turned %.2f rad off, %.2f high; drift %.2f, %.2f; %.1f m, %.1f m\n", slides.turned, steers.turned, slides.drift, steers.drift, slides.distance, steers.distance);
    assert(steers.turned > slides.turned && steers.drift < slides.drift);
}

struct Exit { float spin, drift, speed; };
Exit corner_exit(const Tuning& tuning, float torque, float steering) {
    Drive drive(tuning, 15);
    Exit result{};
    for (int i = 0; i < 120 * 3; ++i) {
        const Moment m = drive.advance({torque, false, steering});
        if (m.along > 1) result.spin = std::max({result.spin, m.slip[2], m.slip[3]});
        result.drift = std::max(result.drift, drift(m));
        result.speed = m.speed;
    }
    return result;
}

void traction() {
    const auto off = corner_exit({}, 4000, -0.8f), low = corner_exit(with(Level::Off, Level::Low, Level::Off), 4000, -0.8f),
               high = corner_exit(with(Level::Off, Level::High, Level::Off), 4000, -0.8f);
    std::printf("corner exit: slip %.2f off, %.2f low, %.2f high; drift %.2f, %.2f, %.2f\n", off.spin, low.spin, high.spin, off.drift, low.drift, high.drift);
    assert(high.spin < low.spin && low.spin < off.spin);
    assert(high.drift <= off.drift);
    // A wheel that hardly carries anything slides to the side with the stiffness
    // of its own load, so the share left for the engine is that of a loaded one.
    const Tuning tuning = with(Level::Off, Level::High, Level::Off);
    for (float load : {200.0f, 500.0f, 1000.0f, 4000.0f}) {
        const float side = 25 * std::min(load, 1000.0f) * 0.1f / load, slip = load / 7000 * wdc::assists::drive_demand(Level::High, side);
        const float expected = 20 / radius * slip / wdc::assists::correction_seconds, found = Drive(tuning, 20).spinning_up(load);
        assert(std::fabs(found - expected) < expected * 0.01f);
    }
    // A straight start loses little.
    const auto free = corner_exit({}, 2500, 0), held = corner_exit(with(Level::Off, Level::High, Level::Off), 2500, 0);
    std::printf("straight start: %.1f m/s off, %.1f m/s high\n", free.speed, held.speed);
    assert(held.speed > free.speed * 0.9f);
}

struct Spin { float drift, rest, seconds; };
Spin disturbed(const Tuning& tuning) {
    Drive drive(tuning, 35);
    for (int i = 0; i < 60; ++i) drive.advance({1500, false, 0});
    drive.set(angular_velocity + 8, 2.0f);
    drive.set(velocity + 4, -6.0f);
    Spin result{0, 0, 5};
    for (int i = 0; i < 120 * 3; ++i) {
        const Moment m = drive.advance({1500, false, 0});
        result.drift = std::max(result.drift, drift(m));
        if (drift(m) > 0.1f || std::fabs(m.yaw_rate) > 0.3f) result.seconds = float(i + 1) / 120;
    }
    result.rest = drift(drive.look());
    return result;
}

void stability() {
    const auto off = disturbed({}), low = disturbed(with(Level::Off, Level::Off, Level::Low)), high = disturbed(with(Level::Off, Level::Off, Level::High));
    std::printf("tail out: drift %.2f off, %.2f low, %.2f high; settled after %.2f, %.2f, %.2f s\n", off.drift, low.drift, high.drift, off.seconds, low.seconds, high.seconds);
    assert(high.drift < off.drift && low.drift < off.drift && high.seconds < off.seconds && low.seconds <= off.seconds);
}

// An aid that has nothing to do changes nothing, and a race without one is the ROM's.
void idle() {
    const auto all = with(Level::High, Level::High, Level::High);
    const auto end = [](const Tuning& tuning) {
        Drive drive(tuning, 40);
        Moment m{};
        for (int i = 0; i < 240; ++i) m = drive.advance({800, false, -0.05f});
        return m;
    };
    const Moment stock = end({}), aided = end(all);
    assert(stock.speed == aided.speed && stock.heading == aided.heading && stock.heading != 0);
    Tuning balanced;
    balanced.handling = Handling::Balanced;
    const auto rom = corner_exit({}, 3000, -1), mild = corner_exit(balanced, 3000, -1);
    std::printf("handling: drift %.2f authentic, %.2f balanced\n", rom.drift, mild.drift);
    assert(mild.drift <= rom.drift);
}
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    brakes();
    traction();
    stability();
    idle();
    std::puts("driving aids tests passed");
}
