#undef NDEBUG
#include "game_hud.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

// Sample span RT64's drawRect builds before the >> 7. `vertical` selects the
// axis applied to screen Y: dtdy for an ordinary rect, dsdx when flipped.
// Width and height match FixedRect::width/height for 10.2 coordinates.
int64_t rdp_axis_span(wdc::hud::Texrect rect, bool vertical) {
    const bool flip = ((rect.w0 >> 24) & 63) == 37;
    const int32_t ulx = (rect.w1 >> 12) & 0xFFF, uly = rect.w1 & 0xFFF;
    const int32_t lrx = (rect.w0 >> 12) & 0xFFF, lry = rect.w0 & 0xFFF;
    const int32_t rect_w = ((lrx + 3) >> 2) - ((ulx + 3) >> 2);
    const int32_t rect_h = ((lry + 3) >> 2) - ((uly + 3) >> 2);
    const int32_t dsdx = int16_t(rect.w3 >> 16);
    const int32_t dtdy = int16_t(uint16_t(rect.w3));
    const int32_t along_x = (flip ? rect_h : rect_w) << 2;
    const int32_t along_y = (flip ? rect_w : rect_h) << 2;
    const int64_t s = int64_t(dsdx) * along_x;
    const int64_t t = int64_t(dtdy) * along_y;
    if (flip) return vertical ? s : t;
    return vertical ? t : s;
}

struct Submission {
    std::vector<std::vector<uint32_t>> guest_spans;
    std::vector<std::vector<uint32_t>> copies;
    std::vector<std::vector<uint32_t>> aligns;
    std::vector<std::vector<uint32_t>> fills;
    std::vector<wdc::hud::FillEdges> fill_edges;
    std::vector<uint32_t> held_words;
    const uint8_t* memory = nullptr;
    bool* hud = nullptr;
    void guest(uint32_t begin, uint32_t end) {
        std::vector<uint32_t> words((end - begin) / 4);
        std::memcpy(words.data(), memory + begin, end - begin);
        guest_spans.push_back(words);
    }
    void corrected(wdc::hud::Texrect fixed) {
        copies.push_back({fixed.w0, fixed.w1, fixed.w2, fixed.w3});
    }
    void align(uint32_t w0, uint32_t w1) { aligns.push_back({w0, w1}); }
    void marker(uint32_t) { if (hud) *hud = false; }
    void fill(uint32_t w0, uint32_t w1, uint32_t c0, uint32_t c1, wdc::hud::FillEdges edges) {
        fills.push_back({w0, w1, c0, c1});
        fill_edges.push_back(edges);
    }
    void held(uint32_t w0, uint32_t w1) { held_words = {w0, w1}; }
};

int main() {
    using namespace wdc::hud;
    // Every RDP triangle variant, including a marker-shaped coefficient split
    // across DMA chunks, must preserve framing. Texrect continuation too.
    for (unsigned opcode : {8, 9, 10, 11, 12, 13, 14, 15, 36, 37}) {
        Stream stream;
        assert(!stream.consume(opcode << 24));
        const unsigned words = command_words(opcode << 24);
        for (unsigned i = 1; i < words; ++i) assert(!stream.consume(marker));
        assert(stream.consume(marker));
        assert(stream.remaining == 0);
    }
    assert(edge_shift(320, 320, 1, 2) == 0);
    assert(edge_shift(320, 320, 2, 0) == 0);
    assert(std::abs(edge_shift(320, 320, 2, 1) - 160.0f / 3) < 0.001f);
    assert(edge_shift(320, 320, 2, 2) == 160);
    assert(edge_shift(0, 320, 2, 2) == -160);
    assert(edge_shift(160, 320, 2, 2) == 0); // internal split edge stays centered

    // Main-menu band art: 2x-magnified 152-pixel columns at x 8..160 and
    // 160..312 in a 320-pixel frame, 16:9 output (scale 4/3).
    const Fills left = edge_fills(8 * 4, 160 * 4, 0, 512, 320, 4.0f / 3);
    assert(left.count == 1);
    assert(left.fill[0].x0 == 0);
    assert(left.fill[0].x1 == 184 + 4); // shown art edge plus one pixel
    assert(left.fill[0].s == 8);        // first pixel centre: 0.25 texel
    const Fills right = edge_fills(160 * 4, 312 * 4, 0, 512, 320, 4.0f / 3);
    assert(right.count == 1);
    assert(right.fill[0].x0 == 1096 - 4 && right.fill[0].x1 == 320 * 4);
    assert(right.fill[0].s == 2424);    // last pixel centre: 75.75 texels
    // A full-width separator bar reaches both output edges.
    const Fills bar = edge_fills(8 * 4, 312 * 4, 64, 512, 320, 2.0f);
    assert(bar.count == 2 && bar.fill[0].x1 == 640 - 304 + 4 && bar.fill[1].x0 == 640 + 304 - 4);
    assert(bar.fill[0].s == 72);
    // Buttons fill only the left, and the fixed ticker backing only the right.
    const Fills button = edge_fills(8 * 4, 312 * 4, 64, 512, 320, 2.0f, FillEdges::left);
    const Fills backing = edge_fills(8 * 4, 312 * 4, 64, 512, 320, 2.0f, FillEdges::right);
    assert(button.count == 1 && button.fill[0].x0 == 0 && button.fill[0].x1 == bar.fill[0].x1);
    assert(button.fill[0].s == bar.fill[0].s);
    assert(backing.count == 1 && backing.fill[0].x0 == bar.fill[1].x0 && backing.fill[0].x1 == 320 * 4);
    assert(backing.fill[0].s == bar.fill[1].s);
    // Art touching only the 16-pixel overscan margin still counts; interior art does not.
    assert(edge_fills(16 * 4, 100 * 4, 0, 1024, 320, 2.0f).count == 1);
    assert(edge_fills(17 * 4, 303 * 4, 0, 1024, 320, 2.0f).count == 0);
    // 4:3 and narrow outputs have no space to fill; degenerate rects are ignored.
    assert(edge_fills(8 * 4, 312 * 4, 0, 512, 320, 1.0f).count == 0);
    assert(edge_fills(8 * 4, 312 * 4, 0, 512, 320, 0.75f).count == 0);
    assert(edge_fills(8 * 4, 8 * 4, 0, 512, 320, 2.0f).count == 0);
    assert(edge_fills(8 * 4, 312 * 4, 0, 512, 0, 2.0f).count == 0);

    // Words are the RDP texrect after the BOSS E4/E1/F1 rewrite. Mode 6
    // draws a 240-line picture in a 480-line buffer; the doubled sprites grow
    // about its centre line (row 120), which is where the correction halves.
    // func_8004D120, the race-start countdown, executed from the ROM by
    // wdc_camera_rom in mode 1 and mode 6 at 0.5 s. It reaches func_8002DAD0
    // with Y scale 1 in mode 6: rows 102..138 instead of 111..129.
    const Texrect digit_native{0xE4300204u, 0x002001BCu, 0x02E0014Fu, 0x0200FE00u};
    const Texrect digit_y{0xE4300228u, 0x00200198u, 0x02E0014Fu, 0x0200FF00u};
    assert(correct_hres_texrect(digit_y, 240, 480) == digit_native);
    assert(correct_hres_texrect(digit_native, 240, 480) == digit_native);
    // Mode 8 also doubles X (high half 0x0100). Not executed: this pair only
    // checks that the X step and X edges are left alone.
    const Texrect digit_both{0xE4300228u, 0x00200198u, 0x02E0014Fu, 0x0100FF00u};
    const Texrect digit_x{0xE4300204u, 0x002001BCu, 0x02E0014Fu, 0x0100FE00u};
    assert(correct_hres_texrect(digit_both, 240, 480) == digit_x);
    assert(correct_hres_texrect(digit_x, 240, 480) == digit_x);
    // Live Hawaii practice capture (WDC_RDP_CAPTURE), in-race pause menu,
    // H-RES then NORM. The game's own H-RES layout sits 2 pixels further
    // right, so X stays as captured and Y must equal the NORM capture.
    auto same_y = [](const Texrect& a, const Texrect& b) {
        return (a.w0 & 0xFFFu) == (b.w0 & 0xFFFu) && (a.w1 & 0xFFFu) == (b.w1 & 0xFFFu);
    };
    // "RESUME", func_8006DA18 through func_80051028: rows 70..90 -> 95..105.
    const Texrect text_tall{0xE4244168u, 0x00198118u, 0x00000760u, 0x02000100u};
    const Texrect text_native{0xE42441A4u, 0x0019817Cu, 0x00000760u, 0x02000200u};
    const Texrect text_norm{0xE423C1A4u, 0x0019017Cu, 0x00000760u, 0x02000200u};
    assert(correct_hres_texrect(text_tall, 240, 480) == text_native);
    assert(same_y(text_native, text_norm));
    assert(correct_hres_texrect(text_native, 240, 480) == text_native);
    // func_8006DA18 with sprite byte +0x1C set only moves the origin and
    // keeps 0x02000200 (blitter executed with X=40 Y=50; not a pause packet).
    const Texrect text_shifted{0xE40E01B8u, 0x000A0190u, 0x00000760u, 0x02000200u};
    assert(correct_hres_texrect(text_shifted, 240, 480) == text_shifted);
    // Pause panel, func_8006D22C: rows 60..104 -> 90..112.
    const Texrect chrome_tall{0xE438C1A0u, 0x001840F0u, 0x000006A0u, 0x02000100u};
    const Texrect chrome_native{0xE438C1C0u, 0x00184168u, 0x000006A0u, 0x02000200u};
    const Texrect chrome_norm{0xE43841C0u, 0x0017C168u, 0x000006A0u, 0x02000200u};
    assert(correct_hres_texrect(chrome_tall, 240, 480) == chrome_native);
    assert(same_y(chrome_native, chrome_norm));
    assert(correct_hres_texrect(chrome_native, 240, 480) == chrome_native);
    const Texrect chrome_shifted{0xE438C148u, 0x001840F0u, 0x000006A0u, 0x02000200u};
    assert(correct_hres_texrect(chrome_shifted, 240, 480) == chrome_shifted);
    // func_8006CA7C, opcode 37, the pause panel's left edge: rows 58..192 ->
    // 89..156. Flag set doubles both screen Y edges and stores dtdy 0x100.
    // RT64 runs dsdx along screen Y and dtdy along screen X, so the corrected
    // packet must match the flag-clear packet on both texture axes.
    const Texrect flip_tall{0xE5188300u, 0x001840E8u, 0x000007F0u, 0x02000100u};
    const Texrect flip_native{0xE5188270u, 0x00184164u, 0x000007F0u, 0x02000200u};
    const Texrect flip_norm{0xE5180270u, 0x0017C164u, 0x000007F0u, 0x02000200u};
    assert(correct_hres_texrect(flip_tall, 240, 480) == flip_native);
    assert(same_y(flip_native, flip_norm));
    assert(correct_hres_texrect(flip_native, 240, 480) == flip_native);
    assert(rdp_axis_span(correct_hres_texrect(flip_tall, 240, 480), false) == rdp_axis_span(flip_norm, false));
    assert(rdp_axis_span(correct_hres_texrect(flip_tall, 240, 480), true) == rdp_axis_span(flip_norm, true));
    // The digit low half is an X-axis step when the rect is flipped.
    // func_8006CA7C does not emit it, so a flipped 0xFF00 packet stays put.
    const Texrect flip_digit{0xE5188308u, 0x001840F0u, 0x000007F0u, 0x0200FF00u};
    assert(correct_hres_texrect(flip_digit, 240, 480) == flip_digit);
    assert(rdp_axis_span(correct_hres_texrect(text_tall, 240, 480), true) == rdp_axis_span(text_norm, true));
    assert(rdp_axis_span(correct_hres_texrect(text_tall, 240, 480), false) == rdp_axis_span(text_norm, false));
    assert(rdp_axis_span(correct_hres_texrect(digit_y, 240, 480), true) == rdp_axis_span(digit_native, true));
    assert(rdp_axis_span(correct_hres_texrect(digit_y, 240, 480), false) == rdp_axis_span(digit_native, false));
    assert(rdp_axis_span(correct_hres_texrect(digit_both, 240, 480), true) == rdp_axis_span(digit_x, true));
    assert(rdp_axis_span(correct_hres_texrect(digit_both, 240, 480), false) == rdp_axis_span(digit_x, false));
    assert(rdp_axis_span(correct_hres_texrect(chrome_tall, 240, 480), true) == rdp_axis_span(chrome_norm, true));
    assert(rdp_axis_span(correct_hres_texrect(chrome_tall, 240, 480), false) == rdp_axis_span(chrome_norm, false));
    // Menus (logical 480, buffer 480) and normal racing (240, 240) already
    // match the sampled picture. The background divider's 0x04000400 step,
    // a non-rect opcode, and an inverted position-only rect stay put.
    for (const Texrect& packet : {text_tall, text_shifted, digit_y, chrome_tall, flip_tall}) {
        assert(correct_hres_texrect(packet, 480, 480) == packet);
        assert(correct_hres_texrect(packet, 240, 240) == packet);
    }
    const Texrect divider{0xE40E01F0u, 0x000A0190u, 0x00000740u, 0x04000400u};
    assert(correct_hres_texrect(divider, 240, 480) == divider);
    const Texrect triangle{0xC80001F0u, 0x000A0190u, 0x00000740u, 0x02000100u};
    assert(correct_hres_texrect(triangle, 240, 480) == triangle);
    const Texrect inverted{0xE40E0010u, 0x000A0190u, 0x00000740u, 0x02000200u};
    assert(correct_hres_texrect(inverted, 240, 480) == inverted);
    assert(correct_hres_texrect(text_tall, 0, 0) == text_tall);
    assert(correct_hres_texrect(text_tall, -240, -480) == text_tall);
    assert(correct_hres_texrect(text_tall, 240, 479) == text_tall);

    // The graphics worker submits these packets. Pause text, chrome and the
    // flipped edges are outside the HUD marker. The shifted +0x1C packet,
    // the flag-clear rectangle and the divider must reach RT64 unchanged.
    std::vector<uint32_t> chunk;
    auto push = [&](Texrect t) {
        chunk.insert(chunk.end(), {t.w0, t.w1, t.w2, t.w3});
    };
    push(text_tall);
    push(digit_y);
    push(chrome_tall);
    push(text_shifted);
    push(text_native);
    push(divider);
    chunk.insert(chunk.end(), {0xE7000000u, 0u});
    push(flip_tall);
    const std::vector<uint32_t> original = chunk;
    Submission out;
    out.memory = reinterpret_cast<const uint8_t*>(chunk.data());
    RdpTask task;
    bool hud_active = false;
    walk_rdp(reinterpret_cast<const uint8_t*>(chunk.data()), 0,
             uint32_t(chunk.size() * 4), 240, 480, hud_active, task, out);
    assert(chunk == original);
    assert(out.copies.size() == 4);
    assert(out.copies[0] == std::vector<uint32_t>({text_native.w0, text_native.w1, text_native.w2, text_native.w3}));
    assert(out.copies[1] == std::vector<uint32_t>({digit_native.w0, digit_native.w1, digit_native.w2, digit_native.w3}));
    assert(out.copies[2] == std::vector<uint32_t>({chrome_native.w0, chrome_native.w1, chrome_native.w2, chrome_native.w3}));
    assert(out.copies[3] == std::vector<uint32_t>({flip_native.w0, flip_native.w1, flip_native.w2, flip_native.w3}));
    assert(out.guest_spans.size() == 1);
    const std::vector<uint32_t> unchanged(original.begin() + 12, original.end() - 4);
    assert(out.guest_spans[0] == unchanged);
    assert(out.aligns.empty());
    assert(out.fills.empty());
    assert(!task.hold);

    // The coefficient arrives in the next BOSS chunk. The first word is held,
    // then one corrected rectangle is submitted. A trailing sync stays guest.
    {
        alignas(8) uint32_t first[2] = {text_tall.w0, text_tall.w1};
        alignas(8) uint32_t second[4] = {text_tall.w2, text_tall.w3, 0xE7000000u, 0u};
        Submission split;
        RdpTask split_task;
        bool split_hud = false;
        split.memory = reinterpret_cast<const uint8_t*>(first);
        walk_rdp(reinterpret_cast<const uint8_t*>(first), 0, 8, 240, 480, split_hud, split_task, split);
        split.memory = reinterpret_cast<const uint8_t*>(second);
        assert(split.copies.empty());
        assert(split.guest_spans.empty());
        assert(split_task.hold);
        assert(split_task.hold_w0 == text_tall.w0 && split_task.hold_w1 == text_tall.w1);
        walk_rdp(reinterpret_cast<const uint8_t*>(second), 0, 16, 240, 480, split_hud, split_task, split);
        assert(!split_task.hold);
        assert(split.copies.size() == 1);
        assert(split.copies[0] == std::vector<uint32_t>({text_native.w0, text_native.w1, text_native.w2, text_native.w3}));
        assert(split.guest_spans.size() == 1);
        assert(split.guest_spans[0] == std::vector<uint32_t>({0xE7000000u, 0u}));
    }
    // A task that ends on the held word gives RT64 the original 8 bytes.
    {
        alignas(8) uint32_t first[2] = {text_tall.w0, text_tall.w1};
        Submission tail;
        RdpTask tail_task;
        bool tail_hud = false;
        walk_rdp(reinterpret_cast<const uint8_t*>(first), 0, 8, 240, 480, tail_hud, tail_task, tail);
        release_held_texrect(tail_task, tail);
        assert(!tail_task.hold);
        assert(tail.copies.empty());
        assert(tail.held_words == std::vector<uint32_t>({text_tall.w0, text_tall.w1}));
    }
    // Menu edge-fill brackets keep the original art rectangle. The closing
    // marker (or a switch to the ticker scroll) stops filling later sprites.
    for (const uint32_t payload : {edge_fill, menu_bars, menu_ticker_base}) {
        std::vector<uint32_t> menu;
        menu.insert(menu.end(), {marker, payload});
        menu.insert(menu.end(), {text_tall.w0, text_tall.w1, text_tall.w2, text_tall.w3});
        menu.insert(menu.end(), {marker, payload == menu_ticker_base ? menu_right : end_marker});
        menu.insert(menu.end(), {text_tall.w0, text_tall.w1, text_tall.w2, text_tall.w3});
        Submission fills;
        fills.memory = reinterpret_cast<const uint8_t*>(menu.data());
        RdpTask fill_task;
        bool fill_hud = true;
        fills.hud = &fill_hud;
        walk_rdp(reinterpret_cast<const uint8_t*>(menu.data()), 0,
                 uint32_t(menu.size() * 4), 240, 480, fill_hud, fill_task, fills);
        assert(!fill_hud);
        assert(fill_task.fill_edges == FillEdges::none);
        assert(fills.copies.size() == 1);
        assert(fills.guest_spans.size() == 1);
        assert(fills.guest_spans[0] == std::vector<uint32_t>({
            text_tall.w0, text_tall.w1, text_tall.w2, text_tall.w3}));
        assert(fills.fills.size() == 1);
        assert(fills.fills[0] == std::vector<uint32_t>({
            text_tall.w0, text_tall.w1, text_tall.w2, text_tall.w3}));
        assert(fills.fill_edges[0] == menu_fill_edges(payload));
    }
    // A 240-line picture does not rewrite the doubled packet.
    {
        alignas(8) uint32_t words[4] = {text_tall.w0, text_tall.w1, text_tall.w2, text_tall.w3};
        Submission flat;
        flat.memory = reinterpret_cast<const uint8_t*>(words);
        RdpTask flat_task;
        bool flat_hud = false;
        walk_rdp(reinterpret_cast<const uint8_t*>(words), 0, 16, 240, 240, flat_hud, flat_task, flat);
        assert(flat.copies.empty());
        assert(flat.guest_spans.size() == 1);
        assert(flat.guest_spans[0] == std::vector<uint32_t>({words[0], words[1], words[2], words[3]}));
    }
    // Inside the HUD bracket the original X is what alignment sees.
    {
        alignas(8) uint32_t words[8] = {
            digit_y.w0, digit_y.w1, digit_y.w2, digit_y.w3,
            text_shifted.w0, text_shifted.w1, text_shifted.w2, text_shifted.w3};
        Submission hud;
        hud.memory = reinterpret_cast<const uint8_t*>(words);
        RdpTask hud_task;
        bool inside = true;
        walk_rdp(reinterpret_cast<const uint8_t*>(words), 0, 32, 240, 480, inside, hud_task, hud);
        assert(hud.aligns.size() == 2);
        assert(hud.aligns[0] == std::vector<uint32_t>({digit_y.w0, digit_y.w1}));
        assert(hud.aligns[1] == std::vector<uint32_t>({text_shifted.w0, text_shifted.w1}));
        assert(hud.copies.size() == 1);
        assert(hud.copies[0][0] == digit_native.w0 && hud.copies[0][1] == digit_native.w1);
        assert(hud.guest_spans.size() == 1);
        assert(hud.guest_spans[0] == std::vector<uint32_t>({
            text_shifted.w0, text_shifted.w1, text_shifted.w2, text_shifted.w3}));
    }
}
