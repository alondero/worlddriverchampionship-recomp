#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

// What the port adds to the game's own menus: their speed, names typed on a
// keyboard, and a free view of the car on the pages that show one. Host state
// only. The game's side is in src/game_menu_frame.cpp, src/game_menu_typing.cpp
// and src/game_menu_preview.cpp.
namespace wdc::menu_modern {
enum class Speed : uint8_t { Original, Fast, Instant };
struct Choices {
    Speed speed = Speed::Original;
    bool showroom = false;          // the mouse and right stick look round the car
    bool operator==(const Choices&) const = default;
};
inline Choices normalize(Choices c) {
    if (c.speed > Speed::Instant) c.speed = Speed::Original;
    return c;
}
void configure(Choices choices); // SDL thread
Choices chosen();

// --- Speed ---
// Instant goes on until nothing moves, but not for more than four of the longest
// moves, so that a page that never rests cannot stop the game.
inline constexpr int most_updates = 240;
// Called after the ROM's own update of the menus' screen. Repeats the whole of
// it while something is on its way, so every step still happens, and in the
// ROM's order. Returns how many updates it added: none at the original speed.
template <typename Moving, typename Update>
int hurry(Speed speed, Moving moving, Update update) {
    const int most = speed == Speed::Original ? 0 : speed == Speed::Fast ? 1 : most_updates;
    int added = 0;
    while (added < most && moving()) {
        update();
        ++added;
    }
    return added;
}

// --- Names ---
inline constexpr int longest_name = 12;
// The letters of the ROM's keyboard, name_entry_keys, without its two keys that
// delete and accept.
inline constexpr std::string_view name_letters = "abcdefghijklmnopqrstuvwxyz0123456789-#*!@&:()| ";
std::optional<char> name_letter(uint32_t character); // capitals become small; none for what the font lacks
enum class Key : uint8_t { Letter, Backspace, Enter };
struct Press {
    Key key = Key::Letter;
    char letter = 0;
    bool operator==(const Press&) const = default;
};
bool type(std::string& name, Press press); // whether the name changed
// Game thread, with every update of the menus: whether a page takes a name. Opening
// one forgets older presses. It ends by itself a second after the last update.
void take_names(bool open);
bool takes_names();
// SDL thread. UTF-8, as SDL_TEXTINPUT gives it. Ignored when no page takes a name.
void typed(std::string_view text);
void pressed(Key key);
std::optional<Press> next_press(); // game thread

// --- Showroom ---
// Where the camera stands, seen from the point of the car it looks at.
struct Orbit {
    float yaw = 0;                  // radians from the ROM's own view, -pi to pi
    float pitch = 0;                // radians above the horizon
    float distance = 0;             // metres
};
inline constexpr float look_height = 0.8f; // metres above the road
// The lowest the camera may be. The road rises by up to a tenth behind the car, so it
// keeps more room further away.
inline float least_height(float distance) { return 0.4f + 0.1f * distance; }
inline constexpr float stock_yaw = 2.2f, stock_distance = 4.5f, stock_height = 1.9f;
inline constexpr float nearest = 3.0f, farthest = 9.0f, highest_pitch = 1.2f;
float wrapped(float angle);         // to -pi to pi
Orbit clamped(Orbit orbit);
Orbit stock_orbit();
struct Shot { float yaw, height, distance; }; // as the chase camera takes them
Shot shot_of(const Orbit& orbit);

// The camera on its way between the ROM's view and the player's. Game thread.
class Camera {
public:
    void turn(float yaw, float pitch);  // radians
    void zoom(float steps);             // of the mouse wheel; towards the car
    void next_zoom();                   // near, far, usual
    void leave() { held_ = false; }     // goes back to the ROM's view
    void forget() { *this = {}; }
    bool away() const { return held_ || share_ > 0; }
    // One update of the menus, a sixtieth of a second. `stock` is the ROM's view now.
    Shot advance(Shot stock);
    const Orbit& wanted() const { return wanted_; }
private:
    void hold();
    Orbit wanted_ = stock_orbit(), shown_ = stock_orbit();
    float share_ = 0;                   // of the player's view in the picture
    bool held_ = false;
};

// What the player asked of the showroom since it last looked.
struct Showroom {
    float yaw = 0, pitch = 0, zoom = 0; // radians and wheel steps, added up
    bool next_zoom = false, headlights = false, brakes = false, lamps = false;
    bool revving = false;               // while it is held
};
// Any thread; adds to what waits. Nothing is kept while no car is shown.
void ask(const Showroom& wish);
void rev(bool held);
Showroom take_wishes();                 // game thread
void show_car(bool shown);              // game thread, as take_names: a page shows a car
bool shows_car();

// The lamps the player switched on, for the car that is shown.
struct Lamps { bool head = false, brake = false; };
void step_lamps(Lamps& lamps);          // one button: off, head, both, brake, off

// An engine that is revved in neutral, rpm.
class Engine {
public:
    static constexpr float idle = 900, limit = 7600;
    void advance(bool held);            // one update of the menus
    bool runs() const { return rpm_ > 0; }
    float rpm() const { return rpm_; }
    float volume() const;               // 0 to 1
    void stop() { rpm_ = 0; }
private:
    float rpm_ = 0;
    int quiet_ = 0;
};
}
