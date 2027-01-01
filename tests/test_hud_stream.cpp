#undef NDEBUG
#include "game_hud.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <vector>

struct Submission {
    std::vector<std::vector<uint32_t>> guest_spans;
    std::vector<std::vector<uint32_t>> aligns;
    std::vector<std::vector<uint32_t>> fills, scissors;
    std::vector<wdc::hud::FillEdges> fill_edges;
    const uint8_t* memory = nullptr;
    bool* hud = nullptr;
    void guest(uint32_t begin, uint32_t end) {
        std::vector<uint32_t> words((end - begin) / 4);
        std::memcpy(words.data(), memory + begin, end - begin);
        guest_spans.push_back(words);
    }
    void align(uint32_t w0, uint32_t w1) { aligns.push_back({w0, w1}); }
    void scissor(uint32_t w0, uint32_t w1) { scissors.push_back({w0, w1}); }
    void marker(uint32_t) { if (hud) *hud = false; }
    void fill(uint32_t w0, uint32_t w1, uint32_t c0, uint32_t c1, wdc::hud::FillEdges edges) {
        fills.push_back({w0, w1, c0, c1});
        fill_edges.push_back(edges);
    }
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

    // Words are RDP texrects after the BOSS E4/E1/F1 rewrite: a countdown digit
    // and a pause text whose rows the ROM doubled for H-RES. The worker hands RT64
    // every rectangle as the game drew it; the drawers own H-RES layout.
    using Words = std::vector<uint32_t>;
    const Words digit{0xE4300228u, 0x00200198u, 0x02E0014Fu, 0x0200FF00u};
    const Words text{0xE4244168u, 0x00198118u, 0x00000760u, 0x02000100u};
    const Words sync{0xE7000000u, 0u};
    const auto join = [](std::initializer_list<Words> parts) {
        Words all;
        for (const Words& part : parts) all.insert(all.end(), part.begin(), part.end());
        return all;
    };
    // Sends `chunks` as one task, each at its own address, as BOSS does.
    const auto walk = [](const std::vector<Words>& chunks, bool& bracket, RdpTask& task) {
        Submission out;
        out.hud = &bracket;
        for (const Words& chunk : chunks) {
            alignas(8) uint32_t memory[64];
            assert(chunk.size() <= std::size(memory));
            std::memcpy(memory, chunk.data(), chunk.size() * 4);
            out.memory = reinterpret_cast<const uint8_t*>(memory);
            walk_rdp(out.memory, 0, uint32_t(chunk.size() * 4), bracket, task, out);
        }
        return out;
    };
    const auto head = [](const Words& rect) { return Words(rect.begin(), rect.begin() + 2); };
    const auto tail = [](const Words& rect) { return Words(rect.begin() + 2, rect.end()); };

    // Outside a bracket a chunk passes as one unchanged span.
    {
        RdpTask task;
        bool bracket = false;
        const Words chunk = join({text, digit, sync});
        const Submission out = walk({chunk}, bracket, task);
        assert(out.guest_spans == std::vector<Words>{chunk});
        assert(out.aligns.empty() && out.fills.empty());
    }
    // Inside one, each rectangle is aligned by its own edges just before it is
    // sent. One that is split over two chunks is aligned once.
    {
        RdpTask task;
        bool bracket = true;
        const Submission out = walk({join({digit, head(text)}), join({tail(text), sync})}, bracket, task);
        assert(out.aligns == (std::vector<Words>{head(digit), head(text)}));
        assert(out.guest_spans == (std::vector<Words>{digit, head(text), join({tail(text), sync})}));
        assert(task.stream.remaining == 0);
    }
    // A clip inside one is seen after it was sent, before what it clips.
    for (const bool open : {true, false}) {
        RdpTask task;
        bool bracket = open;
        const Words clip{0xED000000u, 0x005003C0u};
        const Submission out = walk({join({digit, clip, text})}, bracket, task);
        assert(out.scissors == (open ? std::vector<Words>{clip} : std::vector<Words>{}));
        assert(out.guest_spans == (open ? std::vector<Words>{join({digit, clip}), text} : std::vector<Words>{join({digit, clip, text})}));
    }
    // A view's edges and where its contents are pinned.
    for (const Side side : {Side::automatic, Side::left, Side::right, Side::view_center}) {
        const auto view = read_view_marker(view_marker(160, 320, side));
        assert(view.left == 160 && view.right == 320 && view.side == side);
        assert(menu_fill_edges(view_marker(160, 320, side)) == FillEdges::none && view_marker(4095, 4096, side) < menu_right);
    }
    // Menu edge fills follow the art they extend, also when that is split. The
    // closing marker, or a switch to the ticker scroll, stops filling.
    for (const uint32_t payload : {edge_fill, menu_bars, menu_ticker_base}) {
        const Words open{marker, payload}, close{marker, payload == menu_ticker_base ? menu_right : end_marker};
        for (const bool split : {false, true}) {
            RdpTask task;
            bool bracket = true;
            const std::vector<Words> chunks = split
                ? std::vector<Words>{join({open, head(text)}), join({tail(text), close, text})}
                : std::vector<Words>{join({open, text, close, text})};
            const Submission out = walk(chunks, bracket, task);
            assert(!bracket);
            assert(task.fill_edges == FillEdges::none && !task.fill_pending);
            assert(out.fills == std::vector<Words>{text});
            assert(out.fill_edges == std::vector<FillEdges>{menu_fill_edges(payload)});
            assert(out.guest_spans == (split ? std::vector<Words>{head(text), tail(text), text}
                                            : std::vector<Words>{text, text}));
        }
    }
}
