#include "game_inflate.h"

#include <chrono>
#include <thread>

extern "C" {
void cache_claim_lines(uint8_t*, recomp_context*); // address, bytes: claims cache lines that are about to be overwritten
void zlib_inflate_fast(uint8_t*, recomp_context*); // bl, bd, tl, td, blocks, stream: inflate_fast
}

// zlib's infcodes.c and inffast.c: decode a block's literals and matches into
// the output window with the tables of game_inflate_trees.cpp.
namespace {
using namespace wdc::inflate;

namespace codes { // inflate_codes_state; offsets 8 and C are a union by mode
constexpr int mode = 0x0, len = 0x4, tree = 0x8, need = 0xC, lit = 0x8, get = 0x8, dist = 0xC;
constexpr int lbits = 0x10, dbits = 0x11, ltree = 0x14, dtree = 0x18; // u8 index bits of the tables
constexpr int bytes = 0x1C;
}
enum Mode : uint32_t {
    START,   // a new code: inflate_fast when there is room, else step by step
    LEN,     // looks a literal/length code up
    LENEXT,  // extra bits of a match's length
    DIST,    // looks a distance code up
    DISTEXT, // extra bits of the distance
    COPY,    // copies the match
    LIT,     // writes a literal
    WASH,    // end of block: writes the window out
    END,
    BADCODE
};

constexpr gpr invalid_literal = address(0x8009D1E0);  // "invalid literal/length code"
constexpr gpr invalid_distance = address(0x8009D1FC); // "invalid distance code"
constexpr gpr fast_invalid_distance = address(0x8009D240), fast_invalid_literal = address(0x8009D258); // the same texts

constexpr uint32_t longest_match = 258, fast_input = 10; // what one round of inflate_fast can take
constexpr int cache_bytes = 0x100;

gpr entry_at(gpr table, uint32_t index) { return ADD32(table, index * huft::bytes); }

// One call of inflate_codes. A step returns false once it has set the function's result.
class Decoder {
public:
    Decoder(uint8_t* memory, recomp_context* ctx, const Frame& call_frame, gpr s_, gpr z_, gpr c_, int32_t status)
        : rdram(memory), frame(call_frame), s(s_), z(z_), c(c_), in(memory, ctx, call_frame, s_, z_, status) {}

    bool step() {
        switch (uint32_t(MEM_W(codes::mode, c))) {
        case START: return start();
        case LEN: return look_up_length();
        case LENEXT:
            if (!add_extra_bits(codes::len)) return false;
            MEM_W(codes::need, c) = MEM_BU(codes::dbits, c);
            MEM_W(codes::tree, c) = MEM_W(codes::dtree, c);
            set_mode(DIST);
            return true;
        case DIST: return look_up_distance();
        case DISTEXT:
            if (!add_extra_bits(codes::dist)) return false;
            set_mode(COPY);
            return true;
        case COPY: return copy_match();
        case LIT:
            if (!in.need_output()) return false;
            in.put(MEM_W(codes::lit, c));
            set_mode(START);
            return true;
        case WASH:
            in.flush();
            if (!in.window_empty()) return in.leave(in.r);
            set_mode(END);
            return true;
        case END: return in.leave(Z_STREAM_END);
        case BADCODE: return in.leave(Z_DATA_ERROR);
        default: return in.leave(Z_STREAM_ERROR);
        }
    }

private:
    void set_mode(Mode mode) { MEM_W(codes::mode, c) = mode; }

    bool start() {
        if (in.m >= longest_match && in.n >= fast_input) {
            in.update();
            in.r = frame.call(zlib_inflate_fast, MEM_BU(codes::lbits, c), MEM_BU(codes::dbits, c),
                MEM_W(codes::ltree, c), MEM_W(codes::dtree, c), s, z);
            in.load();
            if (in.r != Z_OK) {
                set_mode(in.r == Z_STREAM_END ? WASH : BADCODE);
                return true;
            }
        }
        MEM_W(codes::need, c) = MEM_BU(codes::lbits, c);
        MEM_W(codes::tree, c) = MEM_W(codes::ltree, c);
        set_mode(LEN);
        return true;
    }

    // The table entry of the next input bits, which it takes; 0 without input.
    gpr look_up() {
        const uint32_t need = MEM_W(codes::need, c);
        if (!in.need_bits(need)) return 0;
        const gpr entry = entry_at(MEM_W(codes::tree, c), in.low_bits(need));
        in.drop(MEM_BU(huft::bits, entry));
        return entry;
    }
    void follow(gpr entry, uint32_t exop) {
        MEM_W(codes::need, c) = exop;
        MEM_W(codes::tree, c) = MEM_W(huft::next, entry);
    }
    bool look_up_length() {
        const gpr entry = look_up();
        if (entry == 0) return false;
        const uint32_t exop = MEM_BU(huft::exop, entry);
        if (exop == 0) {
            MEM_W(codes::lit, c) = MEM_W(huft::base, entry);
            set_mode(LIT);
        } else if (exop & huft::length_or_distance) {
            MEM_W(codes::get, c) = exop & huft::extra_bits;
            MEM_W(codes::len, c) = MEM_W(huft::base, entry);
            set_mode(LENEXT);
        } else if (!(exop & huft::invalid)) {
            follow(entry, exop);
        } else if (exop & huft::end_of_block) {
            set_mode(WASH);
        } else {
            set_mode(BADCODE);
            return in.leave_bad(invalid_literal);
        }
        return true;
    }
    bool look_up_distance() {
        const gpr entry = look_up();
        if (entry == 0) return false;
        const uint32_t exop = MEM_BU(huft::exop, entry);
        if (exop & huft::length_or_distance) {
            MEM_W(codes::get, c) = exop & huft::extra_bits;
            MEM_W(codes::dist, c) = MEM_W(huft::base, entry);
            set_mode(DISTEXT);
        } else if (!(exop & huft::invalid)) {
            follow(entry, exop);
        } else {
            set_mode(BADCODE);
            return in.leave_bad(invalid_distance);
        }
        return true;
    }
    bool add_extra_bits(int field) {
        const uint32_t count = MEM_W(codes::get, c);
        if (!in.need_bits(count)) return false;
        MEM_W(field, c) = MEM_W(field, c) + in.low_bits(count);
        in.drop(count);
        return true;
    }

    bool copy_match() {
        const uint32_t window = MEM_W(blocks::window, s), distance = MEM_W(codes::dist, c);
        uint32_t from = in.q - distance;
        if (in.q - window < distance) from = MEM_W(blocks::end, s) - (distance - (in.q - window));
        while (MEM_W(codes::len, c) != 0) {
            if (!in.need_output()) return false;
            in.put(MEM_BU(0, address(from)));
            if (++from == uint32_t(MEM_W(blocks::end, s))) from = MEM_W(blocks::window, s);
            MEM_W(codes::len, c) = MEM_W(codes::len, c) - 1;
        }
        set_mode(START);
        return true;
    }

    uint8_t* rdram;
    const Frame& frame;
    const gpr s, z, c;
    Cursor in;
};

// inflate_fast's match copy. The caller has made sure that it fits before the
// window's end; its source may still wrap around. Bytes go one by one, since a
// match may overlap itself.
void copy_match_fast(uint8_t* rdram, gpr s, Cursor& in, uint32_t length, uint32_t distance) {
    const uint32_t window = MEM_W(blocks::window, s);
    uint32_t from = in.q - distance;
    const uint32_t behind_start = in.q - window < distance ? distance - (in.q - window) : 0;
    if (behind_start != 0) from = MEM_W(blocks::end, s) - behind_start;
    for (uint32_t copied = 0; copied != length; ++copied) {
        if (behind_start != 0 && copied == behind_start) from = window;
        in.put(MEM_BU(0, address(from++)));
    }
}
}

// zlib_inflate_codes_new(bl, bd, tl, td, stream): inflate_codes_new, a decoder for the tables and
// their index bits, 0 without memory.
extern "C" void zlib_inflate_codes_new(uint8_t* rdram, recomp_context* ctx) {
    const gpr bl = ctx->r4, bd = ctx->r5, tl = ctx->r6, td = ctx->r7, z = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    const gpr c = zalloc(rdram, frame, z, 1, codes::bytes);
    if (c != 0) {
        wdc_require_guest_range(c, codes::bytes, 4);
        MEM_W(codes::mode, c) = START;
        MEM_B(codes::lbits, c) = bl;
        MEM_B(codes::dbits, c) = bd;
        MEM_W(codes::ltree, c) = tl;
        MEM_W(codes::dtree, c) = td;
    }
    ctx->r2 = c;
}

// zlib_inflate_codes(blocks, stream, status): inflate_codes, decodes until input or output
// runs out or the block ends (Z_STREAM_END).
extern "C" void zlib_inflate_codes(uint8_t* rdram, recomp_context* ctx) {
    const gpr s = ctx->r4, z = ctx->r5;
    wdc_require_guest_range(s, blocks::bytes, 4);
    wdc_require_guest_range(z, stream::bytes, 4);
    const gpr c = MEM_W(blocks::codes, s);
    wdc_require_guest_range(c, codes::bytes, 4);
    const Frame frame(rdram, ctx, 0x48);
    Decoder decoder(rdram, ctx, frame, s, z, c, ctx->r6);
    while (decoder.step()) {}
}

// zlib_inflate_codes_free(codes, stream): inflate_codes_free.
extern "C" void zlib_inflate_codes_free(uint8_t* rdram, recomp_context* ctx) {
    const gpr c = ctx->r4, z = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    zfree(rdram, frame, z, c);
}

// zlib_inflate_fast(bl, bd, tl, td, blocks, stream): inflate_fast, decodes while 258 bytes of
// window and 10 bytes of input are certain, so it checks neither in between. The
// game added two things to zlib's: it claims the cache lines of the first 256
// bytes it writes, and it hangs on purpose when a distance entry links to 0x10001
// (its cause is unknown). The function ends at 800401A8.
extern "C" void zlib_inflate_fast(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t bl = ctx->r4, bd = ctx->r5;
    const gpr tl = ctx->r6, td = ctx->r7;
    const gpr s = MEM_W(0x10, ctx->r29), z = MEM_W(0x14, ctx->r29);
    constexpr uint32_t trapped_link = 0x10001;
    constexpr uint32_t length_bits = 20, distance_bits = 15; // a code and its extra bits; a code alone
    wdc_require_guest_range(s, blocks::bytes, 4);
    wdc_require_guest_range(z, stream::bytes, 4);
    const Frame frame(rdram, ctx, 0x80);
    Cursor in(rdram, ctx, frame, s, z, Z_OK);
    frame.call(cache_claim_lines, (in.q + 0xF) & ~0xFu, cache_bytes);

    const auto grab = [&](uint32_t count) { while (in.k < count) in.take_byte(); };
    const auto finish = [&](int32_t status) { // UNGRAB: whole bytes go back to the input
        const uint32_t whole = in.k >> 3;
        in.n += whole;
        in.p -= whole;
        in.k &= 7;
        in.update();
        ctx->r2 = status;
    };
    const auto fail = [&](gpr message) {
        MEM_W(stream::msg, z) = message;
        finish(Z_DATA_ERROR);
    };
    const auto is_link = [](uint32_t exop) { return !(exop & (huft::length_or_distance | huft::invalid)); };

    do {
        grab(length_bits);
        gpr entry = entry_at(tl, in.low_bits(bl));
        uint32_t exop = MEM_BU(huft::exop, entry);
        while (exop != 0 && is_link(exop)) {
            in.drop(MEM_BU(huft::bits, entry));
            entry = entry_at(MEM_W(huft::next, entry), in.low_bits(exop));
            exop = MEM_BU(huft::exop, entry);
        }
        in.drop(MEM_BU(huft::bits, entry));
        if (exop == 0) {
            in.put(MEM_W(huft::base, entry));
            continue;
        }
        if (!(exop & huft::length_or_distance)) return exop & huft::end_of_block ? finish(Z_STREAM_END) : fail(fast_invalid_literal);
        const uint32_t length = MEM_W(huft::base, entry) + in.low_bits(exop & huft::extra_bits);
        in.drop(exop & huft::extra_bits);

        grab(distance_bits);
        entry = entry_at(td, in.low_bits(bd));
        exop = MEM_BU(huft::exop, entry);
        while (is_link(exop)) {
            in.drop(MEM_BU(huft::bits, entry));
            const uint32_t link = MEM_W(huft::next, entry);
            while (link == trapped_link) std::this_thread::sleep_for(std::chrono::seconds(1));
            entry = entry_at(address(link), in.low_bits(exop));
            exop = MEM_BU(huft::exop, entry);
        }
        in.drop(MEM_BU(huft::bits, entry));
        if (!(exop & huft::length_or_distance)) return fail(fast_invalid_distance);
        const uint32_t extra = exop & huft::extra_bits;
        grab(extra);
        const uint32_t distance = MEM_W(huft::base, entry) + in.low_bits(extra);
        in.drop(extra);
        copy_match_fast(rdram, s, in, length, distance);
    } while (in.m >= longest_match && in.n >= fast_input);
    finish(Z_OK);
}
