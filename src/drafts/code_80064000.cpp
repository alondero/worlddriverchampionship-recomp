#include "drafts.h"

extern "C" void func_80064044(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x80);
    int32_t var_s3 = 0xC0;
    if (MEM_W(0x3fc, arg0 + MEM_W(0x418, arg0) * 4) != 0) {
        MEM_B(0x4d3, arg0) = 1;
        return;
    }
    MEM_W(0, S32(frame.local(0x64))) = MEM_W(0, S32(D_80099A98));
    MEM_W(8, S32(frame.local(0x64))) = MEM_W(8, S32(D_80099A98));
    MEM_W(4, S32(frame.local(0x64))) = MEM_W(4, S32(D_80099A98));
    MEM_B(0xc, S32(frame.local(0x64))) = MEM_BU(0xc, S32(D_80099A98));
    frame.call(func_8006F63C, D_800A0B64, 0x2C);
    int32_t var_s0 = 0;
    do {
        frame.call(func_80019EC4, D_800999B8, MEM_W(0x34, S32(D_800DF980)) + var_s3, 0x2C);
        var_s3 += 0x2C;
        float var_f10 = float(MEM_BU(0x28, S32(D_800999B8)));
        if (MEM_BU(0x28, S32(D_800999B8)) < 0) {
            var_f10 += 4294967296.0f;
        }
        float var_f10_2 = float(MEM_BU(0x29, S32(D_800999B8)));
        const float temp_f20 = float(MEM_H(0x24, S32(D_800999B8))) + var_f10 / 100.0f;
        if (MEM_BU(0x29, S32(D_800999B8)) < 0) {
            var_f10_2 += 4294967296.0f;
        }
        const float temp_f22 = float(MEM_H(0x26, S32(D_800999B8))) + var_f10_2 / 100.0f;
        const int32_t result1 = frame.call(func_800673FC, D_80097D00, var_s0);
        frame.call(func_8005706C, result1, temp_f20);
        const int32_t result2 = frame.call(func_800673FC, D_80097D00, var_s0);
        frame.call(func_800570C0, result2, D_800999B8);
        const int32_t result3 = frame.call(func_800673FC, D_80097D00, var_s0);
        frame.call(func_80057124, result3, temp_f22);
        const int32_t result4 = frame.call(func_800673FC, D_80097D00, var_s0);
        frame.call(func_80057178, result4, D_800999C4);
        const int32_t result5 = frame.call(func_800673FC, D_80097D00, var_s0);
        frame.call(func_800571DC, result5, MEM_BU(0x2a, S32(D_800999B8)));
        const int32_t result6 = frame.call(func_800673FC, D_80097D00, var_s0);
        frame.call(func_80057230, result6, D_800999D0);
        ++var_s0;
    } while (var_s0 != 0x3A);
    frame.call(func_8006F63C, D_800A0B7C, var_s3 - 0xC0);
}

extern "C" void func_80064274(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80019EC4, D_800999E4, MEM_W(0, D_800DF9B4) + 0xAD0, 0x10);
    int32_t var_s1 = MEM_W(0, D_800999E8);
    int32_t var_s0 = 0x10;
    do {
        if (var_s1 & 1) {
            const int32_t result1 = frame.call(func_800673D0, D_80097D00, var_s0);
            frame.call(func_800565F8, result1, 1);
        }
        var_s0 -= 1;
        var_s1 = var_s1 >> 1;
    } while (var_s0 >= 0);
    int32_t var_s1_2 = MEM_W(0, D_800999E4);
    int32_t var_s0_2 = 0x11;
    do {
        if (var_s1_2 & 1) {
            const int32_t result2 = frame.call(func_800673D0, D_80097D00, var_s0_2 + 0x11);
            frame.call(func_800565F8, result2, 1);
        }
        var_s0_2 -= 1;
        var_s1_2 = var_s1_2 >> 1;
    } while (var_s0_2 >= 0);
    int32_t var_s1_3 = MEM_W(0, D_800999EC);
    int32_t var_s0_3 = 0x1D;
    do {
        if (var_s1_3 & 1) {
            const int32_t result3 = frame.call(func_800673FC, D_80097D00, var_s0_3);
            frame.call(func_8005700C, result3, 1);
        }
        var_s0_3 -= 1;
        var_s1_3 = var_s1_3 >> 1;
    } while (var_s0_3 >= 0);
    int32_t var_s1_4 = MEM_W(0, D_800999F0);
    int32_t var_s0_4 = 0x1B;
    do {
        if (var_s1_4 & 1) {
            const int32_t result4 = frame.call(func_800673FC, D_80097D00, var_s0_4 + 0x1E);
            frame.call(func_8005700C, result4, 1);
        }
        var_s0_4 -= 1;
        var_s1_4 = var_s1_4 >> 1;
    } while (var_s0_4 >= 0);
    frame.call(func_80066B70, D_80097D00);
    frame.call(func_8006F63C, D_800A0B9C, 0x10);
    MEM_B(0x4d3, arg0) = 1;
}

extern "C" void func_800643DC(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80019EC4, D_80099970, MEM_W(0, D_800DF9B4) + 0xAB8, 0x18);
    frame.call(func_8006F63C, D_800A0BC4, 0x18);
}

extern "C" void func_80064424(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x3fc, arg0 + MEM_W(0x418, arg0) * 4) != 0) {
        MEM_B(0x4d3, arg0) = 1;
        return;
    }
    frame.call(func_80019EC4, D_80099988, MEM_W(0, D_800DF9B4) + (MEM_W(0x42c, arg0) << 6), 0x30);
    frame.call(func_80065D30, D_80097D00);
    MEM_B(0x4d3, arg0) = 1;
}

extern "C" void func_800644A0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x50);
    arg0 = 0;
    int32_t var_s3 = 0xC0;
    int32_t var_s0 = 0;
    do {
        const int32_t result1 = frame.call(func_800673FC, D_80097D00, var_s0);
        const float temp_f20 = frame.call_float(func_80057048, result1);
        const int32_t result2 = frame.call(func_800673FC, D_80097D00, var_s0);
        const float temp_f22 = frame.call_float(func_80057100, result2);
        const int32_t result3 = frame.call(func_800673FC, D_80097D00, var_s0);
        const int32_t result4 = frame.call(func_80057098, result3);
        frame.call(func_80051DD0, D_800999B8, result4);
        const int32_t result5 = frame.call(func_800673FC, D_80097D00, var_s0);
        const int32_t result6 = frame.call(func_80057150, result5);
        frame.call(func_80051DD0, D_800999C4, result6);
        const int32_t result7 = frame.call(func_800673FC, D_80097D00, var_s0);
        const int32_t result8 = frame.call(func_80057208, result7);
        frame.call(func_80051DD0, D_800999D0, result8);
        const int32_t temp_f4 = TRUNC_W_S(temp_f20);
        const int32_t temp_f6 = TRUNC_W_S(temp_f22);
        MEM_H(0x24, S32(D_800999B8)) = int16_t(temp_f4);
        MEM_H(0x26, S32(D_800999B8)) = int16_t(temp_f6);
        MEM_B(0x28, S32(D_800999B8)) = int8_t(wdc::guest::to_unsigned((temp_f20 - float(int16_t(temp_f4))) * 100.0f));
        MEM_B(0x29, S32(D_800999B8)) = int8_t(wdc::guest::to_unsigned((temp_f22 - float(int16_t(temp_f6))) * 100.0f));
        const int32_t result9 = frame.call(func_800673FC, D_80097D00, var_s0);
        const float result10 = frame.call_float(func_800571B8, result9);
        MEM_B(0x2a, S32(D_800999B8)) = int8_t(wdc::guest::to_unsigned(result10));
        frame.call(func_80019EC4, MEM_W(0x34, D_800DF980) + var_s3, D_800999B8, 0x2C);
        var_s3 += 0x2C;
        ++var_s0;
    } while (var_s0 != 0x3A);
    frame.call(func_8006F63C, D_800A0BE4, var_s3 - 0xC0);
}

extern "C" void func_80064800(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    arg0 = 0;
    int32_t var_s1 = 0;
    int32_t var_s0 = 0;
    do {
        var_s1 *= 2;
        const int32_t result1 = frame.call(func_800673D0, D_80097D00, var_s0);
        const int32_t temp_v0 = frame.call(func_800565EC, result1);
        ++var_s0;
        if (temp_v0 != 0) {
            var_s1 |= 1;
        }
    } while (var_s0 < 0x11);
    MEM_W(0, D_800999E8) = var_s1;
    int32_t var_s1_2 = 0;
    int32_t var_s0_2 = 0;
    do {
        var_s1_2 *= 2;
        const int32_t result2 = frame.call(func_800673D0, D_80097D00, var_s0_2 + 0x11);
        const int32_t temp_v0_2 = frame.call(func_800565EC, result2);
        ++var_s0_2;
        if (temp_v0_2 != 0) {
            var_s1_2 |= 1;
        }
    } while (var_s0_2 < 0x12);
    MEM_W(0, D_800999E4) = var_s1_2;
    int32_t var_s2 = 0;
    int32_t var_s0_3 = 0;
    do {
        var_s2 *= 2;
        const int32_t result3 = frame.call(func_800673FC, D_80097D00, var_s0_3);
        const int32_t temp_v0_3 = frame.call(func_80057000, result3);
        ++var_s0_3;
        if (temp_v0_3 != 0) {
            var_s2 |= 1;
        }
    } while (var_s0_3 < 0x1E);
    MEM_W(0, D_800999EC) = var_s2;
    int32_t var_s2_2 = 0;
    int32_t var_s0_4 = 0;
    do {
        var_s2_2 *= 2;
        const int32_t result4 = frame.call(func_800673FC, D_80097D00, var_s0_4 + 0x1E);
        const int32_t temp_v0_4 = frame.call(func_80057000, result4);
        ++var_s0_4;
        if (temp_v0_4 != 0) {
            var_s2_2 |= 1;
        }
    } while (var_s0_4 != 0x1C);
    const int32_t temp_a0 = MEM_W(0, D_800DF9B4);
    MEM_W(0, D_800999F0) = var_s2_2;
    frame.call(func_80019EC4, temp_a0 + 0xAD0, D_800999E4, 0x10);
}

extern "C" void func_8006497C(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80019EC4, MEM_W(0, D_800DF9B4) + 0xAB8, D_80099970, 0x18);
    frame.call(func_8006F63C, D_800A0C18, 0x18);
}

extern "C" void func_800649C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    frame.call(func_800644A0);
    frame.call(func_8006497C);
    frame.call(func_80064800);
    MEM_W(0, frame.local(0x44)) = MEM_W(0x42c, arg0) << 6;
    const int32_t result1 = frame.call(func_800665DC, D_80097D00);
    const int32_t result2 = frame.call(func_80056D24, result1);
    frame.call(func_80051DD0, D_80099988, result2);
    const int32_t result3 = frame.call(func_800665DC, D_80097D00);
    MEM_W(0xc, S32(D_80099988)) = frame.call(func_80056D7C, result3);
    MEM_W(0, frame.local(0x40)) = 0;
    MEM_W(0, frame.local(0x3C)) = 0;
    frame.call(func_80066E8C, D_80097D00, S32(frame.local(0x40)), S32(frame.local(0x3C)));
    const int32_t temp_t0 = MEM_W(0, frame.local(0x3C));
    MEM_W(0x10, S32(D_80099988)) = MEM_W(0, frame.local(0x40));
    MEM_W(0x14, S32(D_80099988)) = temp_t0;
    const int32_t result4 = frame.call(func_80066A04, D_80097D00);
    MEM_B(0x2a, S32(D_80099988)) = frame.call(func_800563F0, result4);
    const int32_t result5 = frame.call(func_80066A04, D_80097D00);
    MEM_B(0x2b, S32(D_80099988)) = frame.call(func_800563D8, result5);
    const int32_t result6 = frame.call(func_800665DC, D_80097D00);
    MEM_H(0x28, S32(D_80099988)) = frame.call(func_80056D30, result6);
    const int32_t result7 = frame.call(func_800665DC, D_80097D00);
    MEM_W(0x18, S32(D_80099988)) = frame.call(func_80056D48, result7);
    const int32_t result8 = frame.call(func_800665DC, D_80097D00);
    MEM_B(0x2c, S32(D_80099988)) = frame.call(func_80056DE0, result8);
    const int32_t result9 = frame.call(func_80066C30, D_80097D00);
    MEM_B(0x2d, S32(D_80099988)) = frame.call(func_80056CA4, result9);
    MEM_B(0x2e, S32(D_80099988)) = int8_t(MEM_W(0, D_80099AF0));
    const int32_t temp_v0 = frame.call(func_800664AC, D_80097D00);
    MEM_B(0x2f, S32(D_80099988)) = temp_v0;
    MEM_B(0x2f, S32(D_80099988)) = uint8_t(temp_v0 * 0x10);
    const int32_t temp_v0_2 = frame.call(func_800664B8, D_80097D00);
    MEM_B(0x2f, S32(D_80099988)) |= temp_v0_2;
    MEM_W(0x24, S32(D_80099988)) = frame.call(func_8006663C, D_80097D00);
    int32_t var_s1 = 0;
    int32_t var_s0 = 0;
    do {
        var_s1 *= 2;
        const int32_t result10 = frame.call(func_800673D0, D_80097D00, var_s0);
        const int32_t temp_v0_3 = frame.call(func_800565E0, result10);
        ++var_s0;
        if (temp_v0_3 != 0) {
            var_s1 |= 1;
        }
    } while (var_s0 < 0x11);
    MEM_W(0x1c, S32(D_80099988)) = var_s1;
    int32_t var_s1_2 = 0;
    int32_t var_s0_2 = 0;
    do {
        var_s1_2 *= 2;
        const int32_t result11 = frame.call(func_800673D0, D_80097D00, var_s0_2 + 0x11);
        const int32_t temp_v0_4 = frame.call(func_800565E0, result11);
        ++var_s0_2;
        if (temp_v0_4 != 0) {
            var_s1_2 |= 1;
        }
    } while (var_s0_2 != 0x12);
    const int32_t temp_t0_2 = MEM_W(0x34, S32(D_800DF980));
    const int32_t temp_t1 = MEM_W(0, frame.local(0x44));
    MEM_W(0x20, S32(D_80099988)) = var_s1_2;
    frame.call(func_80019EC4, temp_t0_2 + temp_t1, D_80099988, 0x30);
    const int32_t result12 = frame.call(func_800665DC, D_80097D00);
    const int32_t temp_v0_5 = frame.call(func_80056D24, result12);
    frame.call(func_8006F63C, D_800A0C4C, (MEM_W(0x42c, arg0) << 6) + MEM_W(0x34, S32(D_800DF980)), temp_v0_5);
}

extern "C" void func_80064C20(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_s0 = 0;
    frame.call(func_80019EC4, MEM_W(0, D_800DF9B4), D_80099B54, 0xA0);
    const int32_t result1 = frame.call(func_800673D0, D_80097D00, MEM_W(8, S32(D_80099B54)));
    const int32_t result2 = frame.call(func_800563BC, result1);
    frame.call(func_8006F63C, D_800A0C6C, result2);
    frame.call(func_8006F63C, D_800A0C88, 0xA0);
    if (MEM_BU(0x4db, arg0) != 0) {
        var_s0 = MEM_W(0, MEM_W(0, D_8007DD04));
        frame.call(func_8006F63C, D_800A0CA0, var_s0);
        frame.call(func_80019EC4, MEM_W(0, D_800DF9B4) + 0xA0, MEM_W(0, D_8007DD04), var_s0);
    } else {
        var_s0 = MEM_W(0, MEM_W(0, D_8007DD00));
        frame.call(func_8006F63C, D_800A0CB4, var_s0);
        frame.call(func_80019EC4, MEM_W(0, D_800DF9B4) + 0xA0, MEM_W(0, D_8007DD00), var_s0);
    }
    frame.call(func_8006F63C, D_800A0CC8, var_s0 + 0xA0);
}

extern "C" void func_80064D38(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80019EC4, D_80099B54, MEM_W(0, D_800DF9B4), 0xA0);
    const int32_t temp_a2 = MEM_W(0xa0, MEM_W(0, D_800DF9B4));
    const int32_t sp1C = 0xA0;
    const int32_t sp18 = temp_a2;
    frame.call(func_80019EC4, MEM_W(0, D_8007DD00), MEM_W(0, D_800DF9B4) + 0xA0, temp_a2);
    frame.call(func_8006F63C, D_800A0CE4, sp18 + 0xA0);
    if (MEM_BU(0x4db, arg0) != 0) {
        frame.call(func_80068774, D_80097D00, 0);
    } else {
        frame.call(func_80068FD8, D_80097D00);
    }
    MEM_B(0x4d3, arg0) = 1;
}

extern "C" void func_80064DE8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x38);
    int32_t sp34 = 0, sp30 = 0, sp2C = 0, sp24 = 0, var_s0 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, temp_a0_4 = 0;
    temp_a0 = arg0 + 0x268;
    sp34 = temp_a0;
    frame.call(func_80050BDC, temp_a0, 0xB, D_800A0D08, 0);
    temp_a0_2 = arg0 + 0x2A0;
    sp30 = temp_a0_2;
    frame.call(func_80050BDC, temp_a0_2, 0xC, D_800A0D0C, 0);
    temp_a0_3 = arg0 + 0x2D8;
    sp2C = temp_a0_3;
    frame.call(func_80050BDC, temp_a0_3, 0xD, D_800A0D10, 0);
    switch (arg1) {
    case 4:
        var_s0 = arg1 * 4 + S32(D_800999F4);
        frame.call(func_80050BDC, sp34, 0x10, MEM_W(4, var_s0), 0);
        frame.call(func_80050BDC, sp30, 0x11, MEM_W(8, var_s0), 0);
        frame.call(func_80050BDC, sp2C, 0x12, MEM_W(0xc, var_s0), 0);
        break;
    case 9:
    case 12:
    case 15:
    case 18:
        var_s0 = arg1 * 4 + S32(D_800999F4);
        frame.call(func_80050BDC, sp34, 0x10, MEM_W(4, var_s0), 0);
        frame.call(func_80050BDC, sp30, 0x11, MEM_W(8, var_s0), 0);
        break;
    case 2:
    case 21:
        var_s0 = arg1 * 4 + S32(D_800999F4);
        frame.call(func_80050BDC, sp34, 0x10, MEM_W(4, var_s0), 0);
        break;
    default:
        var_s0 = arg1 * 4 + S32(D_800999F4);
        break;
    }
    temp_a0_4 = arg0 + 0x230;
    sp24 = temp_a0_4;
    frame.call(func_80050BDC, temp_a0_4, 0xF, MEM_W(0, var_s0), 0);
    frame.call(func_80051010, temp_a0_4, 1);
    frame.call(func_80051010, sp34, 1);
    frame.call(func_80051010, sp30, 1);
    frame.call(func_80051010, sp2C, 1);
    MEM_B(0x4d9, arg0) = 1;
}

extern "C" void func_80064FBC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x48);
    const int32_t temp_t6 = arg1 & 0xFF;
    copy_words(rdram, S32(frame.local(0x4)), S32(D_80099AA8), 0x40);
    MEM_H(0x40, S32(frame.local(0x4))) = MEM_HU(0x40, S32(D_80099AA8));
    if (temp_t6 < 0x42) {
        ctx->r2 = MEM_BU(0, S32(frame.local(0x4)) + temp_t6);
        return;
    }
    ctx->r2 = 0x2A;
}

extern "C" void func_80065040(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8006F63C, D_800A0ED0, 0xA0);
    MEM_W(0x284, arg0) = 0;
    MEM_B(0xfdc, arg0) = 1;
    MEM_B(0xfdd, arg0) = 0;
    MEM_B(0x1075, arg0) = 0;
    MEM_B(0x1074, arg0) = 0;
    MEM_W(0x1068, arg0) = 0;
    MEM_W(0x106c, arg0) = 6;
    MEM_B(0x1039, arg0) = 0;
    MEM_B(0x103a, arg0) = 0;
    MEM_W(0x105c, arg0) = 1;
    MEM_W(0x1060, arg0) = 0;
    MEM_B(0x10fc, arg0) = 0;
    MEM_B(0x1076, arg0) = 0;
    MEM_B(0x10fd, arg0) = 0;
    MEM_B(0x10fe, arg0) = 0;
    MEM_B(0x10ff, arg0) = 0;
    MEM_B(0x1100, arg0) = 0;
    MEM_B(0x1101, arg0) = 0;
    MEM_B(0x1065, arg0) = 0;
    MEM_B(0x1064, arg0) = 0;
    frame.call(func_800682F8, arg0);
    int32_t var_v1 = 0;
    int32_t var_v0 = arg0;
    int32_t var_a0 = arg0;
    do {
        MEM_W(0x107c, var_v0) = 0;
        MEM_W(0x1080, var_v0) = 0;
        MEM_W(0x10bc, var_a0) = var_v1;
        MEM_W(0x1088, var_v0) = 0;
        MEM_W(0x1084, var_v0) = 0;
        MEM_W(0x10c0, var_a0) = var_v1 + 1;
        MEM_W(0x1090, var_v0) = 0;
        MEM_W(0x108c, var_v0) = 0;
        MEM_W(0x10c4, var_a0) = var_v1 + 2;
        const int32_t temp_t1 = var_v1 + 3;
        var_v1 += 4;
        MEM_W(0x1098, var_v0) = 0;
        MEM_W(0x1094, var_v0) = 0;
        MEM_W(0x10c8, var_a0) = temp_t1;
        var_v0 += 0x20;
        var_a0 += 0x10;
    } while (var_v1 != 8);
    frame.call(func_80056CBC, arg0, D_800A0EE8);
    const int32_t temp_a0 = arg0 + 0xB4C;
    int32_t sp24 = temp_a0;
    frame.call(func_80056390, temp_a0, 0, 1);
    frame.call(func_80056390, arg0 + 0xB60, 1, 0);
    frame.call(func_80056390, arg0 + 0xB74, 2, 1);
    frame.call(func_80056390, arg0 + 0xB88, 3, 1);
    frame.call(func_80056390, arg0 + 0xB9C, 4, 0);
    frame.call(func_80056390, arg0 + 0xBB0, 5, 0);
    frame.call(func_80056390, arg0 + 0xBC4, 6, 1);
    frame.call(func_80056390, arg0 + 0xBD8, 7, 0);
    frame.call(func_80056390, arg0 + 0xBEC, 8, 0);
    frame.call(func_80056390, arg0 + 0xC00, 9, 1);
    frame.call(func_80056390, arg0 + 0xC14, 0xA, 0);
    frame.call(func_80056390, arg0 + 0xC28, 0xB, 0);
    frame.call(func_80056390, arg0 + 0xC3C, 0xC, 0);
    frame.call(func_80056390, arg0 + 0xC50, 0xD, 0);
    frame.call(func_80056390, arg0 + 0xC64, 0xE, 1);
    frame.call(func_80056390, arg0 + 0xC78, 0xF, 0);
    frame.call(func_80056390, arg0 + 0xC8C, 0x10, 0);
    frame.call(func_80056390, arg0 + 0xCA0, 0x11, 0);
    frame.call(func_80056390, arg0 + 0xCB4, 0x12, 0);
    frame.call(func_80056390, arg0 + 0xCC8, 0x13, 0);
    frame.call(func_80056390, arg0 + 0xCDC, 0x14, 0);
    frame.call(func_80056390, arg0 + 0xCF0, 0x15, 0);
    frame.call(func_80056390, arg0 + 0xD04, 0x16, 0);
    frame.call(func_80056390, arg0 + 0xD18, 0x17, 0);
    frame.call(func_80056390, arg0 + 0xD2C, 0x18, 0);
    frame.call(func_80056390, arg0 + 0xD40, 0x19, 0);
    frame.call(func_80056390, arg0 + 0xD54, 0x1A, 0);
    frame.call(func_80056390, arg0 + 0xD68, 0x1B, 0);
    frame.call(func_80056390, arg0 + 0xD7C, 0x1C, 0);
    frame.call(func_80056390, arg0 + 0xD90, 0x1D, 0);
    frame.call(func_80056390, arg0 + 0xDA4, 0x1E, 0);
    frame.call(func_80056390, arg0 + 0xDB8, 0x1F, 0);
    frame.call(func_80056390, arg0 + 0xDCC, 0x20, 0);
    frame.call(func_80056390, arg0 + 0xDE0, 0x21, 0);
    frame.call(func_80056390, arg0 + 0xDF4, 0x22, 0);
    frame.call(func_80056680, arg0 + 0x2C, 0, sp24, 1);
    frame.call(func_80056680, arg0 + 0x54, 1, sp24, 1);
    frame.call(func_80056680, arg0 + 0x7C, 2, sp24, 0);
    frame.call(func_80056680, arg0 + 0xA4, 3, sp24, 0);
    frame.call(func_80056680, arg0 + 0xCC, 4, sp24, 0);
    frame.call(func_80056680, arg0 + 0xF4, 5, sp24, 0);
    frame.call(func_80056680, arg0 + 0x11C, 6, sp24, 0);
    frame.call(func_80056680, arg0 + 0x144, 7, sp24, 0);
    frame.call(func_80056680, arg0 + 0x16C, 8, sp24, 0);
    frame.call(func_80056680, arg0 + 0x194, 9, sp24, 0);
    frame.call(func_80056680, arg0 + 0x1BC, 0xA, sp24, 0);
    frame.call(func_80056680, arg0 + 0x1E4, 0xB, sp24, 0);
    frame.call(func_80056680, arg0 + 0x20C, 0xC, sp24, 0);
    frame.call(func_80056680, arg0 + 0x234, 0xD, sp24, 0);
    frame.call(func_80056680, arg0 + 0x25C, 0xE, sp24, 0);
    const int32_t temp_a0_2 = arg0 + 0xE08;
    sp24 = temp_a0_2;
    frame.call(func_80056F20, temp_a0_2, 0);
    frame.call(func_80056F20, arg0 + 0xE10, 1);
    frame.call(func_80056F20, arg0 + 0xE18, 2);
    frame.call(func_80056F20, arg0 + 0xE20, 3);
    frame.call(func_80056F20, arg0 + 0xE28, 4);
    frame.call(func_80056F20, arg0 + 0xE30, 5);
    frame.call(func_80056F20, arg0 + 0xE38, 6);
    frame.call(func_80056F20, arg0 + 0xE40, 7);
    frame.call(func_80056F20, arg0 + 0xE48, 8);
    frame.call(func_80056F20, arg0 + 0xE50, 9);
    frame.call(func_80056F20, arg0 + 0xE58, 0xA);
    frame.call(func_80056F20, arg0 + 0xE60, 0xB);
    frame.call(func_80056F20, arg0 + 0xE68, 0xC);
    frame.call(func_80056F20, arg0 + 0xE70, 0xD);
    frame.call(func_80056F20, arg0 + 0xE78, 0xE);
    frame.call(func_80056F20, arg0 + 0xE80, 0xF);
    frame.call(func_80056F20, arg0 + 0xE88, 0x10);
    frame.call(func_80056F20, arg0 + 0xE90, 0x11);
    frame.call(func_80056F20, arg0 + 0xE98, 0x12);
    frame.call(func_80056F20, arg0 + 0xEA0, 0x13);
    frame.call(func_80056F20, arg0 + 0xEA8, 0x14);
    frame.call(func_80056F20, arg0 + 0xEB0, 0x15);
    frame.call(func_80056F20, arg0 + 0xEB8, 0x16);
    frame.call(func_80056F20, arg0 + 0xEC0, 0x17);
    frame.call(func_80056F20, arg0 + 0xEC8, 0x18);
    frame.call(func_80056F20, arg0 + 0xED0, 0x19);
    frame.call(func_80056F20, arg0 + 0xED8, 0x1A);
    frame.call(func_80056F20, arg0 + 0xEE0, 0x1B);
    frame.call(func_80056F20, arg0 + 0xEE8, 0x1C);
    frame.call(func_80056F20, arg0 + 0xEF0, 0x1D);
    frame.call(func_80056F20, arg0 + 0xEF8, 0x1E);
    frame.call(func_80056F20, arg0 + 0xF00, 0x1F);
    frame.call(func_80056F20, arg0 + 0xF08, 0x20);
    frame.call(func_80056F20, arg0 + 0xF10, 0x21);
    frame.call(func_80056F20, arg0 + 0xF18, 0x22);
    frame.call(func_80056F20, arg0 + 0xF20, 0x23);
    frame.call(func_80056F20, arg0 + 0xF28, 0x24);
    frame.call(func_80056F20, arg0 + 0xF30, 0x25);
    frame.call(func_80056F20, arg0 + 0xF38, 0x26);
    frame.call(func_80056F20, arg0 + 0xF40, 0x27);
    frame.call(func_80056F20, arg0 + 0xF48, 0x28);
    frame.call(func_80056F20, arg0 + 0xF50, 0x29);
    frame.call(func_80056F20, arg0 + 0xF58, 0x2A);
    frame.call(func_80056F20, arg0 + 0xF60, 0x2B);
    frame.call(func_80056F20, arg0 + 0xF68, 0x2C);
    frame.call(func_80056F20, arg0 + 0xF70, 0x2D);
    frame.call(func_80056F20, arg0 + 0xF78, 0x2E);
    frame.call(func_80056F20, arg0 + 0xF80, 0x2F);
    frame.call(func_80056F20, arg0 + 0xF88, 0x30);
    frame.call(func_80056F20, arg0 + 0xF90, 0x31);
    frame.call(func_80056F20, arg0 + 0xF98, 0x32);
    frame.call(func_80056F20, arg0 + 0xFA0, 0x33);
    frame.call(func_80056F20, arg0 + 0xFA8, 0x34);
    frame.call(func_80056F20, arg0 + 0xFB0, 0x35);
    frame.call(func_80056F20, arg0 + 0xFB8, 0x36);
    frame.call(func_80056F20, arg0 + 0xFC0, 0x37);
    frame.call(func_80056F20, arg0 + 0xFC8, 0x38);
    frame.call(func_80056F20, arg0 + 0xFD0, 0x39);
    frame.call(func_80057294, arg0 + 0x288, 0, sp24, 1);
    frame.call(func_80057294, arg0 + 0x2F8, 1, sp24, 1);
    frame.call(func_80057294, arg0 + 0x368, 2, sp24, 0);
    frame.call(func_80057294, arg0 + 0x3D8, 3, sp24, 0);
    frame.call(func_80057294, arg0 + 0x448, 4, sp24, 0);
    frame.call(func_80057294, arg0 + 0x4B8, 5, sp24, 0);
    frame.call(func_80057294, arg0 + 0x528, 6, sp24, 0);
    frame.call(func_80057294, arg0 + 0x598, 7, sp24, 0);
    frame.call(func_80057294, arg0 + 0x608, 8, sp24, 0);
    frame.call(func_80057294, arg0 + 0x678, 9, sp24, 0);
    frame.call(func_80057294, arg0 + 0x6E8, 0xA, sp24, 0);
    frame.call(func_80057294, arg0 + 0x758, 0xB, sp24, 0);
    frame.call(func_80057294, arg0 + 0x7C8, 0xC, sp24, 0);
    frame.call(func_80057294, arg0 + 0x838, 0xD, sp24, 0);
    frame.call(func_80057294, arg0 + 0x8A8, 0xE, sp24, 0);
    frame.call(func_80057294, arg0 + 0x918, 0xF, sp24, 0);
    frame.call(func_80057294, arg0 + 0x988, 0x10, sp24, 0);
    frame.call(func_80057294, arg0 + 0x9F8, 0x11, sp24, 0);
    frame.call(func_80057294, arg0 + 0xA68, 0x12, sp24, 0);
    frame.call(func_80057294, arg0 + 0xAD8, 0x13, sp24, 0);
    frame.call(func_80066A34, arg0);
    frame.call(func_80066CB8, arg0);
    const int32_t result1 = frame.call(func_80066C7C, arg0, MEM_W(0x284, arg0));
    MEM_W(0xfd8, arg0) = frame.call(func_80056BC0, result1, 0);
}

extern "C" void func_80065928(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x58);
    int32_t sp24 = 0;
    const int32_t temp_t6 = arg1 & 0xFF;
    MEM_B(0xfdc, arg0) = temp_t6;
    if (temp_t6 != 0) {
        MEM_B(0x103a, arg0) = 0;
        MEM_B(0x103b, arg0) = 0;
        MEM_W(0x105c, arg0) = 1;
        MEM_W(0x1060, arg0) = 0;
        frame.call(func_80056B9C, arg0 + 0x20C, 2);
        MEM_B(0xfdd, arg0) = 0;
        int32_t var_v0 = 0;
        int32_t var_s0 = arg0 + 0x6E8;
        do {
            sp24 = var_v0;
            frame.call(func_80057364, var_s0);
            var_s0 += 0x70;
            var_v0 += 0x70;
        } while (var_v0 < 0x460);
        int32_t var_v0_2 = 0;
        int32_t var_s0_2 = arg0 + 0x288;
        do {
            sp24 = var_v0_2;
            frame.call(func_80057364, var_s0_2);
            var_s0_2 += 0x70;
            var_v0_2 += 0x70;
        } while (var_v0_2 < 0x460);
        int32_t var_v0_3 = 0;
        int32_t var_s0_3 = arg0 + 0x144;
        do {
            sp24 = var_v0_3;
            frame.call(func_800568B4, var_s0_3);
            var_s0_3 += 0x28;
            var_v0_3 += 0x28;
        } while (var_v0_3 < 0x140);
        int32_t var_v0_4 = 0;
        int32_t var_s0_4 = arg0 + 0x2C;
        do {
            sp24 = var_v0_4;
            frame.call(func_800568B4, var_s0_4);
            var_s0_4 += 0x28;
            var_v0_4 += 0x28;
        } while (var_v0_4 != 0x118);
        frame.call(func_80066A34, arg0);
        frame.call(func_8005742C, arg0 + 0x288);
        frame.call(func_8005742C, arg0 + 0x2F8);
    }
    const int32_t result1 = frame.call(func_80056D24, arg0);
    frame.call(func_8006F63C, result1);
    int32_t var_s0_5 = 6;
    const int32_t result2 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result2, D_800A0EEC)) == 0) {
        do {
            const int32_t result3 = frame.call(func_800673FC, arg0, var_s0_5);
            frame.call(func_8005700C, result3, 1);
            ++var_s0_5;
        } while (var_s0_5 != 0xC);
    }
    int32_t var_s0_6 = 0;
    const int32_t result4 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result4, D_800A0EF4)) == 0) {
        do {
            const int32_t result5 = frame.call(func_800673FC, arg0, var_s0_6);
            frame.call(func_8005700C, result5, 1);
            ++var_s0_6;
        } while (var_s0_6 != 6);
    }
    int32_t var_s0_7 = 0x12;
    const int32_t result6 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result6, D_800A0F00)) == 0) {
        do {
            const int32_t result7 = frame.call(func_800673FC, arg0, var_s0_7);
            frame.call(func_8005700C, result7, 1);
            ++var_s0_7;
        } while (var_s0_7 != 0x18);
    }
    int32_t var_s0_8 = 0xC;
    const int32_t result8 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result8, D_800A0F08)) == 0) {
        do {
            const int32_t result9 = frame.call(func_800673FC, arg0, var_s0_8);
            frame.call(func_8005700C, result9, 1);
            ++var_s0_8;
        } while (var_s0_8 != 0x12);
    }
    int32_t var_s0_9 = 0x30;
    const int32_t result10 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result10, D_800A0F10)) == 0) {
        do {
            const int32_t result11 = frame.call(func_800673FC, arg0, var_s0_9);
            frame.call(func_8005700C, result11, 1);
            ++var_s0_9;
        } while (var_s0_9 != 0x36);
    }
    int32_t var_s0_10 = 0x2A;
    const int32_t result12 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result12, D_800A0F18)) == 0) {
        do {
            const int32_t result13 = frame.call(func_800673FC, arg0, var_s0_10);
            frame.call(func_8005700C, result13, 1);
            ++var_s0_10;
        } while (var_s0_10 != 0x30);
    }
    int32_t var_s0_11 = 0x1E;
    const int32_t result14 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result14, D_800A0F24)) == 0) {
        do {
            const int32_t result15 = frame.call(func_800673FC, arg0, var_s0_11);
            frame.call(func_8005700C, result15, 1);
            ++var_s0_11;
        } while (var_s0_11 != 0x24);
    }
    int32_t var_s0_12 = 0x18;
    const int32_t result16 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result16, D_800A0F30)) == 0) {
        do {
            const int32_t result17 = frame.call(func_800673FC, arg0, var_s0_12);
            frame.call(func_8005700C, result17, 1);
            ++var_s0_12;
        } while (var_s0_12 != 0x1E);
    }
    int32_t var_s0_13 = 0x36;
    const int32_t result18 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result18, D_800A0F3C)) == 0) {
        do {
            const int32_t result19 = frame.call(func_800673FC, arg0, var_s0_13);
            frame.call(func_8005700C, result19, 1);
            ++var_s0_13;
        } while (var_s0_13 != 0x3A);
    }
    int32_t var_s0_14 = 0x24;
    const int32_t result20 = frame.call(func_80056D24, arg0);
    if (S32(frame.call(wdc_compare_string, result20, D_800A0F48)) == 0) {
        do {
            const int32_t result21 = frame.call(func_800673FC, arg0, var_s0_14);
            frame.call(func_8005700C, result21, 1);
            ++var_s0_14;
        } while (var_s0_14 != 0x2A);
    }
}

extern "C" void func_80065D30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_800665BC, arg0, D_80099988);
    frame.call(func_80065928, arg0, 1);
    frame.call(func_8006F63C, D_800A0F54);
    const int32_t result1 = frame.call(func_800665DC, arg0);
    frame.call(func_80056D88, result1, MEM_W(0xc, S32(D_80099988)));
    frame.call(func_80066DEC, arg0, MEM_W(0x10, S32(D_80099988)), MEM_W(0x14, S32(D_80099988)));
    const int32_t result2 = frame.call(func_800673D0, arg0, MEM_BU(0x2a, S32(D_80099988)));
    frame.call(func_80066980, arg0, result2);
    const int32_t result3 = frame.call(func_80066A04, arg0);
    frame.call(func_800563E4, result3, MEM_BU(0x2b, S32(D_80099988)));
    const int32_t result4 = frame.call(func_80066A04, arg0);
    const int32_t result5 = frame.call(func_800563FC, result4);
    frame.call(func_80066C70, arg0, result5);
    frame.call(func_80066A1C, arg0, 1);
    const int32_t result6 = frame.call(func_800665DC, arg0);
    frame.call(func_80056D3C, result6, MEM_H(0x28, S32(D_80099988)));
    const int32_t result7 = frame.call(func_800665DC, arg0);
    frame.call(func_80056D54, result7, float(MEM_W(0x18, S32(D_80099988))));
    const int32_t result8 = frame.call(func_80066C30, arg0);
    frame.call(func_80056CB0, result8, MEM_BU(0x2d, S32(D_80099988)));
    int32_t var_s0 = 0x10;
    MEM_W(0, D_80099AF0) = MEM_BU(0x2e, S32(D_80099988));
    MEM_B(0x103b, arg0) = int8_t(MEM_BU(0x2f, S32(D_80099988)) & 0xF);
    const uint32_t temp_t2 = MEM_BU(0x2f, S32(D_80099988)) >> 4;
    MEM_B(0x2f, S32(D_80099988)) = uint8_t(temp_t2);
    MEM_B(0x103a, arg0) = int8_t(temp_t2);
    MEM_W(0x1060, arg0) = MEM_W(0x24, S32(D_80099988));
    int32_t var_s1 = MEM_W(0x1c, S32(D_80099988));
    do {
        const int32_t result9 = frame.call(func_800673D0, arg0, var_s0);
        frame.call(func_800565BC, result9, var_s1 & 1);
        var_s0 -= 1;
        var_s1 = var_s1 >> 1;
    } while (var_s0 >= 0);
    int32_t var_s1_2 = MEM_W(0x20, S32(D_80099988));
    int32_t var_s0_2 = 0x11;
    do {
        const int32_t result10 = frame.call(func_800673D0, arg0, var_s0_2 + 0x11);
        frame.call(func_800565BC, result10, var_s1_2 & 1);
        var_s0_2 -= 1;
        var_s1_2 = var_s1_2 >> 1;
    } while (var_s0_2 >= 0);
    if (S32(frame.call(func_80057624, arg0 + 0x678)) == 0) {
        frame.call(func_8006F63C, D_800A0F68);
        frame.call(func_8005742C, arg0 + 0x6E8);
    }
    if (S32(frame.call(func_80057624, arg0 + 0xAD8)) == 0) {
        frame.call(func_8006F63C, D_800A0F84);
        const int32_t result11 = frame.call(func_800673D0, arg0, 0x22);
        frame.call(func_800565BC, result11, 1);
    }
    frame.call(func_80067008, arg0);
    frame.call(func_80066A34, arg0);
}

extern "C" void func_80065F5C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t result6 = 0, result7 = 0;
    const int32_t result1 = frame.call(func_80056D30, arg0);
    frame.call(func_80056D3C, arg0, result1 + 1);
    int32_t var_a1 = 0;
    int32_t var_v1 = arg0;
    if (MEM_W(0x10bc, arg0) == 0) {
        const int32_t temp_v0 = MEM_W(0x1060, arg0);
        if (temp_v0 < 9) {
            MEM_W(0x1060, arg0) = temp_v0 + 1;
        }
    }
    int32_t var_v0 = 0;
    do {
        var_v0 += 4;
        if (MEM_W(0x10bc, var_v1) == 0) {
            var_a1 = 1;
        }
        var_v1 += 4;
    } while (var_v0 != 0xC);
    if (var_a1 != 0) {
        const int32_t result2 = frame.call(func_80066A04, arg0);
        frame.call(func_8005664C, result2);
    } else {
        const int32_t result3 = frame.call(func_80066A04, arg0);
        frame.call(func_8005666C, result3);
    }
    const int32_t sp24 = frame.call(func_80066C30, arg0);
    const int32_t result4 = frame.call(func_80066C30, arg0);
    const int32_t result5 = frame.call(func_80056CA4, result4);
    frame.call(func_80056CB0, sp24, result5 + 1);
    if ((result6 = frame.call(func_80066D54, arg0), S32(frame.call(func_80057414, result6)) == 9) && MEM_W(0x10bc, arg0) == 0) {
        frame.call(func_8005742C, arg0 + 0x6E8);
        MEM_B(0x1039, arg0) = 1;
        MEM_W(0, D_80099AF0) = 0;
    }
    if ((result7 = frame.call(func_80066D54, arg0), S32(frame.call(func_80057414, result7)) == 0) && MEM_W(0, D_80092368) == 0x21 && MEM_W(0x10bc, arg0) == 0) {
        frame.call(func_80056B9C, arg0 + 0x20C, 3);
    }
    frame.call(func_80067008, arg0);
    frame.call(func_80066A34, arg0);
    frame.call(func_800660CC, arg0);
}

extern "C" void func_800660CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80067830, arg0);
    const int32_t result1 = frame.call(func_80066C30, arg0);
    frame.call(func_80056C8C, result1, 1);
    frame.call(func_80056D54, arg0, load_float(rdram, D_8007E128));
    frame.call(func_8006F63C, D_800A0FB8);
    const int32_t result2 = frame.call(func_80066D54, arg0);
    const int32_t result3 = frame.call(func_800574CC, result2);
    frame.call(func_8005700C, result3, 1);
    const int32_t result4 = frame.call(func_80066D54, arg0);
    frame.call(func_800574E4, result4);
}

extern "C" void func_8006616C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0x10bc, arg0) = 7;
    frame.call(func_80066A34, arg0);
}

extern "C" void func_80066190(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_80099BBC) = MEM_W(0, D_800923C8);
    frame.call(func_8006794C, arg0);
    frame.call(func_80056D54, arg0, load_float(rdram, D_8007E128));
}

extern "C" void func_800661D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F63C, D_800A0FDC, arg0);
    if (MEM_BU(0x1076, arg0) == 0) {
        if (MEM_BU(0x1075, arg0) == 0 || load_float(rdram, S32(D_8007E0B0), 0x78) < load_float(rdram, S32(D_8007E0B0), 0x104)) {
            MEM_B(0x1074, arg0) = 1;
            frame.call(func_800686C0, arg0);
        }
        frame.call(func_8006F63C, D_800A0FF4);
    }
}

extern "C" void func_80066254(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x68, S32(D_80099B54)) = MEM_W(0x68, S32(D_80092360));
    MEM_W(0x6c, S32(D_80099B54)) = MEM_W(0x6c, S32(D_80092360));
    MEM_B(0x1065, arg0) = 1;
    if (MEM_W(0x80, S32(D_8007E0B0)) < MEM_W(0x10c, S32(D_8007E0B0))) {
        ++MEM_W(0x104c, arg0);
    } else {
        ++MEM_W(0x1050, arg0);
    }
    if (MEM_W(0x104c, arg0) >= 0x3E8) {
        MEM_W(0x104c, arg0) = 0x3E7;
    }
    if (MEM_W(0x1050, arg0) >= 0x3E8) {
        MEM_W(0x1050, arg0) = 0x3E7;
    }
}

extern "C" void func_800662EC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t result1 = 0, result2 = 0, var_s0 = 0;
    MEM_W(0, D_80099BBC) = MEM_W(0x68, S32(D_80092360));
    MEM_B(0x1065, arg0) = 1;
    if (MEM_W(0, D_8007E130) == 0) {
        var_s0 = 0;
        switch (MEM_W(0x80, S32(D_80092360))) {
        case 2:
            var_s0 = MEM_H(0, S32(D_800962C0) + MEM_W(8, S32(D_80092360)) * 0x12);
            break;
        case 3:
            var_s0 = MEM_H(0, S32(D_800962C4) + MEM_W(8, S32(D_80092360)) * 0x12);
            break;
        case 4:
            var_s0 = MEM_H(0, S32(D_800962C8) + MEM_W(8, S32(D_80092360)) * 0x12);
            break;
        case 5:
            var_s0 = MEM_H(0, S32(D_800962CC) + MEM_W(8, S32(D_80092360)) * 0x12);
            break;
        }
        frame.call(func_8006F63C, D_800A100C, var_s0);
        if (var_s0 < 0) {
            result1 = frame.call(func_800673D0, arg0, -var_s0);
            frame.call(func_800565F8, result1, 1);
            frame.call(func_80066B70, arg0);
        }
        if (var_s0 > 0) {
            result2 = frame.call(func_800673FC, arg0, var_s0);
            frame.call(func_8005700C, result2, 1);
        }
    }
}

extern "C" void func_80066440(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(0x1074, arg0) = 0;
    MEM_B(0x1076, arg0) = 0;
    const int32_t result1 = frame.call(func_800673D0, arg0, MEM_W(0, D_80099B5C));
    const int32_t result2 = frame.call(func_800563BC, result1);
    frame.call(func_8006F63C, D_800A101C, result2);
}

extern "C" void func_80066484(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_B(0x1065, arg0) = 0;
}

extern "C" void func_80066490(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_B(0x1065, arg0) = 0;
}

extern "C" void func_8006649C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_B(0x103b, arg0) = 2;
}

extern "C" void func_800664AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x103a, arg0);
}

extern "C" void func_800664B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x103b, arg0);
}

extern "C" void func_800664C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x1039, arg0);
}

extern "C" void func_800664D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0x1039, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_800664E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x1058, arg0);
}

extern "C" void func_800665BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80056CBC, arg0, arg1);
}

extern "C" void func_800665DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = arg0;
}

extern "C" void func_800665E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_t7 = 0, var_a1 = 0, var_v0 = 0, var_v1 = 0;
    var_a1 = arg1;
    var_v1 = MEM_BU(0, var_a1);
    var_v0 = 0;
    if (var_v1 != 0) {
loop_1:;
        MEM_B(0x102c, arg0 + var_v0) = var_v1;
        var_v1 = MEM_BU(1, var_a1);
        temp_t7 = (var_v0 + 1) & 0xFF;
        var_v0 = temp_t7;
        ++var_a1;
        if (var_v1 != 0) {
            if (temp_t7 < 0xC) {
                goto loop_1;
            }
        }
    }
    MEM_B(0x102c, arg0 + var_v0) = 0;
}

extern "C" void func_80066630(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = arg0 + 0x102C;
}

extern "C" void func_80066674(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0xfe4, arg0) = 0;
    MEM_W(0x1028, arg0) = 0;
    if (MEM_W(0, D_80099828) == 0x12) {
        MEM_W(0xfe8, arg0 + MEM_W(0xfe4, arg0) * 8) = frame.call(func_80066C08, arg0);
        if (S32(frame.call(func_80056610, MEM_W(0xfd8, arg0))) != 0) {
            MEM_W(0xfec, arg0 + MEM_W(0xfe4, arg0) * 8) = 3;
        } else {
            MEM_W(0xfec, arg0 + MEM_W(0xfe4, arg0) * 8) = 4;
        }
        MEM_W(0xfe4, arg0) = 1;
        return;
    }
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0 + 0x144;
    if (MEM_W(0, D_80099AF0) == 1) {
        int32_t var_s0_2 = 0;
        int32_t var_s1_2 = arg0 + 0x2C;
        do {
            const int32_t temp_v0 = frame.call(func_80056C64, var_s1_2);
            if (temp_v0 != 8) {
                MEM_W(0xfe8, arg0 + MEM_W(0xfe4, arg0) * 8) = var_s0_2;
                MEM_W(0xfec, arg0 + MEM_W(0xfe4, arg0) * 8) = temp_v0;
                ++MEM_W(0xfe4, arg0);
                frame.call(func_80056C70, var_s1_2);
            }
            ++var_s0_2;
            var_s1_2 += 0x28;
        } while (var_s0_2 != 7);
    } else {
        do {
            const int32_t temp_v0_2 = frame.call(func_80056C64, var_s1);
            if (temp_v0_2 != 8) {
                MEM_W(0xfe8, arg0 + MEM_W(0xfe4, arg0) * 8) = var_s0 + 7;
                MEM_W(0xfec, arg0 + MEM_W(0xfe4, arg0) * 8) = temp_v0_2;
                ++MEM_W(0xfe4, arg0);
                frame.call(func_80056C70, var_s1);
            }
            ++var_s0;
            var_s1 += 0x28;
        } while (var_s0 != 8);
    }
    frame.call(func_8006F63C, D_800A1034, MEM_W(0xfe4, arg0));
    if (MEM_W(0xfe4, arg0) == 0) {
        MEM_W(0xfe8, arg0 + MEM_W(0xfe4, arg0) * 8) = frame.call(func_80066C08, arg0);
        frame.call(func_8006F63C, D_800A1048, MEM_W(0xfe8, arg0 + MEM_W(0xfe4, arg0) * 8));
        if (MEM_W(0, D_800923E4) != 2 && MEM_W(0, D_800923E4) != 0xF && MEM_W(0, D_800923E4) != 0x10) {
            MEM_W(0xfec, arg0 + MEM_W(0xfe4, arg0) * 8) = 6;
        } else if (MEM_W(0x10bc, arg0) == 0) {
            MEM_W(0xfec, arg0 + MEM_W(0xfe4, arg0) * 8) = 5;
        } else {
            MEM_W(0xfec, arg0 + MEM_W(0xfe4, arg0) * 8) = 6;
        }
        ++MEM_W(0xfe4, arg0);
    }
}

extern "C" void func_800668CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0xfe8, arg0 + MEM_W(0xfe4, arg0) * 8) = arg1;
    MEM_W(0xfec, arg0 + MEM_W(0xfe4, arg0) * 8) = 7;
    ++MEM_W(0xfe4, arg0);
}

extern "C" void func_80066908(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0xfe4, arg0);
}

extern "C" void func_80066914(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0xfe4, arg0) - MEM_W(0x1028, arg0);
}

extern "C" void func_80066928(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0xfe8, arg0 + MEM_W(0x1028, arg0) * 8);
}

extern "C" void func_80066940(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0xfec, arg0 + MEM_W(0x1028, arg0) * 8);
}

extern "C" void func_80066958(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_t7 = MEM_W(0x1028, arg0) + 1;
    const int32_t temp_at = temp_t7 < MEM_W(0xfe4, arg0);
    MEM_W(0x1028, arg0) = temp_t7;
    if (temp_at == 0) {
        MEM_W(0x1028, arg0) = 0;
        MEM_W(0xfe4, arg0) = 0;
    }
}

extern "C" void func_80066980(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0xfd8, arg0) = arg1;
    const int32_t temp_v0 = frame.call(func_800563FC, arg1);
    const int32_t temp_a1 = temp_v0;
    MEM_W(0x284, arg0) = temp_v0;
    frame.call(func_8006F63C, D_800A1058, temp_a1, arg0);
    int32_t var_v0 = MEM_W(0x284, arg0);
    if (var_v0 == 4) {
        MEM_B(0x103a, arg0) = 1;
        var_v0 = MEM_W(0x284, arg0);
    }
    if (var_v0 == 3 && MEM_BU(0x103b, arg0) == 0) {
        MEM_B(0x103b, arg0) = 1U;
    }
}

extern "C" void func_80066A04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0xfd8, arg0);
}

extern "C" void func_80066A10(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0xfdd, arg0);
}

extern "C" void func_80066A1C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0xfdd, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_80066A34(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t result1 = 0, temp_s2 = 0, var_s0 = 0, var_s0_2 = 0, var_v0 = 0;
    temp_s2 = frame.call(func_80056DE0, arg0);
    var_s0 = 0;
    do {
        if (var_s0 != 3) {
            frame.call(func_80056A14, arg0 + var_s0 * 0x28 + 0x2C, temp_s2);
        } else {
            var_v0 = MEM_BU(0x103b, arg0);
            if (var_v0 == 0) {
                result1 = frame.call(func_80056BC0, arg0 + 0xA4, 0);
                if (S32(frame.call(func_800565E0, result1)) != 0) {
                    var_v0 = MEM_BU(0x103b, arg0);
                    goto block_6;
                }
                goto block_7;
            }
block_6:;
            if (var_v0 == 1) {
block_7:;
                frame.call(func_80056A14, arg0 + var_s0 * 0x28 + 0x2C, temp_s2);
            }
        }
        ++var_s0;
    } while (var_s0 < 7);
    var_s0_2 = 0;
    if (S32(frame.call(func_800664F4, arg0)) != 0) {
        do {
            if (var_s0_2 != 3 || MEM_BU(0x103a, arg0) == 0) {
                frame.call(func_80056A14, arg0 + var_s0_2 * 0x28 + 0x144, temp_s2);
            }
            ++var_s0_2;
        } while (var_s0_2 != 8);
    }
    frame.call(func_80066B70, arg0);
}

extern "C" void func_80066B70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0 + 0x2C;
    do {
        frame.call(func_80056B18, var_s1);
        var_s0 += 0x28;
        var_s1 += 0x28;
    } while (var_s0 < 0x118);
    int32_t var_s1_2 = arg0 + 0x144;
    int32_t var_s0_2 = 0;
    do {
        frame.call(func_80056B18, var_s1_2);
        var_s0_2 += 0x28;
        var_s1_2 += 0x28;
    } while (var_s0_2 != 0x140);
}

extern "C" void func_80066BE0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    if (MEM_W(0, D_80099AF0) == 0) {
        ctx->r2 = 8;
        return;
    }
    ctx->r2 = 7;
}

extern "C" void func_80066C08(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t result1 = frame.call(func_80066C30, arg0);
    ctx->r2 = frame.call(func_80056968, result1);
}

extern "C" void func_80066C30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_v1 = MEM_W(0x284, arg0);
    if (temp_v1 < 7) {
        ctx->r2 = arg0 + temp_v1 * 0x28 + 0x2C;
        return;
    }
    ctx->r2 = arg0 + temp_v1 * 0x28 + 0x2C;
}

extern "C" void func_80066C70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x284, arg0) = arg1;
}

extern "C" void func_80066C7C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    if (arg1 >= 7) {
        ctx->r2 = arg0 + arg1 * 0x28 + 0x2C;
        return;
    }
    ctx->r2 = arg0 + arg1 * 0x28 + 0x2C;
}

extern "C" void func_80066CB8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_v1 = arg0;
    int32_t var_v0 = 0;
    do {
        var_v0 += 4;
        MEM_W(0x1084, var_v1) = 0;
        MEM_W(0x1088, var_v1) = 0;
        MEM_W(0x108c, var_v1) = 0;
        MEM_W(0x1090, var_v1) = 0;
        MEM_W(0x1094, var_v1) = 0;
        MEM_W(0x1098, var_v1) = 0;
        var_v1 += 0x20;
        MEM_W(0x105c, var_v1) = 0;
        MEM_W(0x1060, var_v1) = 0;
    } while (var_v0 != 8);
}

extern "C" void func_80066CF8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (arg1 >= 0xA) {
        frame.call(func_8005742C, arg0 + arg1 * 0x70 + 0x288);
        return;
    }
    frame.call(func_8005742C, arg0 + arg1 * 0x70 + 0x288);
}

extern "C" void func_80066D54(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    if (MEM_W(0, D_80099AF0) == 0) {
        ctx->r2 = arg0 + MEM_W(0xb48, arg0) * 0x70 + 0x6E8;
        return;
    }
    ctx->r2 = arg0 + MEM_W(0xb48, arg0) * 0x70 + 0x288;
}

extern "C" void func_80066DA0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0xb48, arg0) = arg1;
}

extern "C" void func_80066DAC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    if (MEM_W(0, D_80099AF0) == 0) {
        ctx->r2 = arg0 + arg1 * 0x70 + 0x6E8;
        return;
    }
    ctx->r2 = arg0 + arg1 * 0x70 + 0x288;
}

extern "C" void func_80066DEC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s2 = arg1;
    int32_t var_s3 = arg2;
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0 + 0x6E8;
    do {
        frame.call(func_80057608, var_s1, var_s2 & 3);
        var_s0 += 0x70;
        var_s1 += 0x70;
        var_s2 = var_s2 >> 2;
    } while (var_s0 < 0x460);
    int32_t var_s0_2 = 0;
    int32_t var_s1_2 = arg0 + 0x288;
    do {
        frame.call(func_80057608, var_s1_2, var_s3 & 3);
        var_s0_2 += 0x70;
        var_s1_2 += 0x70;
        var_s3 = var_s3 >> 2;
    } while (var_s0_2 != 0x460);
}

extern "C" void func_80066E8C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(0, arg1) = 0;
    MEM_W(0, arg2) = 0;
    int32_t var_s2 = 0x3F0;
    int32_t var_s3 = arg0 + 0xAD8;
    do {
        const int32_t temp_v0 = frame.call(func_80057624, var_s3);
        const int32_t temp_at = var_s2 < 0x70;
        if (temp_v0 != 0) {
            if (temp_v0 != 1) {
                if (temp_v0 != 2) {
                    if (temp_v0 == 3) {
                        MEM_W(0, arg1) |= 3;
                    }
                } else {
                    MEM_W(0, arg1) |= 2;
                }
            } else {
                MEM_W(0, arg1) |= 1;
            }
        } else {
            MEM_W(0, arg1) = MEM_W(0, arg1);
        }
        var_s2 -= 0x70;
        if (temp_at == 0) {
            MEM_W(0, arg1) = MEM_W(0, arg1) * 4;
        }
        var_s3 -= 0x70;
    } while (var_s2 >= 0);
    int32_t var_s2_2 = 0x3F0;
    int32_t var_s0 = arg0 + 0x678;
    do {
        const int32_t temp_v0_2 = frame.call(func_80057624, var_s0);
        const int32_t temp_at_2 = var_s2_2 < 0x70;
        if (temp_v0_2 != 0) {
            if (temp_v0_2 != 1) {
                if (temp_v0_2 != 2) {
                    if (temp_v0_2 == 3) {
                        MEM_W(0, arg2) |= 3;
                    }
                } else {
                    MEM_W(0, arg2) |= 2;
                }
            } else {
                MEM_W(0, arg2) |= 1;
            }
        } else {
            MEM_W(0, arg2) = MEM_W(0, arg2);
        }
        var_s2_2 -= 0x70;
        if (temp_at_2 == 0) {
            MEM_W(0, arg2) = MEM_W(0, arg2) * 4;
        }
        var_s0 -= 0x70;
    } while (var_s2_2 >= 0);
}

extern "C" void func_80067008(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    int32_t var_v0 = 0, var_v0_2 = 0, var_v1 = 0, var_v1_2 = 0, temp_t3 = 0, temp_t6 = 0, temp_t7 = 0, temp_v0 = 0, temp_v0_2 = 0, var_s0 = 0, var_s0_2 = 0, var_s0_3 = 0, var_s0_4 = 0, var_s1 = 0, var_s1_2 = 0, var_s1_3 = 0, var_s1_4 = 0;
    MEM_W(0, S32(frame.local(0x54))) = MEM_W(0, S32(D_80099BF4));
    MEM_W(4, S32(frame.local(0x54))) = MEM_W(4, S32(D_80099BF4));
    MEM_W(8, S32(frame.local(0x54))) = MEM_W(8, S32(D_80099BF4));
    var_s1 = 0;
    MEM_W(0, S32(frame.local(0x48))) = MEM_W(0, S32(D_80099C00));
    MEM_W(4, S32(frame.local(0x48))) = MEM_W(4, S32(D_80099C00));
    MEM_W(8, S32(frame.local(0x48))) = MEM_W(8, S32(D_80099C00));
    var_s0 = arg0 + 0x288;
    do {
        temp_v0 = frame.call(func_80057624, var_s0);
        var_s1 += 0x70;
        switch (temp_v0) {
        case 0:
            ++MEM_W(0, frame.local(0x48));
            break;
        case 1:
            ++MEM_W(0, frame.local(0x4C));
            break;
        case 2:
            ++MEM_W(0, frame.local(0x50));
            break;
        }
        var_s0 += 0x70;
    } while (var_s1 < 0x460);
    var_s1_2 = 0;
    var_s0_2 = arg0 + 0x288;
    do {
        frame.call(func_8005743C, var_s0_2, S32(frame.local(0x48)));
        var_s1_2 += 0x70;
        var_s0_2 += 0x70;
    } while (var_s1_2 != 0x460);
    var_v1 = S32(frame.local(0x54));
    var_v0 = S32(frame.local(0x48));
    do {
        temp_t3 = MEM_W(0, var_v0);
        var_v0 += 4;
        var_v1 += 4;
        MEM_W(-4, var_v0) = 0;
        MEM_W(-4, var_v1) = temp_t3;
    } while (var_v0 != S32(frame.local(0x54)));
    if (S32(frame.call(func_800664F4, arg0)) != 0) {
        var_s1_3 = 0;
        var_s0_3 = arg0 + 0x6E8;
        do {
            temp_v0_2 = frame.call(func_80057624, var_s0_3);
            var_s1_3 += 0x70;
            switch (temp_v0_2) {
            case 0:
                ++MEM_W(0, frame.local(0x48));
                break;
            case 1:
                ++MEM_W(0, frame.local(0x4C));
                break;
            case 2:
                ++MEM_W(0, frame.local(0x50));
                break;
            }
            var_s0_3 += 0x70;
        } while (var_s1_3 != 0x460);
    }
    if (S32(frame.call(func_800664F4, arg0)) != 0) {
        var_s0_4 = 0;
        var_s1_4 = arg0 + 0x6E8;
        do {
            frame.call(func_8005743C, var_s1_4, S32(frame.local(0x48)));
            var_s0_4 += 0x70;
            var_s1_4 += 0x70;
        } while (var_s0_4 != 0x460);
    }
    var_v1_2 = S32(frame.local(0x54));
    var_v0_2 = S32(frame.local(0x48));
    do {
        temp_t6 = MEM_W(0, var_v1_2);
        temp_t7 = MEM_W(0, var_v0_2);
        var_v0_2 += 4;
        var_v1_2 += 4;
        MEM_W(-4, var_v1_2) = temp_t6 + temp_t7;
    } while (var_v0_2 != S32(frame.local(0x54)));
    frame.call(func_80056EF4, arg0, S32(frame.local(0x54)));
}

extern "C" void func_80067220(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->r2 = arg0 + MEM_W(0x107c, arg0 + MEM_W(0x10bc, arg0 + arg1 * 4) * 8) * 0x14 + 0xB4C;
}

extern "C" void func_80067254(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_v0 = 0, var_v1 = 0;
    var_v1 = 0;
    var_v0 = arg0;
loop_1:;
    if (arg1 == MEM_W(0x107c, arg0 + MEM_W(0x10bc, var_v0) * 8)) {
        ctx->r2 = var_v1;
        return;
    }
    if (arg1 == MEM_W(0x107c, arg0 + MEM_W(0x10c0, var_v0) * 8)) {
        ctx->r2 = var_v1 + 1;
        return;
    }
    if (arg1 == MEM_W(0x107c, arg0 + MEM_W(0x10c4, var_v0) * 8)) {
        ctx->r2 = var_v1 + 2;
        return;
    }
    if (arg1 == MEM_W(0x107c, arg0 + MEM_W(0x10c8, var_v0) * 8)) {
        ctx->r2 = var_v1 + 3;
        return;
    }
    var_v1 += 4;
    var_v0 += 0x10;
    if (var_v1 == 8) {
        ctx->r2 = 0;
        return;
    }
    goto loop_1;
}

extern "C" void func_800672F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->r2 = MEM_W(0x1080, arg0 + MEM_W(0x10bc, arg0 + arg1 * 4) * 8);
}

extern "C" void func_80067318(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_a2 = 0, var_v1 = 0;
    var_v1 = 0;
    var_a2 = arg0;
loop_1:;
    var_v1 += 0x20;
    if (arg1 == MEM_W(0x107c, var_a2)) {
        ctx->r2 = MEM_W(0x1080, var_a2);
        return;
    }
    if (arg1 == MEM_W(0x1084, var_a2)) {
        ctx->r2 = MEM_W(0x1088, var_a2);
        return;
    }
    if (arg1 == MEM_W(0x108c, var_a2)) {
        ctx->r2 = MEM_W(0x1090, var_a2);
        return;
    }
    if (arg1 == MEM_W(0x1094, var_a2)) {
        ctx->r2 = MEM_W(0x1098, var_a2);
        return;
    }
    var_a2 += 0x20;
    if (var_v1 == 0x40) {
        ctx->r2 = 0;
        return;
    }
    goto loop_1;
}

extern "C" void func_8006738C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->r2 = arg0 + MEM_W(0x107c, arg0 + MEM_W(0x10dc, arg0 + arg1 * 4) * 8) * 0x14 + 0xB4C;
}

extern "C" void func_800673C0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    ctx->r2 = 0xA;
}

extern "C" void func_800673D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_a1 = arg1;
    if (var_a1 >= 0x23) {
        var_a1 = 0;
    }
    ctx->r2 = arg0 + var_a1 * 0x14 + 0xB4C;
}

extern "C" void func_800673FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    ctx->r2 = arg0 + arg1 * 8 + 0xE08;
}

extern "C" void func_80067410(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, var_s0 = 0, var_s1 = 0;
    var_s1 = 0;
    var_s0 = arg0 + 0xE08;
loop_1:;
    var_s1 += 8;
    result1 = frame.call(func_80056F88, var_s0);
    if (result1 == arg1) {
        ctx->r2 = frame.call(func_80056F4C, var_s0);
        return;
    }
    var_s0 += 8;
    if (var_s1 == 0x1D0) {
        ctx->r2 = S32(S32(D_800A1068));
        return;
    }
    goto loop_1;
}

extern "C" void func_80067484(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x105c, arg0) = MEM_W(0, D_80099AF0);
}

extern "C" void func_80067498(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x105c, arg0) == 0 && S32(frame.call(func_800664F4, arg0)) != 0) {
        MEM_W(0, D_80099AF0) = 0;
        return;
    }
    MEM_W(0, D_80099AF0) = 1;
}

extern "C" void func_800674E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t result1 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a3 = 0, temp_a3_2 = 0, temp_s3 = 0, temp_t4 = 0, temp_v0 = 0, temp_v0_2 = 0, var_a1 = 0, var_s1 = 0, var_s2 = 0, var_t0 = 0, var_t1 = 0, var_v0 = 0, var_v0_2 = 0, var_v1 = 0, var_v1_2 = 0, temp_a1 = 0, temp_a2 = 0, temp_v0_3 = 0, temp_v1 = 0, var_a0 = 0, var_v0_3 = 0;
    var_s2 = 0;
    var_s1 = arg0;
    do {
        temp_s3 = MEM_W(0x80, S32(D_8007E0B0) + MEM_W(0x10bc, var_s1) * 0x8C);
        result1 = frame.call(func_80066D54, arg0);
        temp_v0 = frame.call(func_800575C8, result1, temp_s3);
        ++var_s2;
        temp_v1 = arg0 + MEM_W(0x10bc, var_s1) * 8;
        MEM_W(0x1080, temp_v1) += temp_v0;
        var_s1 += 4;
    } while (var_s2 != 8);
    var_v1 = 0;
    var_t1 = 1;
    do {
        var_v0 = var_t1;
        if (var_t1 < 8) {
            temp_a2 = arg0 + var_v1 * 4;
            if ((8 - var_t1) & 1) {
                temp_a1 = arg0 + var_t1 * 4;
                temp_a0 = MEM_W(0x10bc, temp_a1);
                temp_v0_2 = MEM_W(0x10bc, temp_a2);
                if (MEM_W(0x1080, arg0 + temp_v0_2 * 8) < MEM_W(0x1080, arg0 + temp_a0 * 8)) {
                    MEM_W(0x10bc, temp_a2) = temp_a0;
                    MEM_W(0x10bc, temp_a1) = temp_v0_2;
                }
                var_v0 = var_t1 + 1;
                if (var_v0 != 8) {
                    goto block_8;
                }
            } else {
block_8:;
                var_t0 = var_v0 * 4;
                var_a0 = arg0 + var_t0;
                do {
                    var_v0_2 = MEM_W(0x10bc, temp_a2);
                    temp_a3 = MEM_W(0x10bc, var_a0);
                    var_t0 += 8;
                    var_a1 = MEM_W(0x1080, arg0 + var_v0_2 * 8);
                    if (var_a1 < MEM_W(0x1080, arg0 + temp_a3 * 8)) {
                        MEM_W(0x10bc, temp_a2) = temp_a3;
                        MEM_W(0x10bc, var_a0) = var_v0_2;
                        var_v0_2 = MEM_W(0x10bc, temp_a2);
                        var_a1 = MEM_W(0x1080, arg0 + var_v0_2 * 8);
                    }
                    temp_a3_2 = MEM_W(0x10c0, var_a0);
                    if (var_a1 < MEM_W(0x1080, arg0 + temp_a3_2 * 8)) {
                        MEM_W(0x10bc, temp_a2) = temp_a3_2;
                        MEM_W(0x10c0, var_a0) = var_v0_2;
                    }
                    var_a0 += 8;
                } while (var_t0 != 0x20);
            }
        }
        var_v1 = var_t1;
        ++var_t1;
    } while (var_v1 < 7);
    var_v1_2 = 0;
    var_v0_3 = arg0 + 0 * 4;
    if (MEM_W(0x10bc, arg0) != 0) {
loop_16:;
        temp_t4 = MEM_W(0x10c0, var_v0_3);
        ++var_v1_2;
        var_v0_3 += 4;
        if (temp_t4 != 0) {
            if (var_v1_2 != 8) {
                goto loop_16;
            }
        }
    }
    if (var_v1_2 < 7) {
        temp_v0_3 = arg0 + var_v1_2 * 4;
        temp_a0_2 = MEM_W(0x10c0, temp_v0_3);
        if (MEM_W(0x1080, arg0) == MEM_W(0x1080, arg0 + temp_a0_2 * 8)) {
            MEM_W(0x10bc, temp_v0_3) = temp_a0_2;
            MEM_W(0x10c0, temp_v0_3) = 0;
        }
    }
}

extern "C" void func_80067710(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    uint8_t sp1F = 0;
    if (MEM_W(0, D_800923E4) != 2 && MEM_W(0, D_800923E4) != 3 && MEM_W(0, D_800923E4) != 4 && MEM_W(0, D_800923E4) != 5) {
        ctx->r2 = 0;
        return;
    }
    int32_t var_a0 = frame.call(func_80069184, arg0);
    if (MEM_W(0, D_800923E4) == 2) {
        const int32_t result1 = frame.call(func_80066D54, arg0);
        var_a0 = frame.call(func_800574CC, result1);
    }
    int32_t sp18 = var_a0;
    const float result2 = frame.call_float(func_80057100, var_a0);
    if (load_float(rdram, D_8007E128) < result2) {
        MEM_B(0, arg1) = 1;
        sp1F = 1;
    }
    sp18 = var_a0;
    const float result3 = frame.call_float(func_80057048, var_a0);
    if (load_float(rdram, D_8007E12C) < result3) {
        MEM_B(1, arg1) = 1;
        sp1F = 1;
    }
    const float result4 = frame.call_float(func_800571B8, var_a0);
    if (result4 < load_float(rdram, D_8007E138)) {
        MEM_B(2, arg1) = 1;
        sp1F = 1;
    }
    ctx->r2 = sp1F;
}

extern "C" void func_80067830(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t sp24 = 0;
    const int32_t temp_s0 = frame.call(func_80069184, arg0);
    if (MEM_W(0, D_800923E4) == 2) {
        const int32_t result1 = frame.call(func_80056D24, arg0);
        frame.call(func_800665E8, arg0, result1);
    }
    const float result2 = frame.call_float(func_80057100, temp_s0);
    if (load_float(rdram, D_8007E128) < result2) {
        frame.call(func_80057124, temp_s0, load_float(rdram, D_8007E128));
        frame.call(func_80057178, temp_s0, arg0 + 0x102C);
    }
    const float result3 = frame.call_float(func_80057048, temp_s0);
    if (load_float(rdram, D_8007E12C) < result3) {
        sp24 = arg0 + 0x102C;
        frame.call(func_8005706C, temp_s0, load_float(rdram, D_8007E12C));
        frame.call(func_800570C0, temp_s0, sp24);
    }
    const float result4 = frame.call_float(func_800571B8, temp_s0);
    if (result4 < load_float(rdram, D_8007E138)) {
        sp24 = arg0 + 0x102C;
        frame.call(func_800571DC, temp_s0, TRUNC_W_S(load_float(rdram, D_8007E138)));
        frame.call(func_80057230, temp_s0, sp24);
    }
}

extern "C" void func_8006794C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0xb0);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, result5 = 0, var_s1 = 0, var_v0 = 0, temp_s1 = 0, var_s1_2 = 0, var_s1_3 = 0, var_s1_4 = 0, var_s4 = 0, temp_a1 = 0, temp_lo = 0, temp_s1_2 = 0, temp_s3 = 0, temp_v0 = 0, var_s0_3 = 0, var_s0_4 = 0, var_s2 = 0, var_s2_2 = 0, var_s2_3 = 0, var_s3 = 0, var_t6 = 0, var_v1 = 0, var_s0 = 0, var_s0_2 = 0;
    float temp_f20 = 0, temp_f20_2 = 0, temp_f20_3 = 0, temp_f22 = 0, temp_f6 = 0, temp_f8 = 0, temp_f8_2 = 0;
    temp_f22 = load_float(rdram, S32(D_8007E0B0), 0x78);
    store_float(rdram, frame.local(0x8C), 0, 10.0f);
    if (MEM_W(0, D_800923E4) == 1) {
        result1 = frame.call(func_80066D54, arg0);
        store_float(rdram, frame.local(0x8C), 0, frame.call_float(func_80057544, result1));
    }
    temp_s3 = MEM_W(0, D_8007E700);
    result2 = frame.call(wdc_get_count);
    frame.call(func_80015108, result2);
    temp_f20 = load_float(rdram, D_800A12C4);
    var_s1 = S32(frame.local(0x90));
    do {
        temp_f6 = load_float(rdram, var_s1, -4);
        var_s1 += 4;
        result3 = frame.call(func_80015118);
        store_float(rdram, var_s1, -4, temp_f6 + temp_f20 * float(result3 >> 0x18) + load_float(rdram, D_800A12C8));
    } while (var_s1 != S32(frame.local(0x9C)));
    if (U32(var_s1) < U32(S32(frame.local(0xAC)))) {
        temp_f20_2 = load_float(rdram, D_800A12CC);
        do {
            temp_f8 = load_float(rdram, var_s1, -4);
            var_s1 += 4;
            result4 = frame.call(func_80015118);
            store_float(rdram, var_s1, -4, temp_f8 + temp_f20_2 * float(result4 >> 0x18) + load_float(rdram, D_800A12D0));
        } while (U32(var_s1) < U32(S32(frame.local(0xAC))));
    }
    frame.call(func_80015108, temp_s3);
    var_s3 = 0;
    var_v1 = 0;
    var_s4 = S32(frame.local(0x8C));
loop_8:;
    MEM_W(0, frame.local(0x5C)) = var_v1;
    frame.call(func_8006F63C, D_800A106C, high_word(double(load_float(rdram, var_s4))), low_word(double(load_float(rdram, var_s4))));
    if (!(temp_f22 < load_float(rdram, var_s4))) {
        ++var_s3;
        var_v1 += 4;
        var_s4 += 4;
        if (var_s3 != 8) {
            goto loop_8;
        }
    }
    var_s2 = 7;
    if (var_s3 < 7) {
        temp_a1 = -((7 - var_s3) & 3);
        if (temp_a1 != 0) {
            var_s1_2 = S32(S32(frame.local(0x8C)) + 0x1c);
            var_s0 = arg0 + 7 * 4;
            do {
                var_s2 -= 1;
                var_s1_2 -= 4;
                MEM_W(0x10dc, var_s0) = MEM_W(0x10d8, var_s0);
                var_s0 -= 4;
                store_float(rdram, var_s1_2, 4, load_float(rdram, var_s1_2));
            } while (temp_a1 + 7 != var_s2);
            if (var_s3 != var_s2) {
                goto block_15;
            }
        } else {
block_15:;
            temp_v0 = var_s3 * 4 + arg0;
            var_s1_3 = S32(S32(frame.local(0x8C)) + var_s2 * 4);
            var_s0_2 = arg0 + var_s2 * 4 - 0x10;
            var_t6 = MEM_W(0x10e8, var_s0_2);
            if (temp_v0 != var_s0_2) {
                do {
                    MEM_W(0x10ec, var_s0_2) = var_t6;
                    temp_f20_3 = load_float(rdram, var_s1_3, -4);
                    var_s0_2 -= 0x10;
                    var_s1_3 -= 0x10;
                    store_float(rdram, var_s1_3, 0x10, temp_f20_3);
                    MEM_W(0x10f8, var_s0_2) = MEM_W(0x10f4, var_s0_2);
                    store_float(rdram, var_s1_3, 0xc, load_float(rdram, var_s1_3, 8));
                    MEM_W(0x10f4, var_s0_2) = MEM_W(0x10f0, var_s0_2);
                    store_float(rdram, var_s1_3, 8, load_float(rdram, var_s1_3, 4));
                    MEM_W(0x10f0, var_s0_2) = MEM_W(0x10ec, var_s0_2);
                    store_float(rdram, var_s1_3, 4, load_float(rdram, var_s1_3));
                    var_t6 = MEM_W(0x10e8, var_s0_2);
                } while (temp_v0 != var_s0_2);
            }
            MEM_W(0x10ec, var_s0_2) = var_t6;
            temp_s1 = var_s1_3 - 0x10;
            store_float(rdram, temp_s1, 0x10, load_float(rdram, var_s1_3, -4));
            MEM_W(0x10e8, var_s0_2) = MEM_W(0x10e4, var_s0_2);
            store_float(rdram, temp_s1, 0xc, load_float(rdram, temp_s1, 8));
            MEM_W(0x10e4, var_s0_2) = MEM_W(0x10e0, var_s0_2);
            store_float(rdram, temp_s1, 8, load_float(rdram, temp_s1, 4));
            MEM_W(0x10e0, var_s0_2) = MEM_W(0x10dc, var_s0_2);
            store_float(rdram, temp_s1, 4, load_float(rdram, temp_s1));
        }
    }
    var_s2_2 = 0;
    if (var_s4 == S32(frame.local(0xAC))) {
        var_v1 = 0x1C;
        var_s4 = S32(frame.local(0xA8));
    }
    MEM_W(0x10dc, arg0 + var_v1) = 0;
    store_float(rdram, var_s4, 0, temp_f22);
    var_v0 = S32(D_8007E0B0);
    var_s1_4 = S32(frame.local(0x8C));
    var_s0_3 = arg0;
    do {
        temp_f8_2 = load_float(rdram, var_s1_4);
        var_s1_4 += 4;
        temp_lo = MEM_W(0x10dc, var_s0_3) * 0x8C;
        var_s0_3 += 4;
        var_v0 += 4;
        store_float(rdram, S32(D_8007E0B0) + temp_lo, 0x78, temp_f8_2);
        MEM_W(0x45c, var_v0) = MEM_W(0x10d8, var_s0_3);
        MEM_W(0x80, S32(D_8007E0B0) + MEM_W(0x10d8, var_s0_3) * 0x8C) = var_s2_2;
        ++var_s2_2;
    } while (var_s2_2 < 8);
    var_s2_3 = 0;
    var_s0_4 = arg0;
    do {
        temp_s1_2 = var_s2_3 + 1;
        result5 = frame.call(func_800563BC, arg0 + MEM_W(0, S32(D_80092368) + MEM_W(0x10dc, var_s0_4) * 4) * 0x14 + 0xB4C);
        frame.call(func_8006F63C, D_800A1078, temp_s1_2, result5, high_word(double(load_float(rdram, S32(D_8007E0B0) + MEM_W(0x10dc, var_s0_4) * 0x8C, 0x78))), low_word(double(load_float(rdram, S32(D_8007E0B0) + MEM_W(0x10dc, var_s0_4) * 0x8C, 0x78))));
        var_s2_3 = temp_s1_2;
        var_s0_4 += 4;
    } while (temp_s1_2 != 8);
}

extern "C" void func_80067D14(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_800923E4) == 1) {
        const int32_t result1 = frame.call(func_80066D54, arg0);
        const float result2 = frame.call_float(func_80057544, result1);
        store_float(rdram, D_8007E128, 0, result2 - 1.0f + float(arg1) * 1.5f);
    }
    frame.call(func_8006F63C, D_800A1084);
}

extern "C" void func_80067DA8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t result1 = 0, result2 = 0, result3 = 0, var_s0 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a1 = 0, temp_a2 = 0, temp_t2 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v0_5 = 0, temp_v1_2 = 0, var_a1 = 0, var_s0_2 = 0, var_s1 = 0, var_s1_2 = 0, temp_v0_6 = 0, temp_v1 = 0;
    result1 = frame.call(func_80066D54, arg0);
    frame.call(func_8005738C, result1);
    MEM_W(0, S32(D_80092360)) = 1;
    temp_v0 = frame.call(func_800563F0, MEM_W(0xfd8, arg0));
    MEM_W(8, S32(D_80092360)) = temp_v0;
    temp_v0_2 = frame.call(func_800563D8, MEM_W(0xfd8, arg0));
    MEM_W(0x28, S32(D_80092360)) = temp_v0_2;
    temp_v0_3 = frame.call(func_800563F0, MEM_W(0xfd8, arg0));
    MEM_W(0x107c, arg0) = temp_v0_3;
    MEM_W(0x1080, arg0) = 0;
    var_s1 = 0;
    result2 = frame.call(func_80066D54, arg0);
    result3 = frame.call(func_80057414, result2);
    MEM_W(0xfe0, arg0) = MEM_W(0, S32(D_800961E0) + result3 * 4);
    var_s0 = S32(D_80096230);
loop_1:;
    temp_v0_4 = frame.call(func_800563F0, MEM_W(0xfd8, arg0));
    if (temp_v0_4 != MEM_W(0, var_s0)) {
        ++var_s1;
        var_s0 += 4;
        if (var_s1 != 0x23) {
            goto loop_1;
        }
    }
    var_a1 = MEM_W(0xfe0, arg0);
    if (var_s1 >= var_a1 && var_s1 < var_a1 + 7) {
        temp_t2 = var_a1 - 1;
        if (var_a1 > 0) {
            MEM_W(0xfe0, arg0) = temp_t2;
            var_a1 = temp_t2;
        }
    }
    if (var_a1 >= 0x1A) {
        var_a1 = 0x19;
        MEM_W(0xfe0, arg0) = 0x19;
    }
    frame.call(func_8006F63C, D_800A1098, var_a1);
    var_s0_2 = 1;
    var_s1_2 = 0;
    do {
        temp_v0_5 = frame.call(func_800563F0, MEM_W(0xfd8, arg0));
        temp_a0 = MEM_W(0, S32(S32(D_80096230) + MEM_W(0xfe0, arg0) * 4) + var_s1_2);
        temp_v1 = arg0 + var_s0_2 * 8;
        if (temp_v0_5 != temp_a0) {
            MEM_W(8, S32(D_80092360) + var_s0_2 * 4) = temp_a0;
            MEM_W(0x107c, temp_v1) = temp_a0;
            MEM_W(0x1080, temp_v1) = 0;
            ++var_s0_2;
        }
        var_s1_2 += 4;
    } while (var_s0_2 < 8);
    MEM_W(0x10c4, arg0) = 5;
    MEM_W(0x10e4, arg0) = 5;
    MEM_W(0x10c0, arg0) = 6;
    MEM_W(0x10e0, arg0) = 6;
    MEM_W(0x10bc, arg0) = 7;
    MEM_W(0x10dc, arg0) = 7;
    temp_v0_6 = arg0 + 3 * 4;
    temp_v1_2 = 7 - 3;
    temp_a0_2 = temp_v1_2 - 1;
    temp_a1 = temp_v1_2 - 2;
    temp_a2 = temp_v1_2 - 3;
    MEM_W(0x10c8, temp_v0_6) = temp_a2;
    MEM_W(0x10e8, temp_v0_6) = temp_a2;
    MEM_W(0x10c4, temp_v0_6) = temp_a1;
    MEM_W(0x10e4, temp_v0_6) = temp_a1;
    MEM_W(0x10c0, temp_v0_6) = temp_a0_2;
    MEM_W(0x10e0, temp_v0_6) = temp_a0_2;
    MEM_W(0x10bc, temp_v0_6) = temp_v1_2;
    MEM_W(0x10dc, temp_v0_6) = temp_v1_2;
    MEM_W(0x10d8, arg0) = 0;
    MEM_W(0x10f8, arg0) = 0;
}
