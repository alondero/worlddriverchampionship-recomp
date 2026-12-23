#include "drafts.h"

extern "C" void func_80024018(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F1E0);
}

extern "C" void func_80024038(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8002AC60, 2, 0, 0x82, 0, D_8009AAFC);
    MEM_W(0, D_8007ED40) = MEM_W(0, D_8007ED50);
    frame.call(func_80023F1C);
    frame.call(func_8002D730);
    MEM_W(0, D_8007ED60) = 0;
}

extern "C" void func_80024094(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v1 = MEM_W(0, D_8007ED40);
    MEM_W(0, D_8007ED40) = temp_v1 + 8;
    MEM_W(4, temp_v1) = 0;
    MEM_W(0, temp_v1) = 0x1A000000;
    if (MEM_W(0, D_8007EDB8) == 0) {
        frame.call(func_8002523C);
    }
    const int32_t temp_t0 = (MEM_W(0, D_8007ED40) - MEM_W(0, D_8007ED50)) >> 3;
    if (MEM_W(0, D_8007ED70) < temp_t0) {
        MEM_W(0, D_8007ED70) = temp_t0;
    }
    const int32_t temp_t3 = (MEM_W(0, D_8007FD30) ^ 1) * 4;
    MEM_W(0, S32(D_800B4BB8) + temp_t3) = temp_t0;
    MEM_W(0, S32(D_800B4BC8) + temp_t3) = MEM_W(0, D_8007ED54) - (((MEM_W(0, D_8007FE70) & ~7) - MEM_W(0, D_8007ED50)) >> 3);
    frame.call(osInvalDCache_recomp, MEM_W(0, D_8007FE70), 0x2000);
    frame.call(wdc_sp_yield);
}

extern "C" void func_80024178(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, D_800B2B40, D_800B2B58, 0x200);
    frame.call(wdc_set_event, 0xB, D_800B2B40, D_800AAAC8);
}

extern "C" void func_800241C0(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007EDBC) = 3;
}

extern "C" void func_800241D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_8002D198, 8);
    const int32_t temp_a0 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_a0 + 8;
    MEM_W(0, temp_a0) = 0x0E000000;
    MEM_W(4, temp_a0) = temp_v0 & 0xFFFFFF;
    MEM_W(0, temp_v0) = 0xE7000000;
    MEM_W(4, temp_v0) = 0;
    MEM_W(0xc, temp_v0) = 0x300000;
    MEM_W(8, temp_v0) = 0xE3000A01;
    MEM_W(0x10, temp_v0) = 0xF7000000;
    const int32_t temp_t6 = (((arg4 << 8) & 0xF800) | ((arg5 * 8) & 0x7C0) | ((arg6 >> 2) & 0x3E) | 1) & 0xFFFF;
    MEM_W(0x14, temp_v0) = temp_t6 | (temp_t6 << 0x10);
    MEM_W(0x1c, temp_v0) = ((arg0 & 0x3FF) << 0xE) | ((arg1 & 0x3FF) * 4);
    MEM_W(0x18, temp_v0) = (((arg0 + arg2 - 1) & 0x3FF) << 0xE) | 0xF6000000 | (((arg1 + arg3 - 1) & 0x3FF) * 4);
    MEM_W(0x20, temp_v0) = 0xE7000000;
    MEM_W(0x24, temp_v0) = 0;
    MEM_W(0x28, temp_v0) = 0xE3000A01;
    MEM_W(0x2c, temp_v0) = 0;
    MEM_W(0x30, temp_v0) = 0xDF000000;
    MEM_W(0x34, temp_v0) = 0;
}

extern "C" void func_8002430C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_800241D4, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)), arg0, arg1, arg2);
}

extern "C" void func_80024364(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const int32_t arg7 = MEM_W(0x1c, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_8002D198, 0xA);
    const int32_t temp_a0 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_a0 + 8;
    MEM_W(0, temp_a0) = 0x0E000000;
    MEM_W(4, temp_a0) = temp_v0 & 0xFFFFFF;
    MEM_W(0, temp_v0) = 0xE7000000;
    MEM_W(4, temp_v0) = 0;
    MEM_W(0xc, temp_v0) = -1;
    MEM_W(8, temp_v0) = 0xDDFFFFFF;
    MEM_W(0x10, temp_v0) = 0xEF082CC0;
    MEM_W(0x14, temp_v0) = 0x504344;
    MEM_W(0x18, temp_v0) = 0xFCFFFFFF;
    MEM_W(0x1c, temp_v0) = 0xFFFDF6FB;
    MEM_W(0x20, temp_v0) = 0xFA001700;
    MEM_W(0x24, temp_v0) = (arg4 << 0x18) | ((arg5 & 0xFF) << 0x10) | ((arg6 & 0xFF) << 8) | (arg7 & 0xFF);
    MEM_W(0x2c, temp_v0) = ((arg0 & 0x3FF) << 0xE) | ((arg1 & 0x3FF) * 4);
    MEM_W(0x28, temp_v0) = (((arg0 + arg2) & 0x3FF) << 0xE) | 0xF6000000 | (((arg1 + arg3) & 0x3FF) * 4);
    MEM_W(0x30, temp_v0) = 0xE7000000;
    MEM_W(0x34, temp_v0) = 0;
    MEM_W(0x38, temp_v0) = 0xE3001801;
    MEM_W(0x3c, temp_v0) = MEM_W(0, D_8007D784);
    MEM_W(0x40, temp_v0) = 0xDF000000;
    MEM_W(0x44, temp_v0) = 0;
}

extern "C" void func_800244D0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_8002D198, 6);
    const int32_t temp_a0 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_a0 + 8;
    MEM_W(0, temp_a0) = 0x0E000000;
    MEM_W(4, temp_a0) = temp_v0 & 0xFFFFFF;
    MEM_W(0, temp_v0) = 0xE7000000;
    MEM_W(4, temp_v0) = 0;
    MEM_W(0xc, temp_v0) = -1;
    MEM_W(8, temp_v0) = 0xDDFFFFFF;
    MEM_W(0x10, temp_v0) = 0xEF082CC0;
    MEM_W(0x14, temp_v0) = 0x0F054044;
    MEM_W(0x18, temp_v0) = 0xFCFFFFFF;
    MEM_W(0x1c, temp_v0) = 0xFFFF7DBE;
    MEM_W(0x24, temp_v0) = 0;
    MEM_W(0x20, temp_v0) = ((MEM_W(0, MEM_W(0, D_8007D75C)) & 0x3FF) << 0xE) | 0xF6000000 | ((MEM_W(4, MEM_W(0, D_8007D75C)) & 0x3FF) * 4);
    MEM_W(0x28, temp_v0) = 0xDF000000;
    MEM_W(0x2c, temp_v0) = 0;
}

extern "C" void func_800245AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_a2 = arg2;
    int32_t var_a3 = arg3;
    if (var_a2 < 0) {
        var_a2 = 0;
    }
    if (var_a3 < 0) {
        var_a3 = 0;
    }
    arg2 = var_a2;
    arg3 = var_a3;
    const int32_t temp_v0 = frame.call(func_8002D198, 3);
    MEM_W(0, D_8007EDC4) = temp_v0;
    const int32_t temp_a0 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_a0 + 8;
    MEM_W(0, temp_a0) = 0x0E000000;
    MEM_W(4, temp_a0) = temp_v0 & 0xFFFFFF;
    MEM_W(0, temp_v0) = 0xE7000000;
    MEM_W(4, temp_v0) = 0;
    MEM_W(8, temp_v0) = ((TRUNC_W_S(float(arg0) * 4.0f) & 0xFFF) << 0xC) | 0xED000000 | (TRUNC_W_S(float(arg1) * 4.0f) & 0xFFF);
    MEM_W(0xc, temp_v0) = ((TRUNC_W_S(float(arg0 + arg2) * 4.0f) & 0xFFF) << 0xC) | (TRUNC_W_S(float(arg1 + arg3) * 4.0f) & 0xFFF);
    MEM_W(0x10, temp_v0) = 0xDF000000;
    MEM_W(0x14, temp_v0) = 0;
}

extern "C" void func_80024734(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t temp_v0 = frame.call(func_8002D198, 0xA);
    const int32_t temp_a1 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_a1 + 8;
    MEM_W(0, temp_a1) = 0x0E000000;
    MEM_W(4, temp_a1) = temp_v0 & 0xFFFFFF;
    MEM_W(0, temp_v0) = 0xE7000000;
    MEM_W(4, temp_v0) = 0;
    MEM_W(8, temp_v0) = 0xE200001C;
    MEM_W(0xc, temp_v0) = 0x55004240;
    MEM_W(0x10, temp_v0) = 0xE3000A01;
    MEM_W(0x14, temp_v0) = 0;
    const int32_t temp_a2 = temp_v0 + 0x20;
    MEM_W(0x18, temp_v0) = 0xF8000000;
    int32_t var_v1 = temp_a2;
    MEM_W(0x1c, temp_v0) = 0xFF;
    if (arg1 != 0) {
        var_v1 = temp_a2 + 8;
        MEM_W(0x20, temp_v0) = (((arg0 + arg2) & 0x3FF) << 0xE) | 0xF6000000 | (((arg1 + 1) & 0x3FF) * 4);
        MEM_W(4, temp_a2) = ((arg0 & 0x3FF) << 0xE) | ((arg1 & 0x3FF) * 4);
    }
    const int32_t temp_a0 = arg1 + arg3;
    const int32_t temp_a1_2 = arg0 + arg2;
    const int32_t temp_v0_2 = var_v1;
    if (temp_a0 < MEM_W(4, MEM_W(0, D_8007D75C)) - 1) {
        var_v1 += 8;
        MEM_W(0, temp_v0_2) = ((temp_a1_2 & 0x3FF) << 0xE) | 0xF6000000 | ((temp_a0 & 0x3FF) * 4);
        MEM_W(4, temp_v0_2) = ((arg0 & 0x3FF) << 0xE) | (((temp_a0 - 1) & 0x3FF) * 4);
    }
    const int32_t temp_v0_3 = var_v1;
    if (arg0 != 0) {
        var_v1 += 8;
        MEM_W(0, temp_v0_3) = (((arg0 + 1) & 0x3FF) << 0xE) | 0xF6000000 | ((temp_a0 & 0x3FF) * 4);
        MEM_W(4, temp_v0_3) = ((arg0 & 0x3FF) << 0xE) | ((arg1 & 0x3FF) * 4);
    }
    const int32_t temp_v0_4 = var_v1;
    if (temp_a1_2 < MEM_W(0, MEM_W(0, D_8007D75C)) - 1) {
        var_v1 += 8;
        MEM_W(0, temp_v0_4) = ((temp_a1_2 & 0x3FF) << 0xE) | 0xF6000000 | ((temp_a0 & 0x3FF) * 4);
        MEM_W(4, temp_v0_4) = (((temp_a1_2 - 1) & 0x3FF) << 0xE) | ((arg1 & 0x3FF) * 4);
    }
    MEM_W(0, var_v1) = 0xDF000000;
    MEM_W(4, var_v1) = 0;
}

extern "C" void func_80024D38(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0, D_8007D754) = MEM_W(0x10, MEM_W(0, D_8007D75C)) * MEM_W(0, D_8007EDC0) * MEM_W(4, MEM_W(0, D_8007D75C)) * 2 + MEM_W(0, D_8007D748);
    MEM_W(0, D_8007EDC0) = (MEM_W(0, D_8007EDC0) + 1) & 1;
    frame.call(func_8002AC60, 2, 0, 0x82, 0, D_8009AB10);
    const int32_t temp_t9 = MEM_W(0, S32(D_800B3830) + MEM_W(0, D_8007ED94) * 4);
    MEM_W(0, D_8007ED84) = temp_t9;
    MEM_W(0, D_8007ED88) = temp_t9;
    frame.call(func_8002D768);
    if (MEM_W(0, D_8007D7FC) != 0) {
        MEM_W(0, D_8007D77C) = 0x2000;
    } else {
        MEM_W(0, D_8007D77C) = 0;
    }
    MEM_W(0, D_8007D784) = 0x40;
    MEM_W(0, D_8007D780) = 0;
    const int32_t temp_v1 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_v1 + 8;
    MEM_W(4, temp_v1) = S32(D_8007EE50) & 0xFFFFFF;
    MEM_W(0, temp_v1) = 0x0E000000;
    const int32_t temp_v0 = frame.call(func_8002D198, 2);
    const int32_t temp_v1_2 = MEM_W(0, D_8007ED84);
    const int32_t temp_t2 = temp_v0 & 0xFFFFFF;
    MEM_W(0, D_8007ED84) = temp_v1_2 + 8;
    MEM_W(4, temp_v1_2) = temp_t2;
    MEM_W(0, temp_v1_2) = 0x0E000000;
    MEM_W(0, temp_v0) = ((MEM_W(0x10, MEM_W(0, D_8007D75C)) - 1) & 0xFFF) | 0xFF100000;
    MEM_W(4, temp_v0) = MEM_W(0, D_8007D754) & 0xFFFFFF;
    MEM_W(8, temp_v0) = 0xDF000000;
    MEM_W(0xc, temp_v0) = 0;
    frame.call(osViSetSpecialFeatures_recomp, 0x40);
    frame.call(osViSetSpecialFeatures_recomp, 0x20);
    if (MEM_BU(0, D_80099982) != 0) {
        frame.call(osViSetSpecialFeatures_recomp, 1);
    } else {
        frame.call(osViSetSpecialFeatures_recomp, 2);
    }
    MEM_W(0, D_8007ED8C) = MEM_W(0, D_8007ED84);
}

extern "C" void func_80024F08(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_v0 = (MEM_W(0, D_8007ED80) << 6) + S32(D_800B37B0);
    MEM_W(0, D_8007ED80) ^= 1;
    MEM_W(0, temp_v0) = 1;
    MEM_W(0x10, temp_v0) = S32(D_8007C780);
    MEM_W(0x14, temp_v0) = S32(D_8007D6E0) - S32(D_8007C780);
    MEM_W(0x18, temp_v0) = S32(D_800A1CD0);
    MEM_W(0x1c, temp_v0) = S32(D_800A2BE0) - S32(D_800A1CD0);
    MEM_W(4, temp_v0) = 0;
    MEM_W(0x28, temp_v0) = MEM_W(0, S32(D_800B3838));
    const int32_t temp_t9 = MEM_W(4, S32(D_800B3838));
    MEM_W(0x20, temp_v0) = 0;
    MEM_W(0x24, temp_v0) = 0;
    MEM_W(8, temp_v0) = S32(D_8007C6B0);
    MEM_W(0xc, temp_v0) = S32(D_8007C780) - S32(D_8007C6B0);
    MEM_W(0x30, temp_v0) = arg0;
    MEM_W(0x34, temp_v0) = arg1 - arg0;
    MEM_W(0x2c, temp_v0) = temp_t9;
    MEM_W(0x38, temp_v0) = MEM_W(0, D_8007ED50);
    ctx->r2 = temp_v0;
}

extern "C" void func_8002523C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0, D_8007ED84) = MEM_W(0, S32(D_800B3830) + (MEM_W(0, D_8007ED94) ^ 1) * 4);
    const int32_t temp_v1 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_v1 + 8;
    MEM_W(4, temp_v1) = 0;
    MEM_W(0, temp_v1) = 0x02000000;
    const int32_t sp18 = frame.call(func_80024F08, MEM_W(0, S32(D_800B3830) + (MEM_W(0, D_8007ED94) ^ 1) * 4), MEM_W(0, D_8007ED84));
    frame.call(func_8006F1E0);
    frame.call(osSpTaskLoad_recomp, sp18);
    frame.call(wdc_sp_start_task, sp18);
}

extern "C" void func_800252D0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0, D_8007EDB8) != 0) {
        frame.call(func_8002AC60, 2, 0, 0, 0, D_8007EE88);
        MEM_W(0, MEM_W(0, D_8007ED50)) = 0x1A000000;
        MEM_W(4, MEM_W(0, D_8007ED50)) = 0;
        frame.call(func_8006F1E0);
        frame.call(wdc_sp_yield);
        frame.call(func_800005F4);
        frame.call(func_800013DC);
        MEM_W(0, D_8007EDB8) = 0;
    }
}

extern "C" void func_80025350(uint8_t* rdram, recomp_context* ctx) {
    if (MEM_W(0, D_8007EDBC) != 0) {
        MEM_W(0, D_8007EDBC) -= 1;
    }
    MEM_W(0, D_8007ED78) = 0;
}

extern "C" void func_80025410(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t temp_t3 = 0, temp_t3_4 = 0, var_s0 = 0, temp_a2 = 0, temp_t1_3 = 0, temp_t2_4 = 0, temp_t3_6 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t7 = 0, temp_t8 = 0, temp_t9 = 0, temp_v0 = 0, temp_v1 = 0, var_a3 = 0, var_t5 = 0, temp_t3_5 = 0, temp_a3 = 0, temp_t0 = 0, temp_t1 = 0, temp_t2 = 0, temp_t3_2 = 0, var_t4 = 0;
    int64_t temp_t2_2 = 0, temp_t2_3 = 0, temp_t3_3 = 0, var_t0 = 0, var_t1 = 0;
    uint32_t temp_t0_2 = 0, temp_t1_2 = 0;
    var_s0 = MEM_W(0, arg1);
    temp_a3 = MEM_W(0, MEM_W(0, arg0));
    temp_v0 = MEM_W(4, arg0);
    var_t4 = MEM_W(8, temp_a3);
    temp_t6 = MEM_W(0xc, temp_a3);
    temp_t7 = MEM_W(0x10, temp_a3);
    if (temp_t6 > 0) {
        temp_t6_2 = (temp_t6 << 5) + var_t4;
        var_t5 = MEM_W(0, D_8007FE74);
        temp_t8 = MEM_W(4, arg2);
        temp_t9 = MEM_W(8, arg2);
        temp_a2 = MEM_W(0, arg2);
        do {
            temp_t0 = MEM_H(0xa, var_t4) * 0x10 + temp_v0;
            temp_t1 = MEM_H(8, var_t4) * 0x10 + temp_v0;
            temp_t3 = MEM_H(0xe, var_t4);
            temp_t2 = MEM_H(0xc, var_t4) * 0x10 + temp_v0;
            temp_v1 = MEM_BU(0xc, temp_t0) & MEM_BU(0xc, temp_t1) & MEM_BU(0xc, temp_t2);
            if (temp_t3 >= 0) {
                temp_t3_2 = temp_t3 * 0x10 + temp_v0;
                if (!(temp_v1 & MEM_BU(0xc, temp_t3_2))) {
                    temp_t3_3 = S64(LD(0, temp_t3_2));
                    temp_t2_2 = S64(LD(0, temp_t2));
                    var_t1 = S64(LD(0, temp_t1));
                    var_t0 = S64(LD(0, temp_t0));
                    var_t5 -= 0x50;
                    var_a3 = var_t5 ^ 0x90000004;
                    SD(temp_t3_3, 0x40, var_t5);
                    SD(temp_t3_3, 0x48, var_t5);
                    temp_t3_4 = MEM_H(0x16, var_t4);
                    SD(temp_t2_2, 0x30, var_t5);
                    SD(temp_t2_2, 0x38, var_t5);
                    MEM_W(0x48, var_t5) = U32(MEM_W(0, temp_t3_4 * 4 + temp_t7));
                    goto block_7;
                }
            } else if (temp_v1 == 0) {
                temp_t2_3 = S64(LD(0, temp_t2));
                var_t1 = S64(LD(0, temp_t1));
                var_t0 = S64(LD(0, temp_t0));
                var_t5 -= 0x40;
                var_a3 = var_t5 ^ 0x90000002;
                SD(temp_t2_3, 0x30, var_t5);
                SD(temp_t2_3, 0x38, var_t5);
block_7:;
                SD(var_t1, 0x20, var_t5);
                SD(var_t1, 0x28, var_t5);
                SD(var_t0, 0x10, var_t5);
                SD(var_t0, 0x18, var_t5);
                temp_t1_2 = U32(MEM_W(0, MEM_H(0x10, var_t4) * 4 + temp_t7));
                temp_t0_2 = U32(MEM_W(0, MEM_H(0x12, var_t4) * 4 + temp_t7));
                MEM_W(0x38, var_t5) = U32(MEM_W(0, MEM_H(0x14, var_t4) * 4 + temp_t7));
                MEM_W(0x28, var_t5) = temp_t1_2;
                MEM_W(0x18, var_t5) = temp_t0_2;
                temp_t3_5 = MEM_BU(4, var_t4);
                MEM_W(0, var_s0) = var_a3;
                var_s0 = var_t5;
                temp_t3_6 = temp_t3_5 * 4;
                temp_t1_3 = MEM_W(0, temp_t8 + temp_t3_6);
                temp_t2_4 = MEM_W(0, temp_t9 + temp_t3_6);
                MEM_W(4, var_t5) = MEM_W(0, temp_a2 + temp_t3_6);
                MEM_W(8, var_t5) = temp_t1_3;
                MEM_W(0xc, var_t5) = temp_t2_4;
            }
            var_t4 += 0x20;
        } while (var_t4 != temp_t6_2);
        MEM_W(0, D_8007FE74) = var_t5;
        MEM_W(0, var_s0) = 0x10000000;
        MEM_W(0, arg1) = var_s0;
    }
}

extern "C" void func_800255E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80025608, D_800821B0, arg0);
}

extern "C" void func_80025608(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t temp_v0 = frame.call(func_8002D198, 2);
    const int32_t temp_a2 = temp_v0;
    const int32_t sp1C = temp_v0;
    frame.call(func_80026FB0, 0, D_8007EEA0, temp_a2, 0);
    MEM_W(0, sp1C) = 0xFA001700;
    MEM_W(4, sp1C) = (MEM_BU(0x13fc, MEM_W(0, D_8007E570)) << 0x18) | (MEM_BU(0x13fd, MEM_W(0, D_8007E570)) << 0x10) | (MEM_BU(0x13fe, MEM_W(0, D_8007E570)) << 8) | ((0xFF - MEM_BU(0x13ff, MEM_W(0, D_8007E570))) & 0xFF);
    MEM_W(8, sp1C) = 0xDF000000;
    MEM_W(0xc, sp1C) = 0;
    frame.call(func_80023F88);
    frame.call(func_80025410, MEM_W(0, arg1), MEM_W(0, D_8007ED9C), MEM_W(0, arg0) + 0x11C);
    if (MEM_W(0x7c, MEM_W(0, D_8007E570)) == 0 && MEM_W(0, D_8007E574) == 2 && MEM_W(0x14, MEM_W(0, D_8007FD54)) & 2) {
        frame.call(func_8002A0CC, MEM_W(0, D_8007E570) + 0x2F4, MEM_W(0, D_8007ED9C), D_800B3840);
    }
}

extern "C" void func_80025730(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80023F88);
    MEM_W(0, D_8007EF48) = MEM_W(0xc, arg0);
    const int32_t temp_v0 = MEM_W(4, arg0);
    MEM_W(8, temp_v0) += MEM_W(0x10, arg0) * 4;
    frame.call(func_8002703C, MEM_W(0, arg0), MEM_W(0, D_8007ED9C), MEM_W(0, D_8007EDA0) - 1, MEM_W(4, arg0));
    const int32_t temp_v0_2 = MEM_W(4, arg0);
    MEM_W(8, temp_v0_2) -= MEM_W(0x10, arg0) * 4;
}

extern "C" void func_800257C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_8007EF4C) = (MEM_W(0, D_8007EF4C) & 0x80FF) | MEM_W(8, arg0);
    frame.call(func_80025800, MEM_W(0, arg0), arg0);
}

extern "C" void func_80025800(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80023F88);
    frame.call(func_8002703C, MEM_W(4, arg1), MEM_W(0, D_8007ED9C), MEM_W(0, D_8007EDA0) - 1, MEM_W(0, D_800821B0) + 0xF4);
}

extern "C" void func_80025854(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x30);
    const int32_t temp_s1 = MEM_W(4, arg0);
    const float sp28 = load_float(rdram, arg0, 8);
    frame.call(func_8002BB30, arg0, arg1);
    const float temp_f2 = load_float(rdram, arg0, 8);
    if (sp28 != temp_f2 || temp_s1 != MEM_W(4, arg0)) {
        const int32_t temp_v0 = MEM_W(4, arg0);
        const int32_t temp_v1 = MEM_W(0x1c, arg0);
        int32_t var_t0 = 0;
        const int32_t temp_s2 = temp_v1 + temp_v0 * 0x28;
        if (temp_f2 != 0.0f) {
            var_t0 = 1;
        }
        const float temp_f0 = load_float(rdram, temp_s2, 0x24);
        const int32_t temp_s1_2 = (var_t0 + temp_v0) * 0x28 + temp_v1;
        store_float(rdram, MEM_W(0x18, arg0), 0x24, (load_float(rdram, temp_s1_2, 0x24) - temp_f0) * temp_f2 + temp_f0);
        frame.call(func_8001A1C4, MEM_W(0x18, arg0) + 0x18, temp_s1_2 + 0x18, temp_s2 + 0x18, load_float(rdram, arg0, 8));
        frame.call(func_8001A1C4, MEM_W(0x18, arg0) + 0xC, temp_s1_2 + 0xC, temp_s2 + 0xC, load_float(rdram, arg0, 8));
        frame.call(func_8001A1C4, MEM_W(0x18, arg0), temp_s1_2, temp_s2, load_float(rdram, arg0, 8));
    }
}

extern "C" void func_80025968(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(0x18, arg0) > 0) {
        do {
            frame.call(func_80025854, MEM_W(0x14, arg0) + (var_s0 << 5), arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(0x18, arg0));
    }
}

extern "C" void func_800259D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002BEF4, arg0);
}

extern "C" void func_800259F4(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    arg0 = 0;
    arg1 = 0;
}

extern "C" void func_80025A04(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    arg0 = 0;
    arg1 = 0;
}

extern "C" void func_80025A14(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80036330, arg0, arg1);
    frame.call(func_8002FCF0, arg0 + 0x18, arg1);
    frame.call(func_8002FCF0, arg0 + 0x1C, arg1);
    int32_t var_s0 = 0;
    if (MEM_W(0, arg0) > 0) {
        do {
            frame.call(func_80025A04);
            ++var_s0;
        } while (var_s0 < MEM_W(0, arg0));
    }
}

extern "C" void func_80025AB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80025A04);
    frame.call(func_8002FCF0, arg0 + 0x28, arg1);
    int32_t var_s0 = 0;
    int32_t var_s1 = 0;
    if (MEM_W(0x2c, arg0) > 0) {
        do {
            frame.call(func_8002FCF0, MEM_W(0x28, arg0) + var_s0 * 4, arg1);
            frame.call(func_80025AB0, MEM_W(0, MEM_W(0x28, arg0) + var_s1), arg1);
            ++var_s0;
            var_s1 += 4;
        } while (var_s0 < MEM_W(0x2c, arg0));
        var_s0 = 0;
    }
    frame.call(func_8002FCF0, arg0 + 0x30, arg1);
    if (MEM_W(0x34, arg0) > 0) {
        do {
            frame.call(func_800259F4);
            ++var_s0;
        } while (var_s0 < MEM_W(0x34, arg0));
    }
}

extern "C" void func_80025B9C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FED8, arg0, arg1);
    if (MEM_W(0x10, arg0) != 0) {
        frame.call(func_8002FCF0, arg0 + 0x10, arg1);
        frame.call(func_80025AB0, MEM_W(0x10, arg0), arg1);
    }
    if (MEM_W(0x24, arg0) != 0) {
        frame.call(func_8002FCF0, arg0 + 0x24, arg1);
        frame.call(func_800328FC, MEM_W(0x24, arg0));
    }
    frame.call(func_8002FCF0, arg0 + 0x14, arg1);
    int32_t var_s0 = 0;
    if (MEM_W(0x18, arg0) > 0) {
        do {
            frame.call(func_80025A14, MEM_W(0x14, arg0) + (var_s0 << 5), arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(0x18, arg0));
    }
}

extern "C" void func_80026000(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_v0 = MEM_H(0, arg0);
    if (temp_v0 >= 0x191) {
        int32_t var_v1 = temp_v0;
        if (temp_v0 < 0) {
            var_v1 = -temp_v0;
        }
        const int32_t temp_v1 = var_v1 + (var_v1 >> 1) + (var_v1 >> 2);
        MEM_H(0x1a, S32(D_8007EF04)) = int16_t(MEM_H(8, arg0) - temp_v1);
        MEM_H(0x26, S32(D_8007EF04)) = int16_t(MEM_H(8, arg0) + temp_v1);
        int32_t var_v1_2 = MEM_H(2, arg0);
        if (var_v1_2 < 0) {
            var_v1_2 = -var_v1_2;
        }
        const int32_t temp_v1_2 = var_v1_2 + (var_v1_2 >> 1);
        MEM_H(0xe, S32(D_8007EF04)) = int16_t(MEM_H(0xa, arg0) - temp_v1_2);
        MEM_H(0x32, S32(D_8007EF04)) = int16_t(MEM_H(0xa, arg0) + temp_v1_2);
    } else {
        MEM_H(0x1a, S32(D_8007EF04)) = int16_t(MEM_H(8, arg0) - 0x400);
        MEM_H(0x26, S32(D_8007EF04)) = int16_t(MEM_H(8, arg0) + 0x400);
        MEM_H(0xe, S32(D_8007EF04)) = int16_t(MEM_H(0xa, arg0) - 0x200);
        MEM_H(0x32, S32(D_8007EF04)) = int16_t(MEM_H(0xa, arg0) + 0x200);
    }
    MEM_H(0x28, S32(D_8007EF04)) = int16_t((MEM_H(0x26, S32(D_8007EF04)) - MEM_H(8, arg0)) * 0x180 / MEM_H(0, arg0));
    MEM_H(0x1c, S32(D_8007EF04)) = int16_t((MEM_H(0x1a, S32(D_8007EF04)) - MEM_H(8, arg0)) * 0x180 / MEM_H(0, arg0));
    MEM_H(0x10, S32(D_8007EF04)) = int16_t((MEM_H(0xe, S32(D_8007EF04)) - MEM_H(0xa, arg0)) * 0x180 / MEM_H(2, arg0));
    MEM_H(0x34, S32(D_8007EF04)) = int16_t((MEM_H(0x32, S32(D_8007EF04)) - MEM_H(0xa, arg0)) * 0x180 / MEM_H(2, arg0));
}

extern "C" void func_80026208(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x78);
    int32_t sp74 = 0, var_s1 = 0, temp_a0_3 = 0, temp_s3 = 0, temp_s5 = 0, temp_t0_2 = 0, temp_t6 = 0, temp_t7 = 0, temp_t8_2 = 0, temp_v0_6 = 0, var_a0 = 0, var_a1_2 = 0, var_s0 = 0, var_s4 = 0, var_v1 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_t2 = 0, temp_t3 = 0, temp_t4 = 0, temp_t5 = 0, temp_v0_5 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_6 = 0, temp_v0_2 = 0, temp_a3 = 0, temp_at = 0, temp_t0 = 0, temp_t1 = 0, temp_t3_2 = 0, temp_t4_2 = 0, temp_t5_2 = 0, temp_t8 = 0, temp_t9 = 0, temp_v0_4 = 0, temp_v1_5 = 0, var_a0_2 = 0, var_a1 = 0, var_a2 = 0, var_s6 = 0, var_s7 = 0, var_t2 = 0, var_v0_2 = 0, var_v0 = 0, var_v0_3 = 0, temp_a2 = 0, temp_a3_2 = 0, temp_t6_2 = 0, temp_v0_3 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_a1 = 0, temp_s3_2 = 0, temp_s3_3 = 0, temp_v0 = 0, temp_v0_7 = 0, temp_v0_8 = 0;
    uint32_t sp44 = 0, temp_t7_2 = 0;
    frame.call(func_8002D7D0);
    sp74 = 0;
    var_v1 = S32(D_800B3B50);
    if (MEM_H(0xe, arg4) < 0) {
        var_s7 = 3;
    } else {
        var_s7 = 4;
    }
    temp_a3 = MEM_W(0, D_8007EF48);
    temp_t2 = MEM_H(0x1a, S32(D_8007EF04));
    temp_v0 = MEM_W(0, MEM_W(0, arg0));
    temp_t3 = MEM_H(0x26, S32(D_8007EF04));
    temp_t4 = MEM_H(0xe, S32(D_8007EF04));
    temp_t5 = MEM_H(0x32, S32(D_8007EF04));
    temp_t0 = MEM_W(0x10, temp_v0);
    temp_t1 = MEM_W(0x18, temp_v0);
    var_a2 = 0;
    if (var_s7 > 0) {
        var_a1 = arg4;
        do {
            ++var_a2;
            temp_v0_2 = MEM_H(8, var_a1) * 0x10 + MEM_W(4, arg0);
            temp_t8 = MEM_W(0, temp_v0_2);
            var_a1 += 2;
            MEM_W(0, var_v1) = temp_t8;
            MEM_W(4, var_v1) = MEM_W(4, temp_v0_2);
            MEM_W(8, var_v1) = MEM_W(8, temp_v0_2);
            MEM_W(0xc, var_v1) = MEM_W(0xc, temp_v0_2);
            MEM_W(0x10, var_v1) = MEM_W(0, temp_t0 + MEM_H(0xe, var_a1) * 4);
            MEM_W(0x14, var_v1) = MEM_W(0, temp_t1 + MEM_H(0x16, var_a1) * 4);
            if (temp_a3 != 0) {
                MEM_B(0x17, var_v1) = MEM_BU(0xd, temp_v0_2);
            }
            var_v0 = 0;
            if (MEM_H(0xe, var_v1) < 0x20) {
                var_v0 = 4;
            }
            temp_a0 = int16_t(MEM_HU(0, var_v1));
            if (temp_a0 < temp_t2) {
                var_v0 |= 0x10;
            } else if (temp_t3 < temp_a0) {
                var_v0 |= 1;
            }
            temp_a0_2 = MEM_H(2, var_v1);
            if (temp_t5 < temp_a0_2) {
                var_v0 |= 0x20;
            } else if (temp_a0_2 < temp_t4) {
                var_v0 |= 2;
            }
            MEM_B(0xd, var_v1) = var_v0;
            sp74 |= var_v0;
            var_v1 += 0x18;
        } while (var_a2 != var_s7);
    }
    if (sp74 == 0) {
        ctx->r2 = 0;
        return;
    }
    MEM_W(0, D_800B3850) = S32(D_800B3B50);
    MEM_W(0, D_800B3854) = S32(D_800B3B68);
    MEM_W(0, D_800B3858) = S32(D_800B3B80);
    var_s1 = S32(D_800B3850);
    if (var_s7 == 4) {
        MEM_W(0, S32(D_800B3860)) = S32(D_800B3B50);
        MEM_W(4, S32(D_800B3860)) = S32(D_800B3B80);
        MEM_W(8, S32(D_800B3860)) = S32(D_800B3B98);
        MEM_W(0, D_8007EF00) = 2;
        var_s1 = S32(D_800B3850);
    } else {
        MEM_W(0, D_8007EF00) = 1;
    }
    var_s4 = S32(D_8007EF04);
    sp44 = 0;
    var_v0_2 = MEM_W(0, D_8007EF00);
    do {
        if (MEM_BU(0, var_s4) & sp74) {
            var_s6 = var_v0_2;
            if (var_v0_2 > 0) {
                do {
                    var_a0 = MEM_W(0, var_s1);
                    var_a1_2 = MEM_W(4, var_s1);
                    temp_a3_2 = MEM_BU(0xd, MEM_W(8, var_s1));
                    temp_v0_3 = MEM_BU(0xd, var_a0);
                    temp_a2 = MEM_BU(0xd, var_a1_2);
                    if (!(temp_a3_2 & temp_v0_3 & temp_a2)) {
                        temp_v1 = MEM_BU(0, var_s4);
                        if ((temp_a3_2 | temp_v0_3 | temp_a2) & temp_v1) {
                            temp_t0_2 = var_s7 * 0x18 + S32(D_800B3B50);
                            if (temp_v0_3 & temp_v1 || !(temp_a2 & temp_v1)) {
                                do {
loop_30:;
                                    temp_t6 = MEM_W(4, var_s1);
                                    temp_t7 = MEM_W(8, var_s1);
                                    MEM_W(8, var_s1) = var_a0;
                                    MEM_W(0, var_s1) = temp_t6;
                                    MEM_W(4, var_s1) = temp_t7;
                                    var_a0 = MEM_W(0, var_s1);
                                    temp_v1_2 = MEM_BU(0, var_s4);
                                    if (MEM_BU(0xd, var_a0) & temp_v1_2) {
                                        goto loop_30;
                                    }
                                    var_a1_2 = MEM_W(4, var_s1);
                                } while (!(MEM_BU(0xd, var_a1_2) & temp_v1_2));
                            }
                            var_s0 = temp_t0_2;
                            temp_s5 = temp_t0_2 + 0x18;
                            var_s7 += 2;
                            frame.call(LOOKUP_FUNC(MEM_W(8, var_s4)), var_a0, var_a1_2, var_s4, var_s0);
                            temp_s3 = MEM_W(8, var_s1);
                            if (MEM_BU(0xd, temp_s3) & MEM_BU(0, var_s4)) {
                                frame.call(LOOKUP_FUNC(MEM_W(8, var_s4)), MEM_W(0, var_s1), temp_s3, var_s4, temp_s5);
                            } else {
                                temp_v0_4 = MEM_W(0, D_8007EF00);
                                MEM_W(0, D_8007EF00) = temp_v0_4 + 1;
                                temp_s3_2 = temp_v0_4 * 0x10 + S32(D_800B3850);
                                frame.call(LOOKUP_FUNC(MEM_W(8, var_s4)), MEM_W(8, var_s1), MEM_W(4, var_s1), var_s4, temp_s5);
                                temp_t8_2 = MEM_W(0, var_s1);
                                MEM_W(4, temp_s3_2) = temp_s5;
                                MEM_W(0, temp_s3_2) = temp_t8_2;
                                MEM_W(8, temp_s3_2) = MEM_W(8, var_s1);
                                MEM_W(0xc, temp_s3_2) = MEM_W(0xc, var_s1);
                            }
                            MEM_W(4, var_s1) = var_s0;
                            MEM_W(8, var_s1) = temp_s5;
                            var_a0_2 = 2;
                            do {
                                temp_v1_3 = MEM_H(0, var_s0);
                                var_a0_2 -= 1;
                                var_v0_3 = 0;
                                if (temp_v1_3 < MEM_H(0x1a, S32(D_8007EF04))) {
                                    var_v0_3 = 0x10;
                                } else if (MEM_H(0x26, S32(D_8007EF04)) < temp_v1_3) {
                                    var_v0_3 = 1;
                                }
                                temp_v1_4 = MEM_H(2, var_s0);
                                if (MEM_H(0x32, S32(D_8007EF04)) < temp_v1_4) {
                                    var_v0_3 |= 0x20;
                                } else if (temp_v1_4 < MEM_H(0xe, S32(D_8007EF04))) {
                                    var_v0_3 |= 2;
                                }
                                MEM_B(0xd, var_s0) = var_v0_3;
                                var_s0 += 0x18;
                            } while (var_a0_2 != 0);
                        }
                    }
                    var_s6 -= 1;
                    var_s1 += 0x10;
                } while (var_s6 > 0);
                var_s1 = S32(D_800B3850);
                var_v0_2 = MEM_W(0, D_8007EF00);
            }
        }
        var_s4 += 0xC;
        temp_t7_2 = sp44 + 1;
        temp_at = temp_t7_2 < 5U;
        sp44 = temp_t7_2;
    } while (temp_at != 0);
    temp_t6_2 = MEM_BU(4, arg4);
    sp44 = U32(temp_t6_2);
    temp_v1_5 = temp_t6_2 * 4;
    temp_t3_2 = MEM_W(0, MEM_W(0, arg2) + temp_v1_5);
    temp_t4_2 = MEM_W(0, MEM_W(4, arg2) + temp_v1_5);
    temp_t5_2 = MEM_W(0, MEM_W(8, arg2) + temp_v1_5);
    sp44 = var_v0_2;
    if (var_v0_2 > 0) {
        var_t2 = arg3;
        do {
            temp_s3_3 = MEM_W(8, var_s1);
            temp_a0_3 = MEM_W(0, var_s1);
            temp_a1 = MEM_W(4, var_s1);
            if (!(MEM_BU(0xd, temp_s3_3) & MEM_BU(0xd, temp_a0_3) & MEM_BU(0xd, temp_a1))) {
                temp_v0_5 = MEM_H(0, temp_a0_3);
                temp_v1_6 = MEM_H(2, temp_a0_3);
                if ((((MEM_H(0, temp_a1) - temp_v0_5) * (MEM_H(2, temp_s3_3) - temp_v1_6) - (MEM_H(2, temp_a1) - temp_v1_6) * (MEM_H(0, temp_s3_3) - temp_v0_5)) ^ MEM_W(0, D_8007EF58)) < -0x10) {
                    var_t2 = ((((var_t2 - 0x40) ^ 0x4BFD) & 0x3BFD) | 0x2BFD) ^ 0x1BFD;
                    MEM_W(0, MEM_W(0, arg1)) = var_t2 + 0x90000002;
                    MEM_W(0, arg1) = var_t2;
                    MEM_W(0, var_t2) = 0x10000000;
                    MEM_W(4, var_t2) = temp_t3_2;
                    MEM_W(8, var_t2) = temp_t4_2;
                    MEM_W(0xc, var_t2) = temp_t5_2;
                    temp_v0_6 = MEM_W(0, var_s1);
                    MEM_W(0x10, var_t2) = MEM_W(0, temp_v0_6);
                    MEM_W(0x14, var_t2) = MEM_W(0x14, temp_v0_6);
                    MEM_W(0x18, var_t2) = MEM_W(0x10, temp_v0_6);
                    MEM_W(0x1c, var_t2) = MEM_W(4, temp_v0_6);
                    temp_v0_7 = MEM_W(4, var_s1);
                    MEM_W(0x20, var_t2) = MEM_W(0, temp_v0_7);
                    MEM_W(0x24, var_t2) = MEM_W(0x14, temp_v0_7);
                    MEM_W(0x28, var_t2) = MEM_W(0x10, temp_v0_7);
                    MEM_W(0x2c, var_t2) = MEM_W(4, temp_v0_7);
                    temp_v0_8 = MEM_W(8, var_s1);
                    MEM_W(0x30, var_t2) = MEM_W(0, temp_v0_8);
                    MEM_W(0x34, var_t2) = MEM_W(0x14, temp_v0_8);
                    MEM_W(0x38, var_t2) = MEM_W(0x10, temp_v0_8);
                    MEM_W(0x3c, var_t2) = MEM_W(4, temp_v0_8);
                }
            }
            var_s1 += 0x10;
            temp_t9 = sp44 - 1;
            sp44 = temp_t9;
        } while (temp_t9 > 0);
        arg3 = var_t2;
    }
    ctx->r2 = arg3;
}

extern "C" void func_8002682C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    if (S32(frame.call(func_80025C70, arg0, arg1, arg2 + 4, arg3)) == 2) {
        frame.call(func_80019EC4, arg3, arg0, 0x18);
        return;
    }
    MEM_H(0, arg3) = MEM_H(2, arg2);
    int32_t var_v0 = MEM_H(0xe, arg3);
    if (var_v0 == 0) {
        var_v0 = 1;
    }
    int32_t var_v0_2 = MEM_H(2, MEM_W(0, D_8007ED60)) * MEM_H(0xa, arg3) / var_v0 + MEM_H(0xa, MEM_W(0, D_8007ED60));
    if (var_v0_2 >= 0x8000) {
        var_v0_2 = 0x7FFF;
    } else if (var_v0_2 < -0x7FFF) {
        var_v0_2 = -0x7FFF;
    }
    MEM_H(2, arg3) = var_v0_2;
    const int32_t temp_v1 = MEM_H(0, arg0);
    const int32_t temp_a0 = MEM_BU(0x14, arg0);
    const int32_t temp_t0 = ((MEM_H(2, arg2) - temp_v1) << 0xC) / (MEM_H(0, arg1) - temp_v1);
    MEM_B(0x14, arg3) = int8_t(temp_a0 + ((temp_t0 * (MEM_BU(0x14, arg1) - temp_a0)) >> 0xC));
    const int32_t temp_a1 = MEM_BU(0x15, arg0);
    MEM_B(0x15, arg3) = int8_t(temp_a1 + ((temp_t0 * (MEM_BU(0x15, arg1) - temp_a1)) >> 0xC));
    const int32_t temp_a2 = MEM_BU(0x16, arg0);
    MEM_B(0x16, arg3) = int8_t(temp_a2 + ((temp_t0 * (MEM_BU(0x16, arg1) - temp_a2)) >> 0xC));
    const int32_t temp_v0 = MEM_BU(0x17, arg0);
    MEM_B(0x17, arg3) = int8_t(temp_v0 + ((temp_t0 * (MEM_BU(0x17, arg1) - temp_v0)) >> 0xC));
}

extern "C" void func_800269FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x60);
    MEM_H(0, frame.local(0x50)) = MEM_H(0xa, arg0);
    MEM_H(0, frame.local(0x52)) = MEM_H(8, arg0);
    MEM_H(0, frame.local(0x56)) = MEM_H(0xe, arg0);
    MEM_W(0, frame.local(0x58)) = MEM_W(0x10, arg0);
    MEM_H(0, frame.local(0x38)) = MEM_H(0xa, arg1);
    MEM_H(0, frame.local(0x3A)) = MEM_H(8, arg1);
    MEM_H(0, frame.local(0x3E)) = MEM_H(0xe, arg1);
    MEM_W(0, frame.local(0x40)) = MEM_W(0x10, arg1);
    if (S32(frame.call(func_80025C70, S32(frame.local(0x48)), S32(frame.local(0x30)), arg2 + 4, arg3)) == 2) {
        frame.call(func_80019EC4, arg3, arg0, 0x18);
        return;
    }
    const int32_t temp_t6 = MEM_H(0xa, arg3);
    MEM_H(0xa, arg3) = MEM_H(8, arg3);
    MEM_H(8, arg3) = temp_t6;
    int32_t var_v0 = MEM_H(0xe, arg3);
    if (var_v0 == 0) {
        var_v0 = 1;
    }
    int32_t var_v0_2 = MEM_H(0, MEM_W(0, D_8007ED60)) * MEM_H(8, arg3) / var_v0 + MEM_H(8, MEM_W(0, D_8007ED60));
    if (var_v0_2 >= 0x8000) {
        var_v0_2 = 0x7FFF;
    } else if (var_v0_2 < -0x7FFF) {
        var_v0_2 = -0x7FFF;
    }
    MEM_H(0, arg3) = var_v0_2;
    MEM_H(2, arg3) = MEM_H(2, arg2);
    const int32_t temp_v1 = MEM_H(2, arg0);
    const int32_t temp_a0 = MEM_BU(0x14, arg0);
    const int32_t temp_t0 = ((MEM_H(2, arg2) - temp_v1) << 0xC) / (MEM_H(2, arg1) - temp_v1);
    MEM_B(0x14, arg3) = int8_t(temp_a0 + ((temp_t0 * (MEM_BU(0x14, arg1) - temp_a0)) >> 0xC));
    const int32_t temp_a1 = MEM_BU(0x15, arg0);
    MEM_B(0x15, arg3) = int8_t(temp_a1 + ((temp_t0 * (MEM_BU(0x15, arg1) - temp_a1)) >> 0xC));
    const int32_t temp_a2 = MEM_BU(0x16, arg0);
    MEM_B(0x16, arg3) = int8_t(temp_a2 + ((temp_t0 * (MEM_BU(0x16, arg1) - temp_a2)) >> 0xC));
    const int32_t temp_v0 = MEM_BU(0x17, arg0);
    MEM_B(0x17, arg3) = int8_t(temp_v0 + ((temp_t0 * (MEM_BU(0x17, arg1) - temp_v0)) >> 0xC));
}

extern "C" void func_80026C1C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg3 = ctx->r7;
    const int32_t temp_v1 = MEM_H(0xe, arg0);
    uint32_t var_v0 = temp_v1 - MEM_H(0xe, arg1);
    if (var_v0 == 0) {
        var_v0 = 1;
    }
    const uint32_t temp_lo = U32((temp_v1 - 0x20) << 0xC) / var_v0;
    const int32_t temp_t0 = MEM_H(8, arg0);
    const int32_t temp_t2 = MEM_H(0xa, arg0);
    int32_t var_a3 = ((MEM_H(0, MEM_W(0, D_8007ED60)) * (S32((temp_t0 << 0xC) + (MEM_H(8, arg1) - temp_t0) * temp_lo) >> 5)) >> 0xC) + MEM_H(8, MEM_W(0, D_8007ED60));
    int32_t var_t1 = ((MEM_H(2, MEM_W(0, D_8007ED60)) * (S32((temp_t2 << 0xC) + (MEM_H(0xa, arg1) - temp_t2) * temp_lo) >> 5)) >> 0xC) + MEM_H(0xa, MEM_W(0, D_8007ED60));
    if (var_a3 >= 0x8000) {
        var_a3 = 0x7FFF;
    } else if (var_a3 < -0x7FFF) {
        var_a3 = -0x7FFF;
    }
    if (var_t1 >= 0x8000) {
        var_t1 = 0x7FFF;
    } else if (var_t1 < -0x7FFF) {
        var_t1 = -0x7FFF;
    }
    MEM_H(0, arg3) = var_a3;
    MEM_H(2, arg3) = var_t1;
    MEM_W(4, arg3) = MEM_W(0, D_8007EF44);
    const int32_t temp_v1_2 = MEM_H(8, arg0);
    MEM_H(8, arg3) = int16_t((S32((MEM_H(8, arg1) - temp_v1_2) * temp_lo) >> 0xC) + temp_v1_2);
    const int32_t temp_t9 = MEM_H(0xa, arg1);
    const int32_t temp_a2 = MEM_H(0xa, arg0);
    MEM_H(0xe, arg3) = 0x20;
    MEM_H(0xa, arg3) = int16_t((S32((temp_t9 - temp_a2) * temp_lo) >> 0xC) + temp_a2);
    const int32_t temp_t0_2 = MEM_BU(0x14, arg0);
    MEM_B(0x14, arg3) = int8_t((S32((MEM_BU(0x14, arg1) - temp_t0_2) * temp_lo) >> 0xC) + temp_t0_2);
    const int32_t temp_v1_3 = MEM_BU(0x15, arg0);
    MEM_B(0x15, arg3) = int8_t((S32((MEM_BU(0x15, arg1) - temp_v1_3) * temp_lo) >> 0xC) + temp_v1_3);
    const int32_t temp_a2_2 = MEM_BU(0x16, arg0);
    MEM_B(0x16, arg3) = int8_t((S32((MEM_BU(0x16, arg1) - temp_a2_2) * temp_lo) >> 0xC) + temp_a2_2);
    const int32_t temp_a3 = MEM_BU(0x17, arg0);
    MEM_B(0x17, arg3) = int8_t((S32((MEM_BU(0x17, arg1) - temp_a3) * temp_lo) >> 0xC) + temp_a3);
    const int32_t temp_t0_3 = MEM_H(0x10, arg0);
    MEM_H(0x10, arg3) = int16_t((S32((MEM_H(0x10, arg1) - temp_t0_3) * temp_lo) >> 0xC) + temp_t0_3);
    const int32_t temp_v1_4 = MEM_H(0x12, arg0);
    MEM_H(0x12, arg3) = int16_t((S32((MEM_H(0x12, arg1) - temp_v1_4) * temp_lo) >> 0xC) + temp_v1_4);
}

extern "C" void func_80026E50(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80026E80, arg0 * 4 + MEM_W(0, D_8007ED9C), arg1, arg2);
}

extern "C" void func_80026E80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(0, MEM_W(0, arg0)) = arg1 + arg2 + 0x90000000;
    MEM_W(0, arg0) = arg1;
    MEM_W(0, arg1) = 0x10000000;
}

extern "C" void func_80026EA8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80026ED8, arg0 * 4 + MEM_W(0, D_8007ED98), arg1, arg2);
}

extern "C" void func_80026ED8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(0, arg1) = MEM_W(0, arg0);
    MEM_W(0, arg0) = arg1 + arg2 + 0x90000000;
}

extern "C" void func_80026EF8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_8002D618);
    MEM_W(4, temp_v0) = arg1;
    MEM_W(8, temp_v0) = arg2;
    MEM_W(0xc, temp_v0) = arg3;
    frame.call(func_80026F58, arg0 * 4 + MEM_W(0, D_8007ED98), arg1, arg2, arg3);
}

extern "C" void func_80026F58(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_8002D618);
    const int32_t temp_a1 = temp_v0;
    MEM_W(4, temp_v0) = arg1;
    MEM_W(8, temp_v0) = arg2;
    MEM_W(0xc, temp_v0) = arg3;
    frame.call(func_80026ED8, arg0, temp_a1, 0);
}

extern "C" void func_80026FB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80026FE4, arg0 * 4 + MEM_W(0, D_8007ED9C), arg1, arg2, arg3);
}

extern "C" void func_80026FE4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_8002D618);
    const int32_t temp_a1 = temp_v0;
    MEM_W(4, temp_v0) = arg1;
    MEM_W(8, temp_v0) = arg2;
    MEM_W(0xc, temp_v0) = arg3;
    frame.call(func_80026E80, arg0, temp_a1, 0);
}

extern "C" void func_8002703C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0xb0);
    uint32_t spA4 = 0, temp_t6 = 0, var_s0 = 0, var_s1 = 0;
    int32_t sp94 = 0, sp5C = 0, sp58 = 0, sp54 = 0, sp50 = 0, sp4C = 0, sp48 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_t3 = 0, var_a0 = 0, var_a2 = 0, var_a3 = 0, var_t0 = 0, var_t1 = 0, var_v1 = 0, temp_v0_4 = 0, temp_v0_5 = 0, temp_v0_7 = 0, temp_s2 = 0, temp_s2_2 = 0, temp_s6 = 0, temp_s7 = 0, temp_v0_2 = 0, temp_v0_3 = 0, temp_v0_6 = 0, temp_v0_8 = 0, var_ra = 0, var_s2 = 0, var_t4 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a2 = 0, temp_a2_2 = 0, temp_a3 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_t2 = 0, temp_v0 = 0, var_s3 = 0, var_s4 = 0, var_s5 = 0;
    var_s0 = U32(MEM_W(0, D_8007FE74));
    temp_v0 = MEM_W(0, MEM_W(0, arg0));
    var_ra = MEM_W(0, D_8007EF48);
    var_s1 = U32(MEM_W(8, temp_v0));
    var_t4 = MEM_W(0, D_8007EF58);
    temp_t6 = (MEM_W(0xc, temp_v0) << 5) + var_s1;
    spA4 = temp_t6;
    temp_s6 = MEM_W(0x18, temp_v0);
    temp_s7 = MEM_W(0x10, temp_v0);
    sp5C = MEM_W(0, arg3);
    sp58 = MEM_W(4, arg3);
    sp50 = MEM_W(0, D_8007EF4C);
    sp54 = MEM_W(8, arg3);
    if (var_s1 < temp_t6) {
        do {
            if (!(MEM_HU(2, S32(var_s1)) & sp50)) {
                temp_a1 = MEM_H(0xe, S32(var_s1));
                temp_v0_2 = MEM_W(4, arg0);
                if (temp_a1 >= 0) {
                    var_s4 = MEM_H(8, S32(var_s1)) * 0x10 + temp_v0_2;
                    var_s5 = MEM_H(0xa, S32(var_s1)) * 0x10 + temp_v0_2;
                    temp_a0 = MEM_BU(0xc, var_s5);
                    temp_v1 = MEM_BU(0xc, var_s4);
                    var_s3 = MEM_H(0xc, S32(var_s1)) * 0x10 + temp_v0_2;
                    temp_a2 = MEM_BU(0xc, var_s3);
                    temp_t2 = temp_v0_2 + temp_a1 * 0x10;
                    temp_a3 = MEM_BU(0xc, temp_t2);
                    if (!(temp_v1 & temp_a0 & temp_a2 & temp_a3)) {
                        temp_s2 = ((MEM_H(0xe, var_s4) + ((MEM_H(0xe, var_s5) + MEM_H(0xe, temp_t2)) >> 1) + MEM_H(0xe, var_s3)) >> 5) - MEM_H(0, S32(var_s1));
                        if (arg2 >= temp_s2) {
                            if (temp_s2 < 0) {
                                var_s2 = arg2;
                            } else {
                                var_s2 = arg2 - temp_s2;
                            }
                            if ((temp_v1 | temp_a0 | temp_a2 | temp_a3) != 0 && (sp4C = var_ra, sp94 = temp_t2, sp48 = var_t4, temp_v0_3 = frame.call(func_80026208, arg0, var_s2 * 4 + arg1, arg3, S32(var_s0), S32(var_s1)), temp_v0_3 != 0)) {
                                var_s0 = U32(temp_v0_3);
                            } else {
                                var_a0 = MEM_H(0, var_s4);
                                var_t1 = MEM_H(2, var_s3);
                                temp_a1_2 = MEM_H(0, temp_t2);
                                temp_t3 = MEM_H(2, temp_t2);
                                var_a3 = MEM_H(2, var_s4);
                                var_a2 = MEM_H(0, var_s3);
                                var_v1 = MEM_H(0, var_s5);
                                var_t0 = MEM_H(2, var_s5);
                                if ((((var_a0 - temp_a1_2) * (var_t1 - temp_t3) - (var_a3 - temp_t3) * (var_a2 - temp_a1_2)) ^ var_t4) >= -0x10) {
                                    if ((((var_a2 - var_v1) * (var_a3 - var_t0) - (var_t1 - var_t0) * (var_a0 - var_v1)) ^ var_t4) >= -0x10) {
                                    } else {
                                        goto block_29;
                                    }
                                } else {
                                    if ((((var_a2 - var_v1) * (var_a3 - var_t0) - (var_t1 - var_t0) * (var_a0 - var_v1)) ^ var_t4) >= -0x10) {
                                        temp_v0_4 = arg1 + var_s2 * 4;
                                        var_s0 = ((((var_s0 - 0x40) ^ 0x4BFD) & 0x3BFD) | 0x2BFD) ^ 0x1BFD;
                                        MEM_W(0, MEM_W(0, temp_v0_4)) = var_s0 + 0x90000002;
                                        MEM_W(0, temp_v0_4) = S32(var_s0);
                                        MEM_W(0, S32(var_s0)) = 0x10000000;
                                        MEM_H(0x10, S32(var_s0)) = var_a0;
                                        MEM_H(0x12, S32(var_s0)) = var_a3;
                                        MEM_H(0x20, S32(var_s0)) = var_a2;
                                        MEM_H(0x22, S32(var_s0)) = var_t1;
                                        MEM_H(0x30, S32(var_s0)) = temp_a1_2;
                                        MEM_H(0x32, S32(var_s0)) = temp_t3;
                                        MEM_W(0x1c, S32(var_s0)) = MEM_W(4, var_s4);
                                        MEM_W(0x2c, S32(var_s0)) = MEM_W(4, var_s3);
                                        MEM_W(0x3c, S32(var_s0)) = MEM_W(4, temp_t2);
                                        MEM_W(0x14, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x18, S32(var_s1)) * 4);
                                        MEM_W(0x24, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x1c, S32(var_s1)) * 4);
                                        MEM_W(0x34, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x1e, S32(var_s1)) * 4);
                                        MEM_W(0x18, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x10, S32(var_s1)) * 4);
                                        MEM_W(0x28, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x14, S32(var_s1)) * 4);
                                        MEM_W(0x38, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x16, S32(var_s1)) * 4);
                                        if (var_ra != 0) {
                                            MEM_B(0x17, S32(var_s0)) = MEM_BU(0xd, var_s4);
                                            MEM_B(0x27, S32(var_s0)) = MEM_BU(0xd, var_s3);
                                            MEM_B(0x37, S32(var_s0)) = MEM_BU(0xd, temp_t2);
                                        }
                                    } else {
                                        temp_v0_5 = arg1 + var_s2 * 4;
                                        var_s0 = (((((var_s0 - 0x50) ^ 0x5BFD) & 0x3BFD) | 0x2BFD) ^ 0x1BFD) & 0xBFD;
                                        MEM_W(0, MEM_W(0, temp_v0_5)) = var_s0 + 0x90000004;
                                        MEM_W(0, temp_v0_5) = S32(var_s0);
                                        MEM_W(0, S32(var_s0)) = 0x10000000;
                                        MEM_H(0x20, S32(var_s0)) = var_a0;
                                        MEM_H(0x22, S32(var_s0)) = var_a3;
                                        MEM_H(0x10, S32(var_s0)) = var_v1;
                                        MEM_H(0x12, S32(var_s0)) = var_t0;
                                        MEM_H(0x30, S32(var_s0)) = var_a2;
                                        MEM_H(0x32, S32(var_s0)) = var_t1;
                                        MEM_H(0x40, S32(var_s0)) = temp_a1_2;
                                        MEM_H(0x42, S32(var_s0)) = temp_t3;
                                        MEM_W(0x2c, S32(var_s0)) = MEM_W(4, var_s4);
                                        MEM_W(0x1c, S32(var_s0)) = MEM_W(4, var_s5);
                                        MEM_W(0x3c, S32(var_s0)) = MEM_W(4, var_s3);
                                        MEM_W(0x4c, S32(var_s0)) = MEM_W(4, temp_t2);
                                        MEM_W(0x24, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x18, S32(var_s1)) * 4);
                                        MEM_W(0x14, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x1a, S32(var_s1)) * 4);
                                        MEM_W(0x34, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x1c, S32(var_s1)) * 4);
                                        MEM_W(0x44, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x1e, S32(var_s1)) * 4);
                                        if (var_ra != 0) {
                                            MEM_B(0x27, S32(var_s0)) = MEM_BU(0xd, var_s4);
                                            MEM_B(0x17, S32(var_s0)) = MEM_BU(0xd, var_s5);
                                            MEM_B(0x37, S32(var_s0)) = MEM_BU(0xd, var_s3);
                                            MEM_B(0x47, S32(var_s0)) = MEM_BU(0xd, temp_t2);
                                        }
                                        MEM_W(0x28, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x10, S32(var_s1)) * 4);
                                        MEM_W(0x18, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x12, S32(var_s1)) * 4);
                                        MEM_W(0x38, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x14, S32(var_s1)) * 4);
                                        MEM_W(0x48, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x16, S32(var_s1)) * 4);
                                    }
                                    goto block_31;
                                }
                            }
                        }
                    }
                } else {
                    var_s4 = MEM_H(8, S32(var_s1)) * 0x10 + temp_v0_2;
                    var_s5 = MEM_H(0xa, S32(var_s1)) * 0x10 + temp_v0_2;
                    temp_a0_2 = MEM_BU(0xc, var_s5);
                    temp_v1_2 = MEM_BU(0xc, var_s4);
                    var_s3 = temp_v0_2 + MEM_H(0xc, S32(var_s1)) * 0x10;
                    temp_a2_2 = MEM_BU(0xc, var_s3);
                    if (!(temp_v1_2 & temp_a0_2 & temp_a2_2)) {
                        temp_s2_2 = ((MEM_H(0xe, var_s4) + MEM_H(0xe, var_s5) + MEM_H(0xe, var_s3)) >> 5) - MEM_H(0, S32(var_s1));
                        if (arg2 >= temp_s2_2) {
                            if (temp_s2_2 < 0) {
                                var_s2 = arg2;
                            } else {
                                var_s2 = arg2 - temp_s2_2;
                            }
                            if ((temp_v1_2 | temp_a0_2 | temp_a2_2) != 0 && (sp4C = var_ra, sp48 = var_t4, temp_v0_6 = frame.call(func_80026208, arg0, var_s2 * 4 + arg1, arg3, S32(var_s0), S32(var_s1)), temp_v0_6 != 0)) {
                                var_s0 = U32(temp_v0_6);
                            } else {
                                var_a0 = MEM_H(0, var_s4);
                                var_a3 = MEM_H(2, var_s4);
                                var_v1 = MEM_H(0, var_s5);
                                var_t1 = MEM_H(2, var_s3);
                                var_t0 = MEM_H(2, var_s5);
                                var_a2 = MEM_H(0, var_s3);
                                if ((((var_v1 - var_a0) * (var_t1 - var_a3) - (var_t0 - var_a3) * (var_a2 - var_a0)) ^ var_t4) < -0x10) {
block_29:;
                                    temp_v0_7 = arg1 + var_s2 * 4;
                                    var_s0 = ((((var_s0 - 0x40) ^ 0x4BFD) & 0x3BFD) | 0x2BFD) ^ 0x1BFD;
                                    MEM_W(0, MEM_W(0, temp_v0_7)) = var_s0 + 0x90000002;
                                    MEM_W(0, temp_v0_7) = S32(var_s0);
                                    MEM_W(0, S32(var_s0)) = 0x10000000;
                                    MEM_H(0x10, S32(var_s0)) = var_a0;
                                    MEM_H(0x12, S32(var_s0)) = var_a3;
                                    MEM_H(0x20, S32(var_s0)) = var_v1;
                                    MEM_H(0x22, S32(var_s0)) = var_t0;
                                    MEM_H(0x30, S32(var_s0)) = var_a2;
                                    MEM_H(0x32, S32(var_s0)) = var_t1;
                                    MEM_W(0x1c, S32(var_s0)) = MEM_W(4, var_s4);
                                    MEM_W(0x2c, S32(var_s0)) = MEM_W(4, var_s5);
                                    MEM_W(0x3c, S32(var_s0)) = MEM_W(4, var_s3);
                                    MEM_W(0x14, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x18, S32(var_s1)) * 4);
                                    MEM_W(0x24, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x1a, S32(var_s1)) * 4);
                                    MEM_W(0x34, S32(var_s0)) = MEM_W(0, temp_s6 + MEM_H(0x1c, S32(var_s1)) * 4);
                                    MEM_W(0x18, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x10, S32(var_s1)) * 4);
                                    MEM_W(0x28, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x12, S32(var_s1)) * 4);
                                    MEM_W(0x38, S32(var_s0)) = MEM_W(0, temp_s7 + MEM_H(0x14, S32(var_s1)) * 4);
                                    if (var_ra != 0) {
                                        MEM_B(0x17, S32(var_s0)) = MEM_BU(0xd, var_s4);
                                        MEM_B(0x27, S32(var_s0)) = MEM_BU(0xd, var_s5);
                                        MEM_B(0x37, S32(var_s0)) = MEM_BU(0xd, var_s3);
                                    }
block_31:;
                                    temp_v0_8 = MEM_BU(4, S32(var_s1)) * 4;
                                    MEM_W(4, S32(var_s0)) = MEM_W(0, sp5C + temp_v0_8);
                                    MEM_W(8, S32(var_s0)) = MEM_W(0, sp58 + temp_v0_8);
                                    MEM_W(0xc, S32(var_s0)) = MEM_W(0, sp54 + temp_v0_8);
                                }
                            }
                        }
                    }
                }
            }
            var_s1 += 0x20;
        } while (var_s1 < spA4);
    }
    MEM_W(0, D_8007FE74) = var_s0 & ~0xF;
    if (U32(MEM_W(0, D_8007ED84)) >= U32(MEM_W(0, D_8007FE74))) {
        frame.call(func_8006F63C, D_8009AB70);
    }
    MEM_W(0, D_8007EF48) = 1;
}

extern "C" void func_80027800(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80023F88);
    MEM_W(0, D_8007EF4C) = (MEM_W(0, D_8007EF4C) & 0x80FF) | MEM_W(0x10, arg0);
    frame.call(func_8002784C, MEM_W(0, arg0), arg0);
}

extern "C" void func_8002784C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    const int32_t temp_s2 = MEM_W(0, D_8007ED9C);
    const int32_t temp_s3 = MEM_W(0xc, arg1);
    const int32_t temp_s5 = MEM_W(0, D_8007EDA0) - 1;
    frame.call(func_8002703C, MEM_W(4, arg1), temp_s2, temp_s5, temp_s3);
    if (MEM_W(0x7c, MEM_W(0, D_8007E570)) == 0 && MEM_W(0, D_8007DF74) != 0) {
        const int32_t temp_s1 = MEM_BU(0x1e, arg0);
        int32_t var_s0 = 0;
        if (temp_s1 > 0) {
            do {
                frame.call(func_8002703C, MEM_W(8, arg1) + var_s0 * 8, temp_s2, temp_s5, temp_s3);
                ++var_s0;
            } while (var_s0 != temp_s1);
        }
    }
}

extern "C" void func_80027930(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_a0 = 0;
    uint32_t var_v0 = U32(MEM_W(8, arg0));
    const uint32_t temp_v1 = MEM_W(0x24, MEM_W(0, MEM_W(0, arg0))) * 4 + var_v0;
    if (var_v0 < temp_v1) {
        do {
            const int32_t temp_a0 = MEM_H(2, S32(var_v0)) - 0x200;
            if (temp_a0 < 0x61) {
                var_a0 = (temp_a0 * 0x260) >> 8;
            } else if (temp_a0 < 0xB5) {
                var_a0 = (temp_a0 * 0x2BE - 0x23A6) >> 8;
            } else if (temp_a0 < 0xEC) {
                var_a0 = (temp_a0 * 0x430 + 0xFFFED6B0) >> 8;
            } else {
                var_a0 = (temp_a0 * 0xB85 + 0xFFF81490) >> 8;
            }
            const int32_t temp_t9 = MEM_H(0, S32(var_v0));
            var_v0 += 4;
            MEM_H(-4, S32(var_v0)) = int16_t(temp_t9 - 0x200);
            MEM_H(-2, S32(var_v0)) = int16_t(var_a0);
        } while (var_v0 < temp_v1);
    }
}

extern "C" void func_80027A3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_a3 = 0, temp_s3 = 0, temp_t0 = 0, temp_t0_2 = 0, temp_t0_3 = 0, temp_t1 = 0, temp_t1_2 = 0, temp_t2 = 0, temp_t2_2 = 0, temp_t2_3 = 0, temp_t3 = 0, temp_t3_2 = 0, temp_t3_3 = 0, var_s0 = 0, var_s1 = 0, var_s2 = 0, var_t0 = 0, var_t1 = 0, var_t2 = 0, var_t7 = 0, var_t8 = 0, temp_at = 0, temp_fp = 0, temp_gp = 0, temp_s6 = 0, temp_s7 = 0, temp_t4 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t9 = 0, temp_v0 = 0, temp_a3_2 = 0, temp_s5 = 0, temp_s5_10 = 0, temp_s5_2 = 0, temp_s5_3 = 0, temp_s5_4 = 0, temp_s5_5 = 0, temp_s5_6 = 0, temp_s5_7 = 0, temp_s5_8 = 0, temp_s5_9 = 0, var_a0 = 0, var_a1 = 0, var_a2 = 0, var_t5 = 0;
    int64_t temp_v1 = 0;
    var_t5 = S32(ctx->r13);
    temp_t6 = S32(ctx->r14);
    var_t8 = MEM_W(8, arg0);
    temp_v0 = MEM_W(0xc, arg0);
    temp_v1 = S64(LD(0x10, arg0));
    var_t7 = MEM_W(0x20, arg0);
    temp_t4 = MEM_W(0x24, arg0);
    temp_t9 = MEM_W(0x28, arg0);
    temp_fp = MEM_W(0x2c, arg0);
    temp_gp = MEM_W(0x30, arg0);
    temp_s6 = MEM_W(0x34, arg0);
    temp_s7 = MEM_W(0x38, arg0);
    temp_t6_2 = temp_t6 - 0x20;
loop_3:;
    temp_a3 = MEM_H(0xe, var_t5);
    temp_a3_2 = temp_a3 * 0x10 + temp_t9;
    if (temp_a3 & 0x08000000) {
        var_a0 = MEM_HU(8, var_t5) * 0x10 + temp_t9;
        var_a1 = MEM_HU(0xa, var_t5) * 0x10 + temp_t9;
        var_a2 = MEM_HU(0xc, var_t5) * 0x10 + temp_t9;
        var_s0 = MEM_H(0, var_a0);
        var_t0 = MEM_H(2, var_a0);
        var_s1 = MEM_H(0, var_a1);
        var_t1 = MEM_H(2, var_a1);
        var_s2 = MEM_H(0, var_a2);
        var_t2 = MEM_H(2, var_a2);
        if (MEM_BU(0xc, var_a0) & MEM_BU(0xc, var_a1) & MEM_BU(0xc, var_a2) || (((var_s1 - var_s0) * (var_t2 - var_t0) - (var_t1 - var_t0) * (var_s2 - var_s0)) ^ MEM_W(0, D_8007EF58)) + 8 >= 0) {
            goto block_6;
        }
        goto block_10;
    }
    var_a0 = MEM_HU(8, var_t5) * 0x10 + temp_t9;
    var_s0 = MEM_H(0, var_a0);
    var_a1 = MEM_HU(0xa, var_t5) * 0x10 + temp_t9;
    var_t0 = MEM_H(2, var_a0);
    var_s1 = MEM_H(0, var_a1);
    var_a2 = MEM_HU(0xc, var_t5) * 0x10 + temp_t9;
    var_t1 = MEM_H(2, var_a1);
    var_s2 = MEM_H(0, var_a2);
    var_t2 = MEM_H(2, var_a2);
    temp_s3 = MEM_H(0, temp_a3_2);
    temp_t3 = MEM_H(2, temp_a3_2);
    if ((((var_s2 - var_s1) * (var_t0 - var_t1) - (var_t2 - var_t1) * (var_s0 - var_s1)) ^ MEM_W(0, D_8007EF58)) + 8 < 0 && (temp_at = MEM_BU(0xc, var_a0) & MEM_BU(0xc, var_a2), (MEM_BU(0xc, var_a1) & temp_at) == 0)) {
        if (!(temp_at & MEM_BU(0xc, temp_a3_2)) && (((var_s0 - temp_s3) * (var_t2 - temp_t3) - (var_t0 - temp_t3) * (var_s2 - temp_s3)) ^ MEM_W(0, D_8007EF58)) + 8 < 0) {
            var_t7 -= 0x50;
            temp_s5 = MEM_HU(0x18, var_t5) * 4 + temp_t4;
            MEM_H(0x20, var_t7) = var_s0;
            MEM_H(0x22, var_t7) = var_t0;
            MEM_H(0x28, var_t7) = int16_t((((var_s0 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5) * 4);
            temp_t0 = (((var_t0 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5) * 2;
            MEM_H(0x2a, var_t7) = temp_t0;
            MEM_W(0x2c, var_t7) = U32(MEM_W(4, var_a0));
            temp_s5_2 = MEM_HU(0x1a, var_t5) * 4 + temp_t4;
            MEM_H(0x10, var_t7) = var_s1;
            MEM_H(0x12, var_t7) = var_t1;
            MEM_H(0x18, var_t7) = int16_t((((var_s1 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5_2) * 4);
            temp_t1 = (((var_t1 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5_2) * 2;
            MEM_H(0x1a, var_t7) = temp_t1;
            MEM_W(0x1c, var_t7) = U32(MEM_W(4, var_a1));
            temp_s5_3 = MEM_HU(0x1c, var_t5) * 4 + temp_t4;
            MEM_H(0x30, var_t7) = var_s2;
            MEM_H(0x32, var_t7) = var_t2;
            MEM_H(0x38, var_t7) = int16_t((((var_s2 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5_3) * 4);
            temp_t2 = (((var_t2 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5_3) * 2;
            MEM_H(0x3a, var_t7) = temp_t2;
            MEM_W(0x3c, var_t7) = U32(MEM_W(4, var_a2));
            temp_s5_4 = MEM_HU(0x1e, var_t5) * 4 + temp_t4;
            MEM_H(0x40, var_t7) = temp_s3;
            MEM_H(0x42, var_t7) = temp_t3;
            MEM_H(0x48, var_t7) = int16_t((((temp_s3 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5_4) * 4);
            temp_t3_2 = (((temp_t3 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5_4) * 2;
            MEM_H(0x4a, var_t7) = temp_t3_2;
            MEM_W(0x4c, var_t7) = U32(MEM_W(4, temp_a3_2));
            if (temp_t0 - 0x8C0 <= 0 && temp_t1 - 0x8C0 <= 0 && temp_t2 - 0x8C0 <= 0 && temp_t3_2 - 0x8C0 <= 0) {
                var_t7 += 0x50;
            } else {
                MEM_W(0, var_t8) = (var_t7 | 4) ^ 0x90000000;
                var_t8 = var_t7;
                MEM_W(4, var_t7) = temp_v0;
                SD(temp_v1, 8, var_t7);
            }
            goto block_38;
        }
block_10:;
        var_t7 -= 0x40;
        temp_s5_5 = MEM_HU(0x18, var_t5) * 4 + temp_t4;
        MEM_H(0x10, var_t7) = var_s0;
        MEM_H(0x12, var_t7) = var_t0;
        MEM_H(0x18, var_t7) = int16_t((((var_s0 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5_5) * 4);
        temp_t0_2 = (((var_t0 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5_5) * 2;
        MEM_H(0x1a, var_t7) = temp_t0_2;
        MEM_W(0x1c, var_t7) = U32(MEM_W(4, var_a0));
        temp_s5_6 = MEM_HU(0x1a, var_t5) * 4 + temp_t4;
        MEM_H(0x20, var_t7) = var_s1;
        MEM_H(0x22, var_t7) = var_t1;
        MEM_H(0x28, var_t7) = int16_t((((var_s1 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5_6) * 4);
        temp_t1_2 = (((var_t1 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5_6) * 2;
        MEM_H(0x2a, var_t7) = temp_t1_2;
        MEM_W(0x2c, var_t7) = U32(MEM_W(4, var_a1));
        temp_s5_7 = MEM_HU(0x1c, var_t5) * 4 + temp_t4;
        MEM_H(0x30, var_t7) = var_s2;
        MEM_H(0x32, var_t7) = var_t2;
        MEM_H(0x38, var_t7) = int16_t((((var_s2 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5_7) * 4);
        temp_t2_2 = (((var_t2 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5_7) * 2;
        MEM_H(0x3a, var_t7) = temp_t2_2;
        MEM_W(0x3c, var_t7) = U32(MEM_W(4, var_a2));
        if (temp_t0_2 - 0x8C0 <= 0 && temp_t1_2 - 0x8C0 <= 0 && temp_t2_2 - 0x8C0 <= 0) {
            var_t7 += 0x40;
            goto block_38;
        }
        MEM_W(0, var_t8) = (var_t7 | 2) ^ 0x90000000;
        var_t8 = var_t7;
        MEM_W(4, var_t7) = temp_v0;
        SD(temp_v1, 8, var_t7);
        if (var_t5 != temp_t6_2) {
            var_t5 += 0x20;
            goto loop_3;
        }
    } else if (!(MEM_BU(0xc, var_a0) & MEM_BU(0xc, var_a2) & MEM_BU(0xc, temp_a3_2))) {
        if ((((var_s0 - temp_s3) * (var_t2 - temp_t3) - (var_t0 - temp_t3) * (var_s2 - temp_s3)) ^ MEM_W(0, D_8007EF58)) + 8 < 0) {
            var_t7 -= 0x40;
            temp_s5_8 = MEM_HU(0x18, var_t5) * 4 + temp_t4;
            MEM_H(0x10, var_t7) = var_s0;
            MEM_H(0x12, var_t7) = var_t0;
            MEM_H(0x18, var_t7) = int16_t((((var_s0 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5_8) * 4);
            temp_t0_3 = (((var_t0 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5_8) * 2;
            MEM_H(0x1a, var_t7) = temp_t0_3;
            MEM_W(0x1c, var_t7) = U32(MEM_W(4, var_a0));
            temp_s5_9 = MEM_HU(0x1c, var_t5) * 4 + temp_t4;
            MEM_H(0x20, var_t7) = var_s2;
            MEM_H(0x22, var_t7) = var_t2;
            MEM_H(0x28, var_t7) = int16_t((((var_s2 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5_9) * 4);
            temp_t2_3 = (((var_t2 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5_9) * 2;
            MEM_H(0x2a, var_t7) = temp_t2_3;
            MEM_W(0x2c, var_t7) = U32(MEM_W(4, var_a2));
            temp_s5_10 = MEM_HU(0x1e, var_t5) * 4 + temp_t4;
            MEM_H(0x30, var_t7) = temp_s3;
            MEM_H(0x32, var_t7) = temp_t3;
            MEM_H(0x38, var_t7) = int16_t((((temp_s3 + temp_fp) * temp_s6) >> 6) + MEM_H(0, temp_s5_10) * 4);
            temp_t3_3 = (((temp_t3 + temp_gp) * temp_s7) >> 7) + 0x733 + MEM_H(2, temp_s5_10) * 2;
            MEM_H(0x3a, var_t7) = temp_t3_3;
            MEM_W(0x3c, var_t7) = U32(MEM_W(4, temp_a3_2));
            if (temp_t0_3 - 0x8C0 <= 0 && temp_t2_3 - 0x8C0 <= 0 && temp_t3_3 - 0x8C0 <= 0) {
                var_t7 += 0x40;
                goto block_38;
            }
            MEM_W(0, var_t8) = (var_t7 | 2) ^ 0x90000000;
            var_t8 = var_t7;
            MEM_W(4, var_t7) = temp_v0;
            SD(temp_v1, 8, var_t7);
            if (var_t5 != temp_t6_2) {
                var_t5 += 0x20;
                goto loop_3;
            }
        } else {
block_38:;
            if (var_t5 != temp_t6_2) {
                var_t5 += 0x20;
                goto loop_3;
            }
        }
    } else {
block_6:;
        if (var_t5 != temp_t6_2) {
            var_t5 += 0x20;
            goto loop_3;
        }
    }
    MEM_W(8, arg0) = var_t8;
    MEM_W(0x20, arg0) = var_t7;
}
