#include "game_menu.h"
#include "game_race_config.h"
#include "game_netplay.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"

extern "C" {
void input_hide_held_actions(uint8_t*, recomp_context*); // pad, buttons: consume
void stick_as_dpad(uint8_t*, recomp_context*); // pad: read the stick as buttons
void input_take_press(uint8_t*, recomp_context*); // pad, buttons: pressed now
void race_exit_scene(uint8_t*, recomp_context*); // scene function: set the next one
void race_leave(uint8_t*, recomp_context*); // leaves the scene
void sound_effect_play(uint8_t*, recomp_context*); // channel, sample, volume, pitch: play
void pause_or_resume_race(uint8_t*, recomp_context*); // player: pauses or resumes
void pause_menu_set_texts(uint8_t*, recomp_context*); // sets the texts
void pause_ask_before_leaving(uint8_t*, recomp_context*); // asks to confirm leaving
void pause_menu_change_setting(uint8_t*, recomp_context*); // down: changes the selected setting
void text_set_game(uint8_t*, recomp_context*); // text, slot, string: set
void career_leave_time_attack(uint8_t*, recomp_context*); // career: leaves a time attack
void career_leave_arcade_race(uint8_t*, recomp_context*); // career: leaves an arcade race
void career_leave_versus_race(uint8_t*, recomp_context*); // career: leaves a versus race
void career_retire_from_event(uint8_t*, recomp_context*); // career: retires
void career_set_restarts(uint8_t*, recomp_context*); // career, credits: set
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// The race's pause menu, on the game thread: pause_menu_set_texts() sets its texts
// and pause_menu_handle_input() handles the players' pads. Lines 0 to 5 are resume,
// restart, the volumes, the resolution and leaving; 6 to 9 are the values
// beside lines 1 to 4; 10 and 11 answer the question before leaving.
namespace {
using namespace wdc::menu;
using layout::Options;
using layout::PadRecord;

constexpr gpr race_loader = address(entry::race_load), menu_loader = address(entry::menu_open);
constexpr int text_count = 14, first_value = 6, first_answer = 10;
constexpr int restart = 1, leave = 5;
constexpr int accept = 0x10, start = 0x4000;
constexpr int next_sound = 0x3E, leave_sound = 0x3D, refused_sound = 0x3F;
constexpr Color gold{0xFF, 0x9C, 0x19}, silver{0xC8, 0xC8, 0xC8};

struct Pause {
    uint8_t* rdram;
    const Frame& frame;

    int32_t get(gpr global) const { return AT_W(global); }
    bool flag(gpr global) const { return AT_BU(global) != 0; }
    static gpr text(int32_t index) { return ADD32(globals::pause_texts, uint32_t(index) * Menu::label_bytes); }
    void grey() const { for (int i = 0; i < text_count; ++i) color(frame, text(i), silver); }
    void sound(int id) const { frame.call(sound_effect_play, 6, id, 0x4000, 0x20000); }
    int32_t credits() const { return int32_t(frame.call(career_restarts_left, globals::career)); }

    // Without a restart: practice, qualifying and test drives, and any menu that
    // has fewer lines.
    bool skips_restart() const {
        const int32_t race = get(globals::next_race_kind);
        return get(globals::pause_line_count) < 6 || race == 0 || race == 1 || race == 8 || race == 9;
    }
    bool offers_restart() const {
        const int32_t race = get(globals::next_race_kind);
        return race >= 2 && race <= 5 && get(globals::race_leaving) == 0 && get(globals::race_results_ready) == 0 && get(globals::replay_activity) != 2;
    }
    void light() const {
        const int32_t line = get(globals::pause_selected);
        color(frame, text(line), gold);
        if (get(globals::pause_selected) != 0 && get(globals::pause_selected) != leave) color(frame, text(get(globals::pause_selected) + first_value - 1), gold);
    }
    void next() const {
        sound(next_sound);
        if (flag(globals::pause_confirming)) return;
        grey();
        globals::pause_selected(rdram) = get(globals::pause_selected) + 1;
        if (skips_restart() && get(globals::pause_selected) == restart) globals::pause_selected(rdram) = get(globals::pause_selected) + 1;
        globals::pause_selected(rdram) = get(globals::pause_selected) % get(globals::pause_line_count);
        light();
    }
    void previous() const {
        sound(next_sound);
        if (flag(globals::pause_confirming)) return;
        grey();
        globals::pause_selected(rdram) = (get(globals::pause_selected) + get(globals::pause_line_count) - 1) % get(globals::pause_line_count);
        if (skips_restart() && get(globals::pause_selected) == restart) globals::pause_selected(rdram) = get(globals::pause_selected) - 1;
        light();
    }
    void sideways(gpr pad, int button) const {
        const int32_t held = MEM_W(PadRecord::actions, pad);
        if ((held & button) == 0 || (held & 0xA) != 0) return;
        frame.call(input_hide_held_actions, pad, button);
        if (!flag(globals::pause_confirming)) {
            frame.call(pause_menu_change_setting, button == 4);
            return;
        }
        grey();
        globals::pause_selected(rdram) = (get(globals::pause_selected) + 1) % 2;
        color(frame, text(get(globals::pause_selected) + first_answer), gold);
    }
    void go_to(gpr loader) const {
        frame.call(race_exit_scene, loader);
        frame.call(race_leave);
    }
    void restart_race() const {
        if (get(globals::next_race_kind) == 2) {
            // A championship race costs a restart credit, unless they are
            // infinite. The setting is read once: the options screen can change
            // it from another thread, and an empty balance must not be charged.
            const bool infinite = wdc::cheats::enabled(wdc::cheats::Cheat::InfiniteRestarts);
            const int32_t available = credits();
            if (!infinite && available <= 0) return sound(refused_sound);
            const int32_t balance = credits();
            frame.call(career_set_restarts, globals::career, infinite ? balance : balance - 1);
        }
        go_to(race_loader);
    }
    void leave_race(int32_t player) const {
        switch (get(globals::next_race_kind)) {
        case 2: frame.call(career_retire_from_event, globals::career); break;
        case 3: frame.call(career_leave_arcade_race, globals::career); break;
        case 4: frame.call(career_leave_versus_race, globals::career); break;
        case 5: frame.call(career_leave_time_attack, globals::career); break;
        }
        frame.call(pause_or_resume_race, player);
        globals::race_results_first_place(rdram) = 1;
        sound(leave_sound);
        go_to(menu_loader);
    }
    // Returns false when the race resumes.
    bool choose(gpr pad, int32_t player) const {
        switch (get(globals::pause_selected)) {
        case 0:
            if (!flag(globals::pause_confirming)) {
                frame.call(pause_or_resume_race, player);
                if (get(globals::next_race_is_replay) != 0) frame.call(input_hide_held_actions, pad, accept);
                return false;
            }
            frame.call(pause_menu_set_texts);
            break;
        case 1:
            if (flag(globals::pause_confirming)) leave_race(player);
            else restart_race();
            break;
        case leave:
            if (!flag(globals::pause_confirming)) frame.call(pause_ask_before_leaving);
            break;
        }
        frame.call(input_hide_held_actions, pad, accept);
        return true;
    }
};
}

extern "C" void pause_menu_set_texts(uint8_t* rdram, recomp_context* ctx) {
    // "resume", "restart race", "music volume", "sfx volume", "resolution"
    static constexpr uint32_t lines[] = {rom_text::resume.address, rom_text::restart_race.address, rom_text::music_volume.address, rom_text::sfx_volume.address, rom_text::resolution.address};
    // By race kind: "exit practice", "exit qualify", "retire", "exit arcade race",
    // "exit versus", "exit time attack", "exit ghost", "exit training",
    // "exit practice" and "exit test drive"
    static constexpr uint32_t leaving[] = {rom_text::exit_practice.address, rom_text::exit_qualify.address, rom_text::retire.address, rom_text::exit_arcade_race.address, rom_text::exit_versus.address,
        rom_text::exit_time_attack.address, rom_text::exit_ghost.address, rom_text::exit_training.address, rom_text::exit_practice.address, rom_text::exit_test_drive.address};
    const Frame frame(rdram, ctx, 0x30);
    const Pause pause{rdram, frame};
    const gpr line = frame.local(0x28);
    const auto set = [&](int index, gpr string) { frame.call(text_set_game, Pause::text(index), index, string); };
    const auto set_number = [&](int index, gpr format, int32_t value) {
        frame.call(sdk_sprintf, line, format, value);
        set(index, line);
    };
    globals::pause_confirming(rdram) = 0;
    globals::pause_selected(rdram) = 0;
    for (int i = 0; i < 5; ++i) set(i, address(lines[i]));
    if (const uint32_t race = pause.get(globals::next_race_kind); race < std::size(leaving)) set(leave, address(leaving[race]));
    if (pause.get(globals::next_race_kind) == 2) set_number(6, rom_text::number_format_8, int32_t(wdc::cheats::restart_count(pause.credits())));
    else set(6, rom_text::space_4);
    set_number(7, rom_text::number_format_9, MEM_W(Options::music_volume, globals::options));
    set_number(8, rom_text::number_format_10, MEM_W(Options::effects_volume, globals::options));
    set(9, pause.get(globals::high_resolution) != 0 ? rom_text::hi_res_2 : rom_text::norm_2);
    pause.grey();
    color(frame, Pause::text(0), gold);
}

extern "C" void pause_menu_handle_input(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    const Pause pause{rdram, frame};
    const bool restart_asked = wdc::race_config::take_restart_request();
    if (wdc::netrace::race.active) return; // it goes on for the others: src/game_netplay.cpp has its own menu
    if (const int32_t race = pause.get(globals::next_race_kind); race >= 0x11 && race <= 0x13) return; // a demo
    // As the pause menu's own line, for a race that has one and is still going.
    if (restart_asked && pause.offers_restart()) return pause.restart_race();
    for (int32_t player = 0; player < pause.get(globals::race_human_count); ++player) {
        if (pause.get(globals::pause_only_player) != -1 && pause.get(globals::pause_only_player) != player) continue;
        const gpr pad = address(globals::current_snapshot.address + uint32_t(player) * PadRecord::bytes);
        const auto pressed = [&](int buttons) { return frame.call(input_take_press, pad, buttons) != 0; };
        if (pressed(start) && pause.get(globals::results_page) == 0) {
            if (pause.get(globals::next_race_kind) != 4 && player > 0) return;
            frame.call(pause_or_resume_race, player);
        }
        if (pause.get(globals::race_held) == 0) continue;
        frame.call(stick_as_dpad, pad);
        if ((MEM_W(PadRecord::actions, pad) & accept) != 0 && !pause.choose(pad, player)) return;
        pause.sideways(pad, 4);
        pause.sideways(pad, 1);
        if (pressed(0x800)) frame.call(pause_menu_change_setting, 1);
        if (pressed(0x200)) globals::pause_z_pressed(rdram) = 1;
        if (pressed(2)) pause.next();
        if (pressed(8)) pause.previous();
    }
}
