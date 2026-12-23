#include "drafts.h"

extern "C" void func_8001C034(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t var_v0_2 = 0;
    const int32_t temp_v0 = MEM_HU(0x3c, arg1 + arg2 * 0x18) * 2 + MEM_W(0x24, arg1);
    int32_t var_v0 = temp_v0 + 2;
    if (MEM_H(0, temp_v0) >= 0) {
        do {
            var_v0_2 = var_v0 + 2;
            if (MEM_H(0, var_v0) >= 0) {
                do {
                    var_v0_2 += 4;
                    MEM_W(0x378, arg0) -= 1;
                } while (MEM_H(-2, var_v0_2) >= 0);
            }
            var_v0 = var_v0_2 + 2;
        } while (MEM_H(0, var_v0_2) >= 0);
    }
    const int32_t temp_v0_2 = MEM_W(0x378, arg0);
    if (temp_v0_2 < 0) {
        MEM_W(0x378, arg0) = temp_v0_2 + 0x32;
    }
}

extern "C" void func_8001C0B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t var_v0_2 = 0;
    const int32_t temp_v0 = MEM_HU(0x3c, arg1 + arg2 * 0x18) * 2 + MEM_W(0x24, arg1);
    int32_t var_v0 = temp_v0 + 2;
    if (MEM_H(0, temp_v0) >= 0) {
        do {
            var_v0_2 = var_v0 + 2;
            if (MEM_H(0, var_v0) >= 0) {
                do {
                    var_v0_2 += 4;
                    ++MEM_W(0x374, arg0);
                } while (MEM_H(-2, var_v0_2) >= 0);
            }
            var_v0 = var_v0_2 + 2;
        } while (MEM_H(0, var_v0_2) >= 0);
    }
    int32_t temp_v0_2 = MEM_W(0x374, arg0);
    if (temp_v0_2 >= 0x32) {
        MEM_W(0x374, arg0) = temp_v0_2 - 0x32;
    }
}

extern "C" void func_8001C140(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x40);
    const int32_t temp_s1 = MEM_HU(0x3c, arg1 + arg2 * 0x18) * 2 + MEM_W(0x24, arg1);
    int32_t var_v0 = MEM_H(0, temp_s1);
    int32_t var_s1 = temp_s1 + 2;
    if (var_v0 >= 0) {
        do {
            int32_t var_v1 = MEM_H(0, var_s1);
            int32_t var_s1_2 = var_s1 + 2;
            const int32_t temp_s4 = MEM_W(0, MEM_W(0x20, MEM_W(0, D_800821B0)) + var_v0 * 4);
            if (var_v1 >= 0) {
                do {
                    const int32_t temp_s3 = MEM_H(0, var_s1_2);
                    const int32_t temp_t6 = MEM_W(0x374, arg0) - 1;
                    MEM_W(0x374, arg0) = temp_t6;
                    int32_t var_v0_2 = temp_t6;
                    if (temp_t6 < 0) {
                        var_v0_2 = temp_t6 + 0x32;
                        MEM_W(0x374, arg0) = var_v0_2;
                    }
                    const int32_t temp_s0 = arg0 + var_v0_2 * 0x30;
                    MEM_W(0x3a4, temp_s0) = -1;
                    MEM_W(0x3a8, temp_s0) = -1;
                    const int32_t temp_s0_2 = temp_s0 + 0x37C;
                    frame.call(func_80019F60, temp_s0_2, MEM_W(8, temp_s4) + var_v1 * 0x14);
                    frame.call(func_80019F60, temp_s0_2 + 0xC, MEM_W(8, temp_s4) + temp_s3 * 0x14);
                    var_v1 = MEM_H(2, var_s1_2);
                    var_s1_2 = var_s1_2 + 2 + 2;
                } while (var_v1 >= 0);
            }
            var_v0 = MEM_H(0, var_s1_2);
            var_s1 = var_s1_2 + 2;
        } while (var_v0 >= 0);
    }
}

extern "C" void func_8001C294(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x40);
    const int32_t temp_s1 = MEM_HU(0x3c, arg1 + arg2 * 0x18) * 2 + MEM_W(0x24, arg1);
    int32_t var_v1 = MEM_H(0, temp_s1);
    int32_t var_s1 = temp_s1 + 2;
    if (var_v1 >= 0) {
        do {
            int32_t var_v0 = MEM_H(0, var_s1);
            int32_t var_s1_2 = var_s1 + 2;
            const int32_t temp_s4 = MEM_W(0, MEM_W(0x20, MEM_W(0, D_800821B0)) + var_v1 * 4);
            if (var_v0 >= 0) {
                do {
                    const int32_t temp_s3 = MEM_H(0, var_s1_2);
                    const int32_t temp_s0 = arg0 + MEM_W(0x378, arg0) * 0x30;
                    MEM_W(0x3a4, temp_s0) = -1;
                    MEM_W(0x3a8, temp_s0) = -1;
                    const int32_t temp_s0_2 = temp_s0 + 0x37C;
                    frame.call(func_80019F60, temp_s0_2, MEM_W(8, temp_s4) + var_v0 * 0x14);
                    frame.call(func_80019F60, temp_s0_2 + 0xC, MEM_W(8, temp_s4) + temp_s3 * 0x14);
                    const int32_t temp_t2 = MEM_W(0x378, arg0) + 1;
                    const int32_t temp_at = temp_t2 < 0x32;
                    MEM_W(0x378, arg0) = temp_t2;
                    if (temp_at == 0) {
                        MEM_W(0x378, arg0) = temp_t2 - 0x32;
                    }
                    var_v0 = MEM_H(2, var_s1_2);
                    var_s1_2 = var_s1_2 + 2 + 2;
                } while (var_v0 >= 0);
            }
            var_v1 = MEM_H(0, var_s1_2);
            var_s1 = var_s1_2 + 2;
        } while (var_v1 >= 0);
    }
}

extern "C" void func_8001C3EC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x50);
    float sp3C = 0;
    int32_t var_s2 = MEM_W(0x3c4, arg0);
    int32_t var_s1 = MEM_W(0x3c8, arg0) - 1;
    if (var_s1 < 0) {
        var_s2 = MEM_W(4, var_s2);
        var_s1 = MEM_W(8, var_s2) - 1;
    }
    frame.call(func_8006F63C, D_8009A87C, var_s2, var_s1);
    const int32_t temp_s4 = arg0 + 0xBA4;
    frame.call(func_8001C294, temp_s4, var_s2, var_s1);
    MEM_W(0xcdc, temp_s4) = var_s2;
    MEM_W(0xce0, temp_s4) = var_s1;
    int32_t var_s3 = var_s2 + var_s1 * 0x18 + 0x28;
    store_float(rdram, temp_s4, 0xce4, load_float(rdram, arg0, 0x3cc));
    int32_t var_s0 = 0;
    do {
        if (var_s0 == 1) {
            sp3C = load_float(rdram, var_s3, 0xc) - load_float(rdram, arg0, 0x3cc);
        }
        ++var_s1;
        var_s3 += 0x18;
        if (var_s1 == MEM_W(8, var_s2)) {
            var_s2 = MEM_W(0, var_s2);
            var_s1 = 0;
            var_s3 = var_s2 + 0x28;
        }
        frame.call(func_8001C294, temp_s4, var_s2, var_s1);
        ++var_s0;
    } while (var_s0 != 2);
    sp3C += load_float(rdram, var_s3, 0xc);
    MEM_W(0xce8, temp_s4) = var_s2;
    MEM_W(0xcec, temp_s4) = var_s1;
    store_float(rdram, temp_s4, 0xcf0, sp3C);
}

extern "C" void func_8001C52C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    float temp_f0 = load_float(rdram, arg0, 0xa2c);
    if (temp_f0 >= 0.0f) {
        const int32_t temp_s3 = arg0 + 0xBA4;
        int32_t var_s1 = MEM_W(0xce0, temp_s3);
        int32_t var_s0 = MEM_W(0xcdc, temp_s3);
        float var_f20 = load_float(rdram, temp_s3, 0xce4) + temp_f0;
        int32_t var_s2 = var_s0 + var_s1 * 0x18 + 0x28;
        if (var_f20 > 10.0f) {
            do {
                frame.call(func_8001C0B8, temp_s3, var_s0, var_s1);
                ++var_s1;
                var_s2 += 0x18;
                if (var_s1 == MEM_W(8, var_s0)) {
                    var_s0 = MEM_W(0, var_s0);
                    var_s1 = 0;
                    var_s2 = var_s0 + 0x28;
                }
                var_f20 -= load_float(rdram, var_s2, 0xc);
            } while (var_f20 > 10.0f);
        }
        MEM_W(0xce0, temp_s3) = var_s1;
        int32_t var_s1_2 = MEM_W(0xcec, temp_s3);
        store_float(rdram, temp_s3, 0xce4, var_f20);
        MEM_W(0xcdc, temp_s3) = var_s0;
        int32_t var_s0_2 = MEM_W(0xce8, temp_s3);
        float var_f20_2 = load_float(rdram, temp_s3, 0xcf0) - load_float(rdram, arg0, 0xa2c);
        int32_t var_s2_2 = var_s0_2 + var_s1_2 * 0x18 + 0x28;
        if (var_f20_2 < 10.0f) {
            do {
                ++var_s1_2;
                var_s2_2 += 0x18;
                if (var_s1_2 == MEM_W(8, var_s0_2)) {
                    var_s0_2 = MEM_W(0, var_s0_2);
                    var_s1_2 = 0;
                    var_s2_2 = var_s0_2 + 0x28;
                }
                var_f20_2 += load_float(rdram, var_s2_2, 0xc);
                frame.call(func_8001C294, temp_s3, var_s0_2, var_s1_2);
            } while (var_f20_2 < 10.0f);
        }
        store_float(rdram, temp_s3, 0xcf0, var_f20_2);
        MEM_W(0xce8, temp_s3) = var_s0_2;
        MEM_W(0xcec, temp_s3) = var_s1_2;
        return;
    }
    int32_t var_s0_3 = MEM_W(0x1890, arg0);
    int32_t var_s1_3 = MEM_W(0x188c, arg0);
    const int32_t temp_s3_2 = arg0 + 0xBA4;
    float var_f20_3 = load_float(rdram, arg0, 0x1894) - temp_f0;
    const int32_t temp_v0 = var_s1_3 + var_s0_3 * 0x18;
    int32_t var_s2_3 = temp_v0 + 0x28;
    if (var_f20_3 - load_float(rdram, temp_v0, 0x34) > 10.0f) {
        do {
            frame.call(func_8001C034, temp_s3_2, var_s1_3, var_s0_3);
            var_s0_3 -= 1;
            var_f20_3 -= load_float(rdram, var_s2_3, 0xc);
            if (var_s0_3 < 0) {
                var_s1_3 = MEM_W(4, var_s1_3);
                var_s0_3 = MEM_W(8, var_s1_3) - 1;
                var_s2_3 = var_s1_3 + var_s0_3 * 0x18 + 0x28;
            } else {
                var_s2_3 -= 0x18;
            }
        } while (var_f20_3 - load_float(rdram, var_s2_3, 0xc) > 10.0f);
    }
    MEM_W(0xcec, temp_s3_2) = var_s0_3;
    int32_t var_s0_4 = MEM_W(0xce0, temp_s3_2);
    store_float(rdram, temp_s3_2, 0xcf0, var_f20_3);
    MEM_W(0xce8, temp_s3_2) = var_s1_3;
    int32_t var_s1_4 = MEM_W(0xcdc, temp_s3_2);
    float var_f20_4 = load_float(rdram, temp_s3_2, 0xce4) + load_float(rdram, arg0, 0xa2c);
    const int32_t temp_v0_2 = var_s1_4 + var_s0_4 * 0x18;
    int32_t var_s2_4 = temp_v0_2 + 0x28;
    if (load_float(rdram, temp_v0_2, 0x34) + var_f20_4 < 10.0f) {
        float var_f0 = var_f20_4 + load_float(rdram, var_s2_4, 0xc);
        do {
            var_s0_4 -= 1;
            var_f20_4 = var_f0;
            if (var_s0_4 < 0) {
                var_s1_4 = MEM_W(4, var_s1_4);
                var_s0_4 = MEM_W(8, var_s1_4) - 1;
                var_s2_4 = var_s1_4 + var_s0_4 * 0x18 + 0x28;
            } else {
                var_s2_4 -= 0x18;
            }
            frame.call(func_8001C140, temp_s3_2, var_s1_4, var_s0_4);
            var_f0 = load_float(rdram, var_s2_4, 0xc) + var_f20_4;
        } while (var_f0 < 10.0f);
    }
    store_float(rdram, temp_s3_2, 0xce4, var_f20_4);
    MEM_W(0xcdc, temp_s3_2) = var_s1_4;
    MEM_W(0xce0, temp_s3_2) = var_s0_4;
}

extern "C" void func_8001C814(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    float sp70 = 0, sp6C = 0, sp68 = 0, sp64 = 0, sp60 = 0, sp5C = 0, sp58 = 0, sp54 = 0, sp50 = 0, var_f2 = 0, var_f2_10 = 0, var_f2_11 = 0, var_f2_12 = 0, var_f2_13 = 0, var_f2_14 = 0, var_f2_15 = 0, var_f2_2 = 0, var_f2_3 = 0, var_f2_4 = 0, var_f2_5 = 0, var_f2_6 = 0, var_f2_7 = 0, var_f2_8 = 0, var_f2_9 = 0;
    const float temp_f0 = load_float(rdram, arg0);
    if (temp_f0 > 0.0f) {
        sp50 = temp_f0;
    } else {
        sp50 = -temp_f0;
    }
    const float temp_f0_2 = load_float(rdram, arg0, 4);
    if (temp_f0_2 > 0.0f) {
        sp54 = temp_f0_2;
    } else {
        sp54 = -temp_f0_2;
    }
    const float temp_f0_3 = load_float(rdram, arg0, 8);
    if (temp_f0_3 > 0.0f) {
        sp58 = temp_f0_3;
    } else {
        sp58 = -temp_f0_3;
    }
    const float temp_f0_4 = load_float(rdram, arg0, 0x10);
    if (temp_f0_4 > 0.0f) {
        sp5C = temp_f0_4;
    } else {
        sp5C = -temp_f0_4;
    }
    const float temp_f0_5 = load_float(rdram, arg0, 0x14);
    if (temp_f0_5 > 0.0f) {
        sp60 = temp_f0_5;
    } else {
        sp60 = -temp_f0_5;
    }
    const float temp_f0_6 = load_float(rdram, arg0, 0x18);
    if (temp_f0_6 > 0.0f) {
        sp64 = temp_f0_6;
    } else {
        sp64 = -temp_f0_6;
    }
    const float temp_f0_7 = load_float(rdram, arg0, 0x20);
    if (temp_f0_7 > 0.0f) {
        sp68 = temp_f0_7;
    } else {
        sp68 = -temp_f0_7;
    }
    const float temp_f0_8 = load_float(rdram, arg0, 0x24);
    if (temp_f0_8 > 0.0f) {
        sp6C = temp_f0_8;
    } else {
        sp6C = -temp_f0_8;
    }
    const float temp_f0_9 = load_float(rdram, arg0, 0x28);
    if (temp_f0_9 > 0.0f) {
        sp70 = temp_f0_9;
    } else {
        sp70 = -temp_f0_9;
    }
    const float temp_f0_10 = load_float(rdram, arg1);
    if (temp_f0_10 > 0.0f) {
        var_f2 = temp_f0_10;
    } else {
        var_f2 = -temp_f0_10;
    }
    const float sp24 = temp_f0_10;
    const float temp_f6 = load_float(rdram, arg3, 8);
    int32_t var_v0 = 0;
    const float sp20 = temp_f6;
    const float sp1C = load_float(rdram, arg2);
    const float sp18 = load_float(rdram, arg3);
    const float sp14 = load_float(rdram, arg3, 4);
    if (var_f2 <= sp58 * temp_f6 + (sp1C + sp18 * sp50 + sp14 * sp54)) {
        var_v0 = 1;
    }
    const float sp30 = load_float(rdram, arg0, 0x20);
    const float temp_f12 = load_float(rdram, arg1, 8);
    const float sp48 = load_float(rdram, arg0);
    const float temp_f8 = load_float(rdram, arg0, 0x10);
    const float temp_f18 = load_float(rdram, arg1, 4);
    const float sp3C = temp_f8;
    const float temp_f0_11 = sp30 * temp_f12 + (sp24 * sp48 + temp_f18 * temp_f8);
    if (temp_f0_11 > 0.0f) {
        var_f2_2 = temp_f0_11;
    } else {
        var_f2_2 = -temp_f0_11;
    }
    const float temp_f0_12 = load_float(rdram, arg2, 4);
    const float temp_f14 = load_float(rdram, arg2, 8);
    int32_t var_v0_2 = 0;
    if (var_f2_2 <= sp68 * temp_f14 + (sp18 + sp1C * sp50 + temp_f0_12 * sp5C)) {
        var_v0_2 = 1;
    }
    if (temp_f18 > 0.0f) {
        var_f2_3 = temp_f18;
    } else {
        var_f2_3 = -temp_f18;
    }
    int32_t var_v0_3 = 0;
    if (var_f2_3 <= sp64 * sp20 + (temp_f0_12 + sp18 * sp5C + sp14 * sp60)) {
        var_v0_3 = 1;
    }
    if (temp_f12 > 0.0f) {
        var_f2_4 = temp_f12;
    } else {
        var_f2_4 = -temp_f12;
    }
    const float sp4 = temp_f0_12;
    int32_t var_v0_4 = 0;
    if (var_f2_4 <= sp70 * sp20 + (temp_f14 + sp18 * sp68 + sp14 * sp6C)) {
        var_v0_4 = 1;
    }
    const float sp2C = load_float(rdram, arg0, 0x24);
    const float sp44 = load_float(rdram, arg0, 4);
    const float temp_f6_2 = load_float(rdram, arg0, 0x14);
    const float sp38 = temp_f6_2;
    const float temp_f0_13 = sp2C * temp_f12 + (sp24 * sp44 + temp_f18 * temp_f6_2);
    if (temp_f0_13 > 0.0f) {
        var_f2_5 = temp_f0_13;
    } else {
        var_f2_5 = -temp_f0_13;
    }
    int32_t var_v0_5 = 0;
    if (var_f2_5 <= sp6C * temp_f14 + (sp14 + sp1C * sp54 + sp4 * sp60)) {
        var_v0_5 = 1;
    }
    const float sp28 = load_float(rdram, arg0, 0x28);
    const float sp40 = load_float(rdram, arg0, 8);
    const float temp_f6_3 = load_float(rdram, arg0, 0x18);
    const float sp34 = temp_f6_3;
    const float temp_f0_14 = sp28 * temp_f12 + (sp24 * sp40 + temp_f18 * temp_f6_3);
    if (temp_f0_14 > 0.0f) {
        var_f2_6 = temp_f0_14;
    } else {
        var_f2_6 = -temp_f0_14;
    }
    int32_t var_v0_6 = 0;
    const float temp_f0_15 = temp_f12 * sp3C - sp30 * temp_f18;
    if (var_f2_6 <= sp70 * temp_f14 + (sp20 + sp1C * sp58 + sp4 * sp64)) {
        var_v0_6 = 1;
    }
    if (temp_f0_15 > 0.0f) {
        var_f2_7 = temp_f0_15;
    } else {
        var_f2_7 = -temp_f0_15;
    }
    int32_t var_t6 = 0;
    const float temp_f0_16 = temp_f12 * sp38 - sp2C * temp_f18;
    if (var_f2_7 <= sp4 * sp68 + temp_f14 * sp5C + sp14 * sp58 + sp20 * sp54) {
        var_t6 = 1;
    }
    if (temp_f0_16 > 0.0f) {
        var_f2_8 = temp_f0_16;
    } else {
        var_f2_8 = -temp_f0_16;
    }
    int32_t var_t7 = 0;
    const float temp_f0_17 = temp_f12 * sp34 - sp28 * temp_f18;
    if (var_f2_8 <= sp4 * sp6C + temp_f14 * sp60 + sp18 * sp58 + sp20 * sp50) {
        var_t7 = 1;
    }
    if (temp_f0_17 > 0.0f) {
        var_f2_9 = temp_f0_17;
    } else {
        var_f2_9 = -temp_f0_17;
    }
    int32_t var_t8 = 0;
    if (var_f2_9 <= sp4 * sp70 + temp_f14 * sp64 + sp18 * sp54 + sp14 * sp50) {
        var_t8 = 1;
    }
    const float temp_f0_18 = sp24 * sp30 - sp48 * temp_f12;
    if (temp_f0_18 > 0.0f) {
        var_f2_10 = temp_f0_18;
    } else {
        var_f2_10 = -temp_f0_18;
    }
    int32_t var_t9 = 0;
    if (var_f2_10 <= sp1C * sp68 + temp_f14 * sp50 + sp14 * sp64 + sp20 * sp60) {
        var_t9 = 1;
    }
    const float temp_f0_19 = sp24 * sp2C - sp44 * temp_f12;
    if (temp_f0_19 > 0.0f) {
        var_f2_11 = temp_f0_19;
    } else {
        var_f2_11 = -temp_f0_19;
    }
    int32_t var_t0 = 0;
    if (var_f2_11 <= sp1C * sp6C + temp_f14 * sp54 + sp18 * sp64 + sp20 * sp5C) {
        var_t0 = 1;
    }
    const float temp_f0_20 = sp24 * sp28 - sp40 * temp_f12;
    if (temp_f0_20 > 0.0f) {
        var_f2_12 = temp_f0_20;
    } else {
        var_f2_12 = -temp_f0_20;
    }
    int32_t var_t1 = 0;
    if (var_f2_12 <= sp1C * sp70 + temp_f14 * sp58 + sp18 * sp60 + sp14 * sp5C) {
        var_t1 = 1;
    }
    const float temp_f0_21 = temp_f18 * sp48 - sp3C * sp24;
    if (temp_f0_21 > 0.0f) {
        var_f2_13 = temp_f0_21;
    } else {
        var_f2_13 = -temp_f0_21;
    }
    int32_t var_t2 = 0;
    if (var_f2_13 <= sp1C * sp5C + sp4 * sp50 + sp14 * sp70 + sp20 * sp6C) {
        var_t2 = 1;
    }
    const float temp_f0_22 = temp_f18 * sp44 - sp38 * sp24;
    if (temp_f0_22 > 0.0f) {
        var_f2_14 = temp_f0_22;
    } else {
        var_f2_14 = -temp_f0_22;
    }
    int32_t var_t3 = 0;
    if (var_f2_14 <= sp1C * sp60 + sp4 * sp54 + sp18 * sp70 + sp20 * sp68) {
        var_t3 = 1;
    }
    const float temp_f0_23 = temp_f18 * sp40 - sp34 * sp24;
    if (temp_f0_23 > 0.0f) {
        var_f2_15 = temp_f0_23;
    } else {
        var_f2_15 = -temp_f0_23;
    }
    int32_t var_t4 = 0;
    if (var_f2_15 <= sp1C * sp64 + sp4 * sp58 + sp18 * sp6C + sp14 * sp68) {
        var_t4 = 1;
    }
    ctx->r2 = var_v0 & 1 & var_v0_2 & var_v0_3 & var_v0_4 & var_v0_5 & var_v0_6 & var_t6 & var_t7 & var_t8 & var_t9 & var_t0 & var_t1 & var_t2 & var_t3 & var_t4;
}

extern "C" void func_8001D100(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f2 = load_float(rdram, arg1, 4);
    const float temp_f0 = load_float(rdram, arg1);
    store_float(rdram, arg0, 0, load_float(rdram, arg2, 0x10) * temp_f2 + temp_f0 * load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg2, 0x14) * temp_f2 + temp_f0 * load_float(rdram, arg2, 4));
}

extern "C" void func_8001D148(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f2 = load_float(rdram, arg1, 4);
    const float temp_f0 = load_float(rdram, arg1);
    store_float(rdram, arg0, 0, load_float(rdram, arg2, 4) * temp_f2 + temp_f0 * load_float(rdram, arg2));
    store_float(rdram, arg0, 4, load_float(rdram, arg2, 0x14) * temp_f2 + temp_f0 * load_float(rdram, arg2, 0x10));
}

extern "C" void func_8001D190(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0xa8);
    float var_f2 = 0;
    int32_t var_s3 = 0;
    int32_t var_s4 = 0;
    const float temp_f0 = frame.call_float(func_8001A480, arg2, arg0);
    const float temp_f26 = load_float(rdram, D_8009A970);
    if (temp_f0 - load_float(rdram, arg2, 8) < temp_f26) {
        var_s4 = 1;
        var_s3 = 1;
        frame.call(func_8001A320, arg3, arg0);
    }
    int32_t var_s6 = 1;
    if (arg1 > 0) {
        const float temp_f24 = load_float(rdram, D_8009A974);
        MEM_W(0, frame.local(0x64)) = arg1 + 1;
        int32_t var_s2 = arg0 + 8;
        do {
            const int32_t temp_s0 = var_s4;
            const float temp_f0_2 = frame.call_float(func_8001A480, arg2, var_s2);
            const int32_t temp_s1 = var_s2 - 8;
            var_s4 = 0;
            if (temp_f0_2 - load_float(rdram, arg2, 8) < temp_f26) {
                var_s4 = 1;
            }
            if (var_s4 != temp_s0) {
                frame.call(func_8001A3E8, S32(frame.local(0x94)), var_s2, temp_s1);
                const float temp_f0_3 = frame.call_float(func_8001A480, arg2, S32(frame.local(0x94)));
                float var_f20 = temp_f0_3;
                if (temp_f0_3 > 0.0f) {
                    var_f2 = temp_f0_3;
                } else {
                    var_f2 = -temp_f0_3;
                }
                if (var_f2 < temp_f24) {
                    int32_t var_v0 = -1;
                    if (temp_f0_3 > 0.0f) {
                        var_v0 = 1;
                    }
                    var_f20 = float(var_v0) * temp_f24;
                }
                const float temp_f0_4 = frame.call_float(func_8001A480, arg2, temp_s1);
                frame.call(func_8001A448, S32(frame.local(0x8C)), S32(frame.local(0x94)), (load_float(rdram, arg2, 8) - temp_f0_4) / var_f20);
                const int32_t temp_a0 = arg3 + var_s3 * 8;
                ++var_s3;
                frame.call(func_8001A368, temp_a0, S32(frame.local(0x8C)), temp_s1);
            }
            if (var_s4 != 0 && var_s6 < arg1) {
                const int32_t temp_a0_2 = arg3 + var_s3 * 8;
                ++var_s3;
                frame.call(func_8001A320, temp_a0_2, var_s2);
            }
            ++var_s6;
            var_s2 += 8;
        } while (MEM_W(0, frame.local(0x64)) != var_s6);
    }
    frame.call(func_8001A320, arg3 + var_s3 * 8, arg3);
    ctx->r2 = var_s3;
}

extern "C" void func_8001D3E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8006F63C, D_8009A89C);
    int32_t var_s1 = 0;
    if (arg1 > 0) {
        int32_t var_s0 = arg0;
        do {
            frame.call(func_8006F63C, D_8009A8B0, high_word(double(load_float(rdram, var_s0, 4))), low_word(double(load_float(rdram, var_s0, 4))));
            ++var_s1;
            var_s0 += 8;
        } while (var_s1 != arg1);
    }
}

extern "C" void func_8001D46C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x50);
    int32_t var_s1 = S32(D_8007E7F0);
    int32_t var_s0 = S32(D_800B1B10);
    do {
        frame.call(func_8001D100, var_s0, var_s1, arg0);
        frame.call(func_8001A3E0, var_s0, arg1);
        var_s1 += 8;
        var_s0 += 8;
    } while (U32(var_s1) < U32(S32(D_8007E810)));
    frame.call(func_8001A320, D_800B1B30, D_800B1B10);
    store_float(rdram, frame.local(0x44), 0, 1.0f);
    store_float(rdram, frame.local(0x48), 0, 0.0f);
    store_float(rdram, frame.local(0x4C), 0, load_float(rdram, arg2));
    const int32_t temp_a1 = frame.call(func_8001D190, D_800B1B10, 4, S32(frame.local(0x44)), D_800B1B58);
    store_float(rdram, frame.local(0x44), 0, -1.0f);
    const int32_t temp_v0 = frame.call(func_8001D190, D_800B1B58, temp_a1, S32(frame.local(0x44)), D_800B1B10);
    store_float(rdram, frame.local(0x48), 0, 1.0f);
    store_float(rdram, frame.local(0x44), 0, 0.0f);
    store_float(rdram, frame.local(0x4C), 0, load_float(rdram, arg2, 4));
    const int32_t temp_a1_2 = frame.call(func_8001D190, D_800B1B10, temp_v0, S32(frame.local(0x44)), D_800B1B58);
    store_float(rdram, frame.local(0x48), 0, -1.0f);
    const int32_t temp_v0_2 = frame.call(func_8001D190, D_800B1B58, temp_a1_2, S32(frame.local(0x44)), D_800B1B10);
    const int32_t temp_s2 = temp_v0_2;
    store_float(rdram, arg4, 4, 0.0f);
    store_float(rdram, arg4, 0, 0.0f);
    if (temp_v0_2 > 0) {
        int32_t var_s0_2 = S32(D_800B1B10);
        do {
            frame.call(func_8001A360, arg4, var_s0_2);
            var_s0_2 += 8;
        } while (U32(var_s0_2) < U32(temp_v0_2 * 8 + S32(D_800B1B10)));
    }
    if (temp_s2 != 0) {
        frame.call(func_8001A440, arg4, std::bit_cast<int32_t>(1.0f / float(temp_s2)));
    }
    ctx->r2 = temp_s2;
}

extern "C" void func_8001D640(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x1a8);
    float var_f0 = 0, var_f0_10 = 0, var_f0_2 = 0, var_f0_3 = 0, var_f0_4 = 0, var_f0_5 = 0, var_f0_6 = 0, var_f0_7 = 0, var_f0_8 = 0, var_f0_9 = 0, var_f14 = 0, var_f18 = 0, var_f18_2 = 0, var_f2 = 0, var_f2_2 = 0, var_f2_3 = 0, var_f2_4 = 0;
    arg2 = 0;
    const int32_t temp_t0 = MEM_W(4, S32(D_8007E818));
    store_float(rdram, S32(frame.local(0x158)), 0, load_float(rdram, S32(D_8007E818)));
    const int32_t temp_at = MEM_W(8, S32(D_8007E818));
    MEM_W(4, S32(frame.local(0x158))) = temp_t0;
    MEM_W(8, S32(frame.local(0x158))) = temp_at;
    frame.call(func_8001A0C8, S32(frame.local(0x19C)), arg0, arg1);
    const int32_t temp_a1 = arg0 + 0x188;
    if (frame.call_float(func_80019FCC, S32(frame.local(0x19C))) > 49.0f) {
        return;
    }
    MEM_W(0, frame.local(0x30)) = temp_a1;
    frame.call(func_8001A7D8, S32(frame.local(0x118)), temp_a1);
    const int32_t temp_a1_2 = arg1 + 0x188;
    MEM_W(0, frame.local(0x2C)) = temp_a1_2;
    frame.call(func_80013A50, S32(frame.local(0xD8)), temp_a1_2, S32(frame.local(0x118)));
    frame.call(func_8001A7D8, S32(frame.local(0x98)), S32(frame.local(0xD8)));
    frame.call(func_80019D10, S32(frame.local(0x190)), S32(frame.local(0x19C)), S32(frame.local(0x118)));
    if (S32(frame.call(func_8001C814, S32(frame.local(0x98)), S32(frame.local(0x190)), S32(frame.local(0x158)), S32(frame.local(0x158)))) == 0) {
        return;
    }
    if (S32(frame.call(func_8001D46C, S32(frame.local(0xD8)), S32(frame.local(0x190)), S32(frame.local(0x158)), S32(frame.local(0x158)), S32(frame.local(0x8C)))) == 0) {
        return;
    }
    frame.call(func_8006F63C, D_8009A8C4, high_word(double(load_float(rdram, frame.local(0x90)))), low_word(double(load_float(rdram, frame.local(0x90)))));
    frame.call(func_8001D100, S32(frame.local(0x168)), S32(frame.local(0x8C)), MEM_W(0, frame.local(0x30)));
    frame.call(func_8001A368, S32(frame.local(0x174)), S32(frame.local(0x168)), arg0 + 0x1B8);
    frame.call(func_8001A3E0, S32(frame.local(0x174)), arg1 + 0x1B8);
    const float temp_f2 = load_float(rdram, frame.local(0x158));
    const float temp_f12 = load_float(rdram, frame.local(0x90));
    const float temp_f8 = load_float(rdram, frame.local(0x168));
    store_float(rdram, frame.local(0x84), 0, load_float(rdram, arg0, 0x18) - load_float(rdram, arg0, 0x2c) * load_float(rdram, frame.local(0x16C)));
    const float temp_f6 = load_float(rdram, frame.local(0x178));
    store_float(rdram, frame.local(0x88), 0, load_float(rdram, arg0, 0x2c) * temp_f8 + load_float(rdram, arg0, 0x1c));
    const float temp_f4 = load_float(rdram, frame.local(0x174));
    store_float(rdram, frame.local(0x7C), 0, load_float(rdram, arg1, 0x18) - load_float(rdram, arg1, 0x2c) * temp_f6);
    const float temp_f4_2 = load_float(rdram, frame.local(0x8C));
    const int32_t temp_cond = temp_f4_2 > 0.0f;
    const float temp_f10 = load_float(rdram, frame.local(0x15C));
    store_float(rdram, frame.local(0x80), 0, load_float(rdram, arg1, 0x2c) * temp_f4 + load_float(rdram, arg1, 0x1c));
    if (temp_cond) {
        var_f14 = temp_f4_2;
        var_f0 = temp_f4_2;
    } else {
        var_f14 = load_float(rdram, frame.local(0x8C));
        var_f0 = -var_f14;
    }
    if (var_f0 < temp_f2) {
        if (var_f14 > 0.0f) {
            var_f18 = temp_f2 - var_f14;
        } else {
            var_f18 = temp_f2 - -var_f14;
        }
    } else {
        if (var_f14 > 0.0f) {
            var_f0_2 = var_f14;
        } else {
            var_f0_2 = -var_f14;
        }
        var_f18 = -(temp_f2 - var_f0_2);
    }
    if (temp_f12 > 0.0f) {
        var_f0_3 = temp_f12;
    } else {
        var_f0_3 = -temp_f12;
    }
    if (var_f0_3 < temp_f10) {
        if (temp_f12 > 0.0f) {
            var_f2 = temp_f12;
        } else {
            var_f2 = -temp_f12;
        }
        var_f0_4 = load_float(rdram, frame.local(0x15C)) - var_f2;
    } else {
        if (temp_f12 > 0.0f) {
            var_f2_2 = temp_f12;
        } else {
            var_f2_2 = -temp_f12;
        }
        var_f0_4 = -(load_float(rdram, frame.local(0x15C)) - var_f2_2);
    }
    if (var_f18 < var_f0_4) {
        if (var_f14 > 0.0f) {
            store_float(rdram, frame.local(0x180), 0, 1.0f);
        } else {
            store_float(rdram, frame.local(0x180), 0, -1.0f);
        }
        store_float(rdram, frame.local(0x184), 0, 0.0f);
    } else {
        store_float(rdram, frame.local(0x180), 0, 0.0f);
        if (temp_f12 > 0.0f) {
            store_float(rdram, frame.local(0x184), 0, 1.0f);
        } else {
            store_float(rdram, frame.local(0x184), 0, -1.0f);
        }
    }
    frame.call(func_8001D100, S32(frame.local(0x188)), S32(frame.local(0x180)), MEM_W(0, frame.local(0x30)));
    store_float(rdram, frame.local(0x78), 0, frame.call_float(func_8001A480, S32(frame.local(0x84)), S32(frame.local(0x188))));
    const float result1 = frame.call_float(func_8001A480, S32(frame.local(0x7C)), S32(frame.local(0x188)));
    store_float(rdram, frame.local(0x70), 0, result1 - load_float(rdram, frame.local(0x78)));
    frame.call(func_8001A448, S32(frame.local(0x68)), S32(frame.local(0x188)), 0.01f);
    store_float(rdram, frame.local(0x64), 0, load_float(rdram, D_8009A978));
    float var_f12 = load_float(rdram, frame.local(0x70));
    if (frame.call_float(func_80019FCC, S32(frame.local(0x84))) > 10.0f) {
        var_f12 = load_float(rdram, frame.local(0x70));
        if (frame.call_float(func_80019FCC, S32(frame.local(0x7C))) > 10.0f) {
            store_float(rdram, frame.local(0x64), 0, load_float(rdram, D_8009A97C));
        }
    }
    if (var_f12 < load_float(rdram, frame.local(0x64))) {
        if (var_f12 > -0.5f) {
            var_f12 = -0.5f;
        }
        const float temp_f0 = -(load_float(rdram, D_8009A980) * var_f12);
        float var_f14_2 = temp_f0;
        if (load_float(rdram, arg1, 0x370) < temp_f0) {
            store_float(rdram, arg1, 0x370, temp_f0);
        }
        if (load_float(rdram, arg0, 0x370) < temp_f0) {
            store_float(rdram, arg0, 0x370, temp_f0);
        }
        const float temp_f2_2 = load_float(rdram, D_8009A984) * var_f12;
        const float temp_a2 = load_float(rdram, frame.local(0x174));
        if (temp_f2_2 > 0.0f) {
            var_f0_5 = temp_f2_2;
        } else {
            var_f0_5 = -temp_f2_2;
        }
        if (var_f0_5 > 1.5f) {
            var_f14_2 = -var_f12 * load_float(rdram, D_8009A988);
        }
        const float temp_f10_2 = load_float(rdram, frame.local(0x168));
        const float temp_a1_3 = -load_float(rdram, frame.local(0x178));
        store_float(rdram, frame.local(0x70), 0, var_f12);
        store_float(rdram, frame.local(0x60), 0, var_f14_2);
        frame.call(func_8001B3F0, arg1, temp_a1_3, temp_a2, arg0, -load_float(rdram, frame.local(0x16C)), temp_f10_2, S32(frame.local(0x188)), var_f14_2);
        frame.call(func_8001A340, S32(frame.local(0x188)));
        frame.call(func_8001B3F0, arg0, -load_float(rdram, frame.local(0x16C)), load_float(rdram, frame.local(0x168)), arg1, -load_float(rdram, frame.local(0x178)), load_float(rdram, frame.local(0x174)), S32(frame.local(0x188)), load_float(rdram, frame.local(0x60)));
    }
    frame.call(func_8001D148, S32(frame.local(0x58)), S32(frame.local(0x174)), MEM_W(0, frame.local(0x2C)));
    if (load_float(rdram, frame.local(0x58)) > 0.0f) {
        var_f0_6 = load_float(rdram, frame.local(0x58));
    } else {
        var_f0_6 = -load_float(rdram, frame.local(0x58));
    }
    if (var_f0_6 < load_float(rdram, frame.local(0x158))) {
        if (load_float(rdram, frame.local(0x58)) > 0.0f) {
            var_f18_2 = load_float(rdram, frame.local(0x158)) - load_float(rdram, frame.local(0x58));
        } else {
            var_f18_2 = load_float(rdram, frame.local(0x158)) - -load_float(rdram, frame.local(0x58));
        }
    } else {
        if (load_float(rdram, frame.local(0x58)) > 0.0f) {
            var_f0_7 = load_float(rdram, frame.local(0x58));
        } else {
            var_f0_7 = -load_float(rdram, frame.local(0x58));
        }
        var_f18_2 = -(load_float(rdram, frame.local(0x158)) - var_f0_7);
    }
    if (load_float(rdram, frame.local(0x5C)) > 0.0f) {
        var_f0_8 = load_float(rdram, frame.local(0x5C));
    } else {
        var_f0_8 = -load_float(rdram, frame.local(0x5C));
    }
    if (var_f0_8 < load_float(rdram, frame.local(0x15C))) {
        if (load_float(rdram, frame.local(0x5C)) > 0.0f) {
            var_f2_3 = load_float(rdram, frame.local(0x5C));
        } else {
            var_f2_3 = -load_float(rdram, frame.local(0x5C));
        }
        var_f0_9 = load_float(rdram, frame.local(0x15C)) - var_f2_3;
    } else {
        if (load_float(rdram, frame.local(0x5C)) > 0.0f) {
            var_f2_4 = load_float(rdram, frame.local(0x5C));
        } else {
            var_f2_4 = -load_float(rdram, frame.local(0x5C));
        }
        var_f0_9 = -(load_float(rdram, frame.local(0x15C)) - var_f2_4);
    }
    if (var_f18_2 < var_f0_9) {
        if (load_float(rdram, frame.local(0x58)) > 0.0f) {
            store_float(rdram, frame.local(0x180), 0, 1.0f);
        } else {
            store_float(rdram, frame.local(0x180), 0, -1.0f);
        }
        store_float(rdram, frame.local(0x184), 0, 0.0f);
    } else {
        const int32_t temp_cond_2 = load_float(rdram, frame.local(0x5C)) > 0.0f;
        store_float(rdram, frame.local(0x180), 0, 0.0f);
        if (temp_cond_2) {
            store_float(rdram, frame.local(0x184), 0, 1.0f);
        } else {
            store_float(rdram, frame.local(0x184), 0, -1.0f);
        }
    }
    frame.call(func_8001D100, S32(frame.local(0x188)), S32(frame.local(0x180)), MEM_W(0, frame.local(0x2C)));
    store_float(rdram, frame.local(0x78), 0, frame.call_float(func_8001A480, S32(frame.local(0x84)), S32(frame.local(0x188))));
    const float result2 = frame.call_float(func_8001A480, S32(frame.local(0x7C)), S32(frame.local(0x188)));
    store_float(rdram, frame.local(0x70), 0, load_float(rdram, frame.local(0x78)) - result2);
    frame.call(func_8001A448, S32(frame.local(0x68)), S32(frame.local(0x188)), 0.01f);
    float var_f12_2 = load_float(rdram, frame.local(0x70));
    if (var_f12_2 < load_float(rdram, frame.local(0x64))) {
        if (var_f12_2 > -0.5f) {
            var_f12_2 = -0.5f;
        }
        const float temp_f0_2 = -(load_float(rdram, D_8009A98C) * var_f12_2);
        float var_f14_3 = temp_f0_2;
        if (load_float(rdram, arg0, 0x370) < temp_f0_2) {
            store_float(rdram, arg0, 0x370, temp_f0_2);
        }
        if (load_float(rdram, arg1, 0x370) < temp_f0_2) {
            store_float(rdram, arg1, 0x370, temp_f0_2);
        }
        const float temp_f2_3 = load_float(rdram, D_8009A990) * var_f12_2;
        const float temp_a2_2 = load_float(rdram, frame.local(0x168));
        if (temp_f2_3 > 0.0f) {
            var_f0_10 = temp_f2_3;
        } else {
            var_f0_10 = -temp_f2_3;
        }
        if (var_f0_10 > 1.5f) {
            var_f14_3 = -var_f12_2 * load_float(rdram, D_8009A994);
        }
        const float temp_f8_2 = load_float(rdram, frame.local(0x178));
        const float temp_a1_4 = -load_float(rdram, frame.local(0x16C));
        store_float(rdram, frame.local(0x70), 0, var_f12_2);
        store_float(rdram, frame.local(0x54), 0, var_f14_3);
        frame.call(func_8001B3F0, arg0, temp_a1_4, temp_a2_2, arg1, temp_f8_2, -load_float(rdram, frame.local(0x174)), S32(frame.local(0x188)), var_f14_3);
        frame.call(func_8001A340, S32(frame.local(0x188)));
        frame.call(func_8001B3F0, arg1, -load_float(rdram, frame.local(0x178)), load_float(rdram, frame.local(0x174)), arg0, load_float(rdram, frame.local(0x16C)), -load_float(rdram, frame.local(0x168)), S32(frame.local(0x188)), load_float(rdram, frame.local(0x54)));
    }
}

extern "C" void func_8001DEA0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_s4 = 0;
    int32_t var_v0 = MEM_W(0, D_80080D90);
    int32_t var_v1 = 0;
    if (var_v0 > 0) {
        int32_t var_v1_2 = S32(D_800BA7F0);
        do {
            var_v1_2 += 0x18A0;
            store_float(rdram, var_v1_2, -0x98c, 0.0f);
        } while (U32(var_v1_2) < U32(var_v0 * 0x18A0 + S32(D_800BA7F0)));
        var_v1 = 0;
    }
    int32_t var_a0 = var_v0 - 1;
    if (var_a0 > 0) {
        do {
            temp_s4 = var_v1 + 1;
            int32_t var_s0 = temp_s4;
            if (temp_s4 < var_v0) {
                int32_t var_s1 = var_s0 * 0x18A0 + 0xBA4 + S32(D_800BA7F0);
                do {
                    frame.call(func_8001D640, var_v1 * 0x18A0 + 0xBA4 + S32(D_800BA7F0), var_s1);
                    var_v0 = MEM_W(0, D_80080D90);
                    ++var_s0;
                    var_s1 += 0x18A0;
                } while (var_s0 < var_v0);
                var_a0 = var_v0 - 1;
            }
            var_v1 = temp_s4;
        } while (temp_s4 < var_a0);
    }
}

extern "C" void func_8001DFD0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0xa8);
    const int32_t temp_a2 = arg0 + 0x188;
    MEM_W(0, frame.local(0x34)) = temp_a2;
    frame.call(func_80019D98, S32(frame.local(0x70)), arg2, temp_a2);
    const int32_t temp_a1 = arg0 + 0x18;
    MEM_W(0, frame.local(0x38)) = temp_a1;
    frame.call(func_80019D98, S32(frame.local(0x9C)), temp_a1, MEM_W(0, frame.local(0x34)));
    const int32_t temp_a1_2 = MEM_W(0, frame.local(0x38)) + 0xC;
    MEM_W(0, frame.local(0x2C)) = temp_a1_2;
    frame.call(func_8001A174, S32(frame.local(0x88)), temp_a1_2, arg1);
    frame.call(func_8001A000, S32(frame.local(0x88)), S32(frame.local(0x9C)));
    float temp_f0 = frame.call_float(func_8001A090, S32(frame.local(0x70)), S32(frame.local(0x88)));
    store_float(rdram, frame.local(0x6C), 0, temp_f0);
    if (temp_f0 >= 0.0f) {
        return;
    }
    frame.call(func_8001A174, S32(frame.local(0x7C)), arg1, S32(frame.local(0x70)));
    const int32_t temp_a2_2 = arg0 + 0x144;
    MEM_W(0, frame.local(0x30)) = temp_a2_2;
    frame.call(func_80019D10, S32(frame.local(0x7C)), S32(frame.local(0x7C)), temp_a2_2);
    frame.call(func_8001A174, S32(frame.local(0x7C)), S32(frame.local(0x7C)), arg1);
    const float result1 = frame.call_float(func_8001A090, S32(frame.local(0x7C)), S32(frame.local(0x70)));
    frame.call(func_8001A148, S32(frame.local(0x58)), S32(frame.local(0x70)), load_float(rdram, D_8009A998) * load_float(rdram, frame.local(0x6C)) / (load_float(rdram, arg0, 0x140) + result1));
    frame.call(func_8001A148, S32(frame.local(0x4C)), S32(frame.local(0x58)), load_float(rdram, arg0, 0x140));
    frame.call(func_8001A174, S32(frame.local(0x7C)), arg1, S32(frame.local(0x58)));
    frame.call(func_80019D10, S32(frame.local(0x40)), S32(frame.local(0x7C)), MEM_W(0, frame.local(0x30)));
    frame.call(func_8001A000, S32(frame.local(0x9C)), S32(frame.local(0x4C)));
    frame.call(func_80019D10, MEM_W(0, frame.local(0x38)), S32(frame.local(0x9C)), MEM_W(0, frame.local(0x34)));
    frame.call(func_8001A000, MEM_W(0, frame.local(0x2C)), S32(frame.local(0x40)));
    frame.call(func_80019D98, S32(frame.local(0x9C)), MEM_W(0, frame.local(0x38)), MEM_W(0, frame.local(0x34)));
    frame.call(func_8001A174, S32(frame.local(0x88)), MEM_W(0, frame.local(0x2C)), arg1);
    frame.call(func_8001A000, S32(frame.local(0x88)), S32(frame.local(0x9C)));
    frame.call(func_8006F63C, D_8009A8F4, high_word(double(load_float(rdram, frame.local(0x8C)))), low_word(double(load_float(rdram, frame.local(0x8C)))), high_word(double(load_float(rdram, frame.local(0x90)))), low_word(double(load_float(rdram, frame.local(0x90)))));
    frame.call_float(func_8001A090, S32(frame.local(0x70)), S32(frame.local(0x88)));
    frame.call(func_8006F63C, D_8009A928);
    frame.call(func_8006F63C, D_8009A950);
}

extern "C" void func_8001E1EC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x88);
    frame.call(func_80019F80, S32(frame.local(0x7C)), 0, 0, 0);
    frame.call(func_80019F80, S32(frame.local(0x70)), 0, 0, 0);
    float var_f20 = 0.0f;
    const float temp_f22 = load_float(rdram, D_8009A99C);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0;
    do {
        if (temp_f22 < load_float(rdram, var_s1, 0xf8)) {
            const int32_t temp_v0 = arg0 + var_s0 * 0xC;
            frame.call(func_8001A000, S32(frame.local(0x7C)), temp_v0 + 0x98);
            frame.call(func_8001A000, S32(frame.local(0x70)), temp_v0 + 0x108);
            var_f20 += 1.0f;
        }
        ++var_s0;
        var_s1 += 4;
    } while (var_s0 != 4);
    if (var_f20 > 1.0f) {
        const float temp_f22_2 = 1.0f / var_f20;
        frame.call(func_8001A140, S32(frame.local(0x7C)), std::bit_cast<int32_t>(temp_f22_2));
        frame.call(func_8001A140, S32(frame.local(0x70)), std::bit_cast<int32_t>(temp_f22_2));
        frame.call(func_8001A2AC, S32(frame.local(0x70)));
    }
    if (var_f20 > 0.0f) {
        frame.call(func_8001DFD0, arg0, S32(frame.local(0x7C)), S32(frame.local(0x70)));
    }
}

extern "C" void func_8001E368(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x108);
    float result1 = 0, temp_f12 = 0, temp_f14 = 0, temp_f16 = 0, temp_f18 = 0, temp_f20 = 0, temp_f20_2 = 0, temp_f22 = 0, temp_f24 = 0;
    int32_t temp_s1 = 0, temp_s3 = 0, temp_s4 = 0, temp_v0 = 0, var_a3 = 0, var_fp = 0, var_s0 = 0, var_s7 = 0, var_t0 = 0, var_v0 = 0, temp_s2 = 0, temp_s6 = 0, temp_t6 = 0, temp_v0_2 = 0;
    temp_t6 = MEM_W(0, D_800821B0);
    var_t0 = 0;
    MEM_W(0, frame.local(0xF8)) = temp_t6 + 0x20;
    store_float(rdram, frame.local(0xEC), 0, load_float(rdram, arg0));
    store_float(rdram, frame.local(0xF0), 0, load_float(rdram, arg0, 4));
    store_float(rdram, frame.local(0xF4), 0, load_float(rdram, arg0, 8));
    var_v0 = MEM_W(0x24, temp_t6);
    var_a3 = 0;
    if (var_v0 > 0) {
        temp_f24 = load_float(rdram, D_8009A9A0);
loop_2:;
        temp_s6 = MEM_W(0, MEM_W(0, MEM_W(0, frame.local(0xF8))) + var_t0);
        if (temp_s6 != 0) {
            var_s7 = 0;
            var_fp = 0;
            if (MEM_W(4, temp_s6) > 0) {
                MEM_W(0, frame.local(0xE8)) = var_a3;
                MEM_W(0, frame.local(0x80)) = var_t0;
loop_5:;
                temp_v0 = MEM_W(8, temp_s6);
                temp_s2 = MEM_W(0, temp_s6) + var_fp;
                var_s0 = 0;
                temp_s1 = MEM_HU(0, temp_s2) * 0x14 + temp_v0;
                temp_s3 = MEM_HU(2, temp_s2) * 0x14 + temp_v0;
                temp_s4 = MEM_HU(4, temp_s2) * 0x14 + temp_v0;
                frame.call(func_8001A0C8, S32(frame.local(0xC4)), temp_s3, temp_s1);
                frame.call(func_8001A0C8, S32(frame.local(0xB8)), temp_s4, temp_s1);
                frame.call(func_8001A174, S32(frame.local(0xA8)), S32(frame.local(0xC4)), S32(frame.local(0xB8)));
                frame.call(func_8001A2AC, S32(frame.local(0xA8)));
                store_float(rdram, frame.local(0xB4), 0, frame.call_float(func_8001A090, S32(frame.local(0xA8)), temp_s1));
                store_float(rdram, frame.local(0xFC), 0, 0.0f);
                store_float(rdram, frame.local(0x100), 0, 0.0f);
                store_float(rdram, frame.local(0x104), 0, -1.0f);
                temp_f20 = frame.call_float(func_8001A090, S32(frame.local(0xEC)), S32(frame.local(0xA8)));
                result1 = frame.call_float(func_8001A090, S32(frame.local(0xFC)), S32(frame.local(0xA8)));
                frame.call(func_8001A140, S32(frame.local(0xFC)), std::bit_cast<int32_t>((load_float(rdram, frame.local(0xB4)) - temp_f20) / result1));
                frame.call(func_8001A008, S32(frame.local(0x98)), S32(frame.local(0xEC)), S32(frame.local(0xFC)));
                temp_f12 = load_float(rdram, temp_s1, 4);
                temp_f16 = load_float(rdram, temp_s3);
                temp_f18 = load_float(rdram, temp_s1);
                temp_f14 = load_float(rdram, temp_s3, 4);
                if ((load_float(rdram, frame.local(0x9C)) - temp_f12) * (temp_f16 - temp_f18) + (temp_f12 - temp_f14) * (load_float(rdram, frame.local(0x98)) - temp_f18) < temp_f24) {
                    var_s0 = 1;
                }
                temp_f22 = load_float(rdram, temp_s4);
                temp_f20_2 = load_float(rdram, temp_s4, 4);
                if ((load_float(rdram, frame.local(0x9C)) - temp_f14) * (temp_f22 - temp_f16) + (temp_f14 - temp_f20_2) * (load_float(rdram, frame.local(0x98)) - temp_f16) < temp_f24) {
                    var_s0 |= 2;
                }
                if ((load_float(rdram, frame.local(0x9C)) - temp_f20_2) * (temp_f18 - temp_f22) + (temp_f20_2 - temp_f12) * (load_float(rdram, frame.local(0x98)) - temp_f22) < temp_f24) {
                    var_s0 |= 4;
                }
                if (var_s0 == 0) {
                    temp_v0_2 = arg0 + arg1 * 4;
                    MEM_W(0x28c, temp_v0_2) = temp_s2;
                    MEM_W(0x2a0, temp_v0_2) = temp_s6;
                    MEM_W(0x2b4, temp_v0_2) = temp_s1;
                    MEM_W(0x2c8, temp_v0_2) = temp_s3;
                    MEM_W(0x2dc, temp_v0_2) = temp_s4;
                    frame.call(func_80019EC4, arg0 + arg1 * 0x10 + 0x2F0, S32(frame.local(0xA8)), 0x10);
                    MEM_W(0, D_8007E824) = 1;
                    return;
                }
                ++var_s7;
                var_fp += 0xA;
                if (var_s7 >= MEM_W(4, temp_s6)) {
                    var_t0 = MEM_W(0, frame.local(0x80));
                    var_a3 = MEM_W(0, frame.local(0xE8));
                    var_v0 = MEM_W(4, MEM_W(0, frame.local(0xF8)));
                    goto block_15;
                }
                goto loop_5;
            }
        }
block_15:;
        ++var_a3;
        var_t0 += 4;
        if (var_a3 >= var_v0) {
        } else {
            goto loop_2;
        }
    }
}

extern "C" void func_8001E6D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_800927A0) == 0 || MEM_BU(1, arg0) >= 6) {
        frame.call(func_80042A44, MEM_BU(1, arg0), 0);
        frame.call(func_80042A8C, MEM_BU(1, arg0), 0, 0);
    }
    MEM_B(0, arg0) = 6;
    MEM_B(1, arg0) = uint8_t(int16_t(arg1));
}

extern "C" void func_8001E744(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F60, arg0 + 0x18, arg1);
}

extern "C" void func_8001E768(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F60, arg0 + 0x18, arg1);
    frame.call(func_80019F60, arg0 + 0x24, arg1);
}

extern "C" void func_8001E7A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F60, arg0 + 0x24, arg1);
}

extern "C" void func_8001E7CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_v1 = 0;
    const int32_t temp_v0 = MEM_HU(2, arg0);
    if (!(temp_v0 & 2) && ((temp_v1 = MEM_BU(0, arg0), int16_t(arg5) < temp_v1 != 0) || int16_t(arg5) == temp_v1 && temp_v0 & 1)) {
        MEM_B(0, arg0) = uint8_t(int16_t(arg5));
        MEM_H(2, arg0) = uint16_t(int16_t(arg4) | 0x8000);
        MEM_H(0xa, arg0) = uint16_t(arg2);
        MEM_H(4, arg0) = int16_t(arg1);
        frame.call(func_8001E768, arg0, arg3);
        MEM_W(0xc, arg0) = 0x20000;
        MEM_W(0x10, arg0) = 0x20000;
    }
}

extern "C" void func_8001E85C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(0, arg0) = 4;
    MEM_H(0xa, arg0) = MEM_HU(2, MEM_W(0, arg1));
    MEM_H(4, arg0) = int16_t(MEM_BU(0, MEM_W(0, arg1)));
    frame.call(func_8001E768, arg0, MEM_W(0, arg1) + 8);
    MEM_W(0xc, arg0) = 0x10000;
    MEM_W(0x10, arg0) = 0x10000;
    MEM_H(2, arg0) = 0x8000U;
    int32_t var_v0 = MEM_W(0, arg1);
    if (MEM_BU(1, var_v0) & 0x10) {
        MEM_H(2, arg0) = uint16_t(0x8000 | 0x1000);
        var_v0 = MEM_W(0, arg1);
    }
    if (MEM_HU(6, var_v0) != 0) {
        MEM_H(2, arg0) |= 2;
        return;
    }
    MEM_H(2, arg0) |= 1;
}

extern "C" void func_8001E910(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_a0 = 0;
    MEM_B(0, arg0) = 2;
    const int32_t temp_v0 = MEM_W(0x30, arg0);
    const int32_t temp_v1 = MEM_W(0, MEM_W(0, arg1));
    if (temp_v1 == MEM_W(0x2e0, temp_v0) && ((temp_a0 = MEM_W(0x74, temp_v0), temp_a0 == 0) || temp_a0 == 1)) {
        frame.call(func_80019F60, arg0 + 0x18, MEM_W(0x2dc, temp_v0) + 0x30);
        frame.call(func_80019F60, arg0 + 0x24, MEM_W(0x2dc, MEM_W(0x30, arg0)) + 0x30);
    } else {
        frame.call(func_80019F60, arg0 + 0x18, temp_v1 + 0x44);
        frame.call(func_80019F60, arg0 + 0x24, MEM_W(0, MEM_W(0, arg1)) + 0x84);
    }
    MEM_H(0xa, arg0) = MEM_HU(6, MEM_W(0, arg1));
    MEM_H(4, arg0) = MEM_H(4, MEM_W(0, arg1));
    const int32_t temp_v0_2 = MEM_W(8, MEM_W(0, arg1));
    MEM_W(0xc, arg0) = temp_v0_2;
    MEM_W(0x10, arg0) = temp_v0_2;
}

extern "C" void func_8001E9E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(0, arg0) = 5;
    frame.call(func_80019F60, arg0 + 0x18, MEM_W(0x2dc, MEM_W(0x30, arg0)) + 0x30);
    frame.call(func_80019F60, arg0 + 0x24, MEM_W(0x2dc, MEM_W(0x30, arg0)) + 0x30);
    MEM_H(0xa, arg0) = MEM_HU(6, MEM_W(0, arg1));
    MEM_H(4, arg0) = MEM_H(4, MEM_W(0, arg1));
    const int32_t temp_v0 = MEM_W(8, MEM_W(0, arg1));
    MEM_H(2, arg0) = 0x8001;
    MEM_W(0xc, arg0) = temp_v0;
    MEM_W(0x10, arg0) = temp_v0;
}

extern "C" void func_8001EA74(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(0, arg0) = 3;
    frame.call(func_80019F60, arg0 + 0x18, MEM_W(0, MEM_W(0, arg1)) + 0x44);
    frame.call(func_80019F60, arg0 + 0x24, MEM_W(0, MEM_W(0, arg1)) + 0x84);
    MEM_H(0xa, arg0) = MEM_HU(6, MEM_W(0, arg1));
    MEM_H(4, arg0) = MEM_H(4, MEM_W(0, arg1));
    const int32_t temp_v0 = MEM_W(8, MEM_W(0, arg1));
    MEM_W(0xc, arg0) = temp_v0;
    MEM_W(0x10, arg0) = temp_v0;
}

extern "C" void func_8001EB00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0, arg0) = 1;
    MEM_H(0xa, arg0) = MEM_HU(6, MEM_W(0, arg1));
    MEM_H(4, arg0) = MEM_H(4, MEM_W(0, arg1));
    const int32_t temp_v0 = MEM_W(8, MEM_W(0, arg1));
    MEM_H(2, arg0) = 0x8006;
    store_float(rdram, arg0, 0x14, 0.0f);
    MEM_W(0xc, arg0) = temp_v0;
    MEM_W(0x10, arg0) = temp_v0;
}

extern "C" void func_8001EB48(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_t8 = 0;
    MEM_W(0x30, arg0) = MEM_W(4, arg1);
    MEM_W(0x34, arg0) = MEM_W(0, arg1);
    temp_t8 = MEM_HU(8, arg1);
    switch (temp_t8) {
    case 0:
        frame.call(func_8001E85C, arg0, arg1);
        return;
    case 4:
        MEM_H(2, arg0) = 0x8002;
        frame.call(func_8001E910, arg0, arg1);
        return;
    case 2:
        MEM_H(2, arg0) = 0x8001;
        frame.call(func_8001E910, arg0, arg1);
        return;
    case 3:
        MEM_H(2, arg0) = 0x8002;
        frame.call(func_8001EA74, arg0, arg1);
        return;
    case 1:
        MEM_H(2, arg0) = 0x8001;
        frame.call(func_8001EA74, arg0, arg1);
        return;
    case 5:
        frame.call(func_8001EB00, arg0, arg1);
        return;
    case 6:
        frame.call(func_8001E9E8, arg0, arg1);
    default:
        return;
    }
}

extern "C" void func_8001EC88(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_v1 = 0;
    const int32_t temp_v0 = MEM_HU(2, arg0);
    if (!(temp_v0 & 2) && ((temp_v1 = MEM_BU(0, arg0), int16_t(arg5) < temp_v1 != 0) || int16_t(arg5) == temp_v1 && temp_v0 & 1)) {
        MEM_B(0, arg0) = uint8_t(int16_t(arg5));
        MEM_H(2, arg0) = uint16_t(int16_t(arg4) | 0x8001);
        MEM_H(0xa, arg0) = uint16_t(arg2);
        MEM_H(4, arg0) = int16_t(arg1);
        frame.call(func_8001E768, arg0, arg3);
        MEM_W(0xc, arg0) = 0x20000;
        MEM_W(0x10, arg0) = 0x20000;
    }
}

extern "C" void func_8001ED94(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80042A8C, MEM_BU(1, arg0), 0, 0);
    frame.call(func_80042A44, MEM_BU(1, arg0), 0);
    frame.call(func_8001EDDC, arg0);
}

extern "C" void func_8001EDDC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0xc, arg0) = 0;
    MEM_H(0xa, arg0) = 0;
    MEM_H(6, arg0) = 0;
    MEM_H(8, arg0) = 0;
    MEM_B(0, arg0) = 6;
    MEM_H(2, arg0) = 0;
}

extern "C" void func_8001EE00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80042A44, MEM_BU(1, arg0), S32(U32(arg1) >> 1));
    MEM_W(0xc, arg0) = arg1;
}

extern "C" void func_8001EE64(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_v0 = 0;
    if (MEM_W(0, D_8007DFA0) != 0 || MEM_W(0, D_8007D794) != 0) {
        if (MEM_BU(0, D_8007E840) != 0) {
            frame.call(func_8001ED94, arg0);
        }
    } else if (MEM_BU(0, arg0) != 6) {
        temp_v0 = MEM_HU(2, arg0);
        if (temp_v0 & 0x8000) {
            frame.call(func_80042880, MEM_BU(1, arg0), MEM_HU(4, arg0), temp_v0 & 1);
            MEM_H(2, arg0) &= 0x7FFF;
            goto block_12;
        }
        if (!(temp_v0 & 1) && S32(frame.call(func_80042A00, MEM_BU(1, arg0))) != 0) {
            frame.call(func_8001ED94, arg0);
            return;
        }
        if (MEM_W(0xc, arg0) == 0) {
            frame.call(func_8001ED94, arg0);
            return;
        }
block_12:;
        frame.call(func_8001EF80, arg0);
        frame.call(func_8001F2C0, arg0);
        frame.call(func_80042A44, MEM_BU(1, arg0), S32(U32(MEM_W(0x10, arg0)) >> 1));
        frame.call(func_80042A8C, MEM_BU(1, arg0), MEM_HU(6, arg0), MEM_HU(8, arg0));
    }
}

extern "C" void func_8001EF80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    float temp_f0 = 0, temp_f0_2 = 0, temp_f12 = 0, temp_f16 = 0, temp_f18 = 0, temp_f2 = 0, temp_f2_2 = 0, var_f0 = 0, var_f16 = 0, var_f18 = 0;
    int32_t temp_a2 = 0, temp_cond = 0, temp_v0_2 = 0, temp_t8 = 0, var_v0 = 0, temp_v0 = 0;
    if (MEM_HU(2, arg0) & 4) {
        var_v0 = MEM_HU(0xa, arg0);
        MEM_H(8, arg0) = var_v0;
        goto block_19;
    }
    temp_t8 = MEM_HU(0xa, arg0);
    var_f0 = float(temp_t8);
    if (temp_t8 < 0) {
        var_f0 += 4294967296.0f;
    }
    temp_v0 = MEM_BU(0, arg0);
    var_f18 = var_f0;
    if (temp_v0 == 4) {
        var_f16 = load_float(rdram, D_8009A9CC);
    } else {
        var_f16 = load_float(rdram, D_8009A9D0);
    }
    if (temp_v0 != 2 && ((temp_v0_2 = MEM_W(0x74, MEM_W(0x30, arg0)), temp_v0_2 == 0) || temp_v0_2 == 1)) {
        var_f18 = var_f0 * 0.75f;
    }
    temp_a2 = MEM_W(0x2dc, MEM_W(0x30, arg0));
    store_float(rdram, frame.local(0x2C), 0, var_f18);
    store_float(rdram, frame.local(0x28), 0, var_f16);
    frame.call(func_8001A0C8, S32(frame.local(0x3C)), arg0 + 0x18, temp_a2 + 0x30);
    temp_f0 = frame.call_float(func_80019FCC, S32(frame.local(0x3C)));
    temp_f16 = load_float(rdram, frame.local(0x28));
    temp_f18 = load_float(rdram, frame.local(0x2C));
    temp_cond = temp_f16 < temp_f0;
    store_float(rdram, arg0, 0x14, temp_f0);
    if (temp_cond) {
        MEM_H(8, arg0) = 0U;
        MEM_H(6, arg0) = 0U;
        frame.call(func_8001ED94, arg0);
        return;
    }
    temp_f2 = temp_f18 * ((temp_f16 - load_float(rdram, arg0, 0x14)) / temp_f16);
    store_float(rdram, frame.local(0x34), 0, temp_f2);
    store_float(rdram, frame.local(0x20), 0, temp_f2);
    frame.call(func_8001A2AC, S32(frame.local(0x3C)));
    temp_f0_2 = frame.call_float(func_8001A090, MEM_W(0x2dc, MEM_W(0x30, arg0)) + 0x10, S32(frame.local(0x3C)));
    if (MEM_BU(0, D_8007E830) != 0) {
        temp_f12 = load_float(rdram, frame.local(0x34)) * temp_f0_2;
        temp_f2_2 = load_float(rdram, frame.local(0x34)) + temp_f12;
        MEM_H(8, arg0) = uint16_t(wdc::guest::to_unsigned(load_float(rdram, frame.local(0x34)) - temp_f12));
        MEM_H(6, arg0) = uint16_t(wdc::guest::to_unsigned(temp_f2_2));
        if (MEM_HU(6, arg0) >= 0x4001) {
            MEM_H(6, arg0) = 0x4000U;
        }
        if (MEM_HU(8, arg0) >= 0x4001) {
            MEM_H(8, arg0) = 0x4000U;
        }
    } else {
        var_v0 = uint16_t(wdc::guest::to_unsigned(load_float(rdram, frame.local(0x20))));
        MEM_H(8, arg0) = var_v0;
block_19:;
        MEM_H(6, arg0) = var_v0;
    }
}

extern "C" void func_8001F2C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    float result1 = 0, result2 = 0, temp_f0 = 0, temp_f12 = 0, var_f2 = 0, var_f6 = 0;
    int32_t temp_a1 = 0, temp_a0 = 0, temp_v0 = 0, temp_v0_3 = 0;
    uint32_t temp_t3 = 0, temp_v0_2 = 0, temp_v0_4 = 0, temp_v1 = 0, var_t8 = 0;
    temp_v0 = MEM_W(0x2dc, MEM_W(0x30, arg0));
    if (MEM_W(0x4c, temp_v0) != 0) {
        temp_v0_2 = U32(MEM_W(0x10, arg0));
        var_t8 = 0x6000;
        if (temp_v0_2 < 0x6000U) {
            goto block_24;
        }
        if (temp_v0_2 >= 0x60001U) {
            MEM_W(0x10, arg0) = 0x60000U;
        }
    } else {
        temp_v1 = U32(MEM_W(0xc, arg0));
        if (temp_v1 == 0 || (temp_a0 = MEM_HU(2, arg0), (temp_a0 & 4) != 0) || temp_a0 & 0x1000) {
            MEM_W(0x10, arg0) = temp_v1;
            return;
        }
        temp_a1 = arg0 + 0x18;
        MEM_W(0, frame.local(0x24)) = temp_a1;
        frame.call(func_8001A0C8, S32(frame.local(0x54)), temp_a1, temp_v0 + 0x30);
        temp_v0_3 = MEM_W(0x2dc, MEM_W(0x30, arg0));
        frame.call(func_8001A0C8, S32(frame.local(0x38)), temp_v0_3 + 0x30, temp_v0_3 + 0x40);
        frame.call(func_8001A0C8, S32(frame.local(0x44)), MEM_W(0, frame.local(0x24)), arg0 + 0x24);
        temp_f0 = frame.call_float(wdc_length3, S32(frame.local(0x54)));
        if (temp_f0 != 0.0f) {
            frame.call(func_8001A100, S32(frame.local(0x54)), std::bit_cast<int32_t>(temp_f0));
        }
        result1 = frame.call_float(func_8001A090, S32(frame.local(0x44)), S32(frame.local(0x54)));
        store_float(rdram, frame.local(0x34), 0, -result1 / load_float(rdram, D_800B75F0));
        result2 = frame.call_float(func_8001A090, S32(frame.local(0x38)), S32(frame.local(0x54)));
        temp_f12 = result2 / load_float(rdram, D_800B75F0);
        if (temp_f12 != 0.0f || load_float(rdram, frame.local(0x34)) != 0.0f) {
            var_f2 = (temp_f12 * load_float(rdram, D_8009A9D4) + 1.0f) / (1.0f - load_float(rdram, frame.local(0x34)) * load_float(rdram, D_8009A9D4));
            if (var_f2 > 3.0f) {
                var_f2 = 3.0f;
            } else if (var_f2 < 0.1875f) {
                var_f2 = 0.1875f;
            }
            temp_t3 = U32(MEM_W(0xc, arg0));
            var_f6 = float(temp_t3);
            if (S32(temp_t3) < 0) {
                var_f6 += 4294967296.0f;
            }
            MEM_W(0x10, arg0) = wdc::guest::to_unsigned(var_f6 * var_f2);
        } else {
            MEM_W(0x10, arg0) = U32(MEM_W(0xc, arg0));
        }
        temp_v0_4 = U32(MEM_W(0x10, arg0));
        if (temp_v0_4 < 0x6000U) {
            MEM_W(0x10, arg0) = 0x6000U;
            return;
        }
        var_t8 = 0x60000;
        if (temp_v0_4 >= 0x60001U) {
block_24:;
            MEM_W(0x10, arg0) = var_t8;
        }
    }
}

extern "C" void func_8001F578(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_v0 = S32(D_800B2200);
    int32_t var_s1 = S32(D_800B2280);
    int32_t var_s0 = 0;
    MEM_W(0, D_800927A4) = MEM_W(0, S32(D_80099970)) * 7;
    MEM_W(0, D_8009297C) = MEM_W(4, S32(D_80099970)) * 7;
    do {
        var_v0 += 8;
        MEM_W(-8, var_v0) = 0;
        MEM_H(-4, var_v0) = 0;
    } while (U32(var_v0) < U32(S32(D_800B2280)));
    do {
        frame.call(func_8001E6D0, var_s1, int16_t(var_s0 + 6));
        ++var_s0;
        var_s1 += 0x38;
    } while (var_s0 < 4);
    int32_t var_s1_2 = S32(D_800B2360);
    int32_t var_s0_2 = 0;
    do {
        frame.call(func_8001E6D0, var_s1_2, int16_t(var_s0_2));
        ++var_s0_2;
        var_s1_2 += 0x38;
    } while (var_s0_2 < 4);
    int32_t var_v0_2 = S32(D_800BA7F0);
    do {
        var_v0_2 += 0x18A0;
        MEM_H(-0xe9c, var_v0_2) = -1;
        MEM_H(-0xe9a, var_v0_2) = -1;
        store_float(rdram, var_v0_2, -0xe98, -1.0f);
        MEM_H(-0xe94, var_v0_2) = 1;
        MEM_H(-0xe92, var_v0_2) = 0;
        MEM_H(-0xe90, var_v0_2) = -1;
        MEM_H(-0xe8e, var_v0_2) = 0;
    } while (U32(var_v0_2) < U32(S32(D_800C6CF0)));
    int32_t var_v0_3 = S32(D_800B20D0);
    do {
        var_v0_3 += 0x30;
        MEM_H(-0x20, var_v0_3) = -1;
        MEM_W(-0x24, var_v0_3) = 0;
        MEM_H(-0x14, var_v0_3) = -1;
        MEM_W(-0x18, var_v0_3) = 0;
        MEM_H(-8, var_v0_3) = -1;
        MEM_W(-0xc, var_v0_3) = 0;
        MEM_H(-0x2c, var_v0_3) = -1;
        MEM_W(-0x30, var_v0_3) = 0;
    } while (var_v0_3 != S32(D_800B2190));
    MEM_B(0, D_8007E83C) = 0;
    MEM_B(0, D_8007E840) = 0;
    MEM_B(0, D_8007E844) = 0;
    MEM_B(0, D_8007E848) = 0;
    MEM_B(0, D_8007E84C) = 0;
    MEM_B(0, D_8007E834) = 0;
    MEM_H(0, D_8007E868) = -1;
    frame.call(func_80021784);
}

extern "C" void func_8001F714(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_H(0, D_8007E858) != 0) {
        if (MEM_W(0, D_8007DFA0) != 0 || MEM_W(0, D_8007D794) != 0) {
            if (MEM_BU(0, D_8007E840) != 0) {
                MEM_B(0, D_8007E840) = 0;
                MEM_B(0, D_8007E83C) = 1;
            } else if (MEM_BU(0, D_8007E83C) == 0) {
                MEM_B(0, D_8007E840) = 1;
            }
        } else {
            MEM_B(0, D_8007E83C) = 0;
            MEM_B(0, D_8007E840) = 0;
        }
        int32_t var_s1 = S32(D_800B2280);
        int32_t var_s0 = 0;
        if (MEM_BU(0, D_8007E850) > 0) {
            do {
                frame.call(func_8001EE64, var_s1);
                ++var_s0;
                var_s1 += 0x38;
            } while (var_s0 < MEM_BU(0, D_8007E850));
        }
    }
}

extern "C" void func_8001F878(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t temp_v0 = S32(D_800B20D0) + int16_t(arg0) * 0xC;
    MEM_H(4, temp_v0) = int16_t(arg1);
    MEM_H(6, temp_v0) = int16_t(arg2 & 0xFFFF);
    MEM_W(8, temp_v0) = arg3;
    MEM_W(0, temp_v0) = arg4;
    if (arg4 == MEM_W(0x2e0, MEM_W(0, D_8007E570))) {
        MEM_H(8, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = 2;
    } else {
        MEM_H(8, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = 1;
    }
    if (int16_t(arg5) != 0) {
        const int32_t temp_v0_2 = MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14;
        MEM_H(8, temp_v0_2) += 2;
    }
    MEM_W(0, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = S32(D_800B20D0) + int16_t(arg0) * 0xC;
    MEM_W(4, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = MEM_W(0, D_8007E570);
    ++MEM_B(0, D_8007E834);
}

extern "C" void func_8001FB24(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_v1 = 0, temp_v0 = 0, temp_t8 = 0;
    var_v1 = S32(D_800B2200);
    if (MEM_HU(6, arg0) == 0) {
        ctx->r2 = 1;
        return;
    }
loop_3:;
    temp_v0 = MEM_W(0, var_v1);
    if (arg0 == temp_v0) {
        temp_t8 = MEM_HU(4, var_v1) + 1;
        MEM_H(4, var_v1) = temp_t8;
        if ((temp_t8 & 0xFFFF) >= MEM_HU(6, arg0)) {
            MEM_H(4, var_v1) = 0U;
            ctx->r2 = 1;
            return;
        }
        ctx->r2 = 0;
        return;
    }
    if (temp_v0 == 0) {
        MEM_W(0, var_v1) = arg0;
        ctx->r2 = 0;
        return;
    }
    var_v1 += 8;
    if (var_v1 == S32(D_800B2280)) {
        ctx->r2 = 0;
        return;
    }
    goto loop_3;
}

extern "C" void func_8001FBB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_BU(0, D_8007E834) < 0x20 && S32(frame.call(func_8001FB24, arg0)) != 0) {
        MEM_H(8, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = 0;
        MEM_W(0, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = arg0;
        MEM_W(4, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = MEM_W(0, D_8007E570);
        ++MEM_B(0, D_8007E834);
    }
}
