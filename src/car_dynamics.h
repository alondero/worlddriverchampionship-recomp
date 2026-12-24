#pragma once
#include "guest_call.h"
#include "guest_memory.h"

// The rigid-body car the race simulation integrates: the sub-object at +0xBA4
// of a car record. SI units and radians throughout. World axes have z up; car
// axes are x forward, y left, z up. Wheels run front left, front right, rear
// left, rear right. Every field is float32 unless a comment says otherwise.
// Game thread only, one simulation sample at a time.
extern "C" {
void func_80019D10(uint8_t*, recomp_context*);
void func_80019D98(uint8_t*, recomp_context*);
void func_80019EC4(uint8_t*, recomp_context*);
void func_80019F60(uint8_t*, recomp_context*);
void func_80019F80(uint8_t*, recomp_context*);
void func_8001A000(uint8_t*, recomp_context*);
void func_8001A008(uint8_t*, recomp_context*);
void func_8001A090(uint8_t*, recomp_context*);
void func_8001A0C0(uint8_t*, recomp_context*);
void func_8001A0C8(uint8_t*, recomp_context*);
void func_8001A140(uint8_t*, recomp_context*);
void func_8001A148(uint8_t*, recomp_context*);
void func_8001A174(uint8_t*, recomp_context*);
void func_8001A2AC(uint8_t*, recomp_context*);
void func_8001A2B0(uint8_t*, recomp_context*);
void func_8001A620(uint8_t*, recomp_context*);
void func_8001A674(uint8_t*, recomp_context*);
void func_8006F63C(uint8_t*, recomp_context*);
void func_80070720(uint8_t*, recomp_context*);
void func_80071250(uint8_t*, recomp_context*);
void func_80071410(uint8_t*, recomp_context*);
}

namespace wdc::dynamics {
using guest::address, guest::load_float, guest::store_float;

inline constexpr int in_car_record = 0xBA4;
inline constexpr int wheels = 4;

// The integrated state: 16 floats at the start of the object. A rate, which
// the integrator adds to a state, has the same layout.
inline constexpr int position = 0x00, roll = 0x0C, pitch = 0x10, yaw = 0x14; // world; Euler angles
inline constexpr int velocity = 0x18;                                       // world
inline constexpr int angular_velocity = 0x24;                               // about the car's axes
inline constexpr int wheel_speed = 0x30;                                    // [4], radians/second
inline constexpr int state_bytes = 0x40;
inline constexpr int force_bytes = 0x18;                                    // force and moment, car axes

inline constexpr int spring_rate = 0x78, damping = 0x88;   // [4], N/m and N s/m
inline constexpr int wheel_offset = 0x98;                  // [4][3], from the centre of mass, car axes
inline constexpr int contact_point = 0xC8;                 // [4][3], ground under the wheel
inline constexpr int compression = 0xF8;                   // [4], metres
inline constexpr int ground_normal = 0x108;                // [4][3]
inline constexpr int grounded = 0x138;                     // u8[4]
inline constexpr int mass = 0x13C, inverse_mass = 0x140;
inline constexpr int inverse_inertia = 0x144;              // 4x4, diagonal
inline constexpr int inverse_yaw_inertia = 0x184;
inline constexpr int rotation = 0x188;                     // 4x4 rows: forward, left, up, position
inline constexpr int forward = 0x188, left = 0x198, up = 0x1A8;
inline constexpr int slip_stiffness = 0x1C8;               // [4], N per unit of slip ratio
inline constexpr int wheel_radius = 0x1D8;                 // [4]
inline constexpr int wheel_inertia = 0x1F8, engine_inertia = 0x1FC, gearbox_inertia = 0x200;
inline constexpr int brake_torque = 0x204, drive_torque = 0x214; // [4]
inline constexpr int steer_angle = 0x228;
inline constexpr int side_drag = 0x22C, front_downforce = 0x230, rear_downforce = 0x234, drag = 0x238;
inline constexpr int gear_count = 0x23C;                   // a float
inline constexpr int gear = 0x240;                         // s32: -1 neutral, 0 first
inline constexpr int gear_ratio = 0x248;                   // [7]
inline constexpr int gear_slots = 8;                        // from neutral, whose ratio would be the word before
inline constexpr int final_ratio = 0x264;
inline constexpr int shift_speed = 0x268;                  // [6], rear wheel speed to leave each gear
inline constexpr int torque_curve = 0x280;                 // [3], polynomial in engine speed
inline constexpr int probe_polygon = 0x28C;                // u32[5], track polygon under each wheel and the car
inline constexpr int probe_section = 0x2A0;                // u32[5], section owning that polygon
inline constexpr int probe_corners = 0x2B4;                // u32[3][5], its vertices
inline constexpr int probe_plane = 0x2F0;                  // [5][4], normal and distance
inline constexpr int probes = 5;
inline constexpr int front_grip = 0x340, rear_grip = 0x344;
inline constexpr int steering_lock = 0x348;
inline constexpr int axle_slide = 0x354;                   // [2], how far the tyres are past their grip
inline constexpr int grip_force = 0x35C;                   // [4], N
inline constexpr int wall_impact = 0x36C;                  // closing speed of the first wall hit of a sample
inline constexpr int scrape = 0x370;                       // nonzero while another car touches
inline constexpr int contact_first = 0x374, contact_end = 0x378; // s32 ring positions
inline constexpr int contacts = 0x37C, contact_bytes = 0x30, contact_capacity = 50;
inline constexpr int engine_speed = 0xCF4;
inline constexpr int gearbox_flags = 0xCF8;                // u8: 1 manual
inline constexpr int object_bytes = 0xCFC;

// Simulation globals. The derivative callback takes its car from `current`.
inline constexpr gpr touching = address(0x8007E760);       // s32: a wall was or is being hit
inline constexpr gpr current = address(0x8007E764);        // the car being integrated
inline constexpr gpr step_seconds = address(0x8007E768);
inline constexpr gpr integrator = address(0x8007E76C);     // s32: 0 automatic, 1 Euler, else second order
inline constexpr gpr body_velocity = address(0x800B1AC0);  // [3], car axes

// Track polygon: u16 vertex[3], s8 neighbour[3], u8 surface.
inline constexpr int polygon_bytes = 10, polygon_surface = 9;

// A float in guest memory that reads and writes like a variable.
class Real {
public:
    Real(uint8_t* rdram, gpr at) : rdram_(rdram), at_(at) {}
    Real(const Real&) = default;
    operator float() const { return load_float(rdram_, at_); }
    Real& operator=(float value) { store_float(rdram_, at_, 0, value); return *this; }
    Real& operator=(const Real& other) { return *this = float(other); }
    Real& operator+=(float value) { return *this = float(*this) + value; }
    Real& operator-=(float value) { return *this = float(*this) - value; }
private:
    uint8_t* rdram_;
    gpr at_;
};

// Floats at an object's offsets.
class Reals {
public:
    Reals(uint8_t* rdram, gpr base) : rdram_(rdram), base_(base) {}
    Real operator[](int offset) const { return {rdram_, ADD32(base_, offset)}; }
    gpr at(int offset) const { return ADD32(base_, offset); }
private:
    uint8_t* rdram_;
    gpr base_;
};

// The car being integrated. Reads the global every time, as the ROM does.
inline Reals current_car(uint8_t* rdram) {
    const gpr car = MEM_W(0, current);
    wdc_require_guest_range(car, object_bytes, 4);
    return {rdram, car};
}

// Surface number under a wheel; 0 is grass.
inline int surface(uint8_t* rdram, gpr car, int wheel) {
    wdc_require_guest_index(wheel, wheels);
    const gpr polygon = MEM_W(probe_polygon + wheel * 4, car);
    wdc_require_guest_range(polygon, polygon_bytes, 2);
    return MEM_BU(polygon_surface, polygon);
}

inline float magnitude(float value) { return value > 0.0f ? value : -value; }
inline float sign(float value) { return value > 0.0f ? 1.0f : -1.0f; }

// Guest vector routines (src/game_vector.cpp), by what they do. Arguments: out first.
inline constexpr auto to_world = func_80019D10;      // out, car-axes vector, rotation
inline constexpr auto to_car = func_80019D98;        // out, world vector, rotation
inline constexpr auto copy_bytes = func_80019EC4;    // out, source, count
inline constexpr auto copy = func_80019F60;          // out, source
inline constexpr auto set = func_80019F80;           // out, x, y, z
inline constexpr auto add_to = func_8001A000;        // out += vector
inline constexpr auto add = func_8001A008;           // out, a, b
inline constexpr auto dot = func_8001A090;           // a, b: f0
inline constexpr auto subtract_from = func_8001A0C0; // out -= vector
inline constexpr auto subtract = func_8001A0C8;      // out, a, b
inline constexpr auto scale_by = func_8001A140;      // out *= factor
inline constexpr auto scale = func_8001A148;         // out, vector, factor
inline constexpr auto cross = func_8001A174;         // out, a, b
inline constexpr auto normalize = func_8001A2AC;     // in place
inline constexpr auto normalized = func_8001A2B0;    // out, vector
inline constexpr auto table_sine = func_8001A620;    // f12: f0
inline constexpr auto table_cosine = func_8001A674;  // f12: f0
inline constexpr auto print = func_8006F63C;         // debug text, arguments
inline constexpr auto square_root = func_80070720;   // f12: f0
inline constexpr auto sine = func_80071250;          // f12: f0
inline constexpr auto cosine = func_80071410;        // f12: f0
}
