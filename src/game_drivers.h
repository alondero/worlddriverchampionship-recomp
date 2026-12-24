#pragma once
#include "car_dynamics.h"
#include "game_car.h"

// The computer drivers' shared state: their part of a car record, the piece of
// racing line a driver follows, and the racing line in the track data. Metres,
// seconds and radians; fields are float32 unless a comment says otherwise.
// Game thread, once per simulation sample.
namespace wdc::driver {
using guest::address, guest::load_float, guest::store_float;

inline constexpr float meters_per_second = 0.44704f;        // in a mile per hour
inline constexpr float mph(float speed) { return speed * meters_per_second; }

// Car record fields other parts of the game own.
inline constexpr int body_forward = 0x14, body_left = 0x24, body_position = 0x44; // [3] each, world
inline constexpr int body_height = 0x4C;
inline constexpr int speed = 0x3A4, world_velocity = 0x3A8, car_velocity = 0x3B4;
inline constexpr int place = 0xA24;                 // s32, 0 first
inline constexpr int distance = 0xA28, moved = 0xA2C;
inline constexpr int computer_drives = 0xAC8;       // s32
inline constexpr int car_number = 0xACC;            // s32, index in the car array

// Car record fields of the driver.
inline constexpr int pedal = 0xAD0;                 // s32, see Pedal
inline constexpr int state = 0xAD4;                 // s32, see State
inline constexpr int swerve = 0xAD8;                // s32: which way the offset moves, 1 right, -1 left, 0 stays
inline constexpr int line_number = 0xADC;           // s32, 0..2; only written
inline constexpr int aim = 0xAE0;                   // s32, the curve point it drives to, 1..4
inline constexpr int samples_driven = 0xAE4;        // s32
inline constexpr int stuck_steering = 0xAE8;        // the steering when it lost the line; only written
inline constexpr int steering = 0xAEC;              // radians, left positive
inline constexpr int travel = 0xAF0;                // [2], unit car-axes velocity: forward, left
inline constexpr int offset = 0xAF8;                // from the racing line, right positive
inline constexpr int last_position = 0xAFC;         // [2], 128 samples ago at most
inline constexpr int pace = 0xB04, throttle = 0xB08; // factors
inline constexpr int line_speed = 0xB0C;            // the line's speed for this model
inline constexpr int catching_up = 0xB10, easing_off = 0xB11; // u8
inline constexpr int state_samples = 0xB12;         // u16, in `reversing` or `pulling_away`
inline constexpr int path = 0xB14;

enum Pedal : int32_t { Coast = 0, Accelerate = 1, Brake = 2, Reverse = 3 };
enum State : int32_t {
    FollowLine = 0,
    Overtake = 1,    // beside the line, or on the way back to it
    BackUp = 2,      // stuck or facing the wrong way: reverses and turns
    PullAway = 3,    // then forward again with the wheels turned
};

// The piece of racing line ahead: a Catmull-Rom curve between the middle two
// of four line points, at five positions.
inline constexpr int curve = 0x00, curve_points = 5; // [5][2]
inline constexpr int controls = 0x28;                // [4][2]
inline constexpr int stretch = 0x48;                 // u32, stretch of the last control; null when there is no line
inline constexpr int stretch_point = 0x4C;           // s32, its index there
inline constexpr int path_speed = 0x50;              // of that stretch, m/s
inline constexpr int path_bytes = 0x54;

// A stretch of racing line in the track data. The stretches form a ring.
inline constexpr int next_stretch = 0x00, previous_stretch = 0x04; // u32
inline constexpr int point_count = 0x08;             // s32
inline constexpr int stretch_mph = 0x0C;
inline constexpr int points = 0x14, point_bytes = 8; // [point_count][2]

// The three racing lines in the track data.
inline constexpr int first_stretch = 0x78, line_bytes = 0x18, lines = 3;

inline constexpr gpr car_count = address(0x80080D90); // s32
inline constexpr gpr humans = address(0x80092360);    // s32, their cars come first
inline constexpr gpr models = address(0x80092368);    // s32[8], by car number
inline constexpr int cars = 8;
inline constexpr int first_gt1 = 17, last_gt1 = 33, interceptor = 34, model_count = 35;

inline int32_t model_of(uint8_t* rdram, gpr car) {
    const int32_t number = MEM_W(car_number, car);
    wdc_require_guest_index(number, cars);
    return MEM_W(number * 4, models);
}
// The two fastest models are held back in several places.
inline bool fastest(int32_t model) { return model == last_gt1 || model == interceptor; }

inline gpr stretch_at(uint8_t* rdram, gpr from, int field) {
    const gpr at = MEM_W(field, from);
    wdc_require_guest_range(at, points, 4);
    return at;
}
inline gpr point(gpr of_stretch, int32_t index) { return ADD32(of_stretch, points + index * point_bytes); }

inline float absolute(float value) { return value < 0.0f ? -value : value; }
}
