#include "game_details.h"
#include "guest_globals.h"

extern "C" {
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void text_draw(uint8_t*, recomp_context*); // text, x, y
void text_draw_centered(uint8_t*, recomp_context*); // text, y, centre x (0: the picture's): draw
void text_draw_right_aligned(uint8_t*, recomp_context*); // text, right x, y: draw
void career_car_top_speed_bar(uint8_t*, recomp_context*); // car: top speed rating, 0 to 10
void career_car_acceleration_bar(uint8_t*, recomp_context*); // car: acceleration rating, 0 to 10
void career_car_handling_bar(uint8_t*, recomp_context*); // car: handling rating, 0 to 10
void career_car_weight_bar(uint8_t*, recomp_context*); // car: weight rating, 0 to 10
void career_own_car(uint8_t*, recomp_context*); // career: own car
void career_driver_is_employed(uint8_t*, recomp_context*); // career: a driver is signed
void details_draw_frame(uint8_t*, recomp_context*); // details panel: draws its frame and sets the scissor to its inside
void image_set_color(uint8_t*, recomp_context*); // image, red, green, blue
void image_draw_upright_line(uint8_t*, recomp_context*); // image, x, y, width, height: draw it turned a quarter
void image_draw(uint8_t*, recomp_context*); // image, x, y, flip x, flip y: draw
void image_draw_part_of_width(uint8_t*, recomp_context*); // image, x, y, first column, width: draw part of the width
void image_draw_in_tiles(uint8_t*, recomp_context*); // image, x, y, count, tile width, tile height: draw
}

// Draws the details panel: a frame with scroll buttons, then the texts of the
// open page, each at its own place below the scrolled line 0. Coordinates are
// picture pixels; the text rows are 7 apart. details_draw picks the drawer.
namespace {
using namespace wdc::menu;

constexpr int row = 7, left_edge = 0x6E, middle = 0xC8;
constexpr int panel_x = 0x68, panel_width = 0xC2, panel_rows = 0x25; // of the frame
constexpr int menu_lines = 0x1E0;
constexpr Color mark_off{0x14, 0x46, 0x14}, mark_on{0x14, 0xC8, 0x14};
constexpr int mark_width = 6, rating_x = 0xAA;
constexpr recomp_func_t* ratings[] = {career_car_top_speed_bar, career_car_acceleration_bar, career_car_handling_bar, career_car_weight_bar};

class Panel {
public:
    Panel(uint8_t* rdram, const Frame& frame, gpr panel) : rdram(rdram), frame(frame), panel(panel) {
        wdc_require_guest_range(panel, Details::bytes, 4);
        frame.call(details_draw_frame, panel);
    }
    // Every y counts from the scrolled text line 0.
    int32_t at(int y) const { return uint32_t(MEM_W(Details::text_y, panel)) + y; }
    gpr text(int index) const { return details_text(panel, index); }
    void left(int index, int32_t x, int y) const { frame.call(text_draw, text(index), x, at(y)); }
    void right(int index, int32_t x, int y) const { frame.call(text_draw_right_aligned, text(index), x, at(y)); }
    void centre(int index, int32_t x, int y) const { frame.call(text_draw_centered, text(index), at(y), x); }
    void image(int offset, int32_t x, int y) const { frame.call(image_draw, ADD32(panel, offset), x, at(y), 0, 0); }
    int32_t width(int index) const { return frame.call(text_pixel_width, text(index)); }
    // Four rows of ten marks: top speed, acceleration, handling and weight.
    void draw_ratings(int first_y, auto car) const {
        const gpr marks = ADD32(panel, Details::rating);
        const auto tint = [&](Color value) { frame.call(image_set_color, marks, value.red, value.green, value.blue); };
        tint(mark_off);
        for (int i = 0; i < 4; ++i) image(Details::rating, rating_x, first_y + i * row);
        tint(mark_on);
        for (int i = 0; i < 4; ++i) {
            const int32_t rating = frame.call(ratings[i], car());
            frame.call(image_draw_in_tiles, marks, rating_x, at(first_y + i * row), 1, rating * mark_width, 2);
        }
    }

private:
    uint8_t* rdram;
    const Frame& frame;
    gpr panel;
};
}

// details_draw_track_records(details): a track's records: lap time, race time and top
// speed, each with its holder's name above.
extern "C" void details_draw_track_records(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Panel panel(rdram, frame, ctx->r4);
    panel.left(0, left_edge, 18);
    panel.left(1, left_edge, 2);
    panel.left(2, 0xB2, 17);
    panel.left(3, left_edge, 53);
    panel.left(4, left_edge, 37);
    panel.left(5, 0xB6, 52);
    panel.left(6, left_edge, 88);
    panel.left(7, left_edge, 72);
    panel.left(8, 0xA0, 87);
    panel.left(9, panel.width(8) + 0xA2, 95); // the unit
}

// details_draw_career(details): the career: points and rank, and for a signed
// driver the team's name, the own car's ratings and the cups won.
extern "C" void details_draw_career(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    const Panel panel(rdram, frame, details);
    panel.image(Details::logo_backing, 0xF5, 2);
    panel.left(0, left_edge, 15);
    panel.left(1, 0x73, 22);
    panel.left(2, left_edge, 29);
    panel.left(3, 0xF7, 4);
    panel.left(5, ((0x28 - panel.width(5)) >> 1) + 0xF2, 15);
    for (int i = 0; i < 3; ++i) panel.right(6 + i, MEM_W(Details::points_width, details) + 0xA4, 15 + i * row);

    if (frame.call(career_driver_is_employed, globals::career) == 0) return;
    // The team's name, on the right end of a bar and its outline.
    for (int bar : {Details::name_bar, Details::name_outline}) {
        const int32_t first = 0x96 - panel.width(4), columns = panel.width(4) + 0xA;
        frame.call(image_draw_part_of_width, ADD32(details, bar), 0x69, panel.at(2), first, columns);
    }
    panel.left(4, left_edge, 3);
    panel.image(Details::helmet, 0xD1, 2);
    panel.right(9, 0xF0, 37);
    panel.left(10, 0x7C, 44);
    panel.left(11, left_edge, 51);
    panel.left(12, 0x82, 58);
    panel.left(13, 0x8A, 65);
    panel.draw_ratings(46, [&] { return frame.call(career_own_car, globals::career); });
    panel.image(Details::logo_backing, 0xF5, 37);
    panel.image(Details::logo, 0xF5, 37);
    panel.image(Details::gold_cup, 0x6E, 72);
    panel.image(Details::silver_cup, 0x91, 72);
    panel.image(Details::bronze_cup, 0xB4, 72);
    panel.left(14, 0xE9, 72);
    panel.left(15, 0xE6, 79);
    panel.centre(16, 0x7E, 86);
    panel.centre(17, 0xA1, 86);
    panel.centre(18, 0xC4, 86);
    panel.centre(19, 0xF9, 86);
}

// details_draw_car(details, car): a car's details, as details_set_car set them.
// The torque, texts 6 and 16, is never drawn.
extern "C" void details_draw_car(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    const Panel panel(rdram, frame, ctx->r4);
    if (frame.call(career_car_is_available, car) == 0) {
        panel.left(0, left_edge, 2); // availability
        panel.left(24, 0xAA, 2);
    }
    panel.left(1, 0x7C, 9);
    panel.left(2, left_edge, 16);
    panel.left(3, 0x82, 23);
    panel.left(4, 0x8A, 30);
    constexpr int captions[] = {5, 7, 8, 10, 11, 12, 13, 14}, team = 9;
    for (int i = 0; i < 8; ++i) {
        if (i == 3) panel.centre(team, middle, 37);
        panel.right(captions[i], 0xA0, 44 + i * row);
    }
    constexpr int values[] = {15, 17, 18, 19, 20, 21, 22, 23};
    for (int i = 0; i < 8; ++i) panel.left(values[i], 0xA5, 44 + i * row);
    panel.draw_ratings(11, [&] { return car; });
    panel.image(Details::logo_backing, 0xF5, 2);
    panel.image(Details::logo, 0xF5, 2);
}

// details_draw_event_points(details): an event's points: the first eight places in two
// columns, then the bonuses for a cup and for the pole.
extern "C" void details_draw_event_points(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Panel panel(rdram, frame, ctx->r4);
    panel.left(0, 0x75, 2);
    panel.left(17, 0xD7, 2);
    for (int i = 0; i < 4; ++i) panel.right(1 + i, 0xE6, 9 + i * row);
    for (int i = 0; i < 4; ++i) panel.left(5 + i, left_edge, 9 + i * row);
    for (int i = 0; i < 4; ++i) panel.left(9 + i, 0x9B, 9 + i * row);
    for (int i = 0; i < 4; ++i) panel.left(13 + i, 0xE9, 9 + i * row);
}

// details_draw_grid_or_standings(details): the grid or the standings: for each of eight
// drivers a name, and the car and the points in the row below.
extern "C" void details_draw_grid_or_standings(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Panel panel(rdram, frame, ctx->r4);
    panel.centre(0, middle, 2);
    constexpr int rows[] = {9, 23, 39, 55, 74, 90, 109, 125};
    for (int i = 0; i < 8; ++i) {
        panel.left(1 + i, left_edge, rows[i]);
        panel.left(9 + i, 0x78, rows[i] + row);
        panel.right(17 + i, 0x10E, rows[i] + row);
    }
}

// details_draw_team_story(details): a team's story in fifteen lines, around its
// flag, a portrait and its helmet.
extern "C" void details_draw_team_story(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const Panel panel(rdram, frame, details);
    const auto five_lines = [&](int first, int32_t x) {
        for (int i = first; i < first + 5; ++i) panel.left(i, x, 2 + i * row);
    };
    panel.image(Details::flag, 0xF5, 6);
    five_lines(0, left_edge);
    frame.call(image_draw_in_tiles, ADD32(details, Details::portrait), left_edge, panel.at(37), 2, 32, 32);
    five_lines(5, 0x96);
    panel.image(Details::helmet, 0xF5, 72);
    five_lines(10, left_edge);
}

// details_draw_pak_advice(details): what a Controller Pak page needs, in five lines.
extern "C" void details_draw_pak_advice(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Panel panel(rdram, frame, ctx->r4);
    for (int i = 0; i < 5; ++i) panel.centre(i, middle, 2 + i * row);
}

// details_draw_rumble_request(details): the request to insert Rumble Paks.
extern "C" void details_draw_rumble_request(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Panel panel(rdram, frame, ctx->r4);
    panel.left(0, left_edge, 2);
    panel.left(1, left_edge, 9);
}

// details_draw_frame(details): draws the frame, its background and the scroll
// buttons, and leaves the scissor at its inside. A button that cannot scroll
// any further is darkened. The scissor counts the menu's 480 lines.
extern "C" void details_draw_frame(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    wdc_require_guest_range(details, Details::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const auto top = [&](int y) { return int32_t(uint32_t(MEM_W(Details::panel_y, details)) + y); };
    const auto across = [&](Color tint, int y) {
        frame.call(image_set_color, details, tint.red, tint.green, tint.blue);
        frame.call(image_draw_part_of_width, details, panel_x, top(y), 0, panel_width - 1);
    };
    const auto upright = [&](int x) { frame.call(image_draw_upright_line, details, x, top(-1), 1, panel_rows + 2); };
    const auto image = [&](int offset, int x, int y, bool flip) {
        frame.call(image_draw, ADD32(details, offset), x, top(y), 0, flip);
    };
    across({0x98, 0xBD, 0xD9}, -2);
    across({3, 0x16, 0x2E}, -1);
    across({0x70, 0x8A, 0xA0}, panel_rows);
    upright(panel_x);
    upright(panel_x + panel_width - 1);

    const int32_t first_line = uint32_t(MEM_W(Details::panel_y, details)) * 2;
    constexpr int lines = panel_rows * 2;
    const int32_t end = uint32_t(first_line) + lines;
    frame.call(frame_set_scissor, panel_x + 1, first_line, panel_width - 2, end > menu_lines ? menu_lines - first_line : lines);

    image(Details::background, panel_x + 1, 0, false);
    image(Details::background, panel_x + 1, 22, false);
    constexpr int button_x = 0x11B, down_y = 25, up_y = 3;
    image(Details::scroll_button, button_x, down_y, false);
    image(Details::scroll_button, button_x, up_y, true);
    const auto scroll = [&] { return int32_t(MEM_W(Details::scroll, details)); };
    if (scroll() >= int32_t(MEM_W(Details::last_scroll, details))) image(Details::scroll_shade, button_x, down_y, false);
    if (scroll() <= 0) image(Details::scroll_shade, button_x, up_y, false);
}

// details_slide(details): moves the panel and its texts 3 lines a frame
// until it is closed at 240 or open at 184. A closed panel's texts rest on it.
extern "C" void details_slide(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    wdc_require_guest_range(details, Details::bytes, 4);
    constexpr int closed_y = 0xF0, open_y = 0xB8, speed = 3;
    const auto motion = MEM_W(Details::motion, details);
    const int32_t y = MEM_W(Details::panel_y, details);
    const auto move = [&](int lines) {
        MEM_W(Details::panel_y, details) = uint32_t(y) + lines;
        MEM_W(Details::text_y, details) = uint32_t(MEM_W(Details::text_y, details)) + lines;
    };
    if (motion == closing) {
        if (y < closed_y) return move(speed);
        MEM_W(Details::text_y, details) = y;
        MEM_W(Details::motion, details) = resting;
    } else if (motion == opening) {
        if (y > open_y) return move(-speed);
        MEM_W(Details::motion, details) = resting;
    }
}
