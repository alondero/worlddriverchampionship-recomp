#pragma once
#include "game_career_object.h"
#include "guest_globals.h"
#include "guest_layouts.h"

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

// What results_page counts through. A page that does not apply is skipped.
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

// The career page moves these points to the driver, one part after the other.
inline constexpr int point_parts = 3;

inline constexpr int cars = 8;
inline constexpr int text_bytes = 0x38;    // of a text object, src/game_text.h

// Songs, by their number for results_fade_to_song.
enum Song : int32_t { CreditsSong = 11, FirstPlaceSong = 12, FinishSong = 13, LastPlaceSong = 14, InformationSong = 16, RankSong = 18 };

// Added by the port, called as the ROM's functions are. rows: moves the list of laps on
// the page of times, returns whether it could.
void scroll_lap_list(uint8_t* rdram, recomp_context* ctx);

struct Color { int red, green, blue; };
inline constexpr Color gold{0xFF, 0x9C, 0x19}, silver{0xC8, 0xC8, 0xC8};

// Sets text objects. Each font has its own slots, one for every string on the
// screen at the same time.
struct Texts {
    uint8_t* rdram;
    const Frame& frame;

    int32_t get(gpr global) const { return AT_W(global); }
    bool mode_is(auto... modes) const { return ((get(globals::next_race_kind) == modes) || ...); }

    static gpr text(int32_t index) { return address(globals::results_texts.address + uint32_t(index) * text_bytes); }
    static gpr time(int32_t row) { return address(globals::results_times.address + uint32_t(row) * text_bytes); }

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
        const bool in_miles = globals::option_units(rdram) == 'M';
        const double value = speed() * (in_miles ? 2.23694f : 3.6f);
        return format(out, in_miles ? miles : kilometres, guest::high_word(value), guest::low_word(value));
    }
};
}
