#include "game_car.h"
#include "game_career_object.h"
#include "game_hud.h"
#include "game_netplay.h"
#include "game_warp.h"
#include "guest_memory.h"
#include "race_rules.h"
#include "race_timebase.h"
#include "guest_globals.h"
#include "guest_layouts.h"

extern "C" {
void stick_as_dpad(uint8_t*, recomp_context*); // pad: the stick acts as the D-Pad
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: takes a press, 0 when there is none
void chase_camera_turn(uint8_t*, recomp_context*); // chase camera, angle bits: turn around the car
void chase_camera_set_distance(uint8_t*, recomp_context*); // chase camera, distance bits
void chase_camera_set_height(uint8_t*, recomp_context*); // chase camera, height bits
void sound_queue_one_shot(uint8_t*, recomp_context*); // sound: play once
void sprite_sheet_load(uint8_t*, recomp_context*); // sprite: allocate and load its texels
void sprite_end_drawing(uint8_t*, recomp_context*); // sprite: end
void hud_draw_text(uint8_t*, recomp_context*); // sprite, glyphs, x, y: draw
void hud_draw_centered_text(uint8_t*, recomp_context*); // sprite, glyphs, x, y: draw centred
}

// The start of a race, which takes seven seconds unless the settings shorten it. Each player's camera swings
// round the car to its usual place, and the last four seconds show and sound
// "3", "2", "1" and "RACE!", which releases the cars a second before the clock
// runs out. Until then a player may choose the gearbox. Game thread.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;
using wdc::career::RaceSetup;
using layout::Car;
using layout::ChaseCamera;
using layout::Display;
using layout::PadRecord;
using layout::Scene;

constexpr float race_word_seconds = 1.0f;
// 7 in the ROM.
float start_seconds() { return wdc::race_config::countdown_seconds(wdc::race_rules::race.rules.countdown); }

// Where each player's camera starts, against where it is in the race.
constexpr float nearer = 0.6f, lower = 0.25f, swing = 3.5342917f; // 202.5 degrees; the side of the grid says which way

// The gearbox a player still chooses, in countdown_gearbox_choices. The race setup and the settings
// say the same in their own numbers.
enum Choice : int32_t { Chosen = 0, Automatic = 1, Manual = 2 };
constexpr int always_manual = 1, ask = 2;

constexpr int time_attack = 5, target_speed = 7;     // race modes
constexpr int manual_gearbox = 1;                    // of Car::gearbox_flags

// Every player has a view and a mirror, two scenes.
constexpr uint32_t player_scenes = 2 * Scene::bytes;
constexpr int chase_distance = Scene::chase_camera + ChaseCamera::set_distance, chase_height = Scene::chase_camera + ChaseCamera::set_height,
    chase_turn = Scene::chase_camera + ChaseCamera::own_turn; // of a scene

constexpr int right_or_left = 0x5, start_or_a = 0x4010;
constexpr gpr sample_seconds = address(wdc::timebase::sample_seconds);

// Each word shows for the first 0.8 seconds of its second, and "RACE!" for all of it.
struct Word { gpr glyphs; float after, before; };
constexpr Word race_word{globals::countdown_race, 0.0f, race_word_seconds};
constexpr Word numbers[] = {
    {globals::countdown_one, 1.2f, 2.0f}, {globals::countdown_two, 2.2f, 3.0f}, {globals::countdown_three, 3.2f, 4.0f},
};

gpr player_view(int32_t player) { return address(globals::scenes.address + uint32_t(player) * player_scenes); }
gpr player_car(uint8_t* rdram, int32_t player) { return wdc::car::object(MEM_W(player * 4, globals::player_cars)); }
// Setting the gearbox also tells the setup, for a replay or the next round.
void set_gearbox(uint8_t* rdram, int32_t player, int32_t gearbox) {
    const gpr car = player_car(rdram, player);
    MEM_W(RaceSetup::transmissions + player * 4, globals::next_race) = gearbox;
    const int flags = MEM_BU(Car::gearbox_flags, car) & ~manual_gearbox;
    MEM_B(Car::gearbox_flags, car) = int8_t(gearbox == Manual ? flags | manual_gearbox : flags);
}
void finish_choice(uint8_t* rdram, int32_t player) {
    const int32_t choice = MEM_W(player * 4, globals::countdown_gearbox_choices);
    if (choice == Chosen) return;
    MEM_W(player * 4, globals::countdown_gearbox_choices) = Chosen;
    set_gearbox(rdram, player, choice);
}

// One sample off the clock.
void advance_clock(uint8_t* rdram) {
    const auto clock = globals::countdown_seconds_left(rdram);
    clock = clock - load_float(rdram, sample_seconds);
    if (clock < 0.0f) clock = 0.0f;
}
// Where a player's camera is by now.
void swing_camera(uint8_t* rdram, const Frame& frame, int32_t player) {
    const float part = globals::countdown_seconds_left(rdram) * (1.0f / start_seconds()), apart = part * part;
    const int at = player * 4;
    const gpr camera = ADD32(player_view(player), Scene::chase_camera);
    const auto between = [&](gpr first, gpr usual) {
        const float end = load_float(rdram, usual, at);
        return end + (load_float(rdram, first, at) - end) * apart;
    };
    frame.call(chase_camera_set_distance, camera, between(globals::countdown_first_distance, globals::countdown_race_distance));
    frame.call(chase_camera_set_height, camera, between(globals::countdown_first_height, globals::countdown_race_height));
    frame.call(chase_camera_turn, camera, between(globals::countdown_first_turn, globals::countdown_race_turn));
}

// A replay and the ghost of a time attack keep the gearbox of the setup. A
// single player may have settled it in the options.
void begin_choice(uint8_t* rdram, int32_t player) {
    const gpr car = player_car(rdram, player), choice = ADD32(globals::countdown_gearbox_choices, player * 4);
    if (wdc::netrace::race.active) { // chosen with the car, before the race
        AT_W(choice) = Chosen;
        return;
    }
    if (MEM_W(Car::computer_drives, car) != 0 && MEM_W(RaceSetup::mode, globals::next_race) != target_speed) {
        set_gearbox(rdram, player, Automatic);
        return;
    }
    if (MEM_W(RaceSetup::replay, globals::next_race) != 0 || (MEM_W(RaceSetup::mode, globals::next_race) == time_attack && player == 1)) {
        AT_W(choice) = Chosen;
        set_gearbox(rdram, player, MEM_W(RaceSetup::transmissions + player * 4, globals::next_race) == Manual ? Manual : Automatic);
    } else if (wdc::warp::race_gearbox != wdc::warp::Gearbox::Usual) {
        AT_W(choice) = Chosen;
        set_gearbox(rdram, player, int32_t(wdc::warp::race_gearbox));
    } else if (globals::scene_count(rdram) == 2 && globals::option_gearbox(rdram) != ask) {
        AT_W(choice) = Chosen;
        set_gearbox(rdram, player, globals::option_gearbox(rdram) == always_manual ? Manual : Automatic);
    } else {
        AT_W(choice) = MEM_BU(Car::gearbox_flags, car) & manual_gearbox ? Manual : Automatic;
    }
}
}

// countdown_begin(): begins the start of a race: loads the words, notes each
// player's usual camera and where it comes from, and begins the choice of the
// gearbox with the one the car has. When a race loads.
extern "C" void countdown_begin(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    frame.call(sprite_sheet_load, globals::countdown_words);
    for (int32_t player = 0; player < int32_t(globals::race_human_count(rdram)); ++player) {
        const gpr view = player_view(player);
        const int at = player * 4;
        const float distance = load_float(rdram, view, chase_distance), above = load_float(rdram, view, chase_height);
        store_float(rdram, globals::countdown_race_distance, at, distance);
        store_float(rdram, globals::countdown_race_height, at, above);
        store_float(rdram, globals::countdown_race_turn, at, load_float(rdram, view, chase_turn));
        store_float(rdram, globals::countdown_first_distance, at, distance * nearer);
        store_float(rdram, globals::countdown_first_height, at, above * lower);
        const int slot = wdc::netrace::race.active ? wdc::netrace::race.own * 4 : at;
        store_float(rdram, globals::countdown_first_turn, at, MEM_W(RaceSetup::slots + slot, globals::next_race) & 1 ? -swing : swing);
        begin_choice(rdram, player);
    }
    globals::countdown_seconds_left(rdram) = start_seconds();
    globals::cars_held(rdram) = 1;
    globals::countdown_announced(rdram) = 0;
}

// countdown_sample(): one input sample of the start. Left and right change
// the gearbox and A or Start settles it; the race settles it otherwise. The
// cameras slow down as they come near, with the square of the time left.
extern "C" void countdown_sample(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x50);
    const auto clock = [&] { return globals::countdown_seconds_left(rdram); };
    if (globals::race_held(rdram) != 0 || clock() == 0.0f) return;
    globals::countdown_samples(rdram) = globals::countdown_samples(rdram) + 1;
    advance_clock(rdram);

    for (int32_t view = 0; view < int32_t(globals::scene_count(rdram)); view += 2) {
        const int32_t player = view >> 1;
        const int at = player * 4;
        swing_camera(rdram, frame, player);

        const auto choice = [&]() -> int32_t { return MEM_W(at, globals::countdown_gearbox_choices); };
        if (choice() != Chosen) {
            const gpr pad = address(globals::current_snapshot.address + uint32_t(player) * PadRecord::bytes);
            if (frame.call(input_take_press, pad, start_or_a) != 0) {
                finish_choice(rdram, player);
            } else {
                frame.call(stick_as_dpad, pad);
                if (frame.call(input_take_press, pad, right_or_left) != 0) MEM_W(at, globals::countdown_gearbox_choices) = Automatic + Manual - choice();
            }
        }
        if (clock() < race_word_seconds) {
            globals::cars_held(rdram) = 0;
            finish_choice(rdram, player);
        }
    }
}

// The same for an online race: the clock and the cars' release belong to its
// simulation, the camera to this player's picture.
void wdc::netrace::step_countdown(uint8_t* rdram) {
    if (globals::countdown_seconds_left(rdram) == 0.0f) return;
    advance_clock(rdram);
    if (globals::countdown_seconds_left(rdram) < race_word_seconds) globals::cars_held(rdram) = 0;
}
void wdc::netrace::show_countdown(uint8_t* rdram, const Frame& frame) {
    if (globals::countdown_seconds_left(rdram) != 0.0f) swing_camera(rdram, frame, 0);
}

// countdown_play_sounds(): sounds each word once, while the first scene is drawn.
extern "C" void countdown_play_sounds(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const float clock = globals::countdown_seconds_left(rdram);
    if (clock == 0.0f || globals::active_scene(rdram) != player_view(0)) return;
    for (int seconds = 1; seconds <= 4; ++seconds) {
        if (!(clock < float(seconds))) continue;
        const int32_t word = 5 - seconds;
        if (word == globals::countdown_announced(rdram)) return;
        constexpr int low_byte = 3; // of an s32 entry
        frame.call(sound_queue_one_shot, int(MEM_BU(word * 4 + low_byte, globals::countdown_word_sounds)));
        globals::countdown_announced(rdram) = word;
        return;
    }
}

// countdown_draw(): draws the word in the middle of the active scene, and
// a quarter of its height lower "AT MT" with the chosen one blinking yellow.
// Where the port fills the window with an H-RES picture, it keeps the normal
// layout, which has no Y shift.
extern "C" void countdown_draw(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const auto get = [&](gpr global) -> int32_t { return AT_W(global); };
    const float clock = globals::countdown_seconds_left(rdram);
    if (clock == 0.0f || MEM_W(Scene::secondary, get(globals::active_scene)) != 0) return;
    if (int32_t(MEM_W(Display::full_width, get(globals::display))) > 512) globals::overlay_x_shift(rdram) = 1;
    if (int32_t(MEM_W(Display::full_height, get(globals::display))) > 256) globals::overlay_y_shift(rdram) = !wdc::hud::native_layout(rdram);
    const auto middle = [&](int start, int size, gpr shift) {
        const gpr scene = get(globals::active_scene);
        const int32_t half = int32_t(MEM_W(size, scene)) >> 1;
        return int32_t(uint32_t(MEM_W(start, scene)) + uint32_t(half)) >> (get(shift) & 31);
    };
    const int32_t x = middle(Scene::left, Scene::width, globals::overlay_x_shift);
    int32_t y = middle(Scene::top, Scene::height, globals::overlay_y_shift) - 9;

    const auto draw_word = [&](const Word& word) { frame.call(hud_draw_centered_text, globals::countdown_words, word.glyphs, x, y); };
    if (clock < race_word.before) draw_word(race_word);
    for (const Word& word : numbers)
        if (word.after <= clock && clock < word.before) draw_word(word);

    const gpr scene = get(globals::active_scene);
    const int32_t player = (int32_t(scene) - int32_t(globals::scenes.address)) / int32_t(player_scenes);
    const gpr choice = ADD32(globals::countdown_gearbox_choices, player * 4);
    if (get(choice) != Chosen) {
        y += int32_t(MEM_W(Scene::height, scene)) >> ((get(globals::overlay_y_shift) + 2) & 31);
        const bool lit = (get(globals::countdown_samples) & 3) != 0;
        const auto color = [&](int32_t gearbox) {
            globals::countdown_word_color(rdram) = get(choice) == gearbox && lit ? globals::hud_yellow : globals::hud_white;
        };
        color(Automatic);
        frame.call(hud_draw_text, globals::countdown_words, globals::countdown_automatic, x - get(globals::countdown_automatic_width), y);
        color(Manual);
        frame.call(hud_draw_text, globals::countdown_words, globals::countdown_manual, x, y);
    }
    globals::countdown_word_color(rdram) = int32_t(globals::hud_white);
    frame.call(sprite_end_drawing);
}
