#include "game_race_results.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes: reads and waits
void race_leave(uint8_t*, recomp_context*); // asks to leave the scene, fading out
void credits_load_page(uint8_t*, recomp_context*); // loads the next page of the credits
void results_fade_to_song(uint8_t*, recomp_context*); // song: fades to it
void career_track_course_name(uint8_t*, recomp_context*); // track: its course's name
void career_track_layout(uint8_t*, recomp_context*); // track: layout, 0 to 2 for A to C
void career_track_direction(uint8_t*, recomp_context*); // track: whether it runs in reverse
void career_track_laps(uint8_t*, recomp_context*); // track: laps of its races
void career_track_best_lap(uint8_t*, recomp_context*); // track: best lap, float32 seconds
void career_track_best_lap_holder(uint8_t*, recomp_context*); // track: best lap's driver
void career_track_best_race(uint8_t*, recomp_context*); // track: best race time, float32 seconds
void career_track_best_race_holder(uint8_t*, recomp_context*); // track: best race time's driver
void career_track_top_speed(uint8_t*, recomp_context*); // track: top speed, float32 m/s
void career_track_top_speed_holder(uint8_t*, recomp_context*); // track: top speed's driver
void career_event_name(uint8_t*, recomp_context*); // event: name
void career_event_current_track(uint8_t*, recomp_context*); // event: track of the current round
void career_event_round_count(uint8_t*, recomp_context*); // event: number of rounds
void career_event_current_round(uint8_t*, recomp_context*); // event: current round, from 0
void career_current_event(uint8_t*, recomp_context*); // career: current event
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The texts of the scenes that show a track without a race: the credits, the
// two endings, and the information before a championship event.
namespace {
using namespace wdc::race_texts;

// The credits in the cartridge: a table with the ten lines of each page, as
// offsets from the start of the strings. 40 bytes are read for every line; it
// ends with a zero.
constexpr uint32_t strings_rom = 0xA37E0, strings_rom_end = 0xAA2B0, pages_rom = strings_rom + 0xCE4;
constexpr int page_lines = 10, line_bytes = 0x28, page_bytes = page_lines * 4;
constexpr uint32_t lines = 0x800DE9C0;           // char[10][40]
constexpr gpr line_offsets = address(0x800DEB50); // u32[10]
constexpr uint32_t line_styles = 0x800DE9A0;     // u8[10], a Style

enum Style : uint8_t { Name = 0, Role = 1, Title = 2, Prose = 3 };

// A line's first character chooses its style and does not show.
Style style_of(uint8_t mark) {
    switch (mark) {
    case ';': return Role;  // gold, in the left column, with the names beside it
    case '%': return Title; // gold and centred
    case '$': return Prose; // silver and centred
    }
    return Name;            // silver, in the right column
}

// The credits come in four parts, each from its first page.
constexpr int gt2_won = 0, staff = 1, gt1_won = 8, champion = 9; // and the thanks after it
constexpr struct { int first, end; } parts[] = {{gt2_won, 1}, {staff, 8}, {gt1_won, 9}, {champion, 36}};

constexpr gpr last_information = address(0x800DF414), information_page = address(0x800DF410); // s32, for the drawer
}

// credits_load_page(): loads the next page of the credits and sets its texts.
// After the last page of its part it leaves the scene instead.
extern "C" void credits_load_page(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Texts texts{rdram, frame};
    const int32_t page = texts.get(credits_page);
    for (const auto& part : parts) {
        if (texts.get(credits_first) != part.first || page < part.end) continue;
        MEM_B(0, page_shown) = 0;
        frame.call(race_leave);
        return;
    }
    frame.call(sdk_rmonPrintf_empty, address(0x8009D8B4), page); // "offset is %d\n"
    const uint32_t offsets_rom = pages_rom + uint32_t(texts.get(credits_page)) * page_bytes;
    frame.call(cartridge_read, line_offsets, offsets_rom, strings_rom_end, page_bytes);
    const auto line = [](int i) { return address(lines + i * line_bytes); };
    for (int i = 0; i < page_lines; ++i) {
        const uint32_t offset = MEM_W(i * 4, line_offsets);
        frame.call(cartridge_read, line(i), strings_rom + offset, strings_rom_end, line_bytes);
    }
    for (int i = 0; i < page_lines; ++i) {
        const gpr style = address(line_styles + i);
        MEM_B(0, style) = style_of(MEM_BU(0, line(i)));
        texts.set(i, i, line(i));
        const int now = MEM_BU(0, style);
        texts.color(Texts::text(i), now == Name || now == Prose ? silver : gold);
    }
    MEM_W(0, credits_page) = texts.get(credits_page) + 1;
}

// race_setup_texts(): the race loader calls it for every scene. Starts
// without results, and sets the first texts of the credits, an ending or the
// event information. For a won championship race_continue_after_championship_round has loaded the first
// page already. The information has three pages the drawer turns: labels in
// texts 0 to 5, values in 6 to 8, and the records' holders in 9 to 11.
extern "C" void race_setup_texts(uint8_t* rdram, recomp_context* ctx) {
    using enum wdc::career::RaceMode;
    const Frame frame(rdram, ctx, 0x88);
    const Texts texts{rdram, frame};
    MEM_W(0, results_page) = NoPage;
    MEM_W(0, scroll) = 0;
    MEM_W(0, page_frames) = 0;
    MEM_B(0, page_shown) = 1;
    MEM_W(0, question_frames) = 0;
    if (texts.mode_is(Credits)) {
        MEM_W(0, credits_page) = staff;
        MEM_W(0, credits_first) = staff;
        frame.call(credits_load_page);
    }
    if (texts.mode_is(Gt2Ending)) {
        if (MEM_BU(0, ending_loaded) != 0) {
            MEM_B(0, ending_loaded) = 0;
            return;
        }
        MEM_W(0, credits_page) = gt2_won + 1;
        MEM_W(0, credits_first) = gt2_won;
        MEM_B(0, page_shown) = 0;
        MEM_W(0, page_frames) = 0;
        frame.call(results_fade_to_song, int32_t(CreditsSong));
    }
    if (texts.mode_is(Gt1Ending)) {
        MEM_W(0, credits_page) = champion;
        MEM_W(0, credits_first) = champion;
        MEM_B(0, page_shown) = 1;
        MEM_W(0, page_frames) = 0;
        frame.call(credits_load_page);
        frame.call(results_fade_to_song, int32_t(CreditsSong));
    }
    if (!texts.mode_is(event_information)) return;

    const gpr line = frame.local(0x60);
    const auto of_event = [&](recomp_func_t* field) { return frame.call(field, frame.call(career_current_event, career_object)); };
    frame.call(results_fade_to_song, int32_t(InformationSong));
    texts.set(0, 0, of_event(career_event_name));
    const gpr track = of_event(career_event_current_track);
    const uint32_t course_format = frame.call(career_track_direction, track) != 0 ? 0x8009D8C4 : 0x8009D8D8; // "%s %cr - %d laps", "%s %c - %d laps"
    const gpr course = frame.call(career_track_course_name, track);
    const int32_t layout = frame.call(career_track_layout, track);
    const int32_t track_laps = frame.call(career_track_laps, track);
    texts.set(1, 1, texts.format(line, course_format, course, layout + 'A', track_laps));
    const int32_t round = of_event(career_event_current_round), rounds = of_event(career_event_round_count);
    texts.set(2, 2, texts.format(line, 0x8009D8E8, round + 1, rounds)); // "race %d of %d"

    const auto record = [&](int row, uint32_t label, gpr value, recomp_func_t* holder) {
        texts.set(3 + row, 3 + row, label);
        texts.set_small(6 + row, row * 2, value);
        texts.set_small(9 + row, row * 2 + 1, frame.call(holder, track));
    };
    texts.format_time(line, 0x8009D8F8, frame.call_float(career_track_best_lap, track)); // "%03d:%05.2f"
    record(0, 0x8009D904, line, career_track_best_lap_holder);                                  // "Best lap time"
    texts.format_time(line, 0x8009D914, frame.call_float(career_track_best_race, track)); // "%03d:%05.2f"
    record(1, 0x8009D920, line, career_track_best_race_holder);                                  // "Best total time"
    texts.format_speed(line, 0x8009D930, 0x8009D93C,                             // "%5.2f mph", "%5.2f kph"
        [&] { return frame.call_float(career_track_top_speed, track); });
    record(2, 0x8009D948, line, career_track_top_speed_holder);                                  // "Top Speed"
    for (int i = 0; i < 12; ++i) texts.color(Texts::text(i), gold);
    MEM_W(0, last_information) = -1;
    MEM_W(0, information_page) = -1;
}
