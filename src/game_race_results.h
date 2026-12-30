#pragma once
#include "game_career_object.h"

extern "C" {
void text_set_small_number(uint8_t*, recomp_context*); // text, slot, string: sets a number of up to 32 pixels
void text_set_big_number(uint8_t*, recomp_context*); // text, slot, string: sets a number of up to 144 pixels
void text_set_game(uint8_t*, recomp_context*); // text, slot, string: sets a text in the Game font
void text_set_small_game(uint8_t*, recomp_context*); // text, slot, string: sets a text in the Small Game font
void text_set_color(uint8_t*, recomp_context*); // text, red, green, blue: colour
void float_truncate(uint8_t*, recomp_context*); // float: truncated to s32
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value...: sprintf
}

// The texts of the race scenes: the pages of results after a race, the
// credits, and the information before a championship race. Game thread, fixed
// USA addresses. src/game_race_text.cpp draws the texts that
// src/game_race_results.cpp, src/game_race_result_pages.cpp and
// src/game_race_opening.cpp set.
namespace wdc::race_texts {
using guest::address, guest::Frame, guest::load_float, guest::store_float;
using career::RaceSetup, career::Result, career::result;

// What `results_page` counts through. A page that does not apply is skipped.
enum Page : int32_t {
    NoPage = 0,
    PlacePage = 1,      // "first place"
    TimesPage = 2,      // the player's times, or with two players everybody's
    ResultsPage = 3,    // the three lists: this one of times,
    PointsPage = 4,     // the event points it brought
    StandingsPage = 5,  // and the event's standings
    CareerPage = 6,     // counts up the career points
    RankPage = 7,       // only for a new rank
    QuestionPage = 8,   // view the replay or go on
};
// Race modes besides those of career::RaceMode.
inline constexpr int event_information = 0xA, introduction = 0x11, demo = 0x12, last_demo = 0x13;

inline constexpr gpr career_object = address(0x80097D00);
inline constexpr gpr race_mode = address(0x800923E4), laps = address(0x800923E0), replay = address(0x800923E8); // s32
inline constexpr gpr results_page = address(0x80092CB0); // s32 Page
inline constexpr gpr page_frames = address(0x800DF3F0);  // s32, since the page's texts were set; also the credits'
inline constexpr gpr page_shown = address(0x80092C78);   // u8, the drawer sets it a frame after a page starts
inline constexpr gpr texts_wanted = address(0x80092C7C); // u8, a new page needs its texts
inline constexpr gpr scroll = address(0x800DF3E0), scroll_target = address(0x800DF3E4); // s32, pixels down
inline constexpr gpr chosen = address(0x800DF3E8);       // s32, answer 0 or 1 of the question page
inline constexpr gpr best_lap_row = address(0x800DF3EC); // s32, on the times page, -1 for none
inline constexpr gpr record_flags = address(0x800DF40C); // u8 total time, best lap, top speed
inline constexpr gpr any_record = address(0x800DF40F);   // u8
inline constexpr gpr question_frames = address(0x80092C88); // s32
inline constexpr gpr finishing_cars = address(0x8007E510);  // s32[8], car index for each place
inline constexpr gpr place_names = address(0x80092C90);     // char*[8], "first place" to "last place"
inline constexpr gpr times_used = address(0x800DF3DC), texts_used = address(0x800DF3D8); // s32, for the colours
inline constexpr gpr units = address(0x80099980);           // u8, 'M' for miles, 'K' for kilometres

// The career page moves these points to the driver, one part after the other.
inline constexpr gpr points_due = address(0x800DF3F8);  // s32[3]: for the place, the pole and the cup
inline constexpr gpr part_counted = address(0x800DF404); // s32
inline constexpr gpr counting = address(0x800DF3F4);    // u8
inline constexpr gpr rank_before = address(0x800DF408); // s32
inline constexpr int point_parts = 3;

inline constexpr int average_speed = 0x84; // float32 m/s, in a Result
inline constexpr int cars = 8;

// The credits and the endings show the same kind of page.
inline constexpr gpr credits_first = address(0x80092C60), credits_page = address(0x80092C84); // s32
inline constexpr gpr ending_loaded = address(0x80092C8C); // u8, race_continue_after_championship_round loaded the first page

// Songs, by their number for results_fade_to_song.
enum Song : int32_t { CreditsSong = 11, FirstPlaceSong = 12, FinishSong = 13, LastPlaceSong = 14, InformationSong = 16, RankSong = 18 };

struct Color { int red, green, blue; };
inline constexpr Color gold{0xFF, 0x9C, 0x19}, silver{0xC8, 0xC8, 0xC8};

// Sets text objects. Each font has its own slots, one for every string on the
// screen at the same time.
struct Texts {
    uint8_t* rdram;
    const Frame& frame;

    int32_t get(gpr global) const { return MEM_W(0, global); }
    bool mode_is(auto... modes) const { return ((get(race_mode) == modes) || ...); }

    static gpr text(int32_t index) { return address(0x800DED48 + uint32_t(index) * 0x38); }
    static gpr time(int32_t row) { return address(0x800DEB88 + uint32_t(row) * 0x38); }

    void set(int32_t index, int32_t slot, gpr string) const { frame.call(text_set_game, text(index), slot, string); }
    void set(int32_t index, int32_t slot, uint32_t string) const { set(index, slot, address(string)); }
    void set_small(int32_t index, int32_t slot, gpr string) const { frame.call(text_set_small_game, text(index), slot, string); }
    void set_time(int32_t row, gpr string) const { frame.call(text_set_big_number, time(row), row, string); }
    // Numbers the rows of a list. The strings "1", "2"... are four bytes apart.
    void number_rows(int rows, uint32_t strings) const {
        for (int i = 0; i < rows; ++i) frame.call(text_set_small_number, text(i), i, address(strings + i * 4));
    }
    void color(gpr object, Color value) const { frame.call(text_set_color, object, value.red, value.green, value.blue); }

    template <typename... Values>
    gpr format(gpr out, uint32_t pattern, Values... values) const {
        frame.call(sdk_sprintf, out, address(pattern), values...);
        return out;
    }
    // Writes "minutes:seconds", for a pattern that starts with `before`, if any.
    template <typename... Before>
    gpr format_time(gpr out, uint32_t pattern, float seconds, Before... before) const {
        const int32_t minutes = int32_t(frame.call(float_truncate, seconds / 60.0f));
        const double rest = seconds - float(int32_t(uint32_t(minutes) * 60));
        // A double takes an even pair of argument words.
        if constexpr (sizeof...(Before) % 2 == 0)
            return format(out, pattern, before..., minutes, 0, guest::high_word(rest), guest::low_word(rest));
        else
            return format(out, pattern, before..., minutes, guest::high_word(rest), guest::low_word(rest));
    }
    // Writes a speed in the player's units.
    gpr format_speed(gpr out, uint32_t miles, uint32_t kilometres, auto speed) const {
        const bool in_miles = MEM_BU(0, units) == 'M';
        const double value = speed() * (in_miles ? 2.23694f : 3.6f);
        return format(out, in_miles ? miles : kilometres, guest::high_word(value), guest::low_word(value));
    }
};
}
