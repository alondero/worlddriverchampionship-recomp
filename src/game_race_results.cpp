#include "game_race_results.h"
#include "race_timebase.h"

extern "C" {
void stick_as_dpad(uint8_t*, recomp_context*); // record: lets the stick act as the D-Pad, for the menus
void input_take_press(uint8_t*, recomp_context*); // record, actions: takes the presses among these, returns them
void sound_take_music_channels(uint8_t*, recomp_context*); // music off, its channels go to the sound effects
void sound_return_music_channels(uint8_t*, recomp_context*); // gives the channels back to the music
void music_request_song(uint8_t*, recomp_context*); // song: has it loaded
void music_start_when_loaded(uint8_t*, recomp_context*); // starts the song once it is loaded, returns whether it did
void results_fade_to_song(uint8_t*, recomp_context*); // song: fades to it
void credits_load_page(uint8_t*, recomp_context*); // loads the next page of the credits
void results_step_page(uint8_t*, recomp_context*); // one step of the page of results
void results_start_page(uint8_t*, recomp_context*); // sets the texts of the current page of results
void results_page_two_player_race(uint8_t*, recomp_context*); // sets the times of a race of two players
void results_page_player_times(uint8_t*, recomp_context*); // sets the player's times
void results_page_race_results(uint8_t*, recomp_context*); // sets the list of race results
void results_page_race_points(uint8_t*, recomp_context*); // sets the list of race points
void results_page_event_standings(uint8_t*, recomp_context*); // sets the event standings
void results_page_career_points(uint8_t*, recomp_context*); // sets the career points
void results_page_new_rank(uint8_t*, recomp_context*); // sets the texts for a new rank
void results_count_career_points_step(uint8_t*, recomp_context*); // counts one step of the career points
void results_go_to_next_page(uint8_t*, recomp_context*); // accept: ends the page, or takes the answer
void career_car_model(uint8_t*, recomp_context*); // car record: model
void career_driver_points(uint8_t*, recomp_context*); // driver record: career points
void career_driver_add_points(uint8_t*, recomp_context*); // driver record, points: adds career points
void career_driver_rank_from_points(uint8_t*, recomp_context*); // driver record: rank from the career points, 1 is best
void career_driver_store_rank(uint8_t*, recomp_context*); // driver record: stores the current rank in it
void career_event_is_last_round(uint8_t*, recomp_context*); // event: whether the current round is the last
void career_file_qualifying(uint8_t*, recomp_context*); // career: files the qualifying lap, which sets the grid
void career_driver(uint8_t*, recomp_context*); // career: driver record
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_grid_car(uint8_t*, recomp_context*); // career, place on the grid from 0: car record
void career_add_points_and_sort(uint8_t*, recomp_context*); // career: adds the race points and sorts the standings
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The pages of results: which one shows, for how long, its music, and the
// buttons. A page ends by itself after a time, except the question at the end.
namespace {
using namespace wdc::race_texts;

constexpr gpr blur = address(0x8007E0AC); // u32, how much of the last picture stays; 0 in a race, unless a cheat sets it
constexpr gpr human_pads = address(wdc::timebase::current_snapshot); // controller records
constexpr int pad_bytes = wdc::timebase::record_bytes;
constexpr gpr players = address(0x80080D94), car_count = address(0x80092364); // s32
constexpr int down = 2, up = 8, accept = 0x10, back = 0x20; // actions

// The change of songs: the old one fades for nine frames, then the new one
// loads, starts and plays for a while.
constexpr gpr fade_frames = address(0x80092C68), fading = address(0x80092C70);   // s32, u8
constexpr gpr loading = address(0x80092C6C), song = address(0x80092C74);         // u8, s32
constexpr gpr song_frames = address(0x80092C64);                                 // s32
constexpr gpr music_volume = address(0x800927A4), music_setting = address(0x80099970); // s32: 0 to 64, 0 to 9
constexpr gpr race_songs = address(0x80092ED0), next_race_song = address(0x80092EE4);  // s32[5], s32
constexpr int race_song_count = 5, volume_step = 7, middle_volume = 35;
constexpr int silent_frames = 4, last_fade_frame = 9;

// How many frames a result's song plays before race songs follow.
int song_length(int32_t number) {
    switch (number) {
    case FirstPlaceSong: return 932;
    case FinishSong: return 1021;
    case LastPlaceSong: return 991;
    case RankSong: return 71;
    }
    return 0;
}

constexpr gpr pending_sound = address(0x8007E868); // s16, played with the next frame
constexpr int count_sound = 0x40;
constexpr int answers = 2;

void open_page(uint8_t* rdram, int32_t page) {
    MEM_W(0, results_page) = page;
    MEM_B(0, page_shown) = 0;
    MEM_B(0, texts_wanted) = 1;
}

void step_song(const Texts& texts) {
    uint8_t* const rdram = texts.rdram;
    const Frame& frame = texts.frame;
    if (MEM_BU(0, fading) != 0) {
        MEM_W(0, music_volume) = texts.get(fade_frames) >= silent_frames ? 0 : texts.get(music_volume) >> 1;
        if (texts.get(fade_frames) >= last_fade_frame) {
            MEM_B(0, fading) = 0;
            // The credits have music even when the setting is 0.
            const bool music_on = texts.get(music_setting) != 0;
            if (music_on || texts.get(song) == CreditsSong) {
                if (!music_on) frame.call(sound_return_music_channels);
                MEM_B(0, loading) = 1;
                frame.call(music_request_song, texts.get(song));
                constexpr gpr messages[] = {address(0x8009D8A0), address(0x8009D88C)}; // both "Loading music %d\n"
                frame.call(sdk_rmonPrintf_empty, messages[music_on], texts.get(song));
            } else {
                frame.call(sound_take_music_channels);
            }
        }
        MEM_W(0, fade_frames) = texts.get(fade_frames) + 1;
    }
    if (MEM_BU(0, loading) != 0 && frame.call(music_start_when_loaded) != 0) {
        MEM_W(0, music_volume) = texts.get(music_setting) * volume_step;
        MEM_B(0, loading) = 0;
        MEM_W(0, song_frames) = 0;
        if (texts.get(song) == CreditsSong && texts.get(music_setting) == 0) MEM_W(0, music_volume) = middle_volume;
    }
    if (MEM_BU(0, fading) != 0 || MEM_BU(0, loading) != 0) return;
    const int length = song_length(texts.get(song));
    if (length == 0) return;
    MEM_W(0, song_frames) = texts.get(song_frames) + 1;
    if (texts.get(song_frames) < length) return;
    const int32_t next = texts.get(next_race_song);
    wdc_require_guest_index(next, race_song_count);
    MEM_W(0, next_race_song) = next + 1;
    frame.call(results_fade_to_song, int32_t(MEM_W(next * 4, race_songs)));
    MEM_W(0, next_race_song) = texts.get(next_race_song) % race_song_count;
}

void choose(const Texts& texts, uint32_t message, int step) {
    uint8_t* const rdram = texts.rdram;
    texts.frame.call(sdk_rmonPrintf_empty, address(message), texts.get(chosen));
    texts.color(Texts::text(texts.get(chosen)), silver);
    const int32_t next = texts.get(chosen) + step;
    const bool past = step > 0 ? next >= answers : next < 0;
    MEM_W(0, chosen) = past ? next - step * answers : next;
    texts.color(Texts::text(texts.get(chosen)), gold);
}
}

// results_handle_buttons(): the buttons of every player on the pages of results. A
// ends a page or takes the answer, B closes the question over a replay, and up
// and down choose. Then one step of the page. Not in the scenes without a
// player.
extern "C" void results_handle_buttons(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Texts texts{rdram, frame};
    if (texts.mode_is(introduction, demo, last_demo) || texts.get(results_page) == NoPage) return;
    for (int32_t player = 0; player < texts.get(players); ++player) {
        const gpr pad = ADD32(human_pads, player * pad_bytes);
        const auto pressed = [&](int action) { return frame.call(input_take_press, pad, action) != 0; };
        frame.call(stick_as_dpad, pad);
        if (pressed(accept)) frame.call(results_go_to_next_page);
        if (pressed(back) && texts.get(replay) != 0 && texts.get(results_page) == QuestionPage)
            MEM_W(0, results_page) = NoPage;
        // Both "menu selected is %d\n".
        if (pressed(down) && texts.get(results_page) == QuestionPage) choose(texts, 0x8009D85C, 1);
        if (pressed(up) && texts.get(results_page) == QuestionPage) choose(texts, 0x8009D874, -1);
    }
    frame.call(results_step_page);
}

// results_fade_to_song(song): fades the music out and then starts this song.
extern "C" void results_fade_to_song(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, fade_frames) = 0;
    MEM_B(0, fading) = 1;
    MEM_W(0, song) = ctx->r4;
}

// results_update_at_frame_start(): at the start of every race frame. Steps the music of the
// results, the endings and the event information. While pictures blur into
// each other, as in the credits, it turns the credits' pages, 240 frames each
// and 120 blank before the next. Otherwise it sets the texts of a new page of
// results.
extern "C" void results_update_at_frame_start(uint8_t* rdram, recomp_context* ctx) {
    using enum wdc::career::RaceMode;
    const Frame frame(rdram, ctx, 0x28);
    const Texts texts{rdram, frame};
    if (texts.get(results_page) != NoPage || texts.mode_is(Gt2Ending, Gt1Ending, event_information)) step_song(texts);
    if (texts.get(blur) != 0) {
        if (!texts.mode_is(Credits, Gt2Ending, Gt1Ending)) return;
        MEM_W(0, page_frames) = texts.get(page_frames) + 1;
        const bool shown = MEM_BU(0, page_shown) != 0;
        if (texts.get(page_frames) <= (shown ? 240 : 120)) return;
        MEM_B(0, page_shown) = !shown;
        MEM_W(0, page_frames) = 0;
        if (!shown) frame.call(credits_load_page);
        return;
    }
    if (texts.get(results_page) != NoPage && MEM_BU(0, texts_wanted) != 0) {
        frame.call(results_start_page);
        MEM_B(0, texts_wanted) = 0;
    }
}

// results_step_page(): one step of the page of results, which may end it. A
// list first shows its last places. After 60 frames it scrolls down to the
// first ones, and 120 frames later it ends. The times page of a time attack or
// a race of two players goes straight to the question, and so does the list of
// a qualifying or arcade race.
extern "C" void results_step_page(uint8_t* rdram, recomp_context* ctx) {
    using enum wdc::career::RaceMode;
    constexpr int list_frames = 60, scroll_step = 2, away = -60, in_place = 10;
    const Frame frame(rdram, ctx, 0x28);
    const Texts texts{rdram, frame};
    const int32_t page = texts.get(results_page);
    const auto waited = [&](int frames) {
        MEM_W(0, page_frames) = texts.get(page_frames) + 1;
        return texts.get(page_frames) >= frames;
    };
    switch (page) {
    case PlacePage:
        if (waited(60)) open_page(rdram, page + 1);
        break;
    case TimesPage:
        if (waited(240)) open_page(rdram, texts.mode_is(TimeAttack, Versus) ? int32_t(QuestionPage) : page + 1);
        break;
    case ResultsPage:
    case PointsPage:
    case StandingsPage:
        if (waited(list_frames)) {
            MEM_W(0, page_frames) = away;
            if (texts.get(scroll) > 0) open_page(rdram, texts.mode_is(Qualifying, Arcade) ? int32_t(QuestionPage) : page + 1);
            else MEM_W(0, scroll_target) = in_place;
        }
        if (texts.get(scroll) < texts.get(scroll_target)) MEM_W(0, scroll) = texts.get(scroll) + scroll_step;
        if (texts.get(scroll_target) < texts.get(scroll)) MEM_W(0, scroll) = texts.get(scroll) - scroll_step;
        break;
    case CareerPage:
        if (MEM_BU(0, counting) != 0) {
            if (texts.get(page_frames) < 60) {
                MEM_W(0, page_frames) = texts.get(page_frames) + 1;
                break;
            }
            frame.call(results_count_career_points_step);
        }
        if (MEM_BU(0, counting) == 0 && waited(120)) open_page(rdram, page + 1);
        break;
    case RankPage:
        if (waited(120)) open_page(rdram, page + 1);
        break;
    }
}

// results_open(): opens the pages of results once the race's times are
// filed. A replay has only the question. The times lose what is below a
// hundredth of a second. When the player then ties with the next place, the
// ROM adds a hundredth to the player's own time, so the winner of a tie shows
// the longer one.
extern "C" void results_open(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Texts texts{rdram, frame};
    if (texts.get(replay) != 0) {
        MEM_W(0, results_page) = QuestionPage;
    } else {
        for (int32_t car = 0; car < texts.get(car_count); ++car) {
            const gpr of_car = result(car);
            const int32_t hundredths = TRUNC_W_S(load_float(rdram, of_car, Result::seconds) * 100.0f);
            store_float(rdram, of_car, Result::seconds, float(hundredths) / 100.0f);
        }
        const gpr own = result(0);
        const int32_t place = MEM_W(Result::place, own);
        if (place < cars - 1) {
            wdc_require_guest_index(place, cars);
            const int32_t next_car = MEM_W((place + 1) * 4, finishing_cars);
            wdc_require_guest_index(next_car, cars);
            const float seconds = load_float(rdram, own, Result::seconds);
            if (seconds == load_float(rdram, result(next_car), Result::seconds))
                store_float(rdram, own, Result::seconds, seconds + 0.01f);
        }
        MEM_W(0, results_page) = PlacePage;
        MEM_B(0, any_record) = 0;
    }
    MEM_B(0, texts_wanted) = 0;
    for (int32_t player = 0; player < texts.get(players); ++player)
        frame.call(input_take_press, ADD32(human_pads, player * pad_bytes), accept | back);
    frame.call(results_start_page);
    MEM_W(0, scroll) = 0;
    MEM_W(0, scroll_target) = 0;
    MEM_W(0, chosen) = 0;
}

// results_start_page(): starts the current page of results: its texts and, for
// the place, its song. With two players the drawer names each place itself.
extern "C" void results_start_page(uint8_t* rdram, recomp_context* ctx) {
    using enum wdc::career::RaceMode;
    constexpr int above = -90;
    const Frame frame(rdram, ctx, 0x30);
    const Texts texts{rdram, frame};
    const auto place_name = [&](int32_t place) { return gpr(MEM_W(0, ADD32(place_names, place * 4))); };
    MEM_W(0, times_used) = 0;
    MEM_W(0, texts_used) = 0;
    MEM_W(0, page_frames) = 0;
    MEM_W(0, scroll_target) = above;
    MEM_W(0, scroll) = above;
    switch (texts.get(results_page)) {
    case PlacePage: {
        if (texts.mode_is(Versus)) return;
        const gpr own = result(0);
        const int32_t place = MEM_W(Result::place, own);
        frame.call(results_fade_to_song, int32_t(place == 0 ? FirstPlaceSong : place == cars - 1 ? LastPlaceSong : FinishSong));
        MEM_W(0, texts_used) = 1;
        texts.color(Texts::text(0), gold);
        if (!texts.mode_is(Qualifying)) {
            texts.set(0, 0, place_name(MEM_W(Result::place, own)));
            return;
        }
        // Qualifying is driven alone: the place is the one on the grid.
        frame.call(career_file_qualifying, career_object);
        for (int32_t on_grid = 0; on_grid < cars; ++on_grid) {
            const int32_t model = frame.call(career_car_model, frame.call(career_grid_car, career_object, on_grid));
            if (model != int32_t(MEM_W(RaceSetup::models, wdc::career::next_race))) continue;
            texts.set(0, 0, place_name(on_grid));
            break;
        }
        return;
    }
    case TimesPage: frame.call(texts.mode_is(Versus) ? results_page_two_player_race : results_page_player_times); break;
    case ResultsPage: frame.call(results_page_race_results); break;
    case PointsPage: frame.call(results_page_race_points); break;
    case StandingsPage:
        frame.call(career_add_points_and_sort, career_object);
        frame.call(results_page_event_standings);
        break;
    case CareerPage: frame.call(results_page_career_points); break;
    case RankPage:
        frame.call(career_driver_store_rank, frame.call(career_driver, career_object));
        if (int32_t(frame.call(career_driver_rank_from_points, frame.call(career_driver, career_object))) != texts.get(rank_before)) {
            frame.call(results_page_new_rank);
        } else {
            MEM_W(0, results_page) = texts.get(results_page) + 1;
            frame.call(results_start_page);
        }
        break;
    case QuestionPage: {
        MEM_W(0, texts_used) = 3;
        MEM_W(0, chosen) = 0;
        texts.set(0, 0, 0x8009D954u); // "View replay"
        const bool more_rounds = texts.mode_is(Championship) &&
            frame.call(career_event_is_last_round, frame.call(career_current_event, career_object)) == 0 && texts.get(replay) == 0;
        texts.set(1, 1, more_rounds ? 0x8009D960u : 0x8009D96Cu); // "Next Race", "Continue"
        texts.color(Texts::text(0), gold);
        texts.color(Texts::text(1), silver);
        break;
    }
    }
}

// results_count_career_points_step(): one step of the count on the career page, with a sound:
// moves points from what the race brought to the driver's total. The step is
// larger while much is left. A part that is not a multiple of 10 ends below
// zero, and the driver gets the difference. Without points left it goes on to
// the next part, or ends the count.
extern "C" void results_count_career_points_step(uint8_t* rdram, recomp_context* ctx) {
    constexpr struct { int32_t above, step; } steps[] = {
        {10'000'000, 5'000'000}, {1'000'000, 500'000}, {100'000, 50'000}, {10'000, 5'000}, {1'000, 500}, {100, 50}, {0, 10},
    };
    const Frame frame(rdram, ctx, 0x48);
    const Texts texts{rdram, frame};
    const auto due = [&] {
        const int32_t part = texts.get(part_counted);
        wdc_require_guest_index(part, point_parts);
        return ADD32(points_due, part * 4);
    };
    const int32_t left = MEM_W(0, due());
    if (left <= 0) {
        MEM_W(0, part_counted) = texts.get(part_counted) + 1;
        if (texts.get(part_counted) >= point_parts) MEM_B(0, counting) = 0;
        return;
    }
    MEM_H(0, pending_sound) = count_sound;
    int32_t step = 0;
    for (const auto& size : steps) {
        step = size.step;
        if (left > size.above) break;
    }
    frame.call(career_driver_add_points, frame.call(career_driver, career_object), step);
    MEM_W(0, due()) = int32_t(MEM_W(0, due())) - step;
    const gpr line = frame.local(0x2C);
    texts.format(line, 0x8009DC6C, int32_t(MEM_W(0, due()))); // "%d"
    switch (texts.get(part_counted)) {
    case 0: texts.set(3, 3, line); break;
    case 1: texts.set(5, 5, line); break;
    case 2: texts.set(13, 13, line); break;
    }
    const int32_t total = frame.call(career_driver_points, frame.call(career_driver, career_object));
    texts.format(line, 0x8009DC70, total); // "%d"
    texts.set(7, 7, line);
}
