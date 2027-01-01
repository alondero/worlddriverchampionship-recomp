#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wdc::hud {
// BOSS forwards E0 unchanged (ROM DMEM dispatch table -> 0x17DC). It is
// unused by WDC and is consumed by our renderer before reaching RT64.
constexpr uint32_t marker = 0xE0574443;
constexpr uint32_t end_marker = 0xFFFFFFFF;
constexpr uint32_t edge_fill = 0xFFFFFFFE; // begins a menu-art bracket
constexpr uint32_t menu_ticker_base = 0xFFFFFFFD; // extends the ticker backing to the right edge
constexpr uint32_t menu_bars = 0xFFFFFFFC; // extends menu bars to the left edge
constexpr uint32_t menu_right = 0xFFFFFFFB; // begins a right-edge menu ticker strip
// Menu frame art fills the original picture. For a texrect at RDP 10.2
// quarter-pixel x [ulx, lrx) with S10.5 s and S5.10 dsdx, return fills from
// that art edge to the output edge in RT64 stretch-rect coordinates, where
// 0..width*4 spans the output. Each repeats the outer texel column (dsdx 0),
// overlapping the art by one pixel to hide rounding and misalignment.
struct Fill { int32_t x0, x1, s; };
struct Fills { unsigned count = 0; Fill fill[2]{}; };
enum class FillEdges { none, both, left, right };
inline FillEdges menu_fill_edges(uint32_t payload) {
    switch (payload) {
        case edge_fill: return FillEdges::both;
        case menu_bars: return FillEdges::left;
        case menu_ticker_base: return FillEdges::right;
        default: return FillEdges::none;
    }
}
inline Fills edge_fills(int32_t ulx, int32_t lrx, int32_t uls, int32_t dsdx,
                        unsigned width, float scale, FillEdges edges = FillEdges::both) {
    Fills out;
    if (!(scale > 1.0f) || !width || lrx <= ulx) return out;
    // A regular rect keeps its proportions about the frame's centre.
    const int32_t right = int32_t(width * 4), inset = 16 * 4; // TV overscan margin
    auto shown = [&](int32_t x) { return width * 2.0f + (x - width * 2.0f) / scale; };
    if ((edges == FillEdges::both || edges == FillEdges::left) && ulx <= inset)
        out.fill[out.count++] = {0, int32_t(std::ceil(shown(ulx))) + 4, uls + dsdx / 64};
    if ((edges == FillEdges::both || edges == FillEdges::right) && lrx >= right - inset)
        out.fill[out.count++] = {int32_t(std::floor(shown(lrx))) - 4, right,
                                 uls + int32_t(int64_t(dsdx) * (lrx - ulx - 2) / 128)};
    return out;
}
inline float travel_scale(float camera_scale, int placement) {
    return placement == 0 ? 0.0f :
        (placement == 1 ? std::min(camera_scale, 4.0f / 3.0f) : camera_scale) - 1.0f;
}
inline float edge_shift(float anchor, float width, float camera_scale, int placement) {
    return (anchor - width / 2.0f) * travel_scale(camera_scale, placement);
}
// Horizontal pinning preserves rectangles that lie wholly in one half of the
// ROM viewport. A rectangle crossing the midpoint (notably a full-width
// cinematic backing) stays centered rather than tearing its layout by choosing
// an arbitrary edge. Coordinates are RDP 10.2 quarter pixels; the viewport is
// in framebuffer pixels.
enum class RectAnchor { left, right, center };
// Where a bracket pins everything in it. Auto decides for each rectangle, which
// tears what crosses the middle; a half beside another one is too narrow for that.
enum class Side { automatic, left, right, view_center };
constexpr unsigned side_shift = 28;
inline uint32_t view_marker(uint32_t left, uint32_t right, Side side) { return uint32_t(side) << side_shift | left << 16 | right; }
struct ViewMarker { uint32_t left, right; Side side; };
inline ViewMarker read_view_marker(uint32_t payload) {
    return {payload >> 16 & 0xFFF, payload & 0xFFFF, Side(payload >> side_shift & 3)};
}
inline RectAnchor texrect_anchor(uint32_t w0, uint32_t w1, uint32_t left, uint32_t right) {
    const int32_t ulx = (w1 >> 12) & 0xFFF;
    const int32_t lrx = (w0 >> 12) & 0xFFF;
    const int32_t midpoint = int32_t((left + right) * 2);
    if (lrx <= midpoint) return RectAnchor::left;
    if (ulx >= midpoint) return RectAnchor::right;
    return RectAnchor::center;
}
// Command lengths in 64-bit words. Track continuation words across BOSS DMA
// chunks: a texture coefficient that resembles a marker is still payload.
inline unsigned command_words(uint32_t word) {
    const unsigned op = (word >> 24) & 63;
    if (op >= 8 && op <= 15)
        return 4 + ((op & 4) ? 8 : 0) + ((op & 2) ? 8 : 0) + ((op & 1) ? 2 : 0);
    return op == 36 || op == 37 ? 2 : 1;
}
struct Stream {
    unsigned remaining = 0;
    bool consume(uint32_t w0) {
        if (remaining) { --remaining; return false; }
        remaining = command_words(w0) - 1;
        return w0 == marker;
    }
};
// Display-list framing for one task. The graphics worker owns this. Guest
// memory is not modified.
struct RdpTask {
    Stream stream{};
    FillEdges fill_edges = FillEdges::none;
    bool fill_pending = false;
    uint32_t fill_w0 = 0, fill_w1 = 0;
};
// Walk one BOSS chunk of word-swapped RDP bytes. `memory` may be RDRAM or
// DMEM. Rectangles are aligned and extended but never rewritten: the drawers in
// src/ own their layout. The sink observes what RT64 would be given:
//   guest(begin, end)           unchanged bytes in this chunk
//   align(w0, w1)               a bracketed rectangle, before RT64 reads it
//   scissor(w0, w1)             a clip set inside a bracket, after RT64 read it
//   marker(payload)             E0574443 consumed; not submitted
//   fill(rect_w0, rect_w1, c0, c1, edges)  menu-art fill, after its guest rect
// `hud_active` is the renderer's bracket flag. A marker callback may change
// it before the next command. The callback must clear it the way end-of-HUD
// does, including for an edge-fill marker, or later rectangles align against
// a bracket that already closed.
template <class Sink>
inline void walk_rdp(const uint8_t* memory, uint32_t start, uint32_t end,
                     bool& hud_active, RdpTask& task, Sink&& sink) {
    uint32_t run = start;
    auto guest_until = [&](uint32_t until) {
        if (run < until) sink.guest(run, until);
        run = until;
    };
    for (uint32_t pos = start; pos < end; pos += 8) {
        const auto* words = reinterpret_cast<const uint32_t*>(memory + pos);
        const bool boundary = task.stream.remaining == 0;
        const unsigned op = (words[0] >> 24) & 63;
        if (task.stream.consume(words[0])) {
            guest_until(pos);
            const uint32_t payload = words[1];
            sink.marker(payload);
            task.fill_edges = menu_fill_edges(payload);
            run = pos + 8;
        } else if (boundary && task.fill_edges != FillEdges::none && op == 36) {
            task.fill_w0 = words[0];
            task.fill_w1 = words[1];
            task.fill_pending = true;
        } else if (!boundary && task.fill_pending && task.stream.remaining == 0) {
            guest_until(pos + 8);
            sink.fill(task.fill_w0, task.fill_w1, words[0], words[1], task.fill_edges);
            task.fill_pending = false;
        } else if (boundary && hud_active && (op == 36 || op == 37)) {
            guest_until(pos);
            sink.align(words[0], words[1]);
        } else if (boundary && hud_active && op == 45) {
            guest_until(pos + 8);
            sink.scissor(words[0], words[1]);
        }
    }
    guest_until(end);
}
void set_placement(int placement);
float needle_shift(float x, float width, float scale);
// Placement policy for recovered text and menu drawers, on the game thread.
// Begin/end pairs bracket one drawer's packets in the frame arena; each end is
// a no-op when its begin emitted nothing.
void race_intro_begin(uint8_t* rdram);
void race_intro_end(uint8_t* rdram);
void race_begin(uint8_t* rdram, Side side = Side::automatic);
// What follows belongs to the middle of a view that has another one beside it. Does nothing in other layouts.
// Returns whether race_end() must follow.
bool view_center_begin(uint8_t* rdram, uint64_t scene);
void race_end(uint8_t* rdram);
// Whether a 240-line picture fills the window from a doubled buffer (display
// modes 6 and 8), so HUD and text drawers keep a normal picture's coordinates.
// Every drawer that can run in those modes asks this: the race HUD, the
// countdown, and, through CentredLines or directly, the pause panel and race
// texts. The renderer does not correct what they emit.
bool native_layout(uint8_t* rdram);
// The 0x18-byte HUD configuration to draw with: `panel`, or a normal race's. Two
// players get the small dial, which hud_draw_race moves into the corner of a view beside another.
uint64_t race_panel(uint8_t* rdram, uint64_t panel);
void menu_fill_begin(uint8_t* rdram);
void menu_fill_end(uint8_t* rdram);
void menu_ticker_begin(uint8_t* rdram, uint64_t ticker);
void menu_ticker_scroll(uint8_t* rdram);
void menu_ticker_end(uint8_t* rdram);
void menu_buttons_begin(uint8_t* rdram);
void menu_buttons_end(uint8_t* rdram);
}
