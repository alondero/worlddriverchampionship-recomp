#include "game_hud.h"
#include "game_camera.h"
#include "log.h"
#include "guest_memory.h"
#include "recomp.h"
#include <algorithm>
#include <atomic>
#include <cstring>

namespace {
std::atomic<int> placement{1};
// Game-thread state, used only while a bracketed HUD drawer builds packets.
bool active = false;
bool intro_active = false;
uint32_t left = 0, right = 0;

// USA frame arena: 0x8007ED84 is the ascending BOSS command cursor;
// 0x8007FE74 is the descending packet cursor used by func_8002D198.
// Both are u32 KSEG0 pointers into runtime-owned word-swapped RDRAM. Reserve
// a complete 64-byte BOSS DMA block plus one 8-byte link, on the game thread
// before task submission. Validate both ends and collision before any write.
// Lifetime is the ROM's frame arena; no host pointers survive submission.
// Invalid cursors abort, like the existing native guest bridges; a full arena
// returns false with nothing written. `spare` keeps room for that many later
// packets. Replace this adapter when a guest HUD implementation can emit
// explicit alignment itself.
bool emit(uint8_t* rdram, uint32_t payload, unsigned spare = 0) {
    const uint32_t cursor = MEM_W(0, int32_t(0x8007ED84));
    const uint32_t top = MEM_W(0, int32_t(0x8007FE74));
    wdc_require_guest_range(cursor, 8, 8);
    wdc_require_guest_range(top - 64, 64, 8);
    if (uint64_t(cursor) + 8 * (spare + 1) >= uint64_t(top) - 64 * (spare + 1)) return false;
    const gpr packet = int32_t(top - 64);
    std::memset(rdram + (uint32_t(packet) & 0x7FFFFF), 0, 64);
    MEM_W(0, packet) = wdc::hud::marker;
    MEM_W(4, packet) = payload;
    MEM_W(8, packet) = 0xDF000000; // BOSS raw-list terminator, not sent to RDP.
    MEM_W(0, int32_t(cursor)) = 0x0E000000;
    MEM_W(4, int32_t(cursor)) = uint32_t(packet) & 0xFFFFFF;
    MEM_W(0, int32_t(0x8007FE74)) = uint32_t(packet);
    MEM_W(0, int32_t(0x8007ED84)) = cursor + 8;
    return true;
}
void require(bool emitted) {
    if (emitted) return;
    wdc::log(wdc::LogLevel::Warn, "[wdc] HUD marker exhausted frame arena\n");
    std::abort();
}
// Validate and open a HUD viewport bracket. `spare` reserves room for later
// packets owned by the caller; a full arena returns false with nothing written.
bool begin_viewport(uint8_t* rdram, unsigned spare) {
    const gpr scene = MEM_W(0, int32_t(0x8007E570));
    wdc_require_guest_range(scene, 16, 4);
    const int32_t x = MEM_W(0, scene), width = MEM_W(8, scene);
    if (x < 0 || width <= 0 || x + int64_t(width) > 4096) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] invalid HUD viewport\n");
        std::abort();
    }
    left = x; right = x + width;
    if (!emit(rdram, (left << 16) | right, spare)) return false;
    active = true;
    return true;
}
bool filling = false;
bool ticker_layout = false;
bool buttons_layout = false;
bool results_positions = false;
}
namespace wdc::hud {
void set_placement(int value) { placement = value; }
float needle_shift(float x, float width, float scale) {
    if (!active) return 0.0f;
    const float anchor = x < (left + right) / 2.0f ? float(left) : float(right);
    return edge_shift(anchor, width, scale, placement.load());
}
void active_picture_size(uint8_t* rdram, int32_t& logical_h, int32_t& buffer_h) {
    logical_h = 0;
    buffer_h = 0;
    if (!rdram) return;
    const uint32_t pointer = uint32_t(MEM_W(0, int32_t(0x8007D75C)));
    if (pointer < 0x80000000u || pointer - 0x80000000u > 0x800000u - 16 || (pointer & 3))
        return;
    logical_h = MEM_W(4, int32_t(pointer));
    buffer_h = MEM_W(12, int32_t(pointer));
}
}

// USA func_8002E13C has a second race-HUD layout for a 240-line picture in a
// buffer twice that tall (modes 6 and 8). Three inputs select it:
// - the s32 stack flag at sp+0x1F0 (stored at 0x8002E1A4: buffer height >
//   256), which moves layout edges and, through 0x80080640, picks the narrow
//   timing font;
// - the scene's 0x18-byte HUD configuration at scene+0x2C4, held in a1.
//   func_8000FC18 copies it from a ROM table chosen by layout, s32 variant
//   0x8007E5B4 and s32 player count 0x8007E580. One-player mode 6 (variant 0)
//   gets 0x8007E61C: the small dial, placed for the doubled picture;
// - the s32 Y shift at 0x8007FE84, copied from that configuration at
//   0x8002E52C, which makes the blitters double sprite heights.
// A console shows that picture as a half-height letterbox; this port fills the
// window with it, which is the normal layout's shape. Before 0x8002E1A8, clear
// the flag and any Y shift a previous drawer left (func_8004D120 sets it).
// Before 0x8002E530, clear the copied Y shift and, in mode 6, point a1 at the
// entry a normal race with the same player count copies (0x8007E5BC, or
// 0x8007E5D4 for two players) for the rest of this frame. The builder only
// reads through a1 after that point (via sp+0x1C4), so neither the scene nor
// the table is written. Mode 8 (variant 1) keeps its entry, which already has
// no Y shift. Game thread only. The descriptor read fails open: a bad pointer
// keeps the ROM's own layout. The stack word is the builder's own; an invalid
// stack pointer aborts. Remove when this port presents H-RES as the console
// does.
namespace {
bool tall_picture(uint8_t* rdram) {
    int32_t logical_h = 0, buffer_h = 0;
    wdc::hud::active_picture_size(rdram, logical_h, buffer_h);
    return logical_h > 0 && int64_t(buffer_h) == int64_t(logical_h) * 2;
}
}
// USA results drawer func_80046D40 before 0x80047474: t9 is the s32 text
// resolution flag about to be stored at 0x80099C60. Unlike the centred pause
// panel, results double Y about row zero. Small team/car text (sprite +0x1C
// set by func_80050EC4) doubles only its origin, so the renderer's height-based
// correction cannot recognise it and the columns scroll at different speeds.
// Select native text coordinates for the whole results drawer when a 240-line
// picture fills the window from a doubled buffer. This also preserves the
// title and row clipping, rather than shifting ordinary text about row 120.
// Game-thread register hook; the only guest read is the validated ROM-owned
// display descriptor through tall_picture. A bad descriptor keeps the ROM's
// flag, as do real 480-line menus. No guest object or pointer is retained.
// Remove with a guest results drawer that owns the port's H-RES layout.
extern "C" void wdc_results_normal_text(uint8_t* rdram, recomp_context* ctx) {
    if (!tall_picture(rdram)) {
        results_positions = false;
        return;
    }
    const int32_t state = MEM_W(0, int32_t(0x80092CB0));
    results_positions = state >= 3 && state <= 5;
    ctx->r25 = 0;
}

// USA text placement helper func_80051028 before its entry: a2 is the signed
// y position in logical picture lines. Results scrolling was designed for
// H-RES position doubling: with the ROM's final scroll value of +10, the
// doubled winner row begins at y 40, below the row clip at y 35. The height
// correction above must not halve that position in the stretched picture, or
// the row settles at y 20 and is clipped away. Restore only the position
// component while the scrolling results drawer (states 3..5) is active.
// func_80051114 and func_80051164 forward here, so one entry hook covers
// direct, centred and right-aligned text exactly once. Static results screens
// keep the port's native layout. Game-thread register hook using host state
// owned by this file; a bad descriptor never enables it. Remove with a guest
// results drawer that owns the port's H-RES layout.
extern "C" void wdc_results_text_y(uint8_t* rdram, recomp_context* ctx) {
    if (results_positions) ctx->r6 = int32_t(uint32_t(ctx->r6)) * 2;
}
extern "C" void wdc_results_end(uint8_t*, recomp_context*) {
    results_positions = false;
}

// USA scene-0xA race-information branch in func_80046D40 before 0x80046F80:
// r11 is the s32 text resolution flag about to be stored at 0x80099C60.
// As in results, the small driver/time font doubles only its origin in a doubled buffer,
// separating it from the larger heading when the port fills the window.
// Select native text coordinates for the whole drawer in that presentation.
// Game-thread register hook; the only guest read is the validated ROM-owned
// display descriptor through tall_picture. A bad descriptor keeps the ROM's
// flag, as do real 480-line menus. No guest object or pointer is retained.
extern "C" void wdc_race_intro_normal_text(uint8_t* rdram, recomp_context* ctx) {
    if (tall_picture(rdram)) ctx->r11 = 0;
}

extern "C" void wdc_hud_normal_layout(uint8_t* rdram, recomp_context* ctx) {
    if (!tall_picture(rdram)) return;
    wdc_require_guest_range(ctx->r29 + 0x1F0, 4, 4);
    MEM_W(0x1F0, ctx->r29) = 0;
    MEM_W(0, int32_t(0x8007FE84)) = 0;
}
extern "C" void wdc_hud_normal_shift(uint8_t* rdram, recomp_context* ctx) {
    if (!tall_picture(rdram)) return;
    MEM_W(0, int32_t(0x8007FE84)) = 0;
    if (MEM_W(0, int32_t(0x8007E5B4)) != 0) return;
    ctx->r5 = int32_t(MEM_W(0, int32_t(0x8007E580)) == 2 ? 0x8007E5D4 : 0x8007E5BC);
}

// The active scene pointer at 0x8007E570 is a ROM-owned u32. Its first four
// s32 fields are viewport x/y/width/height in framebuffer pixels. Read only on
// the game-thread HUD boundary; validate before use, retain values not pointers.
extern "C" void wdc_hud_begin(uint8_t* rdram, recomp_context*) {
    require(begin_viewport(rdram, 0));
}
extern "C" void wdc_hud_end(uint8_t* rdram, recomp_context*) {
    if (active) require(emit(rdram, wdc::hud::end_marker));
    active = false;
}

// USA func_80046D40's scene-0xA branch draws the championship race
// information overlay. The generated begin hook sits after the ROM's scene
// test, so reaching it is itself the overlay-active condition. Bracketing only
// that branch pins its left cup/track text and right best-time text in wide
// output; center-crossing cinematic backing remains centered through
// texrect_anchor. The frame arena is a synchronous game-thread read/write in
// word-swapped RDRAM. No guest pointers or values are retained after
// submission; an invalid scene/arena aborts through the shared HUD emitter. A
// full arena skips this cosmetic bracket, with room reserved for its end
// packet. Remove with a guest layout that owns wide race-intro placement.
extern "C" void wdc_race_intro_begin(uint8_t* rdram, recomp_context* ctx) {
    if (intro_active || active) return;
    intro_active = begin_viewport(rdram, 1);
}
extern "C" void wdc_race_intro_end(uint8_t* rdram, recomp_context* ctx) {
    if (!intro_active) return;
    wdc_hud_end(rdram, ctx);
    intro_active = false;
}

// USA menu frame art: func_800500E0's band blit (0x80050104) and
// func_8005063C's separator-bar blit (0x8005065C), each bracketed on the game
// thread around one sprite call. Overlays the band builder draws afterwards
// stay outside. The renderer extends the bracketed texrects' outer columns
// to the output edges. Cosmetic: a full arena skips the bracket entirely.
extern "C" void wdc_menu_fill_begin(uint8_t* rdram, recomp_context*) {
    filling = emit(rdram, wdc::hud::edge_fill, 1);
}
extern "C" void wdc_menu_fill_end(uint8_t* rdram, recomp_context*) {
    // Begin reserved this packet; the blit's own use of the arena could still
    // exhaust it, and an open bracket would extend unrelated menu art.
    if (filling) require(emit(rdram, wdc::hud::end_marker));
    filling = false;
}

// USA menu ticker func_8004F840(object) and vertical button-list drawer
// func_8005A9E8(object). In wide output the optional fixed ticker backing
// gets a right edge fill. The scrolling sprites then draw once between the
// ROM's title clip and the physical right edge. Button art gets a left edge
// fill before the ROM draws the labels.
// The ticker object is ROM-owned. Its word at +0x2C is the nested text width
// in pixels (text object +0x24, width +8). Words +4/+8 are its repetition
// count, initialized by func_8004F694 as trunc(312/width)+2. The word at
// +0x20 selects the backing blit. All are s32 words in runtime-owned
// word-swapped RDRAM, accessed synchronously on the game thread. Invalid
// object memory aborts through the range helper; nonpositive text widths
// leave the ROM count intact. No pointers are retained. Remove with a guest
// menu layout that owns wide placement.
extern "C" void wdc_menu_ticker_begin(uint8_t* rdram, recomp_context* ctx) {
    const gpr object = ctx->r4;
    wdc_require_guest_range(object, 0x30, 4);
    const float scale = wdc::camera::width_scale();
    const bool wide = scale > 1.0f;
    const int32_t width = MEM_W(0x2C, object);
    if (width > 0) {
        const float span = wide ? 320.0f * scale : 312.0f;
        const int32_t count = int32_t(std::min(250.0f, span / float(width) + 2.0f));
        MEM_W(4, object) = count;
        MEM_W(8, object) = count;
    }
    ticker_layout = wide && MEM_W(0x20, object) && emit(rdram, wdc::hud::menu_ticker_base, 1);
}
extern "C" void wdc_menu_ticker_scroll(uint8_t* rdram, recomp_context*) {
    // A new marker closes the backing's fill bracket. If there's only room
    // for its reserved end, close it before submitting the scrolling sprites.
    const bool scroll = wdc::camera::width_scale() > 1.0f && emit(rdram, wdc::hud::menu_right, 1);
    if (ticker_layout && !scroll) require(emit(rdram, wdc::hud::end_marker));
    ticker_layout = scroll;
}
extern "C" void wdc_menu_ticker_end(uint8_t* rdram, recomp_context*) {
    if (ticker_layout) require(emit(rdram, wdc::hud::end_marker));
    ticker_layout = false;
}
extern "C" void wdc_menu_buttons_begin(uint8_t* rdram, recomp_context*) {
    buttons_layout = wdc::camera::width_scale() > 1.0f && emit(rdram, wdc::hud::menu_bars, 1);
}
extern "C" void wdc_menu_buttons_end(uint8_t* rdram, recomp_context*) {
    if (buttons_layout) require(emit(rdram, wdc::hud::end_marker));
    buttons_layout = false;
}
