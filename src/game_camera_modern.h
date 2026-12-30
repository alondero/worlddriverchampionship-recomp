#pragma once
#include "game_visibility.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <utility>
#include <vector>

// How the driving views look, beyond the ROM's fixed lens and chase camera: the
// angle of view, the chase camera's place, how it leans and shakes, and the
// rear-view mirror. It changes one drawing only. `begin` puts the camera words
// where the settings want them after the race's cameras are placed for a
// picture, and `end` puts back every word it wrote. So the simulation, sound,
// replays and a saved state always hold the ROM's own cameras, and with stock
// settings nothing is written.
//
// Game thread, on live RDRAM. Metres, seconds and radians unless a name says so.
namespace wdc::camera::modern {
enum class Mirror : uint8_t { Original, EveryView, Off };  // Original: the bonnet view that has one
enum class MirrorSize : uint8_t { Small, Medium, Large };

struct Tuning {
    int fov_offset = 0;             // degrees on the whole angle up and down, -15 to 25
    int speed_fov = 0;              // percent of the most the angle grows with speed
    int chase_distance = 100;       // percent of the ROM's, 60 to 160
    int chase_height = 0;           // centimetres, -60 to 150
    int chase_pitch = 0;            // degrees, up is positive, -10 to 10
    int chase_stiffness = 100;      // percent of the ROM's blend, 50 to 300
    int sway = 0, shake = 0;        // percent
    Mirror mirror = Mirror::Original;
    MirrorSize mirror_size = MirrorSize::Medium;
    int mirror_fov = 0;             // degrees, -10 to 30
    bool mirror_detail = false;
    bool operator==(const Tuning&) const = default;
};
inline Tuning normalize(Tuning t) {
    t.fov_offset = std::clamp(t.fov_offset, -15, 25);
    t.speed_fov = std::clamp(t.speed_fov, 0, 100);
    t.chase_distance = std::clamp(t.chase_distance, 60, 160);
    t.chase_height = std::clamp(t.chase_height, -60, 150);
    t.chase_pitch = std::clamp(t.chase_pitch, -10, 10);
    t.chase_stiffness = std::clamp(t.chase_stiffness, 50, 300);
    t.sway = std::clamp(t.sway, 0, 100);
    t.shake = std::clamp(t.shake, 0, 100);
    if (t.mirror > Mirror::Off) t.mirror = Mirror::Original;
    if (t.mirror_size > MirrorSize::Large) t.mirror_size = MirrorSize::Medium;
    t.mirror_fov = std::clamp(t.mirror_fov, -10, 30);
    return t;
}

// SDL thread; the game thread takes a copy for each picture.
inline std::mutex tuning_mutex;
inline Tuning published;
inline void configure(const Tuning& tuning) {
    const Tuning checked = normalize(tuning);
    std::lock_guard lock(tuning_mutex);
    published = checked;
    visibility::mirror_detail.store(checked.mirror_detail, std::memory_order_relaxed);
}
inline Tuning chosen() {
    std::lock_guard lock(tuning_mutex);
    return published;
}

inline constexpr float degree = 3.14159265f / 180.0f;
inline constexpr float narrowest = 8.0f * degree, widest = 55.0f * degree; // half the angle
inline constexpr float most_speed_fov = 10.0f; // degrees at 100 percent

// The share of the growth with speed, 0 at rest to 1 from 85 m/s on; never falls.
inline float speed_share(float speed) {
    const float part = std::isfinite(speed) ? std::clamp(speed / 85.0f, 0.0f, 1.0f) : 0.0f;
    return part * part * (3.0f - 2.0f * part);
}
// Half the angle of view before the layout's lens factor.
inline float view_angle(const Tuning& t, float authored, float share) {
    return authored + (float(t.fov_offset) + most_speed_fov * float(t.speed_fov) * 0.01f * share) * 0.5f * degree;
}

// A mass on a damped spring, 0 at rest. An impulse sets it going; it rings a
// few times and stops at exactly 0.
struct Spring {
    float at = 0, speed = 0;
    void push(float impulse) { if (std::isfinite(impulse)) speed += impulse; }
    void advance(float seconds) {
        constexpr float turns = 2.0f * 3.14159265f * 5.0f, damping = 2.0f * 0.22f * turns, step = 1.0f / 480.0f;
        for (float left = seconds; left > 1e-6f; left -= step) {
            const float part = std::min(left, step);
            speed += (-turns * turns * at - damping * speed) * part;
            at += speed * part;
        }
        if (!std::isfinite(at) || !std::isfinite(speed) || (std::fabs(at) < 1e-5f && std::fabs(speed) < 1e-3f)) at = speed = 0;
    }
};

// The movement a driver feels, one value for each player's view. All smooth
// enough to be blended between two samples.
struct Feel {
    float speed_share = 0;          // see above, following the car's speed
    float lean = 0;                 // -1 to 1, to the left in a left turn
    float shake_pitch = 0, shake_roll = 0, shake_rise = 0; // -1 to 1
    float reach = 1;                // share of a longer chase distance that the walls leave
};
Feel blend(const Feel& a, const Feel& b, float share);
// What a car did in a sample, from its record.
struct Motion {
    float speed, yaw_rate;          // m/s; radians/second to the left
    float wall_impact;              // closing speed at a wall, m/s, 0 for none
    float jolt;                     // most that a wheel's compression changed, metres
    float roll_side;                // -1 or 1: the side that jolt came from
};
class Body {
public:
    void advance(const Motion& motion, float seconds);
    void set_reach(float wanted);
    void settle(const Motion& motion); // after a cut: at rest at this speed
    const Feel& feel() const { return feel_; }
private:
    Feel feel_;
    Spring pitch_, roll_, rise_;
};

class Views {
public:
    // After each simulation sample.
    void sample(uint8_t* rdram, float seconds);
    // `share` of the last sample is shown, above 0 and up to 1.
    void begin(uint8_t* rdram, float share);
    void end(uint8_t* rdram);
    void forget();
    bool changed() const { return !undo_.empty(); }
private:
    struct Player {
        Body body;
        Feel before, now;
        uint32_t car = 0;
        int32_t steps = -1;
        float compression[4]{};
        bool settled = false;
    };
    void write(uint8_t* rdram, uint32_t address, uint32_t value);
    void write(uint8_t* rdram, uint32_t address, float value);
    void set_lens(uint8_t* rdram, uint32_t camera, float angle);
    void place(uint8_t* rdram, const Tuning& tuning, uint32_t scene, const Feel& feel);
    void place_mirror(uint8_t* rdram, const Tuning& tuning, uint32_t scene, uint32_t mirror);

    Player players_[2];
    std::vector<std::pair<uint32_t, uint32_t>> undo_; // address, word
};
Views& views(); // game thread
}
