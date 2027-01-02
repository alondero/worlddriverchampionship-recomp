#include "car_dynamics.h"
#include "game_cheats.h"
#include "game_netplay.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "guest_memory.h"
#include "race_rules.h"
#include <tuple>

extern "C" {
void vec2_angle(uint8_t*, recomp_context*); // f12 x, f14 y: heading angle
void wdc_compare_string(uint8_t*, recomp_context*); // text, text: 0 when equal
void vec2_normalize(uint8_t*, recomp_context*); // out, vector: normalize x and y
void ground_find_start_polygon(uint8_t*, recomp_context*); // dynamics, wheels: settle on the ground
void career_driver_name(uint8_t*, recomp_context*); // driver record: name
void career_driver(uint8_t*, recomp_context*); // career: driver record
}

// car_setup_dynamics(dynamics, placement, model): puts a car on the grid with
// the handling of its model. Loader thread, before the race runs. `dynamics`
// is that of src/car_dynamics.h in a car record, `placement` its start matrix.
namespace {
using namespace wdc::dynamics;

// A model's row of car_handling: float32 in SI units and radians.
struct Handling {
    static constexpr int front_axle = 0x00, rear_axle = 0x04, front_half_track = 0x08, rear_half_track = 0x0C;
    static constexpr int front_axle_height = 0x10, rear_axle_height = 0x14;
    static constexpr int front_spring = 0x18, rear_spring = 0x20; // each a rate and then its damping
    static constexpr int spring_rate = 0x0, spring_damping = 0x4;
    static constexpr int mass = 0x28;
    static constexpr int roll_inertia = 0x2C, pitch_inertia = 0x30, yaw_inertia = 0x34;
    static constexpr int peak_power = 0x38, peak_engine_speed = 0x3C; // W, and where the engine has it
    static constexpr int drag = 0x40, front_downforce = 0x44, rear_downforce = 0x48, side_drag = 0x4C;
    static constexpr int front_grip = 0x50, rear_grip = 0x54;
    static constexpr int gear_count = 0x58;                // s32
    static constexpr int gear_ratio = 0x5C;                // [7]
    static constexpr int final_ratio = 0x78;
    static constexpr int shift_speed = 0x7C;               // [6]
    static constexpr int steering_lock = 0x94, front_brake = 0x98, rear_brake = 0x9C;
    static constexpr int bytes = 0xA0;
};
// Indices of car_setup_constants.
enum Constant { Radius, SlipStiffness, Unknown1E8, EngineInertia, GearboxInertia, Unknown224 };

constexpr int mccloud = 27, evilrob = 35;

// Handling field -> dynamics field, copied unchanged.
constexpr struct { int from, to; } copied[] = {
    {Handling::front_axle, front_axle}, {Handling::rear_axle, rear_axle},
    {Handling::front_half_track, front_half_track}, {Handling::rear_half_track, rear_half_track},
    {Handling::front_axle_height, front_axle_height}, {Handling::rear_axle_height, rear_axle_height},
    {Handling::mass, mass}, {Handling::side_drag, side_drag},
    {Handling::front_downforce, front_downforce}, {Handling::rear_downforce, rear_downforce},
    {Handling::drag, drag}, {Handling::final_ratio, final_ratio},
    {Handling::gear_ratio + 0 * 4, gear_ratio + 0 * 4},
    {Handling::gear_ratio + 1 * 4, gear_ratio + 1 * 4},
    {Handling::gear_ratio + 2 * 4, gear_ratio + 2 * 4},
    {Handling::gear_ratio + 3 * 4, gear_ratio + 3 * 4},
    {Handling::gear_ratio + 4 * 4, gear_ratio + 4 * 4},
    {Handling::gear_ratio + 5 * 4, gear_ratio + 5 * 4},
    {Handling::gear_ratio + 6 * 4, gear_ratio + 6 * 4},
    {Handling::shift_speed + 0 * 4, shift_speed + 0 * 4},
    {Handling::shift_speed + 1 * 4, shift_speed + 1 * 4},
    {Handling::shift_speed + 2 * 4, shift_speed + 2 * 4},
    {Handling::shift_speed + 3 * 4, shift_speed + 3 * 4},
    {Handling::shift_speed + 4 * 4, shift_speed + 4 * 4},
    {Handling::shift_speed + 5 * 4, shift_speed + 5 * 4},
};

// A player's setup on a car that stands on the grid with its model's handling.
// Its mass and its engine stay, so nothing worked out from those changes.
void apply_setup(const wdc::tuning::Setup& setup, const Reals& car) {
    wdc::tuning::Car tuned;
    const auto each = [&](const auto& move) {
        for (size_t axle = 0; axle < 2; ++axle) {
            for (int wheel = int(axle) * 2; wheel < int(axle) * 2 + 2; ++wheel) {
                move(spring_rate + wheel * 4, tuned.spring[axle]);
                move(damping + wheel * 4, tuned.damping[axle]);
                move(wheel_offset + wheel * Vec3::bytes + Vec3::z, tuned.wheel_height[axle]);
            }
            move(axle ? rear_axle_height : front_axle_height, tuned.wheel_height[axle]);
            move(axle ? rear_downforce : front_downforce, tuned.downforce[axle]);
            move(axle ? rear_brake : front_brake, tuned.brake[axle]);
        }
        move(drag, tuned.drag);
        move(final_ratio, tuned.final_ratio);
        move(steering_lock, tuned.steering_lock);
        for (size_t i = 0; i < tuned.ratio.size(); ++i) move(gear_ratio + int(i) * 4, tuned.ratio[i]);
        for (size_t i = 0; i < tuned.shift.size(); ++i) move(shift_speed + int(i) * 4, tuned.shift[i]);
    };
    each([&](int field, float& value) { value = car[field]; });
    tuned.gear_count = int(car[gear_count]);
    const float height = tuned.wheel_height[0];
    tuned = wdc::tuning::apply(setup, tuned);
    each([&](int field, float& value) { car[field] = value; });
    car[position + Vec3::z] += height - tuned.wheel_height[0]; // the wheels stay on the ground
}
}

extern "C" void car_setup_dynamics(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, placement = ctx->r5;
    int32_t model = int32_t(ctx->r6);
    wdc_require_guest_range(car, object_bytes, 4);
    wdc_require_guest_range(placement, Matrix::bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x78);
    const auto set = [&](int offset, float value) { store_float(rdram, car, offset, value); };
    const auto get = [&](int offset) { return load_float(rdram, car, offset); };
    const auto constant = [&](int index) { return load_float(rdram, globals::car_setup_constants, index * 4); };

    frame.call(sdk_rmonPrintf_empty, rom_text::initialising_car_structure_with_car_type_number, model);
    if (uint32_t(car) - in_car_record == globals::cars.address) {
        const auto driver_name = [&] { return frame.call(career_driver_name, frame.call(career_driver, globals::career)); };
        const bool light = model == mccloud && !wdc::netrace::race.active &&
            (frame.call(wdc_compare_string, driver_name(), rom_text::evilrob) == 0 ||
             wdc::cheats::enabled(wdc::cheats::Cheat::EvilRob));
        if (light) {
            globals::boost_enabled(rdram) = 1;
            model = evilrob;
            frame.call(sdk_rmonPrintf_empty, rom_text::rob_cheat_engaged);
        } else {
            frame.call(sdk_rmonPrintf_empty, rom_text::name_text, driver_name());
            globals::boost_enabled(rdram) = 0;
        }
    }

    // At rest: velocity, forces and integrator state.
    for (int i = 0; i < wheels; ++i) {
        for (int axis = 0; axis < Vec3::bytes; axis += 4) {
            set(contact_point + i * Vec3::bytes + axis, 0.0f);
            set(ground_normal + i * Vec3::bytes + axis, 0.0f);
        }
        set(compression + i * 4, 0.0f);
    }
    // The state, and four words behind it that have no known reader.
    for (int offset = 0; offset < wheel_angle; offset += 4) set(offset, 0.0f);
    const gpr heading = frame.local(0x68);
    frame.call(vec2_normalize, heading, placement);
    MEM_W(position + Vec3::x, car) = MEM_W(Matrix::position + Vec3::x, placement);
    MEM_W(position + Vec3::y, car) = MEM_W(Matrix::position + Vec3::y, placement);
    set(position + Vec3::z, load_float(rdram, placement, Matrix::position + Vec3::z) + globals::car_ride_height(rdram));
    set(roll, 0.0f);
    set(pitch, 0.0f);
    set(yaw, frame.call_float(vec2_angle, load_float(rdram, heading, Vec3::x), load_float(rdram, heading, Vec3::y)));

    const gpr table = address(globals::car_handling.address + uint32_t(model) * Handling::bytes);
    wdc_require_guest_range(table, Handling::bytes, 4);
    const auto tuned = [&](int offset) { return load_float(rdram, table, offset); };
    for (const auto [from, to] : copied) MEM_W(to, car) = MEM_W(from, table);

    for (int i = 0; i < wheels; ++i) {
        const int spring = i < 2 ? Handling::front_spring : Handling::rear_spring;
        MEM_W(spring_rate + i * 4, car) = MEM_W(spring + Handling::spring_rate, table);
        MEM_W(damping + i * 4, car) = MEM_W(spring + Handling::spring_damping, table);
        MEM_B(grounded + i, car) = 0;
        set(wheel_radius + i * 4, constant(Radius));
        set(unknown_1E8 + i * 4, constant(Unknown1E8));
        set(slip_stiffness + i * 4, constant(SlipStiffness));
        for (int offset : {drive_torque, brake_torque, wheel_angle}) set(offset + i * 4, 0.0f);
    }
    set(wheel_inertia, 7.0f);
    set(engine_inertia, constant(EngineInertia));
    set(gearbox_inertia, constant(GearboxInertia));

    // Wheel positions about the centre of mass.
    const float ahead = get(front_axle), behind = get(rear_axle), front_side = get(front_half_track), rear_side = get(rear_half_track);
    for (const auto& [offset, x, y, z] : {std::tuple{wheel_offset, ahead, front_side, get(front_axle_height)}, {wheel_offset + 1 * Vec3::bytes, ahead, -front_side, get(front_axle_height)},
                                       {wheel_offset + 2 * Vec3::bytes, -behind, rear_side, get(rear_axle_height)}, {wheel_offset + 3 * Vec3::bytes, -behind, -rear_side, get(rear_axle_height)}}) {
        set(offset + Vec3::x, x);
        set(offset + Vec3::y, y);
        set(offset + Vec3::z, z);
    }

    // Inverse mass, then the inverse inertia tensor's diagonal.
    set(inverse_mass, 1.0f / get(mass));
    for (int offset = inverse_inertia; offset < inverse_inertia + Matrix::bytes; offset += 4) set(offset, 0.0f);
    set(inverse_inertia + Matrix::forward + Vec3::x, 1.0f / tuned(Handling::roll_inertia));
    set(inverse_inertia + Matrix::left + Vec3::y, 1.0f / tuned(Handling::pitch_inertia));
    set(inverse_inertia + Matrix::up + Vec3::z, 1.0f / tuned(Handling::yaw_inertia));
    set(inverse_yaw_inertia, 1.0f / tuned(Handling::yaw_inertia));
    set(unknown_224, constant(Unknown224));
    set(steer_angle, 0.0f);
    set(gear_count, float(int32_t(MEM_W(Handling::gear_count, table))));
    const float power = tuned(Handling::peak_power), peak = tuned(Handling::peak_engine_speed);
    set(torque_curve, power / peak);
    set(torque_curve + 1 * 4, power / (peak * peak));
    set(torque_curve + 2 * 4, -power / (peak * peak * peak));

    // Settle, then use the first contact as every wheel's history.
    frame.call(ground_find_start_polygon, car, wheels);
    for (int i = 0; i < wheels; ++i) {
        for (int row = probe_polygon; row <= probe_corners + 2 * probe_row_bytes; row += probe_row_bytes) MEM_W(row + i * 4, car) = MEM_W(row + wheels * 4, car);
        frame.call(memory_copy, ADD32(car, probe_plane + i * plane_bytes), ADD32(car, probe_plane + wheels * plane_bytes), plane_bytes);
    }
    for (int i = 0; i < contact_capacity; ++i) {
        MEM_W(contacts + i * contact_bytes + Wall::kind, car) = -1;
        MEM_W(contacts + i * contact_bytes + Wall::last_kind, car) = -1;
    }
    for (int offset : {contact_end, contact_first, gear}) MEM_W(offset, car) = 0;
    constexpr struct { int from, to; } late[] = {{Handling::front_grip, front_grip}, {Handling::rear_grip, rear_grip},
        {Handling::steering_lock, steering_lock}, {Handling::front_brake, front_brake}, {Handling::rear_brake, rear_brake}};
    for (const auto [from, to] : late) MEM_W(to, car) = MEM_W(from, table);
    MEM_B(gearbox_flags, car) = 0;
    set(engine_speed, 0.0f);
    set(neutral_ratio, 0.0f);
    if (const auto* setup = wdc::race_rules::setup(car)) apply_setup(*setup, {rdram, car});
}
