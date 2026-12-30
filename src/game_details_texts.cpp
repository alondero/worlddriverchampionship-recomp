#include "game_details.h"
#include <iterator>

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes: read
void text_set_baby(uint8_t*, recomp_context*); // text, slot, string: set
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, style: set in the shaded font
void text_set_big_number(uint8_t*, recomp_context*); // text, slot, string: set in the digit font
void text_set_shadow(uint8_t*, recomp_context*); // text, drop shadow
void career_car_name(uint8_t*, recomp_context*); // car record: name
void career_car_model(uint8_t*, recomp_context*); // car record: model
void career_car_team_id(uint8_t*, recomp_context*); // car record: team id
void career_team_name(uint8_t*, recomp_context*); // team: name
void career_team_id(uint8_t*, recomp_context*); // team: id
void career_driver_name(uint8_t*, recomp_context*); // driver record: name
void career_driver_events_finished(uint8_t*, recomp_context*); // driver record: events finished
void career_driver_points(uint8_t*, recomp_context*); // driver record: career points
void career_driver_rank_from_points(uint8_t*, recomp_context*); // driver record: rank, 1 to 31
void career_driver_next_rank_points(uint8_t*, recomp_context*); // driver record: points of the next rank, 0 at the top
void career_driver_cups_won(uint8_t*, recomp_context*); // driver record, 0 gold 1 silver 2 bronze: cups won
void career_track_best_lap(uint8_t*, recomp_context*); // track: best lap, float seconds
void career_track_best_lap_holder(uint8_t*, recomp_context*); // track: best lap's driver
void career_track_best_race(uint8_t*, recomp_context*); // track: best race, float seconds
void career_track_best_race_holder(uint8_t*, recomp_context*); // track: best race's driver
void career_track_top_speed(uint8_t*, recomp_context*); // track: top speed, float m/s
void career_track_top_speed_holder(uint8_t*, recomp_context*); // track: top speed's driver
void career_track_is_qualified(uint8_t*, recomp_context*); // event round: its grid is known
void career_event_current_track(uint8_t*, recomp_context*); // event: current round
void career_event_career_points(uint8_t*, recomp_context*); // event, place from 0: points
void career_event_pole_points(uint8_t*, recomp_context*); // event: bonus for the pole
void career_event_cup_points(uint8_t*, recomp_context*); // event, 0 gold 1 silver 2 bronze: bonus points
void career_driver(uint8_t*, recomp_context*); // career: driver record
void career_own_car(uint8_t*, recomp_context*); // career: own car
void career_driver_is_employed(uint8_t*, recomp_context*); // career: a driver is signed
void career_own_team(uint8_t*, recomp_context*); // career: own team
void career_team_by_id(uint8_t*, recomp_context*); // career, id: team
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_standings_car(uint8_t*, recomp_context*); // career, place in the standings from 0: car record
void career_standings_points_at(uint8_t*, recomp_context*); // career, place in the standings from 0: points
void career_car_points(uint8_t*, recomp_context*); // career, model: its points in the event
void career_grid_car(uint8_t*, recomp_context*); // career, place on the grid from 0: car record
void career_selected_track(uint8_t*, recomp_context*); // career: track whose records show
void number_insert_commas(uint8_t*, recomp_context*); // digits: puts commas between the thousands
void details_load_team_helmet_and_logo(uint8_t*, recomp_context*); // details, team: load its helmet and logo
void image_load(uint8_t*, recomp_context*); // image, ROM address: load
void float_truncate(uint8_t*, recomp_context*); // float: truncated to s32
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// Sets the texts of the details panel for the page that opens. details_fill_for_page
// picks one of these; src/game_details_draw.cpp has the matching drawers. The
// second number of a text is the slot of the font's memory it is drawn into.
// The strings are the ROM's.
namespace {
using namespace wdc::menu;
constexpr Color gray{0xAF, 0xAF, 0xAF}, own{0xFF, 0x9C, 0x19};

// The teams' art: ROM addresses of helmet, logo, flag and portrait for each.
constexpr uint32_t team_art = 0x800958AC;
constexpr int art_bytes = 0x10, helmet_art = 0, logo_art = 4, flag_art = 8, portrait_art = 0xC;
// The cartridge's strings: offsets of 15 lines for each team, then the strings.
constexpr uint32_t string_rom = 0xA37E0, string_rom_end = 0xAA2B0, stories = 0x960;
constexpr int story_lines = 15, line_bytes = 0x28;
constexpr gpr language = address(0x80095684);       // s32, always 0 in the USA version
constexpr gpr story_offsets = address(0x800DFCE8);  // u32[15]
constexpr uint32_t story_text = 0x800DFA90;         // char[15][40]

constexpr gpr units = address(0x80099980); // u8, 'M' for miles

class Texts {
public:
    Texts(uint8_t* rdram, const Frame& frame, gpr details) : rdram(rdram), frame(frame), details(details) {
        wdc_require_guest_range(details, Details::bytes, 4);
        MEM_W(Details::scroll, details) = 0;
        MEM_W(Details::text_y, details) = MEM_W(Details::panel_y, details);
    }
    gpr text(int index) const { return details_text(details, index); }
    void set(int index, int slot, gpr string) const { frame.call(text_set_baby, text(index), slot, string); }
    void set_shaded(int index, int slot, gpr string) const { frame.call(text_set_small, text(index), slot, string, 0); }
    void set_digits(int index, int slot, gpr string) const { frame.call(text_set_big_number, text(index), slot, string); }
    void shadow(int index) const { frame.call(text_set_shadow, text(index), 1); }
    // Writes a number with commas between its thousands.
    gpr number(gpr out, uint32_t format, int32_t value) const {
        frame.call(sdk_sprintf, out, address(format), value);
        frame.call(number_insert_commas, out);
        return out;
    }
    void count(int texts) const { MEM_W(Details::text_count, details) = texts; }
    // How many rows of text the panel can scroll.
    void scrollable(int rows) const { MEM_W(Details::last_scroll, details) = rows; }
    void color_all(Color value) const {
        for (int32_t i = 0; i < int32_t(MEM_W(Details::text_count, details)); ++i) color(frame, text(i), value);
    }

private:
    uint8_t* rdram;
    const Frame& frame;
    gpr details;
};
}

// details_set_pak_advice(details): what a page that uses the Controller Pak needs.
extern "C" void details_set_pak_advice(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const Texts texts(rdram, frame, details);
    texts.scrollable(0);
    texts.count(5);
    constexpr gpr blank = address(0x800A1358);
    for (int32_t i = 0; i < int32_t(MEM_W(Details::text_count, details)); ++i) texts.set(i, i, blank);
    texts.set(0, 10, address(0x800A135C)); // "Ensure a controller pak with"
    const auto need = [&](uint32_t string) { texts.set(1, 11, address(string)); };
    switch (MEM_W(0, current_page)) {
    case 26: case 27: need(0x800A137C); break; // saving the career or the records: 1 note, 11 pages
    case 34: case 41: need(0x800A1398); break; // saving a ghost or a replay: 1 note, 112 pages
    case 16: need(0x800A13B4); break;          // loading: valid save data
    case 40: need(0x800A13D4); break;          // valid replay data
    case 33: need(0x800A13F4); break;          // valid ghost data
    }
    texts.set(2, 12, address(0x800A1414)); // "is inserted in a controller."
    texts.set(4, 4, address(0x800A1434));  // "press b to exit"
    texts.color_all(light);
}

// details_set_track_records(details): the records of the selected track, and the
// player's units. It also prints them to the debug output.
extern "C" void details_set_track_records(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x68);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(6);
    texts.count(10);
    const gpr track = frame.call(career_selected_track, career), line = frame.local(0x44);
    const auto caption = [&](int index, int slot, uint32_t string) { texts.set(index, slot, address(string)); };
    const auto holder = [&](int index, int slot, recomp_func_t* name) {
        texts.set_shaded(index, slot, frame.call(name, track));
        texts.shadow(index);
    };
    const auto time = [&](int index, int slot, uint32_t format, recomp_func_t* record) {
        const float seconds = frame.call_float(record, track);
        const int32_t minutes = frame.call(float_truncate, seconds / 60.0f);
        const double rest = seconds - float(int32_t(uint32_t(minutes) * 60));
        frame.call(sdk_sprintf, line, address(format), minutes, 0, wdc::guest::high_word(rest), wdc::guest::low_word(rest));
        texts.set_digits(index, slot, line);
    };
    caption(0, 0, 0x800A1444); // "best lap time:"
    holder(1, 12, career_track_best_lap_holder);
    time(2, 0, 0x800A1454, career_track_best_lap);
    caption(3, 2, 0x800A1460); // "best race time:"
    holder(4, 13, career_track_best_race_holder);
    time(5, 2, 0x800A1470, career_track_best_race);
    caption(6, 4, 0x800A147C); // "top speed:"
    holder(7, 14, career_track_top_speed_holder);
    const auto speed = [&](float for_each, uint32_t format, uint32_t unit) {
        const double value = frame.call_float(career_track_top_speed, track) * for_each;
        frame.call(sdk_sprintf, line, address(format), wdc::guest::high_word(value), wdc::guest::low_word(value));
        texts.set_shaded(9, 15, address(unit));
    };
    if (MEM_BU(0, units) == 'M') speed(2.23694f, 0x800A1488, 0x800A1490); // m/s to mph
    else speed(3.6f, 0x800A1494, 0x800A149C);                            // and to kph
    texts.set_digits(8, 3, line);
    texts.color_all(light);

    frame.call(sdk_rmonPrintf_empty, address(0x800A14A0)); // "RECORDS--------------\n"
    const auto print = [&](uint32_t format, recomp_func_t* record) {
        const double value = frame.call_float(record, track);
        frame.call(sdk_rmonPrintf_empty, address(format), 0, wdc::guest::high_word(value), wdc::guest::low_word(value));
    };
    print(0x800A14B8, career_track_best_lap);
    print(0x800A14CC, career_track_best_race);
    print(0x800A14E0, career_track_top_speed);
}

// details_set_career(details): the career: points, rank and the next rank, and
// the team, the own car and the cups. Only a signed driver can scroll to those.
extern "C" void details_set_career(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    const Frame frame(rdram, ctx, 0x70);
    const Texts texts(rdram, frame, details);
    texts.scrollable(frame.call(career_driver_is_employed, career) != 0 ? 10 : 0);
    texts.count(20);
    const gpr line = frame.local(0x48);
    const auto driver = [&](recomp_func_t* field) { return int32_t(frame.call(field, frame.call(career_driver, career))); };
    const auto digits = [&](int index, int slot, uint32_t format, int32_t value) {
        frame.call(sdk_sprintf, line, address(format), value);
        texts.set_digits(index, slot, line);
    };
    texts.set(0, 0, address(0x800A14F4));         // "career pts:"
    texts.set(1, 1, address(0x800A1500));         // "next rank:"
    texts.set(2, 2, address(0x800A150C));         // "pts needed:"
    texts.set_shaded(3, 11, address(0x800A1518)); // "rank"
    texts.set_shaded(4, 12, frame.call(career_team_name, frame.call(career_own_team, career)));
    digits(5, 0, 0x800A1520, driver(career_driver_rank_from_points));
    texts.set(6, 6, texts.number(line, 0x800A1524, driver(career_driver_points)));
    constexpr uint32_t no_next_rank = 0x800A1528, none_needed = 0x800A1534; // both "-"
    if (driver(career_driver_rank_from_points) == 1) texts.set(7, 7, address(no_next_rank));
    else texts.set(7, 7, texts.number(line, 0x800A152C, driver(career_driver_next_rank_points)));
    if (driver(career_driver_next_rank_points) != 0) {
        MEM_W(Details::points_width, details) = frame.call(text_pixel_width, texts.text(7));
        const int32_t next = driver(career_driver_next_rank_points);
        texts.set(8, 8, texts.number(line, 0x800A1530, next - driver(career_driver_points)));
    } else {
        MEM_W(Details::points_width, details) = frame.call(text_pixel_width, texts.text(6));
        texts.set(8, 8, address(none_needed));
    }
    texts.set(9, 9, frame.call(career_car_name, frame.call(career_own_car, career)));
    // "top speed", "acceleration", "handling", "weight", "events", "finished"
    constexpr uint32_t captions[] = {0x800A1538, 0x800A1544, 0x800A1554, 0x800A1560, 0x800A1568, 0x800A1570};
    for (int i = 0; i < int(std::size(captions)); ++i) texts.set(10 + i, 10 + i, address(captions[i]));
    constexpr uint32_t cup_formats[] = {0x800A157C, 0x800A1580, 0x800A1584};
    for (int i = 0; i < 3; ++i)
        digits(16 + i, 1 + i, cup_formats[i], frame.call(career_driver_cups_won, frame.call(career_driver, career), i));
    digits(19, 4, 0x800A1588, driver(career_driver_events_finished));
    for (int i = 0; i < 21; ++i) color(frame, texts.text(i), i >= 6 && i < 9 ? gray : light); // one more than it has
    texts.shadow(3);
    frame.call(details_load_team_helmet_and_logo, details, frame.call(career_own_team, career));
}

// details_set_event_points(details, event): the points of its first eight places and
// the bonuses for the cups and the pole.
extern "C" void details_set_event_points(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = ctx->r5;
    const Frame frame(rdram, ctx, 0x68);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(0);
    texts.count(18);
    texts.set(0, 0, address(0x800A163C)); // "race points"
    texts.set(1, 1, address(0x800A1648)); // "gold:"
    texts.set(2, 2, address(0x800A1650)); // "silver:"
    texts.set(3, 3, address(0x800A1658)); // "bronze:"
    texts.set(4, 4, address(0x800A1660)); // "pole:"
    texts.set(17, 17, address(0x800A1668)); // "bonus points"
    const gpr points = frame.local(0x50), line = frame.local(0x5C);
    for (int place = 0; place < 8; ++place) {
        texts.number(points, 0x800A1678, frame.call(career_event_career_points, event, place));
        frame.call(sdk_sprintf, line, address(0x800A167C), place + 1, points); // "%d:%s"
        texts.set(5 + place, 5 + place, line);
    }
    for (int cup = 0; cup < 3; ++cup)
        texts.set(13 + cup, 13 + cup, texts.number(line, 0x800A1684, frame.call(career_event_cup_points, event, cup)));
    texts.set(16, 16, texts.number(line, 0x800A1688, frame.call(career_event_pole_points, event)));
    texts.color_all(light);
}

// details_set_grid_or_standings(details): the round's grid once qualifying has set it, and
// the event's standings before: eight drivers with their cars and their points
// in the event. A rival goes by the team's name. The own line stands out.
extern "C" void details_set_grid_or_standings(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x98);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(15);
    texts.count(25);
    texts.color_all(light);
    const bool grid = frame.call(career_track_is_qualified, frame.call(career_event_current_track, frame.call(career_current_event, career))) != 0;
    texts.set(0, 0, address(grid ? 0x800A168C : 0x800A16AC)); // "grid order", "event standings"
    const uint32_t own_format = grid ? 0x800A1698 : 0x800A16BC, rival_format = grid ? 0x800A16A0 : 0x800A16C4, // "%d %s"
        points_format = grid ? 0x800A16A8 : 0x800A16CC;
    const gpr line = frame.local(0x70);
    for (int place = 0; place < 8; ++place) {
        const auto car = [&] { return frame.call(grid ? career_grid_car : career_standings_car, career, place); };
        const int name = 1 + place, car_name = 9 + place, points = 17 + place;
        const int32_t team = frame.call(career_car_team_id, car());
        const int32_t model = frame.call(career_car_model, car());
        if (int32_t(frame.call(career_car_model, frame.call(career_own_car, career))) == model) {
            const gpr driver = frame.call(career_driver_name, frame.call(career_driver, career));
            frame.call(sdk_sprintf, line, address(own_format), place + 1, driver);
            color(frame, texts.text(name), own);
            color(frame, texts.text(car_name), own);
        } else {
            const gpr team_name = frame.call(career_team_name, frame.call(career_team_by_id, career, team));
            frame.call(sdk_sprintf, line, address(rival_format), place + 1, team_name);
        }
        texts.set(name, name, line);
        texts.set(car_name, car_name, frame.call(career_car_name, car()));
        const int32_t scored = grid ? frame.call(career_car_points, career, frame.call(career_car_model, car()))
                                    : frame.call(career_standings_points_at, career, place);
        frame.call(sdk_sprintf, line, address(points_format), scored);
        texts.set(points, points, line);
    }
}

// details_load_team_story(details): the selected team's story, read from the
// cartridge, and its pictures. `text_count` says 11 but there are 15 texts.
extern "C" void details_load_team_story(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    const Texts texts(rdram, frame, details);
    texts.scrollable(10);
    texts.count(11);
    const auto team_id = [&] { return int32_t(frame.call(career_team_id, MEM_W(0, selected_team))); };
    constexpr int table_bytes = story_lines * 4;
    const uint32_t table = uint32_t(team_id() + int32_t(MEM_W(0, language))) * table_bytes;
    frame.call(cartridge_read, story_offsets, string_rom + stories + table, string_rom_end, table_bytes);
    const auto line = [](int index) { return address(story_text + index * line_bytes); };
    for (int i = 0; i < story_lines; ++i)
        frame.call(cartridge_read, line(i), string_rom + uint32_t(MEM_W(i * 4, story_offsets)), string_rom_end, line_bytes);
    for (int i = 0; i < story_lines; ++i) {
        texts.set(i, i, line(i));
        color(frame, texts.text(i), light);
    }
    frame.call(details_load_team_helmet_and_logo, details, MEM_W(0, selected_team));
    const auto load = [&](int image, int art) {
        const gpr team = address(team_art + uint32_t(team_id()) * art_bytes);
        frame.call(image_load, ADD32(details, image), MEM_W(art, team));
    };
    load(Details::flag, flag_art);
    load(Details::portrait, portrait_art);
}

// details_load_team_helmet_and_logo(details, team): loads its helmet and logo.
extern "C" void details_load_team_helmet_and_logo(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4, team = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    const auto load = [&](int image, int art) {
        const gpr entry = address(team_art + uint32_t(frame.call(career_team_id, team)) * art_bytes);
        frame.call(image_load, ADD32(details, image), MEM_W(art, entry));
    };
    load(Details::helmet, helmet_art);
    load(Details::logo, logo_art);
}

// details_set_rumble_request(details): asks for Rumble Paks. It leaves `text_count`.
extern "C" void details_set_rumble_request(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(0);
    texts.set(0, 0, address(0x800A16D0)); // "If you wish to use Rumble paks"
    texts.set(1, 1, address(0x800A16F0)); // "please insert them now."
    color(frame, texts.text(0), light);
    color(frame, texts.text(1), light);
}

// float_truncate(float): its integer part, for the callers that split a
// time into minutes and seconds.
extern "C" void float_truncate(uint8_t*, recomp_context* ctx) {
    ctx->r2 = TRUNC_W_S(ctx->f12.fl);
}
