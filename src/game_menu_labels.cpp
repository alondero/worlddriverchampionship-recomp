#include "game_menu.h"

extern "C" {
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, cell width: set
void career_team_name(uint8_t*, recomp_context*); // team: its name
void career_team_lends_car(uint8_t*, recomp_context*); // team: whether it lends any car
void career_track_course_name(uint8_t*, recomp_context*); // track: its course's name
void menu_page_open(uint8_t*, recomp_context*); // menu: open the page at `next_page`
void career_series_team_count(uint8_t*, recomp_context*); // career: teams in its series
void career_team_by_id(uint8_t*, recomp_context*); // career, id: team
void career_track_by_id(uint8_t*, recomp_context*); // career, index: track
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// The labels of a menu page: their texts, and how they leave to the left and
// come back with those of the next page. src/game_menu_lists.cpp has two more
// of the lists, src/game_menu_art.cpp draws them. Game thread; a0 is the menu.
namespace {
using namespace wdc::menu;

// Line 0 of the lines of every page: s32 page, u8 flag, u32 text.
constexpr uint32_t page_entries = 0x80098FB8, entry_bytes = 12;
constexpr int entry_text = 8;

// One car for each team, the GT1 teams first. The lists outside the career
// show these names, not the teams'.
constexpr uint32_t team_car_names = 0x80098E04;
constexpr int gt1_count = 8, gt2_count = 7;
constexpr int other_series_line = 9; // the label that names the series R changes to
constexpr gpr gt1_text = address(0x8009F0E0), gt2_text = address(0x8009F0E4);       // "GT1", "GT2"
constexpr gpr lending = address(0x8009F100), not_lending = address(0x8009F104);     // "^%s", " %s"

constexpr int indents = 0x17B4, most = 10;                // s32[10]: pixels each label is moved
constexpr int first_moving = 0x17DC, end_moving = 0x17E0; // s32: labels that move one by one
constexpr int step = 0x17E8;                              // s32
enum Move : int32_t { LeaveTogether = 0, LeaveOneByOne = 1, EnterTogether = 2, EnterOneByOne = 3, Still = 4 };
// Two equal tables of s32[24], 199 pixels in all.
constexpr uint32_t single_slide = 0x8009982C, joint_slide = 0x8009988C;
constexpr int slide_steps = 24;

gpr menu_argument(recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Menu::bytes, 4);
    return ctx->r4;
}

// Fills `count` labels. `string` gets the index.
void fill(uint8_t* rdram, const Frame& frame, gpr menu, auto&& string) {
    for (int32_t i = 0; i < int32_t(MEM_W(Menu::count, menu)); ++i) {
        const gpr text = label(menu, i);
        frame.call(text_set_small, text, i, string(i), 0);
        color(frame, text, light);
        widen(rdram, frame, menu, text);
    }
}

int32_t slide(uint8_t* rdram, uint32_t table, int32_t at) {
    const gpr pixels = address(table + uint32_t(at) * 4);
    wdc_require_guest_range(pixels, 4, 4);
    return MEM_W(0, pixels);
}

// Moves the labels that are on their way and lets one more start. False when
// the last one has arrived.
bool slide_one_by_one(uint8_t* rdram, gpr menu, bool leaving) {
    const auto get = [&](int field) { return int32_t(MEM_W(field, menu)); };
    if (get(end_moving) == get(first_moving)) return false;
    if (get(first_moving) + get(step) >= slide_steps) MEM_W(first_moving, menu) = get(first_moving) + 1;
    for (int32_t i = get(first_moving); i < get(end_moving); ++i) {
        wdc_require_guest_index(i, most);
        const gpr indent = ADD32(menu, indents + i * 4);
        const int32_t taken = get(step) - i;
        MEM_W(0, indent) = leaving ? MEM_W(0, indent) - slide(rdram, single_slide, taken)
                                   : MEM_W(0, indent) + slide(rdram, single_slide, slide_steps - 1 - taken);
    }
    MEM_W(step, menu) = get(step) + 1;
    if (get(end_moving) < get(Menu::count)) MEM_W(end_moving, menu) = get(end_moving) + 1;
    return true;
}
}

// menu_labels_set_page_lines(menu): gives the labels the page's own lines. A page without
// lines keeps the old texts and width.
extern "C" void menu_labels_set_page_lines(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x28);
    const gpr lines = page_lines(MEM_W(0, current_page));
    MEM_W(Menu::count, menu) = MEM_W(4, lines);
    if (MEM_W(Menu::count, menu) == 0) return;
    MEM_W(Menu::width, menu) = 0;
    const uint32_t first = MEM_W(0, lines);
    fill(rdram, frame, menu, [&](int32_t i) {
        const gpr entry = address(page_entries + (first + uint32_t(i)) * entry_bytes);
        wdc_require_guest_range(entry, entry_bytes, 4);
        return MEM_W(entry_text, entry);
    });
    add_margin(rdram, menu);
}

// menu_labels_move_together(menu): lets the other labels follow the first while all move together.
extern "C" void menu_labels_move_together(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const int32_t labels = MEM_W(Menu::count, menu), move = MEM_W(Menu::transition, menu);
    if (move != LeaveTogether && move != EnterTogether || labels < 2) return;
    wdc_require_guest_index(labels - 1, most);
    for (int32_t i = 1; i < labels; ++i) MEM_W(indents + i * 4, menu) = MEM_W(indents, menu);
}

// menu_labels_list_teams(menu): lists the teams of one series outside the career, each
// by the name of a car, and the name of the other series.
extern "C" void menu_labels_list_teams(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x28);
    const auto gt2 = [&] { return MEM_BU(Menu::gt2, menu) != 0; };
    const int first = gt2() ? gt1_count : 0;
    MEM_W(Menu::width, menu) = 0;
    MEM_W(Menu::count, menu) = gt2() ? gt2_count : gt1_count;
    fill(rdram, frame, menu, [&](int32_t i) { return MEM_W((first + i) * 4, address(team_car_names)); });
    add_margin(rdram, menu);
    const gpr other = label(menu, other_series_line);
    frame.call(text_set_small, other, other_series_line, gt2() ? gt1_text : gt2_text, 0);
    color(frame, other, light);
}

// menu_labels_list_career_teams(menu): lists the teams of the career's series and marks the
// ones that lend the driver a car.
extern "C" void menu_labels_list_career_teams(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x88);
    const gpr line = frame.local(0x54);
    MEM_W(Menu::count, menu) = frame.call(career_series_team_count);
    MEM_W(Menu::width, menu) = 0;
    fill(rdram, frame, menu, [&](int32_t i) {
        gpr team = frame.call(career_team_by_id, career, i);
        if (MEM_W(0, series) == 0) team = frame.call(career_team_by_id, career, i + gt1_teams);
        const gpr format = frame.call(career_team_lends_car, team) != 0 ? lending : not_lending;
        frame.call(sdk_sprintf, line, format, frame.call(career_team_name, team));
        return line;
    });
    add_margin(rdram, menu);
}

// menu_labels_list_courses(menu): lists the ten courses. A course's tracks follow each
// other, six for all but the last.
extern "C" void menu_labels_list_courses(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(Menu::count, menu) = 10;
    MEM_W(Menu::width, menu) = 0;
    fill(rdram, frame, menu, [&](int32_t course) {
        return frame.call(career_track_course_name, frame.call(career_track_by_id, career, course * 6));
    });
    add_margin(rdram, menu);
}

// menu_labels_slide_out_and_in(menu): one step of the labels' way out or in, 24 for each
// label. When the last is out, the next page opens and its labels come in.
extern "C" void menu_labels_slide_out_and_in(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = menu_argument(ctx);
    const Frame frame(rdram, ctx, 0x18);
    const int32_t taken = MEM_W(step, menu);
    const auto open = [&](Move next) {
        MEM_W(Menu::transition, menu) = next;
        MEM_W(step, menu) = 0;
        if (next == EnterOneByOne) {
            MEM_W(first_moving, menu) = 0;
            MEM_W(end_moving, menu) = 1;
        }
        frame.call(menu_page_open, menu);
    };
    const auto first_label = [&](int32_t pixels) {
        MEM_W(step, menu) = taken + 1;
        MEM_W(indents, menu) = MEM_W(indents, menu) + pixels;
    };
    switch (int32_t(MEM_W(Menu::transition, menu))) {
    case LeaveTogether:
        if (taken >= slide_steps) open(EnterTogether);
        else first_label(-slide(rdram, joint_slide, taken));
        break;
    case EnterTogether:
        if (taken >= slide_steps) MEM_W(Menu::transition, menu) = Still;
        else first_label(slide(rdram, joint_slide, slide_steps - 1 - taken));
        break;
    case LeaveOneByOne:
        if (!slide_one_by_one(rdram, menu, true)) open(EnterOneByOne);
        break;
    case EnterOneByOne:
        if (!slide_one_by_one(rdram, menu, false)) MEM_W(Menu::transition, menu) = Still;
        break;
    }
}
