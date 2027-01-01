#include "race_telemetry.h"
#include "game_car.h"
#include "game_framerate.h"
#include "game_hud.h"
#include "game_split_screen.h"
#include "game_track.h"
#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

#include <algorithm>

extern "C" {
void frame_callback_is_set(uint8_t*, recomp_context*); // callback: whether it is running
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void vec3_dot(uint8_t*, recomp_context*); // vector, vector: dot product
void vec3_direction_between(uint8_t*, recomp_context*); // out, from, to: unit direction
void math_table_sine(uint8_t*, recomp_context*); // angle in f12: sine
void math_table_cosine(uint8_t*, recomp_context*); // angle in f12: cosine
void hud_draw_needle(uint8_t*, recomp_context*); // sprite, left, right, tip: draw needle
void sprite_draw_part(uint8_t*, recomp_context*); // sprite, x, y, s, t, width, height, scale: draw part
void sprite_draw_whole(uint8_t*, recomp_context*); // sprite, x, y, scale: draw
void sprite_end_drawing(uint8_t*, recomp_context*); // sprite: end
void hud_draw_time(uint8_t*, recomp_context*); // sprite, font, x, y, seconds: draw time
void hud_text_width(uint8_t*, recomp_context*); // glyphs: width
void hud_draw_text(uint8_t*, recomp_context*); // sprite, glyphs, x, y: draw
void hud_draw_centered_text(uint8_t*, recomp_context*); // sprite, glyphs, x, y: draw centred
void hud_choose_view_contents(uint8_t*, recomp_context*); // scene: its HUD level
}

// hud_draw_race(): draws one view's race HUD on the game thread, for the
// scene at active_scene: the wrong way sign, speedometer, track map, position,
// laps and times. Positions are framebuffer pixels; the two shifts at overlay_x_shift
// select a doubled picture and make the blitters double their sprites.
//
// The port keeps the normal layout when a 240-line picture fills the window,
// reads the sign's age in stock samples, and brackets everything but the sign
// so wide output can pin it to the picture's edges. With the port's own race
// panel chosen, only the sign is left to draw here for a single view.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

using layout::Car;
using layout::Display;
using layout::Scene;
using layout::Vec3;

// A sprite sheet, src/game_hud_sprites.cpp; sprite_colors is the display list that sets its palette.
constexpr int sprite_width = 0xC, sprite_height = 0x10, sprite_colors = 0x1C;
constexpr int full_size = 0x100;

// The HUD configuration at Scene::hud, src/game_scene_layout.cpp.
constexpr int panel_style = 0, panel_x = 4, panel_y = 8, panel_x_shift = 0xC, panel_y_shift = 0x10, needle_angle = 0x14; // s32, the angle float32
// float32 m/s, the speed of the racing line there: path_speed of the driver in src/game_drivers.h.
constexpr int target_speed = Car::driver_path + 0x50;

// Two s32 in quarter pixels, a corner of the needle.
constexpr int point_x = 0x0, point_y = 0x4;

// The timing font: glyphs of 16 bytes, src/game_hud_sprites.cpp, then texts of
// up to three glyphs, 16 bytes each.
constexpr int glyph_width = 0x8, glyph_bytes = 0x10;  // of a glyph
constexpr int lap_glyph = 0x40, digits = 0x70, first_place_glyph = 0x110, slash = 0x150, colon = 0x160;
constexpr int qualifying_label = 0x1A0, race_label = 0x1B0, record_label = 0x1C0, best_label = 0x1D0, lap_label = 0x1E0,
    laps_label = 0x1F0, places = 0x2A0, dot_edge = 0x350, dot = 0x360, label_bytes = 0x10;

// Where each digit of the place is in the sheet, from 0 on: s32 s, t.
constexpr int cell_s = 0x0, cell_t = 0x4, cell_bytes = 8;

struct Hud {
    uint8_t* rdram;
    recomp_context* ctx;
    const wdc::guest::Frame& frame;
    gpr scene, car;
    bool native;         // a 240-line picture that fills the window
    bool wide, tall;     // a doubled buffer's columns and rows
    bool split, below;   // two rows of views; the second player's is the lower
    bool left_of_pair, right_of_pair, lower;
    gpr panel = 0;
    int32_t x = 0, y = 0; // the speedometer's corner

    int32_t get(gpr global) const { return AT_W(global); }
    int32_t field(gpr base, int offset) const { return MEM_W(offset, base); }
    float real(gpr base, int offset) const { return load_float(rdram, base, offset); }
    int32_t view(int offset) const { return field(scene, offset); }
    static int32_t shift(int32_t value, int32_t by) { return value >> (by & 31); }
    int32_t right_edge() const { return shift(view(Scene::left) + view(Scene::width), get(globals::overlay_x_shift)); }

    void sprite(uint32_t image, int32_t left, int32_t top) const {
        frame.call(sprite_draw_whole, address(image), left, top, full_size);
    }
    void part(gpr image, int32_t left, int32_t top, int32_t s, int32_t t, int32_t width, int32_t height) const {
        frame.call(sprite_draw_part, image, left, top, s, t, width, height, full_size);
    }

    // Flashes once the car has faced back along the driving line for a second.
    void wrong_way_sign() const {
        if (view(Scene::camera_mode) == layout::trackside || field(car, Car::road_piece) == 0) return;
        const gpr node = ADD32(field(car, Car::road_piece), uint32_t(field(car, Car::road_segment)) * wdc::track::node_bytes);
        const gpr ahead = frame.local(0x1E4);
        frame.call(vec3_direction_between, ahead, ADD32(node, wdc::track::nodes), ADD32(node, wdc::track::nodes + wdc::track::node_bytes));
        if (!(frame.call_float(vec3_dot, ADD32(car, Car::forward), ahead) < -0.5f)) {
            MEM_W(Scene::sign_since, scene) = 0;
            return;
        }
        if (view(Scene::sign_since) == 0) MEM_W(Scene::sign_since, scene) = get(globals::race_steps);
        const uint32_t age = uint32_t(get(globals::race_steps)) - uint32_t(view(Scene::sign_since));
        if (age <= 32 || (age & 0x18) == 0) return;
        if (wide) globals::overlay_x_shift(rdram) = 1;
        if (tall) globals::overlay_y_shift(rdram) = 1;
        const bool pinned = wdc::hud::view_center_begin(rdram, scene);
        sprite(globals::sprite_wrong_way.address, shift(view(Scene::left) + (view(Scene::width) >> 1), get(globals::overlay_x_shift)) - (field(globals::sprite_wrong_way, sprite_width) >> 1),
               shift(view(Scene::top) + (view(Scene::height) >> 2), get(globals::overlay_y_shift)));
        if (pinned) wdc::hud::race_end(rdram);
    }

    // Two views side by side share a row; the scene two entries on is the
    // second player's, and its top edge tells the arrangements apart.
    void find_layout() {
        const int32_t index = (int32_t(scene) - int32_t(globals::scenes.address)) / int32_t(Scene::bytes);
        split = get(globals::scene_count) >= 3;
        below = field(address(globals::scenes.address + 2 * Scene::bytes), Scene::top) >= 0x41;
        right_of_pair = split && index != 0 && !below;
        left_of_pair = split && index < 1 && !below;
        lower = split && index != 0 && below;
    }

    bool metric() const { return globals::option_units(rdram) == 'K'; }
    float speed_unit() const { return load_float(rdram, address(metric() ? globals::kph_per_speed.address : globals::mph_per_speed.address)); }
    float miles() const { return load_float(rdram, address(metric() ? globals::metric_miles_per_speed.address : globals::mph_per_speed.address)); }

    // Sweeps to the engine speed, at most 0.35 radians in 1/30 second.
    float turn_needle(gpr configuration) const {
        const float sweep = globals::needle_sweep(rdram);
        float revs = real(car, Car::engine_revolutions) * globals::rpm_per_revolutions(rdram);
        if (!(0.0f < revs)) revs = -revs;
        if (revs < 800.0f) revs = 800.0f;
        const float wanted = sweep - sweep * revs * globals::needle_sweep_per_rpm(rdram);
        float angle = real(configuration, needle_angle);
        if (angle == -1.0f) angle = wanted;
        if (get(globals::race_held) != 0) return angle;
        const float part = float(wdc::framerate::picture_samples());
        if (wanted < angle) {
            angle -= globals::needle_fall_step(rdram) * part;
            if (angle < wanted) angle = wanted;
        } else if (angle < wanted) {
            angle += globals::needle_rise_step(rdram) * part;
            if (wanted < angle) angle = wanted;
        }
        store_float(rdram, configuration, needle_angle, angle);
        return angle;
    }

    // Right-aligned digits; `padded` shows all three.
    void number(uint32_t image, int32_t value, int32_t left, int32_t top, bool padded) const {
        const bool large = image == globals::sprite_large_digits.address;
        const int32_t width = large ? 15 : 9, height = large ? 20 : 13, step = large ? 12 : 7;
        for (int i = 0; i < 3 && (padded || value != 0); ++i, value /= 10, left -= step)
            part(address(image), left, top, value % 10 * width + 1, 0, width, height);
    }

    // Race mode 7: the speed to reach, over the view. Yellow from 110% of it,
    // red from 120%, and flashing from 125%.
    void target_speed_sign(int32_t speed) const {
        if (int32_t(real(car, target_speed) * miles()) == 200) return; // none here
        const int32_t target = int32_t(target_unit() * real(car, target_speed));
        const float ratio = float(speed) / float(target);
        int32_t flashing = 0;
        if (globals::target_red_ratio(rdram) < ratio) {
            globals::sprite_large_digit_colors(rdram) = globals::hud_red.address;
            if (1.25f < ratio) {
                if (get(globals::race_held) == 0 && wdc::framerate::counts_picture()) globals::hud_target_frames(rdram) = get(globals::hud_target_frames) + 1;
                flashing = get(globals::hud_target_frames);
            }
        } else if (globals::target_yellow_ratio(rdram) < ratio) {
            globals::sprite_large_digit_colors(rdram) = globals::hud_yellow.address;
        } else {
            globals::sprite_large_digit_colors(rdram) = globals::hud_white.address;
        }
        globals::hud_target_frames(rdram) = flashing;
        if ((flashing & 0xC) != 0xC) {
            int32_t left = shift(view(Scene::left) + (view(Scene::width) >> 1) - 6, get(globals::overlay_x_shift));
            if (target >= 10) left += 6;
            if (target >= 100) left += 6;
            number(globals::sprite_large_digits.address, target, left, y + 0x3E, false);
        }
        globals::sprite_large_digit_colors(rdram) = globals::hud_white.address;
    }
    float target_unit() const { return metric() ? globals::target_speed_kph(rdram) : miles(); }

    // Corners in quarter pixels: the tip, and the base's two sides.
    void draw_needle(float angle, float length, int32_t centre_x, int32_t centre_y, int32_t nudge) const {
        const int32_t across = int32_t(frame.call_float(math_table_cosine, angle) * length);
        const int32_t down = -int32_t(frame.call_float(math_table_sine, angle) * length);
        const int32_t left = centre_x * 4, top = centre_y * 4;
        const int32_t base_x = down * 10 >> 7, base_y = across * 10 >> 7;
        const auto corner = [&](gpr point, int32_t px, int32_t py) {
            MEM_W(point_x, point) = px + nudge;
            MEM_W(point_y, point) = py + nudge;
        };
        corner(globals::needle_tip, left + across, top + down);
        corner(globals::needle_left, left - base_x, top + base_y);
        corner(globals::needle_right, left + base_x, top - base_y);
        frame.call(hud_draw_needle, globals::sprite_needle, globals::needle_left, globals::needle_right, globals::needle_tip);
    }
    void speedometer(int32_t speed, int32_t gear, float angle) const {
        const bool narrow = field(panel, panel_style) < 0;
        if (narrow) number(globals::sprite_small_digits.address, speed, x + 0x41, y + 0x42, true);
        else number(globals::sprite_large_digits.address, speed, x + 0x4F, y + 0x3E, true);
        if (field(panel, panel_style) <= 0) {
            part(globals::sprite_small_digits, x + 0x31, y + 0x2A, gear * 9 + 1, 0, 9, 13);
            sprite(globals::sprite_small_dial.address, x + 0x1E, y + 0x23);
            sprite(field(panel, panel_style) < 0 ? globals::sprite_mph_low.address : globals::sprite_other_unit_low.address, x + 0x20, y + 0x23);
            sprite(globals::sprite_small_dial_cap.address, x + 0x3E, y + 0x28);
            draw_needle(angle + globals::needle_offset(rdram), 120.0f, x + 0x34, y + 0x39, 2);
            return;
        }
        part(globals::sprite_large_digits, x + 0x32, y + 0x19, gear * 15 + 1, 0, 15, 20);
        // Thickened by a pixel each way right of a 320-column picture.
        const auto thick = [&](uint32_t image, int32_t left, int32_t top) {
            if (x < 0x141 || get(globals::overlay_x_shift) != 0 || get(globals::overlay_y_shift) != 0) return;
            sprite(image, left - 1, top);
            sprite(image, left + 1, top);
        };
        thick(globals::sprite_dial.address, x + 0x16, y + 0xF);
        sprite(globals::sprite_dial.address, x + 0x16, y + 0xF);
        thick(globals::sprite_dial_cap.address, x + 0x4D, y + 0x1B);
        sprite(globals::sprite_dial_units.address, x + 0x24, y + 0x16);
        sprite(globals::sprite_dial_cap.address, x + 0x4D, y + 0x1B);
        draw_needle(angle, 188.0f, x + 0x39, y + 0x32, 0);
    }

    bool narrow() const { return get(globals::hud_narrow_font_used) != 0; }
    gpr sheet() const { return address(narrow() ? globals::sprite_narrow_text.address : globals::sprite_text.address); }
    gpr font() const { return address(narrow() ? globals::hud_narrow_font.address : globals::hud_wide_font.address); }
    int32_t half(int offset) const { return field(globals::sprite_map, offset) >> 1; }

    // Where the map's left bottom corner goes.
    void place_map(int32_t& left, int32_t& bottom) const {
        const gpr screen = get(globals::display);
        const bool use_narrow = field(screen, Display::height) < 0x180 && tall;
        globals::hud_narrow_font_used(rdram) = use_narrow;
        if (use_narrow) {
            globals::overlay_x_shift(rdram) = 0;
            globals::overlay_y_shift(rdram) = !wide;
            const int32_t by = !wide;
            if (right_of_pair) {
                left = shift(view(Scene::left) + view(Scene::width), by) - half(sprite_width) + 2;
                bottom = shift(view(Scene::top), by) + field(globals::sprite_map, sprite_height);
            } else {
                left = view(Scene::left) + shift(0x18, by);
                bottom = view(Scene::top) + shift(view(Scene::height) - 8, by);
            }
            return;
        }
        if (native && right_of_pair && !wdc::split_screen::as_in_rom()) {
            // Over the line between the views, at the top like the ROM's own.
            left = view(Scene::left) - half(sprite_width);
            bottom = view(Scene::top) + field(globals::sprite_map, sprite_height) + 8;
            return;
        }
        left = shift(view(Scene::left), get(globals::overlay_x_shift)) + 0xC;
        if (lower) bottom = shift(view(Scene::top), get(globals::overlay_y_shift)) + half(sprite_height) - 1;
        else bottom = shift(view(Scene::top) + view(Scene::height), get(globals::overlay_y_shift)) - 8;
    }

    // What the player chose to show: 0 nothing, 1 everything, 2 the dial only.
    int32_t level() const { return view(Scene::hud_overridden) != 0 ? view(Scene::override_level) : view(Scene::hud_level); }
    int32_t level_of(uint32_t index) const {
        return int32_t(frame.call(hud_choose_view_contents, address(globals::scenes.address + index * Scene::bytes)));
    }
    // Two views share one map, which the second draws over both.
    bool shows_map() const {
        const bool shared = right_of_pair || lower;
        if (level() != 1 && (!shared || (level_of(0) != 1 && level_of(1) != 1))) return false;
        return get(globals::scene_count) == 2 || shared;
    }
    void track_map(int32_t left, int32_t bottom) const {
        if (right_of_pair || lower) {
            const gpr screen = get(globals::display);
            frame.call(frame_set_scissor, 0, 0, field(screen, Display::width), field(screen, Display::height));
        }
        const auto outline = [&](int32_t dx, int32_t dy) {
            sprite(globals::sprite_map.address, left + dx, bottom - field(globals::sprite_map, sprite_height) + dy);
        };
        if (narrow() && get(globals::overlay_x_shift) == 0 && get(globals::overlay_y_shift) == 0) {
            outline(-1, 0);
            outline(1, 0);
            outline(0, -1);
            outline(0, 1);
        }
        outline(0, 0);

        // Every car's edge first, then its dot: the players' last, on top.
        const gpr page = sheet();
        const auto colors = [&](uint32_t palette) { MEM_W(sprite_colors, page) = palette; };
        const gpr dots_x = frame.local(0x108), dots_y = frame.local(0xE8);
        const auto draw_dot = [&](int32_t i) {
            frame.call(hud_draw_text, page, ADD32(font(), dot), field(dots_x, i * 4), field(dots_y, i * 4));
        };
        colors(globals::map_dot_shadow.address);
        for (int32_t i = 0; i < get(globals::race_car_count); ++i) {
            // Map scale and origin, in half pixels.
            const auto pixel = [&](int axis) {
                const float along = real(wdc::car::object(i), Car::position + axis) + load_float(rdram, address(globals::map_offsets.address + uint32_t(axis)));
                return (int32_t(along * load_float(rdram, address(globals::map_scales.address + uint32_t(axis))) + 64.0f) + 1) >> 1;
            };
            const int32_t at_x = pixel(Vec3::x) + left - 2, at_y = bottom - pixel(Vec3::y) - 2;
            frame.call(hud_draw_text, page, ADD32(font(), dot_edge), at_x, at_y);
            MEM_W(i * 4, dots_x) = at_x + 1;
            MEM_W(i * 4, dots_y) = at_y + 1;
        }
        int32_t own = 0, rival = 0;
        const gpr first = globals::scenes, second = address(globals::scenes.address + 2 * Scene::bytes);
        for (int32_t i = 0; i < get(globals::race_car_count); ++i) {
            const int32_t object = int32_t(wdc::car::object(i));
            if (object == field(first, Scene::car)) own = i;
            else if (object == field(second, Scene::car)) rival = i;
            else draw_dot(i);
        }
        if (get(globals::scene_count) >= 3) {
            colors(globals::map_rival_dot.address);
            draw_dot(rival);
        }
        colors(globals::map_own_dot.address);
        draw_dot(own);
        colors(globals::hud_white.address);
    }

    int32_t text_width(gpr glyphs) const { return int32_t(frame.call(hud_text_width, glyphs)); }
    void label(int glyphs, int32_t centre, int32_t top) const {
        frame.call(hud_draw_centered_text, sheet(), ADD32(font(), glyphs), centre, top);
    }
    void time(int32_t left, int32_t top, float seconds) const {
        frame.call(hud_draw_time, sheet(), font(), left, top, seconds);
    }

    // The lap being driven of the race's, and the player's place over it.
    // Returns the row below both.
    int32_t race_position(int32_t left, int32_t right, int32_t top, int32_t lap) const {
        const gpr line = frame.local(0x70);
        int glyphs = 0;
        const auto add = [&](int offset) { MEM_W(glyphs++ * 4, line) = int32_t(ADD32(font(), offset)); };
        const auto count = [&](int32_t value) {
            if (value >= 10) add(digits + value / 10 * glyph_bytes);
            add(digits + value % 10 * glyph_bytes);
        };
        count(lap);
        add(slash);
        count(get(globals::race_lap_count));
        MEM_W(glyphs * 4, line) = 0;

        const int32_t width = text_width(line);
        const int32_t start = right_of_pair ? right - width : left;
        frame.call(hud_draw_text, sheet(), line, start, top + 0xA);
        frame.call(hud_draw_text, sheet(), ADD32(font(), lap_label), start + ((width - field(font(), lap_glyph + glyph_width) + 1) >> 1), top);

        const int32_t box = narrow() ? 0xA : 0xF, gap = narrow() ? 4 : 8, small = get(globals::hud_narrow_font_used);
        const int32_t whole = field(font(), first_place_glyph + glyph_width) + box - 1;
        const int32_t place_x = right_of_pair ? right - gap - width - whole : gap + left + width;
        part(sheet(), place_x, top - small + 4, 0, -0x14, whole, small * 2 + 0x12);
        const gpr digit = address(globals::hud_digit.address + uint32_t(field(car, Car::place)) * cell_bytes);
        // Places count from 0, so it is the next digit's.
        part(sheet(), place_x, top + 4, field(digit, cell_bytes + cell_s), field(digit, cell_bytes + cell_t), box, 0x12);
        frame.call(hud_draw_text, sheet(), ADD32(font(), places + field(car, Car::place) * label_bytes), place_x + box - 1, top + 0xB);
        return top + 0x1B;
    }

    // Lap and race times at one side, the time to beat at the other.
    void timing() const {
        if (narrow()) {
            globals::overlay_x_shift(rdram) = get(globals::overlay_y_shift) == 0;
            globals::overlay_y_shift(rdram) = 0;
        }
        const int32_t left = shift(view(Scene::left), get(globals::overlay_x_shift)) + 0xB, right = right_edge() - 0xB;
        const int32_t top = shift(view(Scene::top), get(globals::overlay_y_shift)) + 8;
        const int32_t time_width = 2 * field(font(), colon + glyph_width) + (narrow() ? 0x19 : 0x2E);
        const int32_t half_time = int32_t(uint32_t(time_width) >> 1);

        const int32_t half_label = text_width(ADD32(font(), race_label)) >> 1;
        const int32_t centre = right_of_pair || below ? right - half_label : half_label + left;
        const int32_t far_centre = right - (text_width(ADD32(font(), record_label)) >> 1) - 1;
        const int32_t far_left = far_centre - half_time;

        const int32_t lap = std::min(field(car, Car::lap), get(globals::race_lap_count) - 1) + 1;
        const int32_t first_row = top + 2;
        const int32_t mode = get(globals::next_race_kind);
        int32_t row = first_row;
        if (get(globals::race_against) != 0 && mode != 1) row = race_position(left, right, lower ? top + 0x4A : top, lap);
        if (split) {
            if (below) row = first_row;
        } else if (mode != 1 && mode != 7) {
            label(race_label, centre, row);
            time(centre - half_time, row + 0xA, real(car, Car::race_time));
            row += 0x17;
        }

        label(laps_label, centre, row);
        const int32_t shown = split ? 1 : 3;
        for (int32_t i = shown < lap ? lap - shown : 0; i < lap; ++i) {
            row += 0xA;
            time(centre - half_time, row, real(car, Car::lap_times + i * 4));
        }

        if (split) return;
        row = first_row;
        if (mode == 1) {
            label(qualifying_label, far_centre - 1, row);
            time(far_left, row + 0xA, globals::next_race_rival_time(rdram));
            return;
        }
        if (get(globals::race_against) != 0) {
            label(record_label, far_centre, row);
            time(far_left, row + 0xA, globals::next_race_best_lap(rdram));
            row += 0x17;
        }
        label(best_label, far_centre, row);
        time(far_left, row + 0xA, real(car, Car::best_lap));
    }

    void draw() {
        wrong_way_sign();
        find_layout();
        if (!split && wdc::telemetry::replaces_panel.load(std::memory_order_relaxed)) {
            wdc::telemetry::panel_level = level(); // src/ui/race_hud.cpp draws the rest
            frame.call(sprite_end_drawing, globals::sprite_text);
            return;
        }
        const gpr configuration = ADD32(scene, Scene::hud);
        const int32_t speed = int32_t(speed_unit() * real(car, Car::speed));
        // The digit strip continues with neutral and reverse.
        int32_t gear = field(car, Car::gear) + 1;
        if (gear < 2 && field(car, Car::reversing) != 0) gear = -1;
        if (gear <= 0) gear += 11;
        const float angle = turn_needle(configuration);

        // Beside another view everything keeps to the edge it is made for.
        using wdc::hud::Side;
        const bool pair = (left_of_pair || right_of_pair) && !wdc::split_screen::as_in_rom();
        const auto pin = [&](Side side) { if (pair) wdc::hud::race_begin(rdram, side); };
        wdc::hud::race_begin(rdram, pair ? Side::right : Side::automatic);
        globals::overlay_x_shift(rdram) = field(configuration, panel_x_shift);
        globals::overlay_y_shift(rdram) = wdc::hud::native_layout(rdram) ? 0 : field(configuration, panel_y_shift);
        panel = wdc::hud::race_panel(rdram, configuration);
        x = view(Scene::left) + field(panel, panel_x) + 1;
        y = view(Scene::top) + field(panel, panel_y) - 1;
        if (get(globals::overlay_x_shift) != 0 && wide) x -= view(Scene::left) >> 1;
        if (get(globals::overlay_y_shift) != 0 && tall) y -= view(Scene::top) >> 1;
        if (native && pair) {
            // From a stacked view's corner to this one's, and nearer to the edge.
            const gpr screen = get(globals::display);
            x += view(Scene::width) - field(screen, Display::width) + 16;
            y += view(Scene::height) - field(screen, Display::height) / 2;
        }
        else if (left_of_pair) x -= 0x56;

        if (get(globals::next_race_kind) == 7) target_speed_sign(speed);
        if (level() != 0) speedometer(speed, gear, angle);
        int32_t map_left, map_bottom;
        place_map(map_left, map_bottom);
        pin(Side::left);
        if (shows_map()) track_map(map_left, map_bottom);
        pin(left_of_pair ? Side::left : Side::right);
        if (level() == 1) timing();
        wdc::hud::race_end(rdram);
        frame.call(sprite_end_drawing, globals::sprite_text);
    }
};
}

extern "C" void hud_draw_race(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = globals::active_scene(rdram);
    if (MEM_W(Scene::secondary, scene) != 0) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x200);
    if (frame.call(frame_callback_is_set, address(entry::race_run_frame)) == 0) return;
    const gpr screen = globals::display(rdram);
    const bool native = wdc::hud::native_layout(rdram);
    if (native) globals::overlay_y_shift(rdram) = 0;
    Hud drawer{rdram, ctx, frame, scene, gpr(MEM_W(Scene::car, scene)), native,
               int32_t(MEM_W(Display::full_width, screen)) >= 0x181, !native && int32_t(MEM_W(Display::full_height, screen)) >= 0x101,
               false, false, false, false, false};
    drawer.draw();
}
