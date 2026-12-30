#include "game_inflate.h"

extern "C" {
void zlib_huft_build(uint8_t*, recomp_context*); // lengths, count, simple values, base, extra, table*, bits*, stream: huft_build
void zlib_inflate_trees_free(uint8_t*, recomp_context*); // table, stream: inflate_trees_free
}

// zlib's inftrees.c: turns code lengths into the tables that inflate_codes
// looks codes up in. A table has 1 << bits entries, indexed by the next input
// bits; longer codes lead to further tables. All tables of a code are linked
// so that they can be freed: a table's memory is one extra entry, whose second
// word is the link, and then the entries.
namespace {
using namespace wdc::inflate;

constexpr uint32_t longest_code = 15, most_codes = 288;
constexpr uint32_t end_code = 256; // the literal/length code that ends a block

constexpr gpr cplens = address(0x80092530), cplext = address(0x800925AC); // u32[31] copy lengths of codes 257.., extra bits
constexpr gpr cpdist = address(0x80092628), cpdext = address(0x800926A0); // u32[30] copy distances, extra bits

constexpr gpr oversubscribed_bits = address(0x8009D100);     // "oversubscribed dynamic bit lengths tree"
constexpr gpr incomplete_bits = address(0x8009D128);         // "incomplete dynamic bit lengths tree"
constexpr gpr oversubscribed_literals = address(0x8009D14C); // "oversubscribed literal/length tree"
constexpr gpr incomplete_literals = address(0x8009D170);     // "incomplete literal/length tree"
constexpr gpr oversubscribed_distances = address(0x8009D190); // zlib 1.0.4 says "literal/length" here too
constexpr gpr incomplete_distances = address(0x8009D1B4);

// The tables for blocks with fixed codes are built once, in memory of their own.
constexpr gpr fixed_built = address(0x80092718); // s32
constexpr gpr fixed_mem = address(0x800C81E0);   // inflate_huft[530], handed out from its end
constexpr int FIXEDH = 530;
constexpr gpr fixed_bl = address(0x800C9270), fixed_bd = address(0x800C9274);
constexpr gpr fixed_tl = address(0x800C9278), fixed_td = address(0x800C927C);
constexpr int32_t falloc = int32_t(0x8003EF9C);

// Index bits for a table of codes of `length` bits and more, `count` of which
// have exactly that length: at least `least`, and as many as it takes to hold
// all codes that share the prefix, but not more than `most`.
uint32_t table_bits(const uint32_t* codes_of_length, uint32_t length, uint32_t least, uint32_t most, uint32_t count) {
    uint32_t bits = least, open = 1u << least;
    if (open <= count || bits >= most) return bits;
    open -= count;
    while (++bits < most) {
        open <<= 1;
        const uint32_t codes = codes_of_length[++length];
        if (open <= codes) break;
        open -= codes;
    }
    return bits;
}

// Codes are packed from their first bit on, so a reversed counter counts them.
uint32_t next_code(uint32_t code, uint32_t length) {
    uint32_t bit = 1u << (length - 1);
    for (; code & bit; bit >>= 1) code ^= bit;
    return code ^ bit;
}
}

// zlib_huft_build(lengths, count, simple values, base values, extra bits, table*,
// bits*, stream): huft_build. lengths: u32 code length per value, 0 for unused
// ones. Values below `simple values` are literals or, from 256 on, the end of
// block; the others index the two arrays. *bits: wanted index bits, corrected on
// return. Z_BUF_ERROR: an incomplete code, whose tables were built all the same;
// a code with nothing longer than 1 bit passes. zlib 1.0.4 bounds the values
// taken for such a code by `count`, so it can read past those it has written.
extern "C" void zlib_huft_build(uint8_t* rdram, recomp_context* ctx) {
    const gpr lengths = ctx->r4, base_values = ctx->r7;
    const uint32_t n = ctx->r5, simple = ctx->r6;
    const gpr extra_bits = MEM_W(0x10, ctx->r29), z = MEM_W(0x1C, ctx->r29), bits = MEM_W(0x18, ctx->r29);
    gpr table = MEM_W(0x14, ctx->r29); // where the next table's address goes
    wdc_require_guest_index(int64_t(n) - 1, most_codes);
    wdc_require_guest_range(lengths, n * 4, 4);
    wdc_require_guest_range(table, 4, 4);
    wdc_require_guest_range(bits, 4, 4);
    const Frame frame(rdram, ctx, 0x5E0);
    const gpr values = frame.local(0xB4); // u32[288], in order of their codes
    const gpr entry = frame.local(0x570); // the entry being stored; its padding is whatever the stack held

    uint32_t count[longest_code + 1] = {}; // codes of each length
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t length = MEM_W(i * 4, lengths);
        wdc_require_guest_index(length, longest_code + 1);
        ++count[length];
    }
    if (count[0] == n) {
        MEM_W(0, table) = 0;
        MEM_W(0, bits) = 0;
        ctx->r2 = Z_OK;
        return;
    }
    uint32_t shortest = 1, longest = longest_code;
    while (count[shortest] == 0) ++shortest;
    while (count[longest] == 0) --longest;
    uint32_t l = MEM_W(0, bits); // index bits of a full table
    if (l < shortest) l = shortest;
    if (l > longest) l = longest;
    MEM_W(0, bits) = l;

    int32_t unused = 1 << shortest; // codes of the longest length that no value has
    for (uint32_t length = shortest; ; ++length) {
        unused -= int32_t(count[length]);
        if (unused < 0) {
            ctx->r2 = Z_DATA_ERROR;
            return;
        }
        if (length == longest) break;
        unused *= 2;
    }
    count[longest] += unused;

    uint32_t offset[longest_code + 1] = {};
    for (uint32_t length = 2; length <= longest; ++length) offset[length] = offset[length - 1] + count[length - 1];
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t length = MEM_W(i * 4, lengths);
        if (length != 0) MEM_W(offset[length]++ * 4, values) = i;
    }

    uint32_t value = 0;                  // next of `values`
    uint32_t code = 0;                   // the current code, first bit lowest
    uint32_t prefix[longest_code + 1] = {}; // the code each open table begins with
    gpr tables[longest_code] = {};       // the open tables, one per level
    int level = -1;
    int before = -int(l);                // code bits resolved before the current table
    uint32_t entries = 0;                // of the current table
    for (int length = shortest; length <= int(longest); ++length) {
        for (uint32_t left = count[length]; left != 0; --left) {
            while (length > before + int(l)) {
                ++level;
                before += l;
                const uint32_t remaining = longest - before;
                const uint32_t index_bits = table_bits(count, length, length - before, remaining > l ? l : remaining, left);
                entries = 1u << index_bits;
                const gpr memory = zalloc(rdram, frame, z, entries + 1, huft::bytes);
                if (memory == 0) {
                    if (level != 0) frame.call(zlib_inflate_trees_free, tables[0], z);
                    ctx->r2 = Z_MEM_ERROR;
                    return;
                }
                const gpr first = ADD32(memory, huft::bytes);
                MEM_W(0, table) = first;
                table = ADD32(memory, huft::next);
                MEM_W(0, table) = 0;
                tables[level] = first;
                if (level != 0) { // link it into the table above
                    prefix[level] = code;
                    MEM_B(huft::bits, entry) = l;
                    MEM_B(huft::exop, entry) = index_bits;
                    MEM_W(huft::next, entry) = first;
                    const uint32_t index = code >> (before - l);
                    wdc::guest::copy_words(rdram, ADD32(tables[level - 1], index * huft::bytes), entry, huft::bytes);
                }
            }

            const uint32_t own_bits = length - before;
            MEM_B(huft::bits, entry) = own_bits;
            if (value >= n) {
                MEM_B(huft::exop, entry) = 0x80 | huft::invalid;
            } else {
                const uint32_t v = MEM_W(value++ * 4, values);
                if (v < simple) {
                    MEM_B(huft::exop, entry) = v < end_code ? 0 : huft::end_of_block | huft::invalid;
                    MEM_W(huft::base, entry) = v;
                } else {
                    const uint32_t place = (v - simple) * 4;
                    MEM_B(huft::exop, entry) = MEM_W(0, ADD32(extra_bits, place)) + huft::length_or_distance + huft::invalid;
                    MEM_W(huft::base, entry) = MEM_W(0, ADD32(base_values, place));
                }
            }
            for (uint32_t i = code >> before; i < entries; i += 1u << own_bits)
                wdc::guest::copy_words(rdram, ADD32(tables[level], i * huft::bytes), entry, huft::bytes);

            code = next_code(code, length);
            while ((code & ((1u << before) - 1)) != prefix[level]) {
                --level;
                before -= l;
            }
        }
    }
    ctx->r2 = unused != 0 && longest != 1 ? Z_BUF_ERROR : Z_OK;
}

// zlib_inflate_trees_bits(lengths, bits*, table*, stream): inflate_trees_bits, for the 19
// codes that a dynamic block's code lengths are sent in.
extern "C" void zlib_inflate_trees_bits(uint8_t* rdram, recomp_context* ctx) {
    const gpr lengths = ctx->r4, bits = ctx->r5, table = ctx->r6, z = ctx->r7;
    constexpr int codes = 19;
    const Frame frame(rdram, ctx, 0x28);
    int32_t status = frame.call(zlib_huft_build, lengths, codes, codes, 0, 0, table, bits, z);
    if (status == Z_DATA_ERROR) {
        MEM_W(stream::msg, z) = int32_t(oversubscribed_bits);
    } else if (status == Z_BUF_ERROR) {
        frame.call(zlib_inflate_trees_free, MEM_W(0, table), z);
        MEM_W(stream::msg, z) = int32_t(incomplete_bits);
        status = Z_DATA_ERROR;
    }
    ctx->r2 = status;
}

// zlib_inflate_trees_dynamic(literal codes, distance codes, lengths, bl*, bd*, tl*, td*, stream):
// inflate_trees_dynamic. lengths: those of the literal/length code, then those of
// the distance code. Leaves no table behind when it fails.
extern "C" void zlib_inflate_trees_dynamic(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t literals = ctx->r4, distances = ctx->r5;
    const gpr lengths = ctx->r6, bl = ctx->r7;
    const gpr bd = MEM_W(0x10, ctx->r29), tl = MEM_W(0x14, ctx->r29), td = MEM_W(0x18, ctx->r29), z = MEM_W(0x1C, ctx->r29);
    const Frame frame(rdram, ctx, 0x38);
    const auto explain = [&](int32_t status, gpr table, gpr oversubscribed, gpr incomplete) {
        if (status == Z_DATA_ERROR) MEM_W(stream::msg, z) = oversubscribed;
        if (status != Z_BUF_ERROR) return status;
        frame.call(zlib_inflate_trees_free, MEM_W(0, table), z);
        MEM_W(stream::msg, z) = incomplete;
        return int32_t(Z_DATA_ERROR);
    };
    int32_t status = frame.call(zlib_huft_build, lengths, literals, end_code + 1, cplens, cplext, tl, bl, z);
    if (status != Z_OK) {
        ctx->r2 = explain(status, tl, oversubscribed_literals, incomplete_literals);
        return;
    }
    status = frame.call(zlib_huft_build, ADD32(lengths, literals * 4), distances, 0, cpdist, cpdext, td, bd, z);
    if (status != Z_OK) {
        status = explain(status, td, oversubscribed_distances, incomplete_distances);
        frame.call(zlib_inflate_trees_free, MEM_W(0, tl), z);
    }
    ctx->r2 = status;
}

// zlib_inflate_trees_fixed_alloc(s32* entries left, items, size): falloc, the allocator behind the
// fixed tables. `size` is ignored: it is always an entry's.
extern "C" void zlib_inflate_trees_fixed_alloc(uint8_t* rdram, recomp_context* ctx) {
    const gpr entries_left = ctx->r4;
    const uint32_t left = uint32_t(MEM_W(0, entries_left)) - uint32_t(ctx->r5);
    MEM_W(0, entries_left) = left;
    ctx->r2 = ADD32(fixed_mem, left * huft::bytes);
}

// zlib_inflate_trees_fixed(bl*, bd*, tl*, td*): inflate_trees_fixed, the index bits and tables of
// the two fixed codes. Builds them on the first call.
extern "C" void zlib_inflate_trees_fixed(uint8_t* rdram, recomp_context* ctx) {
    const gpr bl = ctx->r4, bd = ctx->r5, tl = ctx->r6, td = ctx->r7;
    const Frame frame(rdram, ctx, 0x4F0);
    if (MEM_W(0, fixed_built) == 0) {
        const gpr entries_left = frame.local(0x30), z = frame.local(0x34), lengths = frame.local(0x6C);
        MEM_W(0, entries_left) = FIXEDH;
        MEM_W(stream::zalloc, z) = falloc;
        MEM_W(stream::zfree, z) = 0;
        MEM_W(stream::opaque, z) = entries_left;

        constexpr int distances = 30;
        const auto length_of = [](uint32_t code) { return code < 144 ? 8 : code < 256 ? 9 : code < 280 ? 7 : 8; };
        for (uint32_t code = 0; code < most_codes; ++code) MEM_W(code * 4, lengths) = length_of(code);
        MEM_W(0, fixed_bl) = 7;
        frame.call(zlib_huft_build, lengths, most_codes, end_code + 1, cplens, cplext, fixed_tl, fixed_bl, z);
        for (int code = 0; code < distances; ++code) MEM_W(code * 4, lengths) = 5;
        MEM_W(0, fixed_bd) = 5;
        frame.call(zlib_huft_build, lengths, distances, 0, cpdist, cpdext, fixed_td, fixed_bd, z);
        MEM_W(0, fixed_built) = 1;
    }
    MEM_W(0, bl) = MEM_W(0, fixed_bl);
    MEM_W(0, bd) = MEM_W(0, fixed_bd);
    MEM_W(0, tl) = MEM_W(0, fixed_tl);
    MEM_W(0, td) = MEM_W(0, fixed_td);
}

// zlib_inflate_trees_free(table or 0, stream): inflate_trees_free, frees all tables of a code,
// the last one built first. Always Z_OK.
extern "C" void zlib_inflate_trees_free(uint8_t* rdram, recomp_context* ctx) {
    const gpr z = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    constexpr int link = huft::next - huft::bytes;
    gpr last = 0;
    for (gpr table = ctx->r4; table != 0; ) { // turns the links around
        const gpr following = MEM_W(link, table);
        MEM_W(link, table) = last;
        last = table;
        table = following;
    }
    while (last != 0) {
        const gpr previous = MEM_W(link, last);
        zfree(rdram, frame, z, ADD32(last, -huft::bytes));
        last = previous;
    }
    ctx->r2 = Z_OK;
}
