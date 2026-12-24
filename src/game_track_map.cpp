#include "game_track.h"

#include <initializer_list>

extern "C" {
void func_80019E28(uint8_t*, recomp_context*); // address, byte value, bytes: fill
void func_8001A320(uint8_t*, recomp_context*); // out, source: copies x and y
void func_8001A340(uint8_t*, recomp_context*); // vector: negate x and y
void func_8001A3AC(uint8_t*, recomp_context*); // out, a, b, factor: a + b * factor, x and y
void func_8001A3E8(uint8_t*, recomp_context*); // out, a, b: a - b, x and y
void func_8001A40C(uint8_t*, recomp_context*); // vector, divisor: x and y
void func_8001A4C0(uint8_t*, recomp_context*); // out, a, b: the middle, x and y
void wdc_length2(uint8_t*, recomp_context*);   // vector: length of x and y in f0
}

// The race display's map of the course: a 64 by 64 picture with 3 bits of
// intensity and 1 of alpha, 32 bytes a row, high half first. It is drawn once,
// when a course is chosen, by walking the road with a round of dots on a grid
// of twice the size. The race display puts the cars on it with `map_middle`
// and `map_scale`, see src/game_race_hud.cpp.
namespace {
using namespace wdc::track;

constexpr int rows = 64, row_bytes = 32;
constexpr int fine = rows * 2;                       // pixels of the grid that is drawn on
constexpr int border = 6;                            // of those, left free over both sides
constexpr gpr race_mode = address(0x800923E4);
constexpr gpr mirrored_track = address(0x800923D8);  // s32
constexpr int two_player = 4, small_map = 48;        // pixels, for the smaller views

// Intensity for each set of four grid pixels that make up one of the map: 0,
// 5, 9, 13 or 15 for the number that are set.
constexpr gpr coverage = address(0x80090940);        // u8[16]
constexpr int faint = 1, strong = 9;
constexpr int gate_from = 0x08, gate_to = 0x14;
constexpr float past_line = 2.0f;                    // metres the start line sticks out of the road

class Map {
public:
    Map(uint8_t* rdram, const Frame& frame, gpr track) : rdram(rdram), frame(frame), track(track) {}

    void draw() const {
        const gpr first = MEM_W(road + road_first, pointer(rdram, track, data, data_bytes));
        frame.call(func_80019E28, ADD32(track, map), 0, rows * row_bytes);
        fit(first);
        each_node(first, [&](gpr node, bool) { draw_segment(node); });
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < rows; x += 2) shade(ADD32(row(y), x >> 1));
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < rows; ++x)
                if (beside_road(x, y)) set(x, y, faint); // opaque black
        draw_start_line();
        for (int y = 1; y < rows; y += 2) swap_words(row(y));
    }

private:
    uint8_t* rdram;
    const Frame& frame;
    gpr track;

    gpr row(int64_t y) const { return ADD32(track, map + y * row_bytes); }
    float real(gpr vector, int axis) const { return load_float(rdram, vector, axis * 4); }

    template <typename Visit>
    void each_node(gpr first, Visit visit) const {
        gpr piece = first;
        do {
            wdc_require_guest_range(piece, nodes, 4);
            for (int32_t i = 0; i < int32_t(MEM_W(segment_count, piece)); ++i) {
                const gpr node = ADD32(item(piece, i, node_bytes), nodes);
                wdc_require_guest_range(node, 2 * node_bytes, 4);
                visit(node, i == 0 && piece == first);
            }
            piece = MEM_W(next, piece);
        } while (piece != first);
    }

    // Finds the middle of the road and the scale at which its longer side fits.
    void fit(gpr first) const {
        const int32_t size = MEM_W(0, race_mode) == two_player ? small_map : rows;
        const gpr least = frame.local(0xE4), most = frame.local(0xDC); // [2]
        for (gpr corner : {least, most})
            for (int axis = 0; axis < 2; ++axis) store_float(rdram, corner, axis * 4, 0.0f);
        each_node(first, [&](gpr node, bool is_first) {
            if (is_first) {
                frame.call(func_8001A320, least, node);
                frame.call(func_8001A320, most, node);
                return;
            }
            for (int axis = 0; axis < 2; ++axis) {
                const float at = real(node, axis);
                if (at < real(least, axis)) store_float(rdram, least, axis * 4, at);
                else if (real(most, axis) < at) store_float(rdram, most, axis * 4, at);
            }
        });
        const gpr middle = ADD32(track, map_middle), scale = ADD32(track, map_scale);
        frame.call(func_8001A4C0, middle, least, most);
        frame.call(func_8001A340, middle);
        frame.call(func_8001A3E8, scale, most, least);
        const int longer = real(scale, 1) < real(scale, 0) ? 0 : 1;
        const float fitting = float(size * 2 - border) / real(scale, longer);
        for (int axis = 0; axis < 2; ++axis) store_float(rdram, scale, axis * 4, fitting);
        if (MEM_W(0, mirrored_track) != 0) store_float(rdram, scale, 0, -real(scale, 0));
    }
    // Where a point is on the fine grid.
    int32_t pixel(gpr point, int axis) const {
        const float along = real(point, axis) + real(ADD32(track, map_middle), axis);
        return TRUNC_W_S(real(ADD32(track, map_scale), axis) * along + float(fine / 2));
    }
    // Makes `step` the unit vector from `from` to `to` and returns how far it is.
    float measure(gpr step, gpr from, gpr to) const {
        frame.call(func_8001A3E8, step, to, from);
        const float length = frame.call_float(wdc_length2, step);
        if (length != 0.0f) frame.call(func_8001A40C, step, length);
        return length;
    }

    // Sets 3 by 3 grid pixels at every metre. For now a byte holds the grid's
    // pixels of two map pixels, 0 to 3 in the low half and 4 to 7 in the high.
    void draw_segment(gpr node) const {
        const gpr step = frame.local(0xC4), point = frame.local(0xBC);
        const float length = measure(step, node, ADD32(node, node_bytes));
        for (float along = 0.0f; along < length; along += 1.0f) {
            frame.call(func_8001A3AC, point, node, step, along);
            const int32_t x = pixel(point, 0), y = pixel(point, 1);
            for (int dy = -1; dy < 2; ++dy)
                for (int dx = -1; dx < 2; ++dx) set_fine(x + dx, y + dy);
        }
    }
    void set_fine(uint32_t x, uint32_t y) const {
        if (x >= fine || y >= fine) return;
        const int bit = (x & 2 ? 0 : 4) | (y & 1 ? 0 : 2) | (x & 1 ? 0 : 1);
        MEM_B(x >> 2, row(y >> 1)) = MEM_BU(x >> 2, row(y >> 1)) | 1 << bit;
    }
    void shade(gpr pixels) const {
        const int set = MEM_BU(0, pixels);
        MEM_B(0, pixels) = MEM_BU(set & 0xF, coverage) | MEM_BU(set >> 4, coverage) << 4;
    }

    int get(int x, int y) const {
        const int both = MEM_BU(x >> 1, row(y));
        return x & 1 ? both & 0xF : both >> 4;
    }
    void set(int x, int y, int bits) const {
        MEM_B(x >> 1, row(y)) = MEM_BU(x >> 1, row(y)) | (x & 1 ? bits : bits << 4);
    }
    // Whether a pixel is on the road or next to it. Across a corner only a
    // pixel that is mostly road counts.
    bool beside_road(int x, int y) const {
        for (int dy = -1; dy < 2; ++dy)
            for (int dx = -1; dx < 2; ++dx) {
                const int at_x = x + dx, at_y = y + dy;
                if (at_x < 0 || at_x >= rows || at_y < 0 || at_y >= rows) continue;
                if (get(at_x, at_y) > (dx != 0 && dy != 0 ? strong : faint)) return true;
            }
        return false;
    }

    // A black line across the road at the first gate, to the first step behind
    // its end. The ROM checks the pixels against the size of the fine grid,
    // twice that of the map.
    void draw_start_line() const {
        const gpr gate = MEM_W(first_gate, pointer(rdram, state, data, data_bytes));
        const gpr step = frame.local(0x68), point = frame.local(0x60);
        const float end = measure(step, ADD32(gate, gate_from), ADD32(gate, gate_to)) + past_line;
        for (float along = -past_line;; along += 1.0f) {
            frame.call(func_8001A3AC, point, ADD32(gate, gate_from), step, along);
            blacken(pixel(point, 0) >> 1, pixel(point, 1) >> 1);
            if (end < along) break;
        }
    }
    void blacken(uint32_t x, uint32_t y) const {
        if (x >= fine || y >= fine) return;
        const gpr both = ADD32(row(y), x >> 1);
        MEM_B(0, both) = MEM_BU(0, both) & (x & 1 ? 0xF0 : 0x0F);
        set(x, y, faint);
    }
    // Texture memory wants the two words of a pair the other way round in
    // every odd row.
    void swap_words(gpr pixels) const {
        for (int offset = 0; offset < row_bytes; offset += 8) {
            const int32_t kept = MEM_W(offset, pixels);
            MEM_W(offset, pixels) = MEM_W(offset + 4, pixels);
            MEM_W(offset + 4, pixels) = kept;
        }
    }
};
}

// USA func_800351D4(track): draws the map of the loaded course and stores its
// place and scale. In a two-player race it uses only the middle 48 pixels, and
// on a mirrored track it is mirrored.
extern "C" void func_800351D4(uint8_t* rdram, recomp_context* ctx) {
    const gpr track = ctx->r4;
    wdc_require_guest_range(track, reversed + 4, 4);
    const Frame frame(rdram, ctx, 0xF8);
    Map(rdram, frame, track).draw();
}
