// Car setups on the ROM's cars: car_setup_dynamics against the ROM's own code,
// then drives on a flat, endless synthetic road with the recovered physics.
#undef NDEBUG
#include "car_dynamics.h"
#include "game_track.h"
#include "race_rules.h"
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <vector>

extern "C" {
void car_setup_dynamics(uint8_t*, recomp_context*);
void rom_car_setup_dynamics(uint8_t*, recomp_context*);
void car_simulate_step(uint8_t*, recomp_context*);
void car_state_derivative(uint8_t*, recomp_context*);
void drivetrain_apply_human_input(uint8_t*, recomp_context*);

void sdk_rmonPrintf_empty(uint8_t*, recomp_context*) {}
void sdk_sinf(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::sin(ctx->f12.fl); }
void sdk_cosf(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::cos(ctx->f12.fl); }
void sdk_sqrtf(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::sqrt(ctx->f12.fl); }
void random_next(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
void career_driver(uint8_t*, recomp_context* ctx) { ctx->r2 = ctx->r4; }
void career_driver_name(uint8_t*, recomp_context* ctx) { ctx->r2 = ctx->r4; }
void wdc_compare_string(uint8_t*, recomp_context* ctx) { ctx->r2 = 1; }
void vec2_angle(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::atan2(ctx->f14.fl, ctx->f12.fl); }
void input_take_press(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
void stick_dead_zone_and_curve(uint8_t*, recomp_context* ctx) { ctx->f0.fl = 0; }
void wheels_spin_and_pose(uint8_t*, recomp_context*) {}
void wall_find_touched(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
void wall_hit_response(uint8_t*, recomp_context*) { std::abort(); }
void wall_test_car_separation(uint8_t*, recomp_context*) { std::abort(); }
recomp_func_t* get_function(int32_t) { return car_state_derivative; } // the only one the integrator is given
}
namespace wdc::ui { bool captures_input() { return false; } }

namespace {
using namespace wdc::dynamics;
using wdc::tuning::Setup;
constexpr gpr record = address(globals::cars.address), car = ADD32(record, in_car_record), stack = address(0x80700000);
constexpr gpr pad = address(0x80500000), placement = address(0x80500100), course = address(0x80510000);
constexpr int32_t throttle = 0x10000, brake = 0x40000;
std::vector<char> image;
std::vector<uint8_t> cartridge;

class Track {
public:
    Track() : ram(0x800000), rdram(ram.data()) {
        for (size_t i = 0; i < image.size(); ++i) MEM_B(ptrdiff_t(i), address(0x80000400)) = image[i];
        for (int i = 0; i <= 256; ++i) store_float(rdram, globals::quarter_wave, i * 4, std::sin(float(i) / 256 * 1.5707964f)); // the game makes it at boot
        // One triangle of asphalt, 200 km wide.
        using layout::GroundTriangle;
        const gpr entries = address(0x80511000), section = address(0x80512000), triangle = address(0x80513000), corners = address(0x80514000);
        globals::track(rdram) = int32_t(course);
        MEM_W(wdc::track::ground + wdc::track::entries, course) = int32_t(entries);
        MEM_W(wdc::track::ground + wdc::track::entry_count, course) = 1;
        MEM_W(0, entries) = int32_t(section);
        MEM_W(wdc::track::triangles, section) = int32_t(triangle);
        MEM_W(wdc::track::triangle_count, section) = 1;
        MEM_W(wdc::track::vertices, section) = int32_t(corners);
        constexpr float far = 100000;
        const float places[3][2]{{-far, -far}, {far, -far}, {0, far}};
        for (int i = 0; i < 3; ++i) {
            MEM_H(GroundTriangle::vertices + i * 2, triangle) = i;
            store_float(rdram, corners, i * wdc::track::vertex_bytes, places[i][0]);
            store_float(rdram, corners, i * wdc::track::vertex_bytes + 4, places[i][1]);
        }
        MEM_B(GroundTriangle::surface, triangle) = 2;
        for (int i = 0; i < 4; ++i) store_float(rdram, placement, i * 20, 1);
        wdc::race_rules::race = {};
    }
    void put(int model, recomp_func_t* with = car_setup_dynamics) {
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = stack;
        ctx.r4 = car;
        ctx.r5 = placement;
        ctx.r6 = model;
        with(rdram, &ctx);
    }
    // One step of 1/120 s, a quarter of a sample, as a player's car has.
    void step(int32_t actions) {
        globals::car_step_seconds(rdram) = 1.0f / 120;
        MEM_W(layout::PadRecord::actions, pad) = actions;
        recomp_context ctx{};
        ctx.r29 = stack;
        ctx.r5 = pad;
        ctx.r6 = record;
        drivetrain_apply_human_input(rdram, &ctx);
        ctx = {};
        ctx.r29 = stack;
        ctx.r4 = record;
        car_simulate_step(rdram, &ctx);
    }
    void run(int32_t actions, float seconds) { for (int i = 0; i < int(seconds * 120); ++i) step(actions); }
    float get(int field) const { return load_float(rdram, car, field); }
    void set(int field, float value) { store_float(rdram, car, field, value); }
    float speed() const { return std::hypot(get(velocity), get(velocity + 4)); }
    std::vector<uint8_t> ram;
    uint8_t* rdram;
};
Track with(int model, const Setup& setup) {
    Track track;
    track.put(model);
    wdc::race_rules::race.setups[0] = setup;
    track.put(model);
    track.run(0, 1); // settles on its springs
    return track;
}

void stock() {
    for (int model = 0; model < 36; ++model) {
        Track native, rom;
        // What a race leaves there.
        for (Track* track : {&native, &rom}) for (int i = 0; i < object_bytes; i += 4) track->set(i, float(i) * 0.37f);
        native.put(model);
        rom.put(model, rom_car_setup_dynamics);
        // The stack below the caller is the callees' own business.
        const size_t low = 0x700000 - 0x2000;
        assert(std::memcmp(native.ram.data(), rom.ram.data(), low) == 0);
        assert(std::memcmp(native.ram.data() + 0x700000, rom.ram.data() + 0x700000, 0x100000) == 0);
    }
    // The table for the settings is the one the game uses.
    for (int model = 0; model < wdc::tuning::models; ++model) {
        Track track;
        track.put(model);
        const auto known = wdc::tuning::model(cartridge, model);
        assert(known && known->car.gear_count == int(track.get(gear_count)) && known->car.drag == track.get(drag));
        for (int i = 0; i < 7; ++i) assert(known->car.ratio[size_t(i)] == track.get(gear_ratio + i * 4));
        for (int i = 0; i < 6; ++i) assert(known->car.shift[size_t(i)] == track.get(shift_speed + i * 4));
        for (int axle = 0; axle < 2; ++axle) {
            assert(known->car.spring[size_t(axle)] == track.get(spring_rate + axle * 8) && known->car.damping[size_t(axle)] == track.get(damping + axle * 8));
            assert(known->car.wheel_height[size_t(axle)] == track.get(wheel_offset + axle * 2 * 12 + 8));
            assert(known->car.brake[size_t(axle)] == track.get(axle ? rear_brake : front_brake) && known->car.downforce[size_t(axle)] == track.get(axle ? rear_downforce : front_downforce));
        }
        assert(known->car.final_ratio == track.get(final_ratio) && known->car.steering_lock == track.get(steering_lock));
    }
    std::puts("stock: 36 cars as the ROM sets them up");
}

struct Run { float to_100, top; };
Run launch(int model, const Setup& setup) {
    Track track = with(model, setup);
    Run result{0, 0};
    for (int i = 0; i < 120 * 60; ++i) {
        track.step(throttle);
        if (result.to_100 == 0 && track.speed() > 100 / 3.6f) result.to_100 = float(i) / 120;
    }
    result.top = track.speed();
    return result;
}

void gearing() {
    for (const int model : {0, 12, 26}) {
        Setup brief, tall;
        brief.final_drive = 25;
        tall.final_drive = -20;
        const Run one = launch(model, brief), middle = launch(model, {}), other = launch(model, tall);
        std::printf("car %d, to 100 km/h: short %.2f s and %.1f m/s, stock %.2f s and %.1f m/s, tall %.2f s and %.1f m/s\n",
            model, one.to_100, one.top, middle.to_100, middle.top, other.to_100, other.top);
        // The strongest cars spin their wheels up to there in any gearing.
        assert(one.to_100 > 0 && (model == 26 || (one.to_100 < middle.to_100 && middle.to_100 < other.to_100)));
        assert(other.top > one.top);
        // The summary in the settings tells what the physics do.
        const auto known = *wdc::tuning::model(cartridge, model);
        const float told = wdc::tuning::summarize(known.car, known.engine).fastest;
        std::printf("  the settings say %.1f m/s\n", told);
        assert(std::fabs(told - middle.top) < middle.top * 0.05f);
    }
}

void air() {
    Setup low, high;
    low.front_downforce = low.rear_downforce = -25;
    high.front_downforce = high.rear_downforce = 40;
    const auto load = [](const Setup& setup) {
        Track track = with(5, setup);
        track.set(velocity, 60);
        for (int i = 0; i < 4; ++i) track.set(wheel_speed + i * 4, 60 / track.get(wheel_radius));
        for (int i = 0; i < 120; ++i) {
            track.step(throttle);
            track.set(velocity, 60);
        }
        // What the springs and the dampers press the wheels down with, out of the grip it gives.
        float sum = 0;
        for (int i = 0; i < 4; ++i) sum += track.get(grip_force + i * 4) / track.get(i < 2 ? front_grip : rear_grip);
        return sum;
    };
    const float light = load(low), heavy = load(high), slow = launch(5, high).top, fast = launch(5, low).top;
    std::printf("air: wheel load at 60 m/s %.0f N low, %.0f N high; top speed %.1f and %.1f m/s\n", light, heavy, fast, slow);
    assert(heavy > light * 1.1f && slow < fast && slow > fast * 0.8f);
}

void brakes() {
    for (const int balance : {-10, 0, 10}) {
        Setup setup;
        setup.brake_balance = balance;
        Track track = with(20, setup), plain = with(20, {});
        // What the pedal makes of the same load on every wheel.
        const auto share = [](Track& t) {
            for (int i = 0; i < 4; ++i) t.set(grip_force + i * 4, 5000);
            uint8_t* rdram = t.rdram;
            MEM_W(layout::PadRecord::actions, pad) = brake;
            recomp_context ctx{};
            ctx.r29 = stack;
            ctx.r5 = pad;
            ctx.r6 = record;
            drivetrain_apply_human_input(rdram, &ctx);
            return t.get(brake_torque) / (t.get(brake_torque) + t.get(brake_torque + 8));
        };
        const float changed = share(track), before = share(plain);
        assert(std::fabs(changed - before - float(balance) * 0.01f) < 1e-4f);
    }
    Setup strong, weak;
    strong.brake_pressure = 30;
    weak.brake_pressure = -30;
    const auto stop = [](const Setup& setup) {
        Track track = with(20, setup);
        track.set(velocity, 40);
        for (int i = 0; i < 4; ++i) track.set(wheel_speed + i * 4, 40 / track.get(wheel_radius));
        const float from = track.get(position);
        for (int i = 0; i < 120 * 20 && track.speed() > 3; ++i) track.step(brake);
        return track.get(position) - from;
    };
    const float hard = stop(strong), soft = stop(weak);
    std::printf("brakes from 40 m/s: %.1f m hard, %.1f m soft\n", hard, soft);
    assert(hard > 0 && soft > 0 && std::isfinite(hard) && std::isfinite(soft));
}

// A car driven hard and knocked to the side, twice. Its deepest compression; nothing may blow up.
float thrash(int model, const Setup& setup) {
    Track track = with(model, setup);
    float deepest = 0;
    for (const auto& [actions, seconds] : {std::pair{throttle, 8.0f}, {brake, 1.0f}, {throttle, 2.0f}, {brake, 4.0f}, {0, 3.0f}})
        for (int i = 0; i < int(seconds * 120); ++i) {
            track.step(actions);
            if (i == 30 && actions != 0) track.set(angular_velocity + 8, 1.0f);
            for (int field = 0; field < state_bytes; field += 4) assert(std::isfinite(track.get(field)));
            assert(track.speed() < 130 && std::fabs(track.get(roll)) < 0.35f && std::fabs(track.get(pitch)) < 0.35f);
            assert(track.get(position + 8) > 0.05f && track.get(position + 8) < 0.8f);
            for (int wheel = 0; wheel < 4; ++wheel) deepest = std::max(deepest, track.get(compression + wheel * 4));
        }
    for (int wheel = 0; wheel < 4; ++wheel) assert(std::fabs(track.get(compression + wheel * 4)) < 0.05f); // it settles again
    return deepest;
}
void extremes() {
    uint32_t dice = 165;
    float together = 0, alone = 0, stock = 0;
    for (int model = 0; model < wdc::tuning::models; ++model) {
        stock = std::max(stock, thrash(model, {}));
        for (const auto& setting : wdc::tuning::settings())
            for (const int value : {setting.least, setting.most}) {
                Setup setup;
                setting.of(setup) = value;
                alone = std::max(alone, thrash(model, setup));
            }
        for (int round = 0; round < 8; ++round) {
            Setup setup;
            for (const auto& setting : wdc::tuning::settings()) {
                dice = dice * 1664525 + 1013904223;
                const bool high = round == 0 || (round > 1 && (dice >> 20 & 1));
                setting.of(setup) = high ? setting.most : setting.least;
            }
            together = std::max(together, thrash(model, setup));
        }
    }
    std::printf("extremes: 35 cars; deepest compression %.3f m stock, %.3f m with one setting at its limit, %.3f m with all\n", stock, alone, together);
    assert(alone < 0.11f); // where the suspension hits bottom
}
}

int main(int argc, char** argv) {
    assert(argc == 2);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::ifstream file(argv[1], std::ios::binary);
    cartridge.assign(std::istreambuf_iterator<char>(file), {});
    assert(cartridge.size() > 0x101000);
    image.assign(cartridge.begin() + 0x1000, cartridge.begin() + 0x101000);
    stock();
    gearing();
    air();
    brakes();
    extremes();
    std::puts("tuning ROM tests passed");
}
