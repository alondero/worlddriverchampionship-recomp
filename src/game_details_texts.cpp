#include "game_details.h"
#include "guest_globals.h"
#include "guest_texts.h"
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
constexpr int art_bytes = 0x10, helmet_art = 0, logo_art = 4, flag_art = 8, portrait_art = 0xC;
// The cartridge's strings: offsets of 15 lines for each team, then the strings.
constexpr uint32_t string_rom = 0xA37E0, string_rom_end = 0xAA2B0, stories = 0x960;
constexpr int story_lines = 15, line_bytes = 0x28;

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
    for (int32_t i = 0; i < int32_t(MEM_W(Details::text_count, details)); ++i) texts.set(i, i, rom_text::space_22);
    texts.set(0, 10, rom_text::ensure_a_controller_pak_with); // "Ensure a controller pak with"
    const auto need = [&](uint32_t string) { texts.set(1, 11, address(string)); };
    switch (globals::menu_page(rdram)) {
    case 26: case 27: need(rom_text::text_1_note_and_11_free_pages.address); break; // saving the career or the records: 1 note, 11 pages
    case 34: case 41: need(rom_text::text_1_note_and_112_free_pages.address); break; // saving a ghost or a replay: 1 note, 112 pages
    case 16: need(rom_text::valid_world_driver_save_data.address); break;          // loading: valid save data
    case 40: need(rom_text::valid_world_driver_replay_data.address); break;          // valid replay data
    case 33: need(rom_text::valid_world_driver_ghost_data.address); break;          // valid ghost data
    }
    texts.set(2, 12, rom_text::is_inserted_in_a_controller); // "is inserted in a controller."
    texts.set(4, 4, rom_text::press_b_to_exit);  // "press b to exit"
    texts.color_all(light);
}

// details_set_track_records(details): the records of the selected track, and the
// player's units. It also prints them to the debug output.
extern "C" void details_set_track_records(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x68);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(6);
    texts.count(10);
    const gpr track = frame.call(career_selected_track, globals::career), line = frame.local(0x44);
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
    caption(0, 0, rom_text::best_lap_time_2.address); // "best lap time:"
    holder(1, 12, career_track_best_lap_holder);
    time(2, 0, rom_text::number_real_6.address, career_track_best_lap);
    caption(3, 2, rom_text::best_race_time.address); // "best race time:"
    holder(4, 13, career_track_best_race_holder);
    time(5, 2, rom_text::number_real_7.address, career_track_best_race);
    caption(6, 4, rom_text::top_speed_3.address); // "top speed:"
    holder(7, 14, career_track_top_speed_holder);
    const auto speed = [&](float for_each, uint32_t format, uint32_t unit) {
        const double value = frame.call_float(career_track_top_speed, track) * for_each;
        frame.call(sdk_sprintf, line, address(format), wdc::guest::high_word(value), wdc::guest::low_word(value));
        texts.set_shaded(9, 15, address(unit));
    };
    if (globals::option_units(rdram) == 'M') speed(2.23694f, rom_text::real_format.address, rom_text::mph_2.address); // m/s to mph
    else speed(3.6f, rom_text::real_format_2.address, rom_text::kph_2.address);                            // and to kph
    texts.set_digits(8, 3, line);
    texts.color_all(light);

    frame.call(sdk_rmonPrintf_empty, rom_text::records); // "RECORDS--------------\n"
    const auto print = [&](uint32_t format, recomp_func_t* record) {
        const double value = frame.call_float(record, track);
        frame.call(sdk_rmonPrintf_empty, address(format), 0, wdc::guest::high_word(value), wdc::guest::low_word(value));
    };
    print(rom_text::best_lap_real.address, career_track_best_lap);
    print(rom_text::best_total_real.address, career_track_best_race);
    print(rom_text::top_speed_real.address, career_track_top_speed);
}

// details_set_career(details): the career: points, rank and the next rank, and
// the team, the own car and the cups. Only a signed driver can scroll to those.
extern "C" void details_set_career(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    const Frame frame(rdram, ctx, 0x70);
    const Texts texts(rdram, frame, details);
    texts.scrollable(frame.call(career_driver_is_employed, globals::career) != 0 ? 10 : 0);
    texts.count(20);
    const gpr line = frame.local(0x48);
    const auto driver = [&](recomp_func_t* field) { return int32_t(frame.call(field, frame.call(career_driver, globals::career))); };
    const auto digits = [&](int index, int slot, uint32_t format, int32_t value) {
        frame.call(sdk_sprintf, line, address(format), value);
        texts.set_digits(index, slot, line);
    };
    texts.set(0, 0, rom_text::career_pts);         // "career pts:"
    texts.set(1, 1, rom_text::next_rank);         // "next rank:"
    texts.set(2, 2, rom_text::pts_needed);         // "pts needed:"
    texts.set_shaded(3, 11, rom_text::rank); // "rank"
    texts.set_shaded(4, 12, frame.call(career_team_name, frame.call(career_own_team, globals::career)));
    digits(5, 0, rom_text::number_format_34.address, driver(career_driver_rank_from_points));
    texts.set(6, 6, texts.number(line, rom_text::number_format_35.address, driver(career_driver_points)));
    if (driver(career_driver_rank_from_points) == 1) texts.set(7, 7, rom_text::dash_3);
    else texts.set(7, 7, texts.number(line, rom_text::number_format_36.address, driver(career_driver_next_rank_points)));
    if (driver(career_driver_next_rank_points) != 0) {
        MEM_W(Details::points_width, details) = frame.call(text_pixel_width, texts.text(7));
        const int32_t next = driver(career_driver_next_rank_points);
        texts.set(8, 8, texts.number(line, rom_text::number_format_37.address, next - driver(career_driver_points)));
    } else {
        MEM_W(Details::points_width, details) = frame.call(text_pixel_width, texts.text(6));
        texts.set(8, 8, rom_text::dash_4);
    }
    texts.set(9, 9, frame.call(career_car_name, frame.call(career_own_car, globals::career)));
    // "top speed", "acceleration", "handling", "weight", "events", "finished"
    constexpr uint32_t captions[] = {rom_text::top_speed_4.address, rom_text::acceleration.address, rom_text::handling.address, rom_text::weight.address, rom_text::events.address, rom_text::finished.address};
    for (int i = 0; i < int(std::size(captions)); ++i) texts.set(10 + i, 10 + i, address(captions[i]));
    constexpr uint32_t cup_formats[] = {rom_text::number_format_38.address, rom_text::number_format_39.address, rom_text::number_format_40.address};
    for (int i = 0; i < 3; ++i)
        digits(16 + i, 1 + i, cup_formats[i], frame.call(career_driver_cups_won, frame.call(career_driver, globals::career), i));
    digits(19, 4, rom_text::number_format_41.address, driver(career_driver_events_finished));
    for (int i = 0; i < 21; ++i) color(frame, texts.text(i), i >= 6 && i < 9 ? gray : light); // one more than it has
    texts.shadow(3);
    frame.call(details_load_team_helmet_and_logo, details, frame.call(career_own_team, globals::career));
}

// details_set_event_points(details, event): the points of its first eight places and
// the bonuses for the cups and the pole.
extern "C" void details_set_event_points(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = ctx->r5;
    const Frame frame(rdram, ctx, 0x68);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(0);
    texts.count(18);
    texts.set(0, 0, rom_text::race_points_2); // "race points"
    texts.set(1, 1, rom_text::gold); // "gold:"
    texts.set(2, 2, rom_text::silver); // "silver:"
    texts.set(3, 3, rom_text::bronze); // "bronze:"
    texts.set(4, 4, rom_text::pole); // "pole:"
    texts.set(17, 17, rom_text::bonus_points); // "bonus points"
    const gpr points = frame.local(0x50), line = frame.local(0x5C);
    for (int place = 0; place < 8; ++place) {
        texts.number(points, rom_text::number_format_42.address, frame.call(career_event_career_points, event, place));
        frame.call(sdk_sprintf, line, rom_text::number_text_6, place + 1, points); // "%d:%s"
        texts.set(5 + place, 5 + place, line);
    }
    for (int cup = 0; cup < 3; ++cup)
        texts.set(13 + cup, 13 + cup, texts.number(line, rom_text::number_format_43.address, frame.call(career_event_cup_points, event, cup)));
    texts.set(16, 16, texts.number(line, rom_text::number_format_44.address, frame.call(career_event_pole_points, event)));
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
    const bool grid = frame.call(career_track_is_qualified, frame.call(career_event_current_track, frame.call(career_current_event, globals::career))) != 0;
    texts.set(0, 0, address(grid ? rom_text::grid_order.address : rom_text::event_standings_2.address)); // "grid order", "event standings"
    const uint32_t own_format = grid ? rom_text::number_text_7.address : rom_text::number_text_9.address, rival_format = grid ? rom_text::number_text_8.address : rom_text::number_text_10.address, // "%d %s"
        points_format = grid ? rom_text::number_format_45.address : rom_text::number_format_46.address;
    const gpr line = frame.local(0x70);
    for (int place = 0; place < 8; ++place) {
        const auto car = [&] { return frame.call(grid ? career_grid_car : career_standings_car, globals::career, place); };
        const int name = 1 + place, car_name = 9 + place, points = 17 + place;
        const int32_t team = frame.call(career_car_team_id, car());
        const int32_t model = frame.call(career_car_model, car());
        if (int32_t(frame.call(career_car_model, frame.call(career_own_car, globals::career))) == model) {
            const gpr driver = frame.call(career_driver_name, frame.call(career_driver, globals::career));
            frame.call(sdk_sprintf, line, address(own_format), place + 1, driver);
            color(frame, texts.text(name), own);
            color(frame, texts.text(car_name), own);
        } else {
            const gpr team_name = frame.call(career_team_name, frame.call(career_team_by_id, globals::career, team));
            frame.call(sdk_sprintf, line, address(rival_format), place + 1, team_name);
        }
        texts.set(name, name, line);
        texts.set(car_name, car_name, frame.call(career_car_name, car()));
        const int32_t scored = grid ? frame.call(career_car_points, globals::career, frame.call(career_car_model, car()))
                                    : frame.call(career_standings_points_at, globals::career, place);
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
    const auto team_id = [&] { return int32_t(frame.call(career_team_id, globals::menu_selected_team(rdram))); };
    constexpr int table_bytes = story_lines * 4;
    const uint32_t table = uint32_t(team_id() + int32_t(globals::message_offset(rdram))) * table_bytes;
    frame.call(cartridge_read, globals::story_line_offsets, string_rom + stories + table, string_rom_end, table_bytes);
    const auto line = [](int index) { return address(globals::story_lines.address + index * line_bytes); };
    for (int i = 0; i < story_lines; ++i)
        frame.call(cartridge_read, line(i), string_rom + uint32_t(MEM_W(i * 4, globals::story_line_offsets)), string_rom_end, line_bytes);
    for (int i = 0; i < story_lines; ++i) {
        texts.set(i, i, line(i));
        color(frame, texts.text(i), light);
    }
    frame.call(details_load_team_helmet_and_logo, details, globals::menu_selected_team(rdram));
    const auto load = [&](int image, int art) {
        const gpr team = address(globals::team_art.address + uint32_t(team_id()) * art_bytes);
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
        const gpr entry = address(globals::team_art.address + uint32_t(frame.call(career_team_id, team)) * art_bytes);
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
    texts.set(0, 0, rom_text::if_you_wish_to_use_rumble_paks); // "If you wish to use Rumble paks"
    texts.set(1, 1, rom_text::please_insert_them_now); // "please insert them now."
    color(frame, texts.text(0), light);
    color(frame, texts.text(1), light);
}

// float_truncate(float): its integer part, for the callers that split a
// time into minutes and seconds.
extern "C" void float_truncate(uint8_t*, recomp_context* ctx) {
    ctx->r2 = TRUNC_W_S(ctx->f12.fl);
}
