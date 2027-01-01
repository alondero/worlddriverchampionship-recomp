#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

// What the port's own race panel shows. The game thread copies it out of guest
// memory after each picture, with the cars where that picture has them, and the
// presentation callback draws the newest copy (src/ui/race_hud.cpp). Nothing
// here writes guest memory. Metres, seconds and radians unless a name says so.
namespace wdc::telemetry {
inline constexpr unsigned most_cars = 8;

struct Point { float x = 0, y = 0; };

// The driving line of the loaded course, a closed ring seen from above.
struct Track {
    std::vector<Point> line;
    float length = 0;               // of a lap
    Point low, high;                // the box around the line
};

// Time by distance: how long a car took to each place of its way.
class Pace {
public:
    static constexpr float step = 5.0f; // metres between two marks
    void clear() { marks_.clear(); last_distance_ = last_time_ = 0; begun_ = false; }
    // Later samples of the same way. Standing still or going back adds nothing.
    void add(float distance, float time);
    float reached() const { return begun_ ? last_distance_ : -1.0f; }
    bool knows(float distance) const { return begun_ && !marks_.empty() && distance >= 0 && distance <= last_distance_; }
    float time_at(float distance) const; // where it `knows`
private:
    std::vector<float> marks_;      // time at each step from 0 on
    float last_distance_ = 0, last_time_ = 0;
    bool begun_ = false;
};
// How far the first car is behind the second, in seconds at the last place both
// have reached; negative while it is ahead. False when they share none.
bool difference(const Pace& own, const Pace& other, float& seconds);

// The laps of one player on one course. The best clean lap stays the reference
// through restarts and until another course is loaded.
class Laps {
public:
    void restart() { current_.clear(); lap_ = -1; }
    void forget() { restart(); best_.clear(); best_time_ = 0; }
    // `along` is the way since the start line. A lap that began elsewhere, such
    // as the one from the grid, starts to count at the line.
    void sample(int lap, float along, float time, float track_length);
    bool delta(float& seconds) const;
    float best_time() const { return best_time_; }
private:
    Pace current_, best_;
    int lap_ = -1;
    float best_time_ = 0, last_along_ = 0, last_time_ = 0;
};

struct Rival {
    bool present = false, ghost = false;
    Point world;
    float heading = 0;              // to the left of the world's x axis
    float ahead = 0, left = 0;      // from the player's car, in its axes
    float turned = 0;               // heading less the player's
    int place = 0;
};

struct Snapshot {
    uint64_t number = 0;            // counts pictures; 0 before the first
    uint32_t step = 0;              // race_steps
    double time = 0;                // steady clock when it was taken
    bool shown = false;             // the race panel belongs on this picture
    bool full = false;              // with times, laps and map, not the dial only
    bool held = false;              // the pause menu
    bool racing = false;            // a race or its replay is on the screen
    int weather = 0;                // the ROM's number, 0 "Day" to 5 "Morning Fog"
    bool mirrored = false;          // the picture shows left and right swapped
    int race_kind = 0;
    bool qualifying = false;
    bool metric = false;
    float speed = 0;                // m/s
    float engine_rpm = 0;
    float shift_rpm = 0;            // to change up at in this gear, or the limiter in the highest
    float highest_shift_rpm = 0, limit_rpm = 0; // of all gears; the limiter
    int gear = 0, gears = 0;        // -1 reverse, 0 neutral, 1 on
    int lap = 1, laps = 1;          // the one being driven
    int place = 1, cars = 1;
    bool placed = false;            // the race is against other cars
    float lap_time = 0, last_lap = 0, best_lap = 0, race_time = 0; // 0 for none
    float target_time = 0, record_time = 0; // to qualify; the course's best lap
    float target_speed = 0;         // of a target speed event, m/s; 0 for none
    float throttle = 0, brake = 0, steering = 0; // steering left positive, -1 to 1
    float drift = 0;                // radians between where it points and where it moves, 0 below 5 m/s
    std::array<float, 2> slide{};   // front and rear axle: how far past its grip, 0 for none
    bool abs = false, traction = false; // working now
    bool has_delta = false;
    float delta = 0;                // behind the reference, or ahead when negative
    unsigned own = 0;
    std::array<Rival, most_cars> car{};
    std::shared_ptr<const Track> track;
    float mirror_bottom = 0;        // where a shown mirror ends, as a share of the picture's height
    float view_angle = 0;           // half the angle of view that the picture has, radians
};

inline constexpr float mph_per_speed = 2.2369363f, kph_per_speed = 3.6f;
inline int shown_speed(float speed, bool metric) {
    return std::isfinite(speed) ? int(std::max(speed, 0.0f) * (metric ? kph_per_speed : mph_per_speed) + 0.5f) : 0;
}
// `to` seen from a car at `from` that heads `heading`.
inline void place_from(Point from, float heading, Point to, float& ahead, float& left) {
    const float x = to.x - from.x, y = to.y - from.y, c = std::cos(heading), s = std::sin(heading);
    ahead = x * c + y * s;
    left = y * c - x * s;
}
// How visible the radar is with the nearest car this far off: 0 outside, 1 well inside.
inline constexpr float radar_range = 15.0f;
inline float radar_strength(float distance) {
    return std::isfinite(distance) ? std::clamp((radar_range - distance) / 4.0f, 0.0f, 1.0f) : 0.0f;
}
// The lights that come on before a gear change, 0 to `lights`.
inline int shift_lights(float rpm, float shift, int lights) {
    const float from = shift * 0.78f, to = shift * 0.985f;
    if (!(shift > 0) || !(rpm > from)) return 0;
    return std::min(lights, 1 + int((rpm - from) / (to - from) * float(lights - 1)));
}

// Whether the port draws the race panel instead of the ROM. SDL thread; read by
// hud_draw_race on the game thread, which then draws only its signs.
inline std::atomic<bool> replaces_panel{};
// Game thread: hud_draw_race found that this picture has a race panel, with the
// player's choice of its contents.
inline int panel_level = -1;

// Game thread, after each simulation sample.
void sample(uint8_t* rdram);
// Game thread, after a picture's drawing and with its cars still in place.
void picture(uint8_t* rdram);
// Game thread: the course that is loaded, or none.
std::shared_ptr<const Track> track_of(const uint8_t* rdram);
// Any thread. The newest copy; `shown` and `racing` are false when no race has
// been drawn for `patience` seconds.
Snapshot latest(double patience = 0.5);
}
