#include "drafts.h"

extern "C" void func_8007C620(uint8_t*, recomp_context*);
extern "C" void func_8007BA60(uint8_t*, recomp_context*);
extern "C" void func_80027A3C(uint8_t*, recomp_context*);
extern "C" void func_8002932C(uint8_t*, recomp_context*);

// 64-bit compiler helpers. Operands and results are register pairs, high word
// first: a0:a1, a2:a3 and v0:v1. The symbol ranges of the divide and multiply
// also hold unreferenced siblings, which nothing in the ROM calls.
namespace {
uint64_t pair(gpr high, gpr low) { return uint64_t(uint32_t(high)) << 32 | uint32_t(low); }
void result(recomp_context* ctx, uint64_t value) {
    ctx->r2 = S32(value >> 32);
    ctx->r3 = S32(value);
}
}

// Unsigned remainder.
extern "C" void func_8007196C(uint8_t* rdram, recomp_context* ctx) {
    const uint64_t divisor = pair(ctx->r6, ctx->r7);
    if (divisor == 0) do_break(0x80071990);
    result(ctx, pair(ctx->r4, ctx->r5) % divisor);
}

// Unsigned quotient.
extern "C" void func_800719A8(uint8_t* rdram, recomp_context* ctx) {
    const uint64_t divisor = pair(ctx->r6, ctx->r7);
    if (divisor == 0) do_break(0x800719CC);
    result(ctx, pair(ctx->r4, ctx->r5) / divisor);
}

// Signed quotient.
extern "C" void func_80071A4C(uint8_t* rdram, recomp_context* ctx) {
    const int64_t dividend = pair(ctx->r4, ctx->r5), divisor = pair(ctx->r6, ctx->r7);
    if (divisor == 0) do_break(0x80071A74);
    if (divisor == -1 && dividend == INT64_MIN) do_break(0x80071A90);
    result(ctx, dividend / divisor);
}

// Product.
extern "C" void func_80071AA8(uint8_t* rdram, recomp_context* ctx) {
    result(ctx, pair(ctx->r4, ctx->r5) * pair(ctx->r6, ctx->r7));
}

// Signed modulo: a nonzero result takes the sign of the divisor.
extern "C" void func_80071B38(uint8_t* rdram, recomp_context* ctx) {
    const int64_t dividend = pair(ctx->r4, ctx->r5), divisor = pair(ctx->r6, ctx->r7);
    if (divisor == 0) do_break(0x80071B64);
    if (divisor == -1 && dividend == INT64_MIN) do_break(0x80071B80);
    int64_t remainder = dividend % divisor;
    if ((remainder < 0 && divisor > 0) || (remainder > 0 && divisor < 0)) remainder += divisor;
    result(ctx, remainder);
}

// Zeroes `bytes` bytes. A run of 12 or more starts with one unaligned word.
extern "C" void func_80077160(uint8_t* rdram, recomp_context* ctx) {
    const int32_t to = ctx->r4;
    const int32_t bytes = ctx->r5;
    for (int32_t i = 0; i < bytes; ++i) MEM_B(i, to) = 0;
}

// Copies `bytes` bytes forwards: 16 at a time, then the rest. Returns `to`.
extern "C" void func_80019EC4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t to = ctx->r4;
    const int32_t from = ctx->r5;
    const int32_t bytes = ctx->r6;
    const int32_t blocks = bytes & ~15;
    int32_t offset = 0;
    for (; offset != blocks; offset += 16) {
        int32_t words[4];
        for (int i = 0; i < 4; ++i) words[i] = load_unaligned(rdram, from, offset + 4 * i);
        for (int i = 0; i < 4; ++i) store_unaligned(rdram, to, offset + 4 * i, words[i]);
    }
    for (; offset != bytes; ++offset) MEM_B(offset, to) = MEM_B(offset, from);
    ctx->r2 = to;
}

// Float matrix to the RSP's split 16.16 form: 16 high halves, then 16 low ones.
extern "C" void func_8001A6E4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t matrix = ctx->r4;
    const int32_t fixed = ctx->r5;
    for (int i = 0; i < 16; i += 2) {
        const int32_t first = int64_t(std::nearbyint(load_float(rdram, matrix, 4 * i) * 65536.0f));
        const int32_t second = int64_t(std::nearbyint(load_float(rdram, matrix, 4 * i + 4) * 65536.0f));
        MEM_H(0x20 + 2 * i, fixed) = first;
        MEM_H(0x22 + 2 * i, fixed) = second;
        MEM_H(2 * i, fixed) = first >> 16;
        MEM_H(2 * i + 2, fixed) = second >> 16;
    }
}

namespace {
// Quotient rounded half away from zero.
int32_t rounded(int64_t numerator, int64_t denominator) {
    const int64_t half = denominator >> 1;
    return int32_t((numerator + ((numerator ^ denominator) < 0 ? -half : half)) / denominator);
}
}

constexpr gpr perspective = wdc::guest::address(0x8007ED64);

// Clips the edge a-b against the screen line through the origin and (x, y):
// interpolates the vertex at the crossing. Returns 1, or 2 if they are parallel.
extern "C" void func_80025C70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t a = ctx->r4, b = ctx->r5, line = ctx->r6, out = ctx->r7;
    const int64_t ax = MEM_H(8, a), aw = MEM_H(0xE, a);
    const int64_t dx = MEM_H(8, b) - ax, dw = MEM_H(0xE, b) - aw;
    const int64_t nx = -int64_t(MEM_H(2, line)), nw = -int64_t(MEM_H(0, line));
    const int64_t numerator = int32_t(nx * ax) - int32_t(nw * aw);
    const int64_t denominator = int32_t(dw * nw) - int32_t(dx * nx);
    if (denominator == 0) {
        ctx->r2 = 2;
        return;
    }
    const auto crossing = [&](int offset) {
        const int64_t from = MEM_H(offset, a);
        return rounded(numerator * (MEM_H(offset, b) - from), denominator) + int32_t(from);
    };
    MEM_H(8, out) = crossing(8);
    const int32_t w = crossing(0xE);
    MEM_H(0xE, out) = w;
    MEM_W(4, out) = 0x7FFF0000 / (w * MEM_H(0, perspective));
    MEM_H(0xA, out) = crossing(0xA);
    MEM_H(0x10, out) = crossing(0x10);
    MEM_H(0x12, out) = crossing(0x12);
    ctx->r2 = 1;
}

// Fills `pixels` 16-bit entries in pairs of 64-bit words: `colors` with the
// halfword pattern 0x1000, `pointers` with the addresses of the words written.
extern "C" void func_8000DF70(uint8_t* rdram, recomp_context* ctx) {
    int32_t to = ctx->r4;
    int32_t links = ctx->r5;
    const int32_t words = ctx->r6;
    const int32_t end = to + (words & ~1) * 4;
    if ((words * 4 & ~8) == 0) {
        // Too short for the four-word loop that loads the pattern registers, so
        // the ROM stores whatever its caller left in them.
        SD(ctx->r9, 0, to);
        SD(ctx->r10, 0, links);
        return;
    }
    for (; to != end; to += 8, links += 8) {
        MEM_W(0, to) = 0x10000000;
        MEM_W(4, to) = 0x10000000;
        MEM_W(0, links) = to;
        MEM_W(4, links) = to + 4;
    }
}

// Cache maintenance only: the recompiled game has no data cache.
extern "C" void func_8006F1E0(uint8_t*, recomp_context*) {}
extern "C" void func_800741D0(uint8_t*, recomp_context*) {}

// Rotation about an axis given as a vector.
extern "C" void func_8000A554(uint8_t* rdram, recomp_context* ctx) {
    const int32_t matrix = ctx->r4;
    const float angle = std::bit_cast<float>(S32(ctx->r5));
    const int32_t axis = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80070730, matrix, angle, load_float(rdram, axis), load_float(rdram, axis, 4), load_float(rdram, axis, 8));
}

// The C library's floating-point formatter for printf (P. J. Plauger's
// _Ldtob). `state` holds the value at 0, the output pointer at 8, the length
// of the first part at 0x14 and the precision at 0x24.
extern "C" void func_8007BFD0(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr powers = wdc::guest::address(0x800A1C50); // 10^1, 10^2, 10^4, ...
    constexpr gpr nan_text = wdc::guest::address(0x800A1C98), infinity_text = wdc::guest::address(0x800A1C9C);
    constexpr int32_t digits_per_step = 8;
    const int32_t state = ctx->r4;
    const uint8_t letter = ctx->r5;
    const Frame frame(rdram, ctx, 0xD0);
    const int32_t text = S32(frame.local(0xB0)), quotient = S32(frame.local(0x74));

    const auto power_product = [&](double product, int32_t bits) {
        for (int32_t i = 0; bits > 0; bits >>= 1, ++i)
            if (bits & 1) product *= load_double(rdram, powers + i * 8, 0);
        return product;
    };
    if (MEM_W(0x24, state) < 0) MEM_W(0x24, state) = 6;
    else if (MEM_W(0x24, state) == 0 && (letter == 'g' || letter == 'G')) MEM_W(0x24, state) = 1;

    double value = load_double(rdram, state, 0);
    const int32_t biased = (MEM_HU(0, state) & 0x7FF0) >> 4;
    int16_t exponent = 0, count = 0;
    int32_t digits = text;
    if (biased == 0x7FF) {
        const bool nan = (MEM_HU(0, state) & 0xF) || MEM_HU(2, state) || MEM_HU(4, state) || MEM_HU(6, state);
        MEM_W(0x14, state) = 3;
        frame.call(func_80019EC4, MEM_W(8, state), nan ? nan_text : infinity_text, 3);
        return;
    }
    if (biased > 0) {
        digits = text + 1;
        MEM_H(0, state) = (MEM_HU(0, state) & 0x800F) | 0x3FF0;
        if (value < 0.0) value = -value;
        // Scale to about eight digits before the point.
        exponent = (biased - 0x3FE) * 30103 / 100000 - 4;
        if (exponent < 0) {
            const int32_t scale = (3 - exponent) & ~3;
            exponent = -scale;
            value = power_product(value, scale);
        } else if (exponent > 0) {
            exponent &= ~3;
            value /= power_product(1.0, exponent);
        }
        int32_t wanted = MEM_W(0x24, state) + (letter == 'f' ? exponent + 10 : 6);
        if (wanted > 19) wanted = 19;
        MEM_B(0, text) = '0';
        int32_t end = text + 1;
        while (wanted > 0 && value > 0.0) {
            int32_t whole = int32_t(value);
            wanted -= digits_per_step;
            if (wanted > 0) value = (value - whole) * load_double(rdram, wdc::guest::address(0x800A1CA8), 0);
            end += digits_per_step;
            int32_t at = end;
            for (int32_t left = digits_per_step; left > 0; --left) {
                if (whole > 0) {
                    frame.call(func_8007C620, quotient, whole, 10);
                    whole = MEM_W(0, quotient);
                    MEM_B(0, --at) = MEM_W(4, quotient) + '0';
                } else MEM_B(0, --at) = '0';
            }
        }
        int32_t generated = end - text - 1;
        for (exponent += 7; MEM_BU(0, digits) == '0'; ++digits) { --generated; --exponent; }
        count = MEM_W(0x24, state) + (letter == 'f' ? exponent + 1 : letter == 'e' || letter == 'E' ? 1 : 0);
        if (generated < count) count = generated;
        if (count > 0) {
            const uint8_t dropped = count < generated && MEM_BU(count, digits) >= '5' ? '9' : '0';
            int32_t last = count - 1;
            for (; MEM_BU(last, digits) == dropped; --last) --count;
            if (dropped == '9') ++MEM_B(last, digits);
            if (last < 0) { --digits; ++count; ++exponent; }
        }
    }
    const gpr s0 = ctx->r16, s1 = ctx->r17, s2 = ctx->r18, s3 = ctx->r19, s4 = ctx->r20;
    ctx->r16 = state; ctx->r17 = digits; ctx->r18 = exponent; ctx->r19 = count; ctx->r20 = letter;
    frame.call(func_8007BA60);
    ctx->r16 = s0; ctx->r17 = s1; ctx->r18 = s2; ctx->r19 = s3; ctx->r20 = s4;
}

// The two hand-written track loops share one shape: an empty item range ends at
// once, otherwise execution falls into the loop with the range in t5 and t6.
namespace {
bool item_range(uint8_t* rdram, recomp_context* ctx) {
    const int32_t job = ctx->r4;
    ctx->r13 = MEM_W(0x18, job);
    ctx->r14 = MEM_W(0x1C, job);
    return ctx->r13 != ctx->r14;
}
}
extern "C" void func_80027A20(uint8_t* rdram, recomp_context* ctx) {
    if (item_range(rdram, ctx)) func_80027A3C(rdram, ctx);
}
extern "C" void func_80029310(uint8_t* rdram, recomp_context* ctx) {
    if (item_range(rdram, ctx)) func_8002932C(rdram, ctx);
}

// Fills a byte range, using 64-bit stores from the first 16-byte boundary on.
extern "C" void func_80019E28(uint8_t* rdram, recomp_context* ctx) {
    const int32_t to = ctx->r4, bytes = ctx->r6;
    for (int32_t i = 0; i < bytes; ++i) MEM_B(i, to) = ctx->r5;
    ctx->r2 = ctx->r4;
}

// Audio: mixes one stereo voice pair at its own pitch into 16-bit output.
// A voice keeps its read position at 0 (32.32 bytes), its step at 8 (16.16
// bytes per frame) and its left and right volumes at 0x14 and 0x16. The second
// voice follows 0x68 bytes later. Each voice reads an 8 KiB window that starts
// on its own megabyte: number r5 for the first voice, the next for the second.
namespace {
struct Voice {
    int32_t state;
    uint32_t step;
    int64_t volumes; // left in the high word, so that one product yields both sides
    uint64_t position; // the 32-bit address with 16 fraction bits below it

    Voice(uint8_t* rdram, int32_t at, int32_t megabyte) : state(at), step(MEM_W(8, at)),
        volumes((int64_t(MEM_HU(0x14, at)) << 32) | MEM_HU(0x16, at)),
        position((uint64_t(int64_t(megabyte)) << 36) + ((LD(0, at) >> 16) & 0x1FFFFFFF)) {}

    int32_t next(uint8_t* rdram, bool interpolate) {
        position += step;
        const int32_t at = int32_t(position >> 16) & ~1;
        const int32_t sample = MEM_H(0, at);
        if (!interpolate) return sample;
        const int32_t fraction = (position >> 3) & 0x3FFF;
        return (((MEM_H(2, at) - sample) * fraction) >> 14) + sample;
    }
    void advance(uint8_t* rdram, uint32_t frames) const {
        const uint64_t after = LD(0, state) + (uint64_t(int64_t(int32_t(step * frames))) << 16);
        SD(after, 0, state);
    }
};
int32_t clamp_sample(int32_t value) { return value >= 0x7FFF ? 0x7FFF : value < -0x8000 ? -0x8000 : value; }

void mix_pair(uint8_t* rdram, recomp_context* ctx, bool interpolate, bool add, bool clamp) {
    const int32_t samples = ctx->r7;
    int32_t output = ctx->r6;
    Voice first(rdram, ctx->r4, ctx->r5), second(rdram, S32(ctx->r4 + 0x68), S32(ctx->r5 + 1));
    int32_t left_to_do = samples;
    do {
        const int64_t a = first.volumes * first.next(rdram, interpolate);
        const int64_t b = second.volumes * second.next(rdram, interpolate);
        int32_t left = int32_t(a >> 48) + int32_t(b >> 48) + (add ? MEM_H(0, output) : 0);
        int32_t right = (int32_t(a) >> 16) + (int32_t(b) >> 16) + (add ? MEM_H(2, output) : 0);
        MEM_H(0, output) = clamp ? clamp_sample(left) : left;
        MEM_H(2, output) = clamp ? clamp_sample(right) : right;
        output += 4;
        left_to_do -= 2;
    } while (left_to_do != 0);
    first.advance(rdram, uint32_t(samples) >> 1);
    second.advance(rdram, uint32_t(samples) >> 1);
}
}
extern "C" void func_80044AE0(uint8_t* rdram, recomp_context* ctx) { mix_pair(rdram, ctx, true, false, true); }
extern "C" void func_80044C7C(uint8_t* rdram, recomp_context* ctx) { mix_pair(rdram, ctx, true, true, true); }
extern "C" void func_80044E28(uint8_t* rdram, recomp_context* ctx) { mix_pair(rdram, ctx, false, true, false); }

extern "C" void func_8007A250(uint8_t*, recomp_context*);

// Debug print, compiled out: only the variadic argument spill is left.
extern "C" void func_8006F63C(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, ctx->r29) = ctx->r4;
    MEM_W(4, ctx->r29) = ctx->r5;
    MEM_W(8, ctx->r29) = ctx->r6;
    MEM_W(12, ctx->r29) = ctx->r7;
}

// sprintf(buffer, format, ...): returns the length, or a negative error.
extern "C" void func_80074274(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr append_to_buffer = wdc::guest::address(0x80074250);
    const int32_t buffer = ctx->r4, format = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0, frame.local(0x20)) = buffer;
    MEM_W(0, frame.local(0x24)) = format;
    MEM_W(0, frame.local(0x28)) = ctx->r6; // the variadic arguments continue in memory
    MEM_W(0, frame.local(0x2C)) = ctx->r7;
    const int32_t length = S32(frame.call(func_8007A250, append_to_buffer, buffer, format, S32(frame.local(0x28))));
    if (length >= 0) MEM_B(length, buffer) = 0;
    ctx->r2 = S32(length);
}

// Cache maintenance. Guest memory has no cache, so nothing remains to be done;
// the ROM bodies only issue cache instructions over the range.
extern "C" void osInvalDCache_recomp(uint8_t*, recomp_context*) {}
extern "C" void osWritebackDCache_recomp(uint8_t*, recomp_context*) {}
extern "C" void wdc_invalidate_cache(uint8_t*, recomp_context*) {}

// Orders two terminated strings by their first difference: 1, 0 or -1 in v0.
extern "C" void wdc_compare_string(uint8_t* rdram, recomp_context* ctx) {
    gpr a = ctx->r4, b = ctx->r5;
    while (MEM_BU(0, a) == MEM_BU(0, b)) {
        if (MEM_BU(0, a) == 0) { ctx->r2 = 0; return; }
        a = S32(a + 1); b = S32(b + 1);
    }
    ctx->r2 = MEM_BU(0, b) < MEM_BU(0, a) ? 1 : -1;
}

// Vector lengths and distances in two and three dimensions, returned in f0.
namespace {
float component(uint8_t* rdram, gpr at, int index) { return load_float(rdram, at, index * 4); }
void magnitude(uint8_t* rdram, recomp_context* ctx, int dimensions, bool distance) {
    float sum = 0.0f;
    for (int i = 0; i < dimensions; ++i) {
        const float d = distance ? component(rdram, ctx->r5, i) - component(rdram, ctx->r4, i) : component(rdram, ctx->r4, i);
        sum = i == 0 ? d * d : sum + d * d;
    }
    ctx->f0.fl = std::sqrt(sum);
}
}
extern "C" void wdc_length2(uint8_t* rdram, recomp_context* ctx) { magnitude(rdram, ctx, 2, false); }
extern "C" void wdc_length3(uint8_t* rdram, recomp_context* ctx) { magnitude(rdram, ctx, 3, false); }
extern "C" void wdc_distance2(uint8_t* rdram, recomp_context* ctx) { magnitude(rdram, ctx, 2, true); }
extern "C" void wdc_distance3(uint8_t* rdram, recomp_context* ctx) { magnitude(rdram, ctx, 3, true); }

// Conversions between floats and 64-bit integers in v0:v1 or a0:a1.
extern "C" void __d_to_ll_recomp(uint8_t*, recomp_context* ctx) { result(ctx, int64_t(ctx->f12.d)); }
extern "C" void __f_to_ll_recomp(uint8_t*, recomp_context* ctx) { result(ctx, int64_t(ctx->f12.fl)); }
extern "C" void __ll_to_d_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.d = double(int64_t(pair(ctx->r4, ctx->r5)));
    MEM_W(0, ctx->r29) = ctx->r4;
    MEM_W(4, ctx->r29) = ctx->r5;
}
extern "C" void __ll_to_f_recomp(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = float(int64_t(pair(ctx->r4, ctx->r5)));
    MEM_W(0, ctx->r29) = ctx->r4;
    MEM_W(4, ctx->r29) = ctx->r5;
}
// The unsigned forms correct a signed conversion afterwards, rounding twice.
// The single-precision one adds 2^32 where 2^64 is needed: the ROM has that bug.
extern "C" void __ull_to_d_recomp(uint8_t* rdram, recomp_context* ctx) {
    __ll_to_d_recomp(rdram, ctx);
    if (S32(ctx->r4) < 0) ctx->f0.d += 18446744073709551616.0;
}
extern "C" void __ull_to_f_recomp(uint8_t* rdram, recomp_context* ctx) {
    __ll_to_f_recomp(rdram, ctx);
    if (S32(ctx->r4) < 0) ctx->f0.fl += 4294967296.0f;
}
