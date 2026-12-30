#include "game_screen.h"
#include "game_track_panel.h"

extern "C" {
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void text_draw_centered(uint8_t*, recomp_context*); // text, y, centre x: draw
void text_draw_right_aligned(uint8_t*, recomp_context*); // text, right end, y: draw
void track_panel_draw_picture(uint8_t*, recomp_context*); // panel: draw the picture and its frame
void track_panel_draw_arrows(uint8_t*, recomp_context*); // panel, previous offered, next offered: draw the arrows
void career_versus_laps(uint8_t*, recomp_context*); // : laps chosen for a versus race
void image_set_color(uint8_t*, recomp_context*); // image, red, green, blue
void image_draw_upright_line(uint8_t*, recomp_context*); // image, x, y, width, height: draw it turned a quarter
void image_draw(uint8_t*, recomp_context*); // image, x, y, flip x, flip y: draw it all
void image_draw_part_of_width(uint8_t*, recomp_context*); // image, x, y, first column, width: draw those columns
void image_draw_in_tiles(uint8_t*, recomp_context*); // image, x, y, count, tile width, tile height: draw it in tiles
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// Draws the track panel for each page of the menus; track_panel_draw in
// src/game_track_panel.cpp chooses. x and y are pixels of a 320 by 240 picture.
// Clip rectangles count lines instead, 480 of them. Game thread; a0 is the panel.
namespace {
using wdc::screen::Page;
using namespace wdc::track_panel;

constexpr int arrow = 0x00, arrow_shape = 0x20, text_backing = 0x40, frame_line = 0x60;
constexpr int class_bar = 0x1A0, class_bar_end = 0x1C0;
constexpr int loaded = 0x5B9;                       // u8: the picture out of sight is the new one
constexpr int previous_offered = 0x5BB, next_offered = 0x5BC; // u8, on the track pages; the first also for cars
constexpr int previous_drawn = 0x5BD, next_drawn = 0x5BE;     // u8

constexpr int picture_width = 120, cup_width = 40, tile_height = 15, tiles = 3;
constexpr int picture_y = 0x60, upper_text = 0x57, lower_text = 0x8E, value_text = 0x6F, centre = picture_width / 2;
constexpr Color frame_dark{0x70, 0x8A, 0xA0}, frame_bright{0x98, 0xBD, 0xD9}, grid{5, 5, 5};

struct Drawing : View {
    gpr part(int offset) const { return ADD32(panel, offset); }
    int32_t x() const { return get(Panel::x); }
    int32_t front() const { return get(Panel::front); }

    void clip(int left, int top, int width, int height) const { frame.call(frame_set_scissor, left, top, width, height); }
    void clip_panel() const { clip(x(), 2 * picture_y, picture_width, 130); }
    void clip_none() const { clip(0, 0, 320, 480); }
    void draw_picture(int32_t index, int32_t left, int top) const {
        frame.call(image_draw_in_tiles, picture(index), left, top, tiles, picture_width, tile_height);
    }
    void draw_cup(int32_t index, int32_t left, int top) const {
        const gpr cup = part(Panel::cups + index * Panel::image_bytes);
        frame.call(image_draw_in_tiles, cup, left, top, tiles, cup_width, tile_height);
    }
    void color_lines(Color value) const { frame.call(image_set_color, part(frame_line), value.red, value.green, value.blue); }
    void across(int32_t left, int top, int width) const { frame.call(image_draw_part_of_width, part(frame_line), left, top, 0, width); }
    void down(int32_t left, int top, int height) const { frame.call(image_draw_upright_line, part(frame_line), left, top, 1, height); }
    void draw(int image, int32_t left, int top, bool flipped) const {
        frame.call(image_draw, part(image), left, top, flipped, 0);
    }
    void draw_text(int32_t index, int top, int32_t middle) const { frame.call(text_draw_centered, text(index), top, middle); }
    void draw_arrows(int previous, int next) const { frame.call(track_panel_draw_arrows, panel, previous, next); }
    // A value between two limits has both arrows.
    void draw_arrows_for(int32_t value, int32_t first, int32_t last) const {
        draw_arrows(value != first, value == first || value != last);
    }
    void draw_frame() const { frame.call(track_panel_draw_picture, panel); }
    void draw_upper_and_lower() const {
        draw_text(0, upper_text, x() + centre);
        draw_text(1, lower_text, x() + centre);
    }
    void draw_value() const { draw_text(2, value_text, x() + centre + 1); }
    // Centres a text without the font's own centring.
    void centre_text(int32_t index, int top) const {
        const int32_t width = frame.call(text_pixel_width, text(index));
        frame.call(text_draw, text(index), x() + ((picture_width - width) >> 1), top);
    }
};
}

// track_panel_draw_picture(panel): draws its picture with a frame and a dark strip for
// the text above and below. During a slide two pictures move through the frame.
extern "C" void track_panel_draw_picture(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    const int32_t motion = view.get(Panel::motion);
    if (motion == SlideNext || motion == SlidePrevious) {
        view.clip_panel();
        view.draw_picture(view.front(), view.get(Panel::slide_x), picture_y);
        const int32_t beside = motion == SlideNext ? picture_width : -picture_width;
        view.draw_picture(view.back(), view.get(Panel::slide_x) + beside, picture_y);
        view.clip_none();
    } else {
        view.draw_picture(view.front(), view.x(), picture_y);
    }
    for (const int top : {0x56, 0x8D})
        frame.call(image_draw_in_tiles, view.part(text_backing), view.x(), top, 1, picture_width, 10);
    view.color_lines(frame_dark);
    view.down(view.x(), 0x55, 66);
    view.down(view.x() + picture_width, 0x55, 67);
    view.across(view.x(), 0x97, picture_width + 1);
    view.color_lines(frame_bright);
    view.across(view.x(), 0x55, picture_width + 1);
}

// track_panel_draw_arrows(panel, previous offered, next offered): draws the arrows at
// the lower corners and darkens one that leads nowhere. Left and Right only
// sound when their arrow was bright.
extern "C" void track_panel_draw_arrows(uint8_t* rdram, recomp_context* ctx) {
    const bool previous = (ctx->r5 & 0xFF) != 0, next = (ctx->r6 & 0xFF) != 0;
    const gpr panel = panel_object(ctx->r4);
    MEM_B(previous_drawn, panel) = ctx->r5;
    MEM_B(next_drawn, panel) = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    const Drawing view{rdram, frame, panel};
    constexpr int top = 0x84, left = 3, right = 0x6E;
    view.draw(arrow, view.x() + left, top, true);
    view.draw(arrow, view.x() + right, top, false);
    if (!previous) view.draw(arrow_shape, view.x() + left, top, false);
    if (!next) view.draw(arrow_shape, view.x() + right, top, false);
}

// track_panel_draw_team(panel): a team: its picture, owner and city.
extern "C" void track_panel_draw_team(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    view.draw_frame();
    view.centre_text(0, 0x59);
    view.centre_text(1, 0x90);
}

// track_panel_draw_event_or_round(panel): choice 0 is an event with the cup won, the others
// are its rounds. The cup slides out and in with the event's picture.
extern "C" void track_panel_draw_event_or_round(uint8_t* rdram, recomp_context* ctx) {
    constexpr int cup_left = 4;
    const Frame frame(rdram, ctx, 0x38);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    const auto cup_shown = [&] { return MEM_BU(Panel::cup_shown, view.panel) != 0; };
    const auto slide_cup = [&](bool arriving) {
        view.clip_panel();
        const int32_t left = view.get(Panel::slide_x) - (arriving ? picture_width : 0);
        view.draw_cup(arriving ? view.back() : view.front(), left + cup_left, picture_y);
        view.down(view.x(), 0x55, 66);
        view.clip_none();
    };
    const bool event = view.get(Panel::choice) == 0;
    view.draw_frame();
    if (event) {
        if (cup_shown()) {
            if (view.get(Panel::motion) == SlidePrevious) {
                slide_cup(true);
            } else {
                const bool fresh = MEM_BU(loaded, view.panel) != 0;
                view.draw_cup(fresh ? view.back() : view.front(), view.x() + cup_left, picture_y);
            }
        }
        view.draw_arrows(0, 1);
        view.centre_text(1, lower_text);
        return;
    }
    if (view.get(Panel::motion) == SlideNext && view.get(Panel::choice) == 1 && cup_shown())
        slide_cup(false);
    view.centre_text(0, upper_text);
    view.centre_text(1, lower_text);
    view.draw_arrows(1, view.get(Panel::choices) != view.get(Panel::choice) + 1);
}

// track_panel_draw_current_round(panel): the current round of an event.
extern "C" void track_panel_draw_current_round(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    view.draw_frame();
    view.draw_upper_and_lower();
}

// track_panel_draw_setting(panel): a setting. The volumes stop at 0 and 9.
extern "C" void track_panel_draw_setting(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr effects_setting = ADD32(wdc::screen::music_setting, 4); // s32
    constexpr int music_line = 0, effects_line = 1, loudest = 9;
    const Frame frame(rdram, ctx, 0x20);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    view.draw_frame();
    const int32_t line = view.get(Panel::line);
    if (line == music_line) view.draw_arrows_for(MEM_W(0, wdc::screen::music_setting), 0, loudest);
    else if (line == effects_line) view.draw_arrows_for(MEM_W(0, effects_setting), 0, loudest);
    else view.draw_arrows(1, 1);
    view.draw_upper_and_lower();
    view.draw_value();
}

// track_panel_draw_track(panel): a track and its laps, or without laps for practice.
// The records show every layout, the other pages only what is offered.
extern "C" void track_panel_draw_track(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    const auto on = [&](Page page) { return int32_t(MEM_W(0, wdc::menu::current_page)) == page; };
    view.draw_frame();
    if (on(Page::RecordTrack)) view.draw_arrows_for(view.get(Panel::choice), 0, view.get(Panel::choices) - 1);
    else view.draw_arrows(MEM_BU(previous_offered, view.panel), MEM_BU(next_offered, view.panel));
    view.draw_text(0, upper_text, view.x() + centre);
    if (!on(Page::PracticeTrack)) view.draw_text(1, lower_text, view.x() + centre);
}

// track_panel_draw_car_class(panel): the class of a car on a short bar. Its arrows are
// dark for a team with one car. Hidden while the panel moves.
extern "C" void track_panel_draw_car_class(uint8_t* rdram, recomp_context* ctx) {
    constexpr int top = 0x41, end_width = 8, bar_width = 0x68;
    const Frame frame(rdram, ctx, 0x30);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    if (view.get(Panel::motion) != Still) return;
    view.draw(class_bar_end, view.x(), top, true);
    frame.call(image_draw_part_of_width, view.part(class_bar), view.x() + end_width, top, 0, bar_width);
    view.draw(class_bar_end, view.x() + end_width + bar_width, top, false);
    view.draw_text(0, top + 1, view.x() + centre);
    view.draw(arrow, view.x() + 3, top + 1, true);
    view.draw(arrow, view.x() + 0x6E, top + 1, false);
    if (MEM_BU(previous_offered, view.panel) != 0) return;
    view.draw(arrow_shape, view.x() + 3, top + 1, false);
    view.draw(arrow_shape, view.x() + 0x6E, top + 1, false);
}

// track_panel_draw_whole_event(panel): a whole event: its picture on the left with laps and
// rounds, and six rounds in two rows of three. Each window shows 62 of a
// picture's 120 columns. The panel's own position does not count here.
extern "C" void track_panel_draw_whole_event(uint8_t* rdram, recomp_context* ctx) {
    constexpr int width = 62, columns[] = {0x5E, 0xA4, 0xEA}, rows[] = {0x49, 0x7A};
    constexpr int event_left = 0x18, event_top = 0x59, event_hidden = 54, hidden = 29; // columns left of a window
    const Frame frame(rdram, ctx, 0x28);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    view.clip(event_left, 0, width, 480);
    view.draw_picture(0, event_left - event_hidden, 0x64);
    for (const int top : {0x5A, 0x91}) view.draw(text_backing, event_left, top, false);
    for (int i = 0; i < 3; ++i) {
        view.clip(columns[i], 0, width, 480);
        for (int row = 0; row < 2; ++row) view.draw_picture(1 + row * 3 + i, columns[i] - hidden, rows[row]);
    }
    view.clip_none();

    view.color_lines(grid);
    for (const int top : {event_top, 0x9A}) view.across(event_left - 1, top, width + 2);
    for (const int left : {event_left - 1, event_left + width}) view.down(left, event_top, 65);
    for (const int top : {rows[0], rows[1], rows[0] + 45, rows[1] + 45})
        for (const int left : columns) view.across(left - 1, top, width + 2);
    for (const int top : rows)
        for (const int left : columns)
            for (const int side : {left - 1, left + width}) view.down(side, top, 45);

    view.draw_text(0, 0x92, 0x37);
    view.draw_text(1, 0x5B, 0x37);
    for (int i = 0; i < 6; ++i) {
        const int top = rows[i / 3] + 29, middle = columns[i % 3] + width / 2;
        view.draw_text(2 + i, top, middle);
        view.draw_text(8 + i, top + 7, middle);
    }
}

// track_panel_draw_award(panel): the award after an event, with two lines of text
// above it. The panel comes from the left here: it is drawn at 195 minus its
// position. Prints that number in every frame.
extern "C" void track_panel_draw_award(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr offset_message = address(0x8009FA20); // "x offset %d\n"
    constexpr int top = 0x7D;
    const Frame frame(rdram, ctx, 0x30);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    const auto left = [&] { return 195 - view.x(); };
    frame.call(sdk_rmonPrintf_empty, offset_message, left());
    view.draw_picture(view.front(), left(), top);
    if (MEM_BU(Panel::cup_shown, view.panel) != 0) view.draw_cup(view.front(), left() + 4, top);
    view.color_lines(frame_bright);
    view.across(left(), top, picture_width);
    view.color_lines(frame_dark);
    view.across(left(), top + 45, picture_width);
    view.down(left(), top, 46);
    view.down(left() + picture_width, top, 46);
    frame.call(text_draw, view.text(0), left(), 0x64);
    frame.call(text_draw, view.text(1), left(), 0x6D);
}

// track_panel_draw_versus_score(panel): the versus score: each player and the races won.
extern "C" void track_panel_draw_versus_score(uint8_t* rdram, recomp_context* ctx) {
    constexpr int margin = 15;
    const Frame frame(rdram, ctx, 0x20);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    view.draw_frame();
    frame.call(text_draw, view.text(0), view.x() + margin, upper_text);
    frame.call(text_draw, view.text(1), view.x() + margin, lower_text);
    frame.call(text_draw_right_aligned, view.text(2), view.x() + picture_width - margin, upper_text);
    frame.call(text_draw_right_aligned, view.text(3), view.x() + picture_width - margin, lower_text);
}

// track_panel_draw_versus_option(panel): a versus option. Laps go from 1 to 20, and the last
// line, which resets the score, has nothing to choose.
extern "C" void track_panel_draw_versus_option(uint8_t* rdram, recomp_context* ctx) {
    constexpr int laps_line = 0, reset_line = 3, fewest_laps = 1, most_laps = 20;
    const Frame frame(rdram, ctx, 0x20);
    const Drawing view{rdram, frame, panel_object(ctx->r4)};
    const auto laps = [&] { return int32_t(frame.call(career_versus_laps)); };
    view.draw_frame();
    const int32_t line = view.get(Panel::line);
    if (line == laps_line) {
        if (laps() == fewest_laps) view.draw_arrows(0, 1);
        else view.draw_arrows(1, laps() != most_laps);
    } else {
        view.draw_arrows(line != reset_line, line != reset_line);
    }
    view.draw_upper_and_lower();
    view.draw_value();
}
