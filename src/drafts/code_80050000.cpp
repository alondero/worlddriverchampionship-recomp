#include "drafts.h"

extern "C" void func_80050030(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x70, arg0) = arg1;
}

extern "C" void func_8005003C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (arg1 & 0xFF) {
        MEM_W(0x64, arg0) = 0xA;
        MEM_W(0x68, arg0) = 0xA;
        MEM_W(0x60, arg0) = 2;
        frame.call(func_8006CA40, arg0, 1);
        frame.call(func_8006CA40, D_800DF5C0, 1);
        frame.call(func_8004FE4C, arg0, MEM_W(0x70, arg0));
        return;
    }
    MEM_W(0x64, arg0) = 0xA;
    MEM_W(0x68, arg0) = 0xC8;
    MEM_W(0x60, arg0) = 0;
    frame.call(func_8006CA40, arg0, 1);
    frame.call(func_8006CA40, D_800DF5C0, 1);
}

extern "C" void func_800502E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x60, arg0) != 3) {
        frame.call(func_80050310, arg0);
    }
}

extern "C" void func_80050310(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_a1 = 0, temp_t3 = 0, temp_v0 = 0, var_v0 = 0, var_v0_2 = 0, var_v0_3 = 0, temp_a1_2 = 0, temp_a1_3 = 0, temp_a1_4 = 0, temp_a1_5 = 0, temp_a1_6 = 0;
    temp_v0 = MEM_W(0x60, arg0);
    switch (temp_v0) {
    case 0:
        var_v0 = MEM_W(0x64, arg0) + 0x18;
        MEM_W(0x64, arg0) = var_v0;
        if (var_v0 >= 0xC9) {
            var_v0 = 0xC8;
            MEM_W(0x64, arg0) = 0xC8;
        }
        temp_a1 = var_v0 & 0xFF;
        frame.call(func_8006C9C4, arg0, temp_a1, temp_a1 & 0xFF, MEM_BU(0x6b, arg0));
        if (MEM_W(0x74, arg0) == 0) {
            temp_a1_2 = MEM_BU(0x67, arg0);
            frame.call(func_8006C9C4, D_800DF5C0, temp_a1_2, temp_a1_2, MEM_BU(0x6b, arg0));
        }
        if (MEM_W(0x64, arg0) >= 0xC8) {
            MEM_W(0x60, arg0) = 1;
            return;
        }
        return;
    case 1:
        temp_t3 = MEM_W(0x64, arg0) - 0xC;
        MEM_W(0x64, arg0) = temp_t3;
        MEM_W(0x68, arg0) -= 0xC;
        if (temp_t3 < 0) {
            MEM_W(0x64, arg0) = 0;
        }
        var_v0_2 = MEM_W(0x68, arg0);
        if (var_v0_2 < 0) {
            MEM_W(0x68, arg0) = 0;
            var_v0_2 = 0;
        }
        temp_a1_3 = MEM_BU(0x67, arg0);
        frame.call(func_8006C9C4, arg0, temp_a1_3, temp_a1_3, var_v0_2 & 0xFF);
        if (MEM_W(0x74, arg0) == 0) {
            temp_a1_4 = MEM_BU(0x67, arg0);
            frame.call(func_8006C9C4, D_800DF5C0, temp_a1_4, temp_a1_4, MEM_BU(0x6b, arg0));
        }
        if (MEM_W(0x64, arg0) <= 0) {
            MEM_W(0x60, arg0) = 2;
            frame.call(func_8004FE4C, arg0, MEM_W(0x70, arg0));
            return;
        }
        break;
    case 2:
        if (MEM_W(0x74, arg0) == 0) {
            MEM_W(0x78, arg0) = MEM_W(0, D_80099AF0);
        }
        var_v0_3 = MEM_W(0x68, arg0) + 0xC;
        MEM_W(0x68, arg0) = var_v0_3;
        if (var_v0_3 >= 0xF1) {
            var_v0_3 = 0xF0;
            MEM_W(0x68, arg0) = 0xF0;
        }
        temp_a1_5 = MEM_BU(0x67, arg0);
        frame.call(func_8006C9C4, arg0, temp_a1_5, temp_a1_5, var_v0_3 & 0xFF);
        if (MEM_W(0x74, arg0) == 0) {
            temp_a1_6 = MEM_BU(0x67, arg0);
            frame.call(func_8006C9C4, D_800DF5C0, temp_a1_6, temp_a1_6, MEM_BU(0x6b, arg0));
        }
        if (MEM_W(0x68, arg0) >= 0xF0) {
            MEM_W(0x60, arg0) = 3;
            frame.call(func_8006CA40, arg0, 0);
            frame.call(func_8006CA40, D_800DF5C0, 0);
        }
        break;
    }
}

extern "C" void func_800504F8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t result1 = frame.call(func_800020B0, 0xA0E1E0);
    MEM_W(0, D_800DF5E4) = frame.call(func_8003C9DC, result1);
    MEM_W(0, D_800DF5E8) = frame.call(func_8003C9DC, 0xA0E220 - 0xA0E200);
    MEM_W(0, D_800DF5EC) = frame.call(func_8003C9DC, 0xA0E240 - 0xA0E220);
    frame.call(func_80002200, MEM_W(0, D_800DF5E4), 0xA0E1E0, 0);
    frame.call(func_80002060, MEM_W(0, D_800DF5E8), 0xA0E200, 0xA0E220, 0);
    frame.call(func_80002060, MEM_W(0, D_800DF5EC), 0xA0E220, 0xA0E240, 0);
}

extern "C" void func_800505C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_80099AF0) != MEM_W(0, arg0)) {
        if (MEM_W(0, D_80099AF0) == 1) {
            frame.call(func_8006CA1C, arg0 + 0x10, MEM_W(0, D_800DF5E8));
        } else {
            frame.call(func_8006CA1C, arg0 + 0x10, MEM_W(0, D_800DF5EC));
        }
        MEM_W(0, arg0) = MEM_W(0, D_80099AF0);
    }
}

extern "C" void func_80050674(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(4, arg0) = arg1;
    MEM_B(8, arg0) = 0;
    MEM_B(9, arg0) = 0;
    const int32_t temp_a0 = arg0 + 0x10;
    const int32_t sp24 = temp_a0;
    frame.call(func_8006CA34, temp_a0, MEM_W(0, D_800DF5E4));
    frame.call(func_8006C910, temp_a0, 0x130, 5, 3);
    if (MEM_W(0, D_80099AF0) == 1) {
        frame.call(func_8006CA1C, temp_a0, MEM_W(0, D_800DF5E8));
    } else {
        frame.call(func_8006CA1C, temp_a0, MEM_W(0, D_800DF5EC));
    }
    MEM_W(0, arg0) = MEM_W(0, D_80099AF0);
}

extern "C" void func_80050710(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0, D_800DF814) = arg0;
    MEM_W(0, D_800DF810) = arg1;
    if (arg0 != 0) {
        const int32_t result1 = frame.call(func_800020B0, 0x9B1F90);
        MEM_W(0, D_800DF6E8) = frame.call(func_8003C9DC, result1);
        int32_t var_s1 = S32(D_800DF6F0);
        int32_t var_s0 = 0;
        if (MEM_W(0, D_800DF814) > 0) {
            do {
                ++var_s0;
                var_s1 += 4;
                MEM_W(-4, var_s1) = frame.call(func_8003C9DC, 0x480);
            } while (var_s0 < MEM_W(0, D_800DF814));
        }
        frame.call(func_80002200, MEM_W(0, D_800DF6E8), 0x9B1F90, 0);
    }
    if (arg1 != 0) {
        int32_t var_s1_2 = S32(D_800DF710);
        int32_t var_s0_2 = 0;
        if (MEM_W(0, D_800DF810) > 0) {
            do {
                ++var_s0_2;
                var_s1_2 += 4;
                MEM_W(-4, var_s1_2) = frame.call(func_8003C9DC, 0x100);
            } while (var_s0_2 < MEM_W(0, D_800DF810));
        }
    }
}

extern "C" void func_80050810(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x38);
    int32_t sp1C = 0;
    MEM_W(0, D_800DF80C) = arg0;
    MEM_W(0, D_800DF808) = arg1;
    MEM_W(0, D_800DF818) = arg3;
    MEM_W(0, D_800DF81C) = arg4;
    if (arg0 != 0) {
        const int32_t result1 = frame.call(func_800020B0, 0x9B1990);
        MEM_W(0, D_800DF5F0) = frame.call(func_8003C9DC, result1);
        int32_t var_a1 = S32(D_800DF5F8);
        int32_t var_v1 = 0;
        if (MEM_W(0, D_800DF80C) > 0) {
            do {
                const int32_t sp34 = var_v1;
                sp1C = var_a1;
                MEM_W(0, var_a1) = frame.call(func_8003C9DC, 0x370);
                ++var_v1;
                var_a1 += 4;
            } while (var_v1 < MEM_W(0, D_800DF80C));
        }
        frame.call(func_80002200, MEM_W(0, D_800DF5F0), 0x9B1990, 0);
    }
    if (arg1 != 0) {
        const int32_t result2 = frame.call(func_800020B0, 0x9B1BB0);
        const int32_t result3 = frame.call(func_8003C9DC, result2);
        frame.call(func_8006CA34, D_800DF670, result3);
        int32_t var_a1_2 = S32(D_800DF690);
        int32_t var_v1_2 = 0;
        if (arg1 > 0) {
            do {
                const int32_t sp30 = var_v1_2;
                sp1C = var_a1_2;
                ++var_v1_2;
                var_a1_2 += 4;
                MEM_W(-4, var_a1_2) = frame.call(func_8003C9DC, 0x700);
            } while (var_v1_2 != arg1);
        }
        const int32_t result4 = frame.call(func_8006CA28, D_800DF670);
        frame.call(func_80002200, result4, 0x9B1BB0, 0);
        frame.call(func_8006C910, D_800DF670, 0x140, 0x10, 1);
        frame.call(func_8006C9C4, D_800DF670, 0xAF, 0xAF, 0xAF);
        frame.call(func_8006CA58, D_800DF670, 1);
    }
    if (arg2 != 0) {
        const int32_t result5 = frame.call(func_800020B0, 0x9B1250);
        MEM_W(0, D_800DF6E0) = frame.call(func_8003C9DC, result5);
        MEM_W(0, D_800DF6E4) = frame.call(func_8003C9DC, 0xAB0);
        frame.call(func_80002200, MEM_W(0, D_800DF6E0), 0x9B1250, 0);
    }
    if (MEM_W(0, D_800DF818) != 0) {
        const int32_t result6 = frame.call(func_800020B0, 0x9B2140);
        MEM_W(0, D_800DF730) = frame.call(func_8003C9DC, result6);
        int32_t var_a1_3 = S32(D_800DF738);
        int32_t var_v1_3 = 0;
        if (MEM_W(0, D_800DF818) > 0) {
            do {
                const int32_t sp2C = var_v1_3;
                sp1C = var_a1_3;
                MEM_W(0, var_a1_3) = frame.call(func_8003C9DC, 0x410);
                ++var_v1_3;
                var_a1_3 += 4;
            } while (var_v1_3 < MEM_W(0, D_800DF818));
        }
        frame.call(func_80002200, MEM_W(0, D_800DF730), 0x9B2140, 0);
    }
    if (MEM_W(0, D_800DF81C) != 0) {
        const int32_t result7 = frame.call(func_800020B0, 0x9B24A0);
        MEM_W(0, D_800DF7D8) = frame.call(func_8003C9DC, result7);
        int32_t var_a1_4 = S32(D_800DF7E0);
        int32_t var_v1_4 = 0;
        if (MEM_W(0, D_800DF81C) > 0) {
            do {
                const int32_t sp28 = var_v1_4;
                sp1C = var_a1_4;
                MEM_W(0, var_a1_4) = frame.call(func_8003C9DC, 0x4E0);
                ++var_v1_4;
                var_a1_4 += 4;
            } while (var_v1_4 < MEM_W(0, D_800DF81C));
        }
        frame.call(func_80002200, MEM_W(0, D_800DF7D8), 0x9B24A0, 0);
    }
}

extern "C" void func_80050B28(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = arg0 + 0x14;
}

extern "C" void func_80050B34(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(4, arg0);
}

extern "C" void func_80050B40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    if (arg1 >= MEM_W(0, D_800DF80C)) {
        frame.call(func_8006F63C, D_8009DF10, arg0);
    }
    MEM_W(0x34, arg0) = 0;
    MEM_B(0x10, arg0) = 0;
    MEM_W(4, arg0) = 0;
    const int32_t temp_a0 = arg0 + 0x14;
    const int32_t sp1C = temp_a0;
    frame.call(func_8006CA34, temp_a0, MEM_W(0, S32(D_800DF5F8) + arg1 * 4));
    frame.call(func_8006CA58, temp_a0, 1);
    frame.call(func_80051468, arg0, arg2, 0);
}

extern "C" void func_80050BDC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x28);
    if (arg1 >= MEM_W(0, D_800DF808)) {
        frame.call(func_8006F63C, D_8009DF40);
    }
    MEM_W(0x34, arg0) = 1;
    MEM_B(0x10, arg0) = 0;
    MEM_W(4, arg0) = 0;
    const int32_t temp_a0 = arg0 + 0x14;
    const int32_t sp24 = temp_a0;
    frame.call(func_8006CA34, temp_a0, MEM_W(0, S32(D_800DF690) + arg1 * 4));
    frame.call(func_8006CA58, temp_a0, 1);
    frame.call(func_80051468, arg0, arg2, arg3);
}

extern "C" void func_80050C7C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0x34, arg0) = 2;
    MEM_B(0x10, arg0) = 0;
    MEM_W(4, arg0) = 0;
    const int32_t temp_a0 = arg0 + 0x14;
    const int32_t sp1C = temp_a0;
    frame.call(func_8006CA34, temp_a0, MEM_W(0, D_800DF6E4));
    frame.call(func_8006CA58, temp_a0, 0);
    frame.call(func_80051330, arg0, arg1);
}

extern "C" void func_80050CDC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    if (arg1 >= MEM_W(0, D_800DF810)) {
        frame.call(func_8006F63C, D_8009DF74, arg0);
    }
    MEM_W(0, arg0) = 0x10;
    MEM_W(0x34, arg0) = 3;
    MEM_B(0x10, arg0) = 0;
    MEM_W(4, arg0) = 0;
    const int32_t temp_a0 = arg0 + 0x14;
    const int32_t sp1C = temp_a0;
    frame.call(func_8006CA34, temp_a0, MEM_W(0, S32(D_800DF710) + arg1 * 4));
    frame.call(func_8006CA58, temp_a0, 0);
    frame.call(func_80051904, arg0, arg2);
}

extern "C" void func_80050D80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    if (arg1 >= MEM_W(0, D_800DF814)) {
        frame.call(func_8006F63C, D_8009DF94, arg0);
    }
    MEM_W(0, arg0) = 0x48;
    MEM_W(0x34, arg0) = 3;
    MEM_B(0x10, arg0) = 0;
    MEM_W(4, arg0) = 0;
    const int32_t temp_a0 = arg0 + 0x14;
    const int32_t sp1C = temp_a0;
    frame.call(func_8006CA34, temp_a0, MEM_W(0, S32(D_800DF6F0) + arg1 * 4));
    frame.call(func_8006CA58, temp_a0, 0);
    frame.call(func_80051904, arg0, arg2);
}

extern "C" void func_80050E24(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    if (arg1 >= MEM_W(0, D_800DF818)) {
        frame.call(func_8006F63C, D_8009DFB0, arg0);
    }
    MEM_W(0x34, arg0) = 4;
    MEM_B(0x10, arg0) = 0;
    MEM_W(4, arg0) = 0;
    const int32_t temp_a0 = arg0 + 0x14;
    const int32_t sp1C = temp_a0;
    frame.call(func_8006CA34, temp_a0, MEM_W(0, S32(D_800DF738) + arg1 * 4));
    frame.call(func_8006CA58, temp_a0, 0);
    frame.call(func_80051468, arg0, arg2, 0);
}

extern "C" void func_80050EC4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    if (arg1 >= MEM_W(0, D_800DF81C)) {
        frame.call(func_8006F63C, D_8009DFE0, arg0);
    }
    MEM_W(0x34, arg0) = 5;
    MEM_B(0x10, arg0) = 0;
    MEM_W(4, arg0) = 0;
    const int32_t temp_a0 = arg0 + 0x14;
    const int32_t sp1C = temp_a0;
    frame.call(func_8006CA34, temp_a0, MEM_W(0, S32(D_800DF7E0) + arg1 * 4));
    frame.call(func_8006CA58, temp_a0, 1);
    frame.call(func_80051468, arg0, arg2, 0);
}

extern "C" void func_80050F64(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(8, arg0);
}

extern "C" void func_80050F70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_v0 = 0;
    temp_v0 = MEM_W(0x34, arg0);
    switch (temp_v0) {
    case 0:
        return;
    case 1:
        return;
    case 2:
        return;
    case 3:
        return;
    }
}

extern "C" void func_80050FC4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006C9C4, arg0 + 0x14, arg1 & 0xFF, arg2 & 0xFF, arg3 & 0xFF);
}

extern "C" void func_80051010(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0x10, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_80051114(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_a1 = 0;
    if (arg2 == 0) {
        var_a1 = (0x140 - MEM_W(8, arg0)) >> 1;
    } else {
        var_a1 = arg2 - (MEM_W(8, arg0) >> 1);
    }
    frame.call(func_80051028, arg0, var_a1, arg1);
}

extern "C" void func_80051164(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80051028, arg0, arg1 - MEM_W(8, arg0), arg2);
}

extern "C" void func_8005118C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x40);
    int32_t temp_a0 = 0, temp_t2 = 0, temp_t6 = 0, temp_v1 = 0, var_t1 = 0, var_v0 = 0, var_v1 = 0, temp_v0 = 0;
    temp_t6 = arg1 & 0xFF;
    var_t1 = 0;
    if (temp_t6 != 0x20) {
        if (temp_t6 >= 0x61 && temp_t6 < 0x7B) {
            var_t1 = temp_t6 - 0x61;
        } else {
            var_v1 = S32(D_80095618);
            var_v0 = 0;
loop_5:;
            if (temp_t6 == MEM_BU(0, var_v1)) {
                var_t1 = var_v0 + 0x1A;
            } else {
                ++var_v0;
                var_v1 += 1;
                if (var_v0 != 0x21) {
                    goto loop_5;
                }
            }
        }
        temp_v0 = var_t1 * 4 + S32(D_80095240);
        temp_v1 = MEM_W(0, temp_v0);
        temp_t2 = MEM_W(4, temp_v0);
        MEM_W(0, frame.local(0x34)) = temp_v1;
        temp_a0 = arg0 + 0x14;
        MEM_W(0, frame.local(0x30)) = temp_t2 - temp_v1;
        MEM_W(0, frame.local(0x28)) = temp_a0;
        if (S32(frame.call(func_8006CA70, temp_a0)) != 0) {
            frame.call(func_8006CA58, D_800DF670, 1);
        } else {
            frame.call(func_8006CA58, D_800DF670, 0);
        }
        if (MEM_BU(0x10, arg0) != 0) {
            frame.call(func_8006C9FC, MEM_W(0, frame.local(0x28)), S32(frame.local(0x2C)));
            frame.call(func_8006C9C4, D_800DF670, 0, 0, 0);
            frame.call(func_8006D22C, D_800DF670, arg2 + 1, arg3 + 1, MEM_W(0, frame.local(0x34)), MEM_W(0, frame.local(0x30)));
            frame.call(func_8006C9C4, D_800DF670, MEM_BU(0, frame.local(0x2C)), MEM_BU(0, frame.local(0x2D)), MEM_BU(0, frame.local(0x2E)));
            frame.call(func_8006D22C, D_800DF670, arg2, arg3, MEM_W(0, frame.local(0x34)), MEM_W(0, frame.local(0x30)));
            return;
        }
        frame.call(func_8006D22C, D_800DF670, arg2, arg3, MEM_W(0, frame.local(0x34)), MEM_W(0, frame.local(0x30)));
    }
}

extern "C" void func_80051330(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(8, arg0) = 0;
    MEM_W(0xc, arg0) = 0x12;
    frame.call(func_80051468, arg0, arg1, 0);
    frame.call(func_80051ABC, arg0, MEM_W(0, D_800DF6E0), 0x130, MEM_W(0xc, arg0), 0x98, MEM_W(0, D_800953E4), MEM_W(8, arg0), 0, 0xC, MEM_BU(0, MEM_W(0, D_800DF6E0)));
    frame.call(func_80051ABC, arg0, MEM_W(0, D_800DF6E0), 0x130, MEM_W(0xc, arg0), 0x98, MEM_W(0, D_800953E4), MEM_W(8, arg0) + 0xC, 0, 0x10, 0);
    frame.call(func_80051ABC, arg0, MEM_W(0, D_800DF6E0), 0x130, MEM_W(0xc, arg0), 0x98, MEM_W(0, D_800953E4), MEM_W(8, arg0) + 0x1C, 0, 0xC, MEM_BU(0, MEM_W(0, D_800DF6E0)));
    MEM_W(8, arg0) += 0x28;
    frame.call(func_8006C910, arg0 + 0x14, 0x130, MEM_W(0xc, arg0), 1);
}

extern "C" void func_80051468(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x90);
    uint16_t sp8A = 0;
    int32_t sp84 = 0, sp7C = 0, sp78 = 0, sp74 = 0, sp58 = 0, temp_a0 = 0, temp_a1 = 0, temp_a2 = 0, temp_a3 = 0, temp_s0 = 0, temp_s1 = 0, temp_t0 = 0, temp_t3 = 0, temp_t4 = 0, temp_t6 = 0, temp_t8 = 0, temp_t8_2 = 0, temp_t9 = 0, temp_v0 = 0, temp_v0_3 = 0, var_a1 = 0, var_s0 = 0, var_s1 = 0, var_s2 = 0, var_s6 = 0, var_v0 = 0, var_s3 = 0, temp_s7 = 0, var_s7 = 0, var_v1_2 = 0, temp_t7_2 = 0, temp_v0_5 = 0, var_v1 = 0, temp_v0_2 = 0;
    uint32_t temp_t7 = 0, temp_v0_4 = 0, temp_v0_6 = 0;
    var_s6 = arg1;
    MEM_W(8, arg0) = 0;
    MEM_W(0xc, arg0) = 0;
    temp_t6 = MEM_W(0xdc, S32(D_80095240));
    sp7C = 0;
    sp78 = 0;
    sp74 = 0;
    sp8A = uint16_t(temp_t6);
    temp_t7 = U32(MEM_W(0x34, arg0));
    switch (temp_t7) {
    case 0:
        temp_t8 = MEM_W(0xdc, S32(D_80095160));
        sp74 = 0x38;
        sp84 = S32(D_80095160);
        sp7C = 0x70;
        sp78 = 0x50;
        var_s7 = MEM_W(0, D_800DF5F0);
        sp8A = uint16_t(temp_t8);
        MEM_W(0xc, arg0) = 0xB;
        break;
    case 1:
        sp74 = 0x38;
        sp84 = S32(D_80095240);
        sp7C = 0xA0;
        sp78 = 0x70;
        var_s7 = frame.call(func_8006CA28, D_800DF670);
        MEM_W(0xc, arg0) = 0x10;
        break;
    case 4:
        temp_t8_2 = MEM_W(0xec, S32(D_80095438));
        sp74 = 0x3C;
        sp84 = S32(D_80095438);
        sp7C = 0x100;
        sp78 = 0x68;
        var_s7 = MEM_W(0, D_800DF730);
        sp8A = uint16_t(temp_t8_2);
        MEM_W(0xc, arg0) = 0xA;
        break;
    case 5:
        temp_t4 = MEM_W(0xec, S32(D_80095528));
        sp74 = 0x3C;
        sp84 = S32(D_80095528);
        sp7C = 0xA0;
        sp78 = 0x68;
        var_s7 = MEM_W(0, D_800DF7D8);
        sp8A = uint16_t(temp_t4);
        MEM_W(0xc, arg0) = 0xC;
        break;
    case 2:
        temp_t9 = MEM_W(0xc4, S32(D_80095320));
        temp_s7 = MEM_W(0, D_800DF6E0);
        sp74 = 0x33;
        sp84 = S32(D_80095320);
        sp7C = 0x130;
        sp78 = 0x98;
        sp8A = uint16_t(temp_t9);
        MEM_W(0xc, arg0) = 0x12;
        MEM_W(0, frame.local(0x80)) = temp_s7;
    default:
        var_s7 = MEM_W(0, frame.local(0x80));
        break;
    }
    var_v1 = MEM_BU(0, var_s6);
    if (var_v1 != 0) {
        do {
            temp_v0 = var_v1 & 0xFF;
            var_a1 = -1;
            ++MEM_W(4, arg0);
            if (temp_v0 >= 0x61 && temp_v0 < 0x7B) {
                var_a1 = temp_v0 - 0x61;
            } else {
                var_v0 = 0;
                if (temp_v0 >= 0x41 && temp_v0 < 0x5B) {
                    var_a1 = temp_v0 - 0x41;
                } else {
                    var_v1_2 = S32(D_80095618);
loop_16:;
                    if (temp_v0 == MEM_BU(0, var_v1_2)) {
                        var_a1 = var_v0 + 0x1A;
                    } else {
                        ++var_v0;
                        var_v1_2 += 1;
                        if (var_v0 != 0x21) {
                            goto loop_16;
                        }
                    }
                }
            }
            if (var_a1 < sp74 && var_a1 >= 0) {
                temp_v0_2 = sp84 + var_a1 * 4;
                var_s3 = MEM_HU(2, temp_v0_2);
                temp_a2 = sp7C;
                temp_t3 = (MEM_W(4, temp_v0_2) - var_s3) & 0xFF;
                if (arg2 != 0) {
                    temp_v0_3 = arg2 - temp_t3;
                    temp_a0 = temp_v0_3 >> 1;
                    temp_t0 = temp_v0_3 & 1;
                    var_s0 = temp_a0 & 0xFF;
                    var_s2 = temp_t3;
                    if (temp_t0 != 0) {
                        var_s0 = (temp_a0 + 1) & 0xFF;
                    }
                    temp_a3 = MEM_W(0xc, arg0);
                    temp_t7_2 = MEM_BU(0, var_s7);
                    sp58 = temp_t0;
                    var_s1 = var_s0;
                    frame.call(func_80051ABC, arg0, var_s7, temp_a2, temp_a3, sp78, var_s3, MEM_W(8, arg0), 0, var_s0, temp_t7_2);
                    MEM_W(8, arg0) += var_s1;
                    if (temp_t0 != 0) {
                        var_s1 = (var_s0 - 1) & 0xFF;
                    }
                } else {
                    var_s2 = temp_t3;
                    if (MEM_BU(1, var_s6) == 0x2C) {
                        var_s1 = 0;
                    } else {
                        var_s2 = temp_t3;
                        var_s1 = 1;
                        if (U32(MEM_W(0x34, arg0)) != 4) {
                            var_s2 = temp_t3;
                        } else {
                            var_s1 = 0;
                        }
                    }
                }
            } else if (arg2 != 0) {
                var_s1 = arg2 & 0xFF;
                var_s3 = sp8A;
                var_s2 = 0;
            } else {
                var_s3 = sp8A;
                var_s2 = 0;
                if (U32(MEM_W(0x34, arg0)) != 2) {
                    var_s3 = sp8A;
                    var_s2 = 0;
                    var_s1 = 4;
                } else {
                    var_s1 = 8;
                }
            }
            frame.call(func_80051ABC, arg0, var_s7, sp7C, MEM_W(0xc, arg0), sp78, var_s3, MEM_W(8, arg0), var_s2, var_s1, MEM_BU(0, var_s7));
            temp_v0_4 = U32(MEM_W(0x34, arg0));
            MEM_W(8, arg0) = MEM_W(8, arg0) + var_s2 + var_s1;
            ++var_s6;
            if (temp_v0_4 == 4 || temp_v0_4 == 5) {
                temp_v0_5 = MEM_BU(0, var_s6);
                if (temp_v0_5 != 0 && temp_v0_5 != 0x20) {
                    MEM_W(8, arg0) -= 2;
                }
            }
            var_v1 = MEM_BU(0, var_s6);
        } while (var_v1 != 0);
    }
    temp_s0 = arg0 + 0x14;
    temp_a1 = sp78 * 2;
    temp_s1 = temp_a1;
    frame.call(func_8006C910, temp_s0, temp_a1, MEM_W(0xc, arg0), 1);
    temp_v0_6 = U32(MEM_W(0x34, arg0));
    if (temp_v0_6 == 4 || temp_v0_6 == 5) {
        frame.call(func_8006C910, temp_s0, temp_s1, MEM_W(0xc, arg0), 2);
    }
}

extern "C" void func_80051904(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x58);
    int32_t temp_t4 = 0, var_a3 = 0, var_s4 = 0, var_t1 = 0, var_t2 = 0, var_v0_2 = 0, temp_s6 = 0, var_t0 = 0, temp_s5 = 0, var_v1 = 0, var_a2 = 0, var_v0 = 0, temp_v0 = 0;
    var_s4 = arg1;
    MEM_W(8, arg0) = 0;
    MEM_W(0xc, arg0) = 0;
    temp_s6 = MEM_HU(0x36, S32(D_80095400));
    temp_s5 = MEM_W(0, D_800DF6E8);
    MEM_W(0xc, arg0) = 0x10;
    var_a2 = MEM_BU(0, var_s4);
    if (var_a2 != 0) {
        do {
            var_a3 = -1;
            ++MEM_W(4, arg0);
            var_v1 = S32(D_8009563C);
            var_v0_2 = 0;
loop_3:;
            if ((var_a2 & 0xFF) == MEM_BU(0, var_v1)) {
                var_a3 = var_v0_2;
            } else {
                ++var_v0_2;
                var_v1 += 1;
                if (var_v0_2 != 0x21) {
                    goto loop_3;
                }
            }
            if (var_a3 < 0xE && var_a3 >= 0) {
                temp_v0 = S32(D_80095400) + var_a3 * 4;
                var_t0 = MEM_HU(2, temp_v0);
                var_t2 = 1;
                var_t1 = (MEM_W(4, temp_v0) - var_t0) & 0xFF;
            } else {
                var_t0 = temp_s6 & 0xFFFF;
                var_t1 = 0;
                var_t2 = 4;
            }
            frame.call(func_80051ABC, arg0, temp_s5, 0x58, 0x10, MEM_W(0, arg0), var_t0, MEM_W(8, arg0), var_t1, var_t2, MEM_BU(0, temp_s5));
            ++var_s4;
            temp_t4 = MEM_W(8, arg0) + var_t1 + var_t2;
            MEM_W(8, arg0) = temp_t4;
            var_a2 = MEM_BU(0, var_s4);
            var_v0 = var_a2;
            if (var_a2 != 0 && var_v0 != 0x20) {
                MEM_W(8, arg0) = temp_t4 - 2;
                var_a2 = MEM_BU(0, var_s4);
                var_v0 = var_a2;
            }
        } while (var_v0 != 0);
    }
    frame.call(func_8006C910, arg0 + 0x14, MEM_W(0, arg0) * 2, 0x10, 2);
}

extern "C" void func_80051ABC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const int32_t arg7 = MEM_W(0x1c, ctx->r29);
    const int32_t arg8 = MEM_W(0x20, ctx->r29);
    const int32_t arg9 = MEM_W(0x24, ctx->r29);
    const Frame frame(rdram, ctx, 0x68);
    int32_t result1 = 0, sp38 = 0, sp34 = 0, temp_a3_2 = 0, temp_t1 = 0, temp_t6 = 0, temp_t7 = 0, temp_t9 = 0, temp_v1 = 0, var_a0 = 0, var_a1 = 0, var_s5 = 0, var_t0 = 0, var_t0_2 = 0, var_t2 = 0, var_s3 = 0, var_s4 = 0, var_t3 = 0, var_v0 = 0, temp_a3 = 0, var_a2 = 0, var_t4 = 0;
    result1 = frame.call(func_8006CA28, arg0 + 0x14);
    var_s3 = result1 + (arg6 >> 1);
    var_s4 = arg1 + (arg5 >> 1);
    temp_t1 = uint8_t(arg9) & 0xF;
    var_s5 = arg3;
    if (arg3 != 0) {
        sp34 = arg5 & 1;
        sp38 = arg6 & 1;
        do {
            var_a0 = sp38;
            var_t2 = sp34;
            var_v0 = var_s3;
            var_t3 = var_s4;
            var_a2 = MEM_BU(0, var_s3);
            var_t4 = MEM_BU(0, var_s4);
            var_t0 = arg7;
            if (arg7 != 0) {
                do {
                    temp_v1 = MEM_W(0x34, arg0);
                    if (var_t2 != 0) {
                        var_a1 = var_t4 & 0xF;
                        var_t3 += 1;
                    } else {
                        var_t4 = MEM_BU(0, var_t3);
                        var_a1 = (var_t4 >> 4) & 0xFF;
                    }
                    if (var_a0 != 0) {
                        if ((temp_v1 == 4 || temp_v1 == 5) && var_t0 == arg7 && MEM_W(8, arg0) != 0) {
                            MEM_B(0, var_v0) = var_a2 | var_a1;
                            var_v0 += 1;
                        } else {
                            MEM_B(0, var_v0) = (var_a2 & 0xF0) | var_a1;
                            var_v0 += 1;
                        }
                    } else {
                        temp_a3 = MEM_BU(0, var_v0);
                        if ((temp_v1 == 4 || temp_v1 == 5) && var_t0 == arg7 && MEM_W(8, arg0) != 0) {
                            var_a2 = (temp_a3 | (var_a1 * 0x10)) & 0xFF;
                        } else {
                            var_a2 = ((temp_a3 & 0xF) | (var_a1 * 0x10)) & 0xFF;
                        }
                    }
                    var_t0 -= 1;
                    var_a0 ^= 1;
                    var_t2 ^= 1;
                } while (var_t0 != 0);
            }
            var_t0_2 = arg8;
            if (arg8 != 0) {
                temp_a3_2 = -(arg8 & 3);
                if (temp_a3_2 != 0) {
                    do {
                        var_t0_2 -= 1;
                        if (var_a0 != 0) {
                            MEM_B(0, var_v0) = (var_a2 & 0xF0) | temp_t1;
                            var_v0 += 1;
                        } else {
                            var_a2 = ((MEM_BU(0, var_v0) & 0xF) | (temp_t1 * 0x10)) & 0xFF;
                        }
                        var_a0 ^= 1;
                    } while (temp_a3_2 + arg8 != var_t0_2);
                    if (var_t0_2 != 0) {
                        goto loop_28;
                    }
                } else {
                    do {
loop_28:;
                        var_t0_2 -= 4;
                        if (var_a0 != 0) {
                            MEM_B(0, var_v0) = (var_a2 & 0xF0) | temp_t1;
                            var_v0 += 1;
                        } else {
                            var_a2 = ((MEM_BU(0, var_v0) & 0xF) | (temp_t1 * 0x10)) & 0xFF;
                        }
                        temp_t7 = var_a0 ^ 1;
                        if (temp_t7 != 0) {
                            MEM_B(0, var_v0) = (var_a2 & 0xF0) | temp_t1;
                            var_v0 += 1;
                        } else {
                            var_a2 = ((MEM_BU(0, var_v0) & 0xF) | (temp_t1 * 0x10)) & 0xFF;
                        }
                        temp_t6 = temp_t7 ^ 1;
                        if (temp_t6 != 0) {
                            MEM_B(0, var_v0) = (var_a2 & 0xF0) | temp_t1;
                            var_v0 += 1;
                        } else {
                            var_a2 = ((MEM_BU(0, var_v0) & 0xF) | (temp_t1 * 0x10)) & 0xFF;
                        }
                        temp_t9 = temp_t6 ^ 1;
                        if (temp_t9 != 0) {
                            MEM_B(0, var_v0) = (var_a2 & 0xF0) | temp_t1;
                            var_v0 += 1;
                        } else {
                            var_a2 = ((MEM_BU(0, var_v0) & 0xF) | (temp_t1 * 0x10)) & 0xFF;
                        }
                        var_a0 = temp_t9 ^ 1;
                    } while (var_t0_2 != 0);
                }
            }
            var_s5 -= 1;
            if (var_a0 != 0) {
                MEM_B(0, var_v0) = var_a2;
            }
            var_s3 += arg4;
            var_s4 += arg2;
        } while (var_s5 != 0);
    }
}

extern "C" void func_80051DD0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_t7 = 0, var_a1 = 0, var_v0 = 0, var_v1 = 0;
    var_a1 = arg1;
    var_v1 = MEM_BU(0, var_a1);
    var_v0 = 0;
    if (var_v1 != 0) {
loop_1:;
        MEM_B(0, arg0 + var_v0) = var_v1;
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
    MEM_B(0, arg0 + var_v0) = 0;
}

extern "C" void func_80051E18(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8006F63C, D_8009E030);
    frame.call(func_80002168, MEM_W(0, D_8007ED50), 0x20000);
    frame.call(func_80050710, 5, 0);
    frame.call(func_80050810, 0x1E, 0x14, 1, 0, 0);
    frame.call(func_800504F8);
    frame.call(func_8004FC70);
    frame.call(func_8004F43C);
    frame.call(func_80057690, arg0 + 0x128);
    const int32_t result1 = frame.call(func_800020B0, 0x9B2790);
    frame.call(func_8006C928, arg0, result1);
    const int32_t result2 = frame.call(func_800020B0, 0xA51C10);
    frame.call(func_8006C928, arg0 + 0x20, result2);
    const int32_t result3 = frame.call(func_800020B0, 0xA51CF0);
    frame.call(func_8006C928, arg0 + 0x40, result3);
    const int32_t result4 = frame.call(func_800020B0, 0xA51EB0);
    frame.call(func_8006C928, arg0 + 0x60, result4);
    const int32_t result5 = frame.call(func_800020B0, 0x9B28C0);
    frame.call(func_8006C928, arg0 + 0x80, result5);
    const int32_t result6 = frame.call(func_800020B0, 0xA2BF50);
    frame.call(func_8006C928, arg0 + 0xE0, result6);
    MEM_W(0x124, arg0) = frame.call(func_8003C9DC, 0x200);
    const int32_t result7 = frame.call(func_800020B0, 0xA104E0);
    frame.call(func_8006C928, arg0 + 0xA0, result7);
    const int32_t result8 = frame.call(func_800020B0, 0xA14300);
    frame.call(func_8006C928, arg0 + 0xC0, result8);
    const int32_t result9 = frame.call(func_800020B0, 0xA49730);
    frame.call(func_8006C928, arg0 + 0x100, result9);
    MEM_W(0x120, arg0) = frame.call(func_8003C9DC, 0xA4B1C0 - 0xA4AFC0);
    frame.call(func_8006F63C, D_8009E048);
}

extern "C" void func_80051FA8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    frame.call(func_8006F63C, D_8009E064);
    MEM_W(0, D_8007F748) = 0;
    int32_t var_v1 = 0;
    int32_t var_v0 = arg0;
    do {
        var_v1 += 4;
        MEM_B(0x1f89, var_v0) = 0;
        MEM_B(0x1f8a, var_v0) = 0;
        MEM_B(0x1f8b, var_v0) = 0;
        var_v0 += 4;
        MEM_B(0x1f84, var_v0) = 0;
    } while (var_v1 != 0xC);
    frame.call(func_8006F63C, D_8009E074, MEM_W(0, D_80099828));
    frame.call(func_800577EC, arg0 + 0x128, MEM_W(0, D_80099828));
    frame.call(func_8006F63C, D_8009E084, MEM_W(0, D_80099828));
    frame.call(func_8006C958, arg0, 0x9B2790);
    const int32_t temp_a0 = arg0 + 0x20;
    int32_t sp48 = temp_a0;
    frame.call(func_8006C958, temp_a0, 0xA51C10);
    const int32_t temp_a0_2 = arg0 + 0x40;
    int32_t sp44 = temp_a0_2;
    frame.call(func_8006C958, temp_a0_2, 0xA51CF0);
    const int32_t temp_a0_3 = arg0 + 0x60;
    const int32_t sp40 = temp_a0_3;
    frame.call(func_8006C958, temp_a0_3, 0xA51EB0);
    const int32_t temp_a0_4 = arg0 + 0x80;
    const int32_t sp3C = temp_a0_4;
    frame.call(func_8006C958, temp_a0_4, 0x9B28C0);
    const int32_t temp_a0_5 = arg0 + 0xA0;
    const int32_t sp38 = temp_a0_5;
    frame.call(func_8006C958, temp_a0_5, 0xA104E0);
    const int32_t temp_a0_6 = arg0 + 0xC0;
    const int32_t sp34 = temp_a0_6;
    frame.call(func_8006C958, temp_a0_6, 0xA14300);
    const int32_t temp_a0_7 = arg0 + 0xE0;
    const int32_t sp30 = temp_a0_7;
    frame.call(func_8006C958, temp_a0_7, 0xA2BF50);
    const int32_t temp_a0_8 = arg0 + 0x100;
    const int32_t sp2C = temp_a0_8;
    frame.call(func_8006C958, temp_a0_8, 0xA49730);
    frame.call(func_80002060, MEM_W(0x124, arg0), 0xA23D40, 0xA23F40, 0);
    frame.call(func_80002060, MEM_W(0x120, arg0), 0xA4AFC0, 0xA4B1C0, 0);
    frame.call(func_8006C910, temp_a0_8, 0x20, 0x18, 4);
    frame.call(func_8006CA1C, temp_a0_8, MEM_W(0x120, arg0));
    frame.call(func_8006C910, temp_a0_7, 0x40, 0x40, 4);
    frame.call(func_8006CA1C, temp_a0_7, MEM_W(0x124, arg0));
    frame.call(func_8006C910, temp_a0_4, 0xE0, 0x4E, 0);
    frame.call(func_8006C910, arg0, 0x130, 0x16, 1);
    frame.call(func_8006C9C4, arg0, 0, 0, 0);
    frame.call(func_8006C910, temp_a0, 0x20, 0x3E, 1);
    frame.call(func_8006CA58, temp_a0, 1);
    frame.call(func_8006C9C4, temp_a0, 0xFE, 0xD2, 0x52);
    frame.call(func_8006C910, temp_a0_2, 0x30, 0x37, 1);
    frame.call(func_8006C9C4, temp_a0_2, 0xA0, 0xC3, 0xE5);
    frame.call(func_8006C910, temp_a0_3, 0x20, 0x20, 1);
    frame.call(func_8006C9C4, temp_a0_3, 0x96, 0xB4, 0xDC);
    frame.call(func_8006C910, temp_a0_5, 0x20, 0x20, 0);
    frame.call(func_8006C910, temp_a0_6, 0x20, 0x20, 0);
    const int32_t temp_a0_9 = arg0 + 0x1C3C;
    sp48 = temp_a0_9;
    frame.call(func_8004FD1C, temp_a0_9, 0);
    const int32_t temp_a0_10 = arg0 + 0x1CB8;
    sp44 = temp_a0_10;
    frame.call(func_8004FD1C, temp_a0_10, 1);
    frame.call(func_8004FE4C, temp_a0_9, 0x19);
    frame.call(func_8004FE4C, temp_a0_10, 0x1A);
    frame.call(func_80050674, arg0 + 0x1BDC, 0x3C);
    frame.call(func_80050674, arg0 + 0x1C0C, 0xAF);
    frame.call(func_8004F508, arg0 + 0x1A84, D_8009E094, 2, 0, 0xC4);
    MEM_B(0x2050, arg0) = 0;
    MEM_B(0x1f7c, arg0) = 0;
    MEM_W(0x1f84, arg0) = 0;
    MEM_W(0x1928, arg0) = MEM_W(0, D_80099828);
    frame.call(func_8006F63C, D_8009E098);
    frame.call(func_8006F63C, D_8009E0B0, MEM_W(0, D_80099828));
    MEM_W(0x192c, arg0) = -1;
    MEM_W(0x1930, arg0) = 8;
    MEM_W(0x1f80, arg0) = 0;
    if (MEM_W(0, D_80099828) != 0x2C) {
        MEM_W(0x2054, arg0) = 6;
        frame.call(func_8004F508, arg0 + 0x1934, D_8009E0C0, 2, 1, 0x20);
        return;
    }
    frame.call(func_8006912C, D_80097D00);
    MEM_W(0x2054, arg0) = 8;
    frame.call(func_8004F508, arg0 + 0x1934, D_8009E0C4, 0, 1, 0x20);
    const int32_t sp58 = MEM_W(0, D_8007E700);
    const int32_t result1 = frame.call(wdc_get_count);
    frame.call(func_80015108, result1);
    const int32_t result2 = frame.call(func_80015118);
    const int32_t temp_t6 = result2 >> 0x17;
    const int32_t temp_a1 = MEM_W(0, S32(D_80092ED0));
    const int32_t temp_v1 = S32(D_80092ED0) + temp_t6 % 2 * 4;
    MEM_W(0, S32(D_80092ED0)) = MEM_W(0xc, temp_v1);
    MEM_W(0xc, temp_v1) = temp_a1;
    const int32_t result3 = frame.call(func_80015118);
    const int32_t temp_v1_2 = S32(D_80092ED0) + (result3 >> 0x17) % 3 * 4;
    const int32_t temp_t3 = MEM_W(8, temp_v1_2);
    const int32_t temp_a1_2 = MEM_W(4, S32(D_80092ED0));
    const int32_t temp_a0_11 = sp58;
    MEM_W(4, S32(D_80092ED0)) = temp_t3;
    MEM_W(8, temp_v1_2) = temp_a1_2;
    frame.call(func_80015108, temp_a0_11);
}

extern "C" void func_8005240C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80057BFC, arg0 + 0x128);
    MEM_W(0x1928, arg0) = 0x2C;
    MEM_W(0, D_80099828) = 0x2C;
    frame.call(func_80053A2C, arg0);
    MEM_W(0, D_80099AF0) = 1;
}

extern "C" void func_80052458(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8004F7D4, arg0 + 0x1934);
    frame.call(func_8004F7D4, arg0 + 0x1A84);
    frame.call(func_80057E18, arg0 + 0x128);
    frame.call(func_800502E0, arg0 + 0x1C3C);
    frame.call(func_800502E0, arg0 + 0x1CB8);
    const int32_t temp_t6 = MEM_W(0, D_80095688) == 0;
    MEM_W(0, D_80095688) = temp_t6;
    if (temp_t6 != 0) {
        if (MEM_W(0x2054, arg0) != 0) {
            frame.call(func_800559BC, arg0);
        }
        if (MEM_W(0, D_80099828) == 0xE || MEM_W(0, D_80099828) == 5 || MEM_W(0, D_80099828) == 6 || MEM_W(0, D_80099828) == 0xF) {
            frame.call(func_80053494, arg0);
        }
        if (MEM_BU(0x2058, arg0) != 0 && S32(frame.call(func_80044264)) != 0) {
            MEM_W(0, D_800927A4) = MEM_W(0, D_80099970) * 7;
            MEM_B(0x2058, arg0) = 0U;
            MEM_W(0x1f80, arg0) = 0;
        }
        if (MEM_W(0, D_80099828) == 0x18 && MEM_BU(0x2058, arg0) == 0 && MEM_W(0x192c, arg0) == 0xF) {
            int32_t var_v0 = MEM_W(0x1f80, arg0) + 1;
            MEM_W(0x1f80, arg0) = var_v0;
            if (var_v0 >= 0x2CC) {
                MEM_W(0, D_800927A4) = MEM_W(0, D_800927A4) >> 1;
                var_v0 = MEM_W(0x1f80, arg0);
            }
            if (var_v0 >= 0x2D6) {
                MEM_W(0, D_800927A4) = 0;
                if (MEM_W(0, D_80099AF0) == 1) {
                    MEM_W(0x1930, arg0) = 9;
                } else {
                    MEM_W(0x1930, arg0) = 0xA;
                }
                const int32_t temp_a0 = MEM_W(0x1930, arg0);
                MEM_B(0x2058, arg0) = 1U;
                MEM_W(0x192c, arg0) = temp_a0;
                frame.call(func_800441D8, temp_a0);
            }
        }
    }
}

extern "C" void func_800525E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x2050, arg0);
}

extern "C" void func_800525EC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x1928, arg0);
}

extern "C" void func_800525F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    switch (U32(MEM_W(0, D_80099828))) {
    case 44:
        frame.call(func_800532D0, arg0);
        return;
    case 0:
    case 1:
    case 10:
        frame.call(func_80053328, arg0);
        return;
    case 5:
    case 6:
    case 14:
    case 15:
        frame.call(func_8005359C, arg0);
        return;
    case 43:
        frame.call(func_800538BC, arg0);
        return;
    case 4:
    case 7:
    case 8:
    case 9:
    case 11:
    case 12:
    case 13:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 28:
    case 29:
    case 30:
    case 31:
    case 35:
    case 37:
    case 38:
    case 42:
        frame.call(func_800533C8, arg0);
        return;
    case 2:
    case 3:
    case 16:
    case 26:
    case 27:
    case 32:
    case 33:
    case 34:
    case 36:
    case 39:
    case 40:
    case 41:
        frame.call(func_80053448, arg0);
        return;
    case 45:
        frame.call(func_800500E0, arg0 + 0x1C3C);
        frame.call(func_800500E0, arg0 + 0x1CB8);
        frame.call(func_8005063C, arg0 + 0x1BDC);
        frame.call(func_8005063C, arg0 + 0x1C0C);
        return;
    case 46:
        return;
    default:
        frame.call(func_8006F63C, D_8009E0C8, arg0);
        frame.call(func_8006F63C, D_8009E0E8, U32(MEM_W(0, D_80099828)));
        return;
    }
}

extern "C" void func_800526F4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t result1 = 0, sp24 = 0, temp_a0 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0, var_v0 = 0, temp_t5 = 0;
    temp_a0 = arg0 + 0x128;
    if (MEM_W(0x2054, arg0) == 0) {
        sp24 = temp_a0;
        result1 = frame.call(func_800598E8, temp_a0);
        if (S32(frame.call(func_8005BFC4, result1)) == 0) {
            var_v0 = MEM_W(0, D_80099828);
            if (var_v0 == 0xE) {
                frame.call(func_80044504, 6, 0x3D, 0x4000, 0x20000);
                if (S32(frame.call(func_80056248, arg0)) != 0) {
                    if (MEM_BU(0x1f88, arg0) != 0) {
                        frame.call(func_80059890, sp24, arg0 + 0x1F88);
                    } else {
                        frame.call(func_80059890, sp24, D_8009E0F8);
                    }
                    var_v0 = MEM_W(0, D_80099828);
                    goto block_8;
                }
            } else {
block_8:;
                if (var_v0 == 0xF) {
                    frame.call(func_80044504, 6, 0x3D, 0x4000, 0x20000);
                    if (S32(frame.call(func_80056248, arg0)) != 0) {
                        if (MEM_BU(0x1f88, arg0) != 0) {
                            frame.call(func_800665E8, D_80097D00, arg0 + 0x1F88);
                        } else {
                            frame.call(func_800665E8, D_80097D00, D_8009E100);
                        }
                        frame.call(func_80067830, D_80097D00);
                        var_v0 = MEM_W(0, D_80099828);
                        goto block_14;
                    }
                } else {
block_14:;
                    if (var_v0 == 0x2B) {
                        if (MEM_W(0x158, S32(D_80098E40)) != 0) {
                            MEM_W(0x158, S32(D_80098E40)) = 0x8A;
                            MEM_W(0x15c, S32(D_80098E40)) = 1;
                        }
                        if (S32(frame.call(func_80058B08, sp24)) == 0 && S32(frame.call(func_80066914, D_80097D00)) > 0) {
                            frame.call(func_80044504, 6, 0x3D, 0x4000, 0x20000);
                            MEM_W(0x2054, arg0) = 7;
                            goto block_28;
                        }
                        goto block_20;
                    }
block_20:;
                    temp_v0 = frame.call(func_80058FA8, sp24);
                    temp_v1 = temp_v0;
                    if (temp_v0 != MEM_W(0x1928, arg0)) {
                        MEM_W(0x1928, arg0) = temp_v0;
                        temp_v0_2 = MEM_W(0x204c, arg0) + 1;
                        temp_t5 = arg0 + temp_v0_2 * 4;
                        MEM_W(0x204c, arg0) = temp_v0_2;
                        MEM_W(0x1f98, temp_t5) = temp_v1;
                        if (S32(frame.call(func_80058F9C, sp24)) != 0) {
                            MEM_W(0x2054, arg0) = 3;
                        } else {
                            MEM_W(0x2054, arg0) = 1;
                        }
                        if (MEM_W(0x1928, arg0) == 0x2D) {
                            MEM_W(0x2054, arg0) = 5;
                        }
                        if (MEM_W(0, D_80099828) == 0x2C) {
                            MEM_W(0x2054, arg0) = 6;
                        }
block_28:;
                        MEM_B(0x2050, arg0) = 0;
                    }
                }
            }
        }
    }
}

extern "C" void func_80052914(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t sp24 = 0, sp20 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_t6 = 0, temp_t8 = 0, var_v0 = 0, var_v0_2 = 0, var_v1 = 0, temp_t0 = 0;
    temp_a0 = arg0 + 0x128;
    if (MEM_W(0x2054, arg0) == 0 && (sp24 = temp_a0, S32(frame.call(func_8005BFC4, frame.call(func_800598E8, temp_a0))) == 0) && MEM_W(0, D_80099828) != 0x11 && MEM_W(0, D_80099828) != 0 && MEM_W(0, D_80099828) != 0x17 && MEM_W(0, D_80099828) != 0x2B && MEM_W(0, D_80099828) != 2 && MEM_W(0, D_80099828) != 0x18 && ((MEM_W(0, D_80099828) != 0x1A && MEM_W(0, D_80099828) != 0x1B && MEM_W(0, D_80099828) != 0x29 && MEM_W(0, D_80099828) != 0x22) || S32(frame.call(func_80058B40, sp24)) == 0 && S32(frame.call(func_80058B88, sp24)) == 0) && ((MEM_W(0, D_80099828) != 0x10 && MEM_W(0, D_80099828) != 0x28 && MEM_W(0, D_80099828) != 0x21) || S32(frame.call(func_80058B64, sp24)) == 0)) {
        if (MEM_W(0, D_80099828) == 0xE || MEM_W(0, D_80099828) == 0xF) {
            var_v0 = 0;
            if (MEM_BU(0x1f88, arg0) != 0) {
                do {
                    temp_t8 = (var_v0 + 1) & 0xFF;
                    temp_t0 = MEM_BU(0x1f88, arg0 + temp_t8);
                    var_v0 = temp_t8;
                } while (temp_t0 != 0);
            }
            if (var_v0 > 0) {
                sp24 = var_v0;
                frame.call(func_80044504, 6, 0x3C, 0x4000, 0x20000);
                temp_a0_2 = arg0 + 0x1D6C;
                MEM_B(0x1f87, arg0 + sp24) = 0;
                sp20 = temp_a0_2;
                frame.call(func_80050BDC, temp_a0_2, 1, arg0 + 0x1F88, 0);
                frame.call(func_80051010, temp_a0_2, 1);
            }
        } else {
            var_v0_2 = MEM_W(0x204c, arg0) - 1;
            MEM_W(0x204c, arg0) = var_v0_2;
            var_v1 = MEM_W(0x1f98, arg0 + var_v0_2 * 4);
            if (var_v1 == 1 || var_v1 == 0xE) {
                do {
loop_26:;
                    temp_t6 = var_v0_2 - 1;
                    MEM_W(0x204c, arg0) = temp_t6;
                    var_v1 = MEM_W(0x1f98, arg0 + temp_t6 * 4);
                    var_v0_2 = temp_t6;
                    if (var_v1 == 1) {
                        goto loop_26;
                    }
                } while (var_v1 == 0xE);
            }
            MEM_W(0x1928, arg0) = var_v1;
            MEM_B(0x2050, arg0) = 0;
            frame.call(func_80058BAC, sp24, var_v1);
            if (S32(frame.call(func_80058F9C, sp24)) != 0) {
                MEM_W(0x2054, arg0) = 3;
                return;
            }
            MEM_W(0x2054, arg0) = 1;
        }
    }
}

extern "C" void func_80052B24(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x2054, arg0) == 0) {
        frame.call(func_80058798, arg0 + 0x128);
    }
}

extern "C" void func_80052B54(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x2054, arg0) == 0) {
        frame.call(func_80058774, arg0 + 0x128);
    }
}

extern "C" void func_80052B84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x2054, arg0) == 0) {
        frame.call(func_800587BC, arg0 + 0x128);
    }
}

extern "C" void func_80052BB4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x2054, arg0) == 0) {
        frame.call(func_800588CC, arg0 + 0x128);
    }
}

extern "C" void func_80052BE4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0;
    if (MEM_W(0x204c, arg0) >= 0) {
        do {
            frame.call(func_8006F63C, D_8009E108, MEM_W(0x1f98, var_s1));
            ++var_s0;
            var_s1 += 4;
        } while (MEM_W(0x204c, arg0) >= var_s0);
    }
    int32_t var_v0 = MEM_W(0, D_80099828);
    if (var_v0 == 0x2C) {
        frame.call(func_800526F4, arg0);
        var_v0 = MEM_W(0, D_80099828);
    }
    if (var_v0 == 0xE || var_v0 == 0xF) {
        MEM_W(0x1f68, arg0) = 6;
        MEM_W(0x1f64, arg0) = 6;
        frame.call(func_800526F4, arg0);
    }
}

extern "C" void func_80052CA0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800589DC, arg0 + 0x128);
}

extern "C" void func_80052CC4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x2054, arg0) == 0) {
        switch (MEM_W(0, D_80099828)) {
        case 17:
        case 19:
        case 21:
            if (S32(frame.call(func_800664F4, D_80097D00)) != 0) {
                MEM_W(0, D_80099AF0) = MEM_W(0, D_80099AF0) == 0;
                frame.call(func_80058650, arg0 + 0x128);
                MEM_W(0x2054, arg0) = 1;
                return;
            }
            break;
        case 7:
        case 8:
        case 28:
        case 31:
        case 37:
            if (S32(frame.call(func_80066558, D_80097D00)) != 0) {
                frame.call(func_80058650, arg0 + 0x128);
                MEM_W(0x2054, arg0) = 7;
            }
            break;
        }
    }
}

extern "C" void func_80052D84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0x2054, arg0) == 0) {
        if (MEM_W(0, D_80099828) == 0xE || MEM_W(0, D_80099828) == 0xF) {
            frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
            const int32_t temp_t8 = MEM_W(0x1f6c, arg0) + 1;
            const int32_t temp_hi = temp_t8 % 7;
            MEM_W(0x1f6c, arg0) = temp_t8;
            MEM_W(0x1f6c, arg0) = temp_hi;
            MEM_W(0x2054, arg0) = 4;
            return;
        }
        frame.call(func_8005821C, arg0 + 0x128, 1);
        if (S32(frame.call(func_8004F654, arg0 + 0x1A84)) != 0 || S32(frame.call(func_8004F654, arg0 + 0x1934)) != 0) {
            MEM_W(0x2054, arg0) = 2;
        }
        MEM_B(0x2050, arg0) = 0;
    }
}

extern "C" void func_80052E3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0x2054, arg0) == 0) {
        if (MEM_W(0, D_80099828) == 0xE || MEM_W(0, D_80099828) == 0xF) {
            frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
            const int32_t temp_t8 = MEM_W(0x1f6c, arg0) - 1;
            const int32_t temp_hi = (temp_t8 + 7) % 7;
            MEM_W(0x1f6c, arg0) = temp_t8;
            MEM_W(0x1f6c, arg0) = temp_hi;
            MEM_W(0x2054, arg0) = 4;
            return;
        }
        frame.call(func_8005821C, arg0 + 0x128, 0);
        if (S32(frame.call(func_8004F654, arg0 + 0x1A84)) != 0 || S32(frame.call(func_8004F654, arg0 + 0x1934)) != 0) {
            MEM_W(0x2054, arg0) = 2;
        }
        MEM_B(0x2050, arg0) = 0;
    }
}

extern "C" void func_80052EF8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0x2054, arg0) == 0 && (MEM_W(0, D_80099828) == 0xE || MEM_W(0, D_80099828) == 0xF)) {
        frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
        const int32_t temp_t8 = MEM_W(0x1f70, arg0) - 1;
        const int32_t temp_t1 = (temp_t8 + 7) % 7;
        MEM_W(0x1f70, arg0) = temp_t8;
        MEM_W(0x1f70, arg0) = temp_t1;
        MEM_W(0x2054, arg0) = 4;
    }
}

extern "C" void func_80052F7C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0x2054, arg0) == 0 && (MEM_W(0, D_80099828) == 0xE || MEM_W(0, D_80099828) == 0xF)) {
        frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
        const int32_t temp_t8 = MEM_W(0x1f70, arg0) + 1;
        const int32_t temp_t0 = temp_t8 % 7;
        MEM_W(0x1f70, arg0) = temp_t8;
        MEM_W(0x1f70, arg0) = temp_t0;
        MEM_W(0x2054, arg0) = 4;
    }
}

extern "C" void func_80052FFC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = arg0 + 0x128;
}

extern "C" void func_80053008(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_a0 = 0, var_v0 = 0, var_v1 = 0;
    uint32_t temp_t6 = 0;
    temp_t6 = U32(MEM_W(0x1928, arg0));
    switch (temp_t6) {
    case 17:
        frame.call(func_80054278, arg0);
        break;
    case 18:
    case 20:
        frame.call(func_80054548, arg0);
        break;
    case 19:
        frame.call(func_80054368, arg0);
        break;
    case 21:
        frame.call(func_800546B4, arg0);
        break;
    case 23:
    case 25:
        frame.call(func_800547EC, arg0);
        break;
    case 24:
        frame.call(func_800548F0, arg0);
        break;
    case 43:
        frame.call(func_80055334, arg0);
        break;
    case 11:
        frame.call(func_800549E0, arg0);
        break;
    case 0:
        frame.call(func_80053AAC, arg0);
        break;
    case 44:
        frame.call(func_80053A2C, arg0);
        break;
    case 1:
        frame.call(func_80053BFC, arg0);
        break;
    case 12:
        frame.call(func_80053CE8, arg0);
        break;
    case 13:
        frame.call(func_80053E1C, arg0);
        break;
    case 5:
    case 6:
    case 14:
    case 15:
        frame.call(func_80053F30, arg0);
        break;
    case 16:
        frame.call(func_80054198, arg0);
        break;
    case 26:
    case 27:
        frame.call(func_800541F4, arg0);
        break;
    case 9:
        frame.call(func_80054AF8, arg0);
        break;
    case 7:
        frame.call(func_80055820, arg0);
        break;
    case 8:
        frame.call(func_80055894, arg0);
        break;
    case 28:
    case 31:
    case 37:
        frame.call(func_80054C24, arg0);
        break;
    case 4:
    case 29:
    case 38:
    case 42:
        frame.call(func_80054CC8, arg0);
        break;
    case 30:
        frame.call(func_80054DE0, arg0);
        break;
    case 36:
        frame.call(func_80055188, arg0);
        break;
    case 32:
        frame.call(func_80054F0C, arg0);
        break;
    case 35:
        frame.call(func_80054F68, arg0);
        break;
    case 33:
        frame.call(func_800550D0, arg0);
        break;
    case 34:
        frame.call(func_8005512C, arg0);
        break;
    case 39:
        frame.call(func_800551F8, arg0);
        break;
    case 40:
        frame.call(func_80055254, arg0);
        break;
    case 41:
        frame.call(func_800552B0, arg0);
        break;
    case 2:
        frame.call(func_80055760, arg0);
        break;
    case 3:
        frame.call(func_800557C4, arg0);
        break;
    case 22:
        frame.call(func_80055908, arg0);
        break;
    case 45:
        frame.call(func_8004DD54);
        MEM_W(0x204c, arg0) -= 1;
        break;
    default:
        frame.call(func_8006F63C, D_8009E10C);
        break;
    }
    MEM_W(0, D_80099828) = U32(MEM_W(0x1928, arg0));
    var_a0 = MEM_W(0x204c, arg0);
    var_v0 = 0;
    var_v1 = arg0;
    if (var_a0 > 0) {
        do {
            if (S32(U32(MEM_W(0, D_80099828))) == MEM_W(0x1f98, var_v1)) {
                MEM_W(0x204c, arg0) = var_v0;
                var_a0 = var_v0;
            }
            ++var_v0;
            var_v1 += 4;
        } while (var_v0 < var_a0);
    }
}

extern "C" void func_800532D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8006DA18, arg0 + 0x80, 0x32, 0x50, 0x15, 0x20, 0x1A);
    frame.call(func_80051114, arg0 + 0x1D34, 0xA2, 0);
}

extern "C" void func_80053328(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_800500E0, arg0 + 0x1C3C);
    frame.call(func_800500E0, arg0 + 0x1CB8);
    frame.call(func_80057FD4, arg0 + 0x128);
    const int32_t temp_a0 = MEM_W(0x1bd4, arg0);
    frame.call(func_800245AC, temp_a0, 0x32, 0x138 - temp_a0, 0x46);
    frame.call(func_8004F840, arg0 + 0x1934);
    const int32_t temp_a0_2 = MEM_W(0x1bd8, arg0);
    frame.call(func_800245AC, temp_a0_2, 0, 0x138 - temp_a0_2, 0x1E0);
    frame.call(func_8004F840, arg0 + 0x1A84);
    frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
    frame.call(func_8005063C, arg0 + 0x1BDC);
    frame.call(func_8005063C, arg0 + 0x1C0C);
}

extern "C" void func_800533C8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_800500E0, arg0 + 0x1C3C);
    frame.call(func_800500E0, arg0 + 0x1CB8);
    frame.call(func_80057FD4, arg0 + 0x128);
    const int32_t temp_a0 = MEM_W(0x1bd4, arg0);
    frame.call(func_800245AC, temp_a0, 0x32, 0x138 - temp_a0, 0x46);
    frame.call(func_8004F840, arg0 + 0x1934);
    frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
    frame.call(func_8005063C, arg0 + 0x1BDC);
    frame.call(func_8005063C, arg0 + 0x1C0C);
}

extern "C" void func_80053448(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_800500E0, arg0 + 0x1C3C);
    frame.call(func_800500E0, arg0 + 0x1CB8);
    frame.call(func_80057FD4, arg0 + 0x128);
    frame.call(func_8005063C, arg0 + 0x1BDC);
    frame.call(func_8005063C, arg0 + 0x1C0C);
}

extern "C" void func_80053494(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_v0 = 0, var_v0_2 = 0;
    var_v0 = MEM_W(0x1f84, arg0);
    if (var_v0 >= 6) {
        MEM_W(0x1f84, arg0) = 0;
        var_v0 = 0;
    }
    switch (var_v0) {
    case 0:
        frame.call(func_8006C958, arg0 + 0x20, 0xA51630);
        break;
    case 1:
        frame.call(func_8006C958, arg0 + 0x20, 0xA51750);
        break;
    case 2:
        frame.call(func_8006C958, arg0 + 0x20, 0xA51880);
        break;
    case 3:
        frame.call(func_8006C958, arg0 + 0x20, 0xA519C0);
        break;
    case 4:
        frame.call(func_8006C958, arg0 + 0x20, 0xA51AF0);
        break;
    case 5:
        frame.call(func_8006C958, arg0 + 0x20, 0xA51C10);
        break;
    }
    var_v0_2 = MEM_BU(0x1f7c, arg0);
    if (var_v0_2 != 0) {
        var_v0_2 = MEM_BU(0x1f7c, arg0);
        ++MEM_W(0x1f84, arg0);
    }
    MEM_B(0x1f7c, arg0) = uint8_t(var_v0_2 == 0);
}

extern "C" void func_8005359C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    if (MEM_W(0x2054, arg0) != 0) {
        frame.call(func_800559BC, arg0);
    }
    const int32_t temp_s0 = arg0 + 0x40;
    frame.call(func_8006CCD4, temp_s0, 0x89, 0x41, 0, 0);
    frame.call(func_8006CCD4, temp_s0, 0x89, 0x78, 0, 1);
    frame.call(func_8006CCD4, temp_s0, 0x11E, 0x41, 1, 0);
    frame.call(func_8006CCD4, temp_s0, 0x11E, 0x78, 1, 1);
    const int32_t temp_s0_2 = arg0 + 0x60;
    frame.call(func_8006CCD4, temp_s0_2, 0xCD, 0x56, 0, 0);
    frame.call(func_8006CCD4, temp_s0_2, 0xCD, 0x76, 0, 1);
    frame.call(func_8006CCD4, temp_s0_2, 0xED, 0x56, 1, 0);
    frame.call(func_8006CCD4, temp_s0_2, 0xED, 0x76, 1, 1);
    int32_t var_s0 = 0x41;
    do {
        frame.call(func_8006CCD4, arg0, 8, var_s0, 0, 0);
        var_s0 += 0x16;
    } while (var_s0 != 0xAF);
    frame.call(func_800500E0, arg0 + 0x1C3C);
    frame.call(func_800500E0, arg0 + 0x1CB8);
    frame.call(func_8005063C, arg0 + 0x1BDC);
    frame.call(func_8005063C, arg0 + 0x1C0C);
    const int32_t temp_a0 = MEM_W(0x1bd8, arg0);
    frame.call(func_800245AC, temp_a0, 0, 0x138 - temp_a0, 0x1E0);
    frame.call(func_8004F840, arg0 + 0x1A84);
    frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
    const int32_t temp_a0_2 = arg0 + 0x1D6C;
    if (MEM_W(0x2054, arg0) != 1) {
        const int32_t sp2C = temp_a0_2;
        const int32_t result1 = frame.call(func_80050F64, temp_a0_2);
        int32_t sp34 = 0xEA - (result1 >> 1);
        if (S32(frame.call(func_80050B34, temp_a0_2)) == 0xC) {
            sp34 += 3;
        }
        const int32_t result2 = frame.call(func_80050B28, sp2C);
        frame.call(func_8006CA58, result2, 0);
        frame.call(func_80051028, sp2C, sp34, 0x6E);
        frame.call(func_80051028, arg0 + 0x1DA4, 0x19, 0x4F);
        frame.call(func_80051028, arg0 + 0x1DDC, 0x19, 0x5B);
        frame.call(func_80051028, arg0 + 0x1E14, 0x19, 0x67);
        frame.call(func_80051028, arg0 + 0x1E4C, 0x19, 0x73);
        frame.call(func_80051028, arg0 + 0x1E84, 0x19, 0x7F);
        frame.call(func_80051028, arg0 + 0x1EBC, 0x19, 0x8B);
        frame.call(func_80051028, arg0 + 0x1EF4, 0x19, 0x97);
        frame.call(func_8006CCD4, arg0 + 0x20, MEM_W(0x1f74, arg0) - 9, MEM_W(0x1f78, arg0) - 0xB, 0, 0);
        if (S32(frame.call(func_80050B34, sp2C)) < 0xC) {
            const int32_t temp_s0_3 = arg0 + 0x1D34;
            if (MEM_W(0x1f84, arg0) < 5) {
                const int32_t result3 = frame.call(func_80050B28, temp_s0_3);
                frame.call(func_8006CA58, result3, 0);
                const int32_t result4 = frame.call(func_80050F64, sp2C);
                frame.call(func_8005118C, temp_s0_3, MEM_BU(0, S32(D_80095650) + (MEM_W(0x1f64, arg0) * 7 + MEM_W(0x1f68, arg0))), result4 + sp34, 0x6E);
            }
        }
    }
}

extern "C" void func_800538BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_800500E0, arg0 + 0x1C3C);
    frame.call(func_800500E0, arg0 + 0x1CB8);
    frame.call(func_8005063C, arg0 + 0x1BDC);
    frame.call(func_8005063C, arg0 + 0x1C0C);
    frame.call(func_800245AC, 0x85, 0x32, 0xB3, 0x46);
    frame.call(func_8004F840, arg0 + 0x1934);
    frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
    int32_t var_s0 = 0x41;
    do {
        frame.call(func_8006CCD4, arg0, 8, var_s0, 0, 0);
        var_s0 += 0x16;
    } while (var_s0 < 0xAF);
    frame.call(func_80057FD4, arg0 + 0x128);
    if (MEM_W(0x2054, arg0) == 0) {
        frame.call(func_8006DA18, arg0 + 0xE0, 0xE6, 0x69, 4, 0x20, 0x20);
        frame.call(func_8006CCD4, arg0 + 0xA0, 0x106, 0x44, 0, 0);
        frame.call(func_8006CCD4, arg0 + 0xC0, 0xE6, 0x44, 0, 0);
        frame.call(func_8006CCD4, arg0 + 0x100, 0x1E, 0x5A, 0, 0);
        frame.call(func_80051028, arg0 + 0x1E4C, 0x46, 0x5C);
        frame.call(func_80051028, arg0 + 0x1E84, 0x46, 0x66);
        int32_t var_s1 = arg0 + 0x1D34;
        int32_t var_s0_2 = 0x73;
        do {
            frame.call(func_80051028, var_s1, 0x1E, var_s0_2);
            var_s0_2 += 0xA;
            var_s1 += 0x38;
        } while (var_s0_2 != 0xA5);
    }
}

extern "C" void func_80053A2C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0x192c, arg0) != 7) {
        MEM_W(0x1930, arg0) = 7;
    }
    frame.call(func_8006F63C, D_8009E134, arg0);
    const int32_t temp_a0 = arg0 + 0x1D34;
    const int32_t sp1C = temp_a0;
    frame.call(func_80050BDC, temp_a0, 9, D_8009E144, 0);
    frame.call(func_80050FC4, temp_a0, 0x8F, 0xB2, 0xCC);
    frame.call(func_80051010, temp_a0, 1);
}

extern "C" void func_80053AAC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    if (MEM_W(0x192c, arg0) != 8) {
        MEM_W(0x1930, arg0) = 8;
    }
    frame.call(func_80050030, arg0 + 0x1C3C, 0x19);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x1A);
    MEM_W(0x1bd4, arg0) = 0x7C;
    MEM_W(0x1bd8, arg0) = 0x82;
    const int32_t temp_a0 = arg0 + 0x1934;
    const int32_t sp30 = temp_a0;
    frame.call(func_8004F63C, temp_a0, 0);
    const int32_t temp_s5 = arg0 + 0x1A84;
    frame.call(func_8004F63C, temp_s5, 1);
    const int32_t temp_v0 = S32(D_80098E40) + MEM_W(0x1928, arg0) * 8;
    int32_t var_s0 = 0;
    int32_t var_s1 = MEM_W(0, temp_v0);
    if (MEM_W(4, temp_v0) > 0) {
        do {
            const int32_t result1 = frame.call(func_80058AD0, arg0 + 0x128, var_s1);
            frame.call(func_8004F660, temp_s5, result1, var_s0);
            ++var_s0;
            ++var_s1;
        } while (var_s0 < MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8));
    }
    if (MEM_W(0x2054, arg0) != 3) {
        frame.call(func_8004F694, sp30, D_8009E150, 0);
        const int32_t result2 = frame.call(func_80058B08, arg0 + 0x128);
        frame.call(func_8004F7B8, temp_s5, result2);
    }
    MEM_W(0x204c, arg0) = 0;
    MEM_W(0x1f98, arg0) = 0;
}

extern "C" void func_80053BFC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(0x1bd4, arg0) = 0x7C;
    MEM_W(0x1bd8, arg0) = 0x82;
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
    const int32_t temp_s5 = arg0 + 0x1A84;
    frame.call(func_8004F63C, temp_s5, 1);
    const int32_t temp_v0 = S32(D_80098E40) + MEM_W(0x1928, arg0) * 8;
    int32_t var_s0 = 0;
    int32_t var_s1 = MEM_W(0, temp_v0);
    if (MEM_W(4, temp_v0) > 0) {
        do {
            const int32_t result1 = frame.call(func_80058AD0, arg0 + 0x128, var_s1);
            frame.call(func_8004F660, temp_s5, result1, var_s0);
            ++var_s0;
            ++var_s1;
        } while (var_s0 < MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8));
    }
    frame.call(func_8004F7B8, temp_s5, 0);
}

extern "C" void func_80053CE8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_80050030, arg0 + 0x1C3C, 0xF);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x1E);
    MEM_W(0x1bd4, arg0) = 0x87;
    MEM_W(0x1bd8, arg0) = 0x82;
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    const int32_t temp_s5 = arg0 + 0x128;
    const int32_t temp_a1 = MEM_W(0, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8);
    const int32_t sp34 = temp_a1;
    const int32_t temp_s4 = arg0 + 0x1934;
    const int32_t result1 = frame.call(func_80058AD0, temp_s5, temp_a1);
    frame.call(func_8004F694, temp_s4, result1, 2);
    frame.call(func_8004F63C, temp_s4, 1);
    int32_t var_s0 = 0;
    int32_t var_s1 = sp34;
    if (MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8) > 0) {
        do {
            const int32_t result2 = frame.call(func_80058AD0, temp_s5, var_s1);
            frame.call(func_8004F660, temp_s4, result2, var_s0);
            ++var_s0;
            ++var_s1;
        } while (var_s0 < MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8));
    }
    const int32_t result3 = frame.call(func_80058B08, temp_s5);
    frame.call(func_8004F7B8, temp_s4, result3);
}

extern "C" void func_80053E1C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_80050030, arg0 + 0x1C3C, 0xF);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x2D);
    MEM_W(0x1bd4, arg0) = 0x87;
    MEM_W(0x1bd8, arg0) = 0x82;
    frame.call(func_8004F63C, arg0 + 0x1A84, 0);
    const int32_t temp_s4 = arg0 + 0x1934;
    const int32_t sp34 = MEM_W(0, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8);
    frame.call(func_8004F63C, temp_s4, 1);
    int32_t var_s0 = 0;
    int32_t var_s1 = sp34;
    if (MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8) > 0) {
        do {
            const int32_t result1 = frame.call(func_80058AD0, arg0 + 0x128, var_s1);
            frame.call(func_8004F660, temp_s4, result1, var_s0);
            ++var_s0;
            ++var_s1;
        } while (var_s0 < MEM_W(4, S32(D_80098E40) + MEM_W(0x1928, arg0) * 8));
    }
    frame.call(func_8004F7B8, temp_s4, 0);
}

extern "C" void func_80053F30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    int32_t var_s0 = 0;
    frame.call(func_80050030, arg0 + 0x1C3C, 0xA);
    frame.call(func_80050030, arg0 + 0x1CB8, 0x1D);
    frame.call(func_8004F63C, arg0 + 0x1934, 0);
    const int32_t temp_s1 = arg0 + 0x1A84;
    frame.call(func_8004F63C, temp_s1, 0);
    MEM_W(0x1bd8, arg0) = 0x86;
    if (MEM_W(0, D_80099828) == 0xF) {
        var_s0 = arg0 + 0x1F88;
        const int32_t result1 = frame.call(func_80066630, D_80097D00);
        frame.call(func_80051DD0, var_s0, result1);
    } else {
        int32_t var_v1 = 0;
        int32_t var_v0 = arg0;
        do {
            var_v1 += 4;
            MEM_B(0x1f89, var_v0) = 0;
            MEM_B(0x1f8a, var_v0) = 0;
            MEM_B(0x1f8b, var_v0) = 0;
            var_v0 += 4;
            MEM_B(0x1f84, var_v0) = 0;
        } while (var_v1 != 0xC);
        var_s0 = arg0 + 0x1F88;
    }
    frame.call(func_8004F694, temp_s1, D_8009E170, 2);
    MEM_W(0x1f64, arg0) = 6;
    MEM_W(0x1f68, arg0) = 6;
    MEM_W(0x1f6c, arg0) = 6;
    MEM_W(0x1f70, arg0) = 6;
    const int32_t temp_a0 = arg0 + 0x1D34;
    const int32_t sp38 = temp_a0;
    frame.call(func_80050BDC, temp_a0, 0, D_8009E17C, 0);
    const int32_t temp_a0_2 = arg0 + 0x1D6C;
    const int32_t sp30 = temp_a0_2;
    frame.call(func_80050BDC, temp_a0_2, 1, var_s0, 0);
    frame.call(func_80050BDC, arg0 + 0x1DA4, 2, D_8009E180, 0xF);
    frame.call(func_80050BDC, arg0 + 0x1DDC, 3, D_8009E188, 0xF);
    frame.call(func_80050BDC, arg0 + 0x1E14, 4, D_8009E190, 0xF);
    frame.call(func_80050BDC, arg0 + 0x1E4C, 5, D_8009E198, 0xF);
    frame.call(func_80050BDC, arg0 + 0x1E84, 6, D_8009E1A0, 0xF);
    frame.call(func_80050BDC, arg0 + 0x1EBC, 7, D_8009E1A8, 0xF);
    frame.call(func_80050BDC, arg0 + 0x1EF4, 8, D_8009E1B0, 0xF);
    int32_t var_s1 = 0;
    int32_t var_s0_2 = arg0 + 0x1D34;
    do {
        frame.call(func_80050FC4, var_s0_2, 0xA0, 0xC2, 0xE3);
        frame.call(func_80051010, var_s0_2, 1);
        var_s1 += 0x38;
        var_s0_2 += 0x38;
    } while (var_s1 != 0x1F8);
    frame.call(func_80050FC4, sp38, 0xFE, 0xD2, 0x52);
    frame.call(func_80050FC4, sp30, 0xFE, 0xD2, 0x52);
    MEM_W(0x1f74, arg0) = MEM_W(0x1f68, arg0) * 0xF + 0x19;
    MEM_W(0x1f78, arg0) = MEM_W(0x1f64, arg0) * 0xC + 0x4F;
}
