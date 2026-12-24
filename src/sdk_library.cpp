#include "guest_call.h"
#include "guest_memory.h"
#include <climits>

void do_break(uint32_t vram);
extern "C" {
void func_80071A4C(uint8_t*, recomp_context*); // s64 dividend, s64 divisor: quotient, v0:v1
void func_80071AA8(uint8_t*, recomp_context*); // s64, s64: product, v0:v1
}

// The parts of the C library and of the compiler's support code that need
// nothing else: 64-bit arithmetic, memory and strings. The names in the
// comments are the public ones. Any thread; nothing here keeps state.
namespace {
using namespace wdc::guest;

// A 64-bit value takes two registers, high word first: a0:a1, a2:a3, v0:v1.
uint64_t wide(gpr high, gpr low) { return uint64_t(uint32_t(high)) << 32 | uint32_t(low); }
void give_wide(recomp_context* ctx, uint64_t value) {
    ctx->r2 = int32_t(value >> 32);
    ctx->r3 = int32_t(value);
}
gpr high(uint64_t value) { return int32_t(value >> 32); }
gpr low(uint64_t value) { return int32_t(value); }

// The compiler stops a division that has no result with a break instruction.
void check_divisor(uint64_t divisor, uint32_t by_zero) {
    if (divisor == 0) do_break(by_zero);
}
void check_signed(int64_t dividend, int64_t divisor, uint32_t by_zero, uint32_t overflow) {
    check_divisor(divisor, by_zero);
    if (divisor == -1 && dividend == INT64_MIN) do_break(overflow);
}
}

// USA func_8007196C(u64, u64): remainder. __ull_rem.
extern "C" void func_8007196C(uint8_t*, recomp_context* ctx) {
    const uint64_t divisor = wide(ctx->r6, ctx->r7);
    check_divisor(divisor, 0x80071990);
    give_wide(ctx, wide(ctx->r4, ctx->r5) % divisor);
}

// USA func_800719A8(u64, u64): quotient. __ull_div.
extern "C" void func_800719A8(uint8_t*, recomp_context* ctx) {
    const uint64_t divisor = wide(ctx->r6, ctx->r7);
    check_divisor(divisor, 0x800719CC);
    give_wide(ctx, wide(ctx->r4, ctx->r5) / divisor);
}

// USA func_80071A4C(s64, s64): quotient, rounded towards 0. __ll_div.
extern "C" void func_80071A4C(uint8_t*, recomp_context* ctx) {
    const int64_t dividend = wide(ctx->r4, ctx->r5), divisor = wide(ctx->r6, ctx->r7);
    check_signed(dividend, divisor, 0x80071A74, 0x80071A90);
    give_wide(ctx, dividend / divisor);
}

// USA func_80071AA8(64-bit, 64-bit): product, signed or not. __ll_mul.
extern "C" void func_80071AA8(uint8_t*, recomp_context* ctx) {
    give_wide(ctx, wide(ctx->r4, ctx->r5) * wide(ctx->r6, ctx->r7));
}

// USA func_80071B38(s64, s64): remainder with the sign of the divisor. Nothing
// calls it. __ll_mod.
extern "C" void func_80071B38(uint8_t*, recomp_context* ctx) {
    const int64_t dividend = wide(ctx->r4, ctx->r5), divisor = wide(ctx->r6, ctx->r7);
    check_signed(dividend, divisor, 0x80071B64, 0x80071B80);
    const int64_t remainder = dividend % divisor;
    give_wide(ctx, remainder != 0 && (remainder < 0) != (divisor < 0) ? remainder + divisor : remainder);
}

// USA func_80077160(to, bytes): fills with zeros. bzero.
extern "C" void func_80077160(uint8_t* rdram, recomp_context* ctx) {
    const gpr to = ctx->r4;
    const int32_t bytes = ctx->r5;
    if (bytes <= 0) return;
    wdc_require_guest_range(to, bytes);
    for (int32_t i = 0; i < bytes; ++i) MEM_B(i, to) = 0;
}

// USA func_80077510(from, to, bytes): copies; the two may overlap. bcopy.
extern "C" void func_80077510(uint8_t* rdram, recomp_context* ctx) {
    const gpr from = ctx->r4, to = ctx->r5;
    const int32_t bytes = ctx->r6;
    if (bytes == 0 || from == to) return;
    wdc_require_guest_range(from, bytes);
    wdc_require_guest_range(to, bytes);
    if (to > from) for (int32_t i = bytes; i-- > 0;) MEM_B(i, to) = MEM_B(i, from);
    else for (int32_t i = 0; i < bytes; ++i) MEM_B(i, to) = MEM_B(i, from);
}

// USA func_8007B74C(text): its length. strlen.
extern "C" void func_8007B74C(uint8_t* rdram, recomp_context* ctx) {
    const gpr text = ctx->r4;
    int32_t length = 0;
    while (MEM_BU(length, text) != 0) ++length;
    ctx->r2 = length;
}

// USA func_8007B774(text, character): its first place in the text or 0. The
// terminator counts as part of the text. strchr.
extern "C" void func_8007B774(uint8_t* rdram, recomp_context* ctx) {
    const uint8_t wanted = ctx->r5;
    for (gpr at = ctx->r4;; at = ADD32(at, 1)) {
        const uint8_t character = MEM_BU(0, at);
        if (character != wanted && character != 0) continue;
        ctx->r2 = character == wanted ? at : 0;
        return;
    }
}

// USA func_8007C520(out s64[2], unused, s64 dividend, s64 divisor): quotient and
// remainder. The structure result takes a0 and the alignment of the 64-bit
// arguments a1. It corrects a negative quotient with a positive remainder,
// which the division gives for a positive dividend and a negative divisor:
// 7 / -2 becomes -2, remainder 3. lldiv.
extern "C" void func_8007C520(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    const uint64_t dividend = wide(ctx->r6, ctx->r7);
    const uint64_t divisor = wide(MEM_W(0x10, ctx->r29), MEM_W(0x14, ctx->r29));
    wdc_require_guest_range(out, 16, 4);
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_80071A4C, high(dividend), low(dividend), high(divisor), low(divisor));
    uint64_t quotient = wide(ctx->r2, ctx->r3);
    frame.call(func_80071AA8, high(divisor), low(divisor), high(quotient), low(quotient));
    uint64_t remainder = dividend - wide(ctx->r2, ctx->r3);
    if (int64_t(quotient) < 0 && int64_t(remainder) > 0) {
        ++quotient;
        remainder -= divisor;
    }
    MEM_W(0, out) = high(quotient);
    MEM_W(4, out) = low(quotient);
    MEM_W(8, out) = high(remainder);
    MEM_W(12, out) = low(remainder);
}

// USA func_8007C620(out s32[2], dividend, divisor): quotient and remainder, with
// the same correction. ldiv.
extern "C" void func_8007C620(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    const int32_t dividend = ctx->r5, divisor = ctx->r6;
    check_divisor(divisor, 0x8007C634);
    if (divisor == -1 && dividend == INT32_MIN) do_break(0x8007C64C);
    wdc_require_guest_range(out, 8, 4);
    int32_t quotient = dividend / divisor, remainder = dividend - quotient * divisor;
    if (quotient < 0 && remainder > 0) {
        ++quotient;
        remainder -= divisor;
    }
    MEM_W(0, out) = quotient;
    MEM_W(4, out) = remainder;
}
