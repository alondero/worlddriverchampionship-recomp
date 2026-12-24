#include "drafts.h"

extern "C" void func_80042C00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_v0 = arg2 & 0x1FFF;
    int32_t var_v1 = (MEM_W(8, arg0) & 0x1FFF) + 0x100000;
    const int32_t sp20 = var_v0;
    int32_t var_a3 = 0;
    if (arg1 > 0) {
        do {
            var_a3 += 2;
            MEM_H(0, var_v0) = MEM_HU(0, var_v1);
            const int32_t temp_t9 = MEM_HU(0, var_v1);
            var_v0 += 4;
            var_v1 += 2;
            MEM_H(-2, var_v0) = temp_t9;
        } while (var_a3 < arg1);
    }
    frame.call(osWritebackDCache_recomp, sp20, arg1 * 2);
}
