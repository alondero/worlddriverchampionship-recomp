#include "drafts.h"

extern "C" void func_8007C520(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x30);
    uint32_t temp_t3 = 0;
    const int32_t temp_ret = frame.call(func_80071A4C, arg2, arg3, arg4, arg5);
    const int32_t temp_v0 = temp_ret;
    const uint32_t temp_v1 = U32(ctx->r3);
    MEM_W(0, frame.local(0x20)) = temp_v0;
    MEM_W(0, frame.local(0x24)) = temp_v1;
    const int32_t temp_ret_2 = frame.call(func_80071AA8, arg4, arg5, temp_v0, S32(temp_v1));
    const uint32_t temp_v1_2 = U32(ctx->r3);
    int32_t temp_t0 = MEM_W(0, frame.local(0x20));
    int32_t temp_t8 = arg2 - temp_ret_2 - (U32(arg3) < temp_v1_2);
    const uint32_t temp_t9 = arg3 - temp_v1_2;
    MEM_W(0, frame.local(0x2C)) = temp_t9;
    MEM_W(0, frame.local(0x28)) = temp_t8;
    if (temp_t0 <= 0) {
        if (temp_t0 >= 0) {
        } else if (temp_t8 >= 0 && ((temp_t3 = U32(MEM_W(0, frame.local(0x24))) + 1, temp_t8 > 0) || temp_t9 != 0)) {
            MEM_W(0, frame.local(0x20)) = temp_t0 + (temp_t3 == 0);
            MEM_W(0, frame.local(0x24)) = temp_t3;
            MEM_W(0, frame.local(0x2C)) = temp_t9 - arg5;
            MEM_W(0, frame.local(0x28)) = temp_t8 - arg4 - (temp_t9 < U32(arg5));
        }
    }
    MEM_W(0, arg0) = MEM_W(0, S32(frame.local(0x20)));
    MEM_W(4, arg0) = MEM_W(4, S32(frame.local(0x20)));
    MEM_W(8, arg0) = MEM_W(8, S32(frame.local(0x20)));
    MEM_W(0xc, arg0) = MEM_W(0xc, S32(frame.local(0x20)));
}

extern "C" void func_8007C620(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x8);
    const int32_t temp_lo = arg1 / arg2;
    MEM_W(0, frame.local(0x0)) = temp_lo;
    const int32_t temp_v1 = arg1 - arg2 * temp_lo;
    MEM_W(0, frame.local(0x4)) = temp_v1;
    if (temp_lo < 0) {
        MEM_W(0, frame.local(0x0)) = temp_lo;
        MEM_W(0, frame.local(0x4)) = temp_v1;
        if (temp_v1 > 0) {
            MEM_W(0, frame.local(0x4)) = temp_v1 - arg2;
            MEM_W(0, frame.local(0x0)) = temp_lo + 1;
        }
    }
    MEM_W(0, arg0) = MEM_W(0, frame.local(0));
    MEM_W(4, arg0) = MEM_W(4, frame.local(0));
}
