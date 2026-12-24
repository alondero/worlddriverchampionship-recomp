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

// Unsigned quotient.

// Signed quotient.

// Product.

// Signed modulo: a nonzero result takes the sign of the divisor.

// Zeroes `bytes` bytes. A run of 12 or more starts with one unaligned word.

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

// Fills `pixels` 16-bit entries in pairs of 64-bit words: `colors` with the
// halfword pattern 0x1000, `pointers` with the addresses of the words written.

// Cache maintenance only: the recompiled game has no data cache.
extern "C" void func_8006F1E0(uint8_t*, recomp_context*) {}
extern "C" void func_800741D0(uint8_t*, recomp_context*) {}

// Rotation about an axis given as a vector.

// The C library's floating-point formatter for printf (P. J. Plauger's
// _Ldtob). `state` holds the value at 0, the output pointer at 8, the length
// of the first part at 0x14 and the precision at 0x24.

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

extern "C" void func_80044E28(uint8_t* rdram, recomp_context* ctx) { mix_pair(rdram, ctx, false, true, false); }

extern "C" void func_8007A250(uint8_t*, recomp_context*);

// Debug print, compiled out: only the variadic argument spill is left.

// sprintf(buffer, format, ...): returns the length, or a negative error.

// Cache maintenance. Guest memory has no cache, so nothing remains to be done;
// the ROM bodies only issue cache instructions over the range.
extern "C" void osInvalDCache_recomp(uint8_t*, recomp_context*) {}
extern "C" void osWritebackDCache_recomp(uint8_t*, recomp_context*) {}
extern "C" void wdc_invalidate_cache(uint8_t*, recomp_context*) {}

// Orders two terminated strings by their first difference: 1, 0 or -1 in v0.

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
