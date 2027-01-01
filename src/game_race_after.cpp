#include "game_save_hooks.h"
#include "game_career_object.h"
#include "game_screen.h"
#include "race_timebase.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void frame_callback_set(uint8_t*, recomp_context*); // function: the frame loop calls it from the next frame on
void race_exit_scene(uint8_t*, recomp_context*); // callback: scene when this one ends
void race_leave(uint8_t*, recomp_context*); // leaves the race, fading out
void music_load_and_start_song(uint8_t*, recomp_context*); // song: load, start and wait meanwhile
void credits_load_page(uint8_t*, recomp_context*); // shows the next page of the credits, or leaves after the last
void results_start_page(uint8_t*, recomp_context*); // sets the texts of the results page
void text_set_game(uint8_t*, recomp_context*); // text, slot, string: set in the Game font
void career_driver_points(uint8_t*, recomp_context*); // driver: career points
void career_driver_add_points(uint8_t*, recomp_context*); // driver, points: add
void career_driver_rank_from_points(uint8_t*, recomp_context*); // driver: rank, 30 down to 1
void career_event_id(uint8_t*, recomp_context*); // event: id
void career_event_is_last_round(uint8_t*, recomp_context*); // event: whether the current round is the last
void career_count_finished_event(uint8_t*, recomp_context*); // career: counts a finished event and gives its rewards
void career_file_championship_race(uint8_t*, recomp_context*); // career: stores the results and moves on to the next round
void career_file_time_attack(uint8_t*, recomp_context*); // career: keeps a new best lap's ghost after a time attack
void career_file_versus_race(uint8_t*, recomp_context*); // career: counts a versus race for its winner
void career_file_arcade_race(uint8_t*, recomp_context*); // career: gives the prize of an arcade race
void career_driver(uint8_t*, recomp_context*); // career: its driver
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_setup_championship_race(uint8_t*, recomp_context*); // career, mode: set up the next championship race
void career_ghost_is_watched(uint8_t*, recomp_context*); // career: whether a ghost was shown as a replay
void career_end_ghost_replay(uint8_t*, recomp_context*); // career: forgets that
void career_replay_is_loaded(uint8_t*, recomp_context*); // career: whether it plays a loaded replay
void career_end_loaded_replay(uint8_t*, recomp_context*); // career: forgets that
void career_setup_win_sequence(uint8_t*, recomp_context*); // career, GT1 with the first rank: set up an ending
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value...: sprintf
}

// What follows a race: the pages of results, the question after them and the
// way to the next scene. src/game_race_text.cpp draws the pages, and
// results_step_page turns them by itself after a while. Game thread.
namespace {
using namespace wdc::screen;
namespace records = wdc::career;

// s32: 0 before the end of the race.
enum ResultsPage : int32_t {
    NoPage, PlacePage, TimesPage, RaceList, RacePoints, Standings, PointsPage, RankPage, Question,
};
constexpr int scrolled_down = 10, update_after_scroll = -60;
enum Answer : int32_t { ViewReplay = 0, Continue = 1 };

// The points page counts the points of the race into the career's, a bit each update.
constexpr int place_points = 3, pole_points = 5, career_points = 7, cup_points = 13; // texts, each in its own slot
constexpr gpr zeros[] = {rom_text::text_0_2, rom_text::text_0_3, rom_text::text_0_4}; // "0", a copy for each use

constexpr int information = 10;                   // race mode: the track and the times to beat, before a round
constexpr int song_count = 5;

constexpr gpr load_race = address(entry::race_load), load_menu = address(entry::menu_open);
constexpr gpr replay_race = address(entry::race_replay_start), finish_round = address(entry::race_continue_after_championship_round); // the next two functions here

// The credits' pages of ten lines, by the first page of each part.
enum Credits : int32_t { Gt2Champion = 0, Staff = 1, Gt1Champion = 8, WorldChampion = 9 };
constexpr int last_gt2_event = 9, last_gt1_event = 19;

int32_t get(uint8_t* rdram, gpr global) { return AT_W(global); }
gpr text(int index) { return address(globals::results_texts.address + uint32_t(index) * Menu::label_bytes); }

void open_results(uint8_t* rdram, int32_t page) {
    globals::results_page(rdram) = page;
    globals::results_page_shown(rdram) = 0;
    globals::results_texts_wanted(rdram) = 1;
}
void next_results(uint8_t* rdram) {
    globals::results_scroll(rdram) = 0;
    globals::results_wanted_scroll(rdram) = 0;
    open_results(rdram, get(rdram, globals::results_page) + 1);
}
// The lists start above the picture. The first press only puts them in place.
bool settle_list(uint8_t* rdram) {
    if (get(rdram, globals::results_scroll) >= 0) return false;
    globals::results_page_updates(rdram) = update_after_scroll;
    globals::results_scroll(rdram) = scrolled_down;
    globals::results_wanted_scroll(rdram) = scrolled_down;
    return true;
}

void count_at_once(uint8_t* rdram, const Frame& frame) {
    for (int i = 0; i < 3; ++i) {
        const gpr driver = frame.call(career_driver, globals::career);
        frame.call(career_driver_add_points, driver, int32_t(MEM_W(i * 4, globals::results_points_left)));
    }
    globals::results_counting(rdram) = 0;
    const auto set = [&](int index, gpr string) { frame.call(text_set_game, text(index), index, string); };
    set(place_points, zeros[0]);
    set(pole_points, zeros[1]);
    set(cup_points, zeros[2]);
    const gpr number = frame.local(0x28);
    frame.call(sdk_sprintf, number, rom_text::number_format_23, frame.call(career_driver_points, frame.call(career_driver, globals::career)));
    set(career_points, number);
}

void enter_name(uint8_t* rdram) {
    if (globals::record_name_wanted(rdram) == 0) return;
    globals::name_entry_next_page(rdram) = get(rdram, globals::menu_page);
    globals::menu_page(rdram) = RecordName;
}
// Files the race and chooses the menu page, or the scene, that comes next.
void file_race(uint8_t* rdram, const Frame& frame) {
    if (frame.call(career_replay_is_loaded, globals::career) != 0) {
        globals::menu_page(rdram) = ReplayList;
        frame.call(career_end_loaded_replay, globals::career);
        return;
    }
    switch (get(rdram, globals::next_race_kind)) {
    case records::Versus:
        frame.call(career_file_versus_race, globals::career);
        wdc::saves::hooks::call(wdc::saves::hooks::race_driven, rdram, frame);
        break;
    case records::Championship:
        frame.call(race_exit_scene, finish_round);
        break;
    case records::TimeAttack:
        if (frame.call(career_ghost_is_watched, globals::career) != 0) {
            globals::menu_page(rdram) = GhostPage;
            frame.call(career_end_ghost_replay, globals::career);
        } else {
            frame.call(career_file_time_attack, globals::career);
            wdc::saves::hooks::call(wdc::saves::hooks::race_driven, rdram, frame);
            enter_name(rdram);
        }
        break;
    case records::Arcade:
        frame.call(career_file_arcade_race, globals::career);
        wdc::saves::hooks::call(wdc::saves::hooks::race_driven, rdram, frame);
        enter_name(rdram);
        break;
    }
    if (get(rdram, globals::next_race_kind) != records::Championship) wdc::saves::hooks::call(wdc::saves::hooks::race_filed, rdram, frame);
}
}

// race_replay_end_early(): ends a replay early. Opens the question that follows a
// race, or leaves the credits. Not while the race is paused.
extern "C" void race_replay_end_early(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (get(rdram, globals::race_held) != 0) return;
    if (get(rdram, globals::next_race_kind) == records::Credits) {
        frame.call(race_leave);
        return;
    }
    globals::results_page(rdram) = Question;
    frame.call(results_start_page);
}

// race_replay_start(): starts the replay of the race just run, with the next
// of the five race songs. A scene callback.
extern "C" void race_replay_start(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    globals::next_race_is_replay(rdram) = 1;
    const int32_t song = get(rdram, globals::race_next_song);
    globals::race_next_song(rdram) = song + 1;
    frame.call(music_load_and_start_song, get(rdram, ADD32(globals::race_song_order, song * 4)));
    globals::race_next_song(rdram) = get(rdram, globals::race_next_song) % song_count;
    frame.call(frame_callback_set, load_race);
}

// race_continue_after_championship_round(): goes on after a round of a championship. A scene
// callback. The next round starts with its information. The last one leads to
// the menu, or to an ending when the player won the last event of a series:
// the World Driver Champion's needs rank 1 besides GT1.
extern "C" void race_continue_after_championship_round(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const struct Saved { // once the race is filed, whichever way this goes on
        uint8_t* rdram;
        const Frame& frame;
        ~Saved() { wdc::saves::hooks::call(wdc::saves::hooks::race_filed, rdram, frame); }
    } saved{rdram, frame};
    const auto event = [&] { return frame.call(career_current_event, globals::career); };
    const auto won = [&](int32_t id) {
        return int32_t(frame.call(career_event_id, event())) == id &&
            MEM_W(records::Result::place, records::result(0)) == 0;
    };
    const auto ending = [&](int32_t part, bool champion) {
        frame.call(career_setup_win_sequence, globals::career, champion);
        globals::credits_page(rdram) = part;
        globals::credits_first(rdram) = part;
    };
    const auto show_credits = [&] {
        globals::results_page_shown(rdram) = 1;
        globals::results_page_updates(rdram) = 0;
        frame.call(credits_load_page);
        frame.call(career_count_finished_event, globals::career);
        frame.call(frame_callback_set, load_race);
    };

    MEM_W(records::RaceSetup::transmissions, globals::saved_race) = MEM_W(records::RaceSetup::transmissions, globals::next_race);
    frame.call(sdk_rmonPrintf_empty, rom_text::racetype_in_raceinitsave_is_number, // "!!!!!!!!!!!!!raceType in raceInitSave is %d\n"
        int32_t(MEM_W(records::RaceSetup::mode, globals::saved_race)));
    if (frame.call(career_event_is_last_round, event()) == 0) {
        globals::menu_page(rdram) = EventPage;
        frame.call(career_file_championship_race, globals::career);
        frame.call(career_setup_championship_race, globals::career, information);
        frame.call(frame_callback_set, load_race);
        return;
    }
    if (won(last_gt2_event)) {
        globals::menu_page(rdram) = TeamMessage;
        ending(Gt2Champion, false);
        show_credits();
        globals::credits_ready(rdram) = 1;
        return;
    }
    if (won(last_gt1_event)) {
        globals::menu_page(rdram) = TeamMessage;
        if (int32_t(frame.call(career_driver_rank_from_points, frame.call(career_driver, globals::career))) == 1) {
            ending(WorldChampion, true);
        } else {
            ending(Gt1Champion, false);
            globals::credits_ready(rdram) = 1;
        }
        show_credits();
        return;
    }
    frame.call(career_count_finished_event, globals::career);
    globals::menu_page(rdram) = EventWon;
    frame.call(frame_callback_set, load_menu);
}

// results_go_to_next_page(): A on a page of results, or the end of its time. Goes on
// to the next page, but first puts a list in place or finishes counting the
// points. A versus race and a time attack have only the first two pages,
// qualifying and an arcade race three. On the question it takes the answer.
extern "C" void results_go_to_next_page(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const auto mode_is = [&](int32_t first, int32_t second) {
        return get(rdram, globals::next_race_kind) == first || get(rdram, globals::next_race_kind) == second;
    };
    globals::results_page_updates(rdram) = 0;
    switch (get(rdram, globals::results_page)) {
    case TimesPage:
        if (!mode_is(records::TimeAttack, records::Versus)) break;
        open_results(rdram, Question);
        return;
    case RaceList:
        if (settle_list(rdram)) return;
        if (!mode_is(records::Qualifying, records::Arcade)) break;
        globals::results_scroll(rdram) = 0;
        globals::results_wanted_scroll(rdram) = 0;
        open_results(rdram, Question);
        return;
    case RacePoints: case Standings:
        if (settle_list(rdram)) return;
        break;
    case PointsPage:
        if (globals::results_counting(rdram) == 0) break;
        count_at_once(rdram, frame);
        return;
    case Question:
        globals::results_question_updates(rdram) = 0;
        if (get(rdram, globals::results_answer) == ViewReplay) frame.call(race_exit_scene, replay_race);
        else if (get(rdram, globals::results_answer) == Continue) file_race(rdram, frame);
        frame.call(race_leave);
        break;
    }
    next_results(rdram);
}
