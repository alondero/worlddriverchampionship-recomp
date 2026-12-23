#include "drafts.h"

extern "C" void func_800281B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x40);
    int32_t var_v0 = 0, temp_v1_2 = 0;
    frame.call(func_8001A0C8, S32(frame.local(0x34)), arg2 + 0x30, arg0 + 0x44);
    frame.call(func_80019D98, S32(frame.local(0x34)), S32(frame.local(0x34)), arg0 + 0x14);
    int32_t var_v1 = 0;
    if (load_float(rdram, frame.local(0x34)) < load_float(rdram, arg0, 0x2bc)) {
        var_v1 = 6;
    } else if (load_float(rdram, frame.local(0x34)) < load_float(rdram, arg0, 0x2c8)) {
        var_v1 = 3;
    }
    if (load_float(rdram, frame.local(0x38)) < load_float(rdram, arg0, 0x2cc)) {
        if (load_float(rdram, frame.local(0x38)) < load_float(rdram, arg0, 0x2c0)) {
            var_v1 += 2;
        } else {
            ++var_v1;
        }
    }
    if (load_float(rdram, arg0, 0x2d0) < load_float(rdram, frame.local(0x3C))) {
        var_v1 += 9;
    }
    if (arg3 != 0) {
        var_v0 = var_v1 * 0x10 + S32(D_8007F628);
    } else {
        var_v0 = var_v1 * 0x60 + S32(D_8007EF60);
    }
    const int32_t temp_v1 = MEM_HU(0, var_v0);
    int32_t var_s0 = arg1 + 2;
    int32_t var_v0_2 = var_v0 + 2;
    MEM_H(-2, var_s0) = temp_v1;
    if (temp_v1 != 0x1000) {
        do {
            temp_v1_2 = MEM_HU(0, var_v0_2);
            var_s0 += 2;
            var_v0_2 += 2;
            MEM_H(-2, var_s0) = temp_v1_2;
        } while (temp_v1_2 != 0x1000);
    }
}

extern "C" void func_800282F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80028314, MEM_W(0, arg0), arg0);
}

extern "C" void func_800290D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    int32_t temp_s0 = 0, temp_s1 = 0, temp_s1_2 = 0, temp_s2 = 0, var_s2 = 0, temp_a1 = 0;
    if (MEM_W(0x7c, MEM_W(0, D_8007E570)) == 0 && MEM_W(0x14, MEM_W(0, D_8007FD54)) & 4) {
        const int32_t temp_v1 = MEM_W(0, D_8007E570) + (arg0 - S32(D_800BA7F0)) / 6304 * 0x1F0 + 0x370;
        if (MEM_W(0x9fc, arg0) == 0 && ((temp_a1 = MEM_W(0, arg0), temp_s1 = arg0 + 0x9C8, temp_s0 = arg0 + 0x14, (MEM_W(0, frame.local(0x5C)) = temp_v1, MEM_W(0, frame.local(0x5C))), frame.call(func_80013544, temp_s1, temp_a1 + 0x5C, temp_s0), temp_s2 = arg0 + 0x24, frame.call(func_8001A04C, arg0 + 0x9D4, temp_s1, temp_s2, 2.0f * load_float(rdram, MEM_W(0, arg0), 0x6c)), temp_s1_2 = arg0 + 0x9E0, MEM_W(0x2e8, arg0) != 0) || MEM_W(0x2e4, arg0) != 0)) {
            const int32_t temp_a1_2 = MEM_W(0, arg0);
            MEM_W(0, frame.local(0x5C)) = temp_v1;
            frame.call(func_80013544, temp_s1_2, temp_a1_2 + 0x44, temp_s0);
            frame.call(func_8001A04C, arg0 + 0x9EC, temp_s1_2, temp_s2, 2.0f * load_float(rdram, MEM_W(0, arg0), 0x54));
        }
        const int32_t temp_a2 = MEM_W(0, D_8007ED6C);
        MEM_W(0, frame.local(0x5C)) = temp_v1;
        frame.call(func_8001A0C8, S32(frame.local(0x4C)), arg0 + 0x44, temp_a2 + 0x30);
        frame.call(func_8001A2AC, S32(frame.local(0x4C)));
        const float temp_f0 = frame.call_float(func_8001A090, arg0 + 0x14, S32(frame.local(0x4C)));
        const int32_t temp_v1_2 = MEM_W(0, frame.local(0x5C));
        if (temp_f0 < 0.0f) {
            const float temp_f2 = -temp_f0;
            store_float(rdram, temp_v1_2, 0x150, 0.0f);
            store_float(rdram, temp_v1_2, 0x58, temp_f2);
            store_float(rdram, temp_v1_2, 0xd4, temp_f2);
            store_float(rdram, temp_v1_2, 0x1cc, 0.0f);
        } else {
            store_float(rdram, temp_v1_2, 0x58, 0.0f);
            store_float(rdram, temp_v1_2, 0xd4, 0.0f);
            store_float(rdram, temp_v1_2, 0x150, temp_f0);
            store_float(rdram, temp_v1_2, 0x1cc, temp_f0);
        }
        if (MEM_W(0x2e8, arg0) != 0 || (var_s2 = 2, MEM_W(0x2e4, arg0) != 0)) {
            var_s2 = 4;
        }
        int32_t var_s2_2 = var_s2 - 1;
        if (var_s2_2 != -1) {
            int32_t var_s0 = var_s2_2 * 0x7C + temp_v1_2;
            int32_t var_s1 = arg0 + var_s2_2 * 0xC + 0x9C8;
            do {
                frame.call(func_8002A0CC, var_s0, arg0 + 0xB94, var_s1);
                var_s0 -= 0x7C;
                var_s1 -= 0xC;
                var_s2_2 -= 1;
            } while (var_s2_2 != -1);
        }
    }
}

extern "C" void func_8002932C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_a3 = 0, temp_s3 = 0, temp_t3 = 0, var_s0 = 0, var_s1 = 0, var_s2 = 0, var_t0 = 0, var_t1 = 0, var_t2 = 0, var_t7 = 0, var_t8 = 0, temp_at = 0, temp_gp = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t9 = 0, temp_v0 = 0, temp_a3_2 = 0, var_a0 = 0, var_a1 = 0, var_a2 = 0, var_t5 = 0;
    int64_t temp_v1 = 0;
    var_t5 = S32(ctx->r13);
    temp_t6 = S32(ctx->r14);
    var_t8 = MEM_W(8, arg0);
    temp_v0 = MEM_W(0xc, arg0);
    temp_v1 = S64(LD(0x10, arg0));
    var_t7 = MEM_W(0x20, arg0);
    temp_t9 = MEM_W(0x28, arg0);
    temp_gp = MEM_W(0x3c, arg0);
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
            MEM_H(0x20, var_t7) = var_s0;
            MEM_H(0x22, var_t7) = var_t0;
            MEM_W(0x24, var_t7) = temp_gp;
            MEM_W(0x28, var_t7) = (MEM_B(0x10, var_t5) << 0x14) | ((MEM_B(0x11, var_t5) * 0x10) & 0xFFFF);
            MEM_W(0x2c, var_t7) = U32(MEM_W(4, var_a0));
            MEM_H(0x10, var_t7) = var_s1;
            MEM_H(0x12, var_t7) = var_t1;
            MEM_W(0x14, var_t7) = temp_gp;
            MEM_W(0x18, var_t7) = (MEM_B(0x12, var_t5) << 0x14) | ((MEM_B(0x13, var_t5) * 0x10) & 0xFFFF);
            MEM_W(0x1c, var_t7) = U32(MEM_W(4, var_a1));
            MEM_H(0x30, var_t7) = var_s2;
            MEM_H(0x32, var_t7) = var_t2;
            MEM_W(0x34, var_t7) = temp_gp;
            MEM_W(0x38, var_t7) = (MEM_B(0x14, var_t5) << 0x14) | ((MEM_B(0x15, var_t5) * 0x10) & 0xFFFF);
            MEM_W(0x3c, var_t7) = U32(MEM_W(4, var_a2));
            MEM_H(0x40, var_t7) = temp_s3;
            MEM_H(0x42, var_t7) = temp_t3;
            MEM_W(0x44, var_t7) = temp_gp;
            MEM_W(0x48, var_t7) = (MEM_B(0x16, var_t5) << 0x14) | ((MEM_B(0x17, var_t5) * 0x10) & 0xFFFF);
            MEM_W(0x4c, var_t7) = U32(MEM_W(4, temp_a3_2));
            MEM_W(0, var_t8) = (var_t7 | 4) ^ 0x90000000;
            var_t8 = var_t7;
            MEM_W(4, var_t7) = temp_v0;
            SD(temp_v1, 8, var_t7);
            goto block_25;
        }
block_10:;
        var_t7 -= 0x40;
        MEM_H(0x10, var_t7) = var_s0;
        MEM_H(0x12, var_t7) = var_t0;
        MEM_W(0x14, var_t7) = temp_gp;
        MEM_W(0x18, var_t7) = (MEM_B(0x10, var_t5) << 0x14) | ((MEM_B(0x11, var_t5) * 0x10) & 0xFFFF);
        MEM_W(0x1c, var_t7) = U32(MEM_W(4, var_a0));
        MEM_H(0x20, var_t7) = var_s1;
        MEM_H(0x22, var_t7) = var_t1;
        MEM_W(0x24, var_t7) = temp_gp;
        MEM_W(0x28, var_t7) = (MEM_B(0x12, var_t5) << 0x14) | ((MEM_B(0x13, var_t5) * 0x10) & 0xFFFF);
        MEM_W(0x2c, var_t7) = U32(MEM_W(4, var_a1));
        MEM_H(0x30, var_t7) = var_s2;
        MEM_H(0x32, var_t7) = var_t2;
        MEM_W(0x34, var_t7) = temp_gp;
        MEM_W(0x38, var_t7) = (MEM_B(0x14, var_t5) << 0x14) | ((MEM_B(0x15, var_t5) * 0x10) & 0xFFFF);
        MEM_W(0x3c, var_t7) = U32(MEM_W(4, var_a2));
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
            MEM_H(0x10, var_t7) = var_s0;
            MEM_H(0x12, var_t7) = var_t0;
            MEM_W(0x14, var_t7) = temp_gp;
            MEM_W(0x18, var_t7) = (MEM_B(0x10, var_t5) << 0x14) | ((MEM_B(0x11, var_t5) * 0x10) & 0xFFFF);
            MEM_W(0x1c, var_t7) = U32(MEM_W(4, var_a0));
            MEM_H(0x20, var_t7) = var_s2;
            MEM_H(0x22, var_t7) = var_t2;
            MEM_W(0x24, var_t7) = temp_gp;
            MEM_W(0x28, var_t7) = (MEM_B(0x14, var_t5) << 0x14) | ((MEM_B(0x15, var_t5) * 0x10) & 0xFFFF);
            MEM_W(0x2c, var_t7) = U32(MEM_W(4, var_a2));
            MEM_H(0x30, var_t7) = temp_s3;
            MEM_H(0x32, var_t7) = temp_t3;
            MEM_W(0x34, var_t7) = temp_gp;
            MEM_W(0x38, var_t7) = (MEM_B(0x16, var_t5) << 0x14) | ((MEM_B(0x17, var_t5) * 0x10) & 0xFFFF);
            MEM_W(0x3c, var_t7) = U32(MEM_W(4, temp_a3_2));
            MEM_W(0, var_t8) = (var_t7 | 2) ^ 0x90000000;
            var_t8 = var_t7;
            MEM_W(4, var_t7) = temp_v0;
            SD(temp_v1, 8, var_t7);
            if (var_t5 != temp_t6_2) {
                var_t5 += 0x20;
                goto loop_3;
            }
        } else {
block_25:;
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

extern "C" void func_80029830(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_a2 = MEM_W(0, arg1);
    const int32_t temp_v1 = MEM_W(8, arg1) - temp_a2;
    if (temp_v1 == 0) {
        ctx->r2 = 0;
        return;
    }
    const int32_t temp_a3 = MEM_W(4, arg1);
    ctx->r2 = MEM_W(4, arg0) < temp_a3 + (MEM_W(0xc, arg1) - temp_a3) * (MEM_W(0, arg0) - temp_a2) / temp_v1;
}

extern "C" void func_800298B8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0xc0);
    int32_t temp_a0 = 0, temp_a0_2 = 0, temp_s1 = 0, temp_t6_3 = 0, temp_t9 = 0, temp_v0_3 = 0, temp_v0_4 = 0, var_t0 = 0, var_t0_2 = 0, var_t0_3 = 0, var_t1 = 0, var_t1_2 = 0, var_t2 = 0, var_v0 = 0, var_v0_3 = 0, var_v0_4 = 0, temp_a0_3 = 0, temp_a0_4 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_a3 = 0, temp_fp = 0, temp_fp_2 = 0, temp_t5 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t7 = 0, temp_t8 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1_2 = 0, temp_v1_3 = 0, var_a0 = 0, var_a0_2 = 0, var_a1 = 0, var_ra = 0, var_s0 = 0, var_s0_2 = 0, var_s1 = 0, var_s2 = 0, var_s2_2 = 0, var_s2_3 = 0, var_s2_4 = 0, var_s7 = 0, var_t0_4 = 0, var_t4 = 0, var_t7 = 0, var_v0_2 = 0, var_v1 = 0, var_v1_2 = 0, var_a1_2 = 0, var_s5 = 0, var_s6 = 0, var_s6_2 = 0, temp_a2 = 0, temp_s3 = 0, temp_t1 = 0, temp_t1_2 = 0, temp_t1_3 = 0, temp_v0_5 = 0, temp_v1 = 0;
    var_t4 = MEM_W(0, D_8007FA70);
    var_v0 = S32(D_800B4A30);
    var_s7 = 0;
    if (var_t4 > 0) {
        do {
            var_v0 += 4;
            MEM_W(-4, var_v0) = 0;
        } while (U32(var_v0) < U32(S32(S32(D_800B4A30) + var_t4 * 4)));
        var_s7 = 0;
    }
    var_s2 = 0;
    if (var_t4 > 0) {
        var_s6 = S32(D_800B4A10);
        do {
            temp_fp = var_s7 + 1;
            temp_s3 = MEM_W(0, var_s6) + 0xB80;
            var_s0 = temp_fp;
            if (temp_fp < var_t4) {
                var_s1 = var_s0 * 4;
                var_s5 = S32(S32(D_800B4A10) + var_s0 * 4);
                do {
                    temp_v1 = MEM_W(0, var_s5);
                    temp_a2 = temp_v1 + 0xB80;
                    var_v0_2 = MEM_W(0xa00, temp_v1) - MEM_W(0xa00, MEM_W(0, var_s6));
                    if (var_v0_2 < 0) {
                        var_v0_2 = -var_v0_2;
                    }
                    if (var_v0_2 < 0x13) {
                        temp_v0 = MEM_W(8, temp_a2);
                        if (temp_v0 >= MEM_W(0, temp_s3)) {
                            temp_v1_2 = MEM_W(8, temp_s3);
                            if (temp_v1_2 >= MEM_W(0xb80, temp_v1)) {
                                if (temp_v1_2 < temp_v0) {
                                    var_v0_3 = S32(D_800B4A30) + var_s2;
                                    if (S32(frame.call(func_80029830, temp_s3 + 8, temp_a2)) != 0) {
                                        var_t7 = MEM_W(0, var_v0_3) | (1 << var_s0);
                                    } else {
                                        var_v0_3 = S32(D_800B4A30) + var_s1;
                                        var_t7 = MEM_W(0, var_v0_3) | (1 << var_s7);
                                    }
                                } else {
                                    var_v0_3 = S32(D_800B4A30) + var_s1;
                                    if (S32(frame.call(func_80029830, temp_a2 + 8, temp_s3)) != 0) {
                                        var_t7 = MEM_W(0, var_v0_3) | (1 << var_s7);
                                    } else {
                                        var_v0_3 = S32(D_800B4A30) + var_s2;
                                        var_t7 = MEM_W(0, var_v0_3) | (1 << var_s0);
                                    }
                                }
                                MEM_W(0, var_v0_3) = var_t7;
                                var_t4 = MEM_W(0, D_8007FA70);
                            }
                        }
                    }
                    ++var_s0;
                    var_s1 += 4;
                    var_s5 += 4;
                } while (var_s0 < var_t4);
            }
            var_s7 = temp_fp;
            var_s2 += 4;
            var_s6 += 4;
        } while (temp_fp < var_t4);
        var_s7 = 0;
    }
    var_ra = 0;
    if (var_t4 > 0) {
        var_t1 = S32(D_800B4B50);
        var_t0 = S32(frame.local(0x8C));
        do {
            var_t1 += 4;
            var_t0 += 4;
            MEM_W(-4, var_t0) = -1;
            MEM_W(-4, var_t1) = 0;
        } while (U32(var_t1) < U32(S32(S32(D_800B4B50) + var_t4 * 4)));
        var_s7 = 0;
    }
    var_s0_2 = var_t4;
    if (var_t4 > 0) {
        var_v0_4 = S32(D_800B4A30);
        var_s2_2 = 0;
        do {
            temp_t6 = MEM_W(0, var_v0_4);
            var_v0_4 += 4;
            if (temp_t6 == 0) {
                MEM_W(0, S32(frame.local(0x8C)) + var_s2_2) = var_ra;
                temp_a0 = S32(S32(D_800B4B50) + var_ra * 4);
                temp_a1 = MEM_W(0, temp_a0);
                temp_t1 = MEM_W(0, S32(D_800B4A10) + var_s2_2);
                temp_t8 = temp_a1 + 1;
                MEM_W(0, S32(D_800B4A50) + (var_ra << 5) + temp_a1 * 4) = temp_t1;
                MEM_W(0, temp_a0) = temp_t8;
                temp_t9 = S32(S32(D_800B4B70) + var_ra * 4);
                ++var_ra;
                var_s0_2 -= 1;
                MEM_W(0, temp_t9) = MEM_W(0xa00, temp_t1);
            }
            var_s2_2 += 4;
        } while (U32(var_v0_4) < U32(S32(S32(D_800B4A30) + var_t4 * 4)));
        var_s7 = 0;
    }
    if (var_s0_2 != 0) {
        do {
            temp_fp_2 = var_s0_2;
            if (var_t4 > 0) {
                var_t0_2 = S32(frame.local(0x8C));
                temp_s1 = S32(var_t0_2 + var_t4 * 4);
                var_s6_2 = S32(D_800B4A10);
                var_s2_3 = 0;
                do {
                    temp_t1_2 = MEM_W(0, var_s6_2);
                    var_a1 = -1;
                    temp_t5 = MEM_W(0xa00, temp_t1_2);
                    var_a0 = temp_t5;
                    if (MEM_W(0, var_t0_2) == -1) {
                        var_v1 = 0;
                        if (var_t4 > 0) {
loop_40:;
                            if (MEM_W(0, S32(D_800B4A30) + var_s2_3) & (1 << var_v1)) {
                                temp_v0_2 = MEM_W(0, S32(frame.local(0x8C)) + var_v1 * 4);
                                if (temp_v0_2 != -1) {
                                    if (MEM_W(0, S32(D_800B4B70) + temp_v0_2 * 4) >= var_a0) {
                                        var_a1 = temp_v0_2;
                                        var_a0 = MEM_W(0, S32(D_800B4B70) + temp_v0_2 * 4);
                                    }
                                    goto block_44;
                                }
                            } else {
block_44:;
                                ++var_v1;
                                if (var_v1 >= var_t4) {
                                    goto block_45;
                                }
                                goto loop_40;
                            }
                        } else {
block_45:;
                            var_s0_2 -= 1;
                            if (var_a1 == -1) {
                                var_a1 = var_ra;
                                MEM_W(0, S32(D_800B4B70) + var_ra * 4) = temp_t5;
                                var_a0_2 = var_a1 * 4;
                                ++var_ra;
                            } else {
                                var_a0_2 = var_a1 * 4;
                            }
                            temp_v0_3 = S32(D_800B4B50) + var_a0_2;
                            temp_v1_3 = MEM_W(0, temp_v0_3);
                            MEM_W(0, S32(D_800B4A50) + (var_a1 << 5) + temp_v1_3 * 4) = temp_t1_2;
                            MEM_W(0, temp_v0_3) = temp_v1_3 + 1;
                            MEM_W(0, var_t0_2) = var_a1;
                        }
                    }
                    var_t0_2 += 4;
                    var_s2_3 += 4;
                    var_s6_2 += 4;
                } while (U32(var_t0_2) < U32(temp_s1));
                var_s7 = 0;
            }
            if (temp_fp_2 == var_s0_2) {
                var_s0_2 = 0;
                if (var_t4 > 0) {
                    var_t0_3 = S32(frame.local(0x8C));
                    temp_v0_4 = S32(var_t0_3 + var_t4 * 4);
                    var_s2_4 = 0;
                    do {
                        temp_a0_2 = S32(S32(D_800B4B50) + var_ra * 4);
                        if (MEM_W(0, var_t0_3) == -1) {
                            temp_a1_2 = MEM_W(0, temp_a0_2);
                            temp_t1_3 = MEM_W(0, S32(D_800B4A10) + var_s2_4);
                            temp_t6_2 = temp_a1_2 * 4;
                            MEM_W(0, var_t0_3) = var_ra;
                            MEM_W(0, S32(D_800B4A50) + (var_ra << 5) + temp_t6_2) = temp_t1_3;
                            MEM_W(0, temp_a0_2) = temp_a1_2 + 1;
                            temp_t6_3 = S32(S32(D_800B4B70) + var_ra * 4);
                            ++var_ra;
                            MEM_W(0, temp_t6_3) = MEM_W(0xa00, temp_t1_3);
                        }
                        var_t0_3 += 4;
                        var_s2_4 += 4;
                    } while (U32(var_t0_3) < U32(temp_v0_4));
                    var_s7 = 0;
                }
            }
        } while (var_s0_2 != 0);
    }
    if (var_ra > 0) {
        var_t2 = S32(D_800B4B70);
        var_t1_2 = S32(D_800B4B50);
        do {
            temp_a3 = MEM_W(0, var_t2);
            var_t2 += 4;
            var_v1_2 = 0;
            var_t0_4 = temp_a3 - 6;
            temp_t7 = var_s7 << 5;
            if (var_t0_4 < 0) {
                var_t0_4 = 0;
            }
            ++var_s7;
            if (MEM_W(0, var_t1_2) > 0) {
                var_a1_2 = temp_t7 + S32(D_800B4A50);
                do {
                    temp_v0_5 = MEM_W(0, var_a1_2);
                    if (temp_v0_5 + 0xB90 != MEM_W(0xb94, temp_v0_5)) {
                        temp_a0_3 = temp_a3 * 4;
                        MEM_W(0, MEM_W(0, MEM_W(0, D_8007ED9C) + temp_a0_3)) = MEM_W(0xb90, temp_v0_5);
                        MEM_W(0, MEM_W(0, D_8007ED9C) + temp_a0_3) = MEM_W(0xb94, temp_v0_5);
                    }
                    if (temp_v0_5 + 0xB98 != MEM_W(0xb9c, temp_v0_5)) {
                        temp_a0_4 = var_t0_4 * 4;
                        MEM_W(0, MEM_W(0, MEM_W(0, D_8007ED9C) + temp_a0_4)) = MEM_W(0xb98, temp_v0_5);
                        MEM_W(0, MEM_W(0, D_8007ED9C) + temp_a0_4) = MEM_W(0xb9c, temp_v0_5);
                    }
                    ++var_v1_2;
                    var_a1_2 += 4;
                } while (var_v1_2 < MEM_W(0, var_t1_2));
            }
            var_t1_2 += 4;
        } while (var_s7 != var_ra);
    }
}

extern "C" void func_80029E2C(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_800298B8);
}

extern "C" void func_80029E50(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007FA70) = 0;
}

extern "C" void func_80029E60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, S32(D_800B4A10) + MEM_W(0, D_8007FA70) * 4) = arg0;
    ++MEM_W(0, D_8007FA70);
}

extern "C" void func_80029E90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float temp_f0 = load_float(rdram, arg1);
    const float temp_f2 = load_float(rdram, arg1, 4);
    const float temp_f12 = load_float(rdram, arg1, 8);
    int32_t var_v1 = 1;
    float var_f12 = load_float(rdram, S32(D_800B2A40), 0x3c) + (temp_f0 * load_float(rdram, S32(D_800B2A40), 0xc) + temp_f2 * load_float(rdram, S32(D_800B2A40), 0x1c) + temp_f12 * load_float(rdram, S32(D_800B2A40), 0x2c));
    if (load_float(rdram, D_8009ABD0) < var_f12 && var_f12 < load_float(rdram, D_8009ABD4)) {
        if (var_f12 < 0.0f) {
            var_f12 = load_float(rdram, D_8009ABD0);
        } else if (var_f12 >= 0.0f) {
            var_f12 = load_float(rdram, D_8009ABD4);
        }
    }
    store_float(rdram, arg0, 8, var_f12);
    const float temp_f12_2 = 1.0f / var_f12;
    const float temp_f14 = (load_float(rdram, S32(D_800B2A40), 0x30) + (temp_f0 * load_float(rdram, S32(D_800B2A40)) + temp_f2 * load_float(rdram, S32(D_800B2A40), 0x10) + temp_f12 * load_float(rdram, S32(D_800B2A40), 0x20))) * temp_f12_2;
    const float temp_f16 = (load_float(rdram, S32(D_800B2A40), 0x34) + (temp_f0 * load_float(rdram, S32(D_800B2A40), 4) + temp_f2 * load_float(rdram, S32(D_800B2A40), 0x14) + temp_f12 * load_float(rdram, S32(D_800B2A40), 0x24))) * temp_f12_2;
    if (temp_f12_2 < 0.0f || temp_f16 < -1.0f || temp_f14 < -1.0f || temp_f16 > 1.0f || temp_f14 > 1.0f) {
        var_v1 = 0;
    }
    float var_f14 = float(MEM_H(8, MEM_W(0, D_8007ED60))) + temp_f14 * float(MEM_H(0, MEM_W(0, D_8007ED60)));
    float var_f16 = float(MEM_H(0xa, MEM_W(0, D_8007ED60))) + temp_f16 * float(MEM_H(2, MEM_W(0, D_8007ED60)));
    if (var_f14 > 8192.0f) {
        var_f14 = 8192.0f;
    } else if (var_f14 < -8192.0f) {
        var_f14 = -8192.0f;
    }
    if (var_f16 > 8192.0f) {
        var_f16 = 8192.0f;
    } else if (var_f16 < -8192.0f) {
        var_f16 = -8192.0f;
    }
    store_float(rdram, arg0, 0, var_f14);
    store_float(rdram, arg0, 4, var_f16);
    ctx->r2 = var_v1;
}

extern "C" void func_8002A0CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x60);
    int32_t var_v0 = 0;
    if (MEM_W(0, D_8007FA80) != 0 && load_float(rdram, arg0, 0x58) != 0.0f) {
        if (MEM_W(0x34, arg0) != 0) {
            var_v0 = frame.call(func_80029E90, arg0 + 0x28, arg2);
        } else {
            frame.call(func_8001A0C8, S32(frame.local(0x50)), arg2, MEM_W(0, D_8007ED6C) + 0x30);
            var_v0 = frame.call(func_80029E90, arg0 + 0x28, S32(frame.local(0x50)));
        }
        const float temp_f16 = load_float(rdram, arg0, 0x44);
        float var_f0 = load_float(rdram, arg0, 0x30);
        MEM_W(0x20, arg0) = TRUNC_W_S(load_float(rdram, arg0, 0x28));
        MEM_W(0x24, arg0) = TRUNC_W_S(load_float(rdram, arg0, 0x2c));
        if (temp_f16 < var_f0) {
            var_f0 = load_float(rdram, arg0, 0x30);
            store_float(rdram, arg0, 0x64, load_float(rdram, arg0, 0x40));
        } else {
            const float temp_f12 = load_float(rdram, arg0, 0x3c);
            if (var_f0 < temp_f12) {
                var_f0 = load_float(rdram, arg0, 0x30);
                store_float(rdram, arg0, 0x64, load_float(rdram, arg0, 0x38));
            } else {
                const float temp_f2 = load_float(rdram, arg0, 0x38);
                store_float(rdram, arg0, 0x64, (load_float(rdram, arg0, 0x40) - temp_f2) * ((var_f0 - temp_f12) / (temp_f16 - temp_f12)) + temp_f2);
            }
        }
        const float temp_f16_2 = load_float(rdram, arg0, 0x54);
        store_float(rdram, arg0, 0x64, load_float(rdram, arg0, 0x64) * load_float(rdram, arg0, 0x60));
        if (temp_f16_2 < var_f0) {
            store_float(rdram, arg0, 0x5c, load_float(rdram, arg0, 0x50));
        } else {
            const float temp_f12_2 = load_float(rdram, arg0, 0x4c);
            if (var_f0 < temp_f12_2) {
                store_float(rdram, arg0, 0x5c, load_float(rdram, arg0, 0x48));
            } else {
                const float temp_f2_2 = load_float(rdram, arg0, 0x48);
                store_float(rdram, arg0, 0x5c, (load_float(rdram, arg0, 0x50) - temp_f2_2) * ((var_f0 - temp_f12_2) / (temp_f16_2 - temp_f12_2)) + temp_f2_2);
            }
        }
        MEM_W(0x70, arg0) = 0;
        store_float(rdram, arg0, 0x5c, load_float(rdram, arg0, 0x5c) * load_float(rdram, arg0, 0x58));
        if (var_v0 != 0 && load_float(rdram, arg0, 0x5c) > 0.03125f) {
            const int32_t temp_v0 = frame.call(func_8002D198, 2);
            MEM_W(0x70, arg0) = temp_v0;
            MEM_W(0x6c, arg0) = temp_v0;
            MEM_W(0, frame.local(0x44)) = temp_v0;
            frame.call(func_80026FE4, arg1, D_8007FCF8, temp_v0, 0);
            const int32_t temp_v0_2 = (MEM_W(0x20, arg0) >> 2) - 2;
            const int32_t temp_a0 = (MEM_W(0x24, arg0) >> 2) - 2;
            MEM_W(4, MEM_W(0, frame.local(0x44))) = ((temp_v0_2 & 0x3FF) << 0xE) | ((temp_a0 & 0x3FF) * 4);
            MEM_W(0, MEM_W(0, frame.local(0x44))) = (((temp_v0_2 + 4) & 0x3FF) << 0xE) | 0xF6000000 | (((temp_a0 + 4) & 0x3FF) * 4);
            MEM_W(8, MEM_W(0, frame.local(0x44))) = 0xDF000000;
            MEM_W(0xc, MEM_W(0, frame.local(0x44))) = 0;
            return;
        }
        MEM_W(0x6c, arg0) = 0;
    }
}

extern "C" void func_8002A334(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    store_float(rdram, S32(D_800B4B90), 0, float(MEM_W(8, MEM_W(0, D_8007D758))) * load_float(rdram, D_8009ABD8));
    store_float(rdram, S32(D_800B4B90), 4, float(MEM_W(0xc, MEM_W(0, D_8007D758))) * load_float(rdram, D_8009ABDC));
    if (arg0 == 1) {
        store_float(rdram, S32(D_800B4B90), 4, load_float(rdram, S32(D_800B4B90), 4) * 0.5f);
    }
}

extern "C" void func_8002A3A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x80);
    int32_t sp78 = 0, sp58 = 0, sp50 = 0, sp38 = 0, sp34 = 0, sp30 = 0, sp2C = 0, sp28 = 0, sp24 = 0, sp20 = 0, temp_a3_3 = 0, temp_t0_2 = 0, temp_t2 = 0, temp_v0_5 = 0, temp_v1_6 = 0, var_a3 = 0, temp_t5 = 0, temp_v0 = 0, var_t5 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a2 = 0, temp_a2_2 = 0, temp_a3 = 0, temp_a3_2 = 0, temp_lo = 0, temp_t0 = 0, temp_t0_3 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t7 = 0, temp_t7_2 = 0, temp_t7_3 = 0, temp_t8 = 0, temp_t8_2 = 0, temp_t8_3 = 0, temp_t8_4 = 0, temp_t8_5 = 0, temp_t8_6 = 0, temp_t9 = 0, temp_t9_2 = 0, temp_t9_3 = 0, temp_v0_2 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_5 = 0, temp_v1_7 = 0, var_a0 = 0, var_a0_2 = 0, var_a1 = 0, var_a2 = 0, var_ra = 0, var_t0 = 0, var_t1 = 0, var_t1_2 = 0, var_t2 = 0, var_t4 = 0, var_v0 = 0, var_v1 = 0, temp_a0_3 = 0, temp_a0_4 = 0, temp_a0_5 = 0, temp_a0_6 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_a3_4 = 0, var_a0_3 = 0;
    float temp_f0 = 0;
    var_a2 = 0;
    if (MEM_W(0, D_8007FA80) == 0 || MEM_W(0x70, arg0) == 0 || MEM_W(0x4c, MEM_W(0x2dc, MEM_W(0, D_8007E570))) != 0 || (var_v0 = 0x6FF6, MEM_W(0x140c, MEM_W(0, D_8007E570)) != 0)) {
        temp_t8 = MEM_W(0x1c, arg0);
        temp_t9 = MEM_W(0x20, arg0);
        temp_t6 = MEM_W(0x24, arg0);
        MEM_W(0x10, arg0) = MEM_W(0x18, arg0);
        MEM_W(0x14, arg0) = temp_t8;
        MEM_W(0x18, arg0) = temp_t9;
        MEM_W(0x1c, arg0) = temp_t6;
        return;
    }
    temp_a1 = MEM_W(0xc, arg0);
    temp_v1 = MEM_W(0, temp_a1);
    var_t1 = (MEM_W(0x10, arg0) >> 2) - 2;
    var_t2 = (MEM_W(0x14, arg0) >> 2) - 2;
    var_t0 = var_t1 + 4;
    var_t4 = var_t2 + 4;
    if (var_t1 < temp_v1) {
        var_t1 = temp_v1;
    }
    temp_v1_2 = temp_v1 + MEM_W(8, temp_a1);
    if (temp_v1_2 < var_t0) {
        var_t0 = temp_v1_2;
    }
    temp_v1_3 = MEM_W(4, temp_a1);
    if (var_t2 < temp_v1_3) {
        var_t2 = temp_v1_3;
    }
    temp_v1_4 = temp_v1_3 + MEM_W(0xc, temp_a1);
    if (temp_v1_4 < var_t4) {
        var_t4 = temp_v1_4;
    }
    temp_v1_5 = MEM_W(0x10, MEM_W(0, D_8007D75C));
    var_a0 = var_t2 * temp_v1_5 * 2 + MEM_W(0, D_8007D74C);
    if (var_t2 < var_t4) {
        do {
            var_v1 = var_t1;
            if (var_t1 < var_t0) {
                temp_t7 = (var_t0 - var_t1) & 3;
                if (temp_t7 != 0) {
                    do {
                        if (var_v0 & 1) {
                            var_a2 += (MEM_HU(0, var_a0 + var_v1 * 2) & 1) ^ 1;
                        }
                        ++var_v1;
                        var_v0 = var_v0 >> 1;
                    } while (temp_t7 + var_t1 != var_v1);
                    if (var_v1 != var_t0) {
                        goto loop_20;
                    }
                } else {
                    do {
loop_20:;
                        if (var_v0 & 1) {
                            var_a2 += (MEM_HU(0, var_a0 + var_v1 * 2) & 1) ^ 1;
                        }
                        temp_t9_2 = var_v0 >> 1;
                        if (temp_t9_2 & 1) {
                            var_a2 += (MEM_HU(2, var_a0 + var_v1 * 2) & 1) ^ 1;
                        }
                        temp_t8_2 = temp_t9_2 >> 1;
                        if (temp_t8_2 & 1) {
                            var_a2 += (MEM_HU(4, var_a0 + var_v1 * 2) & 1) ^ 1;
                        }
                        temp_t7_2 = temp_t8_2 >> 1;
                        if (temp_t7_2 & 1) {
                            var_a2 += (MEM_HU(6, var_a0 + var_v1 * 2) & 1) ^ 1;
                        }
                        var_v1 += 4;
                        var_v0 = temp_t7_2 >> 1;
                    } while (var_v1 != var_t0);
                }
            }
            ++var_t2;
            var_a0 += temp_v1_5 * 2;
        } while (var_t2 < var_t4);
    }
    temp_t8_3 = MEM_W(0x1c, arg0);
    temp_t9_3 = MEM_W(0x20, arg0);
    temp_t6_2 = MEM_W(0x24, arg0);
    MEM_W(0x10, arg0) = MEM_W(0x18, arg0);
    MEM_W(0x14, arg0) = temp_t8_3;
    MEM_W(0x18, arg0) = temp_t9_3;
    MEM_W(0x1c, arg0) = temp_t6_2;
    temp_a2 = var_a2 - 5;
    if (var_a2 >= 6) {
        temp_a2_2 = TRUNC_W_S(float((temp_a2 << 5) | (temp_a2 * 4) | (temp_a2 >> 1)) * load_float(rdram, arg0, 0x5c));
        if (temp_a2_2 >= 8) {
            temp_v0 = MEM_W(0, D_8007ED84);
            temp_t5 = temp_v0;
            MEM_W(0, D_8007ED84) = temp_v0 + 8;
            MEM_W(4, temp_v0) = 0x10000000;
            MEM_W(0, temp_v0) = 0x10000000;
            temp_f0 = load_float(rdram, arg0, 0x64);
            temp_t8_4 = TRUNC_W_S(load_float(rdram, S32(D_800B4B90), 4) * temp_f0);
            sp38 = TRUNC_W_S(load_float(rdram, S32(D_800B4B90)) * temp_f0);
            sp34 = temp_t8_4;
            temp_a1_2 = MEM_W(0xc, arg0);
            temp_a3 = (MEM_W(0, temp_a1_2) * 4 + MEM_W(8, temp_a1_2)) * 2;
            temp_t0 = MEM_W(4, temp_a1_2) * 4 + MEM_W(0xc, temp_a1_2);
            sp28 = MEM_W(0x20, arg0) - temp_a3;
            temp_t8_5 = temp_t0 * 2;
            sp24 = MEM_W(0x24, arg0) - temp_t8_5;
            temp_a0 = MEM_W(4, arg0);
            sp20 = -1;
            sp58 = temp_t5;
            sp2C = temp_t8_5;
            sp30 = temp_a3;
            sp78 = temp_a2_2;
            temp_v0_2 = frame.call(func_8002D5B4, temp_a0);
            temp_a0_2 = MEM_W(4, arg0);
            sp50 = temp_v0_2;
            temp_v0_3 = frame.call(func_8002D198, temp_a0_2 * 8);
            var_a1 = sp50;
            var_a3 = MEM_H(0, MEM_W(0, arg0));
            var_t5 = temp_t5;
            var_ra = -1;
            var_a0_2 = temp_v0_3;
            if (var_a3 != 0) {
                var_t1_2 = 0;
                do {
                    MEM_W(0, var_a1) = MEM_W(0, var_t5);
                    MEM_W(0, var_t5) = var_a1 + 0x90000004;
                    var_t5 = var_a1;
                    temp_v0_4 = (sp34 * var_a3) >> 8;
                    temp_v1_6 = MEM_H(2, MEM_W(0, arg0) + var_t1_2);
                    temp_a3_2 = (sp38 * var_a3) >> 8;
                    temp_t0_2 = ((temp_v1_6 * sp28) >> 8) + sp30 - temp_a3_2;
                    temp_t7_3 = sp2C;
                    temp_t8_6 = sp24;
                    MEM_H(0x10, var_a1) = temp_t0_2;
                    MEM_H(0x30, var_a1) = temp_t0_2;
                    MEM_W(0x38, var_a1) = 0;
                    MEM_W(0x1c, var_a1) = 0xF000;
                    MEM_W(0x2c, var_a1) = 0xF000;
                    MEM_W(0x3c, var_a1) = 0xF000;
                    MEM_W(0x4c, var_a1) = 0xF000;
                    MEM_W(8, var_a1) = var_a0_2;
                    MEM_W(0xc, var_a1) = 0;
                    temp_t2 = ((temp_v1_6 * temp_t8_6) >> 8) + temp_t7_3 - temp_v0_4;
                    temp_a3_3 = temp_a3_2 * 2 + temp_t0_2;
                    temp_v0_5 = temp_v0_4 * 2 + temp_t2;
                    MEM_H(0x12, var_a1) = temp_t2;
                    MEM_W(0x18, var_a1) = 0x400;
                    MEM_H(0x20, var_a1) = temp_a3_3;
                    MEM_H(0x22, var_a1) = temp_t2;
                    MEM_W(0x28, var_a1) = 0x04000400;
                    MEM_H(0x32, var_a1) = temp_v0_5;
                    MEM_H(0x40, var_a1) = temp_a3_3;
                    MEM_H(0x42, var_a1) = temp_v0_5;
                    MEM_W(0x48, var_a1) = 0x04000000;
                    MEM_W(4, var_a1) = S32(D_8007FC78);
                    temp_v1_7 = MEM_W(8, MEM_W(0, arg0) + var_t1_2);
                    temp_lo = (temp_v1_7 & 0xFF) * temp_a2_2;
                    MEM_W(0, var_a0_2) = 0xFA001700;
                    temp_a0_3 = var_a0_2 + 8;
                    temp_a0_4 = temp_a0_3 + 8;
                    MEM_W(4, var_a0_2) = (temp_v1_7 & ~0xFF) | (temp_lo >> 8);
                    MEM_W(8, var_a0_2) = 0xE7000000;
                    MEM_W(4, temp_a0_3) = 0;
                    MEM_W(8, temp_a0_3) = 0xFB000000;
                    var_a0_3 = temp_a0_4 + 8;
                    MEM_W(4, temp_a0_4) = MEM_W(0xc, MEM_W(0, arg0) + var_t1_2);
                    temp_t0_3 = MEM_W(4, MEM_W(0, arg0) + var_t1_2);
                    if (var_ra != temp_t0_3) {
                        var_ra = temp_t0_3;
                        MEM_W(8, temp_a0_4) = 0xFD100000;
                        temp_a0_5 = var_a0_3 + 8;
                        temp_a0_6 = temp_a0_5 + 8;
                        MEM_W(4, var_a0_3) = MEM_W(0, MEM_W(8, arg0) + var_ra * 4);
                        MEM_W(8, var_a0_3) = 0xE6000000;
                        MEM_W(4, temp_a0_5) = 0;
                        temp_a3_4 = temp_a0_6;
                        var_a0_3 = temp_a0_6 + 8;
                        MEM_W(0, temp_a3_4) = 0xF3000000;
                        MEM_W(4, temp_a3_4) = 0x077FF000;
                    }
                    MEM_W(0, var_a0_3) = 0xDF000000;
                    MEM_W(4, var_a0_3) = 0;
                    var_a0_2 = var_a0_3 + 8;
                    var_t1_2 += 0x10;
                    var_a1 += 0x50;
                    var_a3 = MEM_H(0, MEM_W(0, arg0) + var_t1_2);
                } while (var_a3 != 0);
            }
            MEM_W(0x70, arg0) = 0;
        }
    }
}

extern "C" void func_8002A964(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_t0 = 0;
    MEM_W(0xc, arg0) = arg1;
    MEM_W(0, arg0) = arg2;
    MEM_W(8, arg0) = arg3;
    MEM_W(4, arg0) = 0;
    int32_t var_v0 = 0;
    if (MEM_H(0, arg2) != 0) {
        do {
            const int32_t temp_t7 = var_v0 + 1;
            MEM_W(4, arg0) = temp_t7;
            temp_t0 = MEM_H(0, arg2 + temp_t7 * 0x10);
            var_v0 = temp_t7;
        } while (temp_t0 != 0);
    }
    MEM_W(0x20, arg0) = 0;
    MEM_W(0x24, arg0) = 0;
    MEM_W(0x10, arg0) = 0;
    MEM_W(0x14, arg0) = 0;
    MEM_W(0x18, arg0) = 0;
    MEM_W(0x1c, arg0) = 0;
    store_float(rdram, arg0, 0x60, 1.0f);
    store_float(rdram, arg0, 0x58, 1.0f);
    frame.call(func_8002AA20, arg0, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    MEM_W(0x34, arg0) = 0;
    store_float(rdram, arg0, 0x58, 1.0f);
}

extern "C" void func_8002AA20(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const float arg4 = std::bit_cast<float>(S32(MEM_W(0x10, ctx->r29)));
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const float arg6 = std::bit_cast<float>(S32(MEM_W(0x18, ctx->r29)));
    const float arg7 = std::bit_cast<float>(S32(MEM_W(0x1c, ctx->r29)));
    const float arg8 = std::bit_cast<float>(S32(MEM_W(0x20, ctx->r29)));
    store_float(rdram, arg0, 0x3c, arg1 * 64.0f);
    store_float(rdram, arg0, 0x38, arg2);
    store_float(rdram, arg0, 0x4c, arg5 * 64.0f);
    store_float(rdram, arg0, 0x48, arg6);
    store_float(rdram, arg0, 0x44, arg3 * 64.0f);
    store_float(rdram, arg0, 0x54, arg7 * 64.0f);
    store_float(rdram, arg0, 0x40, arg4);
    store_float(rdram, arg0, 0x50, arg8);
}

extern "C" void func_8002AA84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x80);
    int32_t var_a2 = 0, var_fp = 0, var_s0 = 0, var_s1 = 0, var_s7 = 0;
    float temp_f28 = 0;
    frame.call(func_8002A964, arg0 + 0x2F4, arg0, D_8007FAB4, D_800B4B98);
    MEM_W(0x328, arg0) = 1;
    temp_f28 = load_float(rdram, D_8009ABE0);
    var_s7 = 0;
    var_fp = arg0;
    do {
        var_s0 = 0;
        var_s1 = var_fp + 0x370;
loop_2:;
        if (var_s0 < 0xF8) {
            var_a2 = S32(D_8007FC34);
        } else {
            var_a2 = S32(D_8007FC54);
        }
        frame.call(func_8002A964, var_s1, arg0, var_a2, D_800B4B98);
        frame.call(func_8002AA20, var_s1, 0.0f, 1.5f, 64.0f, temp_f28, 0.0f, 1.0f, 1.0f, 1.0f);
        var_s0 += 0x7C;
        var_s1 += 0x7C;
        if (var_s0 != 0x1F0) {
            goto loop_2;
        }
        ++var_s7;
        var_fp += 0x1F0;
    } while (var_s7 != 8);
}

extern "C" void func_8002ABE4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s1 = S32(D_800B4B98);
    int32_t var_s0 = S32(D_8007FA84);
    do {
        const int32_t result1 = frame.call(func_800020B0, MEM_W(0, var_s0));
        const int32_t temp_v0 = frame.call(func_8003C9DC, result1);
        MEM_W(0, var_s1) = temp_v0;
        frame.call(func_80002200, temp_v0, MEM_W(0, var_s0), 0);
        var_s1 += 4;
        var_s0 += 8;
    } while (var_s1 != S32(D_800B4BB0));
}

extern "C" void func_8002AC60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t temp_v0 = MEM_W(0, D_8007FD30) * 0x14 + arg0 * 4 + S32(D_800B73D0);
    const int32_t temp_v1 = MEM_W(0, temp_v0);
    if (temp_v1 < 0x7E) {
        MEM_W(0, temp_v0) = temp_v1 + 1;
    }
    const int32_t temp_a0 = MEM_W(0, D_8007FD30) * 0x1400 + (arg0 << 0xA) + temp_v1 * 8 + S32(D_800B4BD0);
    const int32_t temp_t8 = ((arg1 << 8) & 0xF800) | ((arg2 * 8) & 0x7C0) | ((arg3 >> 2) & 0x3E) | 1;
    MEM_W(8, temp_a0) = temp_t8 | (temp_t8 << 0x10);
    const int32_t sp18 = temp_a0;
    const int32_t result1 = frame.call(wdc_get_count);
    MEM_W(4, temp_a0) = result1 - MEM_W(0, D_8007FD3C);
}

extern "C" void func_8002AD30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0, S32(D_800B4BD0) + (MEM_W(0, D_8007FD30) * 0x1400 + (arg0 << 0xA) + MEM_W(0, S32(D_800B73D0) + (MEM_W(0, D_8007FD30) * 0x14 + arg0 * 4)) * 8)));
}

extern "C" void func_8002AD88(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_a2 = arg0 * 4;
    const int32_t temp_v1 = MEM_W(0, S32(D_800B73D0) + (MEM_W(0, D_8007FD30) * 0x14 + temp_a2));
    const int32_t temp_a3 = MEM_W(0, D_8007FD30) * 0x1400 + (arg0 << 0xA) + temp_v1 * 8 + S32(D_800B4BD0);
    MEM_W(8, temp_a3) = arg1;
    const int32_t sp20 = temp_a3;
    const int32_t sp1C = temp_a2;
    const int32_t sp24 = temp_v1;
    const int32_t result1 = frame.call(wdc_get_count);
    MEM_W(4, temp_a3) = result1 - MEM_W(0, D_8007FD3C);
    if (temp_v1 < 0x7E) {
        MEM_W(0, S32(D_800B73D0) + (MEM_W(0, D_8007FD30) * 0x14 + temp_a2)) = temp_v1 + 1;
    }
}

extern "C" void func_8002AE50(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x60);
    int32_t var_s1 = 0;
    int32_t var_s0 = S32(frame.local(0x48));
    do {
        MEM_W(0, var_s0) = frame.call(func_8002AD30, var_s1);
        frame.call(func_8002AC60, var_s1, 0xFF, 0, 0xFF, D_8009ABF0);
        ++var_s1;
        var_s0 += 4;
    } while (var_s1 < 5);
    MEM_W(0, D_8007FD30) ^= 1;
    const int32_t temp_v0 = frame.call(wdc_get_count);
    MEM_W(0, D_8007FD38) = 0;
    MEM_W(0, D_8007FD3C) = temp_v0;
    const int32_t temp_v0_2 = MEM_W(0, D_8007FD30);
    const int32_t temp_t4 = MEM_W(0, frame.local(0x48));
    const int32_t temp_a3 = temp_v0_2 * 0x1400 + S32(D_800B4BD0);
    MEM_W(4, temp_a3) = 0;
    MEM_W(8, temp_a3) = temp_t4;
    const int32_t temp_a2 = temp_v0_2 * 0x14 + S32(D_800B73D0);
    MEM_W(0, temp_a2) = 1;
    const int32_t temp_v0_3 = temp_a3 + (1 << 0xA);
    const int32_t temp_s0 = S32(S32(frame.local(0x48)) + 0x4);
    const int32_t temp_v1 = temp_a2 + 1 * 4;
    const int32_t temp_t8 = MEM_W(4, temp_s0);
    const int32_t temp_t9 = MEM_W(8, temp_s0);
    const int32_t temp_t0 = MEM_W(0xc, temp_s0);
    const int32_t temp_t7 = MEM_W(0, temp_s0);
    MEM_W(4, temp_v1) = 1;
    MEM_W(8, temp_v1) = 1;
    MEM_W(0xc, temp_v1) = 1;
    MEM_W(0x404, temp_v0_3) = 0;
    MEM_W(0x804, temp_v0_3) = 0;
    MEM_W(0xc04, temp_v0_3) = 0;
    MEM_W(0, temp_v1) = 1;
    MEM_W(4, temp_v0_3) = 0;
    MEM_W(0x408, temp_v0_3) = temp_t8;
    MEM_W(0x808, temp_v0_3) = temp_t9;
    MEM_W(0xc08, temp_v0_3) = temp_t0;
    MEM_W(8, temp_v0_3) = temp_t7;
}

extern "C" void func_8002AF88(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x110);
    int32_t spEC = 0, spE4 = 0, sp4C = 0, sp44 = 0, temp_a0 = 0, temp_a1 = 0, temp_a2 = 0, temp_a3 = 0, temp_fp = 0, temp_s6 = 0, temp_s6_2 = 0, temp_s6_3 = 0, temp_t3_2 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t7_2 = 0, temp_t8 = 0, temp_t8_2 = 0, temp_t8_3 = 0, temp_t8_4 = 0, temp_t9 = 0, temp_v0_6 = 0, var_a1 = 0, var_a2 = 0, var_a2_2 = 0, var_s1 = 0, var_s1_2 = 0, var_s1_3 = 0, var_s2 = 0, var_s3 = 0, var_s7 = 0, var_v0_2 = 0, var_v1 = 0, var_v1_2 = 0, var_v1_3 = 0, temp_a1_2 = 0, temp_a3_2 = 0, temp_a3_3 = 0, temp_t0 = 0, temp_t0_10 = 0, temp_t0_11 = 0, temp_t0_12 = 0, temp_t0_13 = 0, temp_t0_14 = 0, temp_t0_15 = 0, temp_t0_16 = 0, temp_t0_17 = 0, temp_t0_2 = 0, temp_t0_3 = 0, temp_t0_4 = 0, temp_t0_5 = 0, temp_t0_6 = 0, temp_t0_7 = 0, temp_t0_8 = 0, temp_t0_9 = 0, temp_t2 = 0, temp_t3 = 0, temp_t3_3 = 0, var_t0 = 0, var_t0_2 = 0, var_t2 = 0, var_t2_2 = 0, var_t2_4 = 0;
    uint32_t temp_lo = 0, temp_lo_2 = 0, temp_lo_3 = 0, temp_t7 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v0_5 = 0, var_a3 = 0, var_a3_2 = 0, var_s0 = 0, var_t1 = 0, var_t2_3 = 0, var_t3 = 0, var_v0 = 0;
    temp_t6 = MEM_W(0, D_8007FD30) ^ 1;
    var_s0 = 0;
    var_a2 = 0;
    var_a1 = 0;
    do {
        temp_s6 = MEM_W(0, temp_t6 * 0x14 + S32(D_800B73D0) + var_a1);
        var_a1 += 4;
        temp_t3 = temp_t6 * 0x1400 + S32(D_800B4BD0) + var_a2;
        var_v1 = 1;
        if (temp_s6 >= 2) {
            temp_t8 = (temp_s6 - 1) & 3;
            if (temp_t8 != 0) {
                var_t2 = temp_t3 + 1 * 8;
                do {
                    temp_v0 = U32(MEM_W(4, var_t2));
                    ++var_v1;
                    if (var_s0 < temp_v0) {
                        var_s0 = temp_v0;
                    }
                    var_t2 += 8;
                } while (temp_t8 + 1 != var_v1);
                if (var_v1 != temp_s6) {
                    goto block_8;
                }
            } else {
block_8:;
                var_s1 = var_v1 * 8;
                var_t2_2 = temp_t3 + var_s1;
                do {
                    temp_v0_2 = U32(MEM_W(4, var_t2_2));
                    var_s1 += 0x20;
                    if (var_s0 < temp_v0_2) {
                        var_s0 = temp_v0_2;
                    }
                    temp_v0_3 = U32(MEM_W(0xc, var_t2_2));
                    if (var_s0 < temp_v0_3) {
                        var_s0 = temp_v0_3;
                    }
                    temp_v0_4 = U32(MEM_W(0x14, var_t2_2));
                    if (var_s0 < temp_v0_4) {
                        var_s0 = temp_v0_4;
                    }
                    temp_v0_5 = U32(MEM_W(0x1c, var_t2_2));
                    if (var_s0 < temp_v0_5) {
                        var_s0 = temp_v0_5;
                    }
                    var_t2_2 += 0x20;
                } while (var_s1 != temp_s6 * 8);
            }
        }
        var_a2 += 0x400;
    } while (var_a1 < 0x14);
    var_v0 = U32(MEM_W(0, D_800B73F8));
    if (var_s0 < var_v0 + 0x1E84) {
        if (MEM_W(0, D_8007FD40) != 0) {
            var_v1_2 = MEM_W(0, D_8007FD40) - 1;
            var_s0 = var_v0;
            goto block_27;
        }
        if (var_v0 >= 0x1A7DAFU) {
            var_v0 += 0xFFF4143E;
            var_v1_2 = 0x1E;
            if (var_s0 >= var_v0 + 0x1E84) {
                var_v1_2 = 0x1E;
                var_v0 = var_s0;
            } else {
                var_s0 = var_v0;
            }
            goto block_27;
        }
    } else {
        var_v1_2 = 0x1E;
        var_v0 = var_s0;
block_27:;
        MEM_W(0, D_8007FD40) = var_v1_2;
    }
    if (var_v0 >= 0xB2D05FU) {
        var_v0 = 0xB2D05E;
    }
    MEM_W(0, D_800B73F8) = var_v0;
    if (var_v0 < var_s0) {
        MEM_W(0, D_800B73F8) = var_v0;
        var_s0 = var_v0;
    }
    if (var_s0 < 0x19F0A0U) {
        var_s0 = 0x23DBB0;
    }
    temp_a3 = MEM_W(4, MEM_W(0, D_8007D75C));
    temp_a2 = MEM_W(0, MEM_W(0, D_8007D75C));
    var_s7 = temp_a2 - 0x26;
    if (temp_a3 < 0xC8) {
        var_s2 = 4;
    } else {
        var_s2 = 0x10;
    }
    if (temp_a2 >= 0x201) {
        var_s7 -= 0x10;
    }
    spEC = temp_a3 * 0xD0 / 240;
    frame.call(func_800245AC, 0, 0, temp_a2, temp_a3);
    var_s1_2 = (var_s0 + 0xBEBC1) / 781250U * 2 + 0x14;
    var_v0_2 = 0;
    do {
        temp_s6_2 = MEM_W(0, (MEM_W(0, D_8007FD30) ^ 1) * 0x14 + S32(D_800B73D0) + var_v0_2);
        var_v0_2 += 4;
        if (temp_s6_2 >= 2) {
            var_s1_2 = var_s1_2 + temp_s6_2 * 4 - 4;
        }
    } while (var_v0_2 != 0x14);
    temp_v0_6 = frame.call(func_8002D198, var_s1_2);
    temp_a3_2 = MEM_W(0, D_8007ED84);
    temp_t6_2 = temp_v0_6 & 0xFFFFFF;
    MEM_W(0, D_8007ED84) = temp_a3_2 + 8;
    MEM_W(4, temp_a3_2) = temp_t6_2;
    MEM_W(0, temp_a3_2) = 0x0E000000;
    MEM_W(0, temp_v0_6) = 0xE7000000;
    MEM_W(4, temp_v0_6) = 0;
    MEM_W(8, temp_v0_6) = 0xE200001C;
    MEM_W(0xc, temp_v0_6) = 0x0F0A4000;
    MEM_W(0x14, temp_v0_6) = 0x300000;
    MEM_W(0x10, temp_v0_6) = 0xE3000A01;
    MEM_W(0x1c, temp_v0_6) = 0x10001;
    MEM_W(0x18, temp_v0_6) = 0xF7000000;
    temp_fp = var_s2 + spEC;
    temp_a0 = ((temp_fp + 2) & 0x3FF) * 4;
    MEM_W(0x20, temp_v0_6) = (((var_s7 + 0x17) & 0x3FF) << 0xE) | 0xF6000000 | temp_a0;
    temp_a1 = ((var_s2 - 2) & 0x3FF) * 4;
    MEM_W(0x24, temp_v0_6) = (((var_s7 - 4) & 0x3FF) << 0xE) | temp_a1;
    MEM_W(0x28, temp_v0_6) = (((var_s7 - 8) & 0x3FF) << 0xE) | 0xF6000000 | temp_a0;
    MEM_W(0x2c, temp_v0_6) = (((var_s7 - 0x10) & 0x3FF) << 0xE) | temp_a1;
    MEM_W(0x30, temp_v0_6) = 0xE7000000;
    MEM_W(0x34, temp_v0_6) = 0;
    MEM_W(0x3c, temp_v0_6) = -1;
    var_t0 = temp_v0_6 + 0x40;
    MEM_W(0x38, temp_v0_6) = 0xF7000000;
    var_t1 = 0;
    spE4 = var_s1_2;
    if (var_s0 != 0) {
        var_t2_3 = 0;
        do {
            MEM_W(0, var_t0) = 0xDF000000;
            MEM_W(4, var_t0) = 0;
            temp_t0 = var_t0 + 8;
            temp_a3_3 = MEM_W(0, D_8007ED84);
            temp_a1_2 = temp_t0;
            MEM_W(0, D_8007ED84) = temp_a3_3 + 8;
            MEM_W(4, temp_a3_3) = temp_t0 & 0xFFFFFF;
            MEM_W(0, temp_a3_3) = 0x0E000000;
            temp_t9 = ((var_s2 + var_t2_3 / var_s0) & 0x3FF) * 4;
            var_t0 = temp_t0 + 8;
            MEM_W(0, temp_a1_2) = (((var_s7 - 2) & 0x3FF) << 0xE) | 0xF6000000 | temp_t9;
            MEM_W(4, temp_a1_2) = (((var_s7 - 3) & 0x3FF) << 0xE) | temp_t9;
            var_t1 += 0xBEBC2;
            var_t2_3 += spEC * 0xBEBC2;
        } while (var_t1 < var_s0);
    }
    MEM_W(0, var_t0) = 0xE7000000;
    MEM_W(4, var_t0) = 0;
    temp_t0_2 = var_t0 + 8;
    MEM_W(4, temp_t0_2) = 0xF801F801;
    MEM_W(8, var_t0) = 0xF7000000;
    temp_t0_3 = temp_t0_2 + 8;
    var_a2_2 = ((var_s7 - 0xD) & 0x3FF) << 0xE;
    temp_t0_4 = temp_t0_3 + 8;
    MEM_W(8, temp_t0_2) = S32((((U32(MEM_W(0, S32(D_800B4BB8) + MEM_W(0, D_8007FD30) * 4) * spEC) / U32(MEM_W(0, D_8007ED54)) + var_s2) & 0x3FF) * 4) | 0xF6000000 | var_a2_2);
    temp_t7 = ((var_s7 - 0xE) & 0x3FF) << 0xE;
    temp_t8_2 = (var_s2 & 0x3FF) * 4;
    MEM_W(4, temp_t0_3) = S32(temp_t7 | temp_t8_2);
    var_a3 = temp_t7;
    temp_t3_2 = ((var_s7 - 0xA) & 0x3FF) << 0xE;
    temp_t0_5 = temp_t0_4 + 8;
    temp_t0_6 = temp_t0_5 + 8;
    temp_t0_7 = temp_t0_6 + 8;
    temp_t8_3 = ((var_s7 - 0xB) & 0x3FF) << 0xE;
    MEM_W(8, temp_t0_3) = S32((((U32(MEM_W(0, S32(D_800B4BB0) + MEM_W(0, D_8007FD30) * 4) * spEC) / U32(MEM_W(0, D_8007ED90)) + var_s2) & 0x3FF) * 4) | 0xF6000000 | temp_t3_2);
    MEM_W(4, temp_t0_4) = temp_t8_3 | temp_t8_2;
    MEM_W(8, temp_t0_4) = 0xE7000000;
    MEM_W(4, temp_t0_5) = 0;
    MEM_W(4, temp_t0_6) = 0x03FF03FF;
    MEM_W(8, temp_t0_5) = 0xF7000000;
    temp_t7_2 = (temp_fp & 0x3FF) * 4;
    MEM_W(8, temp_t0_6) = var_a2_2 | 0xF6000000 | temp_t7_2;
    temp_t0_8 = temp_t0_7 + 8;
    var_s3 = 0;
    MEM_W(4, temp_t0_7) = S32((((temp_fp - U32(MEM_W(0, S32(D_800B4BC8) + MEM_W(0, D_8007FD30) * 4) * spEC) / U32(MEM_W(0, D_8007ED54))) & 0x3FF) * 4) | var_a3);
    MEM_W(8, temp_t0_7) = temp_t3_2 | 0xF6000000 | temp_t7_2;
    temp_t0_9 = temp_t0_8 + 8;
    var_t0_2 = temp_t0_9 + 8;
    MEM_W(4, temp_t0_8) = S32((((temp_fp - U32(MEM_W(0, S32(D_800B4BC0) + MEM_W(0, D_8007FD30) * 4) * spEC) / U32(MEM_W(0, D_8007ED90))) & 0x3FF) * 4) | temp_t8_3);
    MEM_W(8, temp_t0_8) = 0xE7000000;
    MEM_W(4, temp_t0_9) = 0;
    sp4C = 0;
    sp44 = 0;
    do {
        temp_t8_4 = MEM_W(0, D_8007FD30) ^ 1;
        temp_t3_3 = temp_t8_4 * 0x1400 + sp4C + S32(D_800B4BD0);
        temp_s6_3 = MEM_W(0, S32(D_800B73D0) + (temp_t8_4 * 0x14 + sp44));
        var_v1_3 = 1;
        if (temp_s6_3 >= 2) {
            if ((temp_s6_3 - 1) & 1) {
                temp_t2 = temp_t3_3 + 8;
                temp_lo = U32(MEM_W(-4, temp_t2) * spEC) / var_s0;
                temp_lo_2 = U32(MEM_W(4, temp_t2) * spEC) / var_s0;
                var_a3 = temp_lo_2;
                if (U32(spEC) >= temp_lo) {
                    temp_t0_10 = var_t0_2 + 8;
                    if (U32(spEC) < temp_lo_2) {
                        var_a3 = U32(spEC);
                    }
                    MEM_W(0, var_t0_2) = 0xF7000000;
                    var_a2_2 = var_s7 + var_s3 * 4;
                    MEM_W(4, var_t0_2) = MEM_W(8, temp_t3_3);
                    MEM_W(8, var_t0_2) = S32((((var_a2_2 + 2) & 0x3FF) << 0xE) | 0xF6000000 | (((var_s2 + var_a3) & 0x3FF) * 4));
                    temp_t0_11 = temp_t0_10 + 8;
                    MEM_W(4, temp_t0_10) = S32(((var_a2_2 & 0x3FF) << 0xE) | (((var_s2 + temp_lo) & 0x3FF) * 4));
                    MEM_W(4, temp_t0_11) = 0;
                    MEM_W(8, temp_t0_10) = 0xE7000000;
                    var_t0_2 = temp_t0_11 + 8;
                }
                var_v1_3 = 2;
                if (temp_s6_3 != 2) {
                    goto block_54;
                }
            } else {
block_54:;
                var_s1_3 = var_v1_3 * 8;
                var_t2_4 = temp_t3_3 + var_s1_3;
                do {
                    var_s1_3 += 0x10;
                    temp_lo_3 = U32(MEM_W(-4, var_t2_4) * spEC) / var_s0;
                    var_t3 = U32(MEM_W(4, var_t2_4) * spEC) / var_s0;
                    var_a3_2 = var_t3;
                    if (U32(spEC) >= temp_lo_3) {
                        var_a2_2 = var_s7 + var_s3 * 4;
                        if (U32(spEC) < var_t3) {
                            var_a3_2 = U32(spEC);
                        }
                        MEM_W(0, var_t0_2) = 0xF7000000;
                        temp_t0_12 = var_t0_2 + 8;
                        MEM_W(4, var_t0_2) = MEM_W(0, var_t2_4);
                        MEM_W(8, var_t0_2) = S32((((var_a2_2 + 2) & 0x3FF) << 0xE) | 0xF6000000 | (((var_s2 + var_a3_2) & 0x3FF) * 4));
                        temp_t0_13 = temp_t0_12 + 8;
                        MEM_W(4, temp_t0_12) = S32(((var_a2_2 & 0x3FF) << 0xE) | (((var_s2 + temp_lo_3) & 0x3FF) * 4));
                        MEM_W(8, temp_t0_12) = 0xE7000000;
                        MEM_W(4, temp_t0_13) = 0;
                        var_t0_2 = temp_t0_13 + 8;
                        var_t3 = U32(MEM_W(4, var_t2_4) * spEC) / var_s0;
                    }
                    var_a3 = U32(MEM_W(0xc, var_t2_4) * spEC) / var_s0;
                    if (U32(spEC) >= var_t3) {
                        var_a2_2 = var_s7 + var_s3 * 4;
                        if (U32(spEC) < var_a3) {
                            var_a3 = U32(spEC);
                        }
                        MEM_W(0, var_t0_2) = 0xF7000000;
                        temp_t0_14 = var_t0_2 + 8;
                        MEM_W(4, var_t0_2) = MEM_W(8, var_t2_4);
                        MEM_W(8, var_t0_2) = S32((((var_a2_2 + 2) & 0x3FF) << 0xE) | 0xF6000000 | (((var_s2 + var_a3) & 0x3FF) * 4));
                        temp_t0_15 = temp_t0_14 + 8;
                        MEM_W(4, temp_t0_14) = S32(((var_a2_2 & 0x3FF) << 0xE) | (((var_s2 + var_t3) & 0x3FF) * 4));
                        MEM_W(4, temp_t0_15) = 0;
                        MEM_W(8, temp_t0_14) = 0xE7000000;
                        var_t0_2 = temp_t0_15 + 8;
                    }
                    var_t2_4 += 0x10;
                } while (var_s1_3 != temp_s6_3 * 8);
            }
        }
        ++var_s3;
        sp44 += 4;
        sp4C += 0x400;
    } while (var_s3 != 5);
    MEM_W(0, var_t0_2) = 0xE3000A01;
    MEM_W(4, var_t0_2) = 0;
    temp_t0_16 = var_t0_2 + 8;
    MEM_W(8, var_t0_2) = 0xE200001C;
    temp_t0_17 = temp_t0_16 + 8;
    MEM_W(4, temp_t0_16) = MEM_W(0, D_8007D774) | MEM_W(0, D_8007D778);
    MEM_W(8, temp_t0_16) = 0xDF000000;
    MEM_W(4, temp_t0_17) = 0;
    if (spE4 < (temp_t0_17 + 8 - temp_v0_6) >> 3) {
        frame.call(func_8006F63C, D_8009ABF4, temp_t0_17, var_a2_2, var_a3);
    }
}

extern "C" void func_8002BB00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, D_8007FD54) = arg0 * 0x18 + S32(D_8007FD5C);
    MEM_W(0, D_8007FD50) = arg0;
}

extern "C" void func_8002BB30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x30);
    int32_t result1 = 0, var_a2 = 0, var_v0 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0, var_a0 = 0, var_a0_2 = 0, var_v1 = 0;
    float sp20 = 0, sp1C = 0, temp_f0 = 0, temp_f0_2 = 0, temp_f0_3 = 0, temp_f0_4 = 0, temp_f12 = 0, temp_f14 = 0, temp_f16 = 0, var_f0 = 0, var_f2 = 0, var_f2_2 = 0, var_f2_3 = 0;
    if (!(MEM_W(0x10, arg0) & 0x10)) {
        var_a0 = MEM_W(0, arg0);
        if (var_a0 < 2) {
            MEM_W(4, arg0) = 0;
            store_float(rdram, arg0, 8, 0.0f);
            return;
        }
        var_a2 = MEM_W(0x14, arg0);
        store_float(rdram, arg0, 0xc, load_float(rdram, arg0, 0xc) + arg1);
        temp_f12 = load_float(rdram, arg0, 0xc);
        temp_f0 = load_float(rdram, var_a2);
        temp_f14 = temp_f12 - temp_f0;
        temp_f16 = load_float(rdram, var_a2 + var_a0 * 4, -4) - temp_f0;
        if (temp_f14 < 0.0f) {
            var_v1 = 0;
            if (MEM_W(0x10, arg0) & 1) {
                sp1C = temp_f14;
                sp20 = temp_f16;
                result1 = frame.call(func_8006ED00, temp_f14 / temp_f16);
                temp_v1 = result1 - 1;
                var_a0_2 = temp_v1;
                var_f2 = temp_f14 - float(temp_v1) * temp_f16;
                if (temp_f16 == var_f2) {
                    var_f2 = 0.0f;
                    var_a0_2 = temp_v1 + 1;
                }
                if (MEM_W(0x10, arg0) & 4 && var_a0_2 & 1) {
                    var_f2 = temp_f16 - var_f2;
                    if (var_f2 == temp_f16) {
                        var_f2 = 0.0f;
                    }
                }
                var_a2 = MEM_W(0x14, arg0);
                var_a0 = MEM_W(0, arg0);
                var_f2_2 = var_f2 + load_float(rdram, var_a2);
                goto block_24;
            }
            store_float(rdram, arg0, 8, 0.0f);
        } else if (temp_f16 <= temp_f14) {
            var_v1 = var_a0 - 1;
            if (MEM_W(0x10, arg0) & 2) {
                sp1C = temp_f14;
                sp20 = temp_f16;
                temp_v0 = frame.call(func_8006ED00, temp_f14 / temp_f16);
                temp_f0_2 = temp_f14 - float(temp_v0) * temp_f16;
                var_f2_3 = temp_f0_2;
                if (temp_v0 & 2) {
                    store_float(rdram, arg0, 0xc, load_float(rdram, MEM_W(0x14, arg0)) + temp_f0_2);
                }
                var_a2 = MEM_W(0x14, arg0);
                if (MEM_W(0x10, arg0) & 8 && temp_v0 & 1) {
                    var_f2_3 = temp_f16 - temp_f0_2;
                    if (var_f2_3 == temp_f16) {
                        var_f2_3 = 0.0f;
                    }
                }
                var_a0 = MEM_W(0, arg0);
                var_f2_2 = var_f2_3 + load_float(rdram, var_a2);
                goto block_24;
            }
            store_float(rdram, arg0, 8, 0.0f);
        } else {
            var_f2_2 = temp_f12;
block_24:;
            temp_v0_2 = MEM_W(4, arg0);
            var_v1 = temp_v0_2;
            if (temp_v0_2 == -1) {
                var_v1 = 0;
            }
            var_v0 = var_a2 + var_v1 * 4;
            var_f0 = load_float(rdram, var_v0);
loop_27:;
            if (var_f2_2 < var_f0) {
loop_28:;
                if (var_v1 != 0) {
                    temp_f0_3 = load_float(rdram, var_v0, -4);
                    var_v1 -= 1;
                    var_v0 -= 4;
                    if (!(var_f2_2 < temp_f0_3)) {
                        goto block_30;
                    }
                    goto loop_28;
                }
            } else {
block_30:;
                ++var_v1;
                var_v0 += 4;
                if (var_v1 == var_a0 || (var_f0 = load_float(rdram, var_v0), var_f2_2 < var_f0)) {
                    var_v1 -= 1;
                    var_v0 -= 4;
                } else {
                    goto loop_27;
                }
            }
            if (var_v1 + 1 >= var_a0) {
                store_float(rdram, arg0, 8, 0.0f);
            } else {
                temp_f0_4 = load_float(rdram, var_v0);
                store_float(rdram, arg0, 8, (var_f2_2 - temp_f0_4) / (load_float(rdram, var_v0, 4) - temp_f0_4));
            }
        }
        MEM_W(4, arg0) = var_v1;
    }
}

extern "C" void func_8002BDFC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_t6 = 0;
    const int32_t temp_v1 = MEM_W(4, arg0);
    int32_t sp24 = temp_v1;
    frame.call(func_8002BB30, arg0, arg1);
    const int32_t temp_t0 = MEM_W(4, arg0);
    if (temp_v1 != temp_t0) {
        const int32_t temp_v0 = MEM_W(0x28, arg0);
        if (temp_v0 != 0 && (temp_v1 == -1 || MEM_W(0, temp_v0 + temp_v1 * 4) != MEM_W(0, temp_v0 + temp_t0 * 4))) {
            const int32_t temp_a1 = MEM_W(0, temp_v0 + temp_t0 * 4);
            sp24 = temp_v1;
            frame.call(func_80002000, MEM_W(0x20, arg0), temp_a1, temp_a1 + MEM_HU(0x1a, arg0), 0);
        }
        const int32_t temp_v0_2 = MEM_W(0x2c, arg0);
        if (temp_v0_2 != 0 && ((temp_t6 = MEM_W(4, arg0) * 4, temp_v1 == -1) || MEM_W(0, temp_v0_2 + temp_v1 * 4) != MEM_W(0, temp_v0_2 + temp_t6))) {
            const int32_t temp_a1_2 = MEM_W(0, temp_v0_2 + temp_t6);
            frame.call(func_80002000, MEM_W(0x24, arg0), temp_a1_2, temp_a1_2 + MEM_HU(0x1e, arg0), 0);
        }
    }
}

extern "C" void func_8002BEF4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(4, arg0) = -1;
    store_float(rdram, arg0, 8, 0.0f);
    store_float(rdram, arg0, 0xc, 0.0f);
}

extern "C" void func_8002BF10(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002BEF4, arg0);
}

extern "C" void func_8002BF30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    float temp_f0 = 0, temp_f8 = 0;
    int32_t temp_a1_2 = 0, temp_t0 = 0, temp_t6 = 0, temp_t8 = 0, var_a2_2 = 0, temp_v0 = 0, var_a3 = 0, var_a3_3 = 0, temp_a1 = 0, temp_t1 = 0, temp_t4 = 0, temp_t6_2 = 0, temp_t7 = 0, temp_t8_2 = 0, temp_t9 = 0, temp_v1 = 0, temp_v1_2 = 0, var_a1 = 0, var_a2 = 0, var_a3_2 = 0;
    temp_f8 = load_float(rdram, arg0, 4);
    temp_t6 = MEM_W(0xc, arg0);
    temp_t8 = MEM_BU(1, arg0) * 2;
    store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) + arg1);
    temp_v0 = temp_t6 + temp_t8;
    if (temp_f8 < load_float(rdram, arg0, 8)) {
        do {
            if (MEM_BU(0, arg0) != 0) {
                temp_a1 = MEM_HU(2, arg0);
                temp_v1 = MEM_HU(-2, temp_v0 + temp_a1 * 2);
                var_a2 = temp_a1;
                if (temp_a1 != 0) {
                    temp_t0 = -(temp_a1 & 3);
                    temp_a1_2 = temp_t0 + var_a2;
                    if (temp_t0 != 0) {
                        var_a3 = temp_v0 + var_a2 * 2;
                        do {
                            temp_t4 = MEM_HU(-4, var_a3);
                            var_a2 -= 1;
                            var_a3 -= 2;
                            MEM_H(0, var_a3) = temp_t4;
                        } while (temp_a1_2 != var_a2);
                        if (var_a2 != 0) {
                            goto block_7;
                        }
                    } else {
block_7:;
                        var_a3_2 = temp_v0 + var_a2 * 2;
                        do {
                            temp_t6_2 = MEM_HU(-6, var_a3_2);
                            temp_t8_2 = MEM_HU(-8, var_a3_2);
                            temp_t9 = MEM_HU(-0xa, var_a3_2);
                            temp_t7 = MEM_HU(-4, var_a3_2);
                            var_a2 -= 4;
                            var_a3_2 -= 8;
                            MEM_H(4, var_a3_2) = temp_t6_2;
                            MEM_H(2, var_a3_2) = temp_t8_2;
                            MEM_H(0, var_a3_2) = temp_t9;
                            MEM_H(6, var_a3_2) = temp_t7;
                        } while (var_a2 != 0);
                    }
                }
                MEM_H(0, temp_v0) = temp_v1;
            } else {
                var_a1 = MEM_HU(2, arg0);
                temp_v1_2 = MEM_HU(0, temp_v0);
                var_a2_2 = 1;
                var_a3_3 = temp_v0 + 2;
                if (var_a1 >= 2) {
                    do {
                        temp_t1 = MEM_HU(0, var_a3_3);
                        ++var_a2_2;
                        var_a3_3 += 2;
                        MEM_H(-4, var_a3_3) = temp_t1;
                        var_a1 = MEM_HU(2, arg0);
                    } while (var_a2_2 < var_a1);
                }
                MEM_H(-2, temp_v0 + var_a1 * 2) = temp_v1_2;
            }
            temp_f0 = load_float(rdram, arg0, 4);
            store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) - temp_f0);
        } while (temp_f0 < load_float(rdram, arg0, 8));
    }
}
