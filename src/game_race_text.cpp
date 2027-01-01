#include "game_car.h"
#include "game_framerate.h"
#include "game_picture_lines.h"
#include "game_split_screen.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "guest_memory.h"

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

using layout::Car;
using layout::Display;
using layout::Scene;

constexpr uint32_t text_bytes = 0x38; // of a text object, src/game_text.h
constexpr int total_time = 0, best_lap = 1, top_speed = 2; // u8, of record_flags: which records the race set
constexpr int marker_text = 26, title_text = 25;

struct Color { int red, green, blue; };
constexpr Color gold{0xFF, 0x9C, 0x19}, silver{0xC8, 0xC8, 0xC8};

struct Texts {
    uint8_t* rdram;
    const wdc::guest::Frame& frame;
    int32_t get(gpr global) const { return AT_W(global); }
    static gpr text(int32_t index) { return address(globals::results_texts.address + uint32_t(index) * text_bytes); }
    static gpr time(int32_t row) { return address(globals::results_times.address + uint32_t(row) * text_bytes); }
    void left(gpr object, int32_t x, int32_t y) const { frame.call(text_draw, object, x, y); }
    void right(gpr object, int32_t x, int32_t y) const { frame.call(text_draw_right_aligned, object, x, y); }
    void centre(gpr object, int32_t y, int32_t x = 0) const { frame.call(text_draw_centered, object, y, x); }
    void color(gpr object, Color value) const { frame.call(text_set_color, object, value.red, value.green, value.blue); }
    // Clips to the picture, less `margin` rows at the top and bottom.
    void clip(int32_t margin) const {
        const gpr size = get(globals::display);
        frame.call(frame_set_scissor, 0, margin, int32_t(MEM_W(Display::width, size)), int32_t(MEM_W(Display::height, size)) - margin);
    }

    void credits() const {
        globals::high_resolution(rdram) = get(globals::scene_layout) == 1;
        const wdc::hud::CentredLines lines(rdram);
        int32_t line = 0;
        for (int32_t i = 0; i < 10; ++i) {
            const int style = AT_BU(address(globals::race_line_styles.address + uint32_t(i)));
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
        globals::high_resolution(rdram) = get(globals::scene_layout) == 1 && !wdc::hud::native_layout(rdram);
        if (get(globals::next_flight) != get(globals::last_information_page)) {
            globals::last_information_page(rdram) = get(globals::next_flight);
            globals::information_page(rdram) = get(globals::information_page) + 1;
        }
        const auto page = [&] { return get(globals::information_page); };
        if (page() < 0 || page() >= 3) return;
        left(text(page()), 20, 5);
        right(text(3 + page()), 300, 100);
        const int32_t width = int32_t(frame.call(text_pixel_width, text(6 + page())));
        right(text(9 + page()), 295 - width, 110);
        right(text(6 + page()), 300, 110);
    }

    // Split screen: each player's place over their own finished race.
    void places() const {
        if (get(globals::race_held) != 0) return;
        clip(0);
        const wdc::hud::CentredLines lines(rdram);
        for (int32_t view = 0; view < get(globals::scene_count); view += 2) {
            const gpr scene = address(globals::scenes.address + uint32_t(view) * Scene::bytes);
            if (frame.call(race_car_has_finished, int32_t(MEM_W(Scene::car, scene))) == 0) continue;
            frame.call(frame_request_full_clears);
            const int32_t x = MEM_W(Scene::left, scene) + (int32_t(MEM_W(Scene::width, scene)) >> 1);
            int32_t y = MEM_W(Scene::top, scene) + (int32_t(MEM_W(Scene::height, scene)) >> 1) - 4;
            if (get(globals::scene_layout) == 1) y >>= 1;
            const int32_t place = MEM_W(Car::place, MEM_W(Scene::car, scene));
            static constexpr uint32_t names[] = {rom_text::text_1st_place.address, rom_text::text_2nd_place.address, rom_text::text_3rd_place.address, rom_text::text_4th_place.address};
            if (place < 0 || place >= 4) continue;
            const gpr object = text(place);
            // The ROM sets the winner's after it drew it, so an older text shows once more.
            const auto name = [&] { frame.call(text_set_game, object, 10 + place, address(names[place])); };
            const bool late = place == 0 && wdc::split_screen::as_in_rom();
            if (!late) name();
            color(object, gold);
            const bool pinned = wdc::hud::view_center_begin(rdram, scene);
            centre(object, lines(y), x);
            if (pinned) wdc::hud::race_end(rdram);
            if (late) name();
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
            const auto y = [&] { return get(globals::results_scroll) + i * 25 + 10; };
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
        if (get(globals::next_race_kind) == 4) {
            centre(text(title_text), 5);
            for (int32_t i = 0; i < get(globals::next_race_drivers); ++i) {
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
        if (get(globals::next_race_kind) == 1) return;
        left(text(1), 75, 30);
        const auto lap = [&](int32_t i) { right(text(7 + i), 240, i * 10 + 30); };
        if (get(globals::next_race_laps) >= 6) {
            for (int32_t i = 0; i < 5; ++i) lap(i);
            return;
        }
        for (int32_t i = 0; i < get(globals::next_race_laps); ++i) lap(i);
        const gpr record = text(13);
        if (MEM_BU(total_time, globals::record_flags) != 0) left(record, 243, 19);
        if (MEM_BU(best_lap, globals::record_flags) != 0) left(record, 243, get(globals::results_best_lap_row) * 10 + 34);
        if (MEM_BU(top_speed, globals::record_flags) != 0) left(record, 243, 89);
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
        const gpr event = frame.call(career_current_event, globals::career);
        if (frame.call(career_event_is_last_round, event) != 0) pair(12, 60);
    }

    // A question with a blinking answer; answers itself after 9001 frames.
    void prompt() const {
        const int counted = wdc::framerate::counts_picture();
        globals::race_text_blink(rdram) = get(globals::race_text_blink) + counted;
        if (get(globals::race_text_blink) >= 4) globals::race_text_blink(rdram) = 0;
        if (get(globals::race_text_blink) == 1) color(text(get(globals::results_answer)), gold);
        if (get(globals::race_text_blink) == 0) color(text(get(globals::results_answer)), silver);
        centre(text(0), 45);
        centre(text(1), 60);
        globals::results_question_updates(rdram) = get(globals::results_question_updates) + counted;
        if (get(globals::results_question_updates) < 9001) return;
        globals::results_answer(rdram) = 1;
        frame.call(results_go_to_next_page);
    }

    void results() const {
        frame.call(frame_request_full_clears);
        clip(0);
        globals::high_resolution(rdram) = get(globals::scene_layout) == 1 && !wdc::hud::native_layout(rdram);
        // A new page first shows a frame later, once its texts are ready.
        if (globals::results_page_shown(rdram) == 0) {
            globals::results_page_shown(rdram) = 1;
            return;
        }
        switch (get(globals::results_page)) {
        case 1:
            if (get(globals::next_race_kind) == 4) return;
            centre(text(0), 30);
            break;
        case 2: lap_times(); break;
        case 3: list(290, 0, [](int32_t) { return false; }); break;
        case 4: list(270, 273, [&](int32_t i) { return get(globals::race_results_first_place) == i; }); break;
        case 5: list(265, 268, [&](int32_t i) {
            const gpr driver = frame.call(career_standings_car, globals::career, i);
            return int32_t(frame.call(career_car_model, driver)) == get(globals::next_race_player_model);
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
    const int32_t mode = draw.get(globals::next_race_kind);
    if (mode == 0xB || mode == 0xF || mode == 0x10) {
        if (globals::results_page_shown(rdram) != 0 && draw.get(globals::picture_blur) != 0) draw.credits();
    } else if (mode == 0xA) {
        wdc::hud::race_intro_begin(rdram);
        draw.race_information();
        wdc::hud::race_intro_end(rdram);
    } else if (mode == 4 && draw.get(globals::results_page) < 2 && draw.get(globals::next_race_is_replay) == 0) {
        draw.places();
    } else if (draw.get(globals::results_page) != 0) {
        draw.results();
    }
}
