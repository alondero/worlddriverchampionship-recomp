#include "drafts.h"

extern "C" void osCreatePiManager_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x30);
    if (MEM_W(0, D_80099DE0) == 0) {
        frame.call(osCreateMesgQueue_recomp, arg1, arg2, arg3);
        frame.call(osCreateMesgQueue_recomp, D_800E2220, D_800E2238, 1);
        if (MEM_W(0, D_80099F20) == 0) {
            frame.call(func_80076770);
        }
        frame.call(wdc_set_event, 8, D_800E2220, 0x22222222);
        int32_t sp28 = -1;
        const int32_t sp24 = frame.call(osGetThreadPri_recomp, 0);
        if (sp24 < arg0) {
            sp28 = sp24;
            frame.call(osSetThreadPri_recomp, 0, arg0);
        }
        const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
        MEM_W(0, D_80099DE0) = 1;
        MEM_W(0, D_80099DE4) = S32(D_800E1070);
        MEM_W(0, D_80099DEC) = S32(D_800E2220);
        MEM_W(0, D_80099DE8) = arg1;
        const int32_t sp2C = temp_v0;
        MEM_W(0, D_80099DF0) = S32(D_800E2688);
        MEM_W(0, D_80099DF4) = S32(0x80076830);
        MEM_W(0, D_80099DF8) = S32(0x80076910);
        frame.call(osCreateThread_recomp, D_800E1070, 0, S32(0x80076b40), D_80099DE0, S32(D_800E1220) + 0x1000, arg0);
        frame.call(osStartThread_recomp, D_800E1070);
        frame.call(__osRestoreInt_recomp, sp2C);
        if (sp28 != -1) {
            frame.call(osSetThreadPri_recomp, 0, sp28);
        }
    }
}

extern "C" void osSetThreadPri_recomp(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    if (arg0 == 0) {
        arg0 = MEM_W(0, D_80099E60);
    }
    if (MEM_W(4, arg0) != arg1) {
        MEM_W(4, arg0) = arg1;
        if (arg0 != MEM_W(0, D_80099E60) && MEM_HU(0x10, arg0) != 1) {
            frame.call(func_80074EF0, MEM_W(8, arg0), arg0);
            frame.call(func_8007565C, MEM_W(8, arg0), arg0);
        }
        if (MEM_W(4, MEM_W(0, D_80099E60)) < MEM_W(4, MEM_W(0, D_80099E58))) {
            MEM_H(0x10, MEM_W(0, D_80099E60)) = 2;
            frame.call(func_8007555C, D_80099E58);
        }
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void __osInitialize_common_recomp(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(0, frame.local(0x30)) = 0;
    MEM_W(0, D_800E2240) = 1;
    const int32_t result1 = frame.call(func_80076FE0);
    frame.call(func_80076FD0, result1 | 0x20000000);
    frame.call(func_80076FF0, 0x01000800);
    if (S32(frame.call(func_80077000, 0x1FC007FC, S32(frame.local(0x34)))) != 0) {
        do {
        } while (S32(frame.call(func_80077000, 0x1FC007FC, S32(frame.local(0x34)))) != 0);
    }
    if (S32(frame.call(func_80077050, 0x1FC007FC, MEM_W(0, frame.local(0x34)) | 8)) != 0) {
        do {
        } while (S32(frame.call(func_80077050, 0x1FC007FC, MEM_W(0, frame.local(0x34)) | 8)) != 0);
    }
    MEM_W(0, D_80000000) = MEM_W(0, S32(D_80074F30));
    MEM_W(0, D_80000004) = MEM_W(4, S32(D_80074F30));
    MEM_W(0, D_80000008) = MEM_W(8, S32(D_80074F30));
    MEM_W(0, D_8000000C) = MEM_W(0xc, S32(D_80074F30));
    MEM_W(0, S32(0x80000080)) = MEM_W(0, S32(D_80074F30));
    MEM_W(4, S32(0x80000080)) = MEM_W(4, S32(D_80074F30));
    MEM_W(8, S32(0x80000080)) = MEM_W(8, S32(D_80074F30));
    MEM_W(0xc, S32(0x80000080)) = MEM_W(0xc, S32(D_80074F30));
    MEM_W(0, S32(0x80000100)) = MEM_W(0, S32(D_80074F30));
    MEM_W(4, S32(0x80000100)) = MEM_W(4, S32(D_80074F30));
    MEM_W(8, S32(0x80000100)) = MEM_W(8, S32(D_80074F30));
    MEM_W(0xc, S32(0x80000100)) = MEM_W(0xc, S32(D_80074F30));
    MEM_W(0, S32(0x80000180)) = MEM_W(0, S32(D_80074F30));
    MEM_W(4, S32(0x80000180)) = MEM_W(4, S32(D_80074F30));
    MEM_W(8, S32(0x80000180)) = MEM_W(8, S32(D_80074F30));
    MEM_W(0xc, S32(0x80000180)) = MEM_W(0xc, S32(D_80074F30));
    frame.call(osWritebackDCache_recomp, 0x80000000, 0x190);
    frame.call(func_800741D0, 0x80000000, 0x190);
    frame.call(func_800770A0);
    frame.call(func_80077100, 4, S32(frame.local(0x30)));
    const int32_t temp_t9 = MEM_W(0, frame.local(0x30)) & ~0xF;
    MEM_W(0, frame.local(0x30)) = temp_t9;
    if (temp_t9 != 0) {
        MEM_W(0, D_80099E10) = 0;
        MEM_W(0, D_80099E14) = temp_t9;
    }
    const int32_t temp_ret = frame.call(func_80071AA8, MEM_W(0, D_80099E10), MEM_W(0, D_80099E14), 0, 3);
    const uint32_t temp_v1 = U32(ctx->r3);
    MEM_W(0, frame.local(0x20)) = temp_ret;
    MEM_W(0, frame.local(0x24)) = temp_v1;
    const int32_t temp_ret_2 = frame.call(func_800719A8, MEM_W(0, frame.local(0x20)), S32(U32(MEM_W(0, frame.local(0x24)))), 0, 4);
    const uint32_t temp_v1_2 = U32(ctx->r3);
    MEM_W(0, D_80099E10) = temp_ret_2;
    MEM_W(0, D_80099E14) = S32(temp_v1_2);
    if (MEM_W(0, D_8000030C) == 0) {
        frame.call(func_80077160, D_8000031C, 0x40);
    }
    if (MEM_W(0, D_80000300) == 0) {
        MEM_W(0, D_80099E18) = 0x02F5B2D2;
        return;
    }
    if (MEM_W(0, D_80000300) == 2) {
        MEM_W(0, D_80099E18) = 0x02E6025C;
        return;
    }
    MEM_W(0, D_80099E18) = 0x02E6D354;
}

extern "C" void func_80070720(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    ctx->f0.fl = std::sqrt(arg0);
}

extern "C" void func_80070730(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    float arg1 = std::bit_cast<float>(S32(ctx->r5));
    MEM_W(0x8, ctx->r29) = ctx->r6;
    MEM_W(0xc, ctx->r29) = ctx->r7;
    const Frame frame(rdram, ctx, 0x38);
    store_float(rdram, D_800E2250, 0, load_float(rdram, D_800A1980));
    frame.call(func_80077200, S32(frame.local(0x40)), S32(frame.local(0x44)), S32(frame.local(0x48)));
    const float temp_f12 = arg1 * load_float(rdram, D_800E2250);
    arg1 = temp_f12;
    const float sp34 = frame.call_float(func_80071250, temp_f12);
    const float temp_f0 = frame.call_float(func_80071410, arg1);
    const float temp_f2 = 1.0f - temp_f0;
    const float sp30 = temp_f0;
    const float temp_f16 = load_float(rdram, frame.local(0x40)) * load_float(rdram, frame.local(0x44)) * temp_f2;
    const float sp2C = temp_f16;
    const float temp_f18 = load_float(rdram, frame.local(0x44)) * load_float(rdram, frame.local(0x48)) * temp_f2;
    const float sp28 = temp_f18;
    const float sp24 = load_float(rdram, frame.local(0x48)) * load_float(rdram, frame.local(0x40)) * temp_f2;
    frame.call(func_80077390, arg0);
    const float temp_f0_2 = load_float(rdram, frame.local(0x40)) * load_float(rdram, frame.local(0x40));
    store_float(rdram, arg0, 0, (1.0f - temp_f0_2) * sp30 + temp_f0_2);
    store_float(rdram, arg0, 0x24, temp_f18 - load_float(rdram, frame.local(0x40)) * sp34);
    store_float(rdram, arg0, 0x18, load_float(rdram, frame.local(0x40)) * sp34 + temp_f18);
    const float temp_f2_2 = load_float(rdram, frame.local(0x44)) * load_float(rdram, frame.local(0x44));
    store_float(rdram, arg0, 0x14, (1.0f - temp_f2_2) * sp30 + temp_f2_2);
    store_float(rdram, arg0, 0x20, load_float(rdram, frame.local(0x44)) * sp34 + sp24);
    store_float(rdram, arg0, 8, sp24 - load_float(rdram, frame.local(0x44)) * sp34);
    const float temp_f0_3 = load_float(rdram, frame.local(0x48)) * load_float(rdram, frame.local(0x48));
    store_float(rdram, arg0, 0x28, (1.0f - temp_f0_3) * sp30 + temp_f0_3);
    store_float(rdram, arg0, 0x10, temp_f16 - load_float(rdram, frame.local(0x48)) * sp34);
    store_float(rdram, arg0, 4, load_float(rdram, frame.local(0x48)) * sp34 + temp_f16);
}

extern "C" void func_80070920(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const float arg4 = std::bit_cast<float>(S32(MEM_W(0x10, ctx->r29)));
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const float arg6 = std::bit_cast<float>(S32(MEM_W(0x18, ctx->r29)));
    const float arg7 = std::bit_cast<float>(S32(MEM_W(0x1c, ctx->r29)));
    float arg8 = std::bit_cast<float>(S32(MEM_W(0x20, ctx->r29)));
    float arg9 = std::bit_cast<float>(S32(MEM_W(0x24, ctx->r29)));
    float arg10 = std::bit_cast<float>(S32(MEM_W(0x28, ctx->r29)));
    const Frame frame(rdram, ctx, 0x48);
    float var_f0 = 0, var_f0_2 = 0, var_f0_3 = 0, var_f0_4 = 0, var_f0_5 = 0, var_f0_6 = 0;
    frame.call(func_80077390, arg0);
    const float temp_f0 = arg5 - arg2;
    const float temp_f22 = arg6 - arg3;
    const float temp_f24 = arg7 - arg4;
    const float result1 = frame.call_float(func_80070720, temp_f0 * temp_f0 + temp_f22 * temp_f22 + temp_f24 * temp_f24);
    const float temp_f2 = float(-1.0 / double(result1));
    const float temp_f20 = temp_f0 * temp_f2;
    const float temp_f22_2 = temp_f22 * temp_f2;
    const float temp_f24_2 = temp_f24 * temp_f2;
    const float temp_f26 = arg9 * temp_f24_2 - arg10 * temp_f22_2;
    const float temp_f28 = arg10 * temp_f20 - arg8 * temp_f24_2;
    const float temp_f30 = arg8 * temp_f22_2 - arg9 * temp_f20;
    const float result2 = frame.call_float(func_80070720, temp_f26 * temp_f26 + temp_f28 * temp_f28 + temp_f30 * temp_f30);
    const float temp_f2_2 = float(1.0 / double(result2));
    const float temp_f26_2 = temp_f26 * temp_f2_2;
    const float temp_f28_2 = temp_f28 * temp_f2_2;
    const float temp_f30_2 = temp_f30 * temp_f2_2;
    const float temp_f14 = temp_f22_2 * temp_f30_2 - temp_f24_2 * temp_f28_2;
    arg8 = temp_f14;
    const float temp_f16 = temp_f24_2 * temp_f26_2 - temp_f20 * temp_f30_2;
    arg9 = temp_f16;
    const float temp_f18 = temp_f20 * temp_f28_2 - temp_f22_2 * temp_f26_2;
    arg10 = temp_f18;
    const float result3 = frame.call_float(func_80070720, temp_f14 * temp_f14 + temp_f16 * temp_f16 + temp_f18 * temp_f18);
    const float temp_f2_3 = float(1.0 / double(result3));
    const float temp_f10 = arg9 * temp_f2_3;
    arg8 *= temp_f2_3;
    arg9 = temp_f10;
    const float temp_f14_2 = temp_f26_2 * 128.0f;
    arg10 *= temp_f2_3;
    const float temp_f2_4 = temp_f28_2 * 128.0f;
    if (temp_f14_2 < 127.0f) {
        var_f0 = temp_f14_2;
    } else {
        var_f0 = 127.0f;
    }
    MEM_B(8, arg1) = int8_t(TRUNC_W_S(var_f0));
    if (temp_f2_4 < 127.0f) {
        var_f0_2 = temp_f2_4;
    } else {
        var_f0_2 = 127.0f;
    }
    const float temp_f2_5 = temp_f30_2 * 128.0f;
    MEM_B(9, arg1) = int8_t(TRUNC_W_S(var_f0_2));
    if (temp_f2_5 < 127.0f) {
        var_f0_3 = temp_f2_5;
    } else {
        var_f0_3 = 127.0f;
    }
    MEM_B(0xa, arg1) = int8_t(TRUNC_W_S(var_f0_3));
    const float temp_f2_6 = arg8 * 128.0f;
    if (temp_f2_6 < 127.0f) {
        var_f0_4 = temp_f2_6;
    } else {
        var_f0_4 = 127.0f;
    }
    MEM_B(0x18, arg1) = int8_t(TRUNC_W_S(var_f0_4));
    const float temp_f2_7 = arg9 * 128.0f;
    if (temp_f2_7 < 127.0f) {
        var_f0_5 = temp_f2_7;
    } else {
        var_f0_5 = 127.0f;
    }
    MEM_B(0x19, arg1) = int8_t(TRUNC_W_S(var_f0_5));
    const float temp_f2_8 = arg10 * 128.0f;
    if (temp_f2_8 < 127.0f) {
        var_f0_6 = temp_f2_8;
    } else {
        var_f0_6 = 127.0f;
    }
    MEM_B(0, arg1) = 0;
    MEM_B(1, arg1) = 0;
    MEM_B(2, arg1) = 0;
    MEM_B(3, arg1) = 0;
    MEM_B(4, arg1) = 0;
    MEM_B(5, arg1) = 0;
    MEM_B(6, arg1) = 0;
    MEM_B(7, arg1) = 0;
    MEM_B(0x10, arg1) = 0;
    MEM_B(0x11, arg1) = 0x80;
    MEM_B(0x12, arg1) = 0;
    MEM_B(0x13, arg1) = 0;
    MEM_B(0x14, arg1) = 0;
    MEM_B(0x15, arg1) = 0x80;
    MEM_B(0x16, arg1) = 0;
    MEM_B(0x17, arg1) = 0;
    MEM_B(0x1a, arg1) = int8_t(TRUNC_W_S(var_f0_6));
    store_float(rdram, arg0, 0, temp_f26_2);
    store_float(rdram, arg0, 0x10, temp_f28_2);
    store_float(rdram, arg0, 0x20, temp_f30_2);
    store_float(rdram, arg0, 8, temp_f20);
    store_float(rdram, arg0, 0x18, temp_f22_2);
    store_float(rdram, arg0, 0x28, temp_f24_2);
    store_float(rdram, arg0, 4, arg8);
    store_float(rdram, arg0, 0x14, arg9);
    store_float(rdram, arg0, 0x24, arg10);
    store_float(rdram, arg0, 0x30, -(arg2 * temp_f26_2 + arg3 * temp_f28_2 + arg4 * temp_f30_2));
    store_float(rdram, arg0, 0x34, -(arg2 * arg8 + arg3 * arg9 + arg4 * arg10));
    store_float(rdram, arg0, 0xc, 0.0f);
    store_float(rdram, arg0, 0x1c, 0.0f);
    store_float(rdram, arg0, 0x2c, 0.0f);
    store_float(rdram, arg0, 0x3c, 1.0f);
    store_float(rdram, arg0, 0x38, -(arg2 * temp_f20 + arg3 * temp_f22_2 + arg4 * temp_f24_2));
}

extern "C" void func_80070D2C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const float arg4 = std::bit_cast<float>(S32(MEM_W(0x10, ctx->r29)));
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const float arg6 = std::bit_cast<float>(S32(MEM_W(0x18, ctx->r29)));
    const float arg7 = std::bit_cast<float>(S32(MEM_W(0x1c, ctx->r29)));
    const float arg8 = std::bit_cast<float>(S32(MEM_W(0x20, ctx->r29)));
    const float arg9 = std::bit_cast<float>(S32(MEM_W(0x24, ctx->r29)));
    const float arg10 = std::bit_cast<float>(S32(MEM_W(0x28, ctx->r29)));
    const Frame frame(rdram, ctx, 0x78);
    frame.call(func_80070920, S32(frame.local(0x38)), arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9, arg10);
    frame.call(func_80077290, S32(frame.local(0x38)), arg0);
}

extern "C" void func_80070DB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const float arg4 = std::bit_cast<float>(S32(MEM_W(0x10, ctx->r29)));
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const float arg6 = std::bit_cast<float>(S32(MEM_W(0x18, ctx->r29)));
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_80077390, arg0);
    const float temp_f12 = float(double(arg2) * load_double(rdram, D_800A1990, 0)) / 2.0f;
    const float sp1C = temp_f12;
    const float sp20 = frame.call_float(func_80071410, temp_f12);
    const float result1 = frame.call_float(func_80071250, temp_f12);
    const float temp_f2 = sp20 / result1;
    const float temp_f18 = arg4 + arg5;
    int32_t var_v0 = arg0;
    const float temp_f12_2 = arg4 - arg5;
    store_float(rdram, var_v0, 0x2c, -1.0f);
    store_float(rdram, var_v0, 0x14, temp_f2);
    store_float(rdram, var_v0, 0x28, temp_f18 / temp_f12_2);
    store_float(rdram, var_v0, 0, temp_f2 / arg3);
    store_float(rdram, var_v0, 0x3c, 0.0f);
    store_float(rdram, var_v0, 0x38, 2.0f * arg4 * arg5 / temp_f12_2);
    int32_t var_v1 = 1;
    float var_f16 = load_float(rdram, var_v0, 4);
    float var_f10 = load_float(rdram, var_v0) * arg6;
    float var_f12 = load_float(rdram, var_v0, 8);
    float var_f14 = load_float(rdram, var_v0, 0xc);
    if (1 != 4) {
        do {
            const float temp_f8 = var_f16 * arg6;
            var_f16 = load_float(rdram, var_v0, 0x14);
            const float temp_f4 = var_f12 * arg6;
            var_f12 = load_float(rdram, var_v0, 0x18);
            ++var_v1;
            const float temp_f2_2 = var_f14 * arg6;
            var_f14 = load_float(rdram, var_v0, 0x1c);
            store_float(rdram, var_v0, 0, var_f10);
            var_f10 = load_float(rdram, var_v0, 0x10) * arg6;
            store_float(rdram, var_v0, 4, temp_f8);
            store_float(rdram, var_v0, 8, temp_f4);
            var_v0 += 0x10;
            store_float(rdram, var_v0, -4, temp_f2_2);
        } while (var_v1 != 4);
    }
    const int32_t temp_v0 = var_v0 + 0x10;
    store_float(rdram, temp_v0, -0x10, var_f10);
    store_float(rdram, temp_v0, -0xc, var_f16 * arg6);
    store_float(rdram, temp_v0, -8, var_f12 * arg6);
    store_float(rdram, temp_v0, -4, var_f14 * arg6);
    if (arg1 != 0) {
        double temp_f0 = double(temp_f18);
        if (temp_f0 <= 2.0) {
            MEM_H(0, arg1) = 0xFFFF;
            return;
        }
        const uint32_t temp_f6 = wdc::guest::to_unsigned(131072.0 / temp_f0);
        int32_t temp_t9 = temp_f6 & 0xFFFF;
        MEM_H(0, arg1) = int16_t(temp_f6);
        if (temp_t9 <= 0) {
            MEM_H(0, arg1) = 1;
        }
    }
}

extern "C" void func_80070FE0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const float arg4 = std::bit_cast<float>(S32(MEM_W(0x10, ctx->r29)));
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const float arg6 = std::bit_cast<float>(S32(MEM_W(0x18, ctx->r29)));
    const Frame frame(rdram, ctx, 0x68);
    frame.call(func_80070DB0, S32(frame.local(0x28)), arg1, arg2, arg3, arg4, arg5, arg6);
    frame.call(func_80077290, S32(frame.local(0x28)), arg0);
}

extern "C" void func_800710E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x68);
    int32_t var_v1 = S32(frame.local(0x1C));
    int32_t var_a3 = arg0;
    do {
        int32_t var_a1 = var_v1;
        int32_t var_t1 = arg1;
        store_float(rdram, var_a1, 0, 0.0f);
        int32_t var_a0 = 4;
        float var_f16 = load_float(rdram, var_a1);
        float var_f18 = load_float(rdram, var_a3) * load_float(rdram, var_t1);
        if (4 != 0x10) {
            do {
                var_a0 += 4;
                var_a1 += 4;
                var_t1 += 4;
                store_float(rdram, var_a1, -4, var_f16 + var_f18);
                store_float(rdram, var_a1, -4, load_float(rdram, var_a1, -4) + load_float(rdram, var_a3, 4) * load_float(rdram, var_t1, 0xc));
                store_float(rdram, var_a1, -4, load_float(rdram, var_a1, -4) + load_float(rdram, var_a3, 8) * load_float(rdram, var_t1, 0x1c));
                store_float(rdram, var_a1, 0, 0.0f);
                var_f16 = load_float(rdram, var_a1);
                store_float(rdram, var_a1, -4, load_float(rdram, var_a1, -4) + load_float(rdram, var_a3, 0xc) * load_float(rdram, var_t1, 0x2c));
                var_f18 = load_float(rdram, var_a3) * load_float(rdram, var_t1);
            } while (var_a0 != 0x10);
        }
        const int32_t temp_a1 = var_a1 + 4;
        const int32_t temp_t1 = var_t1 + 4;
        store_float(rdram, temp_a1, -4, var_f16 + var_f18);
        store_float(rdram, temp_a1, -4, load_float(rdram, temp_a1, -4) + load_float(rdram, var_a3, 4) * load_float(rdram, temp_t1, 0xc));
        store_float(rdram, temp_a1, -4, load_float(rdram, temp_a1, -4) + load_float(rdram, var_a3, 8) * load_float(rdram, temp_t1, 0x1c));
        store_float(rdram, temp_a1, -4, load_float(rdram, temp_a1, -4) + load_float(rdram, var_a3, 0xc) * load_float(rdram, temp_t1, 0x2c));
        var_v1 += 0x10;
        var_a3 += 0x10;
    } while (U32(var_v1) < U32(S32(frame.local(0x5C))));
    int32_t var_v1_2 = arg2;
    int32_t var_a0_2 = S32(frame.local(0x1C));
    do {
        const float temp_f6 = load_float(rdram, var_a0_2);
        var_a0_2 += 0x10;
        var_v1_2 += 0x10;
        store_float(rdram, var_v1_2, -0x10, temp_f6);
        store_float(rdram, var_v1_2, -0xc, load_float(rdram, var_a0_2, -0xc));
        store_float(rdram, var_v1_2, -8, load_float(rdram, var_a0_2, -8));
        store_float(rdram, var_v1_2, -4, load_float(rdram, var_a0_2, -4));
    } while (var_a0_2 != S32(frame.local(0x5C)));
}

extern "C" void func_80071250(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    int32_t var_v0 = 0;
    int32_t temp_t6 = (std::bit_cast<int32_t>(arg0) >> 0x16) & 0x1FF;
    if (temp_t6 < 0xFF) {
        const double temp_f2_2 = double(arg0);
        if (temp_t6 >= 0xE6) {
            const double temp_f12_2 = temp_f2_2 * temp_f2_2;
            ctx->f0.fl = float(temp_f2_2 * temp_f12_2 * (load_double(rdram, S32(D_800A19A0), 8) + ((load_double(rdram, S32(D_800A19A0), 0x20) * temp_f12_2 + load_double(rdram, S32(D_800A19A0), 0x18)) * temp_f12_2 + load_double(rdram, S32(D_800A19A0), 0x10)) * temp_f12_2) + temp_f2_2);
            return;
        }
        ctx->f0.fl = arg0;
        return;
    }
    if (temp_t6 < 0x136) {
        const double temp_f2_3 = double(arg0);
        double temp_f0 = temp_f2_3 * load_double(rdram, D_800A19C8, 0);
        if (temp_f0 >= 0.0) {
            var_v0 = TRUNC_W_D(temp_f0 + 0.5);
        } else {
            var_v0 = TRUNC_W_D(temp_f0 - 0.5);
        }
        const double temp_f0_2 = double(var_v0);
        const double temp_f2 = temp_f2_3 - temp_f0_2 * load_double(rdram, D_800A19D0, 0) - temp_f0_2 * load_double(rdram, D_800A19D8, 0);
        const double temp_f12 = temp_f2 * temp_f2;
        const double temp_f14 = load_double(rdram, S32(D_800A19A0), 8) + ((load_double(rdram, S32(D_800A19A0), 0x20) * temp_f12 + load_double(rdram, S32(D_800A19A0), 0x18)) * temp_f12 + load_double(rdram, S32(D_800A19A0), 0x10)) * temp_f12;
        if (!(var_v0 & 1)) {
            ctx->f0.fl = float(temp_f2 * temp_f12 * temp_f14 + temp_f2);
            return;
        }
        ctx->f0.fl = -float(temp_f2 * temp_f12 * temp_f14 + temp_f2);
        return;
    }
    if (arg0 != arg0) {
        ctx->f0.fl = load_float(rdram, D_800A1AC0);
        return;
    }
    ctx->f0.fl = load_float(rdram, D_800A19E0);
}

extern "C" void func_80071410(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    float var_f0 = 0;
    int32_t var_v0 = 0;
    if (((std::bit_cast<int32_t>(arg0) >> 0x16) & 0x1FF) < 0x136) {
        if (arg0 > 0.0f) {
            var_f0 = arg0;
        } else {
            var_f0 = -arg0;
        }
        const double temp_f12 = double(var_f0);
        double temp_f14_2 = temp_f12 * load_double(rdram, D_800A1A18, 0) + 0.5;
        if (temp_f14_2 >= 0.0) {
            var_v0 = TRUNC_W_D(temp_f14_2 + 0.5);
        } else {
            var_v0 = TRUNC_W_D(temp_f14_2 - 0.5);
        }
        const double temp_f0 = double(var_v0) - 0.5;
        const double temp_f2 = temp_f12 - temp_f0 * load_double(rdram, D_800A1A20, 0) - temp_f0 * load_double(rdram, D_800A1A28, 0);
        const double temp_f14 = temp_f2 * temp_f2;
        const double temp_f16 = load_double(rdram, S32(D_800A19F0), 8) + ((load_double(rdram, S32(D_800A19F0), 0x20) * temp_f14 + load_double(rdram, S32(D_800A19F0), 0x18)) * temp_f14 + load_double(rdram, S32(D_800A19F0), 0x10)) * temp_f14;
        if (!(var_v0 & 1)) {
            ctx->f0.fl = float(temp_f2 * temp_f14 * temp_f16 + temp_f2);
            return;
        }
        ctx->f0.fl = -float(temp_f2 * temp_f14 * temp_f16 + temp_f2);
        return;
    }
    if (arg0 != arg0) {
        ctx->f0.fl = load_float(rdram, D_800A1AC0);
        return;
    }
    ctx->f0.fl = load_float(rdram, D_800A1A30);
}

extern "C" void func_80071580(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80077390, arg0);
    store_float(rdram, arg0, 0, arg1);
    store_float(rdram, arg0, 0x14, arg2);
    store_float(rdram, arg0, 0x3c, 1.0f);
    store_float(rdram, arg0, 0x28, arg3);
}

extern "C" void wdc_sp_yield(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(wdc_sp_set_status, 0x400);
}

extern "C" void func_80071640(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t sp1C = S32(D_800E2260);
    frame.call(func_80077510, arg0, D_800E2260, 0x40);
    const int32_t temp_t8 = MEM_W(0x10, sp1C);
    if (temp_t8 != 0) {
        MEM_W(0x10, sp1C) = frame.call(osVirtualToPhysical_recomp, temp_t8);
    }
    const int32_t temp_t1 = MEM_W(0x18, sp1C);
    if (temp_t1 != 0) {
        MEM_W(0x18, sp1C) = frame.call(osVirtualToPhysical_recomp, temp_t1);
    }
    const int32_t temp_t4 = MEM_W(0x20, sp1C);
    if (temp_t4 != 0) {
        MEM_W(0x20, sp1C) = frame.call(osVirtualToPhysical_recomp, temp_t4);
    }
    const int32_t temp_t7 = MEM_W(0x28, sp1C);
    if (temp_t7 != 0) {
        MEM_W(0x28, sp1C) = frame.call(osVirtualToPhysical_recomp, temp_t7);
    }
    const int32_t temp_t0 = MEM_W(0x2c, sp1C);
    if (temp_t0 != 0) {
        MEM_W(0x2c, sp1C) = frame.call(osVirtualToPhysical_recomp, temp_t0);
    }
    const int32_t temp_t3 = MEM_W(0x30, sp1C);
    if (temp_t3 != 0) {
        MEM_W(0x30, sp1C) = frame.call(osVirtualToPhysical_recomp, temp_t3);
    }
    const int32_t temp_t6 = MEM_W(0x38, sp1C);
    if (temp_t6 != 0) {
        MEM_W(0x38, sp1C) = frame.call(osVirtualToPhysical_recomp, temp_t6);
    }
    ctx->r2 = sp1C;
}

extern "C" void osSpTaskLoad_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t sp1C = frame.call(func_80071640, arg0);
    if (MEM_W(4, sp1C) & 1) {
        MEM_W(0x18, sp1C) = MEM_W(0x38, sp1C);
        MEM_W(0x1c, sp1C) = MEM_W(0x3c, sp1C);
        MEM_W(4, arg0) &= ~1;
        if (MEM_W(4, sp1C) & 4) {
            MEM_W(0x10, sp1C) = MEM_W(0, (MEM_W(0x38, arg0) + 0xBFC) | 0xA0000000);
        }
    }
    frame.call(osWritebackDCache_recomp, sp1C, 0x40);
    frame.call(wdc_sp_set_status, 0x2B00);
    const int32_t result1 = frame.call(func_800778A0, 0x04001000);
    if (result1 == -1) {
        do {
        } while (S32(frame.call(func_800778A0, 0x04001000)) == -1);
    }
    const int32_t result2 = frame.call(func_800778E0, 1, 0x04000FC0, sp1C, 0x40);
    if (result2 == -1) {
        do {
        } while (S32(frame.call(func_800778E0, 1, 0x04000FC0, sp1C, 0x40)) == -1);
    }
    if (S32(frame.call(func_80077970)) != 0) {
        do {
        } while (S32(frame.call(func_80077970)) != 0);
    }
    const int32_t result3 = frame.call(func_800778E0, 1, 0x04001000, MEM_W(8, sp1C), MEM_W(0xc, sp1C));
    if (result3 == -1) {
        do {
        } while (S32(frame.call(func_800778E0, 1, 0x04001000, MEM_W(8, sp1C), MEM_W(0xc, sp1C))) == -1);
    }
}

extern "C" void wdc_sp_start_task(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (S32(frame.call(func_80077970)) != 0) {
        do {
        } while (S32(frame.call(func_80077970)) != 0);
    }
    frame.call(wdc_sp_set_status, 0x125);
}

extern "C" void wdc_pfs_init(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x68);
    int32_t temp_at = 0, temp_t8 = 0, temp_v0 = 0;
    MEM_W(0, frame.local(0x60)) = 0;
    frame.call(func_800759D0);
    MEM_W(0, frame.local(0x60)) = frame.call(wdc_pak_status, arg0, arg2);
    frame.call(func_80075A14);
    if (MEM_W(0, frame.local(0x60)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x60));
        return;
    }
    MEM_W(4, arg1) = arg0;
    MEM_W(8, arg1) = arg2;
    MEM_W(0, arg1) = 0;
    MEM_B(0x65, arg1) = 0;
    MEM_W(0, frame.local(0x60)) = frame.call(func_800788CC, arg1);
    if (MEM_W(0, frame.local(0x60)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x60));
        return;
    }
    MEM_W(0, frame.local(0x60)) = frame.call(wdc_pak_read, MEM_W(4, arg1), MEM_W(8, arg1), 1, S32(frame.local(0x3C)));
    if (MEM_W(0, frame.local(0x60)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x60));
        return;
    }
    frame.call(func_80077C3C, S32(frame.local(0x3C)), S32(frame.local(0x5E)), S32(frame.local(0x5C)));
    MEM_W(0, frame.local(0x38)) = S32(frame.local(0x3C));
    if (MEM_HU(0x1c, S32(frame.local(0x3C))) != MEM_HU(0, frame.local(0x5E)) || MEM_HU(0x1e, S32(frame.local(0x3C))) != MEM_HU(0, frame.local(0x5C))) {
        MEM_W(0, frame.local(0x60)) = frame.call(func_800780BC, arg1, MEM_W(0, frame.local(0x38)));
        if (MEM_W(0, frame.local(0x60)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x60));
            return;
        }
        if (MEM_W(0, frame.local(0x60)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x60));
            return;
        }
        goto block_12;
    }
block_12:;
    if (!(MEM_HU(0x18, MEM_W(0, frame.local(0x38))) & 1)) {
        MEM_W(0, frame.local(0x60)) = frame.call(func_80077CA4, arg1, MEM_W(0, frame.local(0x38)), S32(frame.local(0x18)));
        if (MEM_W(0, frame.local(0x60)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x60));
            return;
        }
        MEM_W(0, frame.local(0x38)) = S32(frame.local(0x18));
        if (!(MEM_HU(0x18, S32(frame.local(0x18))) & 1)) {
            ctx->r2 = 0xB;
            return;
        }
        goto block_17;
    }
block_17:;
    MEM_W(0, frame.local(0x64)) = 0;
    do {
        MEM_B(0xc, arg1 + MEM_W(0, frame.local(0x64))) = MEM_BU(0, MEM_W(0, frame.local(0x38)) + MEM_W(0, frame.local(0x64)));
        temp_t8 = MEM_W(0, frame.local(0x64)) + 1;
        temp_at = temp_t8 < 0x20;
        MEM_W(0, frame.local(0x64)) = temp_t8;
    } while (temp_at != 0);
    MEM_W(0x4c, arg1) = MEM_BU(0x1b, MEM_W(0, frame.local(0x38)));
    MEM_B(0x64, arg1) = MEM_BU(0x1a, MEM_W(0, frame.local(0x38)));
    MEM_W(0x60, arg1) = MEM_BU(0x64, arg1) * 2 + 3;
    MEM_W(0x50, arg1) = 0x10;
    MEM_W(0x54, arg1) = 8;
    MEM_W(0x58, arg1) = MEM_BU(0x64, arg1) * 8 + 8;
    MEM_W(0x5c, arg1) = MEM_W(0x58, arg1) + MEM_BU(0x64, arg1) * 8;
    MEM_W(0, frame.local(0x60)) = frame.call(wdc_pak_read, MEM_W(4, arg1), MEM_W(8, arg1), 7, arg1 + 0x2C);
    if (MEM_W(0, frame.local(0x60)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x60));
        return;
    }
    temp_v0 = frame.call(func_80078CA0, arg1);
    MEM_W(0, frame.local(0x60)) = temp_v0;
    MEM_W(0, arg1) |= 1;
    ctx->r2 = temp_v0;
}

extern "C" void func_800720B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x150);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t5_2 = 0, temp_t7 = 0, temp_t9 = 0, temp_v0 = 0, temp_t6 = 0, temp_t2 = 0, temp_t4 = 0, temp_t5 = 0;
    if (arg1 >= MEM_W(0x50, arg0) || arg1 < 0) {
        ctx->r2 = 5;
        return;
    }
    if (!(MEM_W(0, arg0) & 1)) {
        ctx->r2 = 5;
        return;
    }
    if (S32(frame.call(func_800784B0, arg0)) == 2) {
        ctx->r2 = 2;
        return;
    }
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x14C)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x14C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x14C));
            return;
        }
    }
    temp_v0 = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + arg1, S32(frame.local(0x28)));
    MEM_W(0, frame.local(0x14C)) = temp_v0;
    if (MEM_W(0, frame.local(0x14C)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x14C));
        return;
    }
    if (MEM_HU(0, frame.local(0x2C)) == 0 || MEM_W(0, frame.local(0x28)) == 0) {
        ctx->r2 = 5;
        return;
    }
    if (MEM_HU(0, frame.local(0x2E)) < MEM_W(0x60, arg0)) {
        ctx->r2 = 3;
        return;
    }
    temp_t4 = MEM_BU(0, frame.local(0x2F));
    temp_t5 = MEM_BU(0, frame.local(0x2E));
    MEM_W(0, frame.local(0x148)) = 0;
    MEM_B(0, frame.local(0x1E)) = temp_t4;
    MEM_B(0, frame.local(0x1F)) = temp_t5;
    if (temp_t5 < MEM_BU(0x64, arg0)) {
loop_18:;
        MEM_W(0, frame.local(0x14C)) = frame.call(func_800785AC, arg0, S32(frame.local(0x48)), 0, MEM_BU(0, frame.local(0x1F)));
        if (MEM_W(0, frame.local(0x14C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x14C));
            return;
        }
        MEM_H(0, frame.local(0x24)) = MEM_HU(0, S32(frame.local(0x48)) + MEM_BU(0, frame.local(0x1E)) * 2);
        temp_t6 = MEM_HU(0, frame.local(0x24));
        ++MEM_W(0, frame.local(0x148));
        if (temp_t6 >= MEM_W(0x60, arg0)) {
loop_21:;
            temp_t7 = MEM_BU(0, frame.local(0x25)) * 2;
            ++MEM_W(0, frame.local(0x148));
            MEM_H(0, frame.local(0x24)) = MEM_HU(0, temp_t7 + S32(frame.local(0x48)));
            if (MEM_BU(0, frame.local(0x24)) != MEM_BU(0, frame.local(0x1F))) {
                temp_t2 = MEM_BU(0, frame.local(0x25));
                MEM_B(0, frame.local(0x1F)) = MEM_BU(0, frame.local(0x24));
                MEM_B(0, frame.local(0x1E)) = temp_t2;
            } else if (MEM_HU(0, frame.local(0x24)) >= MEM_W(0x60, arg0)) {
                goto loop_21;
            }
        }
        if (MEM_HU(0, frame.local(0x24)) == 1 || MEM_BU(0, frame.local(0x1F)) >= MEM_BU(0x64, arg0)) {
            goto block_26;
        }
        goto loop_18;
    }
block_26:;
    if (MEM_HU(0, frame.local(0x24)) != 1) {
        ctx->r2 = 3;
        return;
    }
    MEM_W(0, arg2) = MEM_W(0, frame.local(0x148)) << 8;
    MEM_H(8, arg2) = MEM_HU(0, frame.local(0x2C));
    MEM_W(4, arg2) = MEM_W(0, frame.local(0x28));
    MEM_W(0, frame.local(0x20)) = 0;
    do {
        MEM_B(0xe, arg2 + MEM_W(0, frame.local(0x20))) = MEM_BU(0x38, frame.local(0) + MEM_W(0, frame.local(0x20)));
        temp_t5_2 = MEM_W(0, frame.local(0x20)) + 1;
        temp_at = temp_t5_2 < 0x10;
        MEM_W(0, frame.local(0x20)) = temp_t5_2;
    } while (temp_at != 0);
    MEM_W(0, frame.local(0x20)) = 0;
    do {
        MEM_B(0xa, arg2 + MEM_W(0, frame.local(0x20))) = MEM_BU(0x34, frame.local(0) + MEM_W(0, frame.local(0x20)));
        temp_t9 = MEM_W(0, frame.local(0x20)) + 1;
        temp_at_2 = temp_t9 < 4;
        MEM_W(0, frame.local(0x20)) = temp_t9;
    } while (temp_at_2 != 0);
    ctx->r2 = 0;
}

extern "C" void wdc_pfs_find_file(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t4 = 0, temp_t4_2 = 0, temp_t9 = 0;
    MEM_W(0, frame.local(0x1C)) = 0;
    if (S32(frame.call(func_800784B0, arg0)) == 2) {
        ctx->r2 = 2;
        return;
    }
    MEM_W(0, frame.local(0x44)) = 0;
    if (MEM_W(0x50, arg0) > 0) {
loop_3:;
        MEM_W(0, frame.local(0x1C)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + MEM_W(0, frame.local(0x44)), S32(frame.local(0x20)));
        if (MEM_W(0, frame.local(0x1C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x1C));
            return;
        }
        if (MEM_HU(0, frame.local(0x24)) == uint16_t(arg1) && MEM_W(0, frame.local(0x20)) == arg2) {
            MEM_W(0, frame.local(0x18)) = 0;
            if (arg3 != 0) {
                MEM_W(0, frame.local(0x40)) = 0;
loop_9:;
                if (MEM_BU(0, arg3 + MEM_W(0, frame.local(0x40))) != MEM_BU(0x30, frame.local(0) + MEM_W(0, frame.local(0x40)))) {
                    MEM_W(0, frame.local(0x18)) = 1;
                } else {
                    temp_t4 = MEM_W(0, frame.local(0x40)) + 1;
                    temp_at = temp_t4 < 0x10;
                    MEM_W(0, frame.local(0x40)) = temp_t4;
                    if (temp_at != 0) {
                        goto loop_9;
                    }
                }
            }
            if (arg4 != 0 && MEM_W(0, frame.local(0x18)) == 0) {
                MEM_W(0, frame.local(0x40)) = 0;
loop_15:;
                if (MEM_BU(0, arg4 + MEM_W(0, frame.local(0x40))) != MEM_BU(0x2c, frame.local(0) + MEM_W(0, frame.local(0x40)))) {
                    MEM_W(0, frame.local(0x18)) = 1;
                } else {
                    temp_t4_2 = MEM_W(0, frame.local(0x40)) + 1;
                    temp_at_2 = temp_t4_2 < 4;
                    MEM_W(0, frame.local(0x40)) = temp_t4_2;
                    if (temp_at_2 != 0) {
                        goto loop_15;
                    }
                }
            }
            if (MEM_W(0, frame.local(0x18)) == 0) {
                MEM_W(0, arg5) = MEM_W(0, frame.local(0x44));
                ctx->r2 = MEM_W(0, frame.local(0x1C));
                return;
            }
            goto block_20;
        }
block_20:;
        temp_t9 = MEM_W(0, frame.local(0x44)) + 1;
        MEM_W(0, frame.local(0x44)) = temp_t9;
        if (temp_t9 >= MEM_W(0x50, arg0)) {
            goto block_21;
        }
        goto loop_3;
    }
block_21:;
    MEM_W(0, arg5) = -1;
    ctx->r2 = 5;
}

extern "C" void wdc_pfs_free_blocks(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x130);
    int32_t temp_at = 0, temp_t3 = 0, temp_t5 = 0;
    MEM_W(0, frame.local(0x128)) = 0;
    MEM_W(0, frame.local(0x24)) = 0;
    if (!(MEM_W(0, arg0) & 1)) {
        ctx->r2 = 5;
        return;
    }
    if (S32(frame.call(func_800784B0, arg0)) == 2) {
        ctx->r2 = 2;
        return;
    }
    MEM_B(0, frame.local(0x23)) = 0;
    if (MEM_BU(0x64, arg0) > 0) {
loop_5:;
        MEM_W(0, frame.local(0x24)) = frame.call(func_800785AC, arg0, S32(frame.local(0x28)), 0, MEM_BU(0, frame.local(0x23)));
        if (MEM_W(0, frame.local(0x24)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x24));
            return;
        }
        if (MEM_BU(0, frame.local(0x23)) > 0) {
            MEM_W(0, frame.local(0x1C)) = 1;
        } else {
            MEM_W(0, frame.local(0x1C)) = MEM_W(0x60, arg0);
        }
        MEM_W(0, frame.local(0x12C)) = MEM_W(0, frame.local(0x1C));
        if (MEM_W(0, frame.local(0x1C)) < 0x80) {
            do {
                if (MEM_HU(0x28, frame.local(0) + MEM_W(0, frame.local(0x12C)) * 2) == 3) {
                    ++MEM_W(0, frame.local(0x128));
                }
                temp_t3 = MEM_W(0, frame.local(0x12C)) + 1;
                temp_at = temp_t3 < 0x80;
                MEM_W(0, frame.local(0x12C)) = temp_t3;
            } while (temp_at != 0);
        }
        temp_t5 = MEM_BU(0, frame.local(0x23)) + 1;
        MEM_B(0, frame.local(0x23)) = temp_t5;
        if ((temp_t5 & 0xFF) >= MEM_BU(0x64, arg0)) {
            goto block_15;
        }
        goto loop_5;
    }
block_15:;
    MEM_W(0, arg1) = (MEM_W(0, frame.local(0x128)) * 8) << 5;
    ctx->r2 = 0;
}

extern "C" void wdc_pfs_num_files(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_t3 = 0;
    MEM_W(0, frame.local(0x1C)) = 0;
    if (!(MEM_W(0, arg0) & 1)) {
        ctx->r2 = 5;
        return;
    }
    if (S32(frame.call(func_800784B0, arg0)) == 2) {
        ctx->r2 = 2;
        return;
    }
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x40)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x40)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x40));
            return;
        }
    }
    MEM_W(0, frame.local(0x44)) = 0;
    if (MEM_W(0x50, arg0) > 0) {
loop_8:;
        MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + MEM_W(0, frame.local(0x44)), S32(frame.local(0x20)));
        if (MEM_W(0, frame.local(0x40)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x40));
            return;
        }
        if (MEM_HU(0, frame.local(0x24)) != 0 && MEM_W(0, frame.local(0x20)) != 0) {
            ++MEM_W(0, frame.local(0x1C));
        }
        temp_t3 = MEM_W(0, frame.local(0x44)) + 1;
        MEM_W(0, frame.local(0x44)) = temp_t3;
        if (temp_t3 >= MEM_W(0x50, arg0)) {
            goto block_14;
        }
        goto loop_8;
    }
block_14:;
    MEM_W(0, arg2) = MEM_W(0, frame.local(0x1C));
    MEM_W(0, arg1) = MEM_W(0x50, arg0);
    ctx->r2 = 0;
}

extern "C" void wdc_pfs_allocate_file(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t arg3 = ctx->r7;
    int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const Frame frame(rdram, ctx, 0x278);
    int32_t temp_at = 0, temp_at_2 = 0, temp_at_3 = 0, temp_t1 = 0, temp_t2 = 0, temp_t3 = 0, temp_t7 = 0, temp_t9 = 0;
    MEM_W(0, frame.local(0x268)) = 0;
    MEM_W(0, frame.local(0x260)) = 0;
    MEM_B(0, frame.local(0x3A)) = 0;
    MEM_W(0, frame.local(0x34)) = 0;
    if (uint16_t(arg1) == 0 || arg2 == 0) {
        goto block_48;
    }
    MEM_W(0, frame.local(0x25C)) = (arg5 + 0xFF) / 256;
    if (!(MEM_W(0, arg0) & 1)) {
        goto block_48;
    }
    if (S32(frame.call(func_800784B0, arg0)) == 2) {
        ctx->r2 = 2;
        return;
    }
    MEM_W(0, frame.local(0x260)) = frame.call(wdc_pfs_find_file, arg0, uint16_t(arg1), arg2, arg3, arg4, arg6);
    if (MEM_W(0, frame.local(0x260)) != 0 && MEM_W(0, frame.local(0x260)) != 5) {
        ctx->r2 = MEM_W(0, frame.local(0x260));
        return;
    }
    if (MEM_W(0, arg6) != -1) {
        ctx->r2 = 9;
        return;
    }
    MEM_W(0, frame.local(0x260)) = frame.call(wdc_pfs_free_blocks, arg0, S32(frame.local(0x30)));
    if (MEM_W(0, frame.local(0x30)) < arg5) {
        ctx->r2 = 7;
        return;
    }
    if (MEM_W(0, frame.local(0x25C)) != 0) {
        MEM_W(0, frame.local(0x260)) = frame.call(wdc_pfs_find_file, arg0, 0, 0, 0, 0, arg6);
        if (MEM_W(0, frame.local(0x260)) != 0 && MEM_W(0, frame.local(0x260)) != 5) {
            ctx->r2 = MEM_W(0, frame.local(0x260));
            return;
        }
        if (MEM_W(0, arg6) == -1) {
            ctx->r2 = 8;
            return;
        }
        MEM_B(0, frame.local(0x3B)) = 0;
        if (MEM_BU(0x64, arg0) > 0) {
loop_21:;
            MEM_W(0, frame.local(0x260)) = frame.call(func_800785AC, arg0, S32(frame.local(0x15C)), 0, MEM_BU(0, frame.local(0x3B)));
            if (MEM_W(0, frame.local(0x260)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x260));
                return;
            }
            MEM_W(0, frame.local(0x260)) = frame.call(func_80072C84, arg0, S32(frame.local(0x15C)), MEM_W(0, frame.local(0x25C)), S32(frame.local(0x274)), MEM_BU(0, frame.local(0x3B)), S32(frame.local(0x270)), S32(frame.local(0x26C)));
            if (MEM_W(0, frame.local(0x260)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x260));
                return;
            }
            if (MEM_W(0, frame.local(0x274)) != -1) {
                if (MEM_W(0, frame.local(0x34)) == 0) {
                    MEM_B(0, frame.local(0x2D)) = int8_t(MEM_W(0, frame.local(0x274)));
                    MEM_B(0, frame.local(0x2C)) = MEM_BU(0, frame.local(0x3B));
                    goto block_30;
                }
                MEM_B(0x5c, frame.local(0) + MEM_W(0, frame.local(0x268)) * 2) = MEM_BU(0, frame.local(0x3B));
                MEM_B(0x5d, frame.local(0) + MEM_W(0, frame.local(0x268)) * 2) = int8_t(MEM_W(0, frame.local(0x274)));
                MEM_W(0, frame.local(0x260)) = frame.call(func_800785AC, arg0, S32(frame.local(0x5C)), 1, MEM_BU(0, frame.local(0x3A)));
                if (MEM_W(0, frame.local(0x260)) != 0) {
                    ctx->r2 = MEM_W(0, frame.local(0x260));
                    return;
                }
block_30:;
                MEM_W(0, frame.local(0x264)) = 0;
                do {
                    temp_t7 = MEM_W(0, frame.local(0x264)) * 2;
                    MEM_H(0x5c, frame.local(0) + temp_t7) = MEM_HU(0x15c, frame.local(0) + temp_t7);
                    temp_t1 = MEM_W(0, frame.local(0x264)) + 1;
                    temp_at = temp_t1 < 0x80;
                    MEM_W(0, frame.local(0x264)) = temp_t1;
                } while (temp_at != 0);
                ++MEM_W(0, frame.local(0x34));
                MEM_W(0, frame.local(0x268)) = MEM_W(0, frame.local(0x26C));
                MEM_B(0, frame.local(0x3A)) = MEM_BU(0, frame.local(0x3B));
                if (MEM_W(0, frame.local(0x270)) < MEM_W(0, frame.local(0x25C))) {
                    MEM_W(0, frame.local(0x25C)) -= MEM_W(0, frame.local(0x270));
                    goto block_35;
                }
                MEM_W(0, frame.local(0x25C)) = 0;
                goto block_36;
            }
block_35:;
            temp_t9 = MEM_BU(0, frame.local(0x3B)) + 1;
            MEM_B(0, frame.local(0x3B)) = temp_t9;
            if ((temp_t9 & 0xFF) >= MEM_BU(0x64, arg0)) {
                goto block_36;
            }
            goto loop_21;
        }
block_36:;
        if (MEM_W(0, frame.local(0x25C)) > 0 || MEM_W(0, frame.local(0x274)) == -1) {
            ctx->r2 = 3;
            return;
        }
        MEM_B(0x5c, frame.local(0) + MEM_W(0, frame.local(0x268)) * 2) = MEM_BU(0, frame.local(0x3B));
        MEM_B(0x5d, frame.local(0) + MEM_W(0, frame.local(0x268)) * 2) = int8_t(MEM_W(0, frame.local(0x274)));
        MEM_W(0, frame.local(0x260)) = frame.call(func_800785AC, arg0, S32(frame.local(0x5C)), 1, MEM_BU(0, frame.local(0x3A)));
        if (MEM_W(0, frame.local(0x260)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x260));
            return;
        }
        MEM_H(0, frame.local(0x46)) = 0;
        MEM_W(0, frame.local(0x264)) = 0;
        MEM_H(0, frame.local(0x42)) = uint16_t(MEM_BU(0, frame.local(0x2C)));
        MEM_H(0, frame.local(0x40)) = uint16_t(arg1);
        MEM_W(0, frame.local(0x3C)) = arg2;
        do {
            MEM_B(0x4c, frame.local(0) + MEM_W(0, frame.local(0x264))) = MEM_BU(0, arg3);
            temp_t3 = MEM_W(0, frame.local(0x264)) + 1;
            temp_at_2 = temp_t3 < 0x10;
            MEM_W(0, frame.local(0x264)) = temp_t3;
            ++arg3;
        } while (temp_at_2 != 0);
        MEM_W(0, frame.local(0x264)) = 0;
        do {
            MEM_B(0x48, frame.local(0) + MEM_W(0, frame.local(0x264))) = MEM_BU(0, arg4);
            temp_t2 = MEM_W(0, frame.local(0x264)) + 1;
            temp_at_3 = temp_t2 < 4;
            MEM_W(0, frame.local(0x264)) = temp_t2;
            ++arg4;
        } while (temp_at_3 != 0);
        MEM_W(0, frame.local(0x260)) = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0, arg6) + MEM_W(0x5c, arg0), S32(frame.local(0x3C)), 0);
        if (MEM_W(0, frame.local(0x260)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x260));
            return;
        }
        ctx->r2 = MEM_W(0, frame.local(0x260));
        return;
    }
block_48:;
    ctx->r2 = 5;
}

extern "C" void func_80072C84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const Frame frame(rdram, ctx, 0x50);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t4 = 0, temp_t7 = 0, temp_t8 = 0, temp_t9 = 0;
    MEM_W(0, frame.local(0x1C)) = 0;
    if (uint8_t(arg4) > 0) {
        MEM_W(0, frame.local(0x18)) = 1;
    } else {
        MEM_W(0, frame.local(0x18)) = MEM_W(0x60, arg0);
    }
    MEM_W(0, frame.local(0x4C)) = MEM_W(0, frame.local(0x18));
    if (MEM_W(0, frame.local(0x18)) < 0x80) {
loop_4:;
        if (MEM_HU(0, arg1 + MEM_W(0, frame.local(0x4C)) * 2) != 3) {
            temp_t7 = MEM_W(0, frame.local(0x4C)) + 1;
            temp_at = temp_t7 < 0x80;
            MEM_W(0, frame.local(0x4C)) = temp_t7;
            if (temp_at != 0) {
                goto loop_4;
            }
        }
    }
    if (MEM_W(0, frame.local(0x4C)) == 0x80) {
        MEM_W(0, arg3) = -1;
        goto block_22;
    }
    MEM_W(0, frame.local(0x20)) = 0;
    do {
        MEM_B(0x24, frame.local(0) + MEM_W(0, frame.local(0x20))) = 0;
        temp_t4 = MEM_W(0, frame.local(0x20)) + 1;
        temp_at_2 = temp_t4 < 0x20;
        MEM_W(0, frame.local(0x20)) = temp_t4;
    } while (temp_at_2 != 0);
    MEM_W(0, frame.local(0x48)) = MEM_W(0, frame.local(0x4C));
    MEM_W(0, arg5) = 1;
    temp_t8 = MEM_W(0, frame.local(0x4C));
    temp_t9 = temp_t8 + 1;
    MEM_W(0, frame.local(0x4C)) = temp_t9;
    MEM_W(0, frame.local(0x44)) = temp_t8;
    if (MEM_W(0, arg5) < arg2 && temp_t9 < 0x80) {
loop_12:;
        if (MEM_HU(0, arg1 + MEM_W(0, frame.local(0x4C)) * 2) == 3) {
            MEM_B(0, arg1 + MEM_W(0, frame.local(0x44)) * 2) = uint8_t(arg4);
            MEM_B(1, arg1 + MEM_W(0, frame.local(0x44)) * 2) = int8_t(MEM_W(0, frame.local(0x4C)));
            MEM_W(0, frame.local(0x1C)) = frame.call(func_80072EE8, arg0, MEM_W(0, frame.local(0x44)), S32(frame.local(0x24)), uint8_t(arg4));
            if (MEM_W(0, frame.local(0x1C)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x1C));
                return;
            }
            MEM_W(0, frame.local(0x44)) = MEM_W(0, frame.local(0x4C));
            ++MEM_W(0, arg5);
            goto block_16;
        }
block_16:;
        ++MEM_W(0, frame.local(0x4C));
        if (MEM_W(0, arg5) >= arg2 || MEM_W(0, frame.local(0x4C)) >= 0x80) {
            goto block_18;
        }
        goto loop_12;
    }
block_18:;
    MEM_W(0, arg3) = MEM_W(0, frame.local(0x48));
    if (MEM_W(0, frame.local(0x4C)) == 0x80 && MEM_W(0, arg5) < arg2) {
        MEM_W(0, arg6) = MEM_W(0, frame.local(0x44));
    } else {
        MEM_H(0, arg1 + MEM_W(0, frame.local(0x44)) * 2) = 1;
        MEM_W(0, frame.local(0x1C)) = frame.call(func_80072EE8, arg0, MEM_W(0, frame.local(0x44)), S32(frame.local(0x24)), uint8_t(arg4));
        MEM_W(0, arg6) = 0;
    }
block_22:;
    ctx->r2 = MEM_W(0, frame.local(0x1C));
}

extern "C" void func_80072EE8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp24 = 0, sp20 = 0, temp_at = 0, temp_t5 = 0, temp_v0 = 0;
    sp20 = 0;
    MEM_B(0x65, arg0) = uint8_t(arg3);
    sp20 = frame.call(func_800788CC, arg0);
    if (sp20 != 0) {
        ctx->r2 = sp20;
        return;
    }
    sp24 = 0;
loop_3:;
    sp20 = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), arg1 * 8 + sp24, arg2, 0);
    if (sp20 == 0) {
        temp_t5 = sp24 + 1;
        temp_at = temp_t5 < 8;
        sp24 = temp_t5;
        if (temp_at != 0) {
            goto loop_3;
        }
    }
    MEM_B(0x65, arg0) = 0U;
    temp_v0 = frame.call(func_800788CC, arg0);
    sp20 = temp_v0;
    ctx->r2 = temp_v0;
}

extern "C" void func_80072FB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t7 = 0;
    const int32_t temp_t9 = MEM_BU(0, arg3);
    if (MEM_BU(0, arg1) != temp_t9) {
        MEM_B(0, arg1) = temp_t9;
        const int32_t temp_v0 = frame.call(func_800785AC, arg0, arg2, 0, MEM_BU(0, arg1));
        const int32_t sp1C = temp_v0;
        if (sp1C != 0) {
            ctx->r2 = sp1C;
            return;
        }
    }
    MEM_H(0, arg3) = MEM_HU(0, arg2 + MEM_BU(1, arg3) * 2);
    if (MEM_HU(0, arg3) < MEM_W(0x60, arg0) || MEM_BU(0, arg3) >= MEM_BU(0x64, arg0) || (temp_t7 = MEM_BU(1, arg3), temp_t7 <= 0) || temp_t7 >= 0x80) {
        if (MEM_HU(0, arg3) == 1) {
            ctx->r2 = 5;
            return;
        }
        ctx->r2 = 3;
        return;
    }
    ctx->r2 = 0;
}

extern "C" void wdc_pfs_read_write_file(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x158);
    int32_t temp_t5 = 0, var_v0 = 0, temp_t5_2 = 0;
    if (arg1 >= MEM_W(0x50, arg0) || arg1 < 0) {
        ctx->r2 = 5;
        return;
    }
    if (arg4 <= 0 || arg4 & 0x1F) {
        ctx->r2 = 5;
        return;
    }
    if (arg3 < 0 || arg3 & 0x1F) {
        ctx->r2 = 5;
        return;
    }
    if (!(MEM_W(0, arg0) & 1)) {
        ctx->r2 = 5;
        return;
    }
    if (S32(frame.call(func_800784B0, arg0)) == 2) {
        ctx->r2 = 2;
        return;
    }
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x154)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x154)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x154));
            return;
        }
    }
    MEM_W(0, frame.local(0x154)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + arg1, S32(frame.local(0x134)));
    if (MEM_W(0, frame.local(0x154)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x154));
        return;
    }
    if (MEM_HU(0, frame.local(0x138)) == 0 || MEM_W(0, frame.local(0x134)) == 0) {
        ctx->r2 = 5;
        return;
    }
    if (MEM_HU(0, frame.local(0x13A)) < MEM_W(0x60, arg0) || MEM_BU(0, frame.local(0x13A)) >= MEM_BU(0x64, arg0) || MEM_BU(0, frame.local(0x13B)) <= 0 || MEM_BU(0, frame.local(0x13B)) >= 0x80) {
        if (MEM_HU(0, frame.local(0x13A)) == 1) {
            ctx->r2 = 5;
            return;
        }
        ctx->r2 = 3;
        return;
    }
    if (uint8_t(arg2) == 0 && !(MEM_BU(0, frame.local(0x13C)) & 2)) {
        ctx->r2 = 6;
        return;
    }
    MEM_B(0, frame.local(0x23)) = 0xFF;
    MEM_W(0, frame.local(0x2C)) = arg3 / 32;
    MEM_H(0, frame.local(0x30)) = MEM_HU(0, frame.local(0x13A));
    if (MEM_W(0, frame.local(0x2C)) >= 8) {
loop_32:;
        MEM_W(0, frame.local(0x154)) = frame.call(func_80072FB0, arg0, S32(frame.local(0x23)), S32(frame.local(0x34)), S32(frame.local(0x30)));
        if (MEM_W(0, frame.local(0x154)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x154));
            return;
        }
        MEM_W(0, frame.local(0x2C)) -= 8;
        if (MEM_W(0, frame.local(0x2C)) < 8) {
            goto block_35;
        }
        goto loop_32;
    }
block_35:;
    temp_t5 = arg4 / 32;
    MEM_W(0, frame.local(0x28)) = temp_t5;
    MEM_W(0, frame.local(0x24)) = arg5;
    if (temp_t5 > 0) {
loop_36:;
        if (MEM_W(0, frame.local(0x2C)) == 8) {
            MEM_W(0, frame.local(0x154)) = frame.call(func_80072FB0, arg0, S32(frame.local(0x23)), S32(frame.local(0x34)), S32(frame.local(0x30)));
            if (MEM_W(0, frame.local(0x154)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x154));
                return;
            }
            MEM_W(0, frame.local(0x2C)) = 0;
            goto block_40;
        }
block_40:;
        if (MEM_BU(0x65, arg0) != MEM_BU(0, frame.local(0x30))) {
            MEM_B(0x65, arg0) = MEM_BU(0, frame.local(0x30));
            MEM_W(0, frame.local(0x154)) = frame.call(func_800788CC, arg0);
            if (MEM_W(0, frame.local(0x154)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x154));
                return;
            }
        }
        temp_t5_2 = MEM_BU(0, frame.local(0x31)) * 8 + MEM_W(0, frame.local(0x2C));
        MEM_H(0, frame.local(0x20)) = temp_t5_2;
        if (uint8_t(arg2) == 0) {
            var_v0 = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), temp_t5_2 & 0xFFFF, MEM_W(0, frame.local(0x24)));
        } else {
            var_v0 = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_HU(0, frame.local(0x20)), MEM_W(0, frame.local(0x24)), 0);
        }
        MEM_W(0, frame.local(0x154)) = var_v0;
        if (MEM_W(0, frame.local(0x154)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x154));
            return;
        }
        MEM_W(0, frame.local(0x28)) -= 1;
        MEM_W(0, frame.local(0x24)) += 0x20;
        ++MEM_W(0, frame.local(0x2C));
        if (MEM_W(0, frame.local(0x28)) <= 0) {
            goto block_49;
        }
        goto loop_36;
    }
block_49:;
    if (uint8_t(arg2) == 1 && !(MEM_BU(0, frame.local(0x13C)) & 2)) {
        MEM_B(0, frame.local(0x13C)) |= 2;
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x154)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x154)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x154));
            return;
        }
        MEM_W(0, frame.local(0x154)) = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + arg1, S32(frame.local(0x134)), 0);
        if (MEM_W(0, frame.local(0x154)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x154));
            return;
        }
        goto block_55;
    }
block_55:;
    ctx->r2 = 0;
}

extern "C" void func_800734D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x68);
    int32_t temp_at = 0, temp_t4 = 0;
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x1C)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x1C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x1C));
            return;
        }
    }
    MEM_W(0, frame.local(0x1C)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 1, S32(frame.local(0x40)));
    if (MEM_W(0, frame.local(0x1C)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x1C));
        return;
    }
    frame.call(func_80077C3C, S32(frame.local(0x40)), S32(frame.local(0x62)), S32(frame.local(0x60)));
    MEM_W(0, frame.local(0x18)) = S32(frame.local(0x40));
    if (MEM_HU(0x1c, S32(frame.local(0x40))) != MEM_HU(0, frame.local(0x62)) || MEM_HU(0x1e, S32(frame.local(0x40))) != MEM_HU(0, frame.local(0x60))) {
        MEM_W(0, frame.local(0x1C)) = frame.call(func_800780BC, arg0, MEM_W(0, frame.local(0x18)));
        if (MEM_W(0, frame.local(0x1C)) == 0xA) {
            MEM_W(0, frame.local(0x1C)) = frame.call(func_80077CA4, arg0, MEM_W(0, frame.local(0x18)), S32(frame.local(0x20)));
            if (MEM_W(0, frame.local(0x1C)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x1C));
                return;
            }
            MEM_W(0, frame.local(0x18)) = S32(frame.local(0x20));
            goto block_13;
        }
        if (MEM_W(0, frame.local(0x1C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x1C));
            return;
        }
        goto block_13;
    }
block_13:;
    if (!(MEM_HU(0x18, MEM_W(0, frame.local(0x18))) & 1)) {
        MEM_W(0, frame.local(0x1C)) = frame.call(func_80077CA4, arg0, MEM_W(0, frame.local(0x18)), S32(frame.local(0x20)));
        if (MEM_W(0, frame.local(0x1C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x1C));
            return;
        }
        MEM_W(0, frame.local(0x18)) = S32(frame.local(0x20));
        if (!(MEM_HU(0x18, S32(frame.local(0x20))) & 1)) {
            ctx->r2 = 0xB;
            return;
        }
        goto block_18;
    }
block_18:;
    MEM_W(0, frame.local(0x64)) = 0;
    do {
        MEM_B(0xc, arg0 + MEM_W(0, frame.local(0x64))) = MEM_BU(0, MEM_W(0, frame.local(0x18)) + MEM_W(0, frame.local(0x64)));
        temp_t4 = MEM_W(0, frame.local(0x64)) + 1;
        temp_at = temp_t4 < 0x20;
        MEM_W(0, frame.local(0x64)) = temp_t4;
    } while (temp_at != 0);
    MEM_W(0x4c, arg0) = MEM_BU(0x1b, MEM_W(0, frame.local(0x18)));
    MEM_B(0x64, arg0) = MEM_BU(0x1a, MEM_W(0, frame.local(0x18)));
    MEM_W(0x60, arg0) = MEM_BU(0x64, arg0) * 2 + 3;
    MEM_W(0x50, arg0) = 0x10;
    MEM_W(0x54, arg0) = 8;
    MEM_W(0x58, arg0) = MEM_BU(0x64, arg0) * 8 + 8;
    MEM_W(0x5c, arg0) = MEM_W(0x58, arg0) + MEM_BU(0x64, arg0) * 8;
    MEM_W(0, frame.local(0x1C)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 7, arg0 + 0x2C);
    if (MEM_W(0, frame.local(0x1C)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x1C));
        return;
    }
    ctx->r2 = 0;
}

extern "C" void wdc_motor_stop(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x50);
    int32_t result1 = 0, temp_t5 = 0;
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    if (MEM_W(0, S32(D_80099E30) + MEM_W(8, arg0) * 4) == 0) {
        return;
    }
    frame.call(func_800759D0);
    MEM_B(0, D_800DFE00) = 3;
    frame.call(func_80075A40, 1, (MEM_W(8, arg0) << 6) + S32(D_800E22A0));
    frame.call(osRecvMesg_recomp, MEM_W(4, arg0), 0, 1);
    MEM_W(0, frame.local(0x48)) = frame.call(func_80075A40, 0, D_800E24E0);
    frame.call(osRecvMesg_recomp, MEM_W(4, arg0), 0, 1);
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    if (MEM_W(8, arg0) != 0) {
        MEM_W(0, frame.local(0x4C)) = 0;
        if (MEM_W(8, arg0) > 0) {
            do {
                temp_t5 = MEM_W(0, frame.local(0x4C)) + 1;
                MEM_W(0, frame.local(0x4C)) = temp_t5;
                ++MEM_W(0, frame.local(0x44));
            } while (temp_t5 < MEM_W(8, arg0));
        }
    }
    int32_t var_t0 = MEM_W(0, frame.local(0x44));
    int32_t var_t8 = S32(frame.local(0x1C));
    const int32_t temp_t1 = var_t0 + 0x24;
    do {
        const int32_t temp_at = S32(load_unaligned(rdram, var_t0, 0));
        var_t0 += 0xC;
        var_t8 += 0xC;
        MEM_W(-0xc, var_t8) = temp_at;
        MEM_W(-8, var_t8) = S32(load_unaligned(rdram, var_t0, -8));
        MEM_W(-4, var_t8) = S32(load_unaligned(rdram, var_t0, -4));
    } while (var_t0 != temp_t1);
    MEM_W(0, var_t8) = S32(load_unaligned(rdram, var_t0, 0));
    const int32_t temp_t4 = (MEM_BU(0, frame.local(0x1E)) & 0xC0) >> 4;
    MEM_W(0, frame.local(0x48)) = temp_t4;
    if (temp_t4 == 0 && (result1 = frame.call(func_80079B10, D_800E24A0), result1 != MEM_BU(0, frame.local(0x42)))) {
        MEM_W(0, frame.local(0x48)) = 4;
    }
    frame.call(func_80075A14);
}

extern "C" void wdc_motor_start(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x50);
    int32_t result1 = 0, temp_t5 = 0;
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    if (MEM_W(0, S32(D_80099E30) + MEM_W(8, arg0) * 4) == 0) {
        return;
    }
    frame.call(func_800759D0);
    MEM_B(0, D_800DFE00) = 3;
    frame.call(func_80075A40, 1, (MEM_W(8, arg0) << 6) + S32(D_800E23A0));
    frame.call(osRecvMesg_recomp, MEM_W(4, arg0), 0, 1);
    MEM_W(0, frame.local(0x48)) = frame.call(func_80075A40, 0, D_800E24E0);
    frame.call(osRecvMesg_recomp, MEM_W(4, arg0), 0, 1);
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    if (MEM_W(8, arg0) != 0) {
        MEM_W(0, frame.local(0x4C)) = 0;
        if (MEM_W(8, arg0) > 0) {
            do {
                temp_t5 = MEM_W(0, frame.local(0x4C)) + 1;
                MEM_W(0, frame.local(0x4C)) = temp_t5;
                ++MEM_W(0, frame.local(0x44));
            } while (temp_t5 < MEM_W(8, arg0));
        }
    }
    int32_t var_t0 = MEM_W(0, frame.local(0x44));
    int32_t var_t8 = S32(frame.local(0x1C));
    const int32_t temp_t1 = var_t0 + 0x24;
    do {
        const int32_t temp_at = S32(load_unaligned(rdram, var_t0, 0));
        var_t0 += 0xC;
        var_t8 += 0xC;
        MEM_W(-0xc, var_t8) = temp_at;
        MEM_W(-8, var_t8) = S32(load_unaligned(rdram, var_t0, -8));
        MEM_W(-4, var_t8) = S32(load_unaligned(rdram, var_t0, -4));
    } while (var_t0 != temp_t1);
    MEM_W(0, var_t8) = S32(load_unaligned(rdram, var_t0, 0));
    const int32_t temp_t4 = (MEM_BU(0, frame.local(0x1E)) & 0xC0) >> 4;
    MEM_W(0, frame.local(0x48)) = temp_t4;
    if (temp_t4 == 0 && (result1 = frame.call(func_80079B10, D_800E24C0), result1 != MEM_BU(0, frame.local(0x42)))) {
        MEM_W(0, frame.local(0x48)) = 4;
    }
    frame.call(func_80075A14);
}

extern "C" void func_80073A70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0, temp_at_2 = 0, temp_at_3 = 0;
    MEM_W(0, frame.local(0x18)) = 0;
    MEM_W(0, frame.local(0x44)) = arg3;
    do {
        MEM_W(0, arg3 + MEM_W(0, frame.local(0x18)) * 4) = 0;
        const int32_t temp_t2 = MEM_W(0, frame.local(0x18)) + 1;
        temp_at = temp_t2 < 0xF;
        MEM_W(0, frame.local(0x18)) = temp_t2;
    } while (temp_at != 0);
    MEM_W(0x3c, arg3) = 1;
    MEM_B(0, frame.local(0x1C)) = 0xFF;
    MEM_B(0, frame.local(0x1D)) = 0x23;
    MEM_B(0, frame.local(0x1E)) = 1;
    MEM_B(0, frame.local(0x1F)) = 3;
    const int32_t temp_v0 = frame.call(func_80079A60, uint16_t(arg1));
    MEM_B(0, frame.local(0x42)) = 0xFF;
    MEM_H(0, frame.local(0x20)) = temp_v0 | (uint16_t(arg1) << 5);
    MEM_W(0, frame.local(0x18)) = 0;
    do {
        MEM_B(0x22, frame.local(0) + MEM_W(0, frame.local(0x18))) = MEM_BU(0, arg2);
        const int32_t temp_t0 = MEM_W(0, frame.local(0x18)) + 1;
        temp_at_2 = temp_t0 < 0x20;
        MEM_W(0, frame.local(0x18)) = temp_t0;
        ++arg2;
    } while (temp_at_2 != 0);
    if (arg0 != 0) {
        MEM_W(0, frame.local(0x18)) = 0;
        if (arg0 > 0) {
            do {
                MEM_B(0, MEM_W(0, frame.local(0x44))) = 0;
                const int32_t temp_t6 = MEM_W(0, frame.local(0x18)) + 1;
                temp_at_3 = temp_t6 < arg0;
                MEM_W(0, frame.local(0x18)) = temp_t6;
                ++MEM_W(0, frame.local(0x44));
            } while (temp_at_3 != 0);
        }
    }
    int32_t var_t9 = S32(frame.local(0x1C));
    const int32_t temp_t1 = var_t9 + 0x24;
    int32_t var_t7 = MEM_W(0, frame.local(0x44));
    do {
        const int32_t temp_at_4 = MEM_W(0, var_t9);
        var_t9 += 0xC;
        var_t7 += 0xC;
        store_unaligned(rdram, var_t7, -0xc, temp_at_4);
        store_unaligned(rdram, var_t7, -8, MEM_W(-8, var_t9));
        store_unaligned(rdram, var_t7, -4, MEM_W(-4, var_t9));
    } while (var_t9 != temp_t1);
    store_unaligned(rdram, var_t7, 0, MEM_W(0, var_t9));
    const int32_t temp_t3 = MEM_W(0, frame.local(0x44)) + 0x28;
    MEM_W(0, frame.local(0x44)) = temp_t3;
    MEM_B(0, temp_t3) = 0xFE;
}

extern "C" void wdc_motor_init(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0, temp_at_2 = 0, temp_at_3 = 0;
    MEM_W(4, arg1) = arg0;
    MEM_W(8, arg1) = arg2;
    MEM_W(0, arg1) = 0;
    MEM_B(0x65, arg1) = 0x80;
    MEM_W(0, frame.local(0x44)) = 0;
    do {
        MEM_B(0x20, frame.local(0) + MEM_W(0, frame.local(0x44))) = 0xFE;
        const int32_t temp_t7 = MEM_W(0, frame.local(0x44)) + 1;
        temp_at = temp_t7 < 0x20;
        MEM_W(0, frame.local(0x44)) = temp_t7;
    } while (temp_at != 0);
    MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_write, arg0, arg2, 0x400, S32(frame.local(0x20)), 0);
    if (MEM_W(0, frame.local(0x40)) == 2) {
        MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_write, arg0, arg2, 0x400, S32(frame.local(0x20)), 0);
    }
    if (MEM_W(0, frame.local(0x40)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x40));
        return;
    }
    MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_read, arg0, arg2, 0x400, S32(frame.local(0x20)));
    if (MEM_W(0, frame.local(0x40)) == 2) {
        MEM_W(0, frame.local(0x40)) = 4;
    }
    if (MEM_W(0, frame.local(0x40)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x40));
        return;
    }
    if (MEM_BU(0x1f, S32(frame.local(0x20))) == 0xFE) {
        ctx->r2 = 0xB;
        return;
    }
    MEM_W(0, frame.local(0x44)) = 0;
    do {
        MEM_B(0x20, frame.local(0) + MEM_W(0, frame.local(0x44))) = 0x80;
        const int32_t temp_t9 = MEM_W(0, frame.local(0x44)) + 1;
        temp_at_2 = temp_t9 < 0x20;
        MEM_W(0, frame.local(0x44)) = temp_t9;
    } while (temp_at_2 != 0);
    MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_write, arg0, arg2, 0x400, S32(frame.local(0x20)), 0);
    if (MEM_W(0, frame.local(0x40)) == 2) {
        MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_write, arg0, arg2, 0x400, S32(frame.local(0x20)), 0);
    }
    if (MEM_W(0, frame.local(0x40)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x40));
        return;
    }
    MEM_W(0, frame.local(0x40)) = frame.call(wdc_pak_read, arg0, arg2, 0x400, S32(frame.local(0x20)));
    if (MEM_W(0, frame.local(0x40)) == 2) {
        MEM_W(0, frame.local(0x40)) = 4;
    }
    if (MEM_W(0, frame.local(0x40)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x40));
        return;
    }
    if (MEM_BU(0x1f, S32(frame.local(0x20))) != 0x80) {
        ctx->r2 = 0xB;
        return;
    }
    if (MEM_W(0, S32(D_80099E30) + arg2 * 4) == 0) {
        MEM_W(0, frame.local(0x44)) = 0;
        do {
            MEM_B(0, S32(D_800E24C0) + MEM_W(0, frame.local(0x44))) = 1;
            MEM_B(0, S32(D_800E24A0) + MEM_W(0, frame.local(0x44))) = 0;
            const int32_t temp_t4 = MEM_W(0, frame.local(0x44)) + 1;
            temp_at_3 = temp_t4 < 0x20;
            MEM_W(0, frame.local(0x44)) = temp_t4;
        } while (temp_at_3 != 0);
        frame.call(func_80073A70, arg2, 0x600, D_800E24C0, (arg2 << 6) + S32(D_800E23A0));
        frame.call(func_80073A70, arg2, 0x600, D_800E24A0, (arg2 << 6) + S32(D_800E22A0));
        MEM_W(0, S32(D_80099E30) + arg2 * 4) = 1;
    }
    ctx->r2 = 0;
}

extern "C" void osContStartQuery_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = 0;
    frame.call(func_800759D0);
    if (MEM_BU(0, D_800DFE00) != 0) {
        frame.call(func_8006FBB0, 0);
        sp1C = frame.call(func_80075A40, 1, D_800DFDC0);
        frame.call(osRecvMesg_recomp, arg0, 0, 1);
    }
    const int32_t temp_v0 = frame.call(func_80075A40, 0, D_800DFDC0);
    sp1C = temp_v0;
    MEM_B(0, D_800DFE00) = 0;
    frame.call(func_80075A14);
}

extern "C" void osContGetQuery_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8006FAE0, S32(frame.local(0x1F)), arg0);
}

extern "C" void func_80073F80(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t temp_s0 = 0, temp_s2 = 0, var_s1 = 0;
    temp_s0 = frame.call(__osDisableInt_recomp);
    if (arg0 == 0) {
        arg0 = MEM_W(0, D_80099E60);
    } else if (MEM_HU(0x10, arg0) != 1) {
        frame.call(func_80074EF0, MEM_W(8, arg0), arg0);
    }
    if (MEM_W(0, D_80099E5C) == arg0) {
        MEM_W(0, D_80099E5C) = MEM_W(0xc, MEM_W(0, D_80099E5C));
    } else {
        var_s1 = MEM_W(0, D_80099E5C);
        if (MEM_W(4, var_s1) != -1) {
loop_7:;
            temp_s2 = MEM_W(0xc, var_s1);
            if (temp_s2 == arg0) {
                MEM_W(0xc, var_s1) = MEM_W(0xc, arg0);
            } else {
                var_s1 = temp_s2;
                if (MEM_W(4, var_s1) != -1) {
                    goto loop_7;
                }
            }
        }
    }
    if (arg0 == MEM_W(0, D_80099E60)) {
        frame.call(func_800756B4);
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
}
