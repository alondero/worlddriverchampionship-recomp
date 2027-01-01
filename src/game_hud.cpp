#include "game_hud.h"
#include "game_split_screen.h"
#include "game_camera.h"
#include "game_menu.h"
#include "game_text.h"
#include "log.h"
#include "guest_memory.h"
#include "recomp.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <algorithm>
#include <atomic>
#include <cstring>

namespace {
using layout::Command, layout::Display, layout::Scene;

using wdc::menu::Ticker;
constexpr int ticker_text_width = Ticker::text + wdc::text::Text::width;

std::atomic<int> placement{1};
// Game-thread state, used only while a bracketed HUD drawer builds packets.
bool active = false;
bool intro_active = false;
uint32_t left = 0, right = 0;
wdc::hud::Side pinned = wdc::hud::Side::automatic;

// USA frame arena: frame_commands is the ascending BOSS command cursor;
// packet_cursor is the descending packet cursor used by draw_memory_display_list.
// Both are u32 KSEG0 pointers into runtime-owned word-swapped RDRAM. Reserve
// a complete 64-byte BOSS DMA block plus one 8-byte link, on the game thread
// before task submission. Validate both ends and collision before any write.
// Lifetime is the ROM's frame arena; no host pointers survive submission.
// Invalid cursors abort, like the existing native guest bridges; a full arena
// returns false with nothing written. `spare` keeps room for that many later
// packets. Replace this adapter when a guest HUD implementation can emit
// explicit alignment itself.
bool emit(uint8_t* rdram, uint32_t payload, unsigned spare = 0) {
    const uint32_t cursor = globals::frame_commands(rdram);
    const uint32_t top = globals::packet_cursor(rdram);
    wdc_require_guest_range(cursor, 8, 8);
    wdc_require_guest_range(top - 64, 64, 8);
    if (uint64_t(cursor) + 8 * (spare + 1) >= uint64_t(top) - 64 * (spare + 1)) return false;
    const gpr packet = int32_t(top - 64);
    std::memset(rdram + (uint32_t(packet) & 0x7FFFFF), 0, 64);
    MEM_W(Command::first, packet) = wdc::hud::marker;
    MEM_W(Command::second, packet) = payload;
    MEM_W(Command::bytes + Command::first, packet) = 0xDF000000; // BOSS raw-list terminator, not sent to RDP.
    MEM_W(Command::first, int32_t(cursor)) = 0x0E000000;
    MEM_W(Command::second, int32_t(cursor)) = uint32_t(packet) & 0xFFFFFF;
    globals::packet_cursor(rdram) = uint32_t(packet);
    globals::frame_commands(rdram) = cursor + Command::bytes;
    return true;
}
void require(bool emitted) {
    if (emitted) return;
    wdc::log(wdc::LogLevel::Warn, "[wdc] HUD marker exhausted frame arena\n");
    std::abort();
}
// Validate and open a HUD viewport bracket. `spare` reserves room for later
// packets owned by the caller; a full arena returns false with nothing written.
bool begin_viewport(uint8_t* rdram, unsigned spare, wdc::hud::Side side, gpr scene) {
    wdc_require_guest_range(scene, 16, 4);
    const int32_t x = MEM_W(Scene::left, scene), width = MEM_W(Scene::width, scene);
    if (x < 0 || width <= 0 || x + int64_t(width) > 4096) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] invalid HUD viewport\n");
        std::abort();
    }
    left = x; right = x + width; pinned = side;
    if (!emit(rdram, wdc::hud::view_marker(left, right, side), spare)) return false;
    active = true;
    return true;
}
bool filling = false;
bool ticker_layout = false;
bool buttons_layout = false;
}
namespace wdc::hud {
void set_placement(int value) { placement = value; }
float needle_shift(float x, float width, float scale) {
    if (!active) return 0.0f;
    const float middle = (left + right) / 2.0f;
    const float anchor = pinned == Side::view_center ? middle :
        pinned == Side::left || (pinned == Side::automatic && x < middle) ? float(left) : float(right);
    return edge_shift(anchor, width, scale, placement.load());
}
}

// hud_draw_race has a second race-HUD layout for a 240-line picture in a
// buffer twice that tall (modes 6 and 8). Three inputs select it:
// - the s32 stack flag at sp+0x1F0 (in the ROM's code; buffer height >
//   256), which moves layout edges and, through hud_narrow_font_used, picks the narrow
//   timing font;
// - the scene's 0x18-byte HUD configuration at Scene::hud, held in a1.
//   scene_apply_layout copies it from a ROM table chosen by layout, s32 variant
//   high_resolution_scenes and s32 player count scene_players. One-player mode 6 (variant 0)
//   gets hud_letterbox_low: the small dial, placed for the doubled picture;
// - the s32 Y shift at overlay_y_shift, copied from that configuration at
//   hud_draw_race, which makes the blitters double sprite heights.
// A console shows that picture as a half-height letterbox; this port fills the
// window with it, which is the normal layout's shape. src/game_race_hud.cpp
// therefore ignores the flag and the Y shift there, clears any Y shift a
// previous drawer left and, in mode 6, reads the entry a normal race with the
// same player count copies (hud_full_low, or hud_rows_low for two players) for that
// frame. Neither the scene nor the table is written.
// Mode 8 (variant 1) keeps its entry, which already has no Y shift. Game
// thread only. The u32 at display is a ROM-owned KSEG0 pointer to the active
// descriptor: Display::height is the logical height and Display::full_height the
// buffer height, in pixels. The read fails open: a bad pointer keeps the ROM's own layout. Remove
// when this port presents H-RES as the console does.
bool wdc::hud::native_layout(uint8_t* rdram) {
    if (!rdram) return false;
    const uint32_t descriptor = uint32_t(globals::display(rdram));
    if (descriptor < wdc::guest::ram || descriptor - wdc::guest::ram > wdc::guest::ram_bytes - 16 || (descriptor & 3)) return false;
    const int32_t logical_h = MEM_W(Display::height, int32_t(descriptor)), buffer_h = MEM_W(Display::full_height, int32_t(descriptor));
    return logical_h > 0 && int64_t(buffer_h) == int64_t(logical_h) * 2;
}
uint64_t wdc::hud::race_panel(uint8_t* rdram, uint64_t panel) {
    if (!native_layout(rdram) || globals::high_resolution_scenes(rdram) != 0) return panel;
    return int32_t(globals::scene_players(rdram) == 2 ? globals::hud_rows_low.address : globals::hud_full_low.address);
}

// The active scene pointer at active_scene is a ROM-owned u32. Its first four
// s32 fields are viewport x/y/width/height in framebuffer pixels. Read only on
// the game-thread HUD boundary; validate before use, retain values not pointers.
void wdc::hud::race_begin(uint8_t* rdram, Side side) {
    require(begin_viewport(rdram, 0, side, globals::active_scene(rdram)));
}
bool wdc::hud::view_center_begin(uint8_t* rdram, uint64_t scene) {
    if (split_screen::as_in_rom()) return false;
    wdc_require_guest_range(scene, Scene::bytes, 4);
    if (MEM_W(Scene::width, scene) * 2 > int32_t(MEM_W(Display::width, globals::display(rdram)))) return false;
    require(begin_viewport(rdram, 0, Side::view_center, scene));
    return true;
}
void wdc::hud::race_end(uint8_t* rdram) {
    if (active) require(emit(rdram, wdc::hud::end_marker));
    active = false;
}

// race_draw_text's scene-0xA branch draws the championship race
// information overlay. Bracketing only that branch pins its left cup/track text and right best-time text in wide
// output; center-crossing cinematic backing remains centered through
// texrect_anchor. The frame arena is a synchronous game-thread read/write in
// word-swapped RDRAM. No guest pointers or values are retained after
// submission; an invalid scene/arena aborts through the shared HUD emitter. A
// full arena skips this cosmetic bracket, with room reserved for its end
// packet. Remove with a guest layout that owns wide race-intro placement.
void wdc::hud::race_intro_begin(uint8_t* rdram) {
    if (intro_active || active) return;
    intro_active = begin_viewport(rdram, 1, Side::automatic, globals::active_scene(rdram));
}
void wdc::hud::race_intro_end(uint8_t* rdram) {
    if (!intro_active) return;
    race_end(rdram);
    intro_active = false;
}

// USA menu frame art (src/game_menu_art.cpp): title_band_draw's band blit and
// separator_bar_draw's separator-bar blit, each bracketed on the game
// thread around one sprite call. Overlays the band builder draws afterwards
// stay outside. The renderer extends the bracketed texrects' outer columns
// to the output edges. Cosmetic: a full arena skips the bracket entirely.
void wdc::hud::menu_fill_begin(uint8_t* rdram) {
    filling = emit(rdram, wdc::hud::edge_fill, 1);
}
void wdc::hud::menu_fill_end(uint8_t* rdram) {
    // Begin reserved this packet; the blit's own use of the arena could still
    // exhaust it, and an open bracket would extend unrelated menu art.
    if (filling) require(emit(rdram, wdc::hud::end_marker));
    filling = false;
}

// USA menu ticker ticker_draw_news(object) and vertical button-list drawer
// menu_draw_button_list(object). In wide output the optional fixed ticker backing
// gets a right edge fill. The scrolling sprites then draw once between the
// ROM's title clip and the physical right edge. Button art gets a left edge
// fill before the ROM draws the labels.
// The ticker object is ROM-owned. ticker_text_width is the nested text width in
// pixels. Ticker::copies and Ticker::drawn are its repetition count, initialized
// by ticker_show_text as trunc(312/width)+2. Ticker::style selects the backing
// blit. All are s32 words in runtime-owned
// word-swapped RDRAM, accessed synchronously on the game thread. Invalid
// object memory aborts through the range helper; nonpositive text widths
// leave the ROM count intact. No pointers are retained. Remove with a guest
// menu layout that owns wide placement.
void wdc::hud::menu_ticker_begin(uint8_t* rdram, uint64_t object) {
    wdc_require_guest_range(object, 0x30, 4);
    const float scale = wdc::camera::width_scale();
    const bool wide = scale > 1.0f;
    const int32_t width = MEM_W(ticker_text_width, object);
    if (width > 0) {
        const float span = wide ? 320.0f * scale : 312.0f;
        const int32_t count = int32_t(std::min(250.0f, span / float(width) + 2.0f));
        MEM_W(Ticker::copies, object) = count;
        MEM_W(Ticker::drawn, object) = count;
    }
    ticker_layout = wide && MEM_W(Ticker::style, object) && emit(rdram, wdc::hud::menu_ticker_base, 1);
}
void wdc::hud::menu_ticker_scroll(uint8_t* rdram) {
    // A new marker closes the backing's fill bracket. If there's only room
    // for its reserved end, close it before submitting the scrolling sprites.
    const bool scroll = wdc::camera::width_scale() > 1.0f && emit(rdram, wdc::hud::menu_right, 1);
    if (ticker_layout && !scroll) require(emit(rdram, wdc::hud::end_marker));
    ticker_layout = scroll;
}
void wdc::hud::menu_ticker_end(uint8_t* rdram) {
    if (ticker_layout) require(emit(rdram, wdc::hud::end_marker));
    ticker_layout = false;
}
void wdc::hud::menu_buttons_begin(uint8_t* rdram) {
    buttons_layout = wdc::camera::width_scale() > 1.0f && emit(rdram, wdc::hud::menu_bars, 1);
}
void wdc::hud::menu_buttons_end(uint8_t* rdram) {
    if (buttons_layout) require(emit(rdram, wdc::hud::end_marker));
    buttons_layout = false;
}
