#pragma once
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_memory.h"

// The game's copy of zlib 1.0.4's inflate, spread over game_inflate*.cpp under
// zlib's own names (inflate.c, infblock.c, inftrees.c, infcodes.c, inffast.c,
// infutil.h). Structures live in guest memory; the offsets below are zlib's
// layout for 32-bit pointers. Everything runs on the caller's guest thread.
extern "C" {
void zlib_inflate_flush(uint8_t*, recomp_context*); // blocks, stream, status: inflate_flush, copies finished window bytes out
}

namespace wdc::inflate {
using guest::address;
using guest::Frame;

enum Status { Z_OK = 0, Z_STREAM_END = 1, Z_NEED_DICT = 2, Z_STREAM_ERROR = -2, Z_DATA_ERROR = -3,
    Z_MEM_ERROR = -4, Z_BUF_ERROR = -5, Z_VERSION_ERROR = -6 };

namespace stream { // z_stream
constexpr int next_in = 0x0, avail_in = 0x4, total_in = 0x8, next_out = 0xC, avail_out = 0x10, total_out = 0x14,
    msg = 0x18, state = 0x1C, zalloc = 0x20, zfree = 0x24, opaque = 0x28, adler = 0x30; // data_type at 0x2C and reserved at 0x34 are not used
constexpr int bytes = 0x38;
}

namespace blocks { // inflate_blocks_state; offsets 4 to 14 are a union by mode
constexpr int mode = 0x0, left = 0x4, table = 0x4, index = 0x8, blens = 0xC, bb = 0x10, tb = 0x14,
    tl = 0x4, td = 0x8, codes = 0xC, last = 0x18, bitk = 0x1C, bitb = 0x20, window = 0x24, end = 0x28,
    read = 0x2C, write = 0x30, checkfn = 0x34, check = 0x38;
constexpr int bytes = 0x3C;
}

namespace huft { // inflate_huft, a table entry; a table's link to the next one is 4 bytes before its first entry
constexpr int exop = 0x0, bits = 0x1, base = 0x4, next = 0x4; // u8, u8, u32
constexpr int bytes = 0x8;
constexpr int length_or_distance = 0x10, extra_bits = 0xF, end_of_block = 0x20, invalid = 0x40; // exop
}

namespace pool { // the default allocator's memory, `opaque` to zlib: u32 next free byte, u32 end
constexpr int next = 0x0, end = 0x4;
constexpr int bytes = 0x8;
}

inline gpr zalloc(uint8_t* rdram, const Frame& frame, gpr z, uint32_t items, uint32_t size) {
    return frame.call(LOOKUP_FUNC(MEM_W(stream::zalloc, z)), MEM_W(stream::opaque, z), items, size);
}
inline void zfree(uint8_t* rdram, const Frame& frame, gpr z, gpr pointer) {
    frame.call(LOOKUP_FUNC(MEM_W(stream::zfree, z)), MEM_W(stream::opaque, z), pointer);
}

// The locals that infutil.h's macros keep while decoding: the input position,
// the bit buffer and the position in the output window. Built from the guest
// structures (LOAD); update() writes them back.
class Cursor {
public:
    Cursor(uint8_t* memory, recomp_context* context, const Frame& call_frame, gpr s_, gpr z_, int32_t status)
        : r(status), rdram(memory), ctx(context), frame(call_frame), s(s_), z(z_) {
        load();
    }

    uint32_t p, n; // next input byte, input bytes left
    uint32_t b, k; // bit buffer, bits in it
    uint32_t q, m; // next window byte, bytes free there
    int32_t r;     // status to return when input or output runs out

    void load() {
        p = MEM_W(stream::next_in, z);
        n = MEM_W(stream::avail_in, z);
        b = MEM_W(blocks::bitb, s);
        k = MEM_W(blocks::bitk, s);
        load_window();
    }
    void update() const {
        MEM_W(blocks::bitb, s) = b;
        MEM_W(blocks::bitk, s) = k;
        MEM_W(stream::total_in, z) += p - uint32_t(MEM_W(stream::next_in, z));
        MEM_W(stream::next_in, z) = p;
        MEM_W(stream::avail_in, z) = n;
        MEM_W(blocks::write, s) = q;
    }

    // Each of these returns false once it has set the function's result.
    bool leave(int32_t status) const {
        update();
        return leave_written(status);
    }
    bool leave_written(int32_t status) const { // after update(), or when a callee has written the state
        ctx->r2 = frame.call(zlib_inflate_flush, s, z, status);
        return false;
    }
    bool leave_bad(gpr message) const {
        MEM_W(stream::msg, z) = message;
        return leave(Z_DATA_ERROR);
    }
    bool need_bits(uint32_t count) {
        while (k < count) {
            if (n == 0) return leave(r);
            r = Z_OK;
            take_byte();
        }
        return true;
    }
    bool need_output() {
        if (m == 0) wrap();
        if (m == 0) {
            flush();
            wrap();
        }
        if (m == 0) return leave(r);
        r = Z_OK;
        return true;
    }

    void flush() {
        MEM_W(blocks::write, s) = q;
        r = frame.call(zlib_inflate_flush, s, z, r);
        load_window();
    }
    bool window_empty() const { return MEM_W(blocks::read, s) == MEM_W(blocks::write, s); }

    void take_byte() {
        b |= uint32_t(AT_BU(address(p))) << (k & 31);
        ++p;
        --n;
        k += 8;
    }
    uint32_t low_bits(uint32_t count) const { return b & AT_W(address(uint32_t(globals::zlib_inflate_mask) + count * 4)); }
    void drop(uint32_t count) {
        b >>= count & 31;
        k -= count;
    }
    void put(uint8_t byte) {
        AT_B(address(q)) = byte;
        ++q;
        --m;
    }

private:
    void load_window() {
        q = MEM_W(blocks::write, s);
        measure();
    }
    void measure() {
        const uint32_t read = MEM_W(blocks::read, s);
        m = q < read ? read - q - 1 : MEM_W(blocks::end, s) - q;
    }
    void wrap() {
        if (q != uint32_t(MEM_W(blocks::end, s)) || MEM_W(blocks::read, s) == MEM_W(blocks::window, s)) return;
        q = MEM_W(blocks::window, s);
        measure();
    }

    uint8_t* rdram;
    recomp_context* ctx;
    const Frame& frame;
    const gpr s, z;
};
}
