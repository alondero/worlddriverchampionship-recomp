#include "drafts.h"

extern "C" void func_8006C378(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(0x7cc, arg0) = 0;
    MEM_W(0x7c8, arg0) = 0xA;
    MEM_W(0x7d0, arg0) = 0xB;
    MEM_W(0x7c0, arg0) = MEM_W(0x7c4, arg0);
    const int32_t result1 = frame.call(func_80056968, MEM_W(0, D_800DF92C));
    frame.call(func_80002060, D_800DFCE8, result1 * 0x3C + 0xA37E0 + MEM_W(0, D_80095684) * 0x3C + 0x960, 0xAA2B0, 0x3C);
    int32_t var_s2 = S32(D_800DFA80);
    int32_t var_s1 = S32(D_800DFA90);
    do {
        frame.call(func_80002060, var_s1, MEM_W(0x268, var_s2) + 0xA37E0, 0xAA2B0, 0x28);
        var_s2 += 4;
        var_s1 += 0x28;
    } while (U32(var_s2) < U32(S32(D_800DFABC)));
    int32_t var_s1_2 = S32(D_800DFA90);
    int32_t var_s0 = 0;
    int32_t var_s2_2 = arg0 + 0x248;
    do {
        frame.call(func_80050B40, var_s2_2, var_s0, var_s1_2);
        frame.call(func_80050FC4, var_s2_2, 0x8F, 0xB2, 0xCC);
        ++var_s0;
        var_s1_2 += 0x28;
        var_s2_2 += 0x38;
    } while (var_s0 != 0xF);
    frame.call(func_8006C518, arg0, MEM_W(0, D_800DF92C));
    const int32_t result2 = frame.call(func_80056968, MEM_W(0, D_800DF92C));
    frame.call(func_8006C958, arg0 + 0x180, MEM_W(8, S32(D_800958AC) + result2 * 0x10));
    const int32_t result3 = frame.call(func_80056968, MEM_W(0, D_800DF92C));
    frame.call(func_8006C958, arg0 + 0x160, MEM_W(0xc, S32(D_800958AC) + result3 * 0x10));
}

extern "C" void func_8006C518(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t result1 = frame.call(func_80056968, arg1);
    frame.call(func_8006C958, arg0 + 0xA0, MEM_W(0, S32(D_800958AC) + result1 * 0x10));
    const int32_t result2 = frame.call(func_80056968, arg1);
    frame.call(func_8006C958, arg0 + 0xC0, MEM_W(0, S32(D_800958B0) + result2 * 0x10));
}

extern "C" void func_8006C580(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006C664, arg0);
    frame.call(func_80051028, arg0 + 0x248, 0x6E, MEM_W(0x7c0, arg0) + 2);
    frame.call(func_80051028, arg0 + 0x280, 0x6E, MEM_W(0x7c0, arg0) + 9);
}

extern "C" void func_8006C5D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0x7cc, arg0) = 0;
    MEM_W(0x7c8, arg0) = 0;
    const int32_t temp_a0 = arg0 + 0x248;
    MEM_W(0x7c0, arg0) = MEM_W(0x7c4, arg0);
    const int32_t sp1C = temp_a0;
    frame.call(func_80050B40, temp_a0, 0, D_800A16D0);
    const int32_t temp_a0_2 = arg0 + 0x280;
    const int32_t sp18 = temp_a0_2;
    frame.call(func_80050B40, temp_a0_2, 1, D_800A16F0);
    frame.call(func_80050FC4, temp_a0, 0x8F, 0xB2, 0xCC);
    frame.call(func_80050FC4, temp_a0_2, 0x8F, 0xB2, 0xCC);
}

extern "C" void func_8006C664(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8006C9C4, arg0, 0x98, 0xBD, 0xD9);
    frame.call(func_8006D22C, arg0, 0x68, MEM_W(0x7c4, arg0) - 2, 0, 0xC1);
    frame.call(func_8006C9C4, arg0, 3, 0x16, 0x2E);
    frame.call(func_8006D22C, arg0, 0x68, MEM_W(0x7c4, arg0) - 1, 0, 0xC1);
    frame.call(func_8006C9C4, arg0, 0x70, 0x8A, 0xA0);
    frame.call(func_8006D22C, arg0, 0x68, MEM_W(0x7c4, arg0) + 0x25, 0, 0xC1);
    frame.call(func_8006CA7C, arg0, 0x68, MEM_W(0x7c4, arg0) - 1, 1, 0x27);
    frame.call(func_8006CA7C, arg0, 0x129, MEM_W(0x7c4, arg0) - 1, 1, 0x27);
    const int32_t temp_t1 = MEM_W(0x7c4, arg0) * 2;
    if (temp_t1 + 0x4A >= 0x1E1) {
        frame.call(func_800245AC, 0x69, temp_t1, 0xC0, 0x1E0 - temp_t1);
    } else {
        frame.call(func_800245AC, 0x69, temp_t1, 0xC0, 0x4A);
    }
    const int32_t temp_a0 = arg0 + 0x40;
    int32_t sp2C = temp_a0;
    frame.call(func_8006CCD4, temp_a0, 0x69, MEM_W(0x7c4, arg0), 0, 0);
    frame.call(func_8006CCD4, temp_a0, 0x69, MEM_W(0x7c4, arg0) + 0x16, 0, 0);
    const int32_t temp_a0_2 = arg0 + 0x60;
    sp2C = temp_a0_2;
    frame.call(func_8006CCD4, temp_a0_2, 0x11B, MEM_W(0x7c4, arg0) + 0x19, 0, 0);
    frame.call(func_8006CCD4, temp_a0_2, 0x11B, MEM_W(0x7c4, arg0) + 3, 0, 1);
    int32_t var_v0 = MEM_W(0x7cc, arg0);
    if (var_v0 >= MEM_W(0x7c8, arg0)) {
        frame.call(func_8006CCD4, arg0 + 0x80, 0x11B, MEM_W(0x7c4, arg0) + 0x19, 0, 0);
        var_v0 = MEM_W(0x7cc, arg0);
    }
    if (var_v0 <= 0) {
        frame.call(func_8006CCD4, arg0 + 0x80, 0x11B, MEM_W(0x7c4, arg0) + 3, 0, 0);
    }
}

extern "C" void func_8006C870(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0;
    temp_v0 = MEM_W(0x7d8, arg0);
    switch (temp_v0) {
    case 0:
        temp_v0_2 = MEM_W(0x7c4, arg0);
        if (temp_v0_2 < 0xF0) {
            MEM_W(0x7c4, arg0) = temp_v0_2 + 3;
            MEM_W(0x7c0, arg0) += 3;
            return;
        }
        MEM_W(0x7d8, arg0) = 2;
        MEM_W(0x7c0, arg0) = temp_v0_2;
        return;
    case 1:
        temp_v0_3 = MEM_W(0x7c4, arg0);
        if (temp_v0_3 >= 0xB9) {
            MEM_W(0x7c4, arg0) = temp_v0_3 - 3;
            MEM_W(0x7c0, arg0) -= 3;
            return;
        }
        MEM_W(0x7d8, arg0) = 2;
    case 2:
        return;
    }
}

extern "C" void func_8006C910(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    MEM_W(4, arg0) = arg1;
    MEM_W(8, arg0) = arg2;
    MEM_W(0x10, arg0) = arg3;
    MEM_B(0x17, arg0) = 0;
}

extern "C" void func_8006C928(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0xc, arg0) = arg1;
    MEM_W(0, arg0) = frame.call(func_8003C9DC, arg1);
}

extern "C" void func_8006C958(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_800020B0, arg1);
    if (MEM_W(0xc, arg0) < temp_v0 && S32(frame.call(func_800020B0, arg1)) != 0x4740) {
        frame.call(func_8006F63C, D_800A18B0);
    }
    frame.call(func_80002200, MEM_W(0, arg0), arg1, 0);
}

extern "C" void func_8006C9C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    MEM_B(0x14, arg0) = int8_t(arg1 & 0xFF);
    MEM_B(0x15, arg0) = int8_t(arg2 & 0xFF);
    MEM_B(0x16, arg0) = int8_t(arg3 & 0xFF);
}

extern "C" void func_8006C9FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0, arg1) = MEM_BU(0x14, arg0);
    MEM_B(1, arg1) = MEM_BU(0x15, arg0);
    MEM_B(2, arg1) = MEM_BU(0x16, arg0);
}

extern "C" void func_8006CA1C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x18, arg0) = arg1;
}

extern "C" void func_8006CA28(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0, arg0);
}

extern "C" void func_8006CA34(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, arg0) = arg1;
}

extern "C" void func_8006CA40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0x17, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_8006CA58(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0x1c, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_8006CA70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x1c, arg0);
}

extern "C" void func_8006CA7C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_v1 = 0;
    const int32_t temp_t0 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_t0 + 8;
    MEM_W(0, temp_t0) = 0x0E000000;
    const int32_t sp34 = temp_t0;
    const int32_t result1 = frame.call(func_8006E18C, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 0, 0);
    MEM_W(4, sp34) = result1 & 0xFFFFFF;
    const int32_t temp_t0_2 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_t0_2 + 8;
    MEM_W(0, temp_t0_2) = 0x0E000000;
    const int32_t sp30 = temp_t0_2;
    const int32_t result2 = frame.call(func_8006E99C, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 8);
    MEM_W(4, sp30) = result2 & 0xFFFFFF;
    const int32_t temp_v0 = frame.call(func_8002D198, 8);
    const int32_t temp_t0_3 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_t0_3 + 8;
    MEM_W(0, temp_t0_3) = 0x0E000000;
    MEM_W(4, temp_t0_3) = temp_v0 & 0xFFFFFF;
    const int32_t temp_v1 = temp_v0 + 8;
    if (MEM_W(0, D_80099C60) != 0) {
        const int32_t temp_t8 = arg2 * 2;
        const int32_t temp_v1_2 = temp_v0 + 8;
        MEM_W(0, temp_v0) = ((((arg1 + arg3) * 4) & 0xFFF) << 0xC) | 0xE5000000 | (((temp_t8 + arg4 * 2) * 4) & 0xFFF);
        MEM_W(4, temp_v0) = (((arg1 * 4) & 0xFFF) << 0xC) | ((temp_t8 * 4) & 0xFFF);
        MEM_W(8, temp_v0) = 0xE1000000;
        const int32_t temp_v1_3 = temp_v1_2 + 8;
        MEM_W(4, temp_v1_2) = ((0x80 - MEM_W(8, arg0)) * 0x10) & 0xFFFF;
        MEM_W(8, temp_v1_2) = 0xF1000000;
        var_v1 = temp_v1_3 + 8;
        MEM_W(4, temp_v1_3) = 0x02000100;
    } else {
        MEM_W(0, temp_v0) = ((((arg1 + arg3) * 4) & 0xFFF) << 0xC) | 0xE5000000 | (((arg2 + arg4) * 4) & 0xFFF);
        MEM_W(4, temp_v0) = (((arg1 * 4) & 0xFFF) << 0xC) | ((arg2 * 4) & 0xFFF);
        MEM_W(8, temp_v0) = 0xE1000000;
        const int32_t temp_v1_4 = temp_v1 + 8;
        MEM_W(4, temp_v1) = ((0x80 - MEM_W(8, arg0)) * 0x10) & 0xFFFF;
        MEM_W(8, temp_v1) = 0xF1000000;
        var_v1 = temp_v1_4 + 8;
        MEM_W(4, temp_v1_4) = 0x02000200;
    }
    MEM_W(0, var_v1) = 0xDF000000;
    MEM_W(4, var_v1) = 0;
}

extern "C" void func_8006CCD4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x40);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, result5 = 0, result6 = 0, sp3C = 0, sp38 = 0, sp34 = 0, sp30 = 0, sp2C = 0, sp28 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_5 = 0, temp_v1_6 = 0, temp_v1_7 = 0, temp_t2 = 0, temp_v0 = 0, var_a1 = 0, var_a1_2 = 0, var_a1_3 = 0, var_v0 = 0, var_v0_2 = 0, var_v0_3 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, temp_a0_4 = 0, temp_a0_5 = 0, temp_a0_6 = 0, var_a0 = 0;
    uint32_t temp_t6 = 0;
    temp_t6 = U32(MEM_W(0x10, arg0));
    switch (temp_t6) {
    case 1:
        temp_v1 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1 + 8;
        MEM_W(0, temp_v1) = 0x0E000000;
        sp3C = temp_v1;
        result1 = frame.call(func_8006E99C, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 9);
        MEM_W(4, sp3C) = result1 & 0xFFFFFF;
        break;
    case 2:
        temp_v1_2 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_2 + 8;
        MEM_W(0, temp_v1_2) = 0x0E000000;
        sp38 = temp_v1_2;
        result2 = frame.call(func_8006EB8C, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 9);
        MEM_W(4, sp38) = result2 & 0xFFFFFF;
        break;
    case 3:
        temp_v1_3 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_3 + 8;
        MEM_W(0, temp_v1_3) = 0x0E000000;
        sp34 = temp_v1_3;
        result3 = frame.call(func_8006E4E4, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 9);
        MEM_W(4, sp34) = result3 & 0xFFFFFF;
        break;
    case 4:
        temp_v1_4 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_4 + 8;
        MEM_W(0, temp_v1_4) = 0x0E000000;
        sp30 = temp_v1_4;
        result4 = frame.call(func_8006E740, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 9);
        MEM_W(4, sp30) = result4 & 0xFFFFFF;
        break;
    case 0:
        temp_v1_5 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_5 + 8;
        MEM_W(0, temp_v1_5) = 0x0E000000;
        sp2C = temp_v1_5;
        result5 = frame.call(func_8006E39C, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 9);
        MEM_W(4, sp2C) = result5 & 0xFFFFFF;
        break;
    }
    temp_v1_6 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_v1_6 + 8;
    MEM_W(0, temp_v1_6) = 0x0E000000;
    sp28 = temp_v1_6;
    result6 = frame.call(func_8006E18C, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 0, 0);
    MEM_W(4, sp28) = result6 & 0xFFFFFF;
    temp_v0 = frame.call(func_8002D198, 0xC);
    temp_v1_7 = MEM_W(0, D_8007ED84);
    MEM_W(0, D_8007ED84) = temp_v1_7 + 8;
    MEM_W(0, temp_v1_7) = 0x0E000000;
    MEM_W(4, temp_v1_7) = temp_v0 & 0xFFFFFF;
    if (MEM_W(0, D_80099C60) != 0) {
        temp_t2 = arg2 * 2;
        temp_a0 = temp_v0 + 8;
        if (MEM_BU(0x1c, arg0) == 0) {
            MEM_W(0, temp_v0) = ((((MEM_W(4, arg0) + arg1) * 4) & 0xFFF) << 0xC) | 0xE4000000 | (((temp_t2 + MEM_W(8, arg0) * 2) * 4) & 0xFFF);
            temp_a0_2 = temp_v0 + 8;
            MEM_W(4, temp_v0) = (((arg1 * 4) & 0xFFF) << 0xC) | ((temp_t2 * 4) & 0xFFF);
            MEM_W(8, temp_v0) = 0xE1000000;
            temp_a0_3 = temp_a0_2 + 8;
            if (uint8_t(arg3) != 0) {
                var_a1 = (0x400 - MEM_W(4, arg0)) * 0x10;
            } else {
                var_a1 = 0;
            }
            if (uint8_t(arg4) == 0) {
                var_v0 = (0x80 - MEM_W(8, arg0)) * 0x10;
            } else {
                var_v0 = 0;
            }
            MEM_W(4, temp_a0_2) = (var_v0 & 0xFFFF) | (var_a1 << 0x10);
            MEM_W(8, temp_a0_2) = 0xF1000000;
            var_a0 = temp_a0_3 + 8;
            MEM_W(4, temp_a0_3) = 0x02000100;
        } else {
            MEM_W(0, temp_v0) = ((((MEM_W(4, arg0) + arg1) * 4) & 0xFFF) << 0xC) | 0xE4000000 | (((temp_t2 + MEM_W(8, arg0)) * 4) & 0xFFF);
            MEM_W(4, temp_v0) = (((arg1 * 4) & 0xFFF) << 0xC) | ((temp_t2 * 4) & 0xFFF);
            MEM_W(8, temp_v0) = 0xE1000000;
            temp_a0_4 = temp_a0 + 8;
            if (uint8_t(arg3) != 0) {
                var_a1_2 = (0x400 - MEM_W(4, arg0)) * 0x10;
            } else {
                var_a1_2 = 0;
            }
            if (uint8_t(arg4) == 0) {
                var_v0_2 = (0x80 - MEM_W(8, arg0)) * 0x10;
            } else {
                var_v0_2 = 0;
            }
            MEM_W(4, temp_a0) = (var_v0_2 & 0xFFFF) | (var_a1_2 << 0x10);
            MEM_W(8, temp_a0) = 0xF1000000;
            var_a0 = temp_a0_4 + 8;
            MEM_W(4, temp_a0_4) = 0x02000200;
        }
    } else {
        MEM_W(0, temp_v0) = ((((MEM_W(4, arg0) + arg1) * 4) & 0xFFF) << 0xC) | 0xE4000000 | (((arg2 + MEM_W(8, arg0)) * 4) & 0xFFF);
        temp_a0_5 = temp_v0 + 8;
        MEM_W(4, temp_v0) = (((arg1 * 4) & 0xFFF) << 0xC) | ((arg2 * 4) & 0xFFF);
        MEM_W(8, temp_v0) = 0xE1000000;
        temp_a0_6 = temp_a0_5 + 8;
        if (uint8_t(arg3) != 0) {
            var_a1_3 = (0x400 - MEM_W(4, arg0)) * 0x10;
        } else {
            var_a1_3 = 0;
        }
        if (uint8_t(arg4) == 0) {
            var_v0_3 = (0x80 - MEM_W(8, arg0)) * 0x10;
        } else {
            var_v0_3 = 0;
        }
        MEM_W(4, temp_a0_5) = (var_v0_3 & 0xFFFF) | (var_a1_3 << 0x10);
        MEM_W(8, temp_a0_5) = 0xF1000000;
        var_a0 = temp_a0_6 + 8;
        MEM_W(4, temp_a0_6) = 0x02000200;
    }
    MEM_W(0, var_a0) = 0xE7000000;
    MEM_W(4, var_a0) = 0;
    MEM_W(8, var_a0) = 0xDF000000;
    MEM_W(0xc, var_a0) = 0;
}

extern "C" void func_8006D22C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x60);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, sp5C = 0, sp58 = 0, sp24 = 0, sp20 = 0, temp_t5_2 = 0, temp_t6_2 = 0, temp_t6_3 = 0, temp_t6_5 = 0, temp_t7_2 = 0, temp_t8 = 0, temp_t8_3 = 0, temp_t8_5 = 0, temp_t8_6 = 0, temp_t9 = 0, temp_t9_2 = 0, temp_t9_3 = 0, var_a1 = 0, var_a1_2 = 0, var_a1_3 = 0, var_a1_4 = 0, var_a1_5 = 0, var_a1_6 = 0, var_a1_7 = 0, var_a1_8 = 0, var_v1 = 0, var_v1_10 = 0, var_v1_11 = 0, var_v1_2 = 0, var_v1_4 = 0, var_v1_5 = 0, var_v1_7 = 0, var_v1_8 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_5 = 0, temp_v1_6 = 0, temp_v1_7 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_a1_3 = 0, temp_a1_4 = 0, temp_a2 = 0, temp_a2_2 = 0, temp_a2_3 = 0, temp_a2_4 = 0, temp_t1 = 0, temp_t1_2 = 0, temp_t1_3 = 0, temp_t1_4 = 0, temp_t5 = 0, temp_t6 = 0, temp_t6_4 = 0, temp_t7 = 0, temp_t7_3 = 0, temp_t7_4 = 0, temp_t8_2 = 0, temp_t8_4 = 0, temp_t8_7 = 0, temp_t9_4 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0, var_a0 = 0, var_a0_2 = 0, var_a0_3 = 0, var_a0_4 = 0, var_v1_12 = 0, var_v1_3 = 0, var_v1_6 = 0, var_v1_9 = 0, temp_a3 = 0, temp_a3_2 = 0, temp_a3_3 = 0, temp_a3_4 = 0, temp_a3_5 = 0, temp_a3_6 = 0, temp_a3_7 = 0, temp_t2 = 0, var_a3 = 0;
    temp_v1 = MEM_W(0x10, arg0);
    switch (temp_v1) {
    case 1:
        temp_v1_2 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_2 + 8;
        MEM_W(0, temp_v1_2) = 0x0E000000;
        temp_a2 = MEM_W(8, arg0);
        temp_a1 = MEM_W(4, arg0);
        sp5C = temp_v1_2;
        result1 = frame.call(func_8006E18C, arg0, temp_a1, temp_a2, 0, 0);
        MEM_W(4, sp5C) = result1 & 0xFFFFFF;
        temp_v1_3 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_3 + 8;
        MEM_W(0, temp_v1_3) = 0x0E000000;
        temp_a2_2 = MEM_W(8, arg0);
        temp_a1_2 = MEM_W(4, arg0);
        sp58 = temp_v1_3;
        result2 = frame.call(func_8006E99C, arg0, temp_a1_2, temp_a2_2, 9);
        MEM_W(4, sp58) = result2 & 0xFFFFFF;
        temp_v0 = frame.call(func_8002D198, 8);
        temp_v1_4 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_4 + 8;
        MEM_W(4, temp_v1_4) = temp_v0 & 0xFFFFFF;
        MEM_W(0, temp_v1_4) = 0x0E000000;
        if (MEM_W(0, D_80099C60) != 0) {
            temp_t6 = arg2 * 2;
            if (MEM_BU(0x1c, arg0) == 0) {
                temp_a3 = temp_v0 + 8;
                temp_t6_2 = int16_t((arg1 + arg4) * 4);
                if (temp_t6_2 > 0) {
                    var_a1 = temp_t6_2;
                } else {
                    var_a1 = 0;
                }
                temp_t1 = temp_t6 * 4;
                temp_t6_3 = int16_t((MEM_W(8, arg0) * 2 + temp_t6) * 4);
                if (temp_t6_3 > 0) {
                    var_v1 = temp_t6_3;
                } else {
                    var_v1 = 0;
                }
                temp_t9 = int16_t(arg1 * 4);
                MEM_W(0, temp_v0) = (var_v1 & 0xFFF) | 0xE4000000 | ((var_a1 & 0xFFF) << 0xC);
                if (temp_t9 > 0) {
                    var_a1_2 = temp_t9;
                } else {
                    var_a1_2 = 0;
                }
                if (int16_t(temp_t1) > 0) {
                    var_v1_2 = int16_t(temp_t1);
                } else {
                    var_v1_2 = 0;
                }
                MEM_W(4, temp_v0) = (var_v1_2 & 0xFFF) | ((var_a1_2 & 0xFFF) << 0xC);
                MEM_W(8, temp_v0) = 0xE1000000;
                temp_a3_2 = temp_a3 + 8;
                if (temp_t9 < 0) {
                    temp_t6_4 = temp_t9 << 9 >> 7;
                    if (temp_t6_4 < 0) {
                        var_a0 = temp_t6_4;
                    } else {
                        var_a0 = 0;
                    }
                } else {
                    var_a0 = 0;
                }
                var_v1_3 = 0;
                if (temp_t6 & 0x20000000) {
                    temp_t5 = int16_t(temp_t1) << 8 >> 7;
                    if (temp_t5 < 0) {
                        var_v1_3 = temp_t5;
                    } else {
                        var_v1_3 = 0;
                    }
                }
                MEM_W(4, temp_a3) = (((0x80 - MEM_W(8, arg0)) * 0x10 - var_v1_3) & 0xFFFF) | ((arg3 * 0x10 - var_a0) << 0x10);
                MEM_W(8, temp_a3) = 0xF1000000;
                var_a3 = temp_a3_2 + 8;
                MEM_W(4, temp_a3_2) = 0x02000100;
            } else {
                temp_a3_3 = temp_v0 + 8;
                temp_t6_5 = int16_t((arg1 + arg4) * 4);
                if (temp_t6_5 > 0) {
                    var_a1_3 = temp_t6_5;
                } else {
                    var_a1_3 = 0;
                }
                temp_t1_2 = temp_t6 * 4;
                temp_t8 = int16_t((MEM_W(8, arg0) + temp_t6) * 4);
                if (temp_t8 > 0) {
                    var_v1_4 = temp_t8;
                } else {
                    var_v1_4 = 0;
                }
                temp_t9_2 = int16_t(arg1 * 4);
                MEM_W(0, temp_v0) = (var_v1_4 & 0xFFF) | 0xE4000000 | ((var_a1_3 & 0xFFF) << 0xC);
                if (temp_t9_2 > 0) {
                    var_a1_4 = temp_t9_2;
                } else {
                    var_a1_4 = 0;
                }
                if (int16_t(temp_t1_2) > 0) {
                    var_v1_5 = int16_t(temp_t1_2);
                } else {
                    var_v1_5 = 0;
                }
                MEM_W(4, temp_v0) = (var_v1_5 & 0xFFF) | ((var_a1_4 & 0xFFF) << 0xC);
                MEM_W(8, temp_v0) = 0xE1000000;
                temp_a3_4 = temp_a3_3 + 8;
                if (temp_t9_2 < 0) {
                    temp_t8_2 = temp_t9_2 << 9 >> 7;
                    if (temp_t8_2 < 0) {
                        var_a0_2 = temp_t8_2;
                    } else {
                        var_a0_2 = 0;
                    }
                } else {
                    var_a0_2 = 0;
                }
                var_v1_6 = 0;
                if (temp_t6 & 0x20000000) {
                    temp_t7 = int16_t(temp_t1_2) << 9 >> 7;
                    if (temp_t7 < 0) {
                        var_v1_6 = temp_t7;
                    } else {
                        var_v1_6 = 0;
                    }
                }
                MEM_W(4, temp_a3_3) = (((0x80 - MEM_W(8, arg0)) * 0x10 - var_v1_6) & 0xFFFF) | ((arg3 * 0x10 - var_a0_2) << 0x10);
                MEM_W(8, temp_a3_3) = 0xF1000000;
                var_a3 = temp_a3_4 + 8;
                MEM_W(4, temp_a3_4) = 0x02000200;
            }
        } else {
            temp_t7_2 = int16_t((arg1 + arg4) * 4);
            temp_a3_5 = temp_v0 + 8;
            if (temp_t7_2 > 0) {
                var_a1_5 = temp_t7_2;
            } else {
                var_a1_5 = 0;
            }
            temp_t1_3 = arg2 * 4;
            temp_t8_3 = int16_t((MEM_W(8, arg0) + arg2) * 4);
            if (temp_t8_3 > 0) {
                var_v1_7 = temp_t8_3;
            } else {
                var_v1_7 = 0;
            }
            MEM_W(0, temp_v0) = (var_v1_7 & 0xFFF) | 0xE4000000 | ((var_a1_5 & 0xFFF) << 0xC);
            temp_t9_3 = int16_t(arg1 * 4);
            if (temp_t9_3 > 0) {
                var_a1_6 = temp_t9_3;
            } else {
                var_a1_6 = 0;
            }
            if (int16_t(temp_t1_3) > 0) {
                var_v1_8 = int16_t(temp_t1_3);
            } else {
                var_v1_8 = 0;
            }
            MEM_W(4, temp_v0) = (var_v1_8 & 0xFFF) | ((var_a1_6 & 0xFFF) << 0xC);
            MEM_W(8, temp_v0) = 0xE1000000;
            temp_a3_6 = temp_a3_5 + 8;
            if (temp_t9_3 < 0) {
                temp_t7_3 = temp_t9_3 << 9 >> 7;
                if (temp_t7_3 < 0) {
                    var_a0_3 = temp_t7_3;
                } else {
                    var_a0_3 = 0;
                }
            } else {
                var_a0_3 = 0;
            }
            var_v1_9 = 0;
            if (arg2 & 0x20000000) {
                temp_t8_4 = int16_t(temp_t1_3) << 9 >> 7;
                if (temp_t8_4 < 0) {
                    var_v1_9 = temp_t8_4;
                } else {
                    var_v1_9 = 0;
                }
            }
            MEM_W(4, temp_a3_5) = (((0x80 - MEM_W(8, arg0)) * 0x10 - var_v1_9) & 0xFFFF) | ((arg3 * 0x10 - var_a0_3) << 0x10);
            MEM_W(8, temp_a3_5) = 0xF1000000;
            var_a3 = temp_a3_6 + 8;
            MEM_W(4, temp_a3_6) = 0x02000200;
        }
        MEM_W(0, var_a3) = 0xDF000000;
        MEM_W(4, var_a3) = 0;
        return;
    case 3:
        temp_v1_5 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_5 + 8;
        MEM_W(0, temp_v1_5) = 0x0E000000;
        temp_a2_3 = MEM_W(8, arg0);
        temp_a1_3 = MEM_W(4, arg0);
        sp24 = temp_v1_5;
        result3 = frame.call(func_8006E18C, arg0, temp_a1_3, temp_a2_3, 0, 0);
        MEM_W(4, sp24) = result3 & 0xFFFFFF;
        temp_v1_6 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_6 + 8;
        MEM_W(0, temp_v1_6) = 0x0E000000;
        temp_a2_4 = MEM_W(8, arg0);
        temp_a1_4 = MEM_W(4, arg0);
        sp20 = temp_v1_6;
        result4 = frame.call(func_8006E4E4, arg0, temp_a1_4, temp_a2_4, 8);
        MEM_W(4, sp20) = result4 & 0xFFFFFF;
        temp_v0_2 = frame.call(func_8002D198, 8);
        temp_v1_7 = MEM_W(0, D_8007ED84);
        MEM_W(0, D_8007ED84) = temp_v1_7 + 8;
        MEM_W(0, temp_v1_7) = 0x0E000000;
        MEM_W(4, temp_v1_7) = temp_v0_2 & 0xFFFFFF;
        temp_t9_4 = arg2 * 2;
        temp_t8_5 = int16_t((arg1 + arg4) * 4);
        temp_t1_4 = temp_t9_4 * 4;
        if (temp_t8_5 > 0) {
            var_a1_7 = temp_t8_5;
        } else {
            var_a1_7 = 0;
        }
        temp_t2 = temp_v0_2 + 8;
        temp_t8_6 = int16_t((MEM_W(8, arg0) * 2 + temp_t9_4) * 4);
        if (temp_t8_6 > 0) {
            var_v1_10 = temp_t8_6;
        } else {
            var_v1_10 = 0;
        }
        temp_t5_2 = int16_t(arg1 * 4);
        MEM_W(0, temp_v0_2) = (var_v1_10 & 0xFFF) | 0xE4000000 | ((var_a1_7 & 0xFFF) << 0xC);
        if (temp_t5_2 > 0) {
            var_a1_8 = temp_t5_2;
        } else {
            var_a1_8 = 0;
        }
        if (int16_t(temp_t1_4) > 0) {
            var_v1_11 = int16_t(temp_t1_4);
        } else {
            var_v1_11 = 0;
        }
        MEM_W(4, temp_v0_2) = (var_v1_11 & 0xFFF) | ((var_a1_8 & 0xFFF) << 0xC);
        MEM_W(8, temp_v0_2) = 0xE1000000;
        temp_a3_7 = temp_t2 + 8;
        if (temp_t5_2 < 0) {
            temp_t8_7 = temp_t5_2 << 9 >> 7;
            if (temp_t8_7 < 0) {
                var_a0_4 = temp_t8_7;
            } else {
                var_a0_4 = 0;
            }
        } else {
            var_a0_4 = 0;
        }
        if (temp_t9_4 & 0x20000000) {
            temp_t7_4 = int16_t(temp_t1_4) << 8 >> 7;
            if (temp_t7_4 < 0) {
                var_v1_12 = temp_t7_4;
            } else {
                var_v1_12 = 0;
            }
        } else {
            var_v1_12 = 0;
        }
        MEM_W(4, temp_t2) = (((0x80 - MEM_W(8, arg0)) * 0x10 - var_v1_12) & 0xFFFF) | ((arg3 * 0x10 - var_a0_4) << 0x10);
        MEM_W(8, temp_t2) = 0xF1000000;
        MEM_W(4, temp_a3_7) = 0x02000100;
        MEM_W(8, temp_a3_7) = 0xDF000000;
        MEM_W(0xc, temp_a3_7) = 0;
        return;
    default:
        frame.call(func_8006F63C, D_800A18E8);
        return;
    }
}

extern "C" void func_8006DA18(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0xd8);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, spB0 = 0, spAC = 0, sp68 = 0, sp4C = 0, temp_a3 = 0, temp_a3_2 = 0, temp_a3_3 = 0, temp_t6 = 0, temp_t7 = 0, temp_t9_2 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, var_a0 = 0, var_a0_2 = 0, var_a0_3 = 0, var_a0_4 = 0, var_a0_5 = 0, var_a0_6 = 0, var_a1_2 = 0, var_a1_3 = 0, var_a1_5 = 0, var_a1_6 = 0, var_a1_8 = 0, var_a1_9 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, temp_a2 = 0, temp_a2_2 = 0, temp_a2_3 = 0, temp_t3 = 0, temp_t3_2 = 0, temp_t3_3 = 0, temp_t6_2 = 0, temp_t7_2 = 0, temp_t8_2 = 0, temp_t8_3 = 0, temp_t8_4 = 0, temp_t9 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, var_a1 = 0, var_a1_10 = 0, var_a1_4 = 0, var_a1_7 = 0, var_a2 = 0, var_a2_2 = 0, var_a2_3 = 0, var_fp = 0, var_s0 = 0, var_s1 = 0, var_t4 = 0, var_t5 = 0, temp_t0 = 0, temp_t0_10 = 0, temp_t0_11 = 0, temp_t0_12 = 0, temp_t0_2 = 0, temp_t0_3 = 0, temp_t0_4 = 0, temp_t0_5 = 0, temp_t0_6 = 0, temp_t0_7 = 0, temp_t0_8 = 0, temp_t0_9 = 0, temp_v1 = 0, var_t0 = 0;
    uint32_t temp_t8 = 0;
    var_fp = arg2;
    if (arg4 != 0) {
        if (MEM_W(0, D_80099C60) != 0) {
            var_fp *= 2;
        }
        temp_t8 = U32(MEM_W(0x10, arg0));
        switch (temp_t8) {
        case 0:
            temp_t0 = MEM_W(0, D_8007ED84);
            MEM_W(0, D_8007ED84) = temp_t0 + 8;
            MEM_W(0, temp_t0) = 0x0E000000;
            result1 = frame.call(func_8006E39C, arg0, arg4, arg5, 6);
            MEM_W(4, temp_t0) = result1 & 0xFFFFFF;
            break;
        case 1:
            temp_t0_2 = MEM_W(0, D_8007ED84);
            MEM_W(0, D_8007ED84) = temp_t0_2 + 8;
            MEM_W(0, temp_t0_2) = 0x0E000000;
            temp_v0 = frame.call(func_8006E99C, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 9);
            MEM_W(4, temp_t0_2) = temp_v0 & 0xFFFFFF;
            break;
        case 2:
            temp_t0_3 = MEM_W(0, D_8007ED84);
            MEM_W(0, D_8007ED84) = temp_t0_3 + 8;
            MEM_W(0, temp_t0_3) = 0x0E000000;
            temp_v0_2 = frame.call(func_8006EB8C, arg0, MEM_W(4, arg0), MEM_W(8, arg0), 9);
            MEM_W(4, temp_t0_3) = temp_v0_2 & 0xFFFFFF;
            break;
        case 3:
            temp_t0_4 = MEM_W(0, D_8007ED84);
            MEM_W(0, D_8007ED84) = temp_t0_4 + 8;
            MEM_W(0, temp_t0_4) = 0x0E000000;
            result2 = frame.call(func_8006E4E4, arg0, arg4, arg5, 9);
            MEM_W(4, temp_t0_4) = result2 & 0xFFFFFF;
            break;
        case 4:
            temp_t0_5 = MEM_W(0, D_8007ED84);
            MEM_W(0, D_8007ED84) = temp_t0_5 + 8;
            MEM_W(0, temp_t0_5) = 0x0E000000;
            result3 = frame.call(func_8006E740, arg0, arg4, arg5, 9);
            MEM_W(4, temp_t0_5) = result3 & 0xFFFFFF;
            break;
        default:
            break;
        }
        var_s0 = 0;
        var_s1 = 0;
        var_t4 = 0;
        if (arg3 > 0) {
            var_t5 = (0x80 - arg5) * 0x10;
            sp68 = arg4 * (MEM_W(4, arg0) / arg4);
            do {
                var_a1 = arg4;
                if (var_s0 == sp68) {
                    var_s0 = 0;
                    var_s1 += arg5;
                }
                temp_v1 = MEM_W(0, D_8007ED84);
                MEM_W(0, D_8007ED84) = temp_v1 + 8;
                MEM_W(0, temp_v1) = 0x0E000000;
                if (arg3 == 1) {
                    var_a1 = MEM_W(4, arg0);
                }
                spAC = temp_v1;
                spB0 = var_t4;
                sp4C = var_t5;
                result4 = frame.call(func_8006E18C, arg0, var_a1, arg5, var_s0, var_s1);
                MEM_W(4, temp_v1) = result4 & 0xFFFFFF;
                temp_v0_3 = frame.call(func_8002D198, 0xB);
                temp_t0_6 = MEM_W(0, D_8007ED84);
                MEM_W(0, D_8007ED84) = temp_t0_6 + 8;
                MEM_W(0, temp_t0_6) = 0x0E000000;
                MEM_W(4, temp_t0_6) = temp_v0_3 & 0xFFFFFF;
                temp_t0_7 = temp_v0_3 + 8;
                if (MEM_W(0, D_80099C60) != 0) {
                    temp_t0_8 = temp_v0_3 + 8;
                    temp_a0 = var_fp + var_s1;
                    if (MEM_BU(0x1c, arg0) == 0) {
                        temp_t0_9 = temp_v0_3 + 8;
                        temp_a2 = arg1 + var_s0;
                        temp_a0_2 = var_s1 * 2 + var_fp;
                        temp_v1_2 = int16_t((temp_a2 + arg4) * 4);
                        temp_t3 = temp_a0_2 * 4;
                        temp_a3 = int16_t((temp_a0_2 + arg5 * 2) * 4);
                        if (temp_v1_2 > 0) {
                            var_a0 = temp_v1_2;
                        } else {
                            var_a0 = 0;
                        }
                        if (temp_a3 > 0) {
                            var_a1_2 = temp_a3;
                        } else {
                            var_a1_2 = 0;
                        }
                        temp_t6 = int16_t(temp_a2 * 4);
                        MEM_W(0, temp_v0_3) = (var_a1_2 & 0xFFF) | 0xE4000000 | ((var_a0 & 0xFFF) << 0xC);
                        if (temp_t6 > 0) {
                            var_a0_2 = temp_t6;
                        } else {
                            var_a0_2 = 0;
                        }
                        if (int16_t(temp_t3) > 0) {
                            var_a1_3 = int16_t(temp_t3);
                        } else {
                            var_a1_3 = 0;
                        }
                        MEM_W(4, temp_v0_3) = (var_a1_3 & 0xFFF) | ((var_a0_2 & 0xFFF) << 0xC);
                        MEM_W(8, temp_v0_3) = 0xE1000000;
                        temp_t0_10 = temp_t0_9 + 8;
                        if (temp_t6 < 0) {
                            temp_t9 = temp_t6 << 9 >> 7;
                            if (temp_t9 < 0) {
                                var_a2 = temp_t9;
                            } else {
                                var_a2 = 0;
                            }
                        } else {
                            var_a2 = 0;
                        }
                        var_a1_4 = 0;
                        if (temp_a0_2 & 0x20000000) {
                            temp_t8_2 = int16_t(temp_t3) << 8 >> 7;
                            if (temp_t8_2 < 0) {
                                var_a1_4 = temp_t8_2;
                            } else {
                                var_a1_4 = 0;
                            }
                        }
                        MEM_W(4, temp_t0_9) = ((var_t5 - var_a1_4) & 0xFFFF) | (var_a2 * -0x10000);
                        MEM_W(8, temp_t0_9) = 0xF1000000;
                        var_t0 = temp_t0_10 + 8;
                        MEM_W(4, temp_t0_10) = 0x02000100;
                    } else {
                        temp_t3_2 = temp_a0 * 4;
                        temp_a2_2 = arg1 + var_s0;
                        temp_v1_3 = int16_t((temp_a2_2 + arg4) * 4);
                        temp_a3_2 = int16_t((temp_a0 + arg5) * 4);
                        if (temp_v1_3 > 0) {
                            var_a0_3 = temp_v1_3;
                        } else {
                            var_a0_3 = 0;
                        }
                        if (temp_a3_2 > 0) {
                            var_a1_5 = temp_a3_2;
                        } else {
                            var_a1_5 = 0;
                        }
                        temp_t7 = int16_t(temp_a2_2 * 4);
                        MEM_W(0, temp_v0_3) = (var_a1_5 & 0xFFF) | 0xE4000000 | ((var_a0_3 & 0xFFF) << 0xC);
                        if (temp_t7 > 0) {
                            var_a0_4 = temp_t7;
                        } else {
                            var_a0_4 = 0;
                        }
                        if (int16_t(temp_t3_2) > 0) {
                            var_a1_6 = int16_t(temp_t3_2);
                        } else {
                            var_a1_6 = 0;
                        }
                        MEM_W(4, temp_v0_3) = (var_a1_6 & 0xFFF) | ((var_a0_4 & 0xFFF) << 0xC);
                        MEM_W(8, temp_v0_3) = 0xE1000000;
                        temp_t0_11 = temp_t0_8 + 8;
                        if (temp_t7 < 0) {
                            temp_t6_2 = temp_t7 << 9 >> 7;
                            if (temp_t6_2 < 0) {
                                var_a2_2 = temp_t6_2;
                            } else {
                                var_a2_2 = 0;
                            }
                        } else {
                            var_a2_2 = 0;
                        }
                        var_a1_7 = 0;
                        if (temp_a0 & 0x20000000) {
                            temp_t8_3 = int16_t(temp_t3_2) << 9 >> 7;
                            if (temp_t8_3 < 0) {
                                var_a1_7 = temp_t8_3;
                            } else {
                                var_a1_7 = 0;
                            }
                        }
                        MEM_W(4, temp_t0_8) = ((var_t5 - var_a1_7) & 0xFFFF) | (var_a2_2 * -0x10000);
                        MEM_W(8, temp_t0_8) = 0xF1000000;
                        var_t0 = temp_t0_11 + 8;
                        MEM_W(4, temp_t0_11) = 0x02000200;
                    }
                } else {
                    temp_a2_3 = arg1 + var_s0;
                    temp_a0_3 = var_fp + var_s1;
                    temp_t3_3 = temp_a0_3 * 4;
                    temp_v1_4 = int16_t((temp_a2_3 + arg4) * 4);
                    temp_a3_3 = int16_t((temp_a0_3 + arg5) * 4);
                    if (temp_v1_4 > 0) {
                        var_a0_5 = temp_v1_4;
                    } else {
                        var_a0_5 = 0;
                    }
                    if (temp_a3_3 > 0) {
                        var_a1_8 = temp_a3_3;
                    } else {
                        var_a1_8 = 0;
                    }
                    temp_t9_2 = int16_t(temp_a2_3 * 4);
                    MEM_W(0, temp_v0_3) = (var_a1_8 & 0xFFF) | 0xE4000000 | ((var_a0_5 & 0xFFF) << 0xC);
                    if (temp_t9_2 > 0) {
                        var_a0_6 = temp_t9_2;
                    } else {
                        var_a0_6 = 0;
                    }
                    if (int16_t(temp_t3_3) > 0) {
                        var_a1_9 = int16_t(temp_t3_3);
                    } else {
                        var_a1_9 = 0;
                    }
                    MEM_W(4, temp_v0_3) = (var_a1_9 & 0xFFF) | ((var_a0_6 & 0xFFF) << 0xC);
                    MEM_W(8, temp_v0_3) = 0xE1000000;
                    temp_t0_12 = temp_t0_7 + 8;
                    if (temp_t9_2 < 0) {
                        temp_t7_2 = temp_t9_2 << 9 >> 7;
                        if (temp_t7_2 < 0) {
                            var_a2_3 = temp_t7_2;
                        } else {
                            var_a2_3 = 0;
                        }
                    } else {
                        var_a2_3 = 0;
                    }
                    var_a1_10 = 0;
                    if (temp_a0_3 & 0x20000000) {
                        temp_t8_4 = int16_t(temp_t3_3) << 9 >> 7;
                        if (temp_t8_4 < 0) {
                            var_a1_10 = temp_t8_4;
                        } else {
                            var_a1_10 = 0;
                        }
                    }
                    MEM_W(4, temp_t0_7) = ((var_t5 - var_a1_10) & 0xFFFF) | (var_a2_3 * -0x10000);
                    MEM_W(8, temp_t0_7) = 0xF1000000;
                    var_t0 = temp_t0_12 + 8;
                    MEM_W(4, temp_t0_12) = 0x02000200;
                }
                var_s0 += arg4;
                MEM_W(0, var_t0) = 0xDF000000;
                MEM_W(4, var_t0) = 0;
                ++var_t4;
            } while (var_t4 != arg3);
        }
    }
}

extern "C" void func_8006E18C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x30);
    int32_t sp2C = 0, sp28 = 0, sp24 = 0, sp20 = 0, temp_t1 = 0, temp_t3 = 0, temp_v0 = 0, temp_v1 = 0, var_a3 = 0, var_s1 = 0, var_t0 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_5 = 0;
    uint32_t temp_a2 = 0, temp_t6 = 0;
    var_s1 = arg3;
    temp_v0 = frame.call(func_8002D198, 0xE);
    temp_t6 = U32(MEM_W(0x10, arg0));
    temp_v1 = temp_v0;
    temp_t3 = temp_v0;
    switch (temp_t6) {
    case 0:
        var_a3 = MEM_W(4, arg0);
        var_t0 = arg1 >> 2;
        break;
    case 1:
    case 2:
    case 3:
        var_t0 = arg1 >> 4;
        var_a3 = MEM_W(4, arg0) >> 2;
        break;
    case 4:
        var_t0 = arg1 >> 3;
        var_a3 = MEM_W(4, arg0) >> 1;
        break;
    default:
        sp2C = temp_v1;
        sp24 = 0;
        sp20 = 0;
        sp28 = temp_t3;
        frame.call(func_8006F63C, D_800A1918);
        var_a3 = 0;
        var_t0 = 0;
        break;
    }
    MEM_W(0, temp_v1) = ((var_a3 - 1) & 0xFFF) | 0xFD100000;
    temp_v1_2 = temp_v1 + 8;
    MEM_W(4, temp_v1) = MEM_W(0, arg0);
    MEM_W(8, temp_v1) = 0xE8000000;
    temp_v1_3 = temp_v1_2 + 8;
    MEM_W(4, temp_v1_2) = 0;
    temp_v1_4 = temp_v1_3 + 8;
    MEM_W(8, temp_v1_2) = ((var_t0 & 0x1FF) << 9) | 0xF5100000;
    MEM_W(4, temp_v1_3) = 0x0709BE7F;
    temp_a2 = U32(MEM_W(0x10, arg0));
    temp_t1 = MEM_W(8, arg0) - arg2 - arg4;
    switch (temp_a2) {
    case 1:
    case 2:
    case 3:
        var_s1 = var_s1 >> 2;
        break;
    case 4:
        var_s1 = var_s1 >> 1;
        break;
    }
    MEM_W(8, temp_v1_3) = 0xE6000000;
    MEM_W(4, temp_v1_4) = 0;
    temp_v1_5 = temp_v1_4 + 8;
    MEM_W(8, temp_v1_4) = (((var_s1 * 4) & 0xFFF) << 0xC) | 0xF4000000 | ((temp_t1 * 4) & 0xFFF);
    MEM_W(4, temp_v1_5) = ((((var_s1 + arg1 - 1) * 4) & 0xFFF) << 0xC) | 0x07000000 | (((temp_t1 + arg2 - 1) * 4) & 0xFFF);
    MEM_W(8, temp_v1_5) = 0xDF000000;
    MEM_W(0xc, temp_v1_5) = 0;
    ctx->r2 = temp_t3;
}

extern "C" void func_8006E39C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_8002D198, 0x10);
    MEM_W(0, temp_v0) = 0xE7000000;
    MEM_W(4, temp_v0) = 0;
    MEM_W(8, temp_v0) = 0xE3000A01;
    MEM_W(0xc, temp_v0) = 0;
    MEM_W(0x10, temp_v0) = 0xFCFFFFFF;
    MEM_W(0x14, temp_v0) = 0xFFFCF279;
    MEM_W(0x18, temp_v0) = 0xE2001E01;
    MEM_W(0x1c, temp_v0) = 0;
    MEM_W(0x20, temp_v0) = 0xE200001C;
    MEM_W(0x24, temp_v0) = 0x504240;
    MEM_W(0x2c, temp_v0) = 0xE00;
    MEM_W(0x28, temp_v0) = 0xDE000000;
    MEM_W(0x30, temp_v0) = 0xE3001201;
    MEM_W(0x34, temp_v0) = 0;
    MEM_W(0x38, temp_v0) = 0xE3001001;
    MEM_W(0x3c, temp_v0) = 0;
    MEM_W(0x40, temp_v0) = 0xE3000C00;
    MEM_W(0x44, temp_v0) = 0;
    MEM_W(0x48, temp_v0) = 0xE8000000;
    MEM_W(0x4c, temp_v0) = 0;
    MEM_W(0x50, temp_v0) = (((arg1 >> 2) & 0x1FF) << 9) | 0xF5100000;
    MEM_W(0x54, temp_v0) = ((uint8_t(arg3) & 0xF) * 0x10) | 0x5BD00 | 0xF;
    MEM_W(0x58, temp_v0) = 0xF2000000;
    MEM_W(0x5c, temp_v0) = (((arg1 * 0x10) & 0xFFF) << 0xC) | ((arg2 * 0x10) & 0xFFF);
    MEM_W(0x60, temp_v0) = 0xDF000000;
    MEM_W(0x64, temp_v0) = 0;
    ctx->r2 = temp_v0;
}

extern "C" void func_8006E4E4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_v1 = 0;
    const int32_t temp_v0 = frame.call(func_8002D198, 0x18);
    const int32_t temp_t0 = temp_v0;
    MEM_W(0, temp_v0) = 0xFD100000;
    MEM_W(4, temp_v0) = MEM_W(0x18, arg0);
    MEM_W(8, temp_v0) = 0xE8000000;
    MEM_W(0xc, temp_v0) = 0;
    MEM_W(0x14, temp_v0) = 0x07000000;
    MEM_W(0x10, temp_v0) = 0xF5000100;
    MEM_W(0x18, temp_v0) = 0xE6000000;
    MEM_W(0x1c, temp_v0) = 0;
    MEM_W(0x20, temp_v0) = 0xF0000000;
    MEM_W(0x24, temp_v0) = 0x0703C000;
    MEM_W(0x28, temp_v0) = 0xE7000000;
    MEM_W(0x2c, temp_v0) = 0;
    MEM_W(0x30, temp_v0) = 0xE7000000;
    MEM_W(0x34, temp_v0) = 0;
    MEM_W(0x38, temp_v0) = 0xE3000A01;
    const int32_t temp_a0 = temp_v0 + 0x40;
    MEM_W(0x3c, temp_v0) = 0;
    if (MEM_BU(0x17, arg0) != 0) {
        MEM_W(0x40, temp_v0) = 0xFC157E2A;
        MEM_W(4, temp_a0) = 0xFFFDFCFE;
        const int32_t temp_v1 = temp_a0 + 8;
        MEM_W(8, temp_a0) = 0xFA000000;
        const int32_t temp_t4 = MEM_BU(0x14, arg0);
        var_v1 = temp_v1 + 8;
        MEM_W(4, temp_v1) = MEM_BU(0x16, arg0) | (temp_t4 << 0x18) | (temp_t4 << 0x10) | (temp_t4 << 8);
    } else {
        MEM_W(0x40, temp_v0) = 0xFCFFFFFF;
        MEM_W(4, temp_a0) = 0xFFFCF279;
        var_v1 = temp_a0 + 8;
    }
    MEM_W(0, var_v1) = 0xE200001C;
    MEM_W(4, var_v1) = 0x0F0A4000;
    const int32_t temp_v1_2 = var_v1 + 8;
    MEM_W(4, temp_v1_2) = 0xE00;
    MEM_W(8, var_v1) = 0xDE000000;
    const int32_t temp_v1_3 = temp_v1_2 + 8;
    MEM_W(8, temp_v1_2) = 0xE3001201;
    MEM_W(4, temp_v1_3) = 0;
    const int32_t temp_v1_4 = temp_v1_3 + 8;
    MEM_W(4, temp_v1_4) = 0x8000;
    MEM_W(8, temp_v1_3) = 0xE3001001;
    const int32_t temp_v1_5 = temp_v1_4 + 8;
    MEM_W(8, temp_v1_4) = 0xE3000F00;
    MEM_W(4, temp_v1_5) = 0;
    const int32_t temp_v1_6 = temp_v1_5 + 8;
    MEM_W(8, temp_v1_5) = 0xE3000C00;
    MEM_W(4, temp_v1_6) = 0;
    const int32_t temp_v1_7 = temp_v1_6 + 8;
    MEM_W(8, temp_v1_6) = 0xE8000000;
    MEM_W(4, temp_v1_7) = 0;
    const int32_t temp_v1_8 = temp_v1_7 + 8;
    MEM_W(8, temp_v1_7) = (((arg1 >> 4) & 0x1FF) << 9) | 0xF5400000;
    const int32_t temp_v1_9 = temp_v1_8 + 8;
    MEM_W(4, temp_v1_8) = ((arg3 & 0xF) * 0x10) | 0x5BD00 | 0xF;
    MEM_W(8, temp_v1_8) = 0xF2000000;
    MEM_W(4, temp_v1_9) = (((arg1 * 0x10) & 0xFFF) << 0xC) | ((arg2 * 0x10) & 0xFFF);
    MEM_W(8, temp_v1_9) = 0xDF000000;
    MEM_W(0xc, temp_v1_9) = 0;
    ctx->r2 = temp_t0;
}

extern "C" void func_8006E740(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_v1 = 0;
    const int32_t temp_v0 = frame.call(func_8002D198, 0x18);
    const int32_t temp_t0 = temp_v0;
    MEM_W(0, temp_v0) = 0xFD100000;
    MEM_W(4, temp_v0) = MEM_W(0x18, arg0);
    MEM_W(8, temp_v0) = 0xE8000000;
    MEM_W(0xc, temp_v0) = 0;
    MEM_W(0x14, temp_v0) = 0x07000000;
    MEM_W(0x10, temp_v0) = 0xF5000100;
    MEM_W(0x18, temp_v0) = 0xE6000000;
    MEM_W(0x1c, temp_v0) = 0;
    MEM_W(0x20, temp_v0) = 0xF0000000;
    MEM_W(0x24, temp_v0) = 0x073FC000;
    MEM_W(0x28, temp_v0) = 0xE7000000;
    MEM_W(0x2c, temp_v0) = 0;
    MEM_W(0x30, temp_v0) = 0xE7000000;
    MEM_W(0x34, temp_v0) = 0;
    MEM_W(0x38, temp_v0) = 0xE3000A01;
    const int32_t temp_a0 = temp_v0 + 0x40;
    MEM_W(0x3c, temp_v0) = 0;
    if (MEM_BU(0x17, arg0) != 0) {
        MEM_W(0x40, temp_v0) = 0xFC157E2A;
        MEM_W(4, temp_a0) = 0xFFFDFCFE;
        const int32_t temp_v1 = temp_a0 + 8;
        MEM_W(8, temp_a0) = 0xFA000000;
        const int32_t temp_t4 = MEM_BU(0x14, arg0);
        var_v1 = temp_v1 + 8;
        MEM_W(4, temp_v1) = MEM_BU(0x16, arg0) | (temp_t4 << 0x18) | (temp_t4 << 0x10) | (temp_t4 << 8);
    } else {
        MEM_W(0x40, temp_v0) = 0xFCFFFFFF;
        MEM_W(4, temp_a0) = 0xFFFCF279;
        var_v1 = temp_a0 + 8;
    }
    MEM_W(0, var_v1) = 0xE200001C;
    MEM_W(4, var_v1) = 0x0F0A4000;
    const int32_t temp_v1_2 = var_v1 + 8;
    MEM_W(4, temp_v1_2) = 0xE00;
    MEM_W(8, var_v1) = 0xDE000000;
    const int32_t temp_v1_3 = temp_v1_2 + 8;
    MEM_W(8, temp_v1_2) = 0xE3001201;
    MEM_W(4, temp_v1_3) = 0;
    const int32_t temp_v1_4 = temp_v1_3 + 8;
    MEM_W(4, temp_v1_4) = 0x8000;
    MEM_W(8, temp_v1_3) = 0xE3001001;
    const int32_t temp_v1_5 = temp_v1_4 + 8;
    MEM_W(8, temp_v1_4) = 0xE3000F00;
    MEM_W(4, temp_v1_5) = 0;
    const int32_t temp_v1_6 = temp_v1_5 + 8;
    MEM_W(8, temp_v1_5) = 0xE3000C00;
    MEM_W(4, temp_v1_6) = 0;
    const int32_t temp_v1_7 = temp_v1_6 + 8;
    MEM_W(8, temp_v1_6) = 0xE8000000;
    MEM_W(4, temp_v1_7) = 0;
    const int32_t temp_v1_8 = temp_v1_7 + 8;
    MEM_W(8, temp_v1_7) = (((arg1 >> 3) & 0x1FF) << 9) | 0xF5480000;
    const int32_t temp_v1_9 = temp_v1_8 + 8;
    MEM_W(4, temp_v1_8) = ((arg3 & 0xF) * 0x10) | 0x5BD00 | 0xF;
    MEM_W(8, temp_v1_8) = 0xF2000000;
    MEM_W(4, temp_v1_9) = (((arg1 * 0x10) & 0xFFF) << 0xC) | ((arg2 * 0x10) & 0xFFF);
    MEM_W(8, temp_v1_9) = 0xDF000000;
    MEM_W(0xc, temp_v1_9) = 0;
    ctx->r2 = temp_t0;
}

extern "C" void func_8006E99C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_a0 = 0, var_v1 = 0;
    const int32_t temp_v0 = frame.call(func_8002D198, 0x10);
    const int32_t temp_t0 = temp_v0;
    MEM_W(0, temp_v0) = 0xE7000000;
    MEM_W(4, temp_v0) = 0;
    MEM_W(8, temp_v0) = 0xE3000A01;
    MEM_W(0xc, temp_v0) = 0;
    MEM_W(0x10, temp_v0) = 0xFCFFFFFF;
    MEM_W(0x14, temp_v0) = 0xFFFDF2F9;
    MEM_W(0x18, temp_v0) = 0xFA000000;
    MEM_W(0x1c, temp_v0) = (MEM_BU(0x16, arg0) << 8) | (MEM_BU(0x14, arg0) << 0x18) | (MEM_BU(0x15, arg0) << 0x10);
    if (MEM_W(0, D_8007D794) != 0 || (temp_a0 = temp_v0 + 0x20, var_v1 = temp_a0 + 8, MEM_W(0, D_80092CB0) != 0)) {
        const int32_t temp_a0_2 = temp_v0 + 0x20;
        MEM_W(0x20, temp_v0) = 0xE200001C;
        MEM_W(4, temp_a0_2) = 0x504240;
        var_v1 = temp_a0_2 + 8;
    } else {
        MEM_W(0x20, temp_v0) = 0xE200001C;
        MEM_W(4, temp_a0) = 0x504340;
    }
    MEM_W(0, var_v1) = 0xDE000000;
    MEM_W(4, var_v1) = 0xE00;
    const int32_t temp_v1 = var_v1 + 8;
    MEM_W(8, var_v1) = 0xE3001201;
    MEM_W(4, temp_v1) = 0;
    const int32_t temp_v1_2 = temp_v1 + 8;
    MEM_W(8, temp_v1) = 0xE3001001;
    MEM_W(4, temp_v1_2) = 0;
    const int32_t temp_v1_3 = temp_v1_2 + 8;
    MEM_W(8, temp_v1_2) = 0xE3000C00;
    MEM_W(4, temp_v1_3) = 0;
    const int32_t temp_v1_4 = temp_v1_3 + 8;
    MEM_W(8, temp_v1_3) = 0xE8000000;
    MEM_W(4, temp_v1_4) = 0;
    const int32_t temp_v1_5 = temp_v1_4 + 8;
    MEM_W(8, temp_v1_4) = (((arg1 >> 4) & 0x1FF) << 9) | 0xF5800000;
    const int32_t temp_v1_6 = temp_v1_5 + 8;
    MEM_W(4, temp_v1_5) = ((arg3 & 0xF) * 0x10) | 0x5BD00 | 0xF;
    MEM_W(8, temp_v1_5) = 0xF2000000;
    MEM_W(4, temp_v1_6) = (((arg1 * 0x10) & 0xFFF) << 0xC) | ((arg2 * 0x10) & 0xFFF);
    MEM_W(8, temp_v1_6) = 0xDF000000;
    MEM_W(0xc, temp_v1_6) = 0;
    ctx->r2 = temp_t0;
}

extern "C" void func_8006EB8C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_8002D198, 0x10);
    MEM_W(0, temp_v0) = 0xE7000000;
    MEM_W(4, temp_v0) = 0;
    MEM_W(8, temp_v0) = 0xE3000A01;
    MEM_W(0xc, temp_v0) = 0;
    MEM_W(0x10, temp_v0) = 0xFC30FE61;
    MEM_W(0x14, temp_v0) = 0x55FEF379;
    MEM_W(0x18, temp_v0) = 0xFA000000;
    MEM_W(0x1c, temp_v0) = (MEM_BU(0x16, arg0) << 8) | (MEM_BU(0x14, arg0) << 0x18) | (MEM_BU(0x15, arg0) << 0x10);
    MEM_W(0x20, temp_v0) = 0xFB000000;
    MEM_W(0x24, temp_v0) = 0;
    MEM_W(0x28, temp_v0) = 0xE200001C;
    MEM_W(0x2c, temp_v0) = 0x504240;
    MEM_W(0x34, temp_v0) = 0xE00;
    MEM_W(0x30, temp_v0) = 0xDE000000;
    MEM_W(0x38, temp_v0) = 0xE3001201;
    MEM_W(0x3c, temp_v0) = 0;
    MEM_W(0x40, temp_v0) = 0xE3001001;
    MEM_W(0x44, temp_v0) = 0;
    MEM_W(0x48, temp_v0) = 0xE3000C00;
    MEM_W(0x4c, temp_v0) = 0;
    MEM_W(0x50, temp_v0) = 0xE8000000;
    MEM_W(0x54, temp_v0) = 0;
    MEM_W(0x58, temp_v0) = (((arg1 >> 4) & 0x1FF) << 9) | 0xF5600000;
    MEM_W(0x5c, temp_v0) = ((arg3 & 0xF) * 0x10) | 0x5BD00 | 0xF;
    MEM_W(0x60, temp_v0) = 0xF2000000;
    MEM_W(0x64, temp_v0) = (((arg1 * 0x10) & 0xFFF) << 0xC) | ((arg2 * 0x10) & 0xFFF);
    MEM_W(0x68, temp_v0) = 0xDF000000;
    MEM_W(0x6c, temp_v0) = 0;
    ctx->r2 = temp_v0;
}

extern "C" void func_8006ED00(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    ctx->r2 = TRUNC_W_S(arg0);
}

extern "C" void osRecvMesg_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, temp_s0 = 0;
    temp_s0 = frame.call(__osDisableInt_recomp);
    if (MEM_W(8, arg0) == 0) {
loop_1:;
        if (arg2 == 0) {
            frame.call(__osRestoreInt_recomp, temp_s0);
            ctx->r2 = -1;
            return;
        }
        MEM_H(0x10, MEM_W(0, D_80099E60)) = 8;
        frame.call(func_8007555C, arg0);
        if (MEM_W(8, arg0) != 0) {
            goto block_4;
        }
        goto loop_1;
    }
block_4:;
    if (arg1 != 0) {
        MEM_W(0, arg1) = MEM_W(0, MEM_W(0x14, arg0) + MEM_W(0xc, arg0) * 4);
    }
    MEM_W(0xc, arg0) = (MEM_W(0xc, arg0) + 1) % MEM_W(0x10, arg0);
    MEM_W(8, arg0) -= 1;
    if (MEM_W(0, MEM_W(4, arg0)) != 0) {
        result1 = frame.call(func_800756A4, arg0 + 4);
        frame.call(osStartThread_recomp, result1);
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
    ctx->r2 = 0;
}

extern "C" void osCreateMesgQueue_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(0, arg0) = S32(D_80099E50);
    MEM_W(4, arg0) = S32(D_80099E50);
    MEM_W(8, arg0) = 0;
    MEM_W(0xc, arg0) = 0;
    MEM_W(0x10, arg0) = arg2;
    MEM_W(0x14, arg0) = arg1;
}

extern "C" void wdc_set_event(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
    const int32_t temp_t9 = arg0 * 8 + S32(D_800DFD40);
    const int32_t sp20 = temp_t9;
    MEM_W(0, temp_t9) = arg1;
    MEM_W(4, sp20) = arg2;
    frame.call(__osRestoreInt_recomp, temp_v0);
}

extern "C" void osViBlack_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    if (uint8_t(arg0) != 0) {
        MEM_H(0, MEM_W(0, D_80099EF4)) |= 0x20;
    } else {
        MEM_H(0, MEM_W(0, D_80099EF4)) &= ~0x20;
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void osContStartReadData_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = 0;
    frame.call(func_800759D0);
    if (MEM_BU(0, D_800DFE00) != 1) {
        frame.call(func_8006F0F4);
        sp1C = frame.call(func_80075A40, 1, D_800DFDC0);
        frame.call(osRecvMesg_recomp, arg0, 0, 1);
    }
    const int32_t temp_v0 = frame.call(func_80075A40, 0, D_800DFDC0);
    sp1C = temp_v0;
    MEM_B(0, D_800DFE00) = 1;
    frame.call(func_80075A14);
}

extern "C" void osContGetReadData_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x10);
    int32_t temp_at = 0;
    int32_t var_a0 = arg0;
    MEM_W(0, frame.local(0xC)) = S32(D_800DFDC0);
    MEM_W(0, frame.local(0x0)) = 0;
    if (MEM_BU(0, D_800DFE01) > 0) {
        do {
            MEM_W(0, S32(frame.local(0x4))) = S32(load_unaligned(rdram, MEM_W(0, frame.local(0xC)), 0));
            MEM_W(4, S32(frame.local(0x4))) = S32(load_unaligned(rdram, MEM_W(0, frame.local(0xC)), 4));
            MEM_B(4, var_a0) = uint8_t((MEM_BU(0, frame.local(0x6)) & 0xC0) >> 4);
            if (MEM_BU(4, var_a0) == 0) {
                MEM_H(0, var_a0) = MEM_HU(0, frame.local(0x8));
                MEM_B(2, var_a0) = MEM_B(0, frame.local(0xA));
                MEM_B(3, var_a0) = MEM_B(0, frame.local(0xB));
            }
            const int32_t temp_t9 = MEM_W(0, frame.local(0x0)) + 1;
            temp_at = temp_t9 < MEM_BU(0, D_800DFE01);
            MEM_W(0, frame.local(0xC)) += 8;
            MEM_W(0, frame.local(0x0)) = temp_t9;
            var_a0 += 6;
        } while (temp_at != 0);
    }
}

extern "C" void func_8006F0F4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x10);
    int32_t temp_at = 0, temp_at_2 = 0;
    MEM_W(0, frame.local(0xC)) = S32(D_800DFDC0);
    MEM_W(0, frame.local(0x0)) = 0;
    do {
        MEM_W(0, S32(D_800DFDC0) + MEM_W(0, frame.local(0x0)) * 4) = 0;
        const int32_t temp_t0 = MEM_W(0, frame.local(0x0)) + 1;
        temp_at = temp_t0 < 0xF;
        MEM_W(0, frame.local(0x0)) = temp_t0;
    } while (temp_at != 0);
    MEM_W(0, D_800DFDFC) = 1;
    MEM_B(0, frame.local(0x4)) = 0xFF;
    MEM_B(0, frame.local(0x5)) = 1;
    MEM_B(0, frame.local(0x6)) = 4;
    MEM_B(0, frame.local(0x7)) = 1;
    MEM_H(0, frame.local(0x8)) = 0xFFFF;
    MEM_B(0, frame.local(0xA)) = -1;
    MEM_B(0, frame.local(0xB)) = -1;
    MEM_W(0, frame.local(0x0)) = 0;
    if (MEM_BU(0, D_800DFE01) > 0) {
        do {
            store_unaligned(rdram, MEM_W(0, frame.local(0xC)), 0, MEM_W(0, S32(frame.local(0x4))));
            store_unaligned(rdram, MEM_W(0, frame.local(0xC)), 4, MEM_W(4, S32(frame.local(0x4))));
            const int32_t temp_t7 = MEM_W(0, frame.local(0x0)) + 1;
            temp_at_2 = temp_t7 < MEM_BU(0, D_800DFE01);
            MEM_W(0, frame.local(0x0)) = temp_t7;
            MEM_W(0, frame.local(0xC)) += 8;
        } while (temp_at_2 != 0);
    }
    MEM_B(0, MEM_W(0, frame.local(0xC))) = 0xFE;
}

extern "C" void osSendMesg_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    int32_t result1 = 0, temp_s0 = 0;
    temp_s0 = frame.call(__osDisableInt_recomp);
    if (MEM_W(8, arg0) >= MEM_W(0x10, arg0)) {
loop_1:;
        if (arg2 == 1) {
            MEM_H(0x10, MEM_W(0, D_80099E60)) = 8;
            frame.call(func_8007555C, arg0 + 4);
            if (MEM_W(8, arg0) < MEM_W(0x10, arg0)) {
                goto block_5;
            }
            goto loop_1;
        }
        frame.call(__osRestoreInt_recomp, temp_s0);
        ctx->r2 = -1;
        return;
    }
block_5:;
    MEM_W(0, MEM_W(0x14, arg0) + (MEM_W(0xc, arg0) + MEM_W(8, arg0)) % MEM_W(0x10, arg0) * 4) = arg1;
    ++MEM_W(8, arg0);
    if (MEM_W(0, MEM_W(0, arg0)) != 0) {
        result1 = frame.call(func_800756A4, arg0);
        frame.call(osStartThread_recomp, result1);
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
    ctx->r2 = 0;
}

extern "C" void osViSetMode_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
    MEM_W(8, MEM_W(0, D_80099EF4)) = arg0;
    MEM_H(0, MEM_W(0, D_80099EF4)) = 1;
    MEM_W(0xc, MEM_W(0, D_80099EF4)) = MEM_W(4, MEM_W(8, MEM_W(0, D_80099EF4)));
    frame.call(__osRestoreInt_recomp, temp_v0);
}

extern "C" void osViSetSpecialFeatures_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    if (arg0 & 1) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= 8;
    }
    if (arg0 & 2) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= ~8;
    }
    if (arg0 & 4) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= 4;
    }
    if (arg0 & 8) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= ~4;
    }
    if (arg0 & 0x10) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= 0x10;
    }
    if (arg0 & 0x20) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= ~0x10;
    }
    if (arg0 & 0x40) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= 0x10000;
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= ~0x300;
    }
    if (arg0 & 0x80) {
        MEM_W(0xc, MEM_W(0, D_80099EF4)) &= 0xFFFEFFFF;
        MEM_W(0xc, MEM_W(0, D_80099EF4)) |= MEM_W(4, MEM_W(8, MEM_W(0, D_80099EF4))) & 0x300;
    }
    MEM_H(0, MEM_W(0, D_80099EF4)) |= 8;
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void osViSwapBuffer_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t sp1C = frame.call(__osDisableInt_recomp);
    MEM_W(4, MEM_W(0, D_80099EF4)) = arg0;
    MEM_H(0, MEM_W(0, D_80099EF4)) |= 0x10;
    frame.call(__osRestoreInt_recomp, sp1C);
}

extern "C" void osViGetCurrentFramebuffer_recomp(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_a0 = frame.call(__osDisableInt_recomp);
    const int32_t sp20 = MEM_W(4, MEM_W(0, D_80099EF0));
    frame.call(__osRestoreInt_recomp, temp_a0);
    ctx->r2 = sp20;
}

extern "C" void func_8006F620(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    int32_t arg3 = ctx->r7;
    arg0 = 0;
    arg1 = 0;
    arg2 = 0;
    arg3 = 0;
}

extern "C" void osViSetEvent_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
    MEM_W(0x10, MEM_W(0, D_80099EF4)) = arg0;
    MEM_W(0x14, MEM_W(0, D_80099EF4)) = arg1;
    MEM_H(2, MEM_W(0, D_80099EF4)) = int16_t(arg2);
    frame.call(__osRestoreInt_recomp, temp_v0);
}

extern "C" void osCreateThread_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0x14, arg0) = arg1;
    MEM_W(4, arg0) = arg5;
    MEM_W(0, arg0) = 0;
    MEM_W(8, arg0) = 0;
    MEM_W(0x11c, arg0) = arg2;
    MEM_W(0x38, arg0) = arg3 >> 0x1F;
    MEM_W(0x3c, arg0) = arg3;
    MEM_W(0xf4, arg0) = arg4 - 0x10;
    MEM_W(0xf0, arg0) = (arg4 >> 0x1F) - (U32(arg4) < 0x10U);
    MEM_W(0x100, arg0) = S32(D_80075830) >> 0x1F;
    MEM_W(0x104, arg0) = S32(D_80075830);
    const int32_t sp20 = 0x3FFF01;
    MEM_W(0x118, arg0) = 0xFF03;
    MEM_W(0x128, arg0) = U32(sp20 & 0x3F0000) >> 0x10;
    MEM_W(0x12c, arg0) = 0x01000800;
    MEM_W(0x18, arg0) = 0;
    MEM_H(0x10, arg0) = 1;
    MEM_H(0x12, arg0) = 0;
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    MEM_W(0xc, arg0) = MEM_W(0, D_80099E5C);
    MEM_W(0, D_80099E5C) = arg0;
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void osStartThread_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    const int32_t temp_s1 = MEM_HU(0x10, arg0);
    if (temp_s1 != 1) {
        if (temp_s1 == 8) {
            MEM_H(0x10, arg0) = 2U;
            frame.call(func_8007565C, D_80099E58, arg0);
        }
    } else {
        const int32_t temp_t0 = MEM_W(8, arg0);
        if (temp_t0 == 0 || temp_t0 == S32(D_80099E58)) {
            MEM_H(0x10, arg0) = 2U;
            frame.call(func_8007565C, D_80099E58, arg0);
        } else {
            MEM_H(0x10, arg0) = 8U;
            frame.call(func_8007565C, MEM_W(8, arg0), arg0);
            const int32_t result1 = frame.call(func_800756A4, MEM_W(8, arg0));
            frame.call(func_8007565C, D_80099E58, result1);
        }
    }
    if (MEM_W(0, D_80099E60) == 0) {
        frame.call(func_800756B4);
    } else if (MEM_W(4, MEM_W(0, D_80099E60)) < MEM_W(4, MEM_W(0, D_80099E58))) {
        MEM_H(0x10, MEM_W(0, D_80099E60)) = 2;
        frame.call(func_8007555C, D_80099E58);
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void osContInit_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x70);
    MEM_W(0, frame.local(0x68)) = 0;
    if (MEM_W(0, D_80099DB0) != 0) {
        return;
    }
    MEM_W(0, D_80099DB0) = 1;
    const int32_t temp_ret = frame.call(osGetTime_recomp);
    const uint32_t temp_v1 = U32(ctx->r3);
    MEM_W(0, frame.local(0x60)) = temp_ret;
    MEM_W(0, frame.local(0x64)) = temp_v1;
    if (MEM_W(0, frame.local(0x60)) == 0 && U32(MEM_W(0, frame.local(0x64))) < 0x0165A0BCU) {
        frame.call(osCreateMesgQueue_recomp, S32(frame.local(0x28)), S32(frame.local(0x6C)), 1);
        frame.call(osSetTimer_recomp, S32(frame.local(0x40)), 0, 0 - MEM_W(0, frame.local(0x60)) - (U32(MEM_W(0, frame.local(0x64))) > 0x0165A0BCU), 0x0165A0BC - U32(MEM_W(0, frame.local(0x64))), 0, 0, S32(frame.local(0x28)), S32(frame.local(0x6C)));
        frame.call(osRecvMesg_recomp, S32(frame.local(0x28)), S32(frame.local(0x6C)), 1);
    }
    MEM_B(0, D_800DFE01) = 4;
    frame.call(func_8006FBB0, 0);
    MEM_W(0, frame.local(0x68)) = frame.call(func_80075A40, 1, D_800DFDC0);
    frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x6C)), 1);
    MEM_W(0, frame.local(0x68)) = frame.call(func_80075A40, 0, D_800DFDC0);
    frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x6C)), 1);
    frame.call(func_8006FAE0, arg1, arg2);
    MEM_B(0, D_800DFE00) = 0;
    frame.call(func_80075980);
    frame.call(osCreateMesgQueue_recomp, D_800DFE28, D_800DFE40, 1);
}

extern "C" void func_8006FAE0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_at = 0;
    int32_t var_a1 = arg1;
    const int32_t temp_t7 = MEM_BU(0, D_800DFE01);
    MEM_B(0, frame.local(0x7)) = 0;
    MEM_W(0, frame.local(0x14)) = S32(D_800DFDC0);
    MEM_W(0, frame.local(0x8)) = 0;
    if (temp_t7 > 0) {
        do {
            const int32_t temp_t9 = MEM_W(0, frame.local(0x14));
            MEM_W(0, S32(frame.local(0xC))) = S32(load_unaligned(rdram, temp_t9, 0));
            MEM_W(4, S32(frame.local(0xC))) = S32(load_unaligned(rdram, temp_t9, 4));
            MEM_B(3, var_a1) = uint8_t((MEM_BU(0, frame.local(0xE)) & 0xC0) >> 4);
            if (MEM_BU(3, var_a1) == 0) {
                MEM_H(0, var_a1) = int16_t((MEM_BU(0, frame.local(0x11)) << 8) | MEM_BU(0, frame.local(0x10)));
                MEM_B(2, var_a1) = MEM_BU(0, frame.local(0x12));
                MEM_B(0, frame.local(0x7)) |= 1 << MEM_W(0, frame.local(0x8));
            }
            const int32_t temp_t7_2 = MEM_W(0, frame.local(0x8)) + 1;
            temp_at = temp_t7_2 < MEM_BU(0, D_800DFE01);
            MEM_W(0, frame.local(0x14)) += 8;
            MEM_W(0, frame.local(0x8)) = temp_t7_2;
            var_a1 += 4;
        } while (temp_at != 0);
    }
    MEM_B(0, arg0) = MEM_BU(0, frame.local(0x7));
}

extern "C" void func_8006FBB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x10);
    int32_t temp_at = 0, temp_at_2 = 0;
    MEM_W(0, frame.local(0x0)) = 0;
    do {
        MEM_W(0, S32(D_800DFDC0) + MEM_W(0, frame.local(0x0)) * 4) = 0;
        const int32_t temp_t9 = MEM_W(0, frame.local(0x0)) + 1;
        temp_at = temp_t9 < 0xF;
        MEM_W(0, frame.local(0x0)) = temp_t9;
    } while (temp_at != 0);
    MEM_W(0, D_800DFDFC) = 1;
    MEM_W(0, frame.local(0xC)) = S32(D_800DFDC0);
    MEM_B(0, frame.local(0x4)) = 0xFF;
    MEM_B(0, frame.local(0x5)) = 1;
    MEM_B(0, frame.local(0x6)) = 3;
    MEM_B(0, frame.local(0x7)) = arg0 & 0xFF;
    MEM_B(0, frame.local(0x8)) = 0xFF;
    MEM_B(0, frame.local(0x9)) = 0xFF;
    MEM_B(0, frame.local(0xA)) = 0xFF;
    MEM_B(0, frame.local(0xB)) = 0xFF;
    MEM_W(0, frame.local(0x0)) = 0;
    if (MEM_BU(0, D_800DFE01) > 0) {
        do {
            store_unaligned(rdram, MEM_W(0, frame.local(0xC)), 0, MEM_W(0, S32(frame.local(0x4))));
            store_unaligned(rdram, MEM_W(0, frame.local(0xC)), 4, MEM_W(4, S32(frame.local(0x4))));
            const int32_t temp_t7 = MEM_W(0, frame.local(0x0)) + 1;
            temp_at_2 = temp_t7 < MEM_BU(0, D_800DFE01);
            MEM_W(0, frame.local(0x0)) = temp_t7;
            MEM_W(0, frame.local(0xC)) += 8;
        } while (temp_at_2 != 0);
    }
    MEM_B(0, MEM_W(0, frame.local(0xC))) = 0xFE;
}

extern "C" void osPiStartDma_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(0, D_80099DE0) == 0) {
        return;
    }
    if (arg2 == 0) {
        MEM_H(0, arg0) = 0xB;
    } else {
        MEM_H(0, arg0) = 0xC;
    }
    MEM_B(2, arg0) = int8_t(arg1);
    MEM_W(4, arg0) = arg6;
    MEM_W(8, arg0) = arg4;
    MEM_W(0xc, arg0) = arg3;
    MEM_W(0x10, arg0) = arg5;
    MEM_W(0x14, arg0) = 0;
    if (arg1 == 1) {
        const int32_t result1 = frame.call(func_80075DB0);
        frame.call(osJamMesg_recomp, result1, arg0, 0);
    } else {
        const int32_t result2 = frame.call(func_80075DB0);
        frame.call(osSendMesg_recomp, result2, arg0, 0);
    }
}

extern "C" void osCreateViManager_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    if (MEM_W(0, D_80099DC0) == 0) {
        frame.call(func_80075DE0);
        frame.call(osCreateMesgQueue_recomp, D_800E1000, D_800E1018, 5);
        MEM_H(0, D_800E1030) = 0xD;
        MEM_B(0, D_800E1032) = 0;
        MEM_W(0, D_800E1034) = 0;
        MEM_H(0, D_800E1048) = 0xE;
        MEM_B(0, D_800E104A) = 0;
        MEM_W(0, D_800E104C) = 0;
        frame.call(wdc_set_event, 7, D_800E1000, D_800E1030);
        frame.call(wdc_set_event, 3, D_800E1000, D_800E1048);
        int32_t sp28 = -1;
        const int32_t sp24 = frame.call(osGetThreadPri_recomp, 0);
        if (sp24 < arg0) {
            sp28 = sp24;
            frame.call(osSetThreadPri_recomp, 0, arg0);
        }
        const int32_t temp_v0 = frame.call(__osDisableInt_recomp);
        MEM_W(0, D_80099DC0) = 1;
        MEM_W(0, D_80099DC4) = S32(D_800DFE50);
        MEM_W(0, D_80099DC8) = S32(D_800E1000);
        MEM_W(0, D_80099DCC) = S32(D_800E1000);
        const int32_t sp2C = temp_v0;
        MEM_W(0, D_80099DD0) = 0;
        MEM_W(0, D_80099DD4) = 0;
        MEM_W(0, D_80099DD8) = 0;
        frame.call(osCreateThread_recomp, D_800DFE50, 0, S32(0x8006fff8), D_80099DC0, S32(D_800E0000) + 0x1000, arg0);
        frame.call(func_80075840);
        frame.call(osStartThread_recomp, D_800DFE50);
        frame.call(__osRestoreInt_recomp, sp2C);
        if (sp28 != -1) {
            frame.call(osSetThreadPri_recomp, 0, sp28);
        }
    }
}
