#include "game_career_object.h"
#include "game_screen.h"
#include "race_timebase.h"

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
constexpr gpr results_page = address(0x80092CB0);
constexpr gpr page_shown = address(0x80092C78);   // u8: 0 for the frame in which a page gets its texts
constexpr gpr texts_wanted = address(0x80092C7C); // u8: results_start_page has to set them
constexpr gpr page_updates = address(0x800DF3F0); // s32: how long the page has been there
constexpr gpr scroll = address(0x800DF3E0), wanted_scroll = address(0x800DF3E4); // s32 lines of the picture, for the lists
constexpr int scrolled_down = 10, update_after_scroll = -60;
constexpr gpr question_updates = address(0x80092C88); // s32
constexpr gpr answer = address(0x800DF3E8);           // s32 Answer
enum Answer : int32_t { ViewReplay = 0, Continue = 1 };

// The points page counts the points of the race into the career's, a bit each update.
constexpr gpr counting = address(0x800DF3F4);     // u8
constexpr gpr points_left = address(0x800DF3F8);  // s32[3]: for the place, the pole and the cup
constexpr uint32_t texts = 0x800DED48;
constexpr int place_points = 3, pole_points = 5, career_points = 7, cup_points = 13; // texts, each in its own slot
constexpr gpr zeros[] = {address(0x8009DCA4), address(0x8009DCA8), address(0x8009DCAC)}; // "0", a copy for each use
constexpr gpr number_format = address(0x8009DCB0); // "%d"

constexpr gpr paused = address(wdc::timebase::race_held);       // s32
constexpr gpr race_mode = address(0x800923E4), replaying = address(0x800923E8); // s32, in the race setup
constexpr gpr new_record = address(0x800DF40F);   // u8: the player has to enter a name
constexpr gpr page_after_name = address(0x800990FC); // s32: where the end key of the name entry leads
constexpr int information = 10;                   // race mode: the track and the times to beat, before a round
constexpr gpr race_songs = address(0x80092ED0), next_song = address(0x80092EE4); // s32[5], s32 index
constexpr int song_count = 5;

constexpr gpr load_race = address(0x800369E0), load_menu = address(0x8004E8BC);
constexpr gpr replay_race = address(0x8004C264), finish_round = address(0x8004C2E0); // the next two functions here

// The credits' pages of ten lines, by the first page of each part.
enum Credits : int32_t { Gt2Champion = 0, Staff = 1, Gt1Champion = 8, WorldChampion = 9 };
constexpr gpr credits_part = address(0x80092C60), credits_page = address(0x80092C84); // s32
constexpr gpr credits_ready = address(0x80092C8C); // u8: the ending finds its page already loaded
constexpr int last_gt2_event = 9, last_gt1_event = 19;

int32_t get(uint8_t* rdram, gpr global) { return MEM_W(0, global); }
gpr text(int index) { return address(texts + uint32_t(index) * Menu::label_bytes); }

void open_results(uint8_t* rdram, int32_t page) {
    MEM_W(0, results_page) = page;
    MEM_B(0, page_shown) = 0;
    MEM_B(0, texts_wanted) = 1;
}
void next_results(uint8_t* rdram) {
    MEM_W(0, scroll) = 0;
    MEM_W(0, wanted_scroll) = 0;
    open_results(rdram, get(rdram, results_page) + 1);
}
// The lists start above the picture. The first press only puts them in place.
bool settle_list(uint8_t* rdram) {
    if (get(rdram, scroll) >= 0) return false;
    MEM_W(0, page_updates) = update_after_scroll;
    MEM_W(0, scroll) = scrolled_down;
    MEM_W(0, wanted_scroll) = scrolled_down;
    return true;
}

void count_at_once(uint8_t* rdram, const Frame& frame) {
    for (int i = 0; i < 3; ++i) {
        const gpr driver = frame.call(career_driver, career);
        frame.call(career_driver_add_points, driver, int32_t(MEM_W(i * 4, points_left)));
    }
    MEM_B(0, counting) = 0;
    const auto set = [&](int index, gpr string) { frame.call(text_set_game, text(index), index, string); };
    set(place_points, zeros[0]);
    set(pole_points, zeros[1]);
    set(cup_points, zeros[2]);
    const gpr number = frame.local(0x28);
    frame.call(sdk_sprintf, number, number_format, frame.call(career_driver_points, frame.call(career_driver, career)));
    set(career_points, number);
}

void enter_name(uint8_t* rdram) {
    if (MEM_BU(0, new_record) == 0) return;
    MEM_W(0, page_after_name) = get(rdram, current_page);
    MEM_W(0, current_page) = RecordName;
}
// Files the race and chooses the menu page, or the scene, that comes next.
void file_race(uint8_t* rdram, const Frame& frame) {
    if (frame.call(career_replay_is_loaded, career) != 0) {
        MEM_W(0, current_page) = ReplayList;
        frame.call(career_end_loaded_replay, career);
        return;
    }
    switch (get(rdram, race_mode)) {
    case records::Versus:
        frame.call(career_file_versus_race, career);
        break;
    case records::Championship:
        frame.call(race_exit_scene, finish_round);
        break;
    case records::TimeAttack:
        if (frame.call(career_ghost_is_watched, career) != 0) {
            MEM_W(0, current_page) = GhostPage;
            frame.call(career_end_ghost_replay, career);
        } else {
            frame.call(career_file_time_attack, career);
            enter_name(rdram);
        }
        break;
    case records::Arcade:
        frame.call(career_file_arcade_race, career);
        enter_name(rdram);
        break;
    }
}
}

// race_replay_end_early(): ends a replay early. Opens the question that follows a
// race, or leaves the credits. Not while the race is paused.
extern "C" void race_replay_end_early(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (get(rdram, paused) != 0) return;
    if (get(rdram, race_mode) == records::Credits) {
        frame.call(race_leave);
        return;
    }
    MEM_W(0, results_page) = Question;
    frame.call(results_start_page);
}

// race_replay_start(): starts the replay of the race just run, with the next
// of the five race songs. A scene callback.
extern "C" void race_replay_start(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, replaying) = 1;
    const int32_t song = get(rdram, next_song);
    MEM_W(0, next_song) = song + 1;
    frame.call(music_load_and_start_song, get(rdram, ADD32(race_songs, song * 4)));
    MEM_W(0, next_song) = get(rdram, next_song) % song_count;
    frame.call(frame_callback_set, load_race);
}

// race_continue_after_championship_round(): goes on after a round of a championship. A scene
// callback. The next round starts with its information. The last one leads to
// the menu, or to an ending when the player won the last event of a series:
// the World Driver Champion's needs rank 1 besides GT1.
extern "C" void race_continue_after_championship_round(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const auto event = [&] { return frame.call(career_current_event, career); };
    const auto won = [&](int32_t id) {
        return int32_t(frame.call(career_event_id, event())) == id &&
            MEM_W(records::Result::place, records::result(0)) == 0;
    };
    const auto ending = [&](int32_t part, bool champion) {
        frame.call(career_setup_win_sequence, career, champion);
        MEM_W(0, credits_page) = part;
        MEM_W(0, credits_part) = part;
    };
    const auto show_credits = [&] {
        MEM_B(0, page_shown) = 1;
        MEM_W(0, page_updates) = 0;
        frame.call(credits_load_page);
        frame.call(career_count_finished_event, career);
        frame.call(frame_callback_set, load_race);
    };

    MEM_W(records::RaceSetup::transmissions, records::saved_race) = MEM_W(records::RaceSetup::transmissions, records::next_race);
    frame.call(sdk_rmonPrintf_empty, address(0x8009DC74), // "!!!!!!!!!!!!!raceType in raceInitSave is %d\n"
        int32_t(MEM_W(records::RaceSetup::mode, records::saved_race)));
    if (frame.call(career_event_is_last_round, event()) == 0) {
        MEM_W(0, current_page) = EventPage;
        frame.call(career_file_championship_race, career);
        frame.call(career_setup_championship_race, career, information);
        frame.call(frame_callback_set, load_race);
        return;
    }
    if (won(last_gt2_event)) {
        MEM_W(0, current_page) = TeamMessage;
        ending(Gt2Champion, false);
        show_credits();
        MEM_B(0, credits_ready) = 1;
        return;
    }
    if (won(last_gt1_event)) {
        MEM_W(0, current_page) = TeamMessage;
        if (int32_t(frame.call(career_driver_rank_from_points, frame.call(career_driver, career))) == 1) {
            ending(WorldChampion, true);
        } else {
            ending(Gt1Champion, false);
            MEM_B(0, credits_ready) = 1;
        }
        show_credits();
        return;
    }
    frame.call(career_count_finished_event, career);
    MEM_W(0, current_page) = EventWon;
    frame.call(frame_callback_set, load_menu);
}

// results_go_to_next_page(): A on a page of results, or the end of its time. Goes on
// to the next page, but first puts a list in place or finishes counting the
// points. A versus race and a time attack have only the first two pages,
// qualifying and an arcade race three. On the question it takes the answer.
extern "C" void results_go_to_next_page(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const auto mode_is = [&](int32_t first, int32_t second) {
        return get(rdram, race_mode) == first || get(rdram, race_mode) == second;
    };
    MEM_W(0, page_updates) = 0;
    switch (get(rdram, results_page)) {
    case TimesPage:
        if (!mode_is(records::TimeAttack, records::Versus)) break;
        open_results(rdram, Question);
        return;
    case RaceList:
        if (settle_list(rdram)) return;
        if (!mode_is(records::Qualifying, records::Arcade)) break;
        MEM_W(0, scroll) = 0;
        MEM_W(0, wanted_scroll) = 0;
        open_results(rdram, Question);
        return;
    case RacePoints: case Standings:
        if (settle_list(rdram)) return;
        break;
    case PointsPage:
        if (MEM_BU(0, counting) == 0) break;
        count_at_once(rdram, frame);
        return;
    case Question:
        MEM_W(0, question_updates) = 0;
        if (get(rdram, answer) == ViewReplay) frame.call(race_exit_scene, replay_race);
        else if (get(rdram, answer) == Continue) file_race(rdram, frame);
        frame.call(race_leave);
        break;
    }
    next_results(rdram);
}
