#include "game_inflate.h"

extern "C" {
void zlib_inflate_blocks_reset(uint8_t*, recomp_context*); // blocks, stream, s32* old check: inflate_blocks_reset
void zlib_inflate_blocks_new(uint8_t*, recomp_context*); // stream, check function, window bytes: inflate_blocks_new
void zlib_inflate_blocks(uint8_t*, recomp_context*); // blocks, stream, status: inflate_blocks
void zlib_inflate_blocks_free(uint8_t*, recomp_context*); // blocks, stream, s32* old check: inflate_blocks_free
void zlib_inflate_blocks_set_dictionary(uint8_t*, recomp_context*); // blocks, dictionary, bytes: inflate_set_dictionary
void zlib_inflate_reset(uint8_t*, recomp_context*); // stream: inflateReset
void zlib_inflate_end(uint8_t*, recomp_context*); // stream: inflateEnd
void zlib_inflate_init2(uint8_t*, recomp_context*); // stream, window bits, version, stream bytes: inflateInit2_
void osViBlack_recomp(uint8_t*, recomp_context*); // black
}

// zlib's inflate.c: the stream header, the check value behind the data and the
// calls a user makes. zlib_uncompress decompresses the game's files with it. The
// game passes no Adler-32 function, so `was` still holds the method byte (0x78)
// when CHECK1 compares it with the file's Adler-32. A file's data therefore
// ends in Z_DATA_ERROR after all of it has come out; zlib_uncompress ignores that.
namespace {
using namespace wdc::inflate;

namespace state { // internal_state, 0x18 bytes
constexpr int mode = 0x0;
constexpr int method = 0x4, was = 0x4, marker = 0x4, need = 0x8; // a union by mode
constexpr int nowrap = 0xC, wbits = 0x10, blocks = 0x14;
constexpr int bytes = 0x18;
}
enum Mode : uint32_t { METHOD, FLAG, DICT4, DICT3, DICT2, DICT1, DICT0, BLOCKS, CHECK4, CHECK3, CHECK2, CHECK1, DONE, BAD };

constexpr int Z_DEFLATED = 8, PRESET_DICT = 0x20;
constexpr int least_window_bits = 8, most_window_bits = 15;

constexpr gpr zlib_version = address(0x8009D050);                // "1.0.4"
constexpr gpr unknown_method = address(0x8009D058);              // "unknown compression method"
constexpr gpr invalid_window = address(0x8009D074);              // "invalid window size"
constexpr gpr incorrect_header = address(0x8009D088);            // "incorrect header check"
constexpr gpr need_dictionary = address(0x8009D0A0);             // "need dictionary"
constexpr gpr incorrect_data = address(0x8009D0B0);              // "incorrect data check"

// zlib's default allocator, the game's own: it takes memory from one block and
// frees nothing (zlib_take_memory, zlib_free_memory_empty).
constexpr int32_t zcalloc = int32_t(0x80040540), zcfree = int32_t(0x800405A4);
constexpr gpr pool = address(0x800C81D8);          // {next free byte, end}, handed to zcalloc as `opaque`
constexpr gpr offered_memory = address(0x800C81D0); // {start, end}; start 0 when nobody offers any
constexpr gpr black_frames = address(0x8007D770);  // s32, frames the screen stays black

gpr state_of(uint8_t* rdram, gpr z) { return MEM_W(stream::state, z); }

uint32_t next_byte(uint8_t* rdram, gpr z) {
    MEM_W(stream::avail_in, z) = MEM_W(stream::avail_in, z) - 1;
    MEM_W(stream::total_in, z) = MEM_W(stream::total_in, z) + 1;
    const gpr from = MEM_W(stream::next_in, z);
    MEM_W(stream::next_in, z) = from + 1;
    return MEM_BU(0, from);
}

// `marker` counts the bytes of a sync pattern seen; 5 bars inflateSync.
void fail(uint8_t* rdram, gpr z, int marker, gpr message = 0) {
    MEM_W(state::mode, state_of(rdram, z)) = BAD;
    if (message) MEM_W(stream::msg, z) = message;
    MEM_W(state::marker, state_of(rdram, z)) = marker;
}

// METHOD and FLAG, the two bytes of the stream header.
void read_method(uint8_t* rdram, gpr z) {
    const gpr inner = state_of(rdram, z);
    const uint32_t method = next_byte(rdram, z);
    MEM_W(state::method, inner) = method;
    if ((method & 0xF) != Z_DEFLATED) return fail(rdram, z, 5, unknown_method);
    if ((method >> 4) + 8 > uint32_t(MEM_W(state::wbits, inner))) return fail(rdram, z, 5, invalid_window);
    MEM_W(state::mode, inner) = FLAG;
}
void read_flag(uint8_t* rdram, gpr z) {
    const gpr inner = state_of(rdram, z);
    const uint32_t flag = next_byte(rdram, z);
    if (((uint32_t(MEM_W(state::method, inner)) << 8) + flag) % 31) return fail(rdram, z, 5, incorrect_header);
    MEM_W(state::mode, inner) = flag & PRESET_DICT ? DICT4 : BLOCKS;
}

// DICT4 to DICT1 and CHECK4 to CHECK1: one byte of a big-endian word per mode.
void read_need(uint8_t* rdram, gpr z, uint32_t mode, uint32_t first) {
    const gpr inner = state_of(rdram, z);
    const uint32_t byte = next_byte(rdram, z) << (24 - 8 * (mode - first));
    MEM_W(state::need, inner) = mode == first ? byte : MEM_W(state::need, inner) + byte;
    MEM_W(state::mode, inner) = mode + 1;
}
}

// zlib_inflate_reset(stream): inflateReset, ready for a new stream in the same memory.
extern "C" void zlib_inflate_reset(uint8_t* rdram, recomp_context* ctx) {
    const gpr z = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (z == 0 || state_of(rdram, z) == 0) {
        ctx->r2 = Z_STREAM_ERROR;
        return;
    }
    wdc_require_guest_range(z, stream::bytes, 4);
    const gpr inner = state_of(rdram, z);
    MEM_W(stream::total_out, z) = 0;
    MEM_W(stream::total_in, z) = 0;
    MEM_W(stream::msg, z) = 0;
    MEM_W(state::mode, inner) = MEM_W(state::nowrap, inner) ? BLOCKS : METHOD;
    frame.call(zlib_inflate_blocks_reset, MEM_W(state::blocks, state_of(rdram, z)), z, frame.local(0x1C));
    ctx->r2 = Z_OK;
}

// zlib_inflate_end(stream): inflateEnd, frees what inflateInit took.
extern "C" void zlib_inflate_end(uint8_t* rdram, recomp_context* ctx) {
    const gpr z = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    if (z == 0 || state_of(rdram, z) == 0 || MEM_W(stream::zfree, z) == 0) {
        ctx->r2 = Z_STREAM_ERROR;
        return;
    }
    wdc_require_guest_range(z, stream::bytes, 4);
    const gpr decoder = MEM_W(state::blocks, state_of(rdram, z));
    if (decoder != 0) frame.call(zlib_inflate_blocks_free, decoder, z, frame.local(0x24));
    zfree(rdram, frame, z, state_of(rdram, z));
    MEM_W(stream::state, z) = 0;
    ctx->r2 = Z_OK;
}

// zlib_inflate_init2(stream, window bits, version, stream bytes): inflateInit2_.
// Negative window bits mean a stream without header and check value. When the
// stream has no allocator, memory comes from the block a caller offered; without
// one the ROM blanks the screen for two frames and reuses the last block.
extern "C" void zlib_inflate_init2(uint8_t* rdram, recomp_context* ctx) {
    const gpr z = ctx->r4, version = ctx->r6;
    int32_t bits = ctx->r5;
    const int32_t stream_bytes = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    if (version == 0 || MEM_BU(0, version) != MEM_BU(0, zlib_version) || stream_bytes != stream::bytes) {
        ctx->r2 = Z_VERSION_ERROR;
        return;
    }
    if (z == 0) {
        ctx->r2 = Z_STREAM_ERROR;
        return;
    }
    wdc_require_guest_range(z, stream::bytes, 4);
    MEM_W(stream::msg, z) = 0;
    if (MEM_W(stream::zalloc, z) == 0) {
        if (MEM_W(0, offered_memory) != 0) {
            MEM_W(0, pool) = MEM_W(0, offered_memory);
            MEM_W(4, pool) = MEM_W(4, offered_memory);
        } else {
            frame.call(osViBlack_recomp, 1);
            MEM_W(0, black_frames) = 2;
        }
        MEM_W(stream::opaque, z) = int32_t(pool);
        MEM_W(stream::zalloc, z) = zcalloc;
    }
    if (MEM_W(stream::zfree, z) == 0) MEM_W(stream::zfree, z) = zcfree;

    MEM_W(stream::state, z) = zalloc(rdram, frame, z, 1, state::bytes);
    if (state_of(rdram, z) == 0) {
        ctx->r2 = Z_MEM_ERROR;
        return;
    }
    const auto abandon = [&](Status status) {
        frame.call(zlib_inflate_end, z);
        ctx->r2 = status;
    };
    MEM_W(state::blocks, state_of(rdram, z)) = 0;
    MEM_W(state::nowrap, state_of(rdram, z)) = bits < 0;
    if (bits < 0) bits = int32_t(0u - uint32_t(bits));
    if (bits < least_window_bits || bits > most_window_bits) return abandon(Z_STREAM_ERROR);
    MEM_W(state::wbits, state_of(rdram, z)) = bits;
    const gpr decoder = frame.call(zlib_inflate_blocks_new, z, 0, 1 << bits);
    MEM_W(state::blocks, state_of(rdram, z)) = decoder;
    if (decoder == 0) return abandon(Z_MEM_ERROR);
    frame.call(zlib_inflate_reset, z);
    ctx->r2 = Z_OK;
}

// zlib_inflate_init(stream, version, stream bytes): inflateInit_, with a 32 KiB window.
extern "C" void zlib_inflate_init(uint8_t* rdram, recomp_context* ctx) {
    const gpr z = ctx->r4, version = ctx->r5, stream_bytes = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(zlib_inflate_init2, z, most_window_bits, version, stream_bytes);
}

// zlib_inflate(stream, flush): inflate, decompresses until input or output
// runs out or the stream ends. `flush` only has to be 0 or more.
extern "C" void zlib_inflate(uint8_t* rdram, recomp_context* ctx) {
    const gpr z = ctx->r4;
    const int32_t flush = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    if (z == 0 || state_of(rdram, z) == 0 || MEM_W(stream::next_in, z) == 0 || flush < 0) {
        ctx->r2 = Z_STREAM_ERROR;
        return;
    }
    wdc_require_guest_range(z, stream::bytes, 4);
    int32_t r = Z_BUF_ERROR;
    while (true) {
        const gpr inner = state_of(rdram, z);
        const uint32_t mode = MEM_W(state::mode, inner);
        const bool reads_byte = mode < DICT0 || (mode >= CHECK4 && mode <= CHECK1);
        if (reads_byte) {
            if (MEM_W(stream::avail_in, z) == 0) {
                ctx->r2 = r;
                return;
            }
            r = Z_OK;
        }
        switch (mode) {
        case METHOD: read_method(rdram, z); break;
        case FLAG: read_flag(rdram, z); break;
        case DICT4: case DICT3: case DICT2: read_need(rdram, z, mode, DICT4); break;
        case DICT1:
            read_need(rdram, z, mode, DICT4);
            MEM_W(stream::adler, z) = MEM_W(state::need, inner);
            ctx->r2 = Z_NEED_DICT;
            return;
        case DICT0:
            fail(rdram, z, 0, need_dictionary);
            ctx->r2 = Z_STREAM_ERROR;
            return;
        case BLOCKS: {
            r = frame.call(zlib_inflate_blocks, MEM_W(state::blocks, inner), z, r);
            if (r == Z_DATA_ERROR) {
                fail(rdram, z, 0);
                break;
            }
            if (r != Z_STREAM_END) {
                ctx->r2 = r;
                return;
            }
            r = Z_OK;
            const gpr current = state_of(rdram, z);
            frame.call(zlib_inflate_blocks_reset, MEM_W(state::blocks, current), z, ADD32(current, state::was));
            const gpr finished = state_of(rdram, z);
            MEM_W(state::mode, finished) = MEM_W(state::nowrap, finished) ? DONE : CHECK4;
            break;
        }
        case CHECK4: case CHECK3: case CHECK2: read_need(rdram, z, mode, CHECK4); break;
        case CHECK1:
            read_need(rdram, z, mode, CHECK4);
            if (MEM_W(state::need, inner) != MEM_W(state::was, inner)) fail(rdram, z, 5, incorrect_data);
            break;
        case DONE: ctx->r2 = Z_STREAM_END; return;
        case BAD: ctx->r2 = Z_DATA_ERROR; return;
        default: ctx->r2 = Z_STREAM_ERROR; return;
        }
    }
}

// zlib_inflate_set_dictionary(stream, dictionary, bytes): inflateSetDictionary after
// Z_NEED_DICT; only the last window's worth of the dictionary counts. Unlike
// zlib's it does not check the dictionary's Adler-32. Uncalled.
extern "C" void zlib_inflate_set_dictionary(uint8_t* rdram, recomp_context* ctx) {
    const gpr z = ctx->r4;
    uint32_t dictionary = ctx->r5, length = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    if (z == 0 || state_of(rdram, z) == 0 || uint32_t(MEM_W(state::mode, state_of(rdram, z))) != DICT0) {
        ctx->r2 = Z_STREAM_ERROR;
        return;
    }
    wdc_require_guest_range(z, stream::bytes, 4);
    const gpr inner = state_of(rdram, z);
    MEM_W(stream::adler, z) = 1;
    const uint32_t window = 1u << (MEM_W(state::wbits, inner) & 31);
    if (length >= window) {
        dictionary += length - (window - 1);
        length = window - 1;
    }
    frame.call(zlib_inflate_blocks_set_dictionary, MEM_W(state::blocks, inner), dictionary, length);
    MEM_W(state::mode, state_of(rdram, z)) = BLOCKS;
    ctx->r2 = Z_OK;
}

// zlib_inflate_sync(stream): inflateSync, skips input to the next 00 00 FF FF, an
// empty stored block, and goes on decompressing there. Uncalled.
extern "C" void zlib_inflate_sync(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t pattern_bytes = 4;
    const gpr z = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    if (z == 0 || state_of(rdram, z) == 0) {
        ctx->r2 = Z_STREAM_ERROR;
        return;
    }
    wdc_require_guest_range(z, stream::bytes, 4);
    if (uint32_t(MEM_W(state::mode, state_of(rdram, z))) != BAD) fail(rdram, z, 0);
    uint32_t n = MEM_W(stream::avail_in, z);
    if (n == 0) {
        ctx->r2 = Z_BUF_ERROR;
        return;
    }
    const gpr inner = state_of(rdram, z), start = MEM_W(stream::next_in, z);
    gpr p = start;
    uint32_t found = MEM_W(state::marker, inner);
    for (; n != 0 && found < pattern_bytes; --n, p = ADD32(p, 1)) {
        const uint32_t byte = MEM_BU(0, p);
        if (byte == (found < 2 ? 0u : 0xFFu)) ++found;
        else found = byte ? 0 : pattern_bytes - found;
    }
    MEM_W(stream::total_in, z) = MEM_W(stream::total_in, z) + uint32_t(p - start);
    MEM_W(stream::next_in, z) = p;
    MEM_W(stream::avail_in, z) = n;
    MEM_W(state::marker, inner) = found;
    if (found != pattern_bytes) {
        ctx->r2 = Z_DATA_ERROR;
        return;
    }
    const int32_t total_in = MEM_W(stream::total_in, z), total_out = MEM_W(stream::total_out, z);
    frame.call(zlib_inflate_reset, z);
    MEM_W(stream::total_in, z) = total_in;
    MEM_W(stream::total_out, z) = total_out;
    MEM_W(state::mode, state_of(rdram, z)) = BLOCKS;
    ctx->r2 = Z_OK;
}
