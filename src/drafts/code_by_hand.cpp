#include "drafts.h"

// Cache maintenance. Guest memory has no cache, so nothing remains to be done;
// the ROM bodies only issue cache instructions over the range.
extern "C" void osInvalDCache_recomp(uint8_t*, recomp_context*) {}
extern "C" void osWritebackDCache_recomp(uint8_t*, recomp_context*) {}

// 64-bit operands and results are register pairs, high word first.
namespace {
uint64_t pair(gpr high, gpr low) { return uint64_t(uint32_t(high)) << 32 | uint32_t(low); }
void result(recomp_context* ctx, uint64_t value) {
    ctx->r2 = S32(value >> 32);
    ctx->r3 = S32(value);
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
