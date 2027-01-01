#include "game_menu_extras.h"
#include "game_car.h"
#include "game_career_object.h"
#include "game_menu_hooks.h"
#include "game_menu_modern.h"
#include "game_menu_preview.h"
#include "game_screen.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "race_hub.h"

#include <cstdio>

extern "C" {
void screen_update(uint8_t*, recomp_context*); // screen: one update
void screen_press_start(uint8_t*, recomp_context*); // screen: Start, which ends a name
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void text_set_shadow(uint8_t*, recomp_context*); // text, shadowed
void chase_camera_turn(uint8_t*, recomp_context*); // camera, angle: turn its view round the target
void chase_camera_set_distance(uint8_t*, recomp_context*); // camera, distance
void chase_camera_set_height(uint8_t*, recomp_context*); // camera, height
void car_set_brake_lights(uint8_t*, recomp_context*); // car, on: brake lights
void car_request_palette(uint8_t*, recomp_context*); // car: repaints its lamps
void sound_effect_play(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play
void sound_effect_play_loop(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play in a loop
void sound_effect_stop(uint8_t*, recomp_context*); // channel: stop
void sound_channel_set_pitch(uint8_t*, recomp_context*); // channel, 16.16 pitch
void sound_channel_set_volumes(uint8_t*, recomp_context*); // channel, left, right
}

namespace wdc::menu_modern {
namespace {
using namespace wdc::screen;
using guest::load_float;
using layout::Car, layout::ChaseCamera;

constexpr int labels_still = 4;          // Menu::transition, see src/game_menu_labels.cpp

// Game thread only.
Camera camera;
Lamps lamps;
Engine engine;
constexpr int engine_voice = 7;
bool sounding = false;
float stock_height_now = stock_height;

gpr menu_of() { return ADD32(globals::menu_screen, Screen::menu); }
gpr preview_of() { return ADD32(menu_of(), Menu::preview); }

// Whether the screen, its labels or the camera are on their way, so that the
// game would ignore most buttons.
bool moving(uint8_t* rdram) {
    if (globals::menu_active(rdram) == 0) return false;
    const int32_t phase = MEM_W(Preview::phase, preview_of());
    return MEM_W(Screen::transition, globals::menu_screen) != Settled || MEM_W(Menu::transition, menu_of()) != labels_still ||
        (phase != Showing && phase != Away);
}

// The pages with the ROM's keyboard. 5 and 6 have it too, but no line leads there.
bool has_keyboard(const screen::View& view) { return view.on(NamePage5, NamePage6, NewGame, RecordName); }

// Writes what was typed where the ROM's own keys write: up to 12 letters and a
// zero, at Screen::name, then shows them as its delete key does.
void type_name(uint8_t* rdram, const Frame& frame) {
    const screen::View view{rdram, frame, globals::menu_screen};
    const bool open = globals::menu_active(rdram) != 0 && has_keyboard(view);
    take_names(open);
    if (!open) return;
    while (view.settled()) {
        const auto press = next_press();
        if (!press) return;
        if (press->key == Key::Enter) {
            frame.call(screen_press_start, view.screen);
            return;
        }
        std::string name;
        for (int i = 0; i < longest_name && view.flag(Screen::name + i) != 0; ++i) name.push_back(char(view.flag(Screen::name + i)));
        if (!type(name, *press)) continue;
        for (int i = 0; i <= longest_name; ++i) view.flag(Screen::name + i, size_t(i) < name.size() ? uint8_t(name[size_t(i)]) : 0);
        constexpr int accept_sound = 0x3D, back_sound = 0x3C;
        frame.call(sound_effect_play, 6, press->key == Key::Backspace ? back_sound : accept_sound, 0x4000, 0x20000);
        frame.call(text_set_small, view.text(1), 1, view.part(Screen::name), 0);
        frame.call(text_set_shadow, view.text(1), 1);
    }
}

// The engine of the shown car, on a voice the menus leave alone. The ROM has one
// sample for each model as heard from outside, taken at 4000 rpm.
void sound_engine(uint8_t* rdram, const Frame& frame, gpr car, bool held) {
    constexpr int voice = engine_voice, engine_sound = 0x7C;     // of a car model's record: s32, from inside; the next one is from outside
    engine.advance(held);
    if (!engine.runs()) {
        if (sounding) frame.call(sound_effect_stop, voice);
        sounding = false;
        return;
    }
    const int level = int(engine.volume() * 0x3000), pitch = int(131072.0f * engine.rpm() / 4000.0f);
    if (!sounding) frame.call(sound_effect_play_loop, voice, int32_t(MEM_W(engine_sound, MEM_W(Car::record, car))) + 1, level, pitch);
    else {
        frame.call(sound_channel_set_pitch, voice, pitch >> 1);
        frame.call(sound_channel_set_volumes, voice, level, level);
    }
    sounding = true;
}
void light_lamps(uint8_t* rdram, const Frame& frame, gpr car) {
    const gpr lit = lamps.head ? car : 0;
    if (lit != hooks::lit_car) {
        for (const gpr changed : {lit, hooks::lit_car})
            if (changed != 0) frame.call(car_request_palette, changed);
        hooks::lit_car = lit;
    }
    // The scene turned them off for this sample, src/game_menu_scene.cpp.
    if (lamps.brake) frame.call(car_set_brake_lights, car, 1);
}

// After each step of the ROM's camera: the player's view instead of it, or some
// of both on the way. `height` and `distance` of the chase camera are metres.
void look_round(uint8_t* rdram, const Frame& frame, gpr preview) {
    const int32_t phase = MEM_W(Preview::phase, preview), slot = MEM_W(Preview::slot, preview);
    const bool shown = phase == Showing || phase == Change;
    show_car((shown || phase == Arrive) && chosen().showroom && globals::menu_active(rdram) != 0);
    const auto wish = take_wishes();
    if (!shown || !chosen().showroom) {
        camera.leave();
        lamps = {};
    } else {
        camera.turn(wish.yaw, wish.pitch);
        camera.zoom(wish.zoom);
        if (wish.next_zoom) camera.next_zoom();
        lamps.head ^= wish.headlights;
        lamps.brake ^= wish.brakes;
        if (wish.lamps) step_lamps(lamps);
    }
    wdc_require_guest_index(slot, 3);
    const gpr car = car::object(slot);
    light_lamps(rdram, frame, car);
    sound_engine(rdram, frame, car, shown && chosen().showroom && wish.revving);

    const gpr chase = MEM_W(Preview::camera, preview);
    // The ROM sets the height anew in every phase but a change, and the distance only on the way to or from a car.
    if (phase != Change) stock_height_now = load_float(rdram, chase, ChaseCamera::set_height);
    if (!camera.away()) return;
    const auto view = camera.advance({load_float(rdram, chase, ChaseCamera::own_turn), stock_height_now,
        shown ? stock_distance : load_float(rdram, chase, ChaseCamera::set_distance)});
    frame.call(chase_camera_turn, chase, view.yaw);
    frame.call(chase_camera_set_height, chase, view.height);
    frame.call(chase_camera_set_distance, chase, view.distance);
}

// Which cars a quick race may use now: those of the career, and those of a cheat.
void publish_cars(uint8_t* rdram, const Frame& frame) {
    uint64_t open = 0;
    for (int i = 0; i < hub::cars; ++i)
        if (offers_drive(rdram, frame, career::car(globals::career, i))) open |= uint64_t{1} << i;
    hub::publish_open_cars(open);
}

// The race's cars lie where those of the menu did: nothing of the showroom may stay.
void leave_showroom(uint8_t*, const Frame& frame) {
    if (sounding) frame.call(sound_effect_stop, engine_voice);
    sounding = false;
    engine = {};
    lamps = {};
    hooks::lit_car = 0;
    camera.leave();
    show_car(false);
}

void after_update(uint8_t* rdram, const Frame& frame) {
    hurry(chosen().speed, [&] { return moving(rdram); }, [&] { frame.call(screen_update, globals::menu_screen); });
    publish_cars(rdram, frame);
}
}

void install() {
    hooks::before_buttons = type_name;
    hooks::updated = after_update;
    hooks::preview_moved = look_round;
    hooks::left = leave_showroom;
}
std::string describe_showroom() {
    const auto& orbit = camera.wanted();
    char text[160];
    std::snprintf(text, sizeof(text), "%s yaw=%.2f distance=%.2f headlights=%d brakes=%d engine=%.0f pitch=%.2f",
        camera.away() ? "own view" : "usual view", double(orbit.yaw), double(orbit.distance), lamps.head, lamps.brake, double(engine.rpm()), double(orbit.pitch));
    return text;
}
}
