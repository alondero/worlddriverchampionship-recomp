#include <cmath>
#include <bit>
#include "recomp.h"
#include "guest_code.h"
#include "guest_layouts.h"
#include "guest_memory.h"

using layout::Vec3;

// ROM assembly shares square/square-root tails using a computed return address.
// Preserve its float evaluation order and caller-visible scratch registers.
static void vector_magnitude(uint8_t* rdram, recomp_context* ctx, bool distance,
                             bool three, uint32_t continuation) {
    wdc_require_guest_range(ctx->r4, three ? Vec3::bytes : 8, 4);
    if (distance) wdc_require_guest_range(ctx->r5, three ? Vec3::bytes : 8, 4);
    auto read = [&](gpr address, int offset) { return std::bit_cast<float>(static_cast<uint32_t>(MEM_W(offset, address))); };
    float x = read(ctx->r4, Vec3::x), y = read(ctx->r4, Vec3::y);
    float z = three ? read(ctx->r4, Vec3::z) : 0.0f;
    if (distance) {
        ctx->f10.fl = read(ctx->r5, Vec3::x);
        ctx->f16.fl = read(ctx->r5, Vec3::y);
        x = ctx->f10.fl - x;
        y = ctx->f16.fl - y;
        if (three) {
            ctx->f18.fl = read(ctx->r5, Vec3::z);
            z = ctx->f18.fl - z;
        }
    }
    ctx->f4.fl = x;
    ctx->f6.fl = y * y;
    float square = x * x + ctx->f6.fl;
    if (three) { ctx->f8.fl = z * z; square += ctx->f8.fl; }
    ctx->f0.fl = std::sqrt(square);
    ctx->r25 = ctx->r31;
    ctx->r31 = static_cast<int32_t>(continuation);
}
// USA wdc_length3(vector): its length in f0.
extern "C" void wdc_length3(uint8_t* rdram, recomp_context* ctx) {
    vector_magnitude(rdram, ctx, false, true, code::length3_after_root);
}
// USA wdc_distance3(a, b): the distance between two points in f0.
extern "C" void wdc_distance3(uint8_t* rdram, recomp_context* ctx) {
    vector_magnitude(rdram, ctx, true, true, code::distance3_after_root);
}
// USA wdc_distance2(a, b): the same for x and y only.
extern "C" void wdc_distance2(uint8_t* rdram, recomp_context* ctx) {
    vector_magnitude(rdram, ctx, true, false, code::distance2_after_root);
}
// USA wdc_length2(vector): the length of x and y only in f0.
extern "C" void wdc_length2(uint8_t* rdram, recomp_context* ctx) {
    vector_magnitude(rdram, ctx, false, false, code::length2_after_root);
}

// The ROM entry jumps backwards into a two-instruction shared loop prefix.
extern "C" void wdc_compare_string(uint8_t* rdram, recomp_context* ctx) {
    do {
        wdc_require_guest_range(ctx->r4, 1);
        wdc_require_guest_range(ctx->r5, 1);
        ctx->r8 = AT_BU(ctx->r4);
        ctx->r9 = AT_BU(ctx->r5);
        ctx->r4 = ADD32(ctx->r4, 1);
        if (ctx->r8 != ctx->r9) {
            ctx->r2 = ctx->r8 < ctx->r9 ? -1 : 1;
            return;
        }
        ctx->r5 = ADD32(ctx->r5, 1);
    } while (ctx->r8);
    ctx->r2 = 0;
}
