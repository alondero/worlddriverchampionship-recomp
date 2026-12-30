#include "game_car.h"
#include "game_framerate.h"
#include "game_hud.h"
#include "guest_call.h"
#include "guest_memory.h"
#include "race_timebase.h"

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
// scene at 8007E570: the wrong way sign, speedometer, track map, position,
// laps and times. Positions are framebuffer pixels; the two shifts at 8007FE80
// select a doubled picture and make the blitters double their sprites.
//
// The port keeps the normal layout when a 240-line picture fills the window,
// reads the sign's age in stock samples, and brackets everything but the sign
// so wide output can pin it to the picture's edges.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

constexpr gpr current_scene = address(0x8007E570), view_count = address(0x8007E574);
constexpr gpr display = address(0x8007D75C), samples = address(wdc::timebase::race_steps),
    held = address(wdc::timebase::race_held);
constexpr gpr race_mode = address(0x800923E4);
constexpr gpr car_count = address(0x80080D90), lap_count = address(0x8007DDF4), race_against = address(0x8007DDF8);
constexpr gpr x_shift = address(0x8007FE80), y_shift = address(0x8007FE84);
constexpr gpr narrow_font = address(0x80080640), units = address(0x80099980);
constexpr gpr target_frames = address(0x80080D8C);
constexpr gpr needle_tip = address(0x80080D7C), needle_left = address(0x80080D5C), needle_right = address(0x80080D6C);
constexpr uint32_t first_view = 0x800ABE40, view_bytes = 0x1418;

// Sprites, and the palettes a sprite's +1C points to.
constexpr uint32_t wrong_way = 0x80080030, large_digits = 0x80080308, small_digits = 0x80080370, dial = 0x800803D8,
    dial_cap = 0x80080440, dial_units = 0x80080168, small_dial = 0x800804A8, small_dial_cap = 0x80080510,
    small_mph = 0x80080098, small_other = 0x80080100, needle = 0x80080578, map = 0x800802A0, text = 0x800801D0,
    narrow_text = 0x80080238;
constexpr gpr large_digit_colors = address(0x80080324);
constexpr uint32_t white = 0x8007FF40, yellow = 0x8007FF60, red = 0x8007FF80, dot_shadow = 0x8007FFA0,
    own_dot = 0x8007FFB0, rival_dot = 0x8007FFC0;
constexpr int sprite_width = 0xC, sprite_height = 0x10, sprite_colors = 0x1C;
constexpr int full_size = 0x100;

// Scene, HUD configuration and car fields.
constexpr int hidden = 0x7C, hud = 0x2C4, car_field = 0x2E0, sign_since = 0x1414, camera_mode = 0x1400;
constexpr int panel_style = 0, panel_x = 4, panel_y = 8, panel_x_shift = 0xC, panel_y_shift = 0x10, needle_angle = 0x14;
constexpr int car_forward = 0x14, car_position = 0x44, reversing = 0x2F0, speed_field = 0x3A4, line_field = 0x3C4,
    segment_field = 0x3C8, lap_field = 0xA18, place = 0xA24, lap_times = 0xA44, best_time = 0xABC, race_time = 0xAC0,
    target_speed = 0xB64, gear_field = 0xDE4, revolutions = 0x1898;

// Glyph strings of the timing font, 16 bytes each from +70.
constexpr int digits = 0x70, slash = 0x150, wide_digit = 0x168, qualifying_label = 0x1A0, race_label = 0x1B0,
    record_label = 0x1C0, best_label = 0x1D0, lap_label = 0x1E0, laps_label = 0x1F0, places = 0x2A0, dot_edge = 0x350,
    dot = 0x360;

struct Hud {
    uint8_t* rdram;
    recomp_context* ctx;
    const wdc::guest::Frame& frame;
    gpr scene, car;
    bool wide, tall;     // a doubled buffer's columns and rows
    bool split, below;   // two rows of views; the second player's is the lower
    bool left_of_pair, right_of_pair, lower;
    gpr panel = 0;
    int32_t x = 0, y = 0; // the speedometer's corner

    int32_t get(gpr global) const { return MEM_W(0, global); }
    int32_t field(gpr base, int offset) const { return MEM_W(offset, base); }
    float real(gpr base, int offset) const { return load_float(rdram, base, offset); }
    int32_t view(int offset) const { return field(scene, offset); } // 0 x, 4 y, 8 width, C height
    static int32_t shift(int32_t value, int32_t by) { return value >> (by & 31); }
    int32_t right_edge() const { return shift(view(0) + view(8), get(x_shift)); }

    void sprite(uint32_t image, int32_t left, int32_t top) const {
        frame.call(sprite_draw_whole, address(image), left, top, full_size);
    }
    void part(gpr image, int32_t left, int32_t top, int32_t s, int32_t t, int32_t width, int32_t height) const {
        frame.call(sprite_draw_part, image, left, top, s, t, width, height, full_size);
    }

    // Flashes once the car has faced back along the driving line for a second.
    void wrong_way_sign() const {
        if (view(camera_mode) == 2 || field(car, line_field) == 0) return;
        const gpr node = ADD32(field(car, line_field), uint32_t(field(car, segment_field)) * 24);
        const gpr ahead = frame.local(0x1E4);
        frame.call(vec3_direction_between, ahead, ADD32(node, 0x28), ADD32(node, 0x40));
        if (!(frame.call_float(vec3_dot, ADD32(car, car_forward), ahead) < -0.5f)) {
            MEM_W(sign_since, scene) = 0;
            return;
        }
        if (view(sign_since) == 0) MEM_W(sign_since, scene) = get(samples);
        const uint32_t age = uint32_t(get(samples)) - uint32_t(view(sign_since));
        if (age <= 32 || (age & 0x18) == 0) return;
        if (wide) MEM_W(0, x_shift) = 1;
        if (tall) MEM_W(0, y_shift) = 1;
        sprite(wrong_way, shift(view(0) + (view(8) >> 1), get(x_shift)) - (field(address(wrong_way), sprite_width) >> 1),
               shift(view(4) + (view(0xC) >> 2), get(y_shift)));
    }

    // Two views side by side share a row; the scene two entries on is the
    // second player's, and its top edge tells the arrangements apart.
    void find_layout() {
        const int32_t index = (int32_t(scene) - int32_t(first_view)) / int32_t(view_bytes);
        split = get(view_count) >= 3;
        below = field(address(first_view + 2 * view_bytes), 4) >= 0x41;
        right_of_pair = split && index != 0 && !below;
        left_of_pair = split && index < 1 && !below;
        lower = split && index != 0 && below;
    }

    bool metric() const { return MEM_BU(0, units) == 'K'; }
    float speed_unit() const { return load_float(rdram, address(metric() ? 0x8009B160 : 0x8009B168)); }
    float miles() const { return load_float(rdram, address(metric() ? 0x8009B164 : 0x8009B168)); }

    // Sweeps to the engine speed, at most 0.35 radians in 1/30 second.
    float turn_needle(gpr configuration) const {
        const float sweep = load_float(rdram, address(0x8009B16C));
        float revs = real(car, revolutions) * load_float(rdram, address(0x8009B170));
        if (!(0.0f < revs)) revs = -revs;
        if (revs < 800.0f) revs = 800.0f;
        const float wanted = sweep - sweep * revs * load_float(rdram, address(0x8009B174));
        float angle = real(configuration, needle_angle);
        if (angle == -1.0f) angle = wanted;
        if (get(held) != 0) return angle;
        const float part = float(wdc::framerate::picture_samples());
        if (wanted < angle) {
            angle -= load_float(rdram, address(0x8009B178)) * part;
            if (angle < wanted) angle = wanted;
        } else if (angle < wanted) {
            angle += load_float(rdram, address(0x8009B17C)) * part;
            if (wanted < angle) angle = wanted;
        }
        store_float(rdram, configuration, needle_angle, angle);
        return angle;
    }

    // Right-aligned digits; `padded` shows all three.
    void number(uint32_t image, int32_t value, int32_t left, int32_t top, bool padded) const {
        const bool large = image == large_digits;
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
        if (load_float(rdram, address(0x8009B184)) < ratio) {
            MEM_W(0, large_digit_colors) = red;
            if (1.25f < ratio) {
                if (get(held) == 0 && wdc::framerate::counts_picture()) MEM_W(0, target_frames) = get(target_frames) + 1;
                flashing = get(target_frames);
            }
        } else if (load_float(rdram, address(0x8009B188)) < ratio) {
            MEM_W(0, large_digit_colors) = yellow;
        } else {
            MEM_W(0, large_digit_colors) = white;
        }
        MEM_W(0, target_frames) = flashing;
        if ((flashing & 0xC) != 0xC) {
            int32_t left = shift(view(0) + (view(8) >> 1) - 6, get(x_shift));
            if (target >= 10) left += 6;
            if (target >= 100) left += 6;
            number(large_digits, target, left, y + 0x3E, false);
        }
        MEM_W(0, large_digit_colors) = white;
    }
    float target_unit() const { return metric() ? load_float(rdram, address(0x8009B180)) : miles(); }

    // Corners in quarter pixels: the tip, and the base's two sides.
    void draw_needle(float angle, float length, int32_t centre_x, int32_t centre_y, int32_t nudge) const {
        const int32_t across = int32_t(frame.call_float(math_table_cosine, angle) * length);
        const int32_t down = -int32_t(frame.call_float(math_table_sine, angle) * length);
        const int32_t left = centre_x * 4, top = centre_y * 4;
        const int32_t base_x = down * 10 >> 7, base_y = across * 10 >> 7;
        const auto corner = [&](gpr point, int32_t px, int32_t py) {
            MEM_W(0, point) = px + nudge;
            MEM_W(4, point) = py + nudge;
        };
        corner(needle_tip, left + across, top + down);
        corner(needle_left, left - base_x, top + base_y);
        corner(needle_right, left + base_x, top - base_y);
        frame.call(hud_draw_needle, address(needle), needle_left, needle_right, needle_tip);
    }
    void speedometer(int32_t speed, int32_t gear, float angle) const {
        const bool narrow = field(panel, panel_style) < 0;
        if (narrow) number(small_digits, speed, x + 0x41, y + 0x42, true);
        else number(large_digits, speed, x + 0x4F, y + 0x3E, true);
        if (field(panel, panel_style) <= 0) {
            part(address(small_digits), x + 0x31, y + 0x2A, gear * 9 + 1, 0, 9, 13);
            sprite(small_dial, x + 0x1E, y + 0x23);
            sprite(field(panel, panel_style) < 0 ? small_mph : small_other, x + 0x20, y + 0x23);
            sprite(small_dial_cap, x + 0x3E, y + 0x28);
            draw_needle(angle + load_float(rdram, address(0x8009B18C)), 120.0f, x + 0x34, y + 0x39, 2);
            return;
        }
        part(address(large_digits), x + 0x32, y + 0x19, gear * 15 + 1, 0, 15, 20);
        // Thickened by a pixel each way right of a 320-column picture.
        const auto thick = [&](uint32_t image, int32_t left, int32_t top) {
            if (x < 0x141 || get(x_shift) != 0 || get(y_shift) != 0) return;
            sprite(image, left - 1, top);
            sprite(image, left + 1, top);
        };
        thick(dial, x + 0x16, y + 0xF);
        sprite(dial, x + 0x16, y + 0xF);
        thick(dial_cap, x + 0x4D, y + 0x1B);
        sprite(dial_units, x + 0x24, y + 0x16);
        sprite(dial_cap, x + 0x4D, y + 0x1B);
        draw_needle(angle, 188.0f, x + 0x39, y + 0x32, 0);
    }

    bool narrow() const { return get(narrow_font) != 0; }
    gpr sheet() const { return address(narrow() ? narrow_text : text); }
    gpr font() const { return address(narrow() ? 0x80080644 : 0x800809B4); }
    int32_t half(int offset) const { return field(address(map), offset) >> 1; }

    // Where the map's left bottom corner goes.
    void place_map(int32_t& left, int32_t& bottom) const {
        const gpr screen = get(display);
        const bool use_narrow = field(screen, 4) < 0x180 && tall;
        MEM_W(0, narrow_font) = use_narrow;
        if (use_narrow) {
            MEM_W(0, x_shift) = 0;
            MEM_W(0, y_shift) = !wide;
            const int32_t by = !wide;
            if (right_of_pair) {
                left = shift(view(0) + view(8), by) - half(sprite_width) + 2;
                bottom = shift(view(4), by) + field(address(map), sprite_height);
            } else {
                left = view(0) + shift(0x18, by);
                bottom = view(4) + shift(view(0xC) - 8, by);
            }
            return;
        }
        left = shift(view(0), get(x_shift)) + 0xC;
        if (lower) bottom = shift(view(4), get(y_shift)) + half(sprite_height) - 1;
        else bottom = shift(view(4) + view(0xC), get(y_shift)) - 8;
    }

    // What the player chose to show: 0 nothing, 1 everything, 2 the dial only.
    int32_t level() const { return view(0x2EC) != 0 ? view(0x2F0) : view(0x2E8); }
    int32_t level_of(uint32_t index) const {
        return int32_t(frame.call(hud_choose_view_contents, address(first_view + index * view_bytes)));
    }
    // Two views share one map, which the second draws over both.
    bool shows_map() const {
        const bool shared = right_of_pair || lower;
        if (level() != 1 && (!shared || (level_of(0) != 1 && level_of(1) != 1))) return false;
        return get(view_count) == 2 || shared;
    }
    void track_map(int32_t left, int32_t bottom) const {
        if (right_of_pair || lower) {
            const gpr screen = get(display);
            frame.call(frame_set_scissor, 0, 0, field(screen, 0), field(screen, 4));
        }
        const auto outline = [&](int32_t dx, int32_t dy) {
            sprite(map, left + dx, bottom - field(address(map), sprite_height) + dy);
        };
        if (narrow() && get(x_shift) == 0 && get(y_shift) == 0) {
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
        colors(dot_shadow);
        for (int32_t i = 0; i < get(car_count); ++i) {
            // Map scale and origin, in half pixels.
            const auto pixel = [&](int axis) {
                const float along = real(wdc::car::object(i), car_position + axis) + load_float(rdram, address(0x80090920 + uint32_t(axis)));
                return (int32_t(along * load_float(rdram, address(0x80090928 + uint32_t(axis))) + 64.0f) + 1) >> 1;
            };
            const int32_t at_x = pixel(0) + left - 2, at_y = bottom - pixel(4) - 2;
            frame.call(hud_draw_text, page, ADD32(font(), dot_edge), at_x, at_y);
            MEM_W(i * 4, dots_x) = at_x + 1;
            MEM_W(i * 4, dots_y) = at_y + 1;
        }
        int32_t own = 0, rival = 0;
        const gpr first = address(first_view), second = address(first_view + 2 * view_bytes);
        for (int32_t i = 0; i < get(car_count); ++i) {
            const int32_t object = int32_t(wdc::car::object(i));
            if (object == field(first, car_field)) own = i;
            else if (object == field(second, car_field)) rival = i;
            else draw_dot(i);
        }
        if (get(view_count) >= 3) {
            colors(rival_dot);
            draw_dot(rival);
        }
        colors(own_dot);
        draw_dot(own);
        colors(white);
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
            if (value >= 10) add(digits + value / 10 * 16);
            add(digits + value % 10 * 16);
        };
        count(lap);
        add(slash);
        count(get(lap_count));
        MEM_W(glyphs * 4, line) = 0;

        const int32_t width = text_width(line);
        const int32_t start = right_of_pair ? right - width : left;
        frame.call(hud_draw_text, sheet(), line, start, top + 0xA);
        frame.call(hud_draw_text, sheet(), ADD32(font(), lap_label), start + ((width - field(font(), 0x48) + 1) >> 1), top);

        const int32_t box = narrow() ? 0xA : 0xF, gap = narrow() ? 4 : 8, small = get(narrow_font);
        const int32_t whole = field(font(), 0x118) + box - 1;
        const int32_t place_x = right_of_pair ? right - gap - width - whole : gap + left + width;
        part(sheet(), place_x, top - small + 4, 0, -0x14, whole, small * 2 + 0x12);
        const gpr digit = address(0x800805F0 + uint32_t(field(car, place)) * 8);
        part(sheet(), place_x, top + 4, field(digit, 8), field(digit, 0xC), box, 0x12);
        frame.call(hud_draw_text, sheet(), ADD32(font(), places + field(car, place) * 16), place_x + box - 1, top + 0xB);
        return top + 0x1B;
    }

    // Lap and race times at one side, the time to beat at the other.
    void timing() const {
        if (narrow()) {
            MEM_W(0, x_shift) = get(y_shift) == 0;
            MEM_W(0, y_shift) = 0;
        }
        const int32_t left = shift(view(0), get(x_shift)) + 0xB, right = right_edge() - 0xB;
        const int32_t top = shift(view(4), get(y_shift)) + 8;
        const int32_t time_width = 2 * field(font(), wide_digit) + (narrow() ? 0x19 : 0x2E);
        const int32_t half_time = int32_t(uint32_t(time_width) >> 1);

        const int32_t half_label = text_width(ADD32(font(), race_label)) >> 1;
        const int32_t centre = right_of_pair || below ? right - half_label : half_label + left;
        const int32_t far_centre = right - (text_width(ADD32(font(), record_label)) >> 1) - 1;
        const int32_t far_left = far_centre - half_time;

        const int32_t lap = std::min(field(car, lap_field), get(lap_count) - 1) + 1;
        const int32_t first_row = top + 2;
        const int32_t mode = get(race_mode);
        int32_t row = first_row;
        if (get(race_against) != 0 && mode != 1) row = race_position(left, right, lower ? top + 0x4A : top, lap);
        if (split) {
            if (below) row = first_row;
        } else if (mode != 1 && mode != 7) {
            label(race_label, centre, row);
            time(centre - half_time, row + 0xA, real(car, race_time));
            row += 0x17;
        }

        label(laps_label, centre, row);
        const int32_t shown = split ? 1 : 3;
        for (int32_t i = shown < lap ? lap - shown : 0; i < lap; ++i) {
            row += 0xA;
            time(centre - half_time, row, real(car, lap_times + i * 4));
        }

        if (split) return;
        row = first_row;
        if (mode == 1) {
            label(qualifying_label, far_centre - 1, row);
            time(far_left, row + 0xA, load_float(rdram, address(0x800923EC)));
            return;
        }
        if (get(race_against) != 0) {
            label(record_label, far_centre, row);
            time(far_left, row + 0xA, load_float(rdram, address(0x800923F0)));
            row += 0x17;
        }
        label(best_label, far_centre, row);
        time(far_left, row + 0xA, real(car, best_time));
    }

    void draw() {
        wrong_way_sign();
        find_layout();
        const gpr configuration = ADD32(scene, hud);
        const int32_t speed = int32_t(speed_unit() * real(car, speed_field));
        // The digit strip continues with neutral and reverse.
        int32_t gear = field(car, gear_field) + 1;
        if (gear < 2 && field(car, reversing) != 0) gear = -1;
        if (gear <= 0) gear += 11;
        const float angle = turn_needle(configuration);

        wdc::hud::race_begin(rdram);
        MEM_W(0, x_shift) = field(configuration, panel_x_shift);
        MEM_W(0, y_shift) = wdc::hud::native_layout(rdram) ? 0 : field(configuration, panel_y_shift);
        panel = wdc::hud::race_panel(rdram, configuration);
        x = view(0) + field(panel, panel_x) + 1;
        y = view(4) + field(panel, panel_y) - 1;
        if (get(x_shift) != 0 && wide) x -= view(0) >> 1;
        if (get(y_shift) != 0 && tall) y -= view(4) >> 1;
        if (left_of_pair) x -= 0x56;

        if (get(race_mode) == 7) target_speed_sign(speed);
        if (level() != 0) speedometer(speed, gear, angle);
        int32_t map_left, map_bottom;
        place_map(map_left, map_bottom);
        if (shows_map()) track_map(map_left, map_bottom);
        if (level() == 1) timing();
        wdc::hud::race_end(rdram);
        frame.call(sprite_end_drawing, address(text));
    }
};
}

extern "C" void hud_draw_race(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = MEM_W(0, current_scene);
    if (MEM_W(hidden, scene) != 0) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x200);
    if (frame.call(frame_callback_is_set, address(0x8000C560)) == 0) return;
    const gpr screen = MEM_W(0, display);
    const bool native = wdc::hud::native_layout(rdram);
    if (native) MEM_W(0, y_shift) = 0;
    Hud drawer{rdram, ctx, frame, scene, gpr(MEM_W(car_field, scene)),
               int32_t(MEM_W(8, screen)) >= 0x181, !native && int32_t(MEM_W(0xC, screen)) >= 0x101,
               false, false, false, false, false};
    drawer.draw();
}
