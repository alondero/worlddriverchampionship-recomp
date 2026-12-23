#include "drafts.h"

extern "C" void func_80018080(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x30);
    float var_f12 = 0, var_f2 = 0;
    const int32_t temp_v1 = MEM_W(0, D_8007E764) + arg3 * 0xC;
    const int32_t temp_v1_2 = temp_v1 + 0x98;
    if (MEM_BU(0x138, MEM_W(0, D_8007E764) + arg3) != 0) {
        const float temp_f16 = load_float(rdram, temp_v1_2, 8) - load_float(rdram, MEM_W(0, D_8007E764) + arg3 * 4, 0xf8);
        if (arg3 < 2) {
            const float sp28 = temp_f16;
            const int32_t sp2C = temp_v1_2;
            const float sp1C = frame.call_float(func_8001A674, load_float(rdram, MEM_W(0, D_8007E764), 0x228));
            const float temp_f0 = frame.call_float(func_8001A620, load_float(rdram, MEM_W(0, D_8007E764), 0x228));
            var_f2 = arg1 * sp1C - arg2 * temp_f0;
            var_f12 = arg1 * temp_f0 + arg2 * sp1C;
        } else {
            var_f2 = arg1;
            var_f12 = arg2;
        }
        store_float(rdram, arg0, 0, load_float(rdram, arg0) + var_f2);
        store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) + var_f12);
        store_float(rdram, arg0, 0xc, load_float(rdram, arg0, 0xc) + -var_f12 * temp_f16);
        store_float(rdram, arg0, 0x10, load_float(rdram, arg0, 0x10) + var_f2 * temp_f16);
        store_float(rdram, arg0, 0x14, load_float(rdram, arg0, 0x14) + (-var_f2 * load_float(rdram, temp_v1_2, 4) + var_f12 * load_float(rdram, temp_v1, 0x98)));
    }
}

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

extern "C" void func_80018228(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0xa8);
    float var_f0 = 0;
    MEM_W(0, frame.local(0xA4)) = MEM_W(0, D_8007E764) + 0x1A8;
    int32_t var_s1 = 0;
    int32_t var_s3 = 0;
    int32_t var_s2 = 0;
    int32_t var_s6 = 0;
    do {
        frame.call(func_80019D10, S32(frame.local(0x98)), MEM_W(0, D_8007E764) + var_s3 + 0x98, MEM_W(0, D_8007E764) + 0x188);
        frame.call(func_8001A008, S32(frame.local(0x98)), S32(frame.local(0x98)), arg0);
        frame.call(func_8001BB7C, MEM_W(0, D_8007E764), var_s1, S32(frame.local(0x98)), MEM_W(0, frame.local(0xA4)), MEM_W(0, D_8007E764) + var_s3 + 0xC8, MEM_W(0, D_8007E764) + var_s2 + 0xF8);
        frame.call(func_80019F60, MEM_W(0, D_8007E764) + var_s3 + 0x108, MEM_W(0, D_8007E764) + var_s6 + 0x2F0);
        int32_t var_s0 = MEM_W(0, D_8007E764);
        int32_t var_v0 = var_s0 + var_s2;
        const float temp_f20 = load_float(rdram, S32(D_8007E770) + MEM_BU(9, MEM_W(0x28c, var_v0)) * 4);
        if (temp_f20 != 0.0f) {
            const int32_t temp_f4 = frame.call(func_80015118);
            const float temp_f14 = load_float(rdram, S32(D_800B1AC0), 4) * load_float(rdram, S32(D_800B1AC0), 4) + load_float(rdram, S32(D_800B1AC0)) * load_float(rdram, S32(D_800B1AC0));
            if (temp_f14 < 30.0f) {
                var_f0 = temp_f14;
            } else {
                var_f0 = 30.0f;
            }
            const int32_t temp_v0 = MEM_W(0, D_8007E764) + var_s2;
            store_float(rdram, temp_v0, 0xf8, load_float(rdram, temp_v0, 0xf8) + float(temp_f4) * temp_f20 * (var_f0 / 30.0f));
            var_s0 = MEM_W(0, D_8007E764);
            var_v0 = var_s0 + var_s2;
        }
        var_s3 += 0xC;
        var_s2 += 4;
        if (load_float(rdram, var_v0, 0xf8) < 0.0f) {
            MEM_B(0x138, var_s0 + var_s1) = 1;
        } else {
            MEM_B(0x138, var_s0 + var_s1) = 1;
        }
        ++var_s1;
        var_s6 += 0x10;
    } while (var_s1 != 4);
}

extern "C" void func_80018438(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    float var_f0_2 = 0, var_f20 = 0, var_f20_2 = 0, var_f20_3 = 0, var_f20_4 = 0;
    const int32_t temp_v1 = arg1 * 4;
    const float temp_f16 = load_float(rdram, MEM_W(0, D_8007E764), 0x264);
    const int32_t temp_a2 = MEM_W(0, D_8007E764) + temp_v1;
    const float temp_f18 = load_float(rdram, MEM_W(0, D_8007E764) + MEM_W(0x240, MEM_W(0, D_8007E764)) * 4, 0x248);
    const float temp_f12 = temp_f16 * temp_f16;
    const float sp20 = load_float(rdram, MEM_W(0, D_8007E764), 0x1f8);
    int32_t var_v0 = -1;
    float var_f0 = (load_float(rdram, MEM_W(0, D_8007E764), 0x1fc) * temp_f12 * (temp_f18 * temp_f18) + 2.0f * sp20 + load_float(rdram, MEM_W(0, D_8007E764), 0x200) * temp_f12) * 0.5f;
    float temp_f14 = load_float(rdram, temp_a2, 0x214);
    const float temp_f2 = temp_f14 / var_f0;
    if (arg1 < 2) {
        var_f0 = sp20;
    }
    const float temp_f16_2 = load_float(rdram, arg0 + temp_v1, 0x30);
    if (temp_f16_2 > 0.0f) {
        var_v0 = 1;
    }
    const float temp_f18_2 = load_float(rdram, temp_a2, 0x204);
    if (temp_f18_2 > 0.0f) {
        var_f20 = temp_f18_2;
    } else {
        var_f20 = -temp_f18_2;
    }
    const float temp_f10 = arg2 * load_float(rdram, temp_a2, 0x1d8);
    const float sp10 = temp_f10;
    float var_f2 = temp_f2 - var_f20 * float(var_v0) / var_f0 - temp_f10 / var_f0;
    if (temp_f10 > 0.0f) {
        var_f20_2 = temp_f10;
    } else {
        var_f20_2 = -sp10;
    }
    if (var_f20_2 < temp_f18_2 && temp_f14 <= temp_f18_2) {
        if (temp_f16_2 > 0.0f) {
            var_f0_2 = temp_f16_2;
        } else {
            var_f0_2 = -temp_f16_2;
        }
        if (var_f0_2 < load_float(rdram, D_8009A7A8)) {
            if (temp_f16_2 > 0.0f) {
                var_f20_3 = temp_f16_2;
            } else {
                var_f20_3 = -temp_f16_2;
            }
            var_f2 *= var_f20_3 * (1.0f / load_float(rdram, D_8009A7A8));
        }
    }
    if (var_f2 > 0.0f) {
        var_f20_4 = var_f2;
    } else {
        var_f20_4 = -var_f2;
    }
    if (load_float(rdram, D_8009A7AC) < var_f20_4) {
        if (var_f2 > 0.0f) {
            ctx->f0.fl = float(1) * load_float(rdram, D_8009A7AC);
            return;
        }
        ctx->f0.fl = float(-1) * load_float(rdram, D_8009A7AC);
        return;
    }
    ctx->f0.fl = var_f2;
}

extern "C" void func_80018650(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v1 = arg3 * 0xC;
    const int32_t temp_v0 = MEM_W(0, D_8007E764) + temp_v1;
    store_float(rdram, arg0, 0, load_float(rdram, S32(D_800B1AC0)) + load_float(rdram, arg2, 0x28) * load_float(rdram, temp_v0, 0xa0) - load_float(rdram, temp_v0, 0x9c) * load_float(rdram, arg2, 0x2c));
    const int32_t temp_v0_2 = MEM_W(0, D_8007E764) + temp_v1;
    store_float(rdram, arg1, 0, load_float(rdram, S32(D_800B1AC0), 4) + load_float(rdram, arg2, 0x2c) * load_float(rdram, temp_v0_2, 0x98) - load_float(rdram, temp_v0_2, 0xa0) * load_float(rdram, arg2, 0x24));
    if (arg3 < 2) {
        const float sp1C = frame.call_float(func_8001A620, load_float(rdram, MEM_W(0, D_8007E764), 0x228));
        const float temp_f0 = frame.call_float(func_8001A674, load_float(rdram, MEM_W(0, D_8007E764), 0x228));
        const float temp_f2 = load_float(rdram, arg1);
        const float temp_f12 = load_float(rdram, arg0);
        const float temp_f8 = temp_f2 * temp_f0;
        const float temp_f6 = -temp_f12 * sp1C;
        store_float(rdram, arg0, 0, temp_f2 * sp1C + temp_f12 * temp_f0);
        store_float(rdram, arg1, 0, temp_f8 + temp_f6);
    }
}

extern "C" void func_80018754(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const float arg1 = ctx->f14.fl;
    const int32_t arg2 = ctx->r6;
    float var_f0 = 0, var_f0_2 = 0;
    float var_f2 = arg0 / load_float(rdram, MEM_W(0, D_8007E764) + arg2 * 4, 0x1d8);
    if (var_f2 > 0.0f) {
        var_f0 = var_f2;
    } else {
        var_f0 = -var_f2;
    }
    if (var_f0 < load_float(rdram, D_8009A7B0)) {
        int32_t var_v0 = -1;
        if (load_float(rdram, D_8009A7B0) > 0.0f) {
            var_f0_2 = load_float(rdram, D_8009A7B0);
        } else {
            var_f0_2 = -load_float(rdram, D_8009A7B0);
        }
        if (var_f2 > 0.0f) {
            var_v0 = 1;
        }
        var_f2 = float(var_v0) * var_f0_2;
    }
    ctx->f0.fl = (arg1 - var_f2) / var_f2;
}

extern "C" void func_800187FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg3 = ctx->r7;
    const float arg4 = std::bit_cast<float>(S32(MEM_W(0x10, ctx->r29)));
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const float arg6 = std::bit_cast<float>(S32(MEM_W(0x18, ctx->r29)));
    const Frame frame(rdram, ctx, 0x70);
    float sp3C = 0, var_f12 = 0, var_f14 = 0, var_f16 = 0, var_f2 = 0, var_f2_3 = 0, var_f2_4 = 0, var_f2_5 = 0;
    const int32_t temp_v1 = arg3 * 4;
    const int32_t temp_a2 = temp_v1 + S32(D_800B1AD0);
    const float temp_f0 = load_float(rdram, temp_a2);
    if (temp_f0 > 0.0f) {
        var_f12 = temp_f0;
    } else {
        var_f12 = -temp_f0;
    }
    int32_t sp20 = temp_v1;
    const int32_t sp1C = temp_a2;
    const float sp64 = var_f12;
    const float result1 = frame.call_float(func_8001A090, MEM_W(0, D_8007E764) + 0x198, MEM_W(0, D_8007E764) + arg3 * 0xC + 0x108);
    const float temp_f16 = result1 * load_float(rdram, D_8009A7B8);
    if (load_float(rdram, D_8009A7B4) < var_f12) {
        var_f2 = var_f12;
    } else {
        var_f2 = load_float(rdram, D_8009A7B4);
    }
    const float sp68 = load_float(rdram, S32(D_800B1AE0) + sp20) / var_f2 - temp_f16;
    const float sp5C = frame.call_float(func_80018754, load_float(rdram, sp1C), load_float(rdram, arg5 + sp20, 0x30), arg3);
    const float temp_f0_2 = frame.call_float(func_80017720, arg4);
    const float sp54 = temp_f0_2;
    const float temp_f16_2 = load_float(rdram, MEM_W(0, D_8007E764) + sp20, 0x1c8);
    const float temp_f2 = temp_f16_2 * sp5C;
    const float sp50 = temp_f16_2;
    const float temp_f14 = temp_f0_2 * sp68;
    const float temp_f0_3 = frame.call_float(func_80070720, temp_f2 * temp_f2 + temp_f14 * temp_f14);
    const float temp_f10 = arg6 * arg4;
    const float sp18 = temp_f10;
    float var_f2_2 = sp18;
    if (temp_f10 < load_float(rdram, D_8009A7C4)) {
        var_f2_2 = load_float(rdram, D_8009A7C4);
    }
    const float temp_f12 = temp_f0_3 / var_f2_2;
    const float sp4C = temp_f12;
    if (temp_f12 > 0.0f) {
        var_f2_3 = temp_f12;
    } else {
        var_f2_3 = -temp_f12;
    }
    if (var_f2_3 < 3.0f) {
        var_f14 = (1.0f - var_f2_3 * load_float(rdram, D_8009A7C8) + temp_f12 * temp_f12 * load_float(rdram, D_8009A7C8) * load_float(rdram, D_8009A7CC)) * temp_f12;
    } else {
        var_f14 = 1.0f;
    }
    if (arg3 & 1) {
        const int32_t temp_v0 = MEM_W(0, D_8007E764) + (arg3 >> 1) * 4;
        store_float(rdram, temp_v0, 0x354, load_float(rdram, temp_v0, 0x354) + var_f14);
    } else {
        store_float(rdram, MEM_W(0, D_8007E764) + (arg3 >> 1) * 4, 0x354, var_f14);
    }
    store_float(rdram, MEM_W(0, D_8007E764) + sp20, 0x35c, sp18);
    if (load_float(rdram, D_8009A7D0) < temp_f12) {
        var_f16 = 1.0f;
    } else {
        if (sp50 < load_float(rdram, D_8009A7C4)) {
            var_f2_4 = load_float(rdram, D_8009A7C4);
        } else {
            var_f2_4 = sp50;
        }
        const float sp2C = var_f2_4;
        sp3C = var_f14;
        const float temp_f12_2 = sp54 / var_f2_4;
        const float result2 = frame.call_float(func_80071410, sp4C * 0.5f);
        var_f16 = (1.0f + temp_f12_2 - result2 * (1.0f - temp_f12_2)) * 0.5f;
    }
    sp3C = var_f14;
    float sp38 = var_f16;
    const float temp_f0_4 = var_f16 * sp68;
    const float temp_f12_3 = sp5C * sp5C + temp_f0_4 * temp_f0_4;
    sp20 = TRUNC_W_S(temp_f12_3);
    const float result3 = frame.call_float(func_80070720, temp_f12_3);
    if (result3 < load_float(rdram, D_8009A7D8)) {
        var_f2_5 = load_float(rdram, D_8009A7D8);
    } else {
        sp3C = var_f14;
        sp38 = var_f16;
        var_f2_5 = frame.call_float(func_80070720, temp_f12_3);
    }
    const float temp_f12_4 = sp18 / var_f2_5;
    int32_t var_v0 = -1;
    store_float(rdram, arg0, 0, sp5C * var_f14 * temp_f12_4);
    if (load_float(rdram, sp1C) > 0.0f) {
        var_v0 = 1;
    }
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * float(var_v0));
    store_float(rdram, arg1, 0, -var_f16 * sp68 * var_f14 * temp_f12_4);
}

extern "C" void func_80018C28(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    float var_f2 = 0;
    const float temp_f0 = 2.0f * load_float(rdram, arg0, 0x2c) + load_float(rdram, D_800B1AC4);
    if (temp_f0 > 0.0f) {
        var_f2 = temp_f0;
    } else {
        var_f2 = -temp_f0;
    }
    const float temp_f12 = load_float(rdram, MEM_W(0, D_8007E764), 0x22c) * (var_f2 * temp_f0);
    store_float(rdram, arg1, 0x1c, load_float(rdram, arg1, 0x1c) - temp_f12);
    store_float(rdram, arg1, 0x2c, load_float(rdram, arg1, 0x2c) - 2.0f * temp_f12);
}

extern "C" void func_80018C94(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float temp_f0 = load_float(rdram, S32(D_800B1AC0), 4) * load_float(rdram, S32(D_800B1AC0), 4) * load_float(rdram, D_8009A7DC) + load_float(rdram, S32(D_800B1AC0)) * load_float(rdram, S32(D_800B1AC0));
    const float temp_f14 = 2.0f * (load_float(rdram, MEM_W(0, D_8007E764), 0x230) * temp_f0 * 0.5f) * load_float(rdram, D_8009A7E0);
    const float temp_f4 = load_float(rdram, MEM_W(0, D_8007E764), 0x234) * temp_f0 * 0.5f;
    const float sp0 = temp_f4;
    const float temp_f18 = 2.0f * temp_f4 * load_float(rdram, D_8009A7E4);
    store_float(rdram, arg0, 0x20, load_float(rdram, arg0, 0x20) - (temp_f14 + temp_f18));
    store_float(rdram, arg0, 0x28, load_float(rdram, arg0, 0x28) + (2.0f * temp_f14 + -2.0f * temp_f18));
}

extern "C" void func_80018D54(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    float var_f12 = 0, var_f12_2 = 0, var_f12_3 = 0, var_f12_4 = 0;
    const float temp_f0 = (0.0f + load_float(rdram, S32(D_8007E788) + MEM_BU(9, MEM_W(0x28c, MEM_W(0, D_8007E764))) * 4) + load_float(rdram, S32(D_8007E788) + MEM_BU(9, MEM_W(0x290, MEM_W(0, D_8007E764))) * 4) + load_float(rdram, S32(D_8007E788) + MEM_BU(9, MEM_W(0x294, MEM_W(0, D_8007E764))) * 4) + load_float(rdram, S32(D_8007E788) + MEM_BU(9, MEM_W(0x298, MEM_W(0, D_8007E764))) * 4)) * 0.25f;
    if (load_float(rdram, S32(D_800B1AC0)) > 0.0f) {
        var_f12 = load_float(rdram, S32(D_800B1AC0));
    } else {
        var_f12 = -load_float(rdram, S32(D_800B1AC0));
    }
    store_float(rdram, arg0, 0x18, load_float(rdram, arg0, 0x18) - load_float(rdram, S32(D_800B1AC0)) * var_f12 * load_float(rdram, MEM_W(0, D_8007E764), 0x238) * temp_f0);
    if (load_float(rdram, S32(D_800B1AC0), 4) > 0.0f) {
        var_f12_2 = load_float(rdram, S32(D_800B1AC0), 4);
    } else {
        var_f12_2 = -load_float(rdram, S32(D_800B1AC0), 4);
    }
    store_float(rdram, arg0, 0x1c, load_float(rdram, arg0, 0x1c) - load_float(rdram, S32(D_800B1AC0), 4) * var_f12_2 * load_float(rdram, MEM_W(0, D_8007E764), 0x238) * temp_f0);
    if (load_float(rdram, S32(D_800B1AC0), 8) > 0.0f) {
        var_f12_3 = load_float(rdram, S32(D_800B1AC0), 8);
    } else {
        var_f12_3 = -load_float(rdram, S32(D_800B1AC0), 8);
    }
    store_float(rdram, arg0, 0x20, load_float(rdram, arg0, 0x20) - load_float(rdram, S32(D_800B1AC0), 8) * var_f12_3 * load_float(rdram, MEM_W(0, D_8007E764), 0x238) * temp_f0);
    if (load_float(rdram, S32(D_800B1AC0)) > 0.0f) {
        var_f12_4 = load_float(rdram, S32(D_800B1AC0));
    } else {
        var_f12_4 = -load_float(rdram, S32(D_800B1AC0));
    }
    if (var_f12_4 > 1.0f) {
        store_float(rdram, arg0, 0x18, load_float(rdram, arg0, 0x18) - 120.0f);
    }
}

extern "C" void func_80018EF0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    store_float(rdram, D_800B1AF4, 0, frame.call_float(func_80017770, load_float(rdram, arg0, 0x10)));
    store_float(rdram, D_800B1AF0, 0, frame.call_float(func_80017794, load_float(rdram, arg0, 0x10)));
    store_float(rdram, D_800B1AFC, 0, frame.call_float(func_80017770, load_float(rdram, arg0, 0xc)));
    store_float(rdram, D_800B1AF8, 0, frame.call_float(func_80017794, load_float(rdram, arg0, 0xc)));
    store_float(rdram, D_800B1B04, 0, frame.call_float(func_80071250, load_float(rdram, arg0, 0x14)));
    store_float(rdram, D_800B1B00, 0, frame.call_float(func_80071410, load_float(rdram, arg0, 0x14)));
}

extern "C" void func_80018F74(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0xf0);
    float var_f0 = 0;
    int32_t var_v0 = 0;
    MEM_W(0, frame.local(0xE8)) = arg2 + 0x18;
    frame.call(func_80018EF0, arg1);
    frame.call(func_80019BC4, MEM_W(0, D_8007E764) + 0x188, arg1);
    store_float(rdram, arg2, 0, load_float(rdram, arg1, 0x18));
    store_float(rdram, arg2, 4, load_float(rdram, arg1, 0x1c));
    store_float(rdram, arg2, 8, load_float(rdram, arg1, 0x20));
    frame.call(func_80019D98, D_800B1AC0, arg1 + 0x18, MEM_W(0, D_8007E764) + 0x188);
    const float temp_f0 = 1.0f / ((load_float(rdram, D_800B1AFC) * load_float(rdram, D_800B1AFC) + load_float(rdram, D_800B1AF8)) * load_float(rdram, D_800B1AF0));
    store_float(rdram, arg2, 0xc, load_float(rdram, arg1, 0x24) + load_float(rdram, D_800B1AF4) * (load_float(rdram, arg1, 0x2c) + load_float(rdram, D_800B1AFC) * load_float(rdram, arg1, 0x28)) * temp_f0);
    store_float(rdram, arg2, 0x10, (load_float(rdram, D_800B1AF0) * load_float(rdram, D_800B1AF8) * load_float(rdram, arg1, 0x28) - load_float(rdram, arg1, 0x2c) * (load_float(rdram, D_800B1AFC) * load_float(rdram, D_800B1AF0))) * temp_f0);
    store_float(rdram, arg2, 0x14, (load_float(rdram, arg1, 0x28) * load_float(rdram, D_800B1AFC) + load_float(rdram, arg1, 0x2c)) * temp_f0);
    frame.call(func_80018228, arg1);
    int32_t var_s0 = 0;
    int32_t var_a0 = MEM_W(0, frame.local(0xE8));
    do {
        ++var_s0;
        store_float(rdram, var_a0, 0, 0.0f);
        var_a0 += 4;
    } while (var_s0 < 6);
    MEM_W(0, frame.local(0xE8)) = var_a0 - 0x18;
    int32_t var_s0_2 = 0;
    int32_t var_s1 = S32(frame.local(0xCC));
    do {
        store_float(rdram, var_s1, 0, frame.call_float(func_80017F80, MEM_W(0, frame.local(0xE8)), var_s0_2));
        const float temp_f0_2 = frame.call_float(func_80017ECC, arg1, MEM_W(0, frame.local(0xE8)), var_s0_2);
        ++var_s0_2;
        const float temp_f4 = load_float(rdram, var_s1) + temp_f0_2;
        var_s1 += 4;
        store_float(rdram, var_s1, -4, temp_f4);
    } while (var_s0_2 < 4);
    frame.call(func_80018C94, arg2);
    frame.call(func_80018C28, arg1, arg2);
    frame.call(func_80018D54, arg2);
    int32_t var_s6 = S32(D_800B1AE0);
    int32_t var_s5 = S32(D_800B1AD0);
    int32_t var_s0_3 = 0;
    int32_t var_s4 = 0;
    int32_t var_s1_2 = S32(frame.local(0xCC));
    int32_t var_s2 = S32(frame.local(0xBC));
    int32_t var_s3 = S32(frame.local(0xAC));
    int32_t var_s7 = S32(frame.local(0x9C));
    do {
        frame.call(func_80018650, var_s5, var_s6, arg1, var_s0_3);
        if (var_s0_3 < 2) {
            var_v0 = MEM_W(0, D_8007E764);
            var_f0 = load_float(rdram, var_v0, 0x340);
        } else {
            var_v0 = MEM_W(0, D_8007E764);
            var_f0 = load_float(rdram, var_v0, 0x344);
        }
        frame.call(func_800187FC, var_s2, var_s3, var_s7, var_s0_3, load_float(rdram, var_s1_2), arg1, var_f0 * load_float(rdram, S32(D_8007E7A0) + MEM_BU(9, MEM_W(0x28c, var_v0 + var_s4)) * 4));
        frame.call(func_80018080, MEM_W(0, frame.local(0xE8)), load_float(rdram, var_s2), load_float(rdram, var_s3), var_s0_3);
        ++var_s0_3;
        var_s4 += 4;
        var_s1_2 += 4;
        var_s5 += 4;
        var_s6 += 4;
        var_s2 += 4;
        var_s3 += 4;
        var_s7 += 4;
    } while (var_s0_3 < 4);
    int32_t var_s0_4 = 0;
    int32_t var_s2_2 = S32(frame.local(0xBC));
    int32_t var_s1_3 = arg2;
    do {
        store_float(rdram, var_s1_3, 0x30, frame.call_float(func_80018438, arg1, var_s0_4, load_float(rdram, var_s2_2)));
        ++var_s0_4;
        var_s2_2 += 4;
        var_s1_3 += 4;
    } while (var_s0_4 != 4);
    frame.call(func_8001A140, MEM_W(0, frame.local(0xE8)), MEM_W(0x140, MEM_W(0, D_8007E764)));
    frame.call(func_80019D10, S32(frame.local(0xDC)), MEM_W(0, frame.local(0xE8)), MEM_W(0, D_8007E764) + 0x188);
    const int32_t temp_t3 = MEM_W(0, frame.local(0xE8));
    store_float(rdram, temp_t3, 0, load_float(rdram, frame.local(0xDC)));
    store_float(rdram, temp_t3, 4, load_float(rdram, frame.local(0xE0)));
    const float temp_f10 = load_float(rdram, frame.local(0xE4));
    store_float(rdram, temp_t3, 8, temp_f10);
    store_float(rdram, temp_t3, 8, temp_f10 + load_float(rdram, D_8009A7E8));
    const float temp_f2 = load_float(rdram, arg1, 0x18);
    const float temp_f12 = load_float(rdram, arg1, 0x1c);
    const float temp_f14 = load_float(rdram, arg1, 0x20);
    const float temp_f16 = load_float(rdram, arg1, 0x24);
    const float temp_f8 = temp_f2 * temp_f2 + temp_f12 * temp_f12;
    const float temp_f6 = temp_f14 * temp_f14;
    store_float(rdram, frame.local(0x70), 0, load_float(rdram, arg1, 0x28));
    const float temp_f18 = load_float(rdram, arg1, 0x2c);
    if (temp_f6 + temp_f8 + (temp_f16 * temp_f16 + load_float(rdram, frame.local(0x70)) * load_float(rdram, frame.local(0x70)) + temp_f18 * temp_f18) < 1.0f && MEM_W(0, D_8007E760) == 0 && load_float(rdram, MEM_W(0, D_8007E764), 0x214) < 10.0f) {
        const float temp_f0_3 = frame.call_float(func_8001A090, MEM_W(0, D_8007E764) + 0x198, arg2);
        frame.call(func_8001A148, S32(frame.local(0x7C)), MEM_W(0, D_8007E764) + 0x198, temp_f0_3);
        frame.call(func_8001A0C0, arg2, S32(frame.local(0x7C)));
        const float temp_f0_4 = frame.call_float(func_8001A090, MEM_W(0, D_8007E764) + 0x198, MEM_W(0, frame.local(0xE8)));
        frame.call(func_8001A148, S32(frame.local(0x7C)), MEM_W(0, D_8007E764) + 0x198, temp_f0_4);
        frame.call(func_8001A0C0, MEM_W(0, frame.local(0xE8)), S32(frame.local(0x7C)));
        store_float(rdram, MEM_W(0, frame.local(0xE8)), 0x14, 0.0f);
        store_float(rdram, arg2, 0x14, 0.0f);
    }
    frame.call(func_80019D10, S32(frame.local(0xDC)), MEM_W(0, frame.local(0xE8)) + 0xC, MEM_W(0, D_8007E764) + 0x144);
    const int32_t temp_t7 = MEM_W(0, frame.local(0xE8));
    store_float(rdram, temp_t7, 0xc, load_float(rdram, frame.local(0xDC)));
    store_float(rdram, temp_t7, 0x10, load_float(rdram, frame.local(0xE0)));
    store_float(rdram, temp_t7, 0x14, load_float(rdram, frame.local(0xE4)));
}

extern "C" void func_80019450(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    const int32_t temp_s0 = arg0 + 0xBA4;
    frame.call(func_80018EF0, temp_s0);
    frame.call(func_8001A0C8, S32(frame.local(0x34)), arg0 + 0x3D0, temp_s0);
    store_float(rdram, S32(frame.local(0x34)), 0xc, 0.0f);
    frame.call(func_8001A2AC, S32(frame.local(0x34)));
    frame.call(func_8001A140, S32(frame.local(0x34)), 0x3DCCCCCD);
    do {
        frame.call(func_8001A000, temp_s0, S32(frame.local(0x34)));
        frame.call(func_80019BC4, temp_s0 + 0x188, temp_s0);
    } while (S32(frame.call(func_8001BF84, temp_s0, temp_s0)) != 0);
}

extern "C" void func_800194F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x170);
    float temp_f30 = 0, temp_f4 = 0, var_f0 = 0, var_f0_2 = 0, var_f0_3 = 0, var_f0_4 = 0, var_f0_5 = 0, var_f0_6 = 0, var_f0_7 = 0, var_f12 = 0, var_f16 = 0, var_f16_2 = 0, var_f18 = 0, var_f18_2 = 0, var_f20 = 0, var_f22 = 0, var_f22_2 = 0, var_f24 = 0, var_f2 = 0;
    int32_t temp_cond = 0, temp_s6 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0, var_s0 = 0, var_s7 = 0, var_t7 = 0, var_v0 = 0, var_v0_2 = 0, var_v0_3 = 0, var_v0_4 = 0, var_v0_5 = 0, var_v0_6 = 0, var_v1 = 0;
    var_t7 = 0;
    temp_s6 = arg0 + 0xBA4;
    if (load_float(rdram, arg0, 0xf14) != 0.0f) {
        var_t7 = 1;
    }
    MEM_W(0, D_8007E760) = var_t7;
    MEM_W(0, D_8007E764) = temp_s6;
    var_s7 = 0;
    if (load_float(rdram, D_8009A7EC) < load_float(rdram, D_8007E768)) {
        temp_f30 = load_float(rdram, D_8009A7F0);
        store_float(rdram, frame.local(0xA0), 0, load_float(rdram, D_8007E768));
        do {
            frame.call(func_80018F74, 0.0f, MEM_W(0, D_8007E764), S32(frame.local(0xAC)));
            var_f22 = load_float(rdram, frame.local(0xA0));
            frame.call(func_80017DEC, MEM_W(0, D_8007E764), S32(frame.local(0xAC)), 0.0f, var_f22, S32(frame.local(0x12C)), S32(0x80018f74));
            frame.call(func_80018EF0, S32(frame.local(0x12C)));
            frame.call(func_80019BC4, MEM_W(0, D_8007E764) + 0x188, S32(frame.local(0x12C)));
            temp_v0 = frame.call(func_8001BF84, temp_s6, S32(frame.local(0x12C)));
            temp_v1 = temp_v0;
            if (temp_v0 != 0) {
                MEM_W(0, D_8007E760) = 1;
                var_f20 = load_float(rdram, frame.local(0xA0)) * 0.5f;
                var_f24 = 0.0f;
                MEM_W(0, frame.local(0xA8)) = temp_v1;
                frame.call(func_80019EC4, S32(frame.local(0xEC)), MEM_W(0, D_8007E764), 0x40);
                var_s0 = MEM_W(0, frame.local(0xA8));
                var_f22_2 = var_f20;
                if (temp_f30 < var_f20) {
                    do {
                        var_f20 *= 0.5f;
                        frame.call(func_80017DEC, MEM_W(0, D_8007E764), S32(frame.local(0xAC)), 0.0f, var_f22_2, S32(frame.local(0x12C)), S32(0x80018f74));
                        frame.call(func_80018EF0, S32(frame.local(0x12C)));
                        frame.call(func_80019BC4, MEM_W(0, D_8007E764) + 0x188, S32(frame.local(0x12C)));
                        temp_v0_2 = frame.call(func_8001BF84, temp_s6, S32(frame.local(0x12C)));
                        if (temp_v0_2 != 0) {
                            var_f22_2 -= var_f20;
                            var_s0 = temp_v0_2;
                        } else {
                            frame.call(func_80019EC4, S32(frame.local(0xEC)), S32(frame.local(0x12C)), 0x40);
                            var_f24 = var_f22_2;
                            var_f22_2 += var_f20;
                        }
                    } while (temp_f30 < var_f20);
                }
                frame.call(func_80018EF0, S32(frame.local(0xEC)));
                frame.call(func_80019BC4, MEM_W(0, D_8007E764) + 0x188, S32(frame.local(0xEC)));
                if (MEM_W(0x28, var_s0) == 0) {
                    frame.call(func_8001ADA0, var_s0, temp_s6, S32(frame.local(0xEC)));
                }
                frame.call(func_8001B5D0, var_s0, temp_s6, S32(frame.local(0xEC)));
                var_f22 = var_f24;
                frame.call(func_80019EC4, temp_s6, S32(frame.local(0xEC)), 0x40);
                frame.call(func_80019EC4, S32(frame.local(0x12C)), S32(frame.local(0xEC)), 0x40);
                ++var_s7;
            }
            if (var_s7 >= 0xB) {
                frame.call(func_8006F63C, D_8009A720);
                frame.call(func_80019450, arg0);
                frame.call(func_8006F63C, D_8009A73C);
                frame.call(func_80019BC4, temp_s6 + 0x188, temp_s6);
                frame.call(func_80019EC4, S32(frame.local(0x12C)), temp_s6, 0x40);
            }
            temp_f4 = load_float(rdram, frame.local(0xA0)) - var_f22;
            temp_cond = load_float(rdram, D_8009A7F4) < temp_f4;
            store_float(rdram, frame.local(0xA0), 0, temp_f4);
        } while (temp_cond);
    }
    if (load_float(rdram, D_8009A7F8) < load_float(rdram, frame.local(0x140))) {
        var_f0 = load_float(rdram, frame.local(0x140)) - load_float(rdram, D_8009A7F8);
        goto block_21;
    }
    if (load_float(rdram, frame.local(0x140)) < 0.0f) {
        var_f0 = load_float(rdram, frame.local(0x140)) + load_float(rdram, D_8009A7F8);
block_21:;
        store_float(rdram, frame.local(0x140), 0, var_f0);
    }
    var_f2 = load_float(rdram, frame.local(0x138));
    var_v1 = 0;
    if (load_float(rdram, D_8009A7FC) < var_f2) {
        var_f16 = load_float(rdram, frame.local(0x150));
        var_f2 = load_float(rdram, D_8009A7FC);
        var_v1 = 1;
        if (var_f16 > 0.0f) {
            var_f16 = 0.0f;
        }
        store_float(rdram, frame.local(0x150), 0, var_f16);
    }
    var_f12 = load_float(rdram, frame.local(0x13C));
    var_f16_2 = load_float(rdram, frame.local(0x150));
    if (load_float(rdram, D_8009A7FC) < var_f12) {
        var_f18 = load_float(rdram, frame.local(0x154));
        var_f12 = load_float(rdram, D_8009A7FC);
        var_v1 = 1;
        if (var_f18 > 0.0f) {
            var_f18 = 0.0f;
        }
        store_float(rdram, frame.local(0x154), 0, var_f18);
    }
    var_f18_2 = load_float(rdram, frame.local(0x154));
    store_float(rdram, frame.local(0x138), 0, var_f2);
    if (var_f2 < load_float(rdram, D_8009A800)) {
        var_v1 = 1;
        store_float(rdram, frame.local(0x138), 0, load_float(rdram, D_8009A800));
        if (var_f16_2 < 0.0f) {
            var_f16_2 = 0.0f;
        }
    }
    store_float(rdram, frame.local(0x13C), 0, var_f12);
    if (var_f12 < load_float(rdram, D_8009A800)) {
        var_v1 = 1;
        store_float(rdram, frame.local(0x13C), 0, load_float(rdram, D_8009A800));
        if (var_f18_2 < 0.0f) {
            var_f18_2 = 0.0f;
        }
    }
    if (load_float(rdram, frame.local(0x144)) > 0.0f) {
        var_f0_2 = load_float(rdram, frame.local(0x144));
    } else {
        var_f0_2 = -load_float(rdram, frame.local(0x144));
    }
    if (var_f0_2 > 150.0f) {
        var_v0 = -1;
        if (load_float(rdram, frame.local(0x144)) > 0.0f) {
            var_v0 = 1;
        }
        store_float(rdram, frame.local(0x144), 0, float(var_v0 * 0x96));
    }
    if (load_float(rdram, frame.local(0x148)) > 0.0f) {
        var_f0_3 = load_float(rdram, frame.local(0x148));
    } else {
        var_f0_3 = -load_float(rdram, frame.local(0x148));
    }
    if (var_f0_3 > 150.0f) {
        var_v0_2 = -1;
        if (load_float(rdram, frame.local(0x148)) > 0.0f) {
            var_v0_2 = 1;
        }
        store_float(rdram, frame.local(0x148), 0, float(var_v0_2 * 0x96));
    }
    if (load_float(rdram, frame.local(0x14C)) > 0.0f) {
        var_f0_4 = load_float(rdram, frame.local(0x14C));
    } else {
        var_f0_4 = -load_float(rdram, frame.local(0x14C));
    }
    if (var_f0_4 > 150.0f) {
        var_v0_3 = -1;
        if (load_float(rdram, frame.local(0x14C)) > 0.0f) {
            var_v0_3 = 1;
        }
        store_float(rdram, frame.local(0x14C), 0, float(var_v0_3 * 0x96));
    }
    if (var_f16_2 > 0.0f) {
        var_f0_5 = var_f16_2;
    } else {
        var_f0_5 = -var_f16_2;
    }
    store_float(rdram, frame.local(0x150), 0, var_f16_2);
    if (var_f0_5 > 30.0f) {
        var_v0_4 = -1;
        if (var_f16_2 > 0.0f) {
            var_v0_4 = 1;
        }
        store_float(rdram, frame.local(0x150), 0, float(var_v0_4 * 0x1E));
    }
    if (var_f18_2 > 0.0f) {
        var_f0_6 = var_f18_2;
    } else {
        var_f0_6 = -var_f18_2;
    }
    store_float(rdram, frame.local(0x154), 0, var_f18_2);
    if (var_f0_6 > 30.0f) {
        var_v0_5 = -1;
        if (var_f18_2 > 0.0f) {
            var_v0_5 = 1;
        }
        store_float(rdram, frame.local(0x154), 0, float(var_v0_5 * 0x1E));
    }
    if (load_float(rdram, frame.local(0x158)) > 0.0f) {
        var_f0_7 = load_float(rdram, frame.local(0x158));
    } else {
        var_f0_7 = -load_float(rdram, frame.local(0x158));
    }
    if (var_f0_7 > 30.0f) {
        var_v0_6 = -1;
        if (load_float(rdram, frame.local(0x158)) > 0.0f) {
            var_v0_6 = 1;
        }
        store_float(rdram, frame.local(0x158), 0, float(var_v0_6 * 0x1E));
    }
    if (var_v1 != 0 && S32(frame.call(func_8001BF84, temp_s6, temp_s6)) != 0) {
        frame.call(func_8006F63C, D_8009A750);
        frame.call(func_80019450, arg0);
        frame.call(func_8006F63C, D_8009A770);
        frame.call(func_80019BC4, temp_s6 + 0x188, temp_s6);
    }
    frame.call(func_80019EC4, MEM_W(0, D_8007E764), S32(frame.local(0x12C)), 0x40);
    frame.call(func_8001E1EC, temp_s6);
}

extern "C" void func_80019BC4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f0 = load_float(rdram, D_800B1B04) * load_float(rdram, D_800B1AF4);
    const float temp_f2 = load_float(rdram, D_800B1B00) * load_float(rdram, D_800B1AF8);
    store_float(rdram, arg0, 0, load_float(rdram, D_800B1B00) * load_float(rdram, D_800B1AF0));
    store_float(rdram, arg0, 0x10, load_float(rdram, D_800B1AFC) * load_float(rdram, D_800B1B00) * load_float(rdram, D_800B1AF4) - load_float(rdram, D_800B1AF8) * load_float(rdram, D_800B1B04));
    store_float(rdram, arg0, 0x20, temp_f2 * load_float(rdram, D_800B1AF4) + load_float(rdram, D_800B1AFC) * load_float(rdram, D_800B1B04));
    store_float(rdram, arg0, 0x30, load_float(rdram, arg1));
    store_float(rdram, arg0, 4, load_float(rdram, D_800B1B04) * load_float(rdram, D_800B1AF0));
    store_float(rdram, arg0, 0x14, temp_f0 * load_float(rdram, D_800B1AFC) + temp_f2);
    store_float(rdram, arg0, 0x24, temp_f0 * load_float(rdram, D_800B1AF8) - load_float(rdram, D_800B1AFC) * load_float(rdram, D_800B1B00));
    store_float(rdram, arg0, 0x34, load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 8, -load_float(rdram, D_800B1AF4));
    store_float(rdram, arg0, 0x18, load_float(rdram, D_800B1AFC) * load_float(rdram, D_800B1AF0));
    store_float(rdram, arg0, 0x28, load_float(rdram, D_800B1AF8) * load_float(rdram, D_800B1AF0));
    store_float(rdram, arg0, 0xc, 0.0f);
    store_float(rdram, arg0, 0x1c, 0.0f);
    store_float(rdram, arg0, 0x2c, 0.0f);
    store_float(rdram, arg0, 0x3c, 1.0f);
    store_float(rdram, arg0, 0x38, load_float(rdram, arg1, 8));
}

extern "C" void func_80019D10(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f0 = load_float(rdram, arg1);
    const float temp_f2 = load_float(rdram, arg1, 4);
    const float temp_f12 = load_float(rdram, arg1, 8);
    store_float(rdram, arg0, 0, load_float(rdram, arg2, 0x20) * temp_f12 + (temp_f0 * load_float(rdram, arg2) + temp_f2 * load_float(rdram, arg2, 0x10)));
    store_float(rdram, arg0, 4, load_float(rdram, arg2, 0x24) * temp_f12 + (temp_f0 * load_float(rdram, arg2, 4) + temp_f2 * load_float(rdram, arg2, 0x14)));
    store_float(rdram, arg0, 8, load_float(rdram, arg2, 0x28) * temp_f12 + (temp_f0 * load_float(rdram, arg2, 8) + temp_f2 * load_float(rdram, arg2, 0x18)));
}

extern "C" void func_80019D98(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f0 = load_float(rdram, arg1);
    const float temp_f2 = load_float(rdram, arg1, 4);
    const float temp_f12 = load_float(rdram, arg1, 8);
    store_float(rdram, arg0, 0, load_float(rdram, arg2, 8) * temp_f12 + (temp_f0 * load_float(rdram, arg2) + temp_f2 * load_float(rdram, arg2, 4)));
    store_float(rdram, arg0, 4, load_float(rdram, arg2, 0x18) * temp_f12 + (temp_f0 * load_float(rdram, arg2, 0x10) + temp_f2 * load_float(rdram, arg2, 0x14)));
    store_float(rdram, arg0, 8, load_float(rdram, arg2, 0x28) * temp_f12 + (temp_f0 * load_float(rdram, arg2, 0x20) + temp_f2 * load_float(rdram, arg2, 0x24)));
}

extern "C" void func_80019E20(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_a3_2 = 0, temp_t0 = 0, temp_t0_2 = 0, temp_t1 = 0, temp_t1_2 = 0, var_a0 = 0, var_t0 = 0;
    int64_t temp_a1 = 0, temp_a1_2 = 0, temp_a1_3 = 0, var_a1 = 0;
    uint32_t temp_a3 = 0, var_a2 = 0;
    var_a0 = arg0;
    var_a1 = 0;
    var_t0 = ((var_a0 + 0xF) >> 4) * 0x10;
    temp_t1 = var_a0 + arg1;
    if (temp_t1 < var_t0) {
        var_t0 = temp_t1;
    }
    temp_t1_2 = var_t0 - var_a0;
    var_a2 = arg1 - temp_t1_2;
loop_4:;
    if (var_a0 != var_t0) {
        MEM_B(0, var_a0) = 0;
        ++var_a0;
        goto loop_4;
    }
    temp_a3 = var_a2 >> 4;
    temp_a3_2 = temp_a3 * 0x10;
    if (temp_a3 != 0) {
        temp_a1 = 0 & 0xFF;
        temp_a1_2 = temp_a1 | (temp_a1 << 8);
        temp_a1_3 = temp_a1_2 | (temp_a1_2 << 0x10);
        var_a1 = temp_a1_3 | (temp_a1_3 << 0x20);
        var_a2 = (arg1 - temp_t1_2) % 16;
        temp_t0 = var_a0 + temp_a3_2;
loop_10:;
        if (var_a0 != temp_t0) {
            SD(var_a1, 0, var_a0);
            SD(var_a1, 8, var_a0);
            var_a0 += 0x10;
            goto loop_10;
        }
    }
    temp_t0_2 = var_a0 + var_a2;
loop_15:;
    if (var_a0 != temp_t0_2) {
        MEM_B(0, var_a0) = int8_t(var_a1);
        ++var_a0;
        goto loop_15;
    }
}

extern "C" void func_80019F60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, arg0) = MEM_W(0, arg1);
    MEM_W(4, arg0) = MEM_W(4, arg1);
    MEM_W(8, arg0) = MEM_W(8, arg1);
}

extern "C" void func_80019F80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    MEM_W(0, arg0) = arg1;
    MEM_W(4, arg0) = arg2;
    MEM_W(8, arg0) = arg3;
}

extern "C" void func_80019F90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    store_float(rdram, arg0, 0, -load_float(rdram, arg0));
    store_float(rdram, arg0, 4, -load_float(rdram, arg0, 4));
    store_float(rdram, arg0, 8, -load_float(rdram, arg0, 8));
}

extern "C" void func_80019F94(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, -load_float(rdram, arg1));
    store_float(rdram, arg0, 4, -load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 8, -load_float(rdram, arg1, 8));
}

extern "C" void func_80019FCC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float temp_f4 = load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg0, 4);
    const float temp_f8 = load_float(rdram, arg0, 8);
    ctx->f0.fl = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
}

extern "C" void func_8001A000(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) + load_float(rdram, arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) + load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) + load_float(rdram, arg1, 8));
}

extern "C" void func_8001A008(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) + load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) + load_float(rdram, arg2, 4));
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) + load_float(rdram, arg2, 8));
}

extern "C" void func_8001A040(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) + load_float(rdram, arg1) * std::bit_cast<float>(arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) + load_float(rdram, arg1, 4) * std::bit_cast<float>(arg2));
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) + load_float(rdram, arg1, 8) * std::bit_cast<float>(arg2));
}

extern "C" void func_8001A04C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    store_float(rdram, arg0, 0, load_float(rdram, arg1) + load_float(rdram, arg2) * arg3);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) + load_float(rdram, arg2, 4) * arg3);
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) + load_float(rdram, arg2, 8) * arg3);
}

extern "C" void func_8001A090(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->f0.fl = load_float(rdram, arg0) * load_float(rdram, arg1) + load_float(rdram, arg0, 4) * load_float(rdram, arg1, 4) + load_float(rdram, arg0, 8) * load_float(rdram, arg1, 8);
}

extern "C" void func_8001A0C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) - load_float(rdram, arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) - load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) - load_float(rdram, arg1, 8));
}

extern "C" void func_8001A0C8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) - load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) - load_float(rdram, arg2, 4));
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) - load_float(rdram, arg2, 8));
}

extern "C" void func_8001A100(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f10 = 1.0f / std::bit_cast<float>(arg1);
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * temp_f10);
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) * temp_f10);
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) * temp_f10);
}

extern "C" void func_8001A108(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float temp_f10 = 1.0f / arg2;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) * temp_f10);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) * temp_f10);
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) * temp_f10);
}

extern "C" void func_8001A140(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * std::bit_cast<float>(arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) * std::bit_cast<float>(arg1));
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) * std::bit_cast<float>(arg1));
}

extern "C" void func_8001A148(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    store_float(rdram, arg0, 0, load_float(rdram, arg1) * arg2);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) * arg2);
    store_float(rdram, arg0, 8, load_float(rdram, arg1, 8) * arg2);
}

extern "C" void func_8001A174(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f6 = load_float(rdram, arg1, 4);
    const float temp_f8 = load_float(rdram, arg1, 8);
    const float temp_f16 = load_float(rdram, arg2, 4);
    const float temp_f18 = load_float(rdram, arg2, 8);
    const float temp_f4 = load_float(rdram, arg1);
    const float temp_f10 = load_float(rdram, arg2);
    store_float(rdram, arg0, 0, temp_f6 * temp_f18 - temp_f8 * temp_f16);
    store_float(rdram, arg0, 4, temp_f8 * temp_f10 - temp_f4 * temp_f18);
    store_float(rdram, arg0, 8, temp_f4 * temp_f16 - temp_f6 * temp_f10);
}

extern "C" void func_8001A1C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f10 = load_float(rdram, arg2);
    const float temp_f16 = load_float(rdram, arg2, 4);
    const float temp_f18 = load_float(rdram, arg2, 8);
    store_float(rdram, arg0, 0, (load_float(rdram, arg1) - temp_f10) * 0.5f + temp_f10);
    store_float(rdram, arg0, 4, (load_float(rdram, arg1, 4) - temp_f16) * 0.5f + temp_f16);
    store_float(rdram, arg0, 8, (load_float(rdram, arg1, 8) - temp_f18) * 0.5f + temp_f18);
}

extern "C" void func_8001A1C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const float temp_f10 = load_float(rdram, arg2);
    const float temp_f16 = load_float(rdram, arg2, 4);
    const float temp_f18 = load_float(rdram, arg2, 8);
    store_float(rdram, arg0, 0, (load_float(rdram, arg1) - temp_f10) * arg3 + temp_f10);
    store_float(rdram, arg0, 4, (load_float(rdram, arg1, 4) - temp_f16) * arg3 + temp_f16);
    store_float(rdram, arg0, 8, (load_float(rdram, arg1, 8) - temp_f18) * arg3 + temp_f18);
}

extern "C" void func_8001A22C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = load_float(rdram, arg1) - load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg1, 4) - load_float(rdram, arg0, 4);
    const float temp_f8 = load_float(rdram, arg1, 8) - load_float(rdram, arg0, 8);
    ctx->f0.fl = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
}

extern "C" void func_8001A280(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f4 = load_float(rdram, arg2) - load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg2, 4) - load_float(rdram, arg1, 4);
    const float temp_f8 = load_float(rdram, arg2, 8) - load_float(rdram, arg1, 8);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        store_float(rdram, arg0, 8, temp_f8 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 0.0f);
    store_float(rdram, arg0, 8, 1.0f);
}

extern "C" void func_8001A2AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float temp_f4 = load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg0, 4);
    const float temp_f8 = load_float(rdram, arg0, 8);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        store_float(rdram, arg0, 8, temp_f8 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 0.0f);
    store_float(rdram, arg0, 8, 1.0f);
}

extern "C" void func_8001A2B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg1, 4);
    const float temp_f8 = load_float(rdram, arg1, 8);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6 + temp_f8 * temp_f8;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        store_float(rdram, arg0, 8, temp_f8 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 0.0f);
    store_float(rdram, arg0, 8, 1.0f);
}

extern "C" void func_8001A320(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, arg0) = MEM_W(0, arg1);
    MEM_W(4, arg0) = MEM_W(4, arg1);
}

extern "C" void func_8001A340(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    store_float(rdram, arg0, 0, -load_float(rdram, arg0));
    store_float(rdram, arg0, 4, -load_float(rdram, arg0, 4));
}

extern "C" void func_8001A360(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) + load_float(rdram, arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) + load_float(rdram, arg1, 4));
}

extern "C" void func_8001A368(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) + load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) + load_float(rdram, arg2, 4));
}

extern "C" void func_8001A3AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    store_float(rdram, arg0, 0, load_float(rdram, arg1) + load_float(rdram, arg2) * arg3);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) + load_float(rdram, arg2, 4) * arg3);
}

extern "C" void func_8001A3E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) - load_float(rdram, arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) - load_float(rdram, arg1, 4));
}

extern "C" void func_8001A3E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    store_float(rdram, arg0, 0, load_float(rdram, arg1) - load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) - load_float(rdram, arg2, 4));
}

extern "C" void func_8001A40C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f10 = 1.0f / std::bit_cast<float>(arg1);
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * temp_f10);
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) * temp_f10);
}

extern "C" void func_8001A440(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * std::bit_cast<float>(arg1));
    store_float(rdram, arg0, 4, load_float(rdram, arg0, 4) * std::bit_cast<float>(arg1));
}

extern "C" void func_8001A448(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    store_float(rdram, arg0, 0, load_float(rdram, arg1) * arg2);
    store_float(rdram, arg0, 4, load_float(rdram, arg1, 4) * arg2);
}

extern "C" void func_8001A480(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->f0.fl = load_float(rdram, arg0) * load_float(rdram, arg1) + load_float(rdram, arg0, 4) * load_float(rdram, arg1, 4);
}

extern "C" void func_8001A4A0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->f0.fl = load_float(rdram, arg0) * load_float(rdram, arg1, 4) - load_float(rdram, arg0, 4) * load_float(rdram, arg1);
}

extern "C" void func_8001A4C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f10 = load_float(rdram, arg2);
    const float temp_f16 = load_float(rdram, arg2, 4);
    store_float(rdram, arg0, 0, (load_float(rdram, arg1) - temp_f10) * 0.5f + temp_f10);
    store_float(rdram, arg0, 4, (load_float(rdram, arg1, 4) - temp_f16) * 0.5f + temp_f16);
}

extern "C" void func_8001A4C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const float temp_f10 = load_float(rdram, arg2);
    const float temp_f16 = load_float(rdram, arg2, 4);
    store_float(rdram, arg0, 0, (load_float(rdram, arg1) - temp_f10) * arg3 + temp_f10);
    store_float(rdram, arg0, 4, (load_float(rdram, arg1, 4) - temp_f16) * arg3 + temp_f16);
}

extern "C" void func_8001A500(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f4 = load_float(rdram, arg2) - load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg2, 4) - load_float(rdram, arg1, 4);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 1.0f);
}

extern "C" void func_8001A520(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float temp_f4 = load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg0, 4);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 1.0f);
}

extern "C" void func_8001A524(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg1, 4);
    const float temp_f10 = temp_f4 * temp_f4 + temp_f6 * temp_f6;
    if (temp_f10 != 0.0f) {
        const float temp_f10_2 = 1.0f / std::sqrt(temp_f10);
        store_float(rdram, arg0, 0, temp_f4 * temp_f10_2);
        store_float(rdram, arg0, 4, temp_f6 * temp_f10_2);
        return;
    }
    store_float(rdram, arg0, 0, 0.0f);
    store_float(rdram, arg0, 4, 1.0f);
}

extern "C" void func_8001A5CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float temp_f4 = load_float(rdram, arg0);
    const float temp_f6 = load_float(rdram, arg0, 4);
    ctx->f0.fl = temp_f4 * temp_f4 + temp_f6 * temp_f6;
}

extern "C" void func_8001A5F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = load_float(rdram, arg1);
    store_float(rdram, arg0, 0, -load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 4, temp_f4);
}

extern "C" void func_8001A608(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f4 = -load_float(rdram, arg1);
    store_float(rdram, arg0, 0, load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 4, temp_f4);
}

extern "C" void func_8001A620(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const float temp_f12 = arg0 * 651.8986f + 1.2582912e7f;
    const int32_t temp_t1 = std::bit_cast<int32_t>(temp_f12) & 0x400;
    int32_t var_t0 = std::bit_cast<int32_t>(temp_f12) & 0x3FC;
    if (temp_t1 != 0) {
        var_t0 = temp_t1 - var_t0;
    }
    float var_f0 = load_float(rdram, S32(D_800B0EB0) + var_t0);
    if (std::bit_cast<int32_t>(temp_f12) & 0x800) {
        var_f0 = -var_f0;
    }
    ctx->f0.fl = var_f0;
}

extern "C" void func_8001A674(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const float temp_f12 = arg0 * 651.8986f + 1.2583936e7f;
    const int32_t temp_t1 = std::bit_cast<int32_t>(temp_f12) & 0x400;
    int32_t var_t0 = std::bit_cast<int32_t>(temp_f12) & 0x3FC;
    if (temp_t1 != 0) {
        var_t0 = temp_t1 - var_t0;
    }
    float var_f0 = load_float(rdram, S32(D_800B0EB0) + var_t0);
    if (std::bit_cast<int32_t>(temp_f12) & 0x800) {
        var_f0 = -var_f0;
    }
    ctx->f0.fl = var_f0;
}

extern "C" void func_8001A74C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    store_float(rdram, arg0, 0, float(MEM_W(0, arg1)) * 0.000015258789f);
    store_float(rdram, arg0, 4, float(MEM_W(4, arg1)) * 0.000015258789f);
    store_float(rdram, arg0, 8, float(MEM_W(8, arg1)) * 0.000015258789f);
}

extern "C" void func_8001A79C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    int32_t temp_a2 = 0, var_a0 = 0;
    var_a0 = arg0;
    temp_a2 = var_a0 + 0x20;
loop_1:;
    store_float(rdram, var_a0, 0, load_float(rdram, var_a0) * arg1);
    store_float(rdram, var_a0, 4, load_float(rdram, var_a0, 4) * arg1);
    store_float(rdram, var_a0, 8, load_float(rdram, var_a0, 8) * arg1);
    if (var_a0 != temp_a2) {
        var_a0 += 0x10;
        goto loop_1;
    }
}

extern "C" void func_8001A7D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_t1 = MEM_W(0x10, arg1);
    MEM_W(0x10, arg0) = MEM_W(4, arg1);
    MEM_W(4, arg0) = temp_t1;
    const int32_t temp_t1_2 = MEM_W(0x20, arg1);
    MEM_W(0x20, arg0) = MEM_W(8, arg1);
    MEM_W(8, arg0) = temp_t1_2;
    const int32_t temp_t1_3 = MEM_W(0x24, arg1);
    MEM_W(0x24, arg0) = MEM_W(0x18, arg1);
    MEM_W(0x18, arg0) = temp_t1_3;
    if (arg0 == arg1) {
        return;
    }
    const int32_t temp_t1_4 = MEM_W(0x14, arg1);
    const int32_t temp_t2 = MEM_W(0x28, arg1);
    const int32_t temp_t3 = MEM_W(0x3c, arg1);
    MEM_W(0, arg0) = MEM_W(0, arg1);
    MEM_W(0x14, arg0) = temp_t1_4;
    MEM_W(0x28, arg0) = temp_t2;
    MEM_W(0x3c, arg0) = temp_t3;
    const int32_t temp_t1_5 = MEM_W(0x1c, arg1);
    const int32_t temp_t2_2 = MEM_W(0x2c, arg1);
    MEM_W(0xc, arg0) = MEM_W(0xc, arg1);
    MEM_W(0x1c, arg0) = temp_t1_5;
    MEM_W(0x2c, arg0) = temp_t2_2;
    const int32_t temp_t1_6 = MEM_W(0x34, arg1);
    const int32_t temp_t2_3 = MEM_W(0x38, arg1);
    MEM_W(0x30, arg0) = MEM_W(0x30, arg1);
    MEM_W(0x34, arg0) = temp_t1_6;
    MEM_W(0x38, arg0) = temp_t2_3;
}

extern "C" void func_8001A864(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f6 = load_float(rdram, arg1, 0x20);
    const float temp_f8 = load_float(rdram, arg1);
    store_float(rdram, arg0, 0, -load_float(rdram, arg1, 0x10));
    store_float(rdram, arg0, 4, temp_f6);
    store_float(rdram, arg0, 8, -temp_f8);
    MEM_W(0xc, arg0) = 0;
    const float temp_f6_2 = load_float(rdram, arg1, 0x24);
    const float temp_f8_2 = load_float(rdram, arg1, 4);
    store_float(rdram, arg0, 0x10, -load_float(rdram, arg1, 0x14));
    store_float(rdram, arg0, 0x14, temp_f6_2);
    store_float(rdram, arg0, 0x18, -temp_f8_2);
    MEM_W(0x1c, arg0) = 0;
    const float temp_f6_3 = load_float(rdram, arg1, 0x28);
    const float temp_f8_3 = load_float(rdram, arg1, 8);
    store_float(rdram, arg0, 0x20, -load_float(rdram, arg1, 0x18));
    store_float(rdram, arg0, 0x24, temp_f6_3);
    store_float(rdram, arg0, 0x28, -temp_f8_3);
    MEM_W(0x2c, arg0) = 0;
    MEM_W(0x30, arg0) = 0;
    MEM_W(0x34, arg0) = 0;
    MEM_W(0x38, arg0) = 0;
    MEM_W(0x3c, arg0) = 0x3F800000;
}

extern "C" void func_8001A8E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    float var_f4 = load_float(rdram, arg1);
    const float temp_f6 = load_float(rdram, arg1, 4);
    SD(0, 8, arg0);
    SD(0, 0x18, arg0);
    float var_f8 = std::sqrt(var_f4 * var_f4 + temp_f6 * temp_f6);
    const float temp_f10 = -arg2;
    if (std::bit_cast<int32_t>(var_f8) == 0) {
        var_f4 = temp_f10;
        var_f8 = temp_f10;
    }
    const float temp_f10_2 = temp_f10 / var_f8;
    SD(0, 0x20, arg0);
    const float temp_f4 = var_f4 * temp_f10_2;
    store_float(rdram, arg0, 0x28, arg2);
    const float temp_f6_2 = temp_f6 * temp_f10_2;
    MEM_W(0x2c, arg0) = 0;
    store_float(rdram, arg0, 0, temp_f4);
    store_float(rdram, arg0, 4, temp_f6_2);
    store_float(rdram, arg0, 0x14, temp_f4);
    store_float(rdram, arg0, 0x10, -temp_f6_2);
    store_float(rdram, arg0, 0x30, -load_float(rdram, arg1, 0x30));
    store_float(rdram, arg0, 0x34, -load_float(rdram, arg1, 0x34));
    store_float(rdram, arg0, 0x38, -load_float(rdram, arg1, 0x38));
    MEM_W(0x3c, arg0) = 0x3F800000;
}

extern "C" void func_8001A97C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_a2 = 0, var_a0 = 0, var_a1 = 0;
    var_a0 = arg0;
    var_a1 = arg1;
    temp_a2 = var_a1 + 0x40;
loop_1:;
    MEM_W(0, var_a0) = MEM_W(0, var_a1);
    MEM_W(4, var_a0) = MEM_W(4, var_a1);
    MEM_W(8, var_a0) = MEM_W(8, var_a1);
    MEM_W(0xc, var_a0) = MEM_W(0xc, var_a1);
    var_a1 += 0x10;
    if (var_a1 != temp_a2) {
        var_a0 += 0x10;
        goto loop_1;
    }
}

extern "C" void func_8001A9BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int64_t temp_t1 = S64(LD(8, arg1));
    const int64_t temp_t2 = S64(LD(0x10, arg1));
    const int64_t temp_t3 = S64(LD(0x18, arg1));
    const int64_t temp_t4 = S64(LD(0x20, arg1));
    const int64_t temp_t5 = S64(LD(0x28, arg1));
    const int64_t temp_t6 = S64(LD(0x30, arg1));
    const int64_t temp_t7 = S64(LD(0x38, arg1));
    SD(S64(LD(0, arg1)), 0, arg0);
    SD(temp_t1, 8, arg0);
    SD(temp_t2, 0x10, arg0);
    SD(temp_t3, 0x18, arg0);
    SD(temp_t4, 0x20, arg0);
    SD(temp_t5, 0x28, arg0);
    SD(temp_t6, 0x30, arg0);
    SD(temp_t7, 0x38, arg0);
    const int32_t temp_t0 = MEM_W(0, arg2) + MEM_HU(0x38, arg0);
    const int32_t temp_t1_2 = MEM_W(4, arg2) + MEM_HU(0x3a, arg0);
    const int32_t temp_t2_2 = MEM_W(8, arg2) + MEM_HU(0x3c, arg0);
    MEM_H(0x38, arg0) = temp_t0;
    MEM_H(0x3a, arg0) = temp_t1_2;
    MEM_H(0x3c, arg0) = temp_t2_2;
    const int32_t temp_t1_3 = (temp_t1_2 >> 0x10) + MEM_H(0x1a, arg0);
    const int32_t temp_t2_3 = (temp_t2_2 >> 0x10) + MEM_H(0x1c, arg0);
    MEM_H(0x18, arg0) = int16_t((temp_t0 >> 0x10) + int16_t(MEM_HU(0x18, arg0)));
    MEM_H(0x1a, arg0) = temp_t1_3;
    MEM_H(0x1c, arg0) = temp_t2_3;
}

extern "C" void func_8001AA70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, arg0) = 0x3F800000;
    MEM_W(4, arg0) = 0;
    MEM_W(8, arg0) = 0;
    MEM_W(0xc, arg0) = 0;
    MEM_W(0x10, arg0) = 0;
    MEM_W(0x14, arg0) = 0x3F800000;
    MEM_W(0x18, arg0) = 0;
    MEM_W(0x1c, arg0) = 0;
    MEM_W(0x20, arg0) = 0;
    MEM_W(0x24, arg0) = 0;
    MEM_W(0x28, arg0) = 0x3F800000;
    MEM_W(0x2c, arg0) = 0;
    MEM_W(0x30, arg0) = 0;
    MEM_W(0x34, arg0) = 0;
    MEM_W(0x38, arg0) = 0;
    MEM_W(0x3c, arg0) = 0x3F800000;
}

extern "C" void func_8001AB00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    const float result1 = frame.call_float(func_8001A090, arg0, arg2);
    const float temp_f16 = result1 - load_float(rdram, arg0, 0xc);
    if (temp_f16 > 7.0f) {
        ctx->r2 = 0;
        return;
    }
    const float sp1C = temp_f16;
    const float result2 = frame.call_float(func_8001A090, arg1, arg0);
    const float temp_f12 = result2 * load_float(rdram, arg3);
    const float sp18 = temp_f12;
    const float temp_f14 = temp_f16 + temp_f12;
    const float result3 = frame.call_float(func_8001A090, arg1 + 0x10, arg0);
    const float temp_f2 = result3 * load_float(rdram, arg3, 4);
    if (temp_f14 + temp_f2 < 0.0f) {
        ctx->r2 = -1;
        return;
    }
    if (temp_f14 < temp_f2) {
        ctx->r2 = -1;
        return;
    }
    const float temp_f0 = temp_f16 - temp_f12;
    if (temp_f0 + temp_f2 < 0.0f) {
        ctx->r2 = -1;
        return;
    }
    int32_t var_v0 = 0;
    if (temp_f0 < temp_f2) {
        var_v0 = -1;
    }
    ctx->r2 = var_v0;
}

extern "C" void func_8001AC10(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    float result1 = 0, result2 = 0, result3 = 0, sp1C = 0, sp18 = 0, temp_f0 = 0, temp_f0_2 = 0, temp_f12 = 0, temp_f14 = 0, temp_f18 = 0, temp_f2 = 0, var_f0 = 0;
    int32_t var_v0 = 0, var_v0_2 = 0, var_v0_3 = 0, var_v0_4 = 0, var_v1 = 0;
    result1 = frame.call_float(func_8001A090, arg0, arg2);
    temp_f2 = result1 - load_float(rdram, arg0, 0xc);
    if (temp_f2 > 0.0f) {
        var_f0 = temp_f2;
    } else {
        var_f0 = -temp_f2;
    }
    if (var_f0 > 7.0f) {
        goto block_23;
    }
    sp1C = temp_f2;
    result2 = frame.call_float(func_8001A090, arg1, arg0);
    temp_f14 = result2 * load_float(rdram, arg3);
    sp18 = temp_f14;
    result3 = frame.call_float(func_8001A090, arg1 + 0x10, arg0);
    temp_f12 = result3 * load_float(rdram, arg3, 4);
    temp_f0 = temp_f2 + temp_f14;
    var_v1 = -1;
    var_v0 = -1;
    temp_f18 = temp_f0 + temp_f12;
    if (temp_f2 > 0.0f) {
        var_v1 = 1;
    }
    if (temp_f18 > 0.0f) {
        var_v0 = 1;
    }
    if (var_v0 != var_v1) {
        ctx->r2 = -1;
        return;
    }
    var_v0_2 = -1;
    if (temp_f12 < temp_f0) {
        var_v0_2 = 1;
    }
    if (var_v0_2 != var_v1) {
        ctx->r2 = -1;
        return;
    }
    temp_f0_2 = temp_f2 - temp_f14;
    var_v0_3 = -1;
    if (temp_f0_2 + temp_f12 > 0.0f) {
        var_v0_3 = 1;
    }
    if (var_v0_3 != var_v1) {
        ctx->r2 = -1;
        return;
    }
    var_v0_4 = -1;
    if (temp_f12 < temp_f0_2) {
        var_v0_4 = 1;
    }
    if (var_v0_4 != var_v1) {
        ctx->r2 = -1;
        return;
    }
block_23:;
    ctx->r2 = 0;
}

extern "C" void func_8001ADA0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x60);
    int32_t temp_a1 = 0, temp_a1_2 = 0, temp_v0 = 0, temp_v0_2 = 0;
    arg3 = 0;
    temp_v0 = MEM_W(0x28, arg0);
    if (temp_v0 == 1) {
        if (S32(frame.call(func_8001AC10, arg0 + 0x18, arg1 + 0x188, arg2, D_8007E7C0)) == 0) {
            ctx->r2 = 0;
            return;
        }
        goto block_12;
    }
    if (temp_v0 == 0 && MEM_W(0x2c, arg0) == 1) {
        if (S32(frame.call(func_8001AC10, arg0 + 0x18, arg1 + 0x188, arg2, D_8007E7C0)) == 0) {
            MEM_W(0x28, arg0) = MEM_W(0x2c, arg0);
            ctx->r2 = 0;
            return;
        }
        goto block_12;
    }
    if (temp_v0 != -1 && S32(frame.call(func_8001AB00, arg0 + 0x18, arg1 + 0x188, arg2, D_8007E7C0)) == 0) {
        if (MEM_W(0x28, arg0) == 0) {
            MEM_W(0x28, arg0) = MEM_W(0x2c, arg0);
        }
        ctx->r2 = 0;
        return;
    }
block_12:;
    MEM_W(0, frame.local(0x2C)) = arg1 + 0x188;
    if (MEM_W(0x28, arg0) != 1) {
        store_float(rdram, frame.local(0x50), 0, load_float(rdram, arg0, 0x10) - load_float(rdram, arg0, 4));
        MEM_W(0, frame.local(0x28)) = S32(frame.local(0x50));
        store_float(rdram, frame.local(0x58), 0, 0.0f);
        store_float(rdram, frame.local(0x54), 0, load_float(rdram, arg0) - load_float(rdram, arg0, 0xc));
        frame.call(func_8001A2AC, S32(frame.local(0x50)));
        store_float(rdram, MEM_W(0, frame.local(0x28)), 0xc, load_float(rdram, arg0, 0x10) * load_float(rdram, MEM_W(0, frame.local(0x28)), 4) + load_float(rdram, MEM_W(0, frame.local(0x28))) * load_float(rdram, arg0, 0xc));
        if (S32(frame.call(func_8001AC10, MEM_W(0, frame.local(0x28)), MEM_W(0, frame.local(0x2C)), arg2, D_8007E7C0)) == 0) {
            frame.call(func_80019F60, arg0 + 0x18, S32(frame.local(0x50)));
            MEM_W(0x28, arg0) = 1;
            store_float(rdram, arg0, 0x24, load_float(rdram, frame.local(0x5C)));
            ctx->r2 = 0;
            return;
        }
    }
    store_float(rdram, frame.local(0x40), 0, load_float(rdram, arg0) - load_float(rdram, arg0, 0xc));
    store_float(rdram, frame.local(0x48), 0, 0.0f);
    store_float(rdram, frame.local(0x44), 0, load_float(rdram, arg0, 4) - load_float(rdram, arg0, 0x10));
    frame.call(func_8001A2AC, S32(frame.local(0x40)));
    if (frame.call_float(func_8001A090, S32(frame.local(0x40)), MEM_W(0, frame.local(0x2C))) > 0.0f) {
        frame.call(func_80019F60, S32(frame.local(0x50)), MEM_W(0, frame.local(0x2C)));
    } else {
        store_float(rdram, frame.local(0x50), 0, -load_float(rdram, arg1, 0x188));
        store_float(rdram, frame.local(0x54), 0, -load_float(rdram, arg1, 0x18c));
    }
    store_float(rdram, frame.local(0x58), 0, 0.0f);
    frame.call(func_8001A2AC, S32(frame.local(0x50)));
    store_float(rdram, frame.local(0x5C), 0, frame.call_float(func_8001A090, S32(frame.local(0x50)), arg0));
    if (S32(frame.call(func_8001AB00, S32(frame.local(0x50)), MEM_W(0, frame.local(0x2C)), arg2, D_8007E7C0)) == 0) {
        MEM_W(0x28, arg0) = 2;
        frame.call(func_80019F60, arg0 + 0x18, S32(frame.local(0x50)));
        store_float(rdram, arg0, 0x24, load_float(rdram, frame.local(0x5C)));
        ctx->r2 = 0;
        return;
    }
    temp_a1 = arg1 + 0x198;
    MEM_W(0, frame.local(0x28)) = temp_a1;
    if (frame.call_float(func_8001A090, S32(frame.local(0x40)), temp_a1) > 0.0f) {
        frame.call(func_80019F60, S32(frame.local(0x50)), MEM_W(0, frame.local(0x28)));
    } else {
        store_float(rdram, frame.local(0x50), 0, -load_float(rdram, arg1, 0x198));
        store_float(rdram, frame.local(0x54), 0, -load_float(rdram, arg1, 0x19c));
    }
    store_float(rdram, frame.local(0x58), 0, 0.0f);
    frame.call(func_8001A2AC, S32(frame.local(0x50)));
    store_float(rdram, frame.local(0x5C), 0, frame.call_float(func_8001A090, S32(frame.local(0x50)), arg0));
    if (S32(frame.call(func_8001AB00, S32(frame.local(0x50)), MEM_W(0, frame.local(0x2C)), arg2, D_8007E7C0)) == 0) {
        frame.call(func_80019F60, arg0 + 0x18, S32(frame.local(0x50)));
        MEM_W(0x28, arg0) = 2;
        store_float(rdram, arg0, 0x24, load_float(rdram, frame.local(0x5C)));
        ctx->r2 = 0;
        return;
    }
    if (frame.call_float(func_8001A090, S32(frame.local(0x40)), MEM_W(0, frame.local(0x2C))) < 0.0f) {
        frame.call(func_80019F60, S32(frame.local(0x50)), MEM_W(0, frame.local(0x2C)));
    } else {
        store_float(rdram, frame.local(0x50), 0, -load_float(rdram, arg1, 0x188));
        store_float(rdram, frame.local(0x54), 0, -load_float(rdram, arg1, 0x18c));
    }
    store_float(rdram, frame.local(0x58), 0, 0.0f);
    frame.call(func_8001A2AC, S32(frame.local(0x50)));
    temp_a1_2 = arg0 + 0xC;
    MEM_W(0, frame.local(0x24)) = temp_a1_2;
    store_float(rdram, frame.local(0x5C), 0, frame.call_float(func_8001A090, S32(frame.local(0x50)), temp_a1_2));
    if (S32(frame.call(func_8001AB00, S32(frame.local(0x50)), MEM_W(0, frame.local(0x2C)), arg2, D_8007E7C0)) == 0) {
        frame.call(func_80019F60, arg0 + 0x18, S32(frame.local(0x50)));
        MEM_W(0x28, arg0) = 3;
        store_float(rdram, arg0, 0x24, load_float(rdram, frame.local(0x5C)));
        ctx->r2 = 0;
        return;
    }
    if (frame.call_float(func_8001A090, S32(frame.local(0x40)), MEM_W(0, frame.local(0x28))) < 0.0f) {
        frame.call(func_80019F60, S32(frame.local(0x50)), MEM_W(0, frame.local(0x28)));
    } else {
        store_float(rdram, frame.local(0x50), 0, -load_float(rdram, arg1, 0x198));
        store_float(rdram, frame.local(0x54), 0, -load_float(rdram, arg1, 0x19c));
    }
    store_float(rdram, frame.local(0x58), 0, 0.0f);
    frame.call(func_8001A2AC, S32(frame.local(0x50)));
    store_float(rdram, frame.local(0x5C), 0, frame.call_float(func_8001A090, S32(frame.local(0x50)), MEM_W(0, frame.local(0x24))));
    if (S32(frame.call(func_8001AB00, S32(frame.local(0x50)), MEM_W(0, frame.local(0x2C)), arg2, D_8007E7C0)) == 0) {
        frame.call(func_80019F60, arg0 + 0x18, S32(frame.local(0x50)));
        MEM_W(0x28, arg0) = 3;
        store_float(rdram, arg0, 0x24, load_float(rdram, frame.local(0x5C)));
        ctx->r2 = 0;
        return;
    }
    temp_v0_2 = MEM_W(0x28, arg0);
    if (temp_v0_2 != 0) {
        MEM_W(0x2c, arg0) = temp_v0_2;
        MEM_W(0x28, arg0) = 0;
    }
    ctx->r2 = -1;
}

extern "C" void func_8001B254(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const float arg6 = std::bit_cast<float>(S32(MEM_W(0x18, ctx->r29)));
    float var_f18 = 0;
    const float temp_f16 = load_float(rdram, D_8009A95C) * arg6;
    float var_f0 = temp_f16;
    if (temp_f16 > 0.0f) {
        var_f18 = temp_f16;
    } else {
        var_f18 = -temp_f16;
    }
    if (var_f18 < 1.0f) {
        if (temp_f16 > 0.0f) {
            var_f0 = 1.0f;
        } else {
            var_f0 = -1.0f;
        }
    }
    const float temp_f18 = load_float(rdram, arg4);
    const float temp_f4 = load_float(rdram, arg1, 0x140);
    const float sp4 = temp_f4;
    const float temp_f16_2 = load_float(rdram, arg4, 4) * arg3 + arg2 * temp_f18;
    const float temp_f6 = temp_f4 + temp_f16_2 * temp_f16_2 * load_float(rdram, arg1, 0x184);
    const float temp_f0 = var_f0 / temp_f6;
    const float sp10 = temp_f6;
    store_float(rdram, arg0, 0x18, temp_f18 * (temp_f0 * temp_f4) + load_float(rdram, arg0, 0x18));
    store_float(rdram, arg0, 0x1c, load_float(rdram, arg4, 4) * (temp_f0 * load_float(rdram, arg1, 0x140)) + load_float(rdram, arg0, 0x1c));
    const float temp_f2 = (load_float(rdram, arg4, 4) * arg3 + arg2 * load_float(rdram, arg4)) * temp_f0 * load_float(rdram, arg1, 0x184) + load_float(rdram, arg5, 8);
    store_float(rdram, arg0, 0x24, load_float(rdram, arg5) - temp_f2 * load_float(rdram, D_800B1BA8));
    store_float(rdram, arg0, 0x28, load_float(rdram, arg5, 4) + temp_f2 * load_float(rdram, D_800B1BA0) * load_float(rdram, D_800B1BAC));
    store_float(rdram, arg0, 0x2c, temp_f2 * load_float(rdram, D_800B1BAC) * load_float(rdram, D_800B1BA4) - load_float(rdram, arg5, 4) * load_float(rdram, D_800B1BA0));
}

extern "C" void func_8001B3F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const int32_t arg3 = ctx->r7;
    const float arg4 = std::bit_cast<float>(S32(MEM_W(0x10, ctx->r29)));
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    float arg7 = std::bit_cast<float>(S32(MEM_W(0x1c, ctx->r29)));
    const float temp_f12 = load_float(rdram, arg6, 4);
    const float temp_f0 = load_float(rdram, arg6);
    const float temp_f16 = load_float(rdram, arg0, 0x140);
    const float temp_f2 = temp_f12 * arg2 + arg1 * temp_f0;
    const float temp_f14 = temp_f12 * arg5 + arg4 * temp_f0;
    const float temp_f8 = load_float(rdram, arg0, 0x184) * load_float(rdram, D_8009A960);
    const float sp4 = temp_f8;
    const float temp_f8_2 = temp_f16 + load_float(rdram, arg3, 0x140) + temp_f2 * temp_f2 * sp4 + temp_f14 * temp_f14 * (load_float(rdram, arg3, 0x184) * load_float(rdram, D_8009A964));
    const float temp_f4 = arg7 / temp_f8_2;
    const float sp8 = temp_f8_2;
    const float temp_f10 = temp_f4 * temp_f16;
    arg7 = temp_f4;
    const float sp0 = temp_f10;
    store_float(rdram, arg0, 0x18, temp_f0 * temp_f10 + load_float(rdram, arg0, 0x18));
    store_float(rdram, arg0, 0x1c, load_float(rdram, arg6, 4) * sp0 + load_float(rdram, arg0, 0x1c));
    store_float(rdram, arg0, 0x2c, (load_float(rdram, arg6, 4) * arg2 + arg1 * load_float(rdram, arg6)) * arg7 * temp_f8 + load_float(rdram, arg0, 0x2c));
}

extern "C" void func_8001B508(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f0 = 1.0f / ((load_float(rdram, D_800B1BA0) * load_float(rdram, D_800B1BA0) + load_float(rdram, D_800B1BA4)) * load_float(rdram, D_800B1BAC));
    store_float(rdram, arg0, 0, load_float(rdram, arg1, 0x24) + load_float(rdram, D_800B1BA8) * (load_float(rdram, arg1, 0x2c) + load_float(rdram, D_800B1BA0) * load_float(rdram, arg1, 0x28)) * temp_f0);
    store_float(rdram, arg0, 4, (load_float(rdram, D_800B1BAC) * load_float(rdram, D_800B1BA4) * load_float(rdram, arg1, 0x28) - load_float(rdram, arg1, 0x2c) * (load_float(rdram, D_800B1BA0) * load_float(rdram, D_800B1BAC))) * temp_f0);
    store_float(rdram, arg0, 8, (load_float(rdram, arg1, 0x28) * load_float(rdram, D_800B1BA0) + load_float(rdram, arg1, 0x2c)) * temp_f0);
}

extern "C" void func_8001B5D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0xe8);
    float var_f0 = 0, var_f2_2 = 0;
    store_float(rdram, D_800B1BA0, 0, frame.call_float(func_80071250, load_float(rdram, arg2, 0xc)));
    store_float(rdram, D_800B1BA4, 0, frame.call_float(func_80071410, load_float(rdram, arg2, 0xc)));
    store_float(rdram, D_800B1BA8, 0, frame.call_float(func_80071250, load_float(rdram, arg2, 0x10)));
    store_float(rdram, D_800B1BAC, 0, frame.call_float(func_80071410, load_float(rdram, arg2, 0x10)));
    store_float(rdram, S32(D_800B1BB0), 0, load_float(rdram, arg1, 0x188));
    const float temp_f4 = load_float(rdram, arg1, 0x18c);
    store_float(rdram, S32(D_800B1BB0), 8, 0.0f);
    store_float(rdram, S32(D_800B1BB0), 4, temp_f4);
    store_float(rdram, S32(D_800B1BC0), 0, load_float(rdram, arg1, 0x198));
    const float temp_f8 = load_float(rdram, arg1, 0x19c);
    store_float(rdram, S32(D_800B1BC0), 8, 0.0f);
    store_float(rdram, S32(D_800B1BC0), 4, temp_f8);
    frame.call(func_8001A2AC, D_800B1BB0);
    frame.call(func_8001A2AC, D_800B1BC0);
    frame.call(func_8001B508, S32(frame.local(0xDC)), arg2);
    const int32_t temp_v0 = MEM_W(0x28, arg0);
    const int32_t temp_a0 = arg0 + 0x18;
    if (temp_v0 == 1) {
        MEM_W(0, frame.local(0x6C)) = temp_a0;
        const float temp_f0 = frame.call_float(func_8001A090, temp_a0, arg2);
        const float temp_f2 = load_float(rdram, arg0, 0x24);
        float var_f16 = temp_f0 - temp_f2;
        if (var_f16 < 0.0f) {
            var_f16 = -var_f16;
            const float temp_f4_2 = load_float(rdram, arg0, 0x20);
            const float temp_f6 = -load_float(rdram, arg0, 0x1c);
            store_float(rdram, arg0, 0x18, -load_float(rdram, arg0, 0x18));
            store_float(rdram, arg0, 0x1c, temp_f6);
            store_float(rdram, arg0, 0x20, -temp_f4_2);
            store_float(rdram, arg0, 0x24, -temp_f2);
        }
        const int32_t temp_a1 = MEM_W(0, frame.local(0x6C));
        store_float(rdram, frame.local(0xD8), 0, var_f16);
        const float temp_f0_2 = frame.call_float(func_8001A090, arg1 + 0x188, temp_a1);
        const int32_t temp_a1_2 = MEM_W(0, frame.local(0x6C));
        const float temp_f18 = temp_f0_2 * load_float(rdram, D_8007E7C0);
        store_float(rdram, frame.local(0xD4), 0, temp_f18);
        const float temp_f0_3 = frame.call_float(func_8001A090, arg1 + 0x198, temp_a1_2);
        const float temp_f2_2 = temp_f0_3 * load_float(rdram, D_8007E7C4);
        const float temp_f14 = var_f16 + temp_f18;
        int32_t var_v0 = 0;
        const float temp_f12 = temp_f14 + temp_f2_2;
        int32_t var_v1 = S32(frame.local(0xC0));
        const int32_t temp_a3 = arg2 + 0x18;
        if (temp_f12 > 0.0f) {
            store_float(rdram, frame.local(0xC0), 0, temp_f12);
        } else {
            store_float(rdram, frame.local(0xC0), 0, -temp_f12);
        }
        const float temp_f12_2 = var_f16 - temp_f18;
        if (temp_f2_2 < temp_f14) {
            store_float(rdram, frame.local(0xC4), 0, temp_f14 - temp_f2_2);
        } else {
            store_float(rdram, frame.local(0xC4), 0, -(temp_f14 - temp_f2_2));
        }
        const float temp_f0_4 = temp_f12_2 + temp_f2_2;
        if (temp_f0_4 > 0.0f) {
            store_float(rdram, frame.local(0xC8), 0, temp_f0_4);
        } else {
            store_float(rdram, frame.local(0xC8), 0, -temp_f0_4);
        }
        if (temp_f2_2 < temp_f12_2) {
            store_float(rdram, frame.local(0xCC), 0, temp_f12_2 - temp_f2_2);
        } else {
            store_float(rdram, frame.local(0xCC), 0, -(temp_f12_2 - temp_f2_2));
        }
        float var_f2 = load_float(rdram, D_8009A968);
        float var_f12 = load_float(rdram, D_8009A968);
        int32_t var_a0 = MEM_W(0, frame.local(0xB8));
        do {
            const float temp_f0_5 = load_float(rdram, var_v1);
            if (temp_f0_5 < var_f2) {
                var_f12 = var_f2;
                MEM_W(0, frame.local(0xBC)) = var_a0;
                var_f2 = temp_f0_5;
                var_a0 = var_v0;
            } else if (temp_f0_5 < var_f12) {
                MEM_W(0, frame.local(0xBC)) = var_v0;
                var_f12 = temp_f0_5;
            }
            ++var_v0;
            var_v1 += 4;
        } while (var_v0 != 4);
        MEM_W(0, frame.local(0xB8)) = var_a0;
        store_float(rdram, frame.local(0xB4), 0, var_f12);
        store_float(rdram, frame.local(0xB0), 0, var_f2);
        const float temp_f18_2 = load_float(rdram, S32(D_800B1BC0));
        const int32_t temp_v0_2 = S32(D_8007E7D0) + MEM_W(0, frame.local(0xB8)) * 8;
        const float temp_f0_6 = load_float(rdram, temp_v0_2, 4);
        store_float(rdram, frame.local(0x64), 0, load_float(rdram, S32(D_800B1BB0)));
        const float temp_f10 = load_float(rdram, frame.local(0x64));
        const float temp_f2_3 = load_float(rdram, temp_v0_2);
        const float temp_f6_2 = load_float(rdram, S32(D_800B1BB0), 4);
        store_float(rdram, frame.local(0x30), 0, temp_f10);
        store_float(rdram, frame.local(0x60), 0, temp_f6_2);
        const int32_t temp_t4 = MEM_W(0, frame.local(0xBC)) * 8;
        float var_f14 = temp_f18_2 * temp_f0_6 + temp_f2_3 * temp_f10;
        store_float(rdram, frame.local(0x5C), 0, load_float(rdram, S32(D_800B1BC0), 4));
        const float temp_f8_2 = load_float(rdram, frame.local(0x5C));
        const int32_t temp_v0_3 = S32(D_8007E7D0) + temp_t4;
        float var_f16_2 = -temp_f2_3 * temp_f6_2 - temp_f8_2 * temp_f0_6;
        const float temp_f4_3 = load_float(rdram, arg2, 0x1c);
        store_float(rdram, frame.local(0x58), 0, temp_f4_3);
        const float temp_f10_2 = load_float(rdram, arg2, 0x18);
        store_float(rdram, frame.local(0x34), 0, temp_f6_2);
        store_float(rdram, frame.local(0x54), 0, temp_f10_2);
        const float temp_f10_3 = load_float(rdram, frame.local(0xE4));
        store_float(rdram, frame.local(0x38), 0, temp_f8_2);
        const float temp_f8_3 = load_float(rdram, arg0, 0x1c);
        store_float(rdram, frame.local(0x3C), 0, temp_f4_3);
        const float temp_f8_4 = temp_f8_3 * (temp_f4_3 + temp_f10_3 * var_f14);
        const float temp_f6_3 = load_float(rdram, frame.local(0x54));
        store_float(rdram, frame.local(0x40), 0, temp_f8_4);
        float var_f12_2 = temp_f8_4 + (temp_f6_3 + temp_f10_3 * var_f16_2) * load_float(rdram, arg0, 0x18);
        if (var_f12_2 > 0.0f) {
            const float temp_f0_7 = load_float(rdram, temp_v0_3, 4);
            const float temp_f2_4 = load_float(rdram, temp_v0_3);
            var_f14 = temp_f18_2 * temp_f0_7 + temp_f2_4 * load_float(rdram, frame.local(0x30));
            var_f16_2 = -temp_f2_4 * load_float(rdram, frame.local(0x34)) - load_float(rdram, frame.local(0x38)) * temp_f0_7;
            var_f12_2 = load_float(rdram, MEM_W(0, frame.local(0x6C)), 4) * (load_float(rdram, frame.local(0x3C)) + temp_f10_3 * var_f14) + (temp_f6_3 + temp_f10_3 * var_f16_2) * load_float(rdram, MEM_W(0, frame.local(0x6C)));
        }
        MEM_W(0, frame.local(0x68)) = temp_a3;
        store_float(rdram, frame.local(0x98), 0, var_f12_2);
        store_float(rdram, frame.local(0xA4), 0, var_f14);
        store_float(rdram, frame.local(0xA0), 0, var_f16_2);
        frame.call(func_8001A148, temp_a3, temp_a3, 0.9f);
        frame.call(func_8001A148, S32(frame.local(0x8C)), MEM_W(0, frame.local(0x6C)), 0.5f);
        frame.call(func_8001A000, MEM_W(0, frame.local(0x68)), S32(frame.local(0x8C)));
        const float temp_f12_3 = load_float(rdram, frame.local(0x98));
        if (temp_f12_3 > 0.0f) {
            frame.call(func_8006F63C, D_8009A810, arg1);
            return;
        }
        const float temp_a2 = load_float(rdram, frame.local(0xA0));
        const float temp_a3_2 = load_float(rdram, frame.local(0xA4));
        if (load_float(rdram, arg1, 0x36c) == 0.0f) {
            store_float(rdram, arg1, 0x36c, temp_f12_3);
        }
        frame.call(func_8001B254, arg2, arg1, temp_a2, temp_a3_2, MEM_W(0, frame.local(0x6C)), S32(frame.local(0xDC)), temp_f12_3);
        return;
    }
    if (temp_v0 == 2) {
        var_f0 = load_float(rdram, arg0);
        var_f2_2 = load_float(rdram, arg0, 4);
    } else {
        var_f0 = load_float(rdram, arg0, 0xc);
        var_f2_2 = load_float(rdram, arg0, 0x10);
    }
    const int32_t temp_a3_3 = arg2 + 0x18;
    store_float(rdram, frame.local(0x80), 0, var_f0 - load_float(rdram, arg2));
    const float temp_f6_4 = -(var_f2_2 - load_float(rdram, arg2, 4));
    store_float(rdram, frame.local(0x7C), 0, temp_f6_4);
    frame.call(func_8001A148, temp_a3_3, temp_a3_3, 0.9f);
    const int32_t temp_v0_4 = arg0 + 0x18;
    float var_f0_2 = load_float(rdram, temp_v0_4, 4) * (load_float(rdram, arg2, 0x1c) + load_float(rdram, frame.local(0xE4)) * load_float(rdram, frame.local(0x80))) + (load_float(rdram, arg2, 0x18) + load_float(rdram, frame.local(0xE4)) * temp_f6_4) * load_float(rdram, arg0, 0x18);
    if (var_f0_2 > 0.0f) {
        MEM_W(0, frame.local(0x6C)) = temp_v0_4;
        frame.call(func_8006F63C, D_8009A828);
        var_f0_2 = -1.0f;
    }
    if (load_float(rdram, arg1, 0x36c) == 0.0f) {
        store_float(rdram, arg1, 0x36c, var_f0_2);
    }
    frame.call(func_8001B254, arg2, arg1, load_float(rdram, frame.local(0x7C)), load_float(rdram, frame.local(0x80)), temp_v0_4, S32(frame.local(0xDC)), var_f0_2);
}

extern "C" void func_8001BB7C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x118);
    float result1 = 0, temp_f12 = 0, temp_f14 = 0, temp_f16 = 0, temp_f18 = 0, temp_f20 = 0, temp_f20_2 = 0, temp_f22 = 0, temp_f24 = 0, temp_f26 = 0, temp_f28 = 0;
    int32_t temp_a1 = 0, temp_a2 = 0, temp_v0_3 = 0, var_s4 = 0, temp_v0_2 = 0, temp_v0_4 = 0, var_s0_2 = 0, var_s1 = 0, var_v0 = 0, temp_v1_2 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_v0 = 0, temp_v1 = 0, var_fp = 0, var_s0 = 0, var_s2 = 0;
    MEM_W(0, frame.local(0xEC)) = 0;
    temp_v0 = arg0 + arg1 * 4;
    var_s2 = MEM_W(0x28c, temp_v0);
    var_s4 = MEM_W(0x2a0, temp_v0);
    var_s0 = MEM_W(0x2b4, temp_v0);
    var_fp = MEM_W(0x2c8, temp_v0);
    temp_f28 = load_float(rdram, D_8009A96C);
    MEM_W(0, frame.local(0x8C)) = arg0 + arg1 * 0x10 + 0x2F0;
    MEM_W(0, frame.local(0x90)) = temp_v0;
    MEM_W(0, frame.local(0x100)) = MEM_W(0x2dc, temp_v0);
loop_1:;
    temp_f20 = frame.call_float(func_8001A090, MEM_W(0, frame.local(0x8C)), arg2);
    result1 = frame.call_float(func_8001A090, MEM_W(0, frame.local(0x8C)), arg3);
    store_float(rdram, arg5, 0, (load_float(rdram, MEM_W(0, frame.local(0x8C)), 0xc) - temp_f20) / result1);
    frame.call(func_8001A148, S32(frame.local(0xE0)), arg3, load_float(rdram, arg5));
    frame.call(func_8001A008, arg4, arg2, S32(frame.local(0xE0)));
    var_s1 = 0;
    temp_f12 = load_float(rdram, var_s0, 4);
    temp_f16 = load_float(rdram, var_fp);
    temp_f18 = load_float(rdram, var_s0);
    temp_f20_2 = load_float(rdram, arg4, 4);
    temp_f14 = load_float(rdram, var_fp, 4);
    temp_f22 = load_float(rdram, arg4);
    if ((temp_f20_2 - temp_f12) * (temp_f16 - temp_f18) + (temp_f12 - temp_f14) * (temp_f22 - temp_f18) < temp_f28) {
        var_s1 = 1;
    }
    temp_f26 = load_float(rdram, MEM_W(0, frame.local(0x100)));
    temp_f24 = load_float(rdram, MEM_W(0, frame.local(0x100)), 4);
    if ((temp_f20_2 - temp_f14) * (temp_f26 - temp_f16) + (temp_f14 - temp_f24) * (temp_f22 - temp_f16) < temp_f28) {
        var_s1 |= 2;
    }
    if ((temp_f20_2 - temp_f24) * (temp_f18 - temp_f26) + (temp_f24 - temp_f12) * (temp_f22 - temp_f26) < temp_f28) {
        var_s1 |= 4;
    }
    if (var_s1 == 0) {
        MEM_W(0x28c, MEM_W(0, frame.local(0x90))) = var_s2;
        MEM_W(0x2a0, MEM_W(0, frame.local(0x90))) = var_s4;
        MEM_W(0x2b4, MEM_W(0, frame.local(0x90))) = var_s0;
        MEM_W(0x2c8, MEM_W(0, frame.local(0x90))) = var_fp;
        MEM_W(0x2dc, MEM_W(0, frame.local(0x90))) = MEM_W(0, frame.local(0x100));
        frame.call(func_80019EC4, MEM_W(0, frame.local(0x8C)), MEM_W(0, frame.local(0x8C)), 4);
        return;
    }
    var_s0_2 = 1;
loop_10:;
    var_v0 = 0;
    if (var_s1 == 0) {
        return;
    }
    do {
        if (var_s1 & 1) {
            var_v0 = var_s0_2;
        }
        ++var_s0_2;
        var_s1 = var_s1 >> 1;
    } while (var_v0 == 0);
    temp_v0_2 = var_v0 - 1;
    if (MEM_B(8, var_s2) == -0x80) {
        temp_v1 = MEM_W(0x10, var_s4) + MEM_H(6, var_s2) * 0xC + temp_v0_2 * 4;
        temp_a1 = MEM_H(0, temp_v1);
        temp_a2 = MEM_H(2, temp_v1);
        if (temp_a1 == -1 || temp_a2 == -1) {
            goto loop_10;
        }
        temp_v0_3 = MEM_W(0, MEM_W(0x20, MEM_W(0, D_800821B0)) + temp_a1 * 4);
        if (temp_v0_3 != 0) {
            var_s4 = temp_v0_3;
            temp_a0 = var_s2;
            var_s2 = MEM_W(0, temp_v0_3) + temp_a2 * 0xA;
            if (MEM_W(0, frame.local(0xEC)) == var_s2) {
                frame.call(func_8006F63C, D_8009A854, temp_a1, temp_a2);
                return;
            }
            MEM_W(0, frame.local(0xEC)) = temp_a0;
            goto block_30;
        }
        frame.call(func_8006F63C, D_8009A840, temp_a1, temp_a2);
        goto loop_10;
    }
    temp_v1_2 = MEM_B(6, var_s2 + temp_v0_2);
    if (temp_v1_2 != 0) {
        temp_a0_2 = var_s2;
        var_s2 += temp_v1_2 * 0xA;
        if (MEM_W(0, frame.local(0xEC)) == var_s2) {
            frame.call(func_8006F63C, D_8009A868);
            return;
        }
        MEM_W(0, frame.local(0xEC)) = temp_a0_2;
block_30:;
        temp_v0_4 = MEM_W(8, var_s4);
        var_s0 = MEM_HU(0, var_s2) * 0x14 + temp_v0_4;
        var_fp = MEM_HU(2, var_s2) * 0x14 + temp_v0_4;
        MEM_W(0, frame.local(0x100)) = MEM_HU(4, var_s2) * 0x14 + temp_v0_4;
        frame.call(func_8001A0C8, S32(frame.local(0xA4)), var_fp, var_s0);
        frame.call(func_8001A0C8, S32(frame.local(0x98)), MEM_W(0, frame.local(0x100)), var_s0);
        frame.call(func_8001A174, MEM_W(0, frame.local(0x8C)), S32(frame.local(0xA4)), S32(frame.local(0x98)));
        frame.call(func_8001A2AC, MEM_W(0, frame.local(0x8C)));
        store_float(rdram, MEM_W(0, frame.local(0x8C)), 0xc, frame.call_float(func_8001A090, MEM_W(0, frame.local(0x8C)), var_s0));
        goto loop_1;
    }
    goto loop_10;
}

extern "C" void func_8001BF84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    int32_t result1 = 0, var_s0 = 0, var_s1 = 0;
    var_s0 = MEM_W(0x374, arg0);
    if (var_s0 != MEM_W(0x378, arg0)) {
        var_s1 = var_s0 * 0x30 + arg0 + 0x37C;
loop_2:;
        ++var_s0;
        result1 = frame.call(func_8001ADA0, var_s1, arg0, arg1);
        if (result1 == -1) {
            ctx->r2 = var_s1;
            return;
        }
        var_s1 += 0x30;
        if (var_s0 >= 0x32) {
            var_s0 -= 0x32;
            var_s1 -= 0x960;
        }
        if (var_s0 == MEM_W(0x378, arg0)) {
            goto block_7;
        }
        goto loop_2;
    }
block_7:;
    ctx->r2 = 0;
}
