#include "game_inflate.h"

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // to, from, bytes: copy
void fault_note_failed_check(uint8_t*, recomp_context*); // text: keeps it for a crash report
void zlib_inflate_end(uint8_t*, recomp_context*); // stream: inflateEnd
void zlib_inflate_init(uint8_t*, recomp_context*); // stream, version, stream bytes: inflateInit_
void zlib_inflate(uint8_t*, recomp_context*); // stream, flush: inflate
}

// The rest of the game's zlib 1.0.4: infutil.c's inflate_flush, the allocator
// that src/game_inflate.cpp installs, and uncompr.c's uncompress, through which
// cartridge_unpack_file unpacks every compressed file, 0x3E80 bytes at a time. Each runs
// on its caller's guest thread.
namespace {
using namespace wdc::inflate;

constexpr gpr zlib_version = address(0x8009D340);  // "1.0.4"
constexpr gpr out_of_memory = address(0x8009D310); // "Insufficient memory for zcalloc\n"
constexpr int Z_FINISH = 4;

// zcalloc's pool, `opaque` to zlib: u32 next free byte, u32 end.
constexpr int pool_next = 0x0, pool_end = 0x4;
}

// zlib_inflate_flush(blocks, stream, status): inflate_flush. Copies as much of
// the window to the output as is finished and fits, in one or two pieces, and
// returns the status: Z_BUF_ERROR turns into Z_OK if anything was copied.
extern "C" void zlib_inflate_flush(uint8_t* rdram, recomp_context* ctx) {
    const gpr s = ctx->r4, z = ctx->r5;
    int32_t r = ctx->r6;
    wdc_require_guest_range(s, blocks::bytes, 4);
    wdc_require_guest_range(z, stream::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    gpr out = MEM_W(stream::next_out, z);
    // Copies the window from `from` up to `until`; returns where it stopped.
    const auto copy = [&](uint32_t from, uint32_t until) {
        const uint32_t space = MEM_W(stream::avail_out, z);
        uint32_t n = until - from;
        if (n > space) n = space;
        if (n != 0 && r == Z_BUF_ERROR) r = Z_OK;
        MEM_W(stream::avail_out, z) = space - n;
        MEM_W(stream::total_out, z) = MEM_W(stream::total_out, z) + n;
        if (const gpr checkfn = MEM_W(blocks::checkfn, s); checkfn != 0) {
            const int32_t check = frame.call(LOOKUP_FUNC(checkfn), MEM_W(blocks::check, s), from, n, s);
            MEM_W(blocks::check, s) = check;
            MEM_W(stream::adler, z) = check;
        }
        frame.call(memory_copy, out, from, n);
        out = ADD32(out, n);
        return from + n;
    };
    const uint32_t read = MEM_W(blocks::read, s), write = MEM_W(blocks::write, s);
    uint32_t stopped = copy(read, read <= write ? write : uint32_t(MEM_W(blocks::end, s)));
    if (stopped == uint32_t(MEM_W(blocks::end, s))) {
        const uint32_t window = MEM_W(blocks::window, s);
        if (MEM_W(blocks::write, s) == MEM_W(blocks::end, s)) MEM_W(blocks::write, s) = window;
        stopped = copy(window, MEM_W(blocks::write, s));
    }
    MEM_W(stream::next_out, z) = out;
    MEM_W(blocks::read, s) = stopped;
    ctx->r2 = r;
}

// zlib_take_memory(pool, items, size): zcalloc. Hands out the pool's memory in
// order and stops the game when it is used up. The result is aligned to 8 bytes,
// but the padding that took is not counted: pools start aligned.
extern "C" void zlib_take_memory(uint8_t* rdram, recomp_context* ctx) {
    const gpr pool = ctx->r4;
    wdc_require_guest_range(pool, 8, 4);
    const Frame frame(rdram, ctx, 0x20);
    const uint32_t at = MEM_W(pool_next, pool);
    const uint32_t after = at + ((uint32_t(ctx->r6) * uint32_t(ctx->r5) + 7) & ~7u);
    const bool overflows = uint32_t(MEM_W(pool_end, pool)) < after;
    MEM_W(pool_next, pool) = after;
    if (overflows) frame.call(fault_note_failed_check, out_of_memory);
    ctx->r2 = address((at + 7) & ~7u);
}

// zlib_free_memory_empty(pool, pointer): zcfree. Nothing to do: the pool goes as a whole.
extern "C" void zlib_free_memory_empty(uint8_t*, recomp_context*) {
}

// zlib_uncompress(out, s32* bytes, packed, packed bytes): uncompress. `bytes`
// is the room in `out` and becomes the size written. Returns a zlib status;
// cartridge_unpack_file ignores it.
extern "C" void zlib_uncompress(uint8_t* rdram, recomp_context* ctx) {
    const gpr size = ctx->r5;
    wdc_require_guest_range(size, 4, 4);
    const Frame frame(rdram, ctx, 0x58);
    const gpr z = frame.local(0x20);
    MEM_W(stream::next_in, z) = ctx->r6;
    MEM_W(stream::avail_in, z) = ctx->r7;
    MEM_W(stream::next_out, z) = ctx->r4;
    MEM_W(stream::avail_out, z) = MEM_W(0, size);
    MEM_W(stream::zalloc, z) = 0; // the default allocator
    MEM_W(stream::zfree, z) = 0;
    if (const int32_t status = frame.call(zlib_inflate_init, z, zlib_version, stream::bytes); status != Z_OK) {
        ctx->r2 = status;
        return;
    }
    const int32_t status = frame.call(zlib_inflate, z, Z_FINISH);
    if (status != Z_STREAM_END) {
        frame.call(zlib_inflate_end, z);
        ctx->r2 = status;
        return;
    }
    MEM_W(0, size) = MEM_W(stream::total_out, z);
    frame.call(zlib_inflate_end, z);
}
