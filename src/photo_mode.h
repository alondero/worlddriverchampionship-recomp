#pragma once
#include "postfx_config.h"
#include <atomic>
#include <functional>
#include <string>
#include <vector>

// Photo mode: the race stands still and the player moves a camera of their own
// around it. The first half is the camera itself, which knows nothing of the
// game (tests/test_photo_mode.cpp); the second what the threads tell each other.
// src/game_photo_mode.cpp joins it to a race: it puts the camera in place for the
// drawing of one picture and then puts every word back, so the race goes on as
// if nobody had looked. Metres, seconds and radians; z is up.
namespace wdc::photo {
struct Vector {
    float x = 0, y = 0, z = 0;
    Vector operator+(Vector b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vector operator-(Vector b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vector operator*(float s) const { return {x * s, y * s, z * s}; }
    bool operator==(const Vector&) const = default;
};
inline float dot(Vector a, Vector b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vector cross(Vector a, Vector b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

inline constexpr float degree = 3.14159265f / 180.0f;
inline constexpr float narrowest = 15 * degree, widest = 100 * degree; // the whole angle of view up and down
inline constexpr float steepest = 85 * degree;
inline constexpr float nearest_orbit = 2.0f, farthest_orbit = 40.0f;
inline constexpr float leash = 80.0f;       // how far from its car the camera goes: the track is drawn around the car
inline constexpr float clearance = 0.3f;    // over the ground, so that no ground is nearer than what the picture cuts off
inline constexpr float highest = 50.0f;     // over the car
inline constexpr float settling = 12.0f;    // the share of the way to where it is wanted, per second

struct Pose {
    Vector forward{1, 0, 0}, left{0, 1, 0}, up{0, 0, 1}, position;
    float angle = 45 * degree;
    bool operator==(const Pose&) const = default;
};
enum class Mode { Free, Orbit };
// What the player asks for since the last look. Held ones are -1 to 1.
struct Motion {
    float right = 0, ahead = 0, rise = 0, roll = 0, widen = 0; // held
    float yaw = 0, pitch = 0;       // radians to turn: to the left, up
    float zoom = 0;                 // steps closer, as a mouse wheel's
    bool fast = false;
};
// The height of the ground below a place, or nothing finite without any.
using Ground = std::function<float(Vector)>;
// The triangles of a track near a place. Of several grounds over each other the
// highest that is not overhead counts, and without one the lowest overhead.
class Surface {
public:
    void clear() { triangles_.clear(); }
    void add(Vector a, Vector b, Vector c); // counterclockwise from above; a ceiling is left out
    float height(Vector at) const;          // NaN without ground
    size_t size() const { return triangles_.size(); }
private:
    struct Triangle { Vector a, b, c; float low_x, high_x, low_y, high_y; };
    std::vector<Triangle> triangles_;
};

class Camera {
public:
    // Starts exactly where another camera looks from. `subject` is the middle of the car.
    void start(const Pose& from, Vector subject);
    void choose(Mode mode, Vector subject); // the picture does not jump
    void change_car(Vector from, Vector to); // a free camera goes along
    void advance(const Motion& motion, float seconds, Vector subject, const Ground& ground);
    Pose pose() const;
    Mode mode() const { return mode_; }
    // Where it is on its way to, without what is left of the smoothing.
    void settle() { shown_ = wanted_; moved_ = true; }
private:
    struct State {
        Vector place;               // of the camera; in orbit, of what it looks at from the car's middle
        float yaw = 0, pitch = 0, roll = 0, angle = 45 * degree, distance = 6;
    };
    Vector place_of(const State& state) const;
    void keep_inside(State& state, bool wanted, Vector subject, const Ground& ground) const;
    Mode mode_ = Mode::Free;
    Pose first_;
    bool moved_ = false;            // else the first pose holds, to the bit
    State wanted_, shown_;
    Vector subject_;
};

// What the panel offers, one value after the other.
enum class Control { Exposure, Contrast, Vignette, Blur, Count };
struct Look {
    float value[int(Control::Count)]{0, 100, 0, 0}; // stops; percent; percent; percent
    bool operator==(const Look&) const = default;
};
struct Range { const char* name; float least, most, step; };
inline constexpr Range ranges[int(Control::Count)] = {
    {"Exposure", -2, 2, 0.25f}, {"Contrast", 50, 150, 5}, {"Vignette", 0, 100, 5}, {"Background blur", 0, 100, 10}};
void change(Look& look, Control control, int steps);

// ---- Between the threads ----

// Whether the race stands still for it. Written on the game thread.
inline std::atomic<bool> on{false};
inline bool active() { return on.load(std::memory_order_acquire); }
inline std::atomic<bool> hud_shown{false}; // the ROM's race panel in the picture

// Any thread.
void toggle();                              // enters, or leaves
void leave();
void move(const Motion& motion);            // turns and zoom add up; what is held stays until the next call
void turn(float yaw, float pitch);
void zoom(float steps);
void next_mode();
void next_car(int by);
void select_control(int by);
void change_control(int by);
void toggle_hud();
void toggle_panel();
void export_picture();

// Game thread: takes what was asked since the last call.
struct Asked {
    bool toggle = false, leave = false, next_mode = false;
    int cars = 0;
    Motion motion;
};
Asked take();

// For the panel and the picture's effects. Any thread.
struct View {
    bool active = false, panel = true, hud = false, held_before = false;
    Mode mode = Mode::Orbit;
    int control = 0, car = 0;
    Look look;
    float angle = 0;                // degrees
    postfx::Focus focus;            // where the car is in the picture
    std::string note;               // about the last export
    double noted = 0;               // steady clock
};
View view();
void publish(Mode mode, int car, float angle, const postfx::Focus& focus);
void begin(bool held_before);
void finish();
void note(const std::string& text);

// Presentation thread: whether this picture is to be exported, once for each wish.
bool take_export();
void exported(const std::string& file); // or an empty name when it failed. Any thread
unsigned exports();                     // finished
}
