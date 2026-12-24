#include "game_track_panel.h"

#include <iterator>
#include <span>

extern "C" {
void func_80051114(uint8_t*, recomp_context*); // text, y, centre x: draw
void func_800563F0(uint8_t*, recomp_context*); // car: model
void func_80056968(uint8_t*, recomp_context*); // team: id
void func_80056F4C(uint8_t*, recomp_context*); // track: its course's name
void func_80056F88(uint8_t*, recomp_context*); // track: course
void func_80056FB8(uint8_t*, recomp_context*); // track: layout, 0 to 2
void func_80056FDC(uint8_t*, recomp_context*); // track: runs in reverse
void func_80057024(uint8_t*, recomp_context*); // track: laps
void func_80057414(uint8_t*, recomp_context*); // event: id
void func_800574B8(uint8_t*, recomp_context*); // event, round: track
void func_800574CC(uint8_t*, recomp_context*); // event: the current round's track
void func_80057508(uint8_t*, recomp_context*); // event: rounds
void func_80057624(uint8_t*, recomp_context*); // event: best cup, 0 gold to 3 none
void func_8005CD64(uint8_t*, recomp_context*); // panel: draws the pictures and the frame
void func_800603D0(uint8_t*, recomp_context*); // panel, track, picture: loads the track's picture
void func_80060498(uint8_t*, recomp_context*); // panel, picture: loads the event's picture
void func_80066A04(uint8_t*, recomp_context*); // career: own car
void func_80066D54(uint8_t*, recomp_context*); // career: current event
void func_80067254(uint8_t*, recomp_context*); // career, model: place in the event's standings
void func_800673FC(uint8_t*, recomp_context*); // career, index: track
void func_80068320(uint8_t*, recomp_context*); // : laps chosen for a versus race
void func_800691DC(uint8_t*, recomp_context*); // career, index: chooses the quick race track
void func_8006CA1C(uint8_t*, recomp_context*); // image, palette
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
constexpr uint32_t team_pictures = 0x800957BC, owner_names = 0x800956CC, team_cities = 0x80095708; // s32, char*, char*
constexpr uint32_t course_palettes = 0x800959A0; // s32 ROM start and end
constexpr uint32_t course_pictures = 0x800959F0; // s32[3], one for each layout
constexpr uint32_t event_pictures = 0x80095A68;  // s32
constexpr int first_gt1_event = 10;

constexpr int wide_venues = 9; // venues 0 to 8 have six layouts, the last one four
constexpr int venue_layouts = 6, last_venue_layouts = 4;
constexpr int versus_track_page = 4;

gpr element(uint32_t table, int32_t index) { return address(table + uint32_t(index) * 4); }
gpr current_event(const Frame& frame) { return frame.call(func_80066D54, career); }
int32_t rounds(const Frame& frame) { return frame.call(func_80057508, current_event(frame)); }

// "course A", or "course AR" for one that runs in reverse. `track` looks the
// track up each time, as the ROM does.
gpr track_title(const View& view, gpr out, gpr forwards, gpr reversed, auto&& track) {
    const gpr pattern = view.frame.call(func_80056FDC, track()) != 0 ? reversed : forwards;
    const gpr course = view.frame.call(func_80056F4C, track());
    return view.format(out, pattern, course, view.frame.call(func_80056FB8, track()) + 'A');
}

// A race stored in the ROM: its track, laps and title.
struct StoredRace { int track; uint32_t laps, title; };
constexpr StoredRace replays[] = {
    {1, 0x8009FD14, 0x8009FD1C},    // "3 laps", "Seasons Cup"
    {0xE, 0x8009FD28, 0x8009FD30},  // "5 laps", "Driver's Challenge"
    {0x30, 0x8009FD44, 0x8009FD4C}, // "2 laps", "versus"
};
constexpr StoredRace ghosts[] = {
    {0x30, 0x8009FD70, 0x8009FD78}, // "2 laps", "Kyoto A"
    {0x1E, 0x8009FD80, 0x8009FD88}, // "2 laps", "Rome A"
    {0x37, 0x8009FD90, 0x8009FD98}, // "5 laps", "Black Forest A"
    {6, 0x8009FDA8, 0x8009FDB0},    // "5 laps", "Les Gets A"
    {0x1A, 0x8009FDBC, 0x8009FDC4}, // "3 laps", "Lisbon A"
    {0x2A, 0x8009FDD0, 0x8009FDD8}, // "5 laps", "Zurich A"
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
        const gpr track = view.frame.call(func_800673FC, career, race.track);
        view.frame.call(func_800603D0, view.panel, track, view.back());
        view.write(1, slot + 1, address(race.laps));
        view.write(0, slot, address(race.title));
    }
    view.finish_texts();
}
}

// USA func_8005E088(panel): draws a stored race.
extern "C" void func_8005E088(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    const View view{rdram, frame, panel};
    frame.call(func_8005CD64, panel);
    frame.call(func_80051114, view.text(0), 87, view.get(Panel::x) + 60);
    frame.call(func_80051114, view.text(1), 142, view.get(Panel::x) + 60);
}

// USA func_8005E0E0(panel): draws the main page's advice about Rumble Paks,
// three lines to the right of the picture's own Rumble Pak.
extern "C" void func_8005E0E0(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, panel};
    frame.call(func_8005CD64, panel);
    for (int i = 0; i < 3; ++i) frame.call(func_80051114, view.text(i), 104 + i * 10, view.get(Panel::x) + 76);
}

// USA func_8005E148(panel): the main page: "if using / rumble paks, / insert now".
extern "C" void func_8005E148(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t advice[] = {0x8009FA30, 0x8009FA3C, 0x8009FA4C};
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x30);
    const View view{rdram, frame, panel};
    view.load_picture(view.back(), rumble_picture);
    view.load_palette(view.back(), rumble_palette);
    for (int i = 0; i < 3; ++i) view.write(i, address(advice[i]));
    view.color_texts(3, light);
}

// USA func_8005E248(panel): the selected team: its badge, owner and city.
extern "C" void func_8005E248(uint8_t* rdram, recomp_context* ctx) {
    constexpr int slot = 20;
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x38);
    const View view{rdram, frame, panel};
    const int32_t team = frame.call(func_80056968, MEM_W(0, wdc::menu::selected_team));
    view.load_picture(view.back(), MEM_W(0, element(team_pictures, team)));
    view.load_palette(view.back(), team >= wdc::menu::gt1_teams ? gt1_team_palette : gt2_team_palette);
    view.write_baby(0, slot, MEM_W(0, element(owner_names, team)));
    view.write_baby(1, slot + 1, MEM_W(0, element(team_cities, team)));
    view.color_texts(2, light);
}

// USA func_8005E384(panel): the current event. Choice 0 is its picture with
// the best cup won; the others are its rounds. A choice outside these is put
// back and nothing is loaded.
extern "C" void func_8005E384(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t cup_names[] = {0x8009FA58, 0x8009FA64, 0x8009FA70}; // "gold cup", ...
    constexpr gpr no_cup = address(0x8009FA7C), race_format = address(0x8009FA84); // "race %d of %d"
    constexpr gpr forwards = address(0x8009FA9C), reversed = address(0x8009FA94);  // "%s %c", "%s %cR"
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
        frame.call(func_80060498, panel, view.back());
        const uint32_t cup = frame.call(func_80057624, current_event(frame));
        const bool won = cup < std::size(cup_names);
        view.write(1, won ? address(cup_names[cup]) : no_cup);
        if (won) view.load_cup(cup_pictures[cup]);
        view.show_cup(won);
        return;
    }
    const auto track = [&] {
        const gpr event = current_event(frame);
        return frame.call(func_800574B8, event, view.get(Panel::choice) - 1);
    };
    const gpr line = frame.local(0x44);
    const gpr shown = track();
    frame.call(func_800603D0, panel, shown, view.back());
    const int32_t back = view.back();
    frame.call(func_8006CA1C, view.picture(back), view.palette(back));
    view.set(Panel::texts_used, 2);
    const int32_t count = rounds(frame);
    view.write(0, view.format(line, race_format, view.get(Panel::choice), count));
    view.write(1, track_title(view, line, forwards, reversed, track));
    view.color_texts(2, grey);
}

// USA func_8005ECEC(panel): a track of the selected venue, which it also makes
// the quick race track, with its laps. A versus race has laps of its own.
extern "C" void func_8005ECEC(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr forwards = address(0x8009FB98), reversed = address(0x8009FB90);        // "%s %c", "%s %cr"
    constexpr gpr versus_laps = address(0x8009FBA0), track_laps = address(0x8009FBA8);   // "%d laps"
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x50);
    const View view{rdram, frame, panel};
    const int32_t venue = view.get(Panel::line);
    const int32_t layouts = venue < wide_venues ? venue_layouts : last_venue_layouts;
    view.set(Panel::choices, layouts);
    if (view.get(Panel::choice) < 0) view.set(Panel::choice, 0);
    if (view.get(Panel::choice) >= layouts) view.set(Panel::choice, layouts - 1);
    const int32_t index = venue * venue_layouts + view.get(Panel::choice);
    const auto track = [&] { return frame.call(func_800673FC, career, index); };
    const gpr line = frame.local(0x3C);
    frame.call(func_800691DC, career, index);
    const gpr shown = track();
    frame.call(func_800603D0, panel, shown, view.back());
    view.write(0, track_title(view, line, forwards, reversed, track));
    if (MEM_W(0, wdc::menu::current_page) == versus_track_page) {
        view.format(line, versus_laps, frame.call(func_80068320));
    } else {
        view.format(line, track_laps, frame.call(func_80057024, track()));
    }
    view.write(1, line);
    view.color_texts(2, light);
}

// USA func_8005F2C4(panel): the page of an event: its picture, then the six
// places for its rounds, each with a picture, a course and a layout letter.
// Places without a round get a picture with a cup and blank texts.
extern "C" void func_8005F2C4(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr laps_format = address(0x8009FBB0), tracks_format = address(0x8009FBB8);  // "%d laps", "%d tracks"
    constexpr gpr reversed = address(0x8009FBC4), forwards = address(0x8009FBC8);          // "%cr", "%c"
    constexpr gpr blank_course = address(0x8009FBCC), blank_letter = address(0x8009FBD0);  // " "
    constexpr int places = 6, courses = 2, letters = courses + places, texts = letters + places;
    constexpr int course_slot = 20, blank_slot = 22, letter_slot = 12;
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x78);
    const View view{rdram, frame, panel};
    const gpr line = frame.local(0x68);
    frame.call(func_80060498, panel, 0);
    const gpr first = frame.call(func_800574CC, current_event(frame));
    view.write(0, view.format(line, laps_format, frame.call(func_80057024, first)));
    view.write(1, view.format(line, tracks_format, rounds(frame)));
    int32_t place = 0;
    for (; place < rounds(frame); ++place) {
        const gpr track = frame.call(func_800574B8, current_event(frame), place);
        frame.call(func_800603D0, panel, track, place + 1);
        view.write_baby(courses + place, course_slot + place, frame.call(func_80056F4C, track));
        const gpr pattern = frame.call(func_80056FDC, track) != 0 ? reversed : forwards;
        view.format(line, pattern, frame.call(func_80056FB8, track) + 'A');
        view.write(letters + place, letter_slot + place, line);
    }
    view.set(Panel::texts_used, texts);
    for (; place < places; ++place) {
        view.load_palette(place + 1, pak_palette);
        view.load_picture(place + 1, no_race_picture);
        view.write_baby(courses + place, blank_slot + place, blank_course);
        view.write(letters + place, letter_slot + place, blank_letter);
    }
    view.finish_texts();
}

// USA func_8005F5A4(panel): the award after an event's last round, from the
// place of the player's car in the standings.
extern "C" void func_8005F5A4(uint8_t* rdram, recomp_context* ctx) {
    static constexpr uint32_t messages[][2] = {
        {0x8009FBD4, 0x8009FBE8}, // "Well done, you have", "won the gold cup."
        {0x8009FBFC, 0x8009FC10}, // silver
        {0x8009FC24, 0x8009FC38}, // bronze
        {0x8009FC4C, 0x8009FC5C}, // "You have failed", "to win any award."
    };
    constexpr uint32_t cups = std::size(cup_pictures);
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, panel};
    view.show_cup(false);
    frame.call(func_80060498, panel, view.back());
    const int32_t model = frame.call(func_800563F0, frame.call(func_80066A04, career));
    const uint32_t place = frame.call(func_80067254, career, model);
    const bool won = place < cups;
    if (won) view.load_cup(cup_pictures[place]);
    for (int i = 0; i < 2; ++i) view.write(i, address(messages[won ? place : cups][i]));
    view.show_cup(won);
    view.color_texts(2, gold);
    for (int i = 0; i < 2; ++i) view.shadow(i);
}

// USA func_8005FC04(panel): a line of the replay list.
extern "C" void func_8005FC04(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr load_from = address(0x8009FCF8), pak = address(0x8009FD04); // "load from", "controller pak"
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, panel};
    show_stored_race(view, view.get(Panel::line), replays, load_from, pak);
}

// USA func_8005FE44(panel): a line of the Time Attack ghost list. The page of a
// loaded ghost shows the same one, which is why it has a field of its own.
extern "C" void func_8005FE44(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr load_from = address(0x8009FD54), pak = address(0x8009FD60); // "load from", "controller pak"
    const gpr panel = panel_object(ctx->r4);
    const Frame frame(rdram, ctx, 0x28);
    const View view{rdram, frame, panel};
    show_stored_race(view, view.get(Panel::ghost_line), ghosts, load_from, pak);
}

// USA func_800603D0(panel, track, picture): loads the picture of a track's
// layout. A course has one palette for its three layouts.
extern "C" void func_800603D0(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4), track = ctx->r5;
    const int32_t picture = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, panel};
    const auto course = [&] { return uint32_t(frame.call(func_80056F88, track)); };
    const uint32_t start = course(), end = course();
    frame.call(func_80002060, view.palette(picture), MEM_W(0, address(course_palettes + start * 8)),
        MEM_W(4, address(course_palettes + end * 8)), 0);
    const uint32_t row = course();
    view.load_picture(picture, MEM_W(0, element(course_pictures, row * 3 + frame.call(func_80056FB8, track))));
}

// USA func_80060498(panel, picture): loads the picture of the current event.
extern "C" void func_80060498(uint8_t* rdram, recomp_context* ctx) {
    const gpr panel = panel_object(ctx->r4);
    const int32_t picture = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const View view{rdram, frame, panel};
    const int32_t event = frame.call(func_80057414, current_event(frame));
    view.load_picture(picture, MEM_W(0, element(event_pictures, event)));
    view.load_palette(picture, event >= first_gt1_event ? gt1_event_palette : gt2_event_palette);
}
