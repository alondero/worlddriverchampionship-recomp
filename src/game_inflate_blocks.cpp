#include "game_inflate.h"

#include <algorithm>

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copies forwards
void zlib_inflate_blocks_reset(uint8_t*, recomp_context*); // blocks, stream, s32* old check: inflate_blocks_reset
void zlib_inflate_trees_bits(uint8_t*, recomp_context*); // lengths, s32* bits, table*, stream: inflate_trees_bits
void zlib_inflate_trees_dynamic(uint8_t*, recomp_context*); // literals, distances, lengths, bl*, bd*, tl*, td*, stream: inflate_trees_dynamic
void zlib_inflate_trees_fixed(uint8_t*, recomp_context*); // bl*, bd*, tl*, td*: inflate_trees_fixed
void zlib_inflate_trees_free(uint8_t*, recomp_context*); // table, stream: inflate_trees_free
void zlib_inflate_codes_new(uint8_t*, recomp_context*); // bl, bd, tl, td, stream: inflate_codes_new, 0 without memory
void zlib_inflate_codes(uint8_t*, recomp_context*); // blocks, stream, status: inflate_codes
void zlib_inflate_codes_free(uint8_t*, recomp_context*); // codes, stream: inflate_codes_free
}

// zlib's infblock.c: takes a deflate stream apart into its blocks and reads
// their headers and code lengths; inflate_codes decodes the data itself.
namespace {
using namespace wdc::inflate;

enum Mode : uint32_t {
    TYPE,   // 3 bits: last block or not, and the block's type
    LENS,   // a stored block's length and its complement
    STORED, // copies a stored block
    TABLE,  // a dynamic block's code counts
    BTREE,  // the 3-bit lengths of the bit length code
    DTREE,  // the lengths of the two codes, packed with that code
    CODES,  // decodes the data
    DRY,    // writes out what is left in the window
    DONE,
    BAD
};

constexpr gpr invalid_block = address(0x8009CFB0);      // "invalid block type"
constexpr gpr invalid_lengths = address(0x8009CFC4);    // "invalid stored block lengths"
constexpr gpr too_many_symbols = address(0x8009CFE4);   // "too many length or distance symbols"
constexpr gpr invalid_repeat = address(0x8009D008);     // "invalid bit length repeat"

constexpr gpr border = address(0x800924B0); // u32[19], the order in which bit length code lengths are sent
constexpr uint32_t bit_length_codes = 19;
constexpr uint32_t repeat_previous = 16, repeat_zero_long = 18; // 17 repeats 0 a few times

// `table` packs a dynamic block's counts: 5 bits literal/length codes - 257,
// 5 bits distance codes - 1, 4 bits bit length codes - 4.
constexpr uint32_t literal_codes(uint32_t table) { return 257 + (table & 0x1F); }
constexpr uint32_t distance_codes(uint32_t table) { return 1 + (table >> 5 & 0x1F); }

// One call of inflate_blocks. A step handles one mode and returns false once it
// has set the function's result.
class Decoder {
public:
    Decoder(uint8_t* memory, recomp_context* ctx, const Frame& call_frame, gpr s_, gpr z_, int32_t status)
        : rdram(memory), frame(call_frame), s(s_), z(z_), in(memory, ctx, call_frame, s_, z_, status) {}

    bool step() {
        switch (uint32_t(MEM_W(blocks::mode, s))) {
        case TYPE: return read_type();
        case LENS: return read_stored_length();
        case STORED: return copy_stored();
        case TABLE: return read_counts();
        case BTREE: return read_bit_length_code();
        case DTREE: return read_lengths();
        case CODES: return decode();
        case DRY: return drain();
        case DONE: return in.leave(Z_STREAM_END);
        case BAD: return in.leave(Z_DATA_ERROR);
        default: return in.leave(Z_STREAM_ERROR);
        }
    }

private:
    void set_mode(Mode mode) { MEM_W(blocks::mode, s) = mode; }
    Mode after_block() const { return MEM_W(blocks::last, s) ? DRY : TYPE; }
    uint32_t field(int offset) const { return MEM_W(offset, s); }
    gpr length_entry(uint32_t index) const { return address(field(blocks::blens) + index * 4); }

    bool read_type() {
        if (!in.need_bits(3)) return false;
        const uint32_t header = in.b & 7;
        MEM_W(blocks::last, s) = header & 1;
        if (header >> 1 == 1 && !use_fixed_codes()) return in.leave(Z_MEM_ERROR);
        in.drop(3);
        switch (header >> 1) {
        case 0: // stored, from the next byte on
            in.drop(in.k & 7);
            set_mode(LENS);
            break;
        case 1: set_mode(CODES); break;
        case 2: set_mode(TABLE); break;
        case 3:
            set_mode(BAD);
            return in.leave_bad(invalid_block);
        }
        return true;
    }
    // zlib shares the fixed tables, so tl and td stay 0: nothing to free.
    bool use_fixed_codes() {
        const gpr bl = frame.local(0x98), bd = frame.local(0x94), tl = frame.local(0x90), td = frame.local(0x8C);
        frame.call(zlib_inflate_trees_fixed, bl, bd, tl, td);
        const gpr codes = frame.call(zlib_inflate_codes_new, MEM_W(0, bl), MEM_W(0, bd), MEM_W(0, tl), MEM_W(0, td), z);
        MEM_W(blocks::codes, s) = codes;
        if (codes == 0) return false;
        MEM_W(blocks::tl, s) = 0;
        MEM_W(blocks::td, s) = 0;
        return true;
    }

    bool read_stored_length() {
        if (!in.need_bits(32)) return false;
        const uint32_t length = in.b & 0xFFFF;
        if (length != (~in.b >> 16)) {
            set_mode(BAD);
            return in.leave_bad(invalid_lengths);
        }
        MEM_W(blocks::left, s) = length;
        in.b = in.k = 0;
        set_mode(length ? STORED : after_block());
        return true;
    }

    bool copy_stored() {
        if (in.n == 0) return in.leave(in.r);
        if (!in.need_output()) return false;
        const uint32_t count = std::min({field(blocks::left), in.n, in.m});
        frame.call(memory_copy, in.q, in.p, count);
        in.p += count;
        in.n -= count;
        in.q += count;
        in.m -= count;
        MEM_W(blocks::left, s) = field(blocks::left) - count;
        if (field(blocks::left) == 0) set_mode(after_block());
        return true;
    }

    bool read_counts() {
        if (!in.need_bits(14)) return false;
        const uint32_t counts = in.b & 0x3FFF;
        MEM_W(blocks::table, s) = counts;
        if (literal_codes(counts) > 286 || distance_codes(counts) > 30) {
            set_mode(BAD);
            return in.leave_bad(too_many_symbols);
        }
        const uint32_t lengths = std::max(literal_codes(counts) + distance_codes(counts), bit_length_codes);
        MEM_W(blocks::blens, s) = zalloc(rdram, frame, z, lengths, 4);
        if (field(blocks::blens) == 0) return in.leave(Z_MEM_ERROR);
        in.drop(14);
        MEM_W(blocks::index, s) = 0;
        set_mode(BTREE);
        return true;
    }

    bool read_bit_length_code() {
        const auto store_next = [&](uint32_t length) {
            const uint32_t index = field(blocks::index);
            MEM_W(0, length_entry(MEM_W(0, address(uint32_t(border) + index * 4)))) = length;
            MEM_W(blocks::index, s) = index + 1;
        };
        while (field(blocks::index) < 4 + (field(blocks::table) >> 10)) {
            if (!in.need_bits(3)) return false;
            store_next(in.b & 7);
            in.drop(3);
        }
        while (field(blocks::index) < bit_length_codes) store_next(0);
        MEM_W(blocks::bb, s) = 7;
        const int32_t status = frame.call(zlib_inflate_trees_bits, field(blocks::blens), ADD32(s, blocks::bb), ADD32(s, blocks::tb), z);
        if (status != Z_OK) return refuse_lengths(status);
        MEM_W(blocks::index, s) = 0;
        set_mode(DTREE);
        return true;
    }
    bool refuse_lengths(int32_t status) { // zlib 1.0.4 leaves blens allocated here
        if (status == Z_DATA_ERROR) set_mode(BAD);
        return in.leave(status);
    }

    bool read_lengths() {
        while (true) {
            const uint32_t counts = field(blocks::table), index = field(blocks::index);
            const uint32_t total = literal_codes(counts) + distance_codes(counts);
            if (index >= total) break;
            const uint32_t bits = field(blocks::bb);
            if (!in.need_bits(bits)) return false;
            const gpr entry = address(field(blocks::tb) + in.low_bits(bits) * huft::bytes);
            const uint32_t used = MEM_BU(huft::bits, entry), symbol = MEM_W(huft::base, entry);
            if (symbol < repeat_previous) {
                in.drop(used);
                MEM_W(0, length_entry(index)) = symbol;
                MEM_W(blocks::index, s) = index + 1;
                continue;
            }
            const uint32_t extra = symbol == repeat_zero_long ? 7 : symbol - 14;
            if (!in.need_bits(used + extra)) return false;
            in.drop(used);
            const uint32_t repeats = (symbol == repeat_zero_long ? 11 : 3) + in.low_bits(extra);
            in.drop(extra);
            if (index + repeats > total || (symbol == repeat_previous && index == 0)) {
                set_mode(BAD);
                return in.leave_bad(invalid_repeat);
            }
            const int32_t length = symbol == repeat_previous ? MEM_W(0, length_entry(index - 1)) : 0;
            for (uint32_t i = 0; i < repeats; ++i) MEM_W(0, length_entry(index + i)) = length;
            MEM_W(blocks::index, s) = index + repeats;
        }
        return build_codes();
    }
    bool build_codes() {
        const gpr bl = frame.local(0x78), bd = frame.local(0x74), tl = frame.local(0x70), td = frame.local(0x6C);
        frame.call(zlib_inflate_trees_free, field(blocks::tb), z);
        MEM_W(blocks::tb, s) = 0;
        MEM_W(0, bl) = 9; // table index bits to aim for
        MEM_W(0, bd) = 6;
        const uint32_t counts = field(blocks::table);
        const int32_t status = frame.call(zlib_inflate_trees_dynamic, literal_codes(counts), distance_codes(counts),
            field(blocks::blens), bl, bd, tl, td, z);
        if (status != Z_OK) return refuse_lengths(status);
        const gpr codes = frame.call(zlib_inflate_codes_new, MEM_W(0, bl), MEM_W(0, bd), MEM_W(0, tl), MEM_W(0, td), z);
        if (codes == 0) {
            frame.call(zlib_inflate_trees_free, MEM_W(0, td), z);
            frame.call(zlib_inflate_trees_free, MEM_W(0, tl), z);
            return in.leave(Z_MEM_ERROR);
        }
        zfree(rdram, frame, z, field(blocks::blens));
        MEM_W(blocks::codes, s) = codes;
        MEM_W(blocks::tl, s) = MEM_W(0, tl);
        MEM_W(blocks::td, s) = MEM_W(0, td);
        set_mode(CODES);
        return true;
    }

    bool decode() {
        in.update();
        const int32_t status = frame.call(zlib_inflate_codes, s, z, in.r);
        if (status != Z_STREAM_END) return in.leave_written(status);
        in.r = Z_OK;
        frame.call(zlib_inflate_codes_free, field(blocks::codes), z);
        frame.call(zlib_inflate_trees_free, field(blocks::td), z);
        frame.call(zlib_inflate_trees_free, field(blocks::tl), z);
        in.load();
        if (after_block() == DRY && in.k > 7) { // gives an unused whole byte back
            in.k -= 8;
            ++in.n;
            --in.p;
        }
        set_mode(after_block());
        return true;
    }

    bool drain() {
        in.flush();
        if (!in.window_empty()) return in.leave(in.r);
        set_mode(DONE);
        return true;
    }

    uint8_t* rdram;
    const Frame& frame;
    const gpr s, z;
    Cursor in;
};
}

// zlib_inflate_blocks_reset(blocks, stream, u32* old check): inflate_blocks_reset. Frees
// what the current block holds and empties the window.
extern "C" void zlib_inflate_blocks_reset(uint8_t* rdram, recomp_context* ctx) {
    const gpr s = ctx->r4, z = ctx->r5, old_check = ctx->r6;
    wdc_require_guest_range(s, blocks::bytes, 4);
    wdc_require_guest_range(z, stream::bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(blocks::checkfn, s) != 0) MEM_W(0, old_check) = MEM_W(blocks::check, s);
    const uint32_t mode = MEM_W(blocks::mode, s);
    if (mode == BTREE || mode == DTREE) zfree(rdram, frame, z, MEM_W(blocks::blens, s));
    if (uint32_t(MEM_W(blocks::mode, s)) == CODES) {
        frame.call(zlib_inflate_codes_free, MEM_W(blocks::codes, s), z);
        frame.call(zlib_inflate_trees_free, MEM_W(blocks::td, s), z);
        frame.call(zlib_inflate_trees_free, MEM_W(blocks::tl, s), z);
    }
    const gpr window = MEM_W(blocks::window, s), check = MEM_W(blocks::checkfn, s);
    MEM_W(blocks::mode, s) = TYPE;
    MEM_W(blocks::bitk, s) = 0;
    MEM_W(blocks::bitb, s) = 0;
    MEM_W(blocks::read, s) = window;
    MEM_W(blocks::write, s) = window;
    if (check != 0) {
        const gpr first = frame.call(LOOKUP_FUNC(check), 0, 0, 0);
        MEM_W(blocks::check, s) = first;
        MEM_W(stream::adler, z) = first;
    }
}

// zlib_inflate_blocks_new(stream, check function or 0, window bytes): inflate_blocks_new,
// 0 without memory.
extern "C" void zlib_inflate_blocks_new(uint8_t* rdram, recomp_context* ctx) {
    const gpr z = ctx->r4, checkfn = ctx->r5, window_bytes = ctx->r6;
    wdc_require_guest_range(z, stream::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const gpr s = zalloc(rdram, frame, z, 1, blocks::bytes);
    if (s == 0) {
        ctx->r2 = 0;
        return;
    }
    wdc_require_guest_range(s, blocks::bytes, 4);
    const gpr window = zalloc(rdram, frame, z, 1, window_bytes);
    MEM_W(blocks::window, s) = window;
    if (window == 0) {
        zfree(rdram, frame, z, s);
        ctx->r2 = 0;
        return;
    }
    MEM_W(blocks::end, s) = ADD32(window, window_bytes);
    MEM_W(blocks::mode, s) = TYPE;
    MEM_W(blocks::checkfn, s) = checkfn;
    frame.call(zlib_inflate_blocks_reset, s, z, ADD32(s, blocks::check));
    ctx->r2 = s;
}

// zlib_inflate_blocks(blocks, stream, status): inflate_blocks, decompresses until
// input or output runs out or the last block ends. `status` is returned when
// nothing could be done. The game's largest function: zlib's macros in full.
extern "C" void zlib_inflate_blocks(uint8_t* rdram, recomp_context* ctx) {
    const gpr s = ctx->r4, z = ctx->r5;
    wdc_require_guest_range(s, blocks::bytes, 4);
    wdc_require_guest_range(z, stream::bytes, 4);
    const Frame frame(rdram, ctx, 0xB8);
    Decoder decoder(rdram, ctx, frame, s, z, ctx->r6);
    while (decoder.step()) {}
}

// zlib_inflate_blocks_free(blocks, stream, u32* old check): inflate_blocks_free. Always Z_OK.
extern "C" void zlib_inflate_blocks_free(uint8_t* rdram, recomp_context* ctx) {
    const gpr s = ctx->r4, z = ctx->r5, old_check = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(zlib_inflate_blocks_reset, s, z, old_check);
    zfree(rdram, frame, z, MEM_W(blocks::window, s));
    zfree(rdram, frame, z, s);
    ctx->r2 = Z_OK;
}

// zlib_inflate_blocks_set_dictionary(blocks, dictionary, bytes): inflate_set_dictionary, puts text
// into the empty window that the first matches may refer to.
extern "C" void zlib_inflate_blocks_set_dictionary(uint8_t* rdram, recomp_context* ctx) {
    const gpr s = ctx->r4, dictionary = ctx->r5, bytes = ctx->r6;
    wdc_require_guest_range(s, blocks::bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(memory_copy, MEM_W(blocks::window, s), dictionary, bytes);
    const gpr filled = ADD32(MEM_W(blocks::window, s), bytes);
    MEM_W(blocks::write, s) = filled;
    MEM_W(blocks::read, s) = filled;
}
