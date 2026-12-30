#include "game_car.h"
#include "game_framerate.h"
#include "game_picture_lines.h"
#include "guest_call.h"
#include "guest_memory.h"
#include "race_timebase.h"

extern "C" {
void race_car_has_finished(uint8_t*, recomp_context*); // car: whether it finished
void frame_request_full_clears(uint8_t*, recomp_context*); // clears the whole picture in the next 3 frames
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void results_go_to_next_page(uint8_t*, recomp_context*); // sets the texts of the results page
void text_set_game(uint8_t*, recomp_context*); // text, string slot, string: set
void text_pixel_width(uint8_t*, recomp_context*); // text: width
void text_set_color(uint8_t*, recomp_context*); // text, red, green, blue
void text_draw(uint8_t*, recomp_context*); // text, x, y: draw
void text_draw_centered(uint8_t*, recomp_context*); // text, y, centre x (0: the picture's): draw
void text_draw_right_aligned(uint8_t*, recomp_context*); // text, right x, y: draw
void career_car_model(uint8_t*, recomp_context*); // driver: id
void career_event_is_last_round(uint8_t*, recomp_context*); // event: whether its last race is next
void career_current_event(uint8_t*, recomp_context*); // career: selected event
void career_standings_car(uint8_t*, recomp_context*); // career, standing: its driver
}

// race_draw_text(): draws the texts of the race scenes on the game thread:
// the loading credits, the championship race information, each finisher's place
// and the pages of results. Other code sets the texts; this places them, in
// logical picture coordinates.
//
// The port fills the window with a 240-line H-RES picture, so all of these show
// at the texts' own height there. The race information and results have a normal
// picture's layout; the credits and places stay around the centre line. The
// bracket in src/game_hud.cpp pins the race information in wide output.
namespace {
using wdc::guest::address;

constexpr gpr race_mode = address(0x800923E4), laps = address(0x800923E0), drivers = address(0x80092364);
constexpr gpr player_driver = address(0x80092368), replay = address(0x800923E8);
constexpr gpr held = address(wdc::timebase::race_held);
constexpr gpr results_page = address(0x80092CB0), page_shown = address(0x80092C78);
constexpr gpr blink = address(0x80092C80), waited = address(0x80092C88), chosen = address(0x800DF3E8);
constexpr gpr results_scroll = address(0x800DF3E0);
constexpr gpr record_flags = address(0x800DF40C); // u8 total, fastest lap, race record
constexpr gpr fastest_lap = address(0x800DF3EC);
constexpr gpr player_place = address(0x8007E130); // results[0] + 0x80
constexpr gpr brightness = address(0x8007E0AC), display = address(0x8007D75C);
constexpr gpr layout = address(0x8007E578), view_count = address(0x8007E574);
constexpr gpr double_height = address(0x80099C60); // the texts' own flag
constexpr gpr information = address(0x8007E58C), last_information = address(0x800DF414);
constexpr gpr information_page = address(0x800DF410);
constexpr uint32_t credit_styles = 0x800DE9A0;     // u8 per line
constexpr uint32_t texts = 0x800DED48, times = 0x800DEB88, text_bytes = 0x38;
constexpr gpr career = address(0x80097D00);
constexpr int marker_text = 26, title_text = 25;

struct Color { int red, green, blue; };
constexpr Color gold{0xFF, 0x9C, 0x19}, silver{0xC8, 0xC8, 0xC8};

struct Texts {
    uint8_t* rdram;
    const wdc::guest::Frame& frame;
    int32_t get(gpr global) const { return MEM_W(0, global); }
    static gpr text(int32_t index) { return address(texts + uint32_t(index) * text_bytes); }
    static gpr time(int32_t row) { return address(times + uint32_t(row) * text_bytes); }
    void left(gpr object, int32_t x, int32_t y) const { frame.call(text_draw, object, x, y); }
    void right(gpr object, int32_t x, int32_t y) const { frame.call(text_draw_right_aligned, object, x, y); }
    void centre(gpr object, int32_t y, int32_t x = 0) const { frame.call(text_draw_centered, object, y, x); }
    void color(gpr object, Color value) const { frame.call(text_set_color, object, value.red, value.green, value.blue); }
    // Clips to the picture, less `margin` rows at the top and bottom.
    void clip(int32_t margin) const {
        const gpr size = get(display);
        frame.call(frame_set_scissor, 0, margin, int32_t(MEM_W(0, size)), int32_t(MEM_W(4, size)) - margin);
    }

    void credits() const {
        MEM_W(0, double_height) = get(layout) == 1;
        const wdc::hud::CentredLines lines(rdram);
        int32_t line = 0;
        for (int32_t i = 0; i < 10; ++i) {
            const int style = MEM_BU(0, address(credit_styles + uint32_t(i)));
            const auto y = [&] { return lines(line * 12 + 8); };
            if (style == 0) {
                left(text(i), 165, y());
                ++line;
            } else if (style == 1) {
                if (line != 0) ++line;
                right(text(i), 155, y());
            } else {
                centre(text(i), y());
                ++line;
            }
        }
    }

    // Three timed pages: a heading at the left, and a best time at the right.
    void race_information() const {
        MEM_W(0, double_height) = get(layout) == 1 && !wdc::hud::native_layout(rdram);
        if (get(information) != get(last_information)) {
            MEM_W(0, last_information) = get(information);
            MEM_W(0, information_page) = get(information_page) + 1;
        }
        const auto page = [&] { return get(information_page); };
        if (page() < 0 || page() >= 3) return;
        left(text(page()), 20, 5);
        right(text(3 + page()), 300, 100);
        const int32_t width = int32_t(frame.call(text_pixel_width, text(6 + page())));
        right(text(9 + page()), 295 - width, 110);
        right(text(6 + page()), 300, 110);
    }

    // Split screen: each player's place over their own finished race.
    void places() const {
        if (get(held) != 0) return;
        clip(0);
        const wdc::hud::CentredLines lines(rdram);
        for (int32_t view = 0; view < get(view_count); view += 2) {
            const gpr scene = address(0x800ABE40 + uint32_t(view) * 0x1418);
            if (frame.call(race_car_has_finished, int32_t(MEM_W(0x2E0, scene))) == 0) continue;
            frame.call(frame_request_full_clears);
            const int32_t x = MEM_W(0, scene) + (int32_t(MEM_W(8, scene)) >> 1);
            int32_t y = MEM_W(4, scene) + (int32_t(MEM_W(0xC, scene)) >> 1) - 4;
            if (get(layout) == 1) y >>= 1;
            const int32_t place = MEM_W(0xA24, MEM_W(0x2E0, scene));
            static constexpr uint32_t names[] = {0x8009D82C, 0x8009D838, 0x8009D844, 0x8009D850};
            if (place < 0 || place >= 4) continue;
            const gpr object = text(place);
            const auto name = [&] { frame.call(text_set_game, object, 10 + place, address(names[place])); };
            if (place != 0) name();
            color(object, gold);
            centre(object, lines(y), x);
            if (place == 0) name(); // the ROM shows the winner's last text once more
        }
    }

    // A scrolling list: place, time, driver and car in each row. Its travel is
    // made for the ROM's H-RES picture, where positions double: the winner's row
    // settles at y 40, below the clip at 35. So positions, but not heights, also
    // double where the port fills the window with that picture; at y 20 the clip
    // would cut the row away.
    template <typename Marked>
    void list(int32_t time_x, int32_t marker_x, Marked marked) const {
        const int32_t scale = wdc::hud::native_layout(rdram) ? 2 : 1;
        const auto line = [&](int32_t y) { return int32_t(uint32_t(y) * scale); };
        centre(text(title_text), line(5));
        clip(35);
        for (int32_t i = 0; i < 8; ++i) {
            const auto y = [&] { return get(results_scroll) + i * 25 + 10; };
            left(text(i), 30, line(y()));
            right(time(i), time_x, line(y()));
            left(text(8 + i), 48, line(y()));
            left(text(16 + i), 48, line(y() + 11));
            if (marker_x == 0) continue;
            color(text(marker_text), marked(i) ? gold : silver);
            left(text(marker_text), marker_x, line(y() + 7));
        }
    }

    void lap_times() const {
        if (get(race_mode) == 4) {
            centre(text(title_text), 5);
            for (int32_t i = 0; i < get(drivers); ++i) {
                const int32_t y = i * 25 + 20;
                left(text(i), 30, y);
                right(time(i), 290, y);
                left(text(4 + i), 48, y);
                left(text(8 + i), 48, y + 11);
            }
            return;
        }
        left(text(0), 75, 15);
        left(text(2), 75, 85);
        left(text(3), 75, 100);
        right(text(4), 240, 15);
        right(text(5), 240, 85);
        right(text(6), 240, 100);
        if (get(race_mode) == 1) return;
        left(text(1), 75, 30);
        const auto lap = [&](int32_t i) { right(text(7 + i), 240, i * 10 + 30); };
        if (get(laps) >= 6) {
            for (int32_t i = 0; i < 5; ++i) lap(i);
            return;
        }
        for (int32_t i = 0; i < get(laps); ++i) lap(i);
        const gpr record = text(13);
        if (MEM_BU(0, record_flags) != 0) left(record, 243, 19);
        if (MEM_BU(1, record_flags) != 0) left(record, 243, get(fastest_lap) * 10 + 34);
        if (MEM_BU(2, record_flags) != 0) left(record, 243, 89);
    }

    void championship() const {
        const auto pair = [&](int32_t label, int32_t y) {
            left(text(label), 95, y);
            right(text(label + 1), 225, y);
        };
        centre(text(1), 20);
        pair(4, 50);
        centre(text(0), 10);
        pair(2, 40);
        pair(6, 80);
        pair(8, 90);
        pair(10, 100);
        const gpr event = frame.call(career_current_event, career);
        if (frame.call(career_event_is_last_round, event) != 0) pair(12, 60);
    }

    // A question with a blinking answer; answers itself after 9001 frames.
    void prompt() const {
        const int counted = wdc::framerate::counts_picture();
        MEM_W(0, blink) = get(blink) + counted;
        if (get(blink) >= 4) MEM_W(0, blink) = 0;
        if (get(blink) == 1) color(text(get(chosen)), gold);
        if (get(blink) == 0) color(text(get(chosen)), silver);
        centre(text(0), 45);
        centre(text(1), 60);
        MEM_W(0, waited) = get(waited) + counted;
        if (get(waited) < 9001) return;
        MEM_W(0, chosen) = 1;
        frame.call(results_go_to_next_page);
    }

    void results() const {
        frame.call(frame_request_full_clears);
        clip(0);
        MEM_W(0, double_height) = get(layout) == 1 && !wdc::hud::native_layout(rdram);
        // A new page first shows a frame later, once its texts are ready.
        if (MEM_BU(0, page_shown) == 0) {
            MEM_B(0, page_shown) = 1;
            return;
        }
        switch (get(results_page)) {
        case 1:
            if (get(race_mode) == 4) return;
            centre(text(0), 30);
            break;
        case 2: lap_times(); break;
        case 3: list(290, 0, [](int32_t) { return false; }); break;
        case 4: list(270, 273, [&](int32_t i) { return get(player_place) == i; }); break;
        case 5: list(265, 268, [&](int32_t i) {
            const gpr driver = frame.call(career_standings_car, career, i);
            return int32_t(frame.call(career_car_model, driver)) == get(player_driver);
        }); break;
        case 6: championship(); break;
        case 7:
            centre(text(0), 20);
            centre(text(1), 40);
            centre(text(2), 50);
            centre(time(0), 80);
            break;
        case 8: prompt(); break;
        }
        clip(0);
    }
};
}

extern "C" void race_draw_text(uint8_t* rdram, recomp_context* ctx) {
    const wdc::guest::Frame frame(rdram, ctx, 0x48);
    const Texts draw{rdram, frame};
    const int32_t mode = draw.get(race_mode);
    if (mode == 0xB || mode == 0xF || mode == 0x10) {
        if (MEM_BU(0, page_shown) != 0 && draw.get(brightness) != 0) draw.credits();
    } else if (mode == 0xA) {
        wdc::hud::race_intro_begin(rdram);
        draw.race_information();
        wdc::hud::race_intro_end(rdram);
    } else if (mode == 4 && draw.get(results_page) < 2 && draw.get(replay) == 0) {
        draw.places();
    } else if (draw.get(results_page) != 0) {
        draw.results();
    }
}
