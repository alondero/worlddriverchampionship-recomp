#include "game_track_panel.h"
#include "guest_globals.h"
#include "guest_texts.h"

#include <iterator>
#include <span>

extern "C" {
void text_draw_centered(uint8_t*, recomp_context*); // text, y, centre x: draw
void career_car_model(uint8_t*, recomp_context*); // car: model
void career_team_id(uint8_t*, recomp_context*); // team: id
void career_track_course_name(uint8_t*, recomp_context*); // track: its course's name
void career_track_course(uint8_t*, recomp_context*); // track: course
void career_track_layout(uint8_t*, recomp_context*); // track: layout, 0 to 2
void career_track_direction(uint8_t*, recomp_context*); // track: runs in reverse
void career_track_laps(uint8_t*, recomp_context*); // track: laps
void career_event_id(uint8_t*, recomp_context*); // event: id
void career_event_round_track(uint8_t*, recomp_context*); // event, round: track
void career_event_current_track(uint8_t*, recomp_context*); // event: the current round's track
void career_event_round_count(uint8_t*, recomp_context*); // event: rounds
void career_event_best_cup(uint8_t*, recomp_context*); // event: best cup, 0 gold to 3 none
void track_panel_draw_picture(uint8_t*, recomp_context*); // panel: draws the pictures and the frame
void track_panel_load_track_picture(uint8_t*, recomp_context*); // panel, track, picture: loads the track's picture
void track_panel_load_event_picture(uint8_t*, recomp_context*); // panel, picture: loads the event's picture
void career_own_car(uint8_t*, recomp_context*); // career: own car
void career_current_event(uint8_t*, recomp_context*); // career: current event
void career_standings_place(uint8_t*, recomp_context*); // career, model: place in the event's standings
void career_track_by_id(uint8_t*, recomp_context*); // career, index: track
void career_versus_laps(uint8_t*, recomp_context*); // : laps chosen for a versus race
void career_select_track(uint8_t*, recomp_context*); // career, index: chooses the quick race track
void image_set_palette(uint8_t*, recomp_context*); // image, palette
}

// What the track panel shows for tracks, events, teams, awards and stored
// races. src/game_track_panel_settings.cpp has its settings. Every loader
// fills the picture out of sight and the texts; the caller then brings it to
// the front. Game thread; a0 is the panel.
namespace {
using namespace wdc::track_panel;

constexpr Color gold{0xFF, 0x9C, 0x19}, grey{0xAF, 0xAF, 0xAF};

// Packed pictures in the ROM, with their palettes.
constexpr int32_t rumble_picture = 0x9B4E80, rumble_palette = 0x9B50E0;
constexpr int32_t pak_picture = 0xA1DDC0, no_race_picture = 0xA1DF70, pak_palette = 0xA1E6C0; // pak and no race
constexpr int32_t gt2_team_palette = 0xA189E0, gt1_team_palette = 0xA1A0B0;
constexpr int32_t gt2_event_palette = 0xA74B60, gt1_event_palette = 0xA79510;
constexpr int32_t cup_pictures[] = {0xA7BDA0, 0xA7B940, 0xA7B4A0}; // gold, silver, bronze

// Tables of the program, one entry for each team, course or event.
constexpr int first_gt1_event = 10;

constexpr int wide_venues = 9; // venues 0 to 8 have six layouts, the last one four
constexpr int venue_layouts = 6, last_venue_layouts = 4;
constexpr int versus_track_page = 4;

gpr element(uint32_t table, int32_t index) { return address(table + uint32_t(index) * 4); }
gpr current_event(const Frame& frame) { return frame.call(career_current_event, globals::career); }
int32_t rounds(const Frame& frame) { return frame.call(career_event_round_count, current_event(frame)); }

// "course A", or "course AR" for one that runs in reverse. `track` looks the
// track up each time, as the ROM does.
gpr track_title(const View& view, gpr out, gpr forwards, gpr reversed, auto&& track) {
    const gpr pattern = view.frame.call(career_track_direction, track()) != 0 ? reversed : forwards;
    const gpr course = view.frame.call(career_track_course_name, track());
    return view.format(out, pattern, course, view.frame.call(career_track_layout, track()) + 'A');
}

// A race stored in the ROM: its track, laps and title.
struct StoredRace { int track; uint32_t laps, title; };
constexpr StoredRace replays[] = {
    {1, rom_text::text_3_laps.address, rom_text::seasons_cup.address},    // "3 laps", "Seasons Cup"
    {0xE, rom_text::text_5_laps.address, rom_text::drivers_challenge.address},  // "5 laps", "Driver's Challenge"
    {0x30, rom_text::text_2_laps.address, rom_text::versus.address}, // "2 laps", "versus"
};
constexpr StoredRace ghosts[] = {
    {0x30, rom_text::text_2_laps_2.address, rom_text::kyoto_a.address}, // "2 laps", "Kyoto A"
    {0x1E, rom_text::text_2_laps_3.address, rom_text::rome_a.address}, // "2 laps", "Rome A"
    {0x37, rom_text::text_5_laps_2.address, rom_text::black_forest_a.address}, // "5 laps", "Black Forest A"
    {6, rom_text::text_5_laps_3.address, rom_text::les_gets_a.address},    // "5 laps", "Les Gets A"
    {0x1A, rom_text::text_3_laps_2.address, rom_text::lisbon_a.address}, // "3 laps", "Lisbon A"
    {0x2A, rom_text::text_5_laps_4.address, rom_text::zurich_a.address}, // "5 laps", "Zurich A"
};

// Line 0 loads from a Controller Pak; the others are the races above.
void show_stored_race(const View& view, uint32_t line, std::span<const StoredRace> races, gpr load_from, gpr pak) {
    constexpr int slot = 7;
    view.set(Panel::texts_used, 2);
    if (line == 0) {
        view.load_palette(view.back(), pak_palette);
        view.load_picture(view.back(), pak_picture);
        view.write(0, slot, load_from);
        view.write(1, slot + 1, pak);
    } else if (line <= races.size()) {
        const StoredRace& race = races[line - 1];
        const gpr track = view.frame.call(career_track_by_id, globals::career, race.track);
        view.frame.call(track_panel_load_track_picture, view.panel, track, view.back());
        view.write(1, slot + 1, address(race.laps));
        view.write(0, slot, address(race.title));
    }
    view.finish_texts();
}
}

// track_panel_draw_stored_race(panel): draws a stored race.
extern "C" void track_panel_draw_stored_race(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    const View view{rdram, frame, panel};
    frame.call(track_panel_draw_picture, panel);
    frame.call(text_draw_centered, view.text(0), 87, view.get(Panel::x) + 60);
    frame.call(text_draw_centered, view.text(1), 142, view.get(Panel::x) + 60);
}

// track_panel_draw_rumble_advice(panel): draws the main page's advice about Rumble Paks,
// three lines to the right of the picture's own Rumble Pak.
extern "C" void track_panel_draw_rumble_advice(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, panel};
    frame.call(track_panel_draw_picture, panel);
    for (int i = 0; i < 3; ++i) frame.call(text_draw_centered, view.text(i), 104 + i * 10, view.get(Panel::x) + 76);
}

// track_panel_load_rumble_advice(panel): the main page: "if using / rumble paks, / insert now".
extern "C" void track_panel_load_rumble_advice(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t advice[] = {rom_text::if_using.address, rom_text::rumble_paks.address, rom_text::insert_now.address};
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    const View view{rdram, frame, panel};
    view.load_picture(view.back(), rumble_picture);
    view.load_palette(view.back(), rumble_palette);
    for (int i = 0; i < 3; ++i) view.write(i, address(advice[i]));
    view.color_texts(3, light);
}

// track_panel_load_team(panel): the selected team: its badge, owner and city.
extern "C" void track_panel_load_team(uint8_t* rdram, recomp_context* ctx) {
    constexpr int slot = 20;
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x38);
    const View view{rdram, frame, panel};
    const int32_t team = frame.call(career_team_id, globals::menu_selected_team(rdram));
    view.load_picture(view.back(), AT_W(element(globals::team_pictures.address, team)));
    view.load_palette(view.back(), team >= wdc::menu::gt1_teams ? gt1_team_palette : gt2_team_palette);
    view.write_baby(0, slot, AT_W(element(globals::team_owner_names.address, team)));
    view.write_baby(1, slot + 1, AT_W(element(globals::team_cities.address, team)));
    view.color_texts(2, light);
}

// track_panel_load_event_or_round(panel): the current event. Choice 0 is its picture with
// the best cup won; the others are its rounds. A choice outside these is put
// back and nothing is loaded.
extern "C" void track_panel_load_event_or_round(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t cup_names[] = {rom_text::gold_cup.address, rom_text::silver_cup.address, rom_text::bronze_cup.address}; // "gold cup", ...
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x60);
    const View view{rdram, frame, panel};
    if (view.get(Panel::choice) < 0) {
        view.set(Panel::choice, 0);
        return;
    }
    const int32_t last = rounds(frame);
    view.set(Panel::choices, last + 1);
    if (view.get(Panel::choice) > last) {
        view.set(Panel::choice, last);
        return;
    }
    if (view.get(Panel::choice) == 0) {
        view.set(Panel::texts_used, 2);
        frame.call(track_panel_load_event_picture, panel, view.back());
        const uint32_t cup = frame.call(career_event_best_cup, current_event(frame));
        const bool won = cup < std::size(cup_names);
        view.write(1, won ? address(cup_names[cup]) : rom_text::no_cup);
        if (won) view.load_cup(cup_pictures[cup]);
        view.show_cup(won);
        return;
    }
    const auto track = [&] {
        const gpr event = current_event(frame);
        return frame.call(career_event_round_track, event, view.get(Panel::choice) - 1);
    };
    const gpr line = frame.local(0x44);
    const gpr shown = track();
    frame.call(track_panel_load_track_picture, panel, shown, view.back());
    const int32_t back = view.back();
    frame.call(image_set_palette, view.picture(back), view.palette(back));
    view.set(Panel::texts_used, 2);
    const int32_t count = rounds(frame);
    view.write(0, view.format(line, rom_text::race_number_of_number_2, view.get(Panel::choice), count));
    view.write(1, track_title(view, line, rom_text::text_char, rom_text::text_char_r, track));
    view.color_texts(2, grey);
}

// track_panel_load_venue_track(panel): a track of the selected venue, which it also makes
// the quick race track, with its laps. A versus race has laps of its own.
extern "C" void track_panel_load_venue_track(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x50);
    const View view{rdram, frame, panel};
    const int32_t venue = view.get(Panel::line);
    const int32_t layouts = venue < wide_venues ? venue_layouts : last_venue_layouts;
    view.set(Panel::choices, layouts);
    if (view.get(Panel::choice) < 0) view.set(Panel::choice, 0);
    if (view.get(Panel::choice) >= layouts) view.set(Panel::choice, layouts - 1);
    const int32_t index = venue * venue_layouts + view.get(Panel::choice);
    const auto track = [&] { return frame.call(career_track_by_id, globals::career, index); };
    const gpr line = frame.local(0x3C);
    frame.call(career_select_track, globals::career, index);
    const gpr shown = track();
    frame.call(track_panel_load_track_picture, panel, shown, view.back());
    view.write(0, track_title(view, line, rom_text::text_char_2, rom_text::text_char_r_2, track));
    if (globals::menu_page(rdram) == versus_track_page) {
        view.format(line, rom_text::number_laps, frame.call(career_versus_laps));
    } else {
        view.format(line, rom_text::number_laps_2, frame.call(career_track_laps, track()));
    }
    view.write(1, line);
    view.color_texts(2, light);
}

// track_panel_load_event_page(panel): the page of an event: its picture, then the six
// places for its rounds, each with a picture, a course and a layout letter.
// Places without a round get a picture with a cup and blank texts.
extern "C" void track_panel_load_event_page(uint8_t* rdram, recomp_context* ctx) {
    constexpr int places = 6, courses = 2, letters = courses + places, texts = letters + places;
    constexpr int course_slot = 20, blank_slot = 22, letter_slot = 12;
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x78);
    const View view{rdram, frame, panel};
    const gpr line = frame.local(0x68);
    frame.call(track_panel_load_event_picture, panel, 0);
    const gpr first = frame.call(career_event_current_track, current_event(frame));
    view.write(0, view.format(line, rom_text::number_laps_3, frame.call(career_track_laps, first)));
    view.write(1, view.format(line, rom_text::number_tracks, rounds(frame)));
    int32_t place = 0;
    for (; place < rounds(frame); ++place) {
        const gpr track = frame.call(career_event_round_track, current_event(frame), place);
        frame.call(track_panel_load_track_picture, panel, track, place + 1);
        view.write_baby(courses + place, course_slot + place, frame.call(career_track_course_name, track));
        const gpr pattern = frame.call(career_track_direction, track) != 0 ? rom_text::char_r : rom_text::char_text;
        view.format(line, pattern, frame.call(career_track_layout, track) + 'A');
        view.write(letters + place, letter_slot + place, line);
    }
    view.set(Panel::texts_used, texts);
    for (; place < places; ++place) {
        view.load_palette(place + 1, pak_palette);
        view.load_picture(place + 1, no_race_picture);
        view.write_baby(courses + place, blank_slot + place, rom_text::space_10);
        view.write(letters + place, letter_slot + place, rom_text::space_11);
    }
    view.finish_texts();
}

// track_panel_load_award(panel): the award after an event's last round, from the
// place of the player's car in the standings.
extern "C" void track_panel_load_award(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t messages[][2] = {
        {rom_text::well_done_you_have.address, rom_text::won_the_gold_cup.address}, // "Well done, you have", "won the gold cup."
        {rom_text::well_done_you_have_2.address, rom_text::won_the_silver_cup.address}, // silver
        {rom_text::well_done_you_have_3.address, rom_text::won_the_bronze_cup.address}, // bronze
        {rom_text::you_have_failed.address, rom_text::to_win_any_award.address}, // "You have failed", "to win any award."
    };
    constexpr uint32_t cups = std::size(cup_pictures);
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, panel};
    view.show_cup(false);
    frame.call(track_panel_load_event_picture, panel, view.back());
    const int32_t model = frame.call(career_car_model, frame.call(career_own_car, globals::career));
    const uint32_t place = frame.call(career_standings_place, globals::career, model);
    const bool won = place < cups;
    if (won) view.load_cup(cup_pictures[place]);
    for (int i = 0; i < 2; ++i) view.write(i, address(messages[won ? place : cups][i]));
    view.show_cup(won);
    view.color_texts(2, gold);
    for (int i = 0; i < 2; ++i) view.shadow(i);
}

// track_panel_load_replay_line(panel): a line of the replay list.
extern "C" void track_panel_load_replay_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, panel};
    show_stored_race(view, view.get(Panel::line), replays, rom_text::load_from, rom_text::controller_pak);
}

// track_panel_load_ghost_line(panel): a line of the Time Attack ghost list. The page of a
// loaded ghost shows the same one, which is why it has a field of its own.
extern "C" void track_panel_load_ghost_line(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, panel};
    show_stored_race(view, view.get(Panel::ghost_line), ghosts, rom_text::load_from_2, rom_text::controller_pak_2);
}

// track_panel_load_track_picture(panel, track, picture): loads the picture of a track's
// layout. A course has one palette for its three layouts.
extern "C" void track_panel_load_track_picture(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4), track = ctx->r5;
    const int32_t picture = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, panel};
    const auto course = [&] { return uint32_t(frame.call(career_track_course, track)); };
    constexpr int range_start = 0x0, range_end = 0x4, range_bytes = 8; // s32 ROM addresses
    const uint32_t start = course(), end = course();
    frame.call(cartridge_read, view.palette(picture), MEM_W(range_start, address(globals::course_palettes.address + start * range_bytes)),
        MEM_W(range_end, address(globals::course_palettes.address + end * range_bytes)), 0);
    const uint32_t row = course();
    view.load_picture(picture, AT_W(element(globals::course_pictures.address, row * 3 + frame.call(career_track_layout, track))));
}

// track_panel_load_event_picture(panel, picture): loads the picture of the current event.
extern "C" void track_panel_load_event_picture(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const int32_t picture = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, panel};
    const int32_t event = frame.call(career_event_id, current_event(frame));
    view.load_picture(picture, AT_W(element(globals::event_pictures.address, event)));
    view.load_palette(picture, event >= first_gt1_event ? gt1_event_palette : gt2_event_palette);
}
