#include "drafts.h"

extern "C" void func_80008000(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_v0 = 0, temp_t2 = 0, temp_t5 = 0, var_v1 = 0;
    if (arg2 == 0) {
        ctx->r2 = 0;
        return;
    }
    var_v0 = S32(frame.local(0x28));
    var_v1 = arg2;
    MEM_W(0, frame.local(0x28)) = TRUNC_W_S(load_float(rdram, arg1) * 32.0f);
    MEM_W(0, frame.local(0x2C)) = TRUNC_W_S(load_float(rdram, arg1, 4) * 32.0f);
    MEM_W(0, frame.local(0x30)) = TRUNC_W_S(load_float(rdram, arg1, 8) * 32.0f);
loop_3:;
    temp_t2 = MEM_W(0, var_v0);
    var_v0 += 4;
    temp_t5 = temp_t2 - (MEM_W(4, var_v1) >> 0xB);
    MEM_W(-4, var_v0) = temp_t5;
    if (temp_t5 < -0x7DF || temp_t5 >= 0x7E0) {
        frame.call(func_800088CC, arg0, arg2);
        ctx->r2 = 0;
        return;
    }
    var_v1 += 4;
    if (var_v0 == S32(frame.local(0x34))) {
        ctx->r2 = arg2;
        return;
    }
    goto loop_3;
}

extern "C" void func_800080D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0xb0);
    int32_t temp_v0_4 = 0, temp_a2 = 0, var_a2 = 0, var_a2_2 = 0, var_v0 = 0, var_v0_2 = 0, temp_a0 = 0, temp_at = 0, temp_t0 = 0, temp_t0_2 = 0, temp_t3 = 0, temp_t3_2 = 0, temp_v1 = 0, var_a0 = 0, var_a1 = 0, var_s0 = 0, var_s1 = 0, var_s4 = 0, var_v1 = 0, var_v1_2 = 0, var_v1_3 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, var_a1_2 = 0;
    var_s4 = arg2;
    MEM_W(0, frame.local(0x74)) = TRUNC_W_S(load_float(rdram, arg1) * 32.0f);
    MEM_W(0, frame.local(0x78)) = TRUNC_W_S(load_float(rdram, arg1, 4) * 32.0f);
    MEM_W(0, frame.local(0x7C)) = TRUNC_W_S(load_float(rdram, arg1, 8) * 32.0f);
    MEM_W(0, frame.local(0x80)) = TRUNC_W_S(load_float(rdram, arg1, 0xc) * 32.0f);
    MEM_W(0, frame.local(0x84)) = TRUNC_W_S(load_float(rdram, arg1, 0x10) * 32.0f);
    MEM_W(0, frame.local(0x88)) = TRUNC_W_S(load_float(rdram, arg1, 0x14) * 32.0f);
    MEM_W(0, frame.local(0x8C)) = TRUNC_W_S(load_float(rdram, arg1, 0x18) * 32.0f);
    MEM_W(0, frame.local(0x90)) = TRUNC_W_S(load_float(rdram, arg1, 0x1c) * 32.0f);
    MEM_W(0, frame.local(0x94)) = TRUNC_W_S(load_float(rdram, arg1, 0x20) * 32.0f);
    MEM_W(0, frame.local(0x98)) = TRUNC_W_S(load_float(rdram, arg1, 0x24) * 32.0f);
    MEM_W(0, frame.local(0x9C)) = TRUNC_W_S(load_float(rdram, arg1, 0x28) * 32.0f);
    MEM_W(0, frame.local(0xA0)) = TRUNC_W_S(load_float(rdram, arg1, 0x2c) * 32.0f);
    if (var_s4 == 0) {
        var_s4 = frame.call(func_80008878, arg0);
    }
    var_s1 = 1;
    var_s0 = 0;
loop_3:;
    if (MEM_W(0x1c, var_s4) == 0) {
        frame.call(func_8001A280, S32(frame.local(0x64)), arg1, arg1 + 0x18);
        frame.call(func_8001A140, S32(frame.local(0x64)), 0x4A000000);
        MEM_W(4, var_s4) = (MEM_W(0, frame.local(0x8C)) << 0xB) + TRUNC_W_S(load_float(rdram, frame.local(0x64)));
        MEM_W(8, var_s4) = (MEM_W(0, frame.local(0x90)) << 0xB) + TRUNC_W_S(load_float(rdram, frame.local(0x68)));
        MEM_W(0xc, var_s4) = (MEM_W(0, frame.local(0x94)) << 0xB) + TRUNC_W_S(load_float(rdram, frame.local(0x6C)));
    }
    var_a2 = S32(frame.local(0x74));
    do {
        var_a1 = 0;
        var_v0 = var_a2;
        var_v1 = var_s4;
loop_7:;
        var_a1 += 4;
        temp_t0 = MEM_W(0, var_v0) - (MEM_W(4, var_v1) >> 0xB);
        temp_at = temp_t0 < -0x7DF;
        MEM_W(0, var_v0) = temp_t0;
        if ((temp_at != 0 || temp_t0 >= 0x7E0) && var_s1 != 0) {
            var_s0 = 1;
        }
        var_v0 += 4;
        var_v1 += 4;
        if (var_a1 != 0xC) {
            goto loop_7;
        }
        var_a2 += 0xC;
    } while (U32(var_a2) < U32(S32(frame.local(0xA4))));
    var_s1 = 0;
    if (var_s0 != 0) {
block_15:;
        var_s0 = 0;
block_24:;
        var_a2_2 = S32(frame.local(0x74));
        do {
            var_a0 = 0;
            var_v0_2 = var_a2_2;
            var_v1_2 = var_s4;
loop_26:;
            ++var_a0;
            temp_t3 = MEM_W(0, var_v0_2) + (MEM_W(4, var_v1_2) >> 0xB);
            var_v0_2 += 4;
            var_v1_2 += 4;
            MEM_W(-4, var_v0_2) = temp_t3;
            if (var_a0 != 3) {
                goto loop_26;
            }
            var_a2_2 += 0xC;
        } while (var_a2_2 != S32(frame.local(0xA4)));
        frame.call(func_800088CC, arg0, var_s4);
        var_s4 = frame.call(func_80008878, arg0);
        goto loop_3;
    }
    if (MEM_W(0x1c, var_s4) == 0x18) {
        goto block_15;
    }
    temp_v1 = MEM_W(0x14, var_s4);
    if (temp_v1 != 0 && (temp_a0 = temp_v1 * 6, temp_v0 = MEM_W(0x10, var_s4) + temp_a0, temp_v0_2 = temp_v0 - 0xC, MEM_W(0, frame.local(0x74)) == MEM_H(-0xc, temp_v0)) && MEM_W(0, frame.local(0x78)) == MEM_H(2, temp_v0_2) && MEM_W(0, frame.local(0x7C)) == MEM_H(4, temp_v0_2)) {
        if (temp_v1 >= 0x37) {
            var_s0 = 0;
            goto block_24;
        }
        temp_v0_3 = var_s4 + temp_a0;
        MEM_H(0x340, temp_v0_3) = int16_t(MEM_W(0, frame.local(0x8C)));
        MEM_H(0x342, temp_v0_3) = int16_t(MEM_W(0, frame.local(0x90)));
        MEM_H(0x344, temp_v0_3) = int16_t(MEM_W(0, frame.local(0x94)));
        MEM_H(0x346, temp_v0_3) = int16_t(MEM_W(0, frame.local(0x98)));
        MEM_H(0x348, temp_v0_3) = int16_t(MEM_W(0, frame.local(0x9C)));
        MEM_H(0x34a, temp_v0_3) = int16_t(MEM_W(0, frame.local(0xA0)));
        temp_a1 = var_s4 + (MEM_W(0x1c, var_s4) << 5);
        MEM_H(0x44, temp_a1) = int16_t(temp_v1);
        var_a1_2 = temp_a1 + 0x38;
        MEM_H(8, var_a1_2) = int16_t(temp_v1 - 1);
        MEM_H(0xa, var_a1_2) = int16_t(temp_v1 - 2);
        MEM_H(0xe, var_a1_2) = int16_t(temp_v1 + 1);
        var_v1_3 = temp_v1 + 2;
    } else {
        var_s0 = 0;
        if (temp_v1 >= 0x35) {
            goto block_24;
        }
        temp_v0_4 = MEM_W(0x10, var_s4) + temp_v1 * 6;
        MEM_H(0, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x74)));
        MEM_H(2, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x78)));
        MEM_H(4, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x7C)));
        MEM_H(6, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x80)));
        MEM_H(8, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x84)));
        MEM_H(0xa, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x88)));
        MEM_H(0xc, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x8C)));
        MEM_H(0xe, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x90)));
        MEM_H(0x10, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x94)));
        MEM_H(0x12, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x98)));
        MEM_H(0x14, temp_v0_4) = int16_t(MEM_W(0, frame.local(0x9C)));
        MEM_H(0x16, temp_v0_4) = int16_t(MEM_W(0, frame.local(0xA0)));
        temp_a1_2 = var_s4 + (MEM_W(0x1c, var_s4) << 5);
        MEM_H(0x42, temp_a1_2) = int16_t(temp_v1);
        var_a1_2 = temp_a1_2 + 0x38;
        MEM_H(8, var_a1_2) = int16_t(temp_v1 + 1);
        MEM_H(0xc, var_a1_2) = int16_t(temp_v1 + 2);
        MEM_H(0xe, var_a1_2) = int16_t(temp_v1 + 3);
        var_v1_3 = temp_v1 + 4;
    }
    temp_t3_2 = arg5 * 0x10;
    arg3 = temp_t3_2 | (arg3 >> 4);
    temp_a2 = temp_t3_2 | (arg4 >> 4);
    MEM_H(0x18, var_a1_2) = temp_a2;
    MEM_H(0x1a, var_a1_2) = temp_a2;
    MEM_H(0x1c, var_a1_2) = int16_t(arg3);
    MEM_H(0, var_a1_2) = -0x2C;
    MEM_H(0x1e, var_a1_2) = int16_t(arg3);
    temp_t0_2 = MEM_W(0x1c, var_s4);
    MEM_W(0x14, var_s4) = var_v1_3;
    MEM_W(0x1c, var_s4) = temp_t0_2 + 1;
    ctx->r2 = var_s4;
}

extern "C" void func_800085CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x88);
    float result1 = 0, temp_f2 = 0, var_f18 = 0;
    int32_t temp_s1 = 0, var_a3 = 0, var_v0 = 0, var_v0_2 = 0, temp_a0 = 0, temp_at = 0, temp_lo = 0, temp_t6 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, var_a0 = 0, var_v1_2 = 0, temp_a0_2 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_v1_3 = 0, var_v1 = 0;
    var_v1 = arg1 + 0x18;
    var_v0 = S32(frame.local(0x68)) + 0xC;
    var_f18 = load_float(rdram, arg1, 0x18) * 32.0f;
    if (U32(var_v0) < U32(S32(frame.local(0x80)))) {
        do {
            var_v0 += 0xC;
            var_v1 += 0xC;
            MEM_W(-0x18, var_v0) = TRUNC_W_S(var_f18);
            MEM_W(-0x14, var_v0) = TRUNC_W_S(load_float(rdram, var_v1, -8) * 32.0f);
            MEM_W(-0x10, var_v0) = TRUNC_W_S(load_float(rdram, var_v1, -4) * 32.0f);
            var_f18 = load_float(rdram, var_v1) * 32.0f;
        } while (U32(var_v0) < U32(S32(frame.local(0x80))));
    }
    temp_v1 = var_v1 + 0xC;
    MEM_W(-0xc, var_v0) = TRUNC_W_S(var_f18);
    MEM_W(-8, var_v0) = TRUNC_W_S(load_float(rdram, temp_v1, -8) * 32.0f);
    MEM_W(-4, var_v0) = TRUNC_W_S(load_float(rdram, temp_v1, -4) * 32.0f);
    var_a3 = S32(frame.local(0x68));
loop_3:;
    var_v1_2 = 0;
    var_v0_2 = var_a3;
    var_a0 = arg2;
loop_4:;
    var_v1_2 += 4;
    temp_t6 = MEM_W(0, var_v0_2) - (MEM_W(4, var_a0) >> 0xB);
    temp_at = temp_t6 < -0x7DF;
    MEM_W(0, var_v0_2) = temp_t6;
    if (temp_at != 0 || (var_v0_2 += 4, temp_t6 < 0x7E0 == 0)) {
        temp_v0_2 = frame.call(func_800080D0, arg0, arg1, arg2, arg3, arg4, arg5);
        ctx->r2 = temp_v0_2;
        return;
    }
    var_a0 += 4;
    if (var_v1_2 == 0xC) {
        var_a3 += 0xC;
        if (var_a3 == S32(frame.local(0x80))) {
            temp_v1_2 = MEM_W(0x10, arg2) + MEM_W(0x14, arg2) * 6;
            temp_v0_3 = MEM_H(-0x18, temp_v1_2) - MEM_H(0, frame.local(0x6A));
            temp_lo = temp_v0_3 * temp_v0_3;
            temp_a0 = MEM_H(-0x16, temp_v1_2) - MEM_H(0, frame.local(0x6E));
            temp_v1_3 = temp_v1_2 - 0x18;
            MEM_W(0, frame.local(0x40)) = temp_v1_3;
            result1 = frame.call_float(func_80070720, float(temp_lo + temp_a0 * temp_a0));
            temp_f2 = result1 * 0.03125f;
            if (temp_f2 > 2.5f) {
                temp_v0 = frame.call(func_800080D0, arg0, arg1, arg2, arg3, arg4, arg5);
                ctx->r2 = temp_v0;
                return;
            }
            MEM_H(0xc, temp_v1_3) = int16_t(MEM_W(0, frame.local(0x68)));
            MEM_H(0xe, temp_v1_3) = int16_t(MEM_W(0, frame.local(0x6C)));
            MEM_H(0x10, temp_v1_3) = int16_t(MEM_W(0, frame.local(0x70)));
            MEM_H(0x12, temp_v1_3) = int16_t(MEM_W(0, frame.local(0x74)));
            MEM_H(0x14, temp_v1_3) = int16_t(MEM_W(0, frame.local(0x78)));
            MEM_H(0x16, temp_v1_3) = int16_t(MEM_W(0, frame.local(0x7C)));
            temp_s1 = (arg5 * 0x10) | (arg3 >> 4);
            temp_a0_2 = MEM_W(0x18, arg2) + (MEM_W(0x1c, arg2) << 5) - 0x20;
            MEM_H(0x1c, temp_a0_2) = temp_s1;
            MEM_H(0x1e, temp_a0_2) = temp_s1;
            MEM_H(0, temp_a0_2) = int16_t(-0x2C - TRUNC_W_S(temp_f2));
            ctx->r2 = arg2;
            return;
        }
        goto loop_3;
    }
    goto loop_4;
}

extern "C" void func_80008878(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_a2 = MEM_W(0xdf40, arg0);
    const int32_t temp_v0 = MEM_W(0xde80, arg0 + temp_a2 * 4);
    MEM_W(0xdf40, arg0) = (temp_a2 + 1) % 48;
    MEM_W(0xdf44, arg0) -= 1;
    MEM_W(0x1c, temp_v0) = 0;
    MEM_W(0x14, temp_v0) = 0;
    MEM_W(0x490, temp_v0) = 0;
    ctx->r2 = temp_v0;
}

extern "C" void func_800088CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0xde80, arg0 + (MEM_W(0xdf40, arg0) + MEM_W(0xdf44, arg0)) % 48 * 4) = arg1;
    ++MEM_W(0xdf44, arg0);
    MEM_W(0x490, arg1) = 1;
}

extern "C" void func_8000891C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, arg0) = arg0 + 0x10;
    MEM_W(0x18, arg0) = arg0 + 0x38;
    MEM_W(0x1c, arg0) = 0;
    MEM_W(0x10, arg0) = arg0 + 0x340;
    MEM_W(0x14, arg0) = 0;
    MEM_W(0x28, arg0) = S32(D_800821C0);
    MEM_W(0x2c, arg0) = 0x10;
    MEM_W(0x20, arg0) = arg0 + 0x338;
    MEM_W(0x24, arg0) = 1;
    int32_t var_v0 = 0;
    int32_t var_v1 = 0;
    do {
        MEM_H(0, MEM_W(0x18, arg0) + var_v1) = -0x2C;
        MEM_B(4, MEM_W(0x18, arg0) + var_v1) = 0;
        MEM_H(0x10, MEM_W(0x18, arg0) + (var_v0 << 5)) = 0;
        MEM_H(0x18, MEM_W(0x18, arg0) + (var_v0 << 5)) = 0;
        MEM_H(0x12, MEM_W(0x18, arg0) + (var_v0 << 5)) = 0;
        const int32_t temp_t3 = var_v0 << 5;
        MEM_H(0x1a, MEM_W(0x18, arg0) + (var_v0 << 5)) = 0;
        const int32_t temp_t6 = var_v0 << 5;
        MEM_H(0x14, MEM_W(0x18, arg0) + (var_v0 << 5)) = 0;
        const int32_t temp_t9 = var_v0 << 5;
        ++var_v0;
        MEM_H(0x1c, MEM_W(0x18, arg0) + temp_t3) = 0;
        MEM_H(0x16, MEM_W(0x18, arg0) + temp_t6) = 0;
        MEM_H(0x1e, MEM_W(0x18, arg0) + temp_t9) = 0;
        var_v1 += 0x20;
    } while (var_v0 != 0x18);
    MEM_W(0x490, arg0) = 0;
}

extern "C" void func_80008A20(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_a0 = 0, temp_a1 = 0, temp_t7 = 0, temp_v1 = 0, var_a2 = 0, var_s0 = 0, var_s0_2 = 0, var_s1 = 0, var_s3 = 0, var_t1 = 0, var_t4 = 0, temp_v0 = 0, var_s2 = 0;
    var_s2 = arg0 + 0x8000;
    var_s0 = 0;
    var_s1 = arg0 + 0x200;
    var_s3 = arg0 + 0x200;
    do {
        frame.call(func_8000891C, var_s1);
        ++var_s0;
        MEM_W(0x5e80, var_s2) = var_s3;
        var_s3 += 0x498;
        var_s1 += 0x498;
        var_s2 += 4;
    } while (var_s0 != 0x30);
    MEM_W(0xdf40, arg0) = 0;
    MEM_W(0xdf44, arg0) = 0x30;
    var_t4 = 0;
    var_a2 = 0;
    do {
        var_s0_2 = 0;
        var_t1 = 0;
loop_4:;
        temp_v1 = var_s0_2 + 1;
        temp_v0 = arg0 + (var_t4 << 6) + var_t1;
        MEM_W(0, temp_v0) = MEM_W(0x24, S32(D_80090950) + MEM_W(0, D_8007DF5C) * 0x44 + var_a2) | (((var_s0_2 * 8) | (var_s0_2 >> 1)) + 0x20);
        temp_a0 = var_s0_2 + 2;
        temp_a1 = var_s0_2 + 3;
        MEM_W(4, temp_v0) = MEM_W(0x24, S32(D_80090950) + MEM_W(0, D_8007DF5C) * 0x44 + var_a2) | (((temp_v1 * 8) | (temp_v1 >> 1)) + 0x20);
        temp_t7 = ((temp_a0 * 8) | (temp_a0 >> 1)) + 0x20;
        var_s0_2 += 4;
        var_t1 += 0x10;
        MEM_W(8, temp_v0) = MEM_W(0x24, S32(D_80090950) + MEM_W(0, D_8007DF5C) * 0x44 + var_a2) | temp_t7;
        MEM_W(0xc, temp_v0) = MEM_W(0x24, S32(D_80090950) + MEM_W(0, D_8007DF5C) * 0x44 + var_a2) | (((temp_a1 * 8) | (temp_a1 >> 1)) + 0x20);
        if (var_s0_2 != 0x10) {
            goto loop_4;
        }
        ++var_t4;
        var_a2 += 4;
    } while (var_t4 != 8);
}

extern "C" void func_80008BD4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_80008000, D_800821C0, arg0, arg1);
}

extern "C" void func_80008C04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x20);
    ctx->r2 = frame.call(func_800080D0, D_800821C0, arg0, arg1, arg2, arg3, arg4);
}

extern "C" void func_80008C54(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x20);
    ctx->r2 = frame.call(func_800085CC, D_800821C0, arg0, arg1, arg2, arg3, arg4);
}

extern "C" void func_800090DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x68);
    int32_t var_fp = 0;
    int32_t var_a1 = arg1;
    int32_t var_a2 = arg2;
    int32_t var_a3 = arg3;
    const int32_t temp_s0 = var_a2;
    uint32_t var_t1 = U32(MEM_W(4, arg0));
    const int32_t temp_v1 = MEM_W(0, MEM_W(0, arg0));
    int32_t var_t2 = MEM_W(0x10, temp_v1);
    const int32_t sp4C = MEM_W(0, var_a3);
    const uint32_t temp_s7 = MEM_W(4, temp_v1) * 0x10 + var_t1;
    const int32_t sp48 = MEM_W(4, var_a3);
    const int32_t sp44 = MEM_W(8, var_a3);
    int32_t var_v0 = MEM_W(0, D_8007FE74);
    const int32_t temp_f16 = TRUNC_W_S(float(MEM_H(2, MEM_W(0, D_8007ED60)) * MEM_HU(0, D_8007ED64)) * load_float(rdram, MEM_W(0, D_8007ED6C), 0x78));
    if (MEM_W(0x1c, MEM_W(0, D_8007D75C)) & 1) {
        var_fp = temp_f16 >> 1;
    } else {
        var_fp = temp_f16;
    }
    if (var_t1 < temp_s7) {
        do {
            const int32_t temp_v1_2 = MEM_H(0, var_t2);
            if (temp_v1_2 != 0) {
                var_a1 = MEM_H(0xe, S32(var_t1));
                if (var_a1 >= 0x40) {
                    const int32_t temp_a1 = ((var_a1 * 3) >> 5) + 0x28;
                    const int32_t temp_at = temp_s0 < temp_a1;
                    var_a1 = temp_s0 - temp_a1;
                    if (temp_at == 0) {
                        const int32_t temp_v0 = var_v0 - 0x50;
                        var_a2 = arg1 + var_a1 * 4;
                        MEM_W(0, MEM_W(0, var_a2)) = ((temp_v0 & 0xFFFFFF) | 0x10000000) + 4;
                        MEM_W(0, var_a2) = temp_v0;
                        MEM_W(0, temp_v0) = 0x10000000;
                        var_v0 = temp_v0 - 0x10;
                        const int32_t temp_t9 = (MEM_W(4, S32(var_t1)) * temp_v1_2) >> 0x15;
                        const int32_t temp_t6 = (temp_t9 * var_fp) >> 0xC;
                        var_a3 = MEM_H(0, S32(var_t1)) - temp_t6;
                        const int32_t temp_v1_3 = temp_t6 * 2 + var_a3;
                        MEM_H(0x20, var_v0) = int16_t(var_a3);
                        MEM_W(0x28, var_v0) = 0x400;
                        MEM_H(0x30, var_v0) = temp_v1_3;
                        MEM_W(0x38, var_v0) = 0x04000400;
                        MEM_H(0x40, var_v0) = int16_t(var_a3);
                        MEM_W(0x48, var_v0) = 0;
                        const int32_t temp_t7 = (temp_t9 * temp_f16) >> 0xC;
                        const int32_t temp_t0 = MEM_H(2, S32(var_t1)) - temp_t7;
                        const int32_t temp_a0 = temp_t7 * 2 + temp_t0;
                        MEM_H(0x22, var_v0) = temp_t0;
                        MEM_H(0x32, var_v0) = temp_t0;
                        MEM_H(0x42, var_v0) = temp_a0;
                        MEM_H(0x50, var_v0) = temp_v1_3;
                        MEM_H(0x52, var_v0) = temp_a0;
                        MEM_W(0x58, var_v0) = 0x04000000;
                        const int32_t temp_v1_4 = MEM_W(4, var_t2);
                        MEM_W(0x24, var_v0) = temp_v1_4;
                        MEM_W(0x34, var_v0) = temp_v1_4;
                        MEM_W(0x44, var_v0) = temp_v1_4;
                        MEM_W(0x54, var_v0) = temp_v1_4;
                        const int32_t temp_v1_5 = MEM_BU(0xd, S32(var_t1));
                        MEM_W(0x2c, var_v0) = 0xF000;
                        MEM_W(0x3c, var_v0) = 0xF000;
                        MEM_W(0x4c, var_v0) = 0xF000;
                        MEM_W(0x5c, var_v0) = 0xF000;
                        MEM_B(0x27, var_v0) = temp_v1_5;
                        MEM_B(0x37, var_v0) = temp_v1_5;
                        MEM_B(0x47, var_v0) = temp_v1_5;
                        MEM_B(0x57, var_v0) = temp_v1_5;
                        const int32_t temp_a0_2 = MEM_BU(3, var_t2) * 4;
                        MEM_W(0x14, var_v0) = MEM_W(0, sp4C + temp_a0_2);
                        MEM_W(0x18, var_v0) = MEM_W(0, sp48 + temp_a0_2);
                        MEM_W(0x1c, var_v0) = MEM_W(0, sp44 + temp_a0_2);
                        MEM_W(0, MEM_W(0, var_a2)) = (var_v0 & 0xFFFFFF) | 0x10000000;
                        MEM_W(0, var_a2) = var_v0;
                        MEM_W(0, var_v0) = 0x10000000;
                        MEM_W(4, var_v0) = S32(D_8007DE20);
                        MEM_W(8, var_v0) = 0;
                        MEM_W(0xc, var_v0) = 0;
                    }
                }
            }
            var_t1 += 0x10;
            var_t2 += 8;
        } while (var_t1 < temp_s7);
    }
    const uint32_t temp_t8 = var_v0 & ~0xF;
    MEM_W(0, D_8007FE74) = S32(temp_t8);
    if (U32(MEM_W(0, D_8007ED84)) >= temp_t8) {
        frame.call(func_8006F63C, D_8009A400, var_a1, var_a2, var_a3);
    }
}

extern "C" void func_800093D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x78);
    if (MEM_W(0x18, arg0) != 0) {
        frame.call(func_8001A9BC, S32(frame.local(0x38)), MEM_W(0, D_8007E924), arg0 + 4);
        if (MEM_H(0, frame.local(0x50)) * MEM_H(0, frame.local(0x50)) + MEM_H(0, frame.local(0x52)) * MEM_H(0, frame.local(0x52)) + MEM_H(0, frame.local(0x54)) * MEM_H(0, frame.local(0x54)) < 0x4001) {
            const int32_t temp_t3 = MEM_HU(0, frame.local(0x62));
            const int32_t temp_t5 = MEM_HU(0, frame.local(0x6C));
            MEM_H(0, frame.local(0x58)) = uint16_t(MEM_HU(0, frame.local(0x58)) >> 2);
            MEM_H(0, frame.local(0x62)) = uint16_t(temp_t3 >> 2);
            MEM_H(0, frame.local(0x6C)) = uint16_t(temp_t5 >> 2);
            const int32_t temp_v0 = frame.call(func_8002D4F4, 0x306);
            MEM_W(0, frame.local(0x2C)) = temp_v0;
            frame.call(func_8000F8D8, MEM_W(0, D_8007E570), temp_v0);
            const int32_t temp_v0_2 = frame.call(func_8002CEC8);
            MEM_W(0, frame.local(0x28)) = temp_v0_2;
            frame.call(func_80019EC4, temp_v0_2, S32(frame.local(0x38)), 0x40);
            const int32_t temp_v1 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1 + 8;
            MEM_W(0, temp_v1) = 0x0403F870;
            MEM_W(4, temp_v1) = MEM_W(0, D_8007ED68) & 0xFFFFFF;
            const int32_t temp_v1_2 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1_2 + 8;
            MEM_W(0, temp_v1_2) = 0x0403F830;
            MEM_W(4, temp_v1_2) = MEM_W(0, frame.local(0x28)) & 0xFFFFFF;
            const int32_t temp_v1_3 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1_3 + 8;
            MEM_W(4, temp_v1_3) = 0x087008B0;
            MEM_W(0, temp_v1_3) = 0x0A000830;
            const int32_t temp_v0_3 = frame.call(func_8002D3DC, arg0);
            const int32_t temp_v1_4 = MEM_W(0, frame.local(0x2C));
            const int32_t temp_a0 = temp_v0_3;
            MEM_W(8, temp_v1_4) = temp_v0_3;
            MEM_W(0xc, temp_v1_4) = S32(D_8007DF18);
            frame.call(func_80023BC0, temp_a0);
            frame.call(func_80023F2C);
        }
    }
}

extern "C" void func_80009560(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    int32_t var_a3 = 0, var_t0 = 0, var_t3 = 0, var_t4 = 0, var_t5 = 0, var_v0 = 0, temp_a0 = 0, temp_a2 = 0, temp_a3 = 0, temp_v0_2 = 0, temp_v1 = 0, temp_v1_2 = 0, var_t1 = 0, var_t2 = 0, temp_a3_2 = 0, temp_t0 = 0, temp_v0 = 0, var_v0_2 = 0;
    MEM_W(4, arg0) = TRUNC_W_S(load_float(rdram, arg1)) & ~0x1FF;
    var_t0 = S32(D_800ABAE0);
    var_t5 = S32(D_800AB7E0);
    MEM_W(8, arg0) = TRUNC_W_S(load_float(rdram, arg1, 4)) & ~0x1FF;
    MEM_W(0x14, arg0) = 0;
    MEM_W(0x18, arg0) = 0;
    var_t4 = S32(D_800AB6E0);
    var_t3 = S32(D_800AB5E0);
    MEM_W(0xc, arg0) = TRUNC_W_S(load_float(rdram, arg1, 8)) & ~0x1FF;
    temp_v0 = MEM_W(0, arg0);
    temp_a3 = MEM_W(0x10, temp_v0);
    temp_a2 = MEM_W(4, temp_v0);
    var_t1 = 0;
    if (temp_a2 > 0) {
        temp_a0 = temp_a2 & 3;
        if (temp_a0 != 0) {
            var_v0 = temp_a3 + 0 * 8;
            do {
                ++var_t1;
                MEM_H(0, var_v0) = 0;
                var_v0 += 8;
            } while (temp_a0 != var_t1);
            if (var_t1 != temp_a2) {
                goto block_5;
            }
        } else {
block_5:;
            var_v0_2 = temp_a3 + var_t1 * 8;
            do {
                var_t1 += 4;
                MEM_H(8, var_v0_2) = 0;
                MEM_H(0x10, var_v0_2) = 0;
                MEM_H(0x18, var_v0_2) = 0;
                var_v0_2 += 0x20;
                MEM_H(-0x20, var_v0_2) = 0;
            } while (var_t1 != temp_a2);
        }
        var_t1 = 0;
    }
    var_a3 = S32(D_800AB8E0);
    do {
        MEM_W(0, var_t3) = S32(D_8007DE38);
        MEM_W(0, var_t4) = S32(D_8007DE98);
        MEM_W(0, var_t5) = var_a3;
        MEM_W(0x80, var_t3) = S32(D_8007DE68);
        MEM_W(0x80, var_t4) = S32(D_8007DED8);
        MEM_W(0x80, var_t5) = var_t0;
        if (var_t1 == 0x1F) {
            var_t2 = 8;
        } else {
            temp_v0_2 = var_t1 - 3;
            if (var_t1 >= 4) {
                temp_v1 = 0x40 / temp_v0_2 - temp_v0_2 * 2 + 0x47;
                var_t2 = temp_v1;
                if (temp_v1 >= 0x100) {
                    var_t2 = 0xFF;
                }
            } else {
                var_t2 = var_t1 << 6;
            }
        }
        temp_v1_2 = var_t2 & 0xFF;
        MEM_W(4, var_a3) = temp_v1_2 | ~0xFF;
        MEM_W(0, var_a3) = 0xFA001700;
        temp_a3_2 = var_a3 + 8;
        MEM_W(8, var_a3) = 0xDF000000;
        MEM_W(4, temp_a3_2) = 0;
        var_a3 = temp_a3_2 + 8;
        MEM_W(4, var_t0) = temp_v1_2 | 0xFFC08000;
        MEM_W(0, var_t0) = 0xFA001700;
        temp_t0 = var_t0 + 8;
        MEM_W(8, var_t0) = 0xDF000000;
        MEM_W(4, temp_t0) = 0;
        var_t0 = temp_t0 + 8;
        ++var_t1;
        var_t3 += 4;
        var_t4 += 4;
        var_t5 += 4;
    } while (var_t1 != 0x20);
    frame.call(func_80002200, D_800AB3E0, 0x99A100, 0);
}

extern "C" void func_800097E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, arg0) = 0;
    MEM_W(4, arg0) = 0;
    MEM_W(8, arg0) = 0;
    MEM_W(0xc, arg0) = 0;
}

extern "C" void func_800097F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800097E0, arg0);
    MEM_W(0x10, arg0) = 1;
}

extern "C" void func_80009824(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800097F8, arg0);
}

extern "C" void func_80009844(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x160);
    float result1 = 0, result2 = 0, result3 = 0, result4 = 0, temp_f0 = 0, temp_f0_2 = 0, temp_f18 = 0, temp_f20 = 0, temp_f20_2 = 0, temp_f20_3 = 0, temp_f8 = 0;
    int32_t temp_a1 = 0, temp_t1 = 0, temp_t3_2 = 0, temp_t5 = 0, temp_v0 = 0, temp_v1_5 = 0, temp_at = 0, temp_lo = 0, temp_s1 = 0, temp_s4 = 0, temp_t0 = 0, temp_t0_2 = 0, temp_t2_2 = 0, temp_t3 = 0, temp_t3_3 = 0, temp_t9 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v0_5 = 0, temp_v0_6 = 0, temp_v0_7 = 0, var_s0_2 = 0, var_s0_3 = 0, var_s0_4 = 0, var_s1 = 0, var_s1_2 = 0, var_s1_3 = 0, var_s2 = 0, var_s2_2 = 0, var_s2_3 = 0, var_s3 = 0, var_s3_2 = 0, var_s3_3 = 0, var_s4 = 0, var_s4_2 = 0, var_s5 = 0, var_s5_2 = 0, var_s5_3 = 0, var_v0 = 0, var_v0_2 = 0, var_v0_3 = 0, var_v0_4 = 0, var_v0_5 = 0, var_v1 = 0, temp_s0 = 0, temp_t2 = 0, temp_t8 = 0, temp_v0_2 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_6 = 0, var_s0 = 0;
    temp_f0 = load_float(rdram, D_8009A440);
    store_float(rdram, frame.local(0x15C), 0, temp_f0);
    store_float(rdram, frame.local(0x158), 0, temp_f0);
    MEM_W(0, frame.local(0xE4)) = 0;
    MEM_W(0, frame.local(0xE0)) = 0;
    MEM_W(0, frame.local(0xDC)) = 0;
    MEM_W(0, frame.local(0xD8)) = 0;
    MEM_W(0, frame.local(0xC4)) = 0;
    MEM_W(0, frame.local(0xB8)) = 0;
    temp_v1 = MEM_W(0, arg1);
    if (temp_v1 == 0) {
        goto block_40;
    }
    temp_v0 = MEM_W(4, arg1);
    MEM_W(0, frame.local(0xC8)) = temp_v0;
    temp_t8 = MEM_HU(2, temp_v1);
    temp_t2 = MEM_HU(4, temp_v1);
    temp_lo = MEM_HU(0, temp_v1) * 0x14;
    temp_t0 = MEM_W(8, temp_v0);
    MEM_W(0, frame.local(0xD0)) = temp_t0;
    var_s1 = -1;
    if (S32(frame.call(func_80014890, arg3, temp_t0 + temp_lo, temp_t0 + temp_t8 * 0x14, temp_t0 + temp_t2 * 0x14)) == 0) {
        goto block_3;
    }
    var_s2 = 1;
    var_s0 = MEM_W(0, arg1);
    var_s5 = MEM_W(0, frame.local(0x74));
    var_s3 = MEM_W(0, frame.local(0x78));
    goto block_53;
block_3:;
loop_4:;
    frame.call(func_8001A320, S32(frame.local(0xAC)), arg2);
    frame.call(func_8001A3E8, S32(frame.local(0x94)), arg3, S32(frame.local(0xAC)));
    frame.call(func_8001A520, S32(frame.local(0x94)));
    var_s0_2 = 0;
    var_s5_2 = arg1 + 0x50;
loop_5:;
    temp_f0_2 = frame.call_float(func_8001A480, S32(frame.local(0x94)), var_s5_2);
    temp_f20 = temp_f0_2;
    if (!(temp_f0_2 < 0.0f)) {
        goto block_18;
    }
    temp_s4 = arg1 + var_s0_2 * 0xC + 0x14;
    frame.call(func_8001A3E8, S32(frame.local(0x11C)), temp_s4, S32(frame.local(0xAC)));
    result1 = frame.call_float(func_8001A480, S32(frame.local(0x11C)), var_s5_2);
    frame.call(func_8001A3AC, S32(frame.local(0xA0)), S32(frame.local(0xAC)), S32(frame.local(0x94)), result1 / temp_f20);
    if (var_s0_2 >= 2) {
        goto block_8;
    }
    var_v0 = var_s0_2 + 1;
    goto block_9;
block_8:;
    var_v0 = 0;
block_9:;
    frame.call(func_8001A3E8, S32(frame.local(0x11C)), S32(frame.local(0xA0)), arg1 + var_v0 * 0xC + 0x14);
    if (var_s0_2 >= 2) {
        goto block_11;
    }
    var_v0_2 = var_s0_2 + 1;
    goto block_12;
block_11:;
    var_v0_2 = 0;
block_12:;
    result2 = frame.call_float(func_8001A480, S32(frame.local(0x11C)), arg1 + var_v0_2 * 8 + 0x50);
    if (!(result2 >= 0.0f)) {
        goto block_18;
    }
    frame.call(func_8001A3E8, S32(frame.local(0x11C)), S32(frame.local(0xA0)), temp_s4);
    if (var_s0_2 == 0) {
        goto block_15;
    }
    var_v0_3 = var_s0_2 - 1;
    goto block_16;
block_15:;
    var_v0_3 = 2;
block_16:;
    result3 = frame.call_float(func_8001A480, S32(frame.local(0x11C)), arg1 + var_v0_3 * 8 + 0x50);
    if (!(result3 >= 0.0f)) {
        goto block_18;
    }
    var_s1 = var_s0_2;
    goto block_19;
block_18:;
    ++var_s0_2;
    var_s5_2 += 8;
    if (var_s0_2 < 3) {
        goto loop_5;
    }
block_19:;
    if (var_s1 != -1) {
        goto block_21;
    }
    var_s2 = 0;
    goto block_41;
block_21:;
    temp_v1_2 = MEM_W(0, arg1);
    if (MEM_B(8, temp_v1_2) != -0x80) {
        goto block_27;
    }
    temp_v0_2 = MEM_W(0x10, MEM_W(4, arg1)) + MEM_H(6, temp_v1_2) * 0xC + var_s1 * 4;
    temp_a1 = MEM_H(0, temp_v0_2);
    if (temp_a1 != -1) {
        goto block_24;
    }
    MEM_W(0, arg1) = 0;
    MEM_W(4, arg1) = 0;
    var_s2 = 0;
    goto block_41;
block_24:;
    temp_t1 = MEM_W(0, MEM_W(0, arg0) + temp_a1 * 4);
    temp_t3 = MEM_H(2, temp_v0_2) * 0xA;
    if (temp_t1 == 0) {
        goto block_26;
    }
    temp_t2_2 = MEM_W(0, temp_t1);
    temp_v0_3 = MEM_W(8, temp_t1);
    MEM_W(4, arg1) = temp_t1;
    MEM_W(0, arg1) = temp_t2_2 + temp_t3;
    MEM_W(0, frame.local(0xC8)) = temp_t1;
    MEM_W(0, frame.local(0xD0)) = temp_v0_3;
    goto block_30;
block_26:;
    MEM_W(0, arg1) = 0;
    MEM_W(4, arg1) = 0;
    var_s2 = 0;
    goto block_41;
block_27:;
    temp_s0 = MEM_B(6, temp_v1_2 + var_s1);
    if (temp_s0 != 0) {
        goto block_29;
    }
    var_s2 = 0;
    goto block_41;
block_29:;
    MEM_W(0, arg1) = temp_v1_2 + temp_s0 * 0xA;
block_30:;
    temp_v1_3 = MEM_W(0, arg1);
    temp_v0_4 = frame.call(func_80014890, arg3, MEM_W(0, frame.local(0xD0)) + MEM_HU(0, temp_v1_3) * 0x14, MEM_W(0, frame.local(0xD0)) + MEM_HU(2, temp_v1_3) * 0x14, MEM_W(0, frame.local(0xD0)) + MEM_HU(4, temp_v1_3) * 0x14);
    var_s0_3 = 0;
    if (temp_v0_4 == 0) {
        goto block_32;
    }
    var_s2 = 1;
    var_s0 = MEM_W(0, arg1);
    var_s5 = MEM_W(0, frame.local(0x74));
    var_s3 = MEM_W(0, frame.local(0x78));
    goto block_53;
block_32:;
    var_s5_3 = arg1 + 0x50;
    var_s4 = arg1 + 0x14;
    var_s1_2 = arg1 + 0x38;
    var_s2_2 = 0;
loop_33:;
    var_v0_4 = 0;
    if (var_s0_3 >= 2) {
        goto block_35;
    }
    var_s3_2 = var_s0_3 + 1;
    var_v0_4 = var_s3_2;
    goto block_36;
block_35:;
    var_s3_2 = var_s0_3 + 1;
block_36:;
    temp_v1_4 = MEM_W(0, arg1);
    frame.call(func_8001A3E8, var_s1_2, MEM_W(0, frame.local(0xD0)) + MEM_HU(0, temp_v1_4 + var_v0_4 * 2) * 0x14, MEM_W(0, frame.local(0xD0)) + MEM_HU(0, temp_v1_4 + var_s2_2) * 0x14);
    frame.call(func_8001A520, var_s1_2);
    frame.call(func_8001A5F0, var_s5_3, var_s1_2);
    frame.call(func_80019F60, var_s4, MEM_W(0, frame.local(0xD0)) + MEM_HU(0, MEM_W(0, arg1) + var_s2_2) * 0x14);
    var_s0_3 = var_s3_2;
    var_s5_3 += 8;
    var_s4 += 0xC;
    var_s1_2 += 8;
    var_s2_2 += 2;
    if (var_s3_2 != 3) {
        goto loop_33;
    }
    var_s1 = -1;
    temp_v0_5 = MEM_W(0, frame.local(0xB8)) + 1;
    var_s2 = 0;
    if (temp_v0_5 < 6) {
        goto block_39;
    }
    goto block_41;
block_39:;
    MEM_W(0, frame.local(0xB8)) = temp_v0_5;
    goto loop_4;
block_40:;
    var_s2 = 0;
block_41:;
block_42:;
    if (MEM_W(0x10, arg1) == 0) {
        goto block_44;
    }
    MEM_W(8, arg1) = 0;
    MEM_W(0xc, arg1) = 0;
block_44:;
    var_s3 = MEM_W(0xc, arg1);
loop_45:;
    if (var_s3 < MEM_W(4, arg0)) {
        goto block_48;
    }
    var_s3 = 0;
    if (MEM_W(0x10, arg1) != 0) {
        goto block_71;
    }
    MEM_W(8, arg1) = 0;
block_48:;
    temp_v1_5 = MEM_W(0, MEM_W(0, arg0) + var_s3 * 4);
    if (temp_v1_5 != 0) {
        goto block_50;
    }
    ++var_s3;
    MEM_W(8, arg1) = 0;
    goto loop_45;
block_50:;
    temp_v0_6 = MEM_W(0, temp_v1_5);
    var_s0 = temp_v0_6 + MEM_W(8, arg1) * 0xA;
    var_s5 = temp_v0_6 + MEM_W(4, temp_v1_5) * 0xA;
    temp_t0_2 = MEM_W(8, temp_v1_5);
    if (var_s0 == var_s5) {
        goto block_70;
    }
    MEM_W(0, frame.local(0xC8)) = temp_v1_5;
    MEM_W(0, frame.local(0xD0)) = temp_t0_2;
block_52:;
    temp_v0_7 = frame.call(func_80014890, arg3, MEM_W(0, frame.local(0xD0)) + MEM_HU(0, var_s0) * 0x14, MEM_W(0, frame.local(0xD0)) + MEM_HU(2, var_s0) * 0x14, MEM_W(0, frame.local(0xD0)) + MEM_HU(4, var_s0) * 0x14);
    if (temp_v0_7 == 0) {
        goto block_66;
    }
block_53:;
    temp_s1 = MEM_W(0, frame.local(0xD0)) + MEM_HU(0, var_s0) * 0x14;
    frame.call(func_8001A0C8, S32(frame.local(0xF4)), MEM_W(0, frame.local(0xD0)) + MEM_HU(2, var_s0) * 0x14, temp_s1);
    frame.call(func_8001A0C8, S32(frame.local(0xE8)), MEM_W(0, frame.local(0xD0)) + MEM_HU(4, var_s0) * 0x14, temp_s1);
    frame.call(func_8001A174, S32(frame.local(0x100)), S32(frame.local(0xF4)), S32(frame.local(0xE8)));
    if (!(load_float(rdram, frame.local(0x108)) <= 0.0f)) {
        goto block_56;
    }
    if (var_s2 == 0) {
        goto block_66;
    }
    var_s2 = 0;
    goto block_42;
block_56:;
    frame.call(func_8001A2AC, S32(frame.local(0x100)));
    frame.call(func_8001A0C8, S32(frame.local(0x11C)), temp_s1, arg3);
    frame.call(func_80019F60, S32(frame.local(0x110)), arg3);
    result4 = frame.call_float(func_8001A090, S32(frame.local(0x11C)), S32(frame.local(0x100)));
    temp_f18 = load_float(rdram, frame.local(0x118)) + result4 / load_float(rdram, frame.local(0x108));
    temp_f8 = load_float(rdram, frame.local(0x158));
    store_float(rdram, frame.local(0x118), 0, temp_f18);
    temp_f20_2 = load_float(rdram, arg3, 8) + 1.5f - temp_f18;
    if (!(temp_f20_2 >= 0.0f)) {
        goto block_59;
    }
    if (!(temp_f20_2 < temp_f8)) {
        goto block_59;
    }
    temp_t3_2 = MEM_W(0, frame.local(0xC8));
    MEM_W(0, frame.local(0xE0)) = var_s0;
    store_float(rdram, frame.local(0x158), 0, temp_f20_2);
    MEM_W(0, frame.local(0xD8)) = temp_t3_2;
    frame.call(func_80019F60, S32(frame.local(0x128)), S32(frame.local(0x110)));
    frame.call(func_80019F60, S32(frame.local(0x140)), S32(frame.local(0x100)));
block_59:;
    temp_f20_3 = temp_f20_2 - 1.5f;
    if (!(temp_f20_3 <= 0.0f)) {
        goto block_62;
    }
    if (!(load_float(rdram, frame.local(0x15C)) < temp_f20_3)) {
        goto block_62;
    }
    temp_t5 = MEM_W(0, frame.local(0xC8));
    MEM_W(0, frame.local(0xE4)) = var_s0;
    store_float(rdram, frame.local(0x15C), 0, temp_f20_3);
    MEM_W(0, frame.local(0xDC)) = temp_t5;
    frame.call(func_80019F60, S32(frame.local(0x134)), S32(frame.local(0x110)));
    frame.call(func_80019F60, S32(frame.local(0x14C)), S32(frame.local(0x100)));
block_62:;
    if (var_s2 == 0) {
        goto block_66;
    }
    if (MEM_W(0, frame.local(0xE0)) != 0) {
        goto block_71;
    }
    if (MEM_W(0, frame.local(0xE4)) != 0) {
        goto block_71;
    }
    var_s2 = 0;
    goto block_42;
block_66:;
    temp_t9 = MEM_W(0, frame.local(0xC4)) + 1;
    if (MEM_W(0x10, arg1) != 0) {
        goto block_69;
    }
    temp_at = temp_t9 < 0x200;
    MEM_W(0, frame.local(0xC4)) = temp_t9;
    if (temp_at != 0) {
        goto block_69;
    }
    temp_t3_3 = MEM_W(0, MEM_W(0, frame.local(0xC8)));
    MEM_W(0xc, arg1) = var_s3;
    MEM_W(8, arg1) = (var_s0 - temp_t3_3) / 10;
    goto block_71;
block_69:;
    var_s0 += 0xA;
    if (var_s0 != var_s5) {
        goto block_52;
    }
block_70:;
    MEM_W(8, arg1) = 0;
    ++var_s3;
    goto loop_45;
block_71:;
    if (MEM_W(0, frame.local(0xE0)) == 0) {
        goto block_73;
    }
    MEM_W(0, arg1) = MEM_W(0, frame.local(0xE0));
    MEM_W(4, arg1) = MEM_W(0, frame.local(0xD8));
    store_float(rdram, arg1, 0x68, load_float(rdram, frame.local(0x158)));
    frame.call(func_80019F60, arg1 + 0x78, S32(frame.local(0x128)));
    frame.call(func_80019F60, arg1 + 0x6C, S32(frame.local(0x140)));
    goto block_75;
block_73:;
    if (MEM_W(0, frame.local(0xE4)) == 0) {
        goto block_81;
    }
    MEM_W(0, arg1) = MEM_W(0, frame.local(0xE4));
    MEM_W(4, arg1) = MEM_W(0, frame.local(0xDC));
    store_float(rdram, arg1, 0x68, load_float(rdram, frame.local(0x15C)));
    frame.call(func_80019F60, arg1 + 0x78, S32(frame.local(0x134)));
    frame.call(func_80019F60, arg1 + 0x6C, S32(frame.local(0x14C)));
block_75:;
    var_v1 = 0;
    var_s0_4 = arg1 + 0x38;
    var_s1_3 = 0;
    var_s3_3 = arg1 + 0x50;
    var_s4_2 = arg1 + 0x14;
    MEM_W(0, frame.local(0xD0)) = MEM_W(8, MEM_W(4, arg1));
loop_76:;
    if (var_v1 >= 2) {
        goto block_78;
    }
    var_s2_3 = var_v1 + 1;
    var_v0_5 = var_s2_3;
    goto block_79;
block_78:;
    var_v0_5 = 0;
    var_s2_3 = var_v1 + 1;
block_79:;
    temp_v1_6 = MEM_W(0, arg1);
    frame.call(func_8001A3E8, var_s0_4, MEM_W(0, frame.local(0xD0)) + MEM_HU(0, temp_v1_6 + var_v0_5 * 2) * 0x14, MEM_W(0, frame.local(0xD0)) + MEM_HU(0, temp_v1_6 + var_s1_3) * 0x14);
    frame.call(func_8001A520, var_s0_4);
    frame.call(func_8001A5F0, var_s3_3, var_s0_4);
    frame.call(func_80019F60, var_s4_2, MEM_W(0, frame.local(0xD0)) + MEM_HU(0, MEM_W(0, arg1) + var_s1_3) * 0x14);
    var_v1 = var_s2_3;
    var_s0_4 += 8;
    var_s1_3 += 2;
    var_s3_3 += 8;
    var_s4_2 += 0xC;
    if (var_s2_3 != 3) {
        goto loop_76;
    }
    return;
block_81:;
    MEM_W(0, arg1) = 0;
    MEM_W(4, arg1) = 0;
}

extern "C" void func_8000A1C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80009844, MEM_W(0, D_800821B0) + 0x20, arg0, arg1, arg2);
}

extern "C" void func_8000A200(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, D_8007E0A8) = arg0;
}

extern "C" void func_8000A218(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007DF44) = 1;
    MEM_W(0, D_8007DF4C) = 0x18;
}

extern "C" void func_8000A240(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            if (MEM_W(0, S32(D_800BB1EC) + var_s0 * 0x18A0) != 0) {
                frame.call(func_8000D8F8, var_s0 * 0x18A0 + S32(D_800BA7F0));
            }
            ++var_s0;
        } while (var_s0 < MEM_W(0, D_80080D90));
    }
    frame.call(func_80001F1C);
    frame.call(func_80044F60);
    frame.call(func_80046D00);
}

extern "C" void func_8000A30C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_80001D34, S32(0x8000a240));
    frame.call(func_80011BB8);
    frame.call(func_8001F9CC);
    frame.call(func_80024038);
    int32_t var_s0 = 0;
    if (MEM_W(0, D_8007E574) > 0) {
        do {
            frame.call(func_80010A5C, var_s0 * 0x1418 + S32(D_800ABE40));
            frame.call(func_8004D020);
            ++var_s0;
        } while (var_s0 < MEM_W(0, D_8007E574));
    }
    frame.call(func_80044FA8);
    frame.call(func_80046D20);
    frame.call(func_80024094);
    frame.call(func_80024D38);
    if (MEM_W(0, D_8007EDBC) != 0) {
        frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
        frame.call(func_8002430C, 0, 0, 0);
    }
    int32_t var_s0_2 = 0;
    if (MEM_W(0, D_8007E574) > 0) {
        do {
            frame.call(func_80010ECC, var_s0_2 * 0x1418 + S32(D_800ABE40));
            frame.call(func_8004D120);
            ++var_s0_2;
        } while (var_s0_2 < MEM_W(0, D_8007E574));
    }
    frame.call(func_80044FC8);
    frame.call(func_80046D40);
    if (MEM_W(0, D_8007DF48) != 0 && ((frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C))), frame.call(func_80024364, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)), MEM_W(0, D_8007DF50), MEM_W(0, D_8007DF54), MEM_W(0, D_8007DF58), MEM_W(0, D_8007DF48)), MEM_W(0, D_8007DF50) != 0) || MEM_W(0, D_8007DF54) != 0 || MEM_W(0, D_8007DF58) != 0)) {
        frame.call(func_800241C0);
    }
    frame.call(func_80024FCC);
    frame.call(func_80025350);
    frame.call(func_800214C8);
}

extern "C" void func_8000A5A0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x68);
    int32_t result1 = 0, sp64 = 0, sp60 = 0, sp5C = 0, sp58 = 0, sp54 = 0, sp50 = 0, sp4C = 0, sp44 = 0, sp40 = 0, sp38 = 0, sp34 = 0, sp30 = 0, temp_at = 0, temp_at_2 = 0, temp_at_3 = 0, temp_f6 = 0, temp_s1 = 0, temp_t0 = 0, temp_t0_2 = 0, temp_t0_3 = 0, temp_t0_4 = 0, temp_t1 = 0, temp_t1_2 = 0, temp_t2 = 0, temp_t2_2 = 0, temp_t2_3 = 0, temp_t2_5 = 0, temp_t3 = 0, temp_t3_3 = 0, temp_t4 = 0, temp_t4_2 = 0, temp_t5 = 0, temp_t5_2 = 0, temp_t5_3 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t6_3 = 0, temp_t6_5 = 0, temp_t7 = 0, temp_t7_2 = 0, temp_t7_3 = 0, temp_t8 = 0, temp_t8_2 = 0, temp_t8_3 = 0, temp_t9 = 0, temp_t9_2 = 0, temp_t9_3 = 0, temp_t9_4 = 0, temp_v0 = 0, var_a1 = 0, var_s0 = 0, var_s1 = 0, var_s1_2 = 0, var_s1_3 = 0, temp_t2_4 = 0, temp_t3_2 = 0, temp_t6_4 = 0;
    float sp48 = 0;
    sp54 = frame.call(func_8002AD30, 2);
    frame.call(func_8002AC60, 2, 0, 0, 0xFF, D_8009A450);
    sp64 = 0;
    do {
        sp60 = arg0 + sp64 * 0x7C;
        frame.call(func_80003620, sp60);
        if (MEM_W(0, D_800923E4) == 0xA || MEM_W(0, D_800923E4) == 0xB || MEM_W(0, D_800923E4) == 0x11 || MEM_W(0, D_800923E4) == 0x12 || MEM_W(0, D_800923E4) == 0x13 || MEM_W(0, D_800923E4) == 0xF || MEM_W(0, D_800923E4) == 0x10) {
            if (MEM_W(0, D_800923E4) != 0x11 && MEM_W(0, D_800923E4) != 0x12 && MEM_W(0, D_800923E4) != 0x13) {
                MEM_B(0x24, sp60) = 0;
                MEM_B(0x25, sp60) = 0;
                store_float(rdram, sp60, 0x18, 0.0f);
                store_float(rdram, sp60, 0x1c, 0.0f);
                MEM_B(0x26, sp60) = 0;
                store_float(rdram, sp60, 0x20, 0.0f);
            }
            if (sp64 == 0 && MEM_W(0, D_8007DF44) == 0 && (MEM_W(0, D_800923E4) == 0x11 || MEM_W(0, D_800923E4) == 0x12 || MEM_W(0, D_800923E4) == 0x13 || MEM_W(0, D_800923E4) == 0xB || MEM_W(0, D_800923E4) == 0xA || MEM_W(0, D_8007E0AC) != 0) && (S32(frame.call(func_80003658, sp60, 0xC030)) != 0 || (MEM_W(0, D_800923E4) == 0x12 || MEM_W(0, D_800923E4) == 0x13) && load_float(rdram, S32(D_800BA7F0), 0xac0) > 60.0f)) {
                frame.call(func_8000A218);
            }
            if (MEM_W(0, D_800923E4) != 0x11 && MEM_W(0, D_800923E4) != 0x12 && MEM_W(0, D_800923E4) != 0x13) {
                MEM_W(0, sp60) = 0x40000;
            }
        }
        temp_t9 = sp64 + 1;
        temp_at = temp_t9 < 4;
        sp64 = temp_t9;
    } while (temp_at != 0);
    temp_t0 = MEM_W(0, D_80080D90);
    sp64 = 0;
    if (temp_t0 > 0) {
        do {
            frame.call(func_800308A4, sp64 * 0x18A0 + S32(D_800BA7F0));
            temp_t6 = MEM_W(0, D_80080D90);
            temp_t5 = sp64 + 1;
            sp64 = temp_t5;
        } while (temp_t5 < temp_t6);
    }
    frame.call(func_8000759C, D_8007DDB0);
    sp64 = 0;
    do {
        sp60 = arg0 + sp64 * 0x7C;
        temp_t2 = sp64 * 2;
        sp5C = ((((sp64 * 0xA) << 5) + temp_t2) * 4 - temp_t2) * 8 + S32(D_800ABE40);
        if (MEM_W(0, D_8007E588) != 0) {
            MEM_B(0x26, sp60) = int8_t(-MEM_B(0x26, sp60));
            store_float(rdram, sp60, 0x20, -load_float(rdram, sp60, 0x20));
        }
        if (S32(frame.call(func_80003658, sp60, 0x1000)) != 0 && MEM_W(0, D_800923E4) != 0xF && MEM_W(0, D_800923E4) != 0x10 && MEM_W(0, D_800923E4) != 0xA && MEM_W(0, D_800923E4) != 0xB && MEM_W(0, D_800923E4) != 0x11 && MEM_W(0, D_800923E4) != 0x12 && MEM_W(0, D_800923E4) != 0x13) {
            if (MEM_W(0x2ec, sp5C) != 0) {
                sp4C = MEM_W(0x2f0, sp5C);
            } else {
                sp4C = MEM_W(0x2e8, sp5C);
            }
            if (sp4C < 2) {
                ++sp4C;
            } else {
                sp4C = 0;
            }
            if (MEM_W(0, D_8007DF94) == 2) {
                MEM_W(0x2e8, sp5C) = sp4C;
                MEM_W(0x2f0, sp5C) = sp4C;
                MEM_W(0x2ec, sp5C) = 1;
            } else {
                MEM_W(0x2e8, sp5C) = sp4C;
                MEM_W(0x2ec, sp5C) = 0;
            }
            frame.call(func_800241C0);
        }
        if (S32(frame.call(func_80003658, sp60, 0x100)) != 0 && MEM_W(0, D_800923E4) != 0xF && MEM_W(0, D_800923E4) != 0x10 && MEM_W(0, D_800923E4) != 0xB && MEM_W(0, D_800923E4) != 0x11 && MEM_W(0, D_800923E4) != 0x12 && MEM_W(0, D_800923E4) != 0x13 && MEM_W(0, D_800923E4) != 0xA) {
            temp_s1 = MEM_W(0x74, sp5C);
            switch (temp_s1) {
            case 0:
                frame.call(func_8000F9A4, sp5C, 1);
                break;
            case 1:
                frame.call(func_8000F9A4, sp5C, 3);
                break;
            default:
            case 3:
                if (MEM_W(0, D_8007E574) == 2) {
                    var_s1 = 0;
                } else {
                    var_s1 = 1;
                }
                frame.call(func_8000F9A4, sp5C, var_s1);
                break;
            }
        }
        frame.call(func_8000E0B8, sp5C, MEM_W(0, sp60) & 0x400);
        temp_t6_2 = sp64 + 1;
        temp_at_2 = temp_t6_2 < 2;
        sp64 = temp_t6_2;
    } while (temp_at_2 != 0);
    sp64 = 0;
    do {
        sp58 = MEM_W(0, S32(D_800ABE30) + sp64 * 4) * 0x18A0 + S32(D_800BA7F0);
        sp60 = arg0 + sp64 * 0x7C;
        if (MEM_W(0, sp60) & 0x40000) {
            var_s1_2 = 1;
        } else {
            var_s1_2 = 0;
        }
        frame.call(func_800301F0, sp58, var_s1_2);
        if (MEM_W(0, sp60) & 0x20000) {
            var_s1_3 = 1;
        } else {
            var_s1_3 = 0;
        }
        frame.call(func_800302B4, sp58, var_s1_3);
        temp_t2_2 = sp64 + 1;
        temp_at_3 = temp_t2_2 < 2;
        sp64 = temp_t2_2;
    } while (temp_at_3 != 0);
    if (MEM_W(0, D_800923E4) == 0xF) {
        if (load_float(rdram, S32(D_800BA7F0), 0xac0) < 7.0f) {
            sp48 = 1.0f;
            frame.call(func_800301F0, D_800BA7F0, 0);
        } else if (load_float(rdram, S32(D_800BA7F0), 0xac0) < 15.0f) {
            sp48 = (15.0f - load_float(rdram, S32(D_800BA7F0), 0xac0)) * 0.125f;
            var_a1 = 0;
            if (load_float(rdram, S32(D_800BA7F0), 0xac0) > 11.0f) {
                var_a1 = 1;
            }
            frame.call(func_800301F0, D_800BA7F0, var_a1);
        } else {
            sp48 = 0.0f;
            frame.call(func_800301F0, D_800BA7F0, 1);
        }
        frame.call(func_80030900, D_800BA7F0, S32(D_800BA7F0) + 0x14, load_float(rdram, D_8009A47C) * sp48 * load_float(rdram, arg0, 0x1f0));
        result1 = frame.call(func_80015118);
        temp_f6 = result1 & 0x127;
        store_float(rdram, S32(D_800BA7F0), 0x1898, (float(temp_f6) + load_float(rdram, D_8009A480)) * load_float(rdram, D_8009A484) * sp48 + load_float(rdram, D_8009A488));
    }
    if (MEM_W(0, D_8007DF40) != 0) {
        frame.call(func_8002AC60, 2, 0, 0x80, 0x80, D_8009A45C);
        if (MEM_W(0, D_800923E4) == 7) {
            MEM_W(0, D_80080D90) = 2;
            frame.call(func_80019EC4, S32(D_800BA7F0) + 0x18A0, D_800BA7F0, 0x18A0);
            MEM_B(0x313c, S32(D_800BA7F0)) &= ~1;
            sp44 = S32(D_800BA7F0) + 0x18A0;
            MEM_W(0x2368, S32(D_800BA7F0)) = 1;
            sp40 = S32(D_800BA7F0);
            MEM_W(0xac8, S32(D_800BA7F0)) = 0;
        }
        frame.call(func_800040E0);
        if (MEM_W(0, D_800923E4) == 7) {
            frame.call(func_80019EC4, S32(D_800BA7F0) + 0xAC8, S32(D_800BA7F0) + 0x2368, 0x4C);
            frame.call(func_80019EC4, S32(D_800BA7F0) + 0xB14, S32(D_800BA7F0) + 0x23B4, 0x54);
            var_s0 = 0;
            if (0 < 4) {
                do {
                    MEM_W(0x19b0, var_s0 * 0x84 + S32(D_800BA7F0)) = S32(D_800BA7F0) + 0x18A0;
                    ++var_s0;
                } while (var_s0 < 4);
            }
            sp38 = S32(D_800BA7F0);
            MEM_W(0xac8, S32(D_800BA7F0)) = 0;
            MEM_W(0, D_80080D90) = 1;
        }
    }
    frame.call(func_8002AC60, 2, 0xFF, 0xFF, 0, D_8009A460);
    frame.call(func_80016DD8);
    temp_t6_3 = MEM_W(0, D_80080D90);
    sp64 = 0;
    if (temp_t6_3 > 0) {
        do {
            if (MEM_W(0, D_8007DF40) != 0 && sp64 < MEM_W(0, D_80080D94)) {
                temp_t3_2 = MEM_W(0, S32(D_800ABE30) + sp64 * 4) * 0x18A0 + S32(D_800BA7F0);
                sp34 = temp_t3_2;
                if (MEM_W(0xac8, temp_t3_2) == 0) {
                    frame.call(func_80016DF8, arg0, arg0 + sp64 * 0x7C, MEM_W(0, S32(D_800ABE30) + sp64 * 4) * 0x18A0 + S32(D_800BA7F0));
                }
            }
            if (MEM_W(0, D_80092CC8) != 0) {
                store_float(rdram, S32(D_800BB5A8) + sp64 * 0x18A0, 0, 0.0f);
                store_float(rdram, S32(D_800BB5AC) + sp64 * 0x18A0, 0, 0.0f);
                store_float(rdram, S32(D_800BB5B0) + sp64 * 0x18A0, 0, 0.0f);
                store_float(rdram, S32(D_800BB5B4) + sp64 * 0x18A0, 0, 0.0f);
                store_float(rdram, S32(D_800BB598) + sp64 * 0x18A0, 0, 2000.0f);
                store_float(rdram, S32(D_800BB59C) + sp64 * 0x18A0, 0, 2000.0f);
                store_float(rdram, S32(D_800BB5A0) + sp64 * 0x18A0, 0, 2000.0f);
                store_float(rdram, S32(D_800BB5A4) + sp64 * 0x18A0, 0, 2000.0f);
                frame.call(func_800301F0, sp64 * 0x18A0 + S32(D_800BA7F0), 1);
                MEM_W(0, S32(D_800BB5D4) + sp64 * 0x18A0) = -1;
            } else if (MEM_W(0, S32(D_800BB5D4) + sp64 * 0x18A0) == -1) {
                MEM_W(0, S32(D_800BB5D4) + sp64 * 0x18A0) = 0;
            }
            temp_t3 = MEM_W(0, D_80080D90);
            temp_t4 = sp64 + 1;
            sp64 = temp_t4;
        } while (temp_t4 < temp_t3);
    }
    sp50 = MEM_W(0, D_8007E700);
    temp_t5_2 = MEM_W(0, D_80080D90);
    sp64 = 0;
    if (temp_t5_2 > 0) {
        do {
            if (MEM_W(0, D_8007DF40) != 0) {
                MEM_W(0, D_8007E700) = MEM_W(0, S32(D_800BB390) + sp64 * 0x18A0);
                frame.call(func_8001C52C, sp64 * 0x18A0 + S32(D_800BA7F0));
                temp_t6_4 = sp64 * 0x18A0 + S32(D_800BA7F0);
                sp30 = temp_t6_4;
                if (MEM_W(0xac8, temp_t6_4) != 0) {
                    store_float(rdram, D_8007E768, 0, load_float(rdram, arg0, 0x1f0));
                } else {
                    store_float(rdram, D_8007E768, 0, load_float(rdram, arg0, 0x1f0) * 0.25f);
                    frame.call(func_80017144, sp64 * 0x18A0 + S32(D_800BA7F0));
                    frame.call(func_80017144, sp64 * 0x18A0 + S32(D_800BA7F0));
                    frame.call(func_80017144, sp64 * 0x18A0 + S32(D_800BA7F0));
                }
                frame.call(func_80017144, sp64 * 0x18A0 + S32(D_800BA7F0));
                frame.call(func_800173A8, sp64 * 0x18A0 + S32(D_800BA7F0));
                MEM_W(0, S32(D_800BB390) + sp64 * 0x18A0) = MEM_W(0, D_8007E700);
            }
            temp_t0_2 = MEM_W(0, D_80080D90);
            temp_t9_2 = sp64 + 1;
            sp64 = temp_t9_2;
        } while (temp_t9_2 < temp_t0_2);
    }
    MEM_W(0, D_8007E700) = sp50;
    if (MEM_W(0, D_800923E4) != 5) {
        frame.call(func_8001DEA0);
    }
    frame.call(func_8002AC60, 2, 0, 0, 0xFF, D_8009A464);
    temp_t2_3 = MEM_W(0, D_80080D90);
    sp64 = 0;
    if (temp_t2_3 > 0) {
        do {
            if (MEM_W(0, D_8007DF40) == 0) {
                frame.call(func_800308CC, sp64 * 0x18A0 + S32(D_800BA7F0));
                frame.call(func_800302E0, sp64 * 0x18A0 + S32(D_800BA7F0));
            }
            frame.call(func_800303C8, sp64 * 0x18A0 + S32(D_800BA7F0));
            if (MEM_W(0, D_8007DF40) == 0) {
                frame.call(func_800304A8, sp64 * 0x18A0 + S32(D_800BA7F0));
                frame.call(func_80030528, sp64 * 0x18A0 + S32(D_800BA7F0));
            }
            frame.call(func_800309FC, sp64 * 0x18A0 + S32(D_800BA7F0));
            frame.call(func_8000D260, sp64 * 0x18A0 + S32(D_800BA7F0));
            if (MEM_W(0, S32(D_800BB368) + sp64 * 0x18A0) != 0) {
                temp_t2_4 = sp64 * 0x18A0 + S32(D_800BA7F0);
                frame.call(func_80008CB0, MEM_W(0xb78, temp_t2_4), temp_t2_4 + 0x44);
            }
            frame.call(func_8003021C, sp64 * 0x18A0 + S32(D_800BA7F0));
            temp_t0_3 = MEM_W(0, D_80080D90);
            temp_t9_3 = sp64 + 1;
            sp64 = temp_t9_3;
        } while (temp_t9_3 < temp_t0_3);
    }
    temp_t1 = MEM_W(0, D_80080D90);
    sp64 = 0;
    if (temp_t1 > 0) {
        do {
            frame.call(func_80007608, sp64 * 0x18A0 + S32(D_800BA7F0));
            temp_t7 = MEM_W(0, D_80080D90);
            temp_t5_3 = sp64 + 1;
            sp64 = temp_t5_3;
        } while (temp_t5_3 < temp_t7);
    }
    temp_t8 = MEM_W(0, D_80080D90);
    sp64 = 0;
    if (temp_t8 > 0) {
        do {
            frame.call(func_800077AC, sp64 * 0x18A0 + S32(D_800BA7F0));
            temp_t2_5 = MEM_W(0, D_80080D90);
            temp_t3_3 = sp64 + 1;
            sp64 = temp_t3_3;
        } while (temp_t3_3 < temp_t2_5);
    }
    temp_t6_5 = MEM_W(0, D_80080D90);
    sp64 = 0;
    if (temp_t6_5 > 0) {
        do {
            frame.call(func_80007BB8, sp64 * 0x18A0 + S32(D_800BA7F0));
            temp_t1_2 = MEM_W(0, D_80080D90);
            temp_t0_4 = sp64 + 1;
            sp64 = temp_t0_4;
        } while (temp_t0_4 < temp_t1_2);
    }
    temp_t4_2 = MEM_W(0, D_80080D90);
    sp64 = 0;
    if (temp_t4_2 > 0) {
        do {
            frame.call(func_80007BFC, sp64 * 0x18A0 + S32(D_800BA7F0));
            temp_t8_2 = MEM_W(0, D_80080D90);
            temp_t7_2 = sp64 + 1;
            sp64 = temp_t7_2;
        } while (temp_t7_2 < temp_t8_2);
    }
    temp_t9_4 = MEM_W(0, D_8007E574);
    sp64 = 0;
    if (temp_t9_4 > 0) {
        do {
            if (MEM_W(0, S32(D_800ABEBC) + sp64 * 0x1418) == 0 && (MEM_W(0, D_8007DF94) == 2 || (temp_v0 = frame.call(func_80007FE4, MEM_W(0, S32(D_800AC120) + sp64 * 0x1418)), temp_v0 != 0) && MEM_W(0xa24, MEM_W(0, S32(D_800AC120) + sp64 * 0x1418)) == 0)) {
                MEM_W(0, S32(D_800AD240) + sp64 * 0x1418) = 2;
            }
            frame.call(func_8000E1F4, sp64 * 0x1418 + S32(D_800ABE40), 0);
            temp_t8_3 = MEM_W(0, D_8007E574);
            temp_t7_3 = sp64 + 1;
            sp64 = temp_t7_3;
        } while (temp_t7_3 < temp_t8_3);
    }
    frame.call(func_8002AD88, 2, sp54);
}

extern "C" void func_8000BA30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    int32_t sp3C = 0, sp38 = 0, sp34 = 0, sp30 = 0, sp2C = 0, temp_at = 0, temp_at_2 = 0, temp_at_3 = 0, temp_s0 = 0, temp_t1 = 0, temp_t1_2 = 0, temp_t1_3 = 0, temp_t2 = 0, temp_t4 = 0, temp_t7 = 0, var_s0 = 0;
    sp2C = frame.call(func_8002AD30, 2);
    frame.call(func_8002AC60, 2, 0, 0, 0xFF, D_8009A470);
    sp3C = 0;
    do {
        frame.call(func_80003620, arg0 + sp3C * 0x7C);
        temp_t1 = sp3C + 1;
        temp_at = temp_t1 < 4;
        sp3C = temp_t1;
    } while (temp_at != 0);
    if (MEM_W(0, D_800923E4) != 0xF && MEM_W(0, D_800923E4) != 0x10 && MEM_W(0, D_800923E4) != 0xA && MEM_W(0, D_800923E4) != 0xB && MEM_W(0, D_800923E4) != 0x11 && MEM_W(0, D_800923E4) != 0x12 && MEM_W(0, D_800923E4) != 0x13) {
        sp3C = 0;
        do {
            temp_t4 = sp3C * 2;
            sp34 = ((((sp3C * 0xA) << 5) + temp_t4) * 4 - temp_t4) * 8 + S32(D_800ABE40);
            sp30 = MEM_W(0x2dc, sp34);
            sp38 = arg0 + sp3C * 0x7C;
            if (S32(frame.call(func_80003658, sp38, 0x100)) != 0) {
                temp_s0 = MEM_W(0x74, sp34);
                switch (temp_s0) {
                case 0:
                    frame.call(func_8000F9A4, sp34, 3);
                    frame.call(func_800120A0, sp34 + 0x11C, 0.0f);
                    break;
                case 3:
                    if (load_float(rdram, sp34, 0x218) != 0.0f) {
                        frame.call(func_8000F9A4, sp34, 4);
                    } else {
                        frame.call(func_800120A0, sp34 + 0x11C, 3.1415927f);
                    }
                    break;
                case 4:
                    frame.call(func_8000F9A4, sp34, 5);
                    break;
                case 5:
                    frame.call(func_8000F9A4, sp34, 6);
                    break;
                default:
                    if (MEM_W(0, D_8007E574) == 2) {
                        var_s0 = 0;
                    } else {
                        var_s0 = 1;
                    }
                    frame.call(func_8000F9A4, sp34, var_s0);
                    break;
                }
                MEM_W(0x2b8, sp34) = 0x258;
            }
            temp_t1_2 = sp3C + 1;
            temp_at_2 = temp_t1_2 < 2;
            sp3C = temp_t1_2;
        } while (temp_at_2 != 0);
        sp3C = 0;
        do {
            temp_t2 = sp3C * 2;
            sp34 = ((((sp3C * 0xA) << 5) + temp_t2) * 4 - temp_t2) * 8 + S32(D_800ABE40);
            sp30 = MEM_W(0x2dc, sp34);
            sp38 = arg0 + sp3C * 0x7C;
            if (load_float(rdram, sp38, 0x18) != 0.0f) {
                frame.call(func_800120A0, sp34 + 0x11C, load_float(rdram, sp34, 0x218) + load_float(rdram, sp38, 0x18) * 0.5f);
                if (MEM_W(0x2b8, sp34) > 0) {
                    MEM_W(0x2b8, sp34) = 0x258;
                }
            }
            temp_t1_3 = sp3C + 1;
            temp_at_3 = temp_t1_3 < 2;
            sp3C = temp_t1_3;
        } while (temp_at_3 != 0);
        if (MEM_W(0, D_80092CB0) == 0) {
            if (S32(frame.call(func_80003658, arg0, 8)) != 0) {
                if (MEM_W(0, D_8007DFA0) != 0) {
                    MEM_W(0, D_8007DFA0) = 0;
                    MEM_W(0, D_8007DF98) = 6;
                } else if (MEM_W(0, D_8007DF98) > 0) {
                    MEM_W(0, D_8007DF98) -= 1;
                }
            }
            if (S32(frame.call(func_80003658, arg0, 2)) != 0) {
                if (MEM_W(0, D_8007DF98) == 6) {
                    MEM_W(0, D_8007DFA0) = 1;
                } else {
                    ++MEM_W(0, D_8007DF98);
                }
            }
            if (S32(frame.call(func_80003658, arg0, 1)) != 0) {
                MEM_W(0, D_8007DFA4) = 1;
            }
            if (S32(frame.call(func_80003658, arg0, 4)) != 0) {
                MEM_W(0, D_8007DFA0) ^= 1;
            }
        } else {
            goto block_51;
        }
    } else {
block_51:;
        MEM_W(0, D_8007DF98) = 0;
        MEM_W(0, D_8007DF9C) = 0;
        MEM_W(0, D_8007DFA0) = 0;
        MEM_W(0, D_8007DFA4) = 0;
    }
    sp3C = 0;
    if (MEM_W(0, D_8007E574) > 0) {
        do {
            frame.call(func_8000E1F4, sp3C * 0x1418 + S32(D_800ABE40), 1);
            temp_t7 = sp3C + 1;
            sp3C = temp_t7;
        } while (temp_t7 < MEM_W(0, D_8007E574));
    }
    frame.call(func_8002AD88, 2, sp2C);
}

extern "C" void func_8000BF40(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(0x170, MEM_W(0, D_800821B0)) > 0) {
        do {
            frame.call(func_8002BDFC, MEM_W(0x16c, MEM_W(0, D_800821B0)) + var_s0 * 0x30, arg0);
            ++var_s0;
        } while (var_s0 < MEM_W(0x170, MEM_W(0, D_800821B0)));
    }
}

extern "C" void func_8000BFC8(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(0x300, MEM_W(0, D_800821B0)) > 0) {
        do {
            frame.call(func_80025968, MEM_W(0x2fc, MEM_W(0, D_800821B0)) + var_s0 * 0x28, arg0);
            ++var_s0;
        } while (var_s0 < MEM_W(0x300, MEM_W(0, D_800821B0)));
    }
}
