#include "drafts.h"

extern "C" void func_800181B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    store_float(rdram, arg4, 0, -load_float(rdram, arg0, 8) / load_float(rdram, arg1, 8));
    frame.call(func_8001A148, arg2, arg1, load_float(rdram, arg4));
    frame.call(func_8001A000, arg2, arg0);
    store_float(rdram, arg3, 0, 0.0f);
    store_float(rdram, arg3, 4, 0.0f);
    store_float(rdram, arg3, 8, 1.0f);
}
