#pragma once
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

// The rigid-body car the race simulation integrates: the sub-object at +0xBA4
// of a car record. SI units and radians throughout. World axes have z up; car
// axes are x forward, y left, z up. Wheels run front left, front right, rear
// left, rear right. Every field is float32 unless a comment says otherwise.
// Game thread only, one simulation sample at a time.
extern "C" {
void vec3_rotate(uint8_t*, recomp_context*);
void vec3_rotate_back(uint8_t*, recomp_context*);
void memory_copy(uint8_t*, recomp_context*);
void vec3_copy(uint8_t*, recomp_context*);
void vec3_set(uint8_t*, recomp_context*);
void vec3_add_in_place(uint8_t*, recomp_context*);
void vec3_add(uint8_t*, recomp_context*);
void vec3_dot(uint8_t*, recomp_context*);
void vec3_subtract_in_place(uint8_t*, recomp_context*);
void vec3_subtract(uint8_t*, recomp_context*);
void vec3_scale_in_place(uint8_t*, recomp_context*);
void vec3_scale(uint8_t*, recomp_context*);
void vec3_cross(uint8_t*, recomp_context*);
void vec3_normalize_in_place(uint8_t*, recomp_context*);
void vec3_normalize(uint8_t*, recomp_context*);
void math_table_sine(uint8_t*, recomp_context*);
void math_table_cosine(uint8_t*, recomp_context*);
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*);
void sdk_sqrtf(uint8_t*, recomp_context*);
void sdk_sinf(uint8_t*, recomp_context*);
void sdk_cosf(uint8_t*, recomp_context*);
}

namespace wdc::dynamics {
using guest::address, guest::load_float, guest::store_float;
using layout::Vec3, layout::Matrix;

inline constexpr int in_car_record = layout::Car::physics;
inline constexpr int wheels = 4;

// The integrated state: 16 floats at the start of the object. A rate, which
// the integrator adds to a state, has the same layout.
inline constexpr int position = 0x00, roll = 0x0C, pitch = 0x10, yaw = 0x14; // world; Euler angles
inline constexpr int velocity = 0x18;                                       // world
inline constexpr int angular_velocity = 0x24;                               // about the car's axes
inline constexpr int wheel_speed = 0x30;                                    // [4], radians/second
inline constexpr int state_bytes = 0x40;
inline constexpr int moment = 0x0C, force_bytes = 0x18;                      // a force, then its moment, car axes

inline constexpr int wheel_angle = 0x50;                   // [4], how far each has turned, 0 to a whole turn
inline constexpr int front_axle = 0x60, rear_axle = 0x64;  // ahead of the centre of mass, and behind it
inline constexpr int front_half_track = 0x68, rear_half_track = 0x6C;
inline constexpr int front_axle_height = 0x70, rear_axle_height = 0x74; // above the centre of mass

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
inline constexpr int unknown_1E8 = 0x1E8;                  // [4], set to 0.1 for each wheel; no reader known
inline constexpr int wheel_inertia = 0x1F8, engine_inertia = 0x1FC, gearbox_inertia = 0x200;
inline constexpr int brake_torque = 0x204, drive_torque = 0x214; // [4]
inline constexpr int unknown_224 = 0x224;                  // set to 0.6; no reader known
inline constexpr int steer_angle = 0x228;
inline constexpr int side_drag = 0x22C, front_downforce = 0x230, rear_downforce = 0x234, drag = 0x238;
inline constexpr int gear_count = 0x23C;                   // a float
inline constexpr int gear = 0x240;                         // s32: -1 neutral, 0 first
inline constexpr int neutral_ratio = 0x244;                // 0
inline constexpr int gear_ratio = 0x248;                   // [7], right behind that of neutral, gear -1
inline constexpr int gear_slots = 8;                       // neutral and seven gears
inline constexpr int final_ratio = 0x264;
inline constexpr int shift_speed = 0x268;                  // [6], rear wheel speed to leave each gear
inline constexpr int torque_curve = 0x280;                 // [3], polynomial in engine speed
inline constexpr int probe_polygon = 0x28C;                // u32[5], track polygon under each wheel and the car
inline constexpr int probe_section = 0x2A0;                // u32[5], section owning that polygon
inline constexpr int probe_corners = 0x2B4;                // u32[3][5], its vertices
inline constexpr int probe_row_bytes = 0x14;               // from one u32[5] to the next
inline constexpr int probe_plane = 0x2F0;                  // [5][4], normal and distance
inline constexpr int plane_distance = 0xC, plane_bytes = 0x10; // of a plane
inline constexpr int probes = 5;
inline constexpr int front_grip = 0x340, rear_grip = 0x344;
inline constexpr int steering_lock = 0x348;                // factor on the lock for the speed
inline constexpr int front_brake = 0x34C, rear_brake = 0x350; // brake torque in N m for each N of grip_force
inline constexpr int axle_slide = 0x354;                   // [2], how far the tyres are past their grip
inline constexpr int grip_force = 0x35C;                   // [4], N
inline constexpr int wall_impact = 0x36C;                  // closing speed of the first wall hit of a sample
inline constexpr int scrape = 0x370;                       // nonzero while another car touches
inline constexpr int contact_first = 0x374, contact_end = 0x378; // s32 ring positions
inline constexpr int contacts = 0x37C, contact_bytes = 0x30, contact_capacity = 50; // walls, in a ring

// A wall near the car. The kinds are in src/game_wall_contact.cpp.
struct Wall {
    static constexpr int start = 0x00, end = 0x0C;         // [3]
    static constexpr int line = 0x18;                      // [4], a plane: the last one that separated it from the car
    static constexpr int kind = 0x28, last_kind = 0x2C;    // s32: what the line is, and was before the last contact
};

inline constexpr int engine_speed = 0xCF4;
inline constexpr int gearbox_flags = 0xCF8;                // u8: 1 manual
inline constexpr int object_bytes = 0xCFC;

// A track polygon.
inline constexpr int polygon_surface = layout::GroundTriangle::surface, polygon_bytes = layout::GroundTriangle::bytes;

// A float in guest memory that reads and writes like a variable.
class Real {
public:
    Real(uint8_t* rdram, gpr at) : rdram_(rdram), at_(at) {}
    Real(const Real&) = default;
    operator float() const { return load_float(rdram_, at_); }
    Real& operator=(float value) { guest::Global<float>::Value{rdram_, at_} = value; return *this; }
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
    const gpr car = globals::car_integrated(rdram);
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
inline constexpr auto to_world = vec3_rotate;      // out, car-axes vector, rotation
inline constexpr auto to_car = vec3_rotate_back;        // out, world vector, rotation
inline constexpr auto copy_bytes = memory_copy;    // out, source, count
inline constexpr auto copy = vec3_copy;          // out, source
inline constexpr auto set = vec3_set;           // out, x, y, z
inline constexpr auto add_to = vec3_add_in_place;        // out += vector
inline constexpr auto add = vec3_add;           // out, a, b
inline constexpr auto dot = vec3_dot;           // a, b: f0
inline constexpr auto subtract_from = vec3_subtract_in_place; // out -= vector
inline constexpr auto subtract = vec3_subtract;      // out, a, b
inline constexpr auto scale_by = vec3_scale_in_place;      // out *= factor
inline constexpr auto scale = vec3_scale;         // out, vector, factor
inline constexpr auto cross = vec3_cross;         // out, a, b
inline constexpr auto normalize = vec3_normalize_in_place;     // in place
inline constexpr auto normalized = vec3_normalize;    // out, vector
inline constexpr auto table_sine = math_table_sine;    // f12: f0
inline constexpr auto table_cosine = math_table_cosine;  // f12: f0
inline constexpr auto print = sdk_rmonPrintf_empty;         // debug text, arguments
inline constexpr auto square_root = sdk_sqrtf;   // f12: f0
inline constexpr auto sine = sdk_sinf;          // f12: f0
inline constexpr auto cosine = sdk_cosf;        // f12: f0
}
