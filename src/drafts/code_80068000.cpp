#include "drafts.h"

extern "C" void func_80068260(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    MEM_W(0x48, S32(D_80092360)) = 0;
    MEM_W(4, S32(D_80092360)) = 1;
    MEM_W(0, S32(D_80092360)) = 1;
    MEM_W(0x70, S32(D_80092360)) = 9;
    MEM_W(0x74, S32(D_80092360)) = 0;
    MEM_W(0x78, S32(D_80092360)) = 0;
    MEM_W(0x7c, S32(D_80092360)) = 0;
    MEM_W(0x88, S32(D_80092360)) = 0;
    MEM_W(0x80, S32(D_80092360)) = 0;
    MEM_W(0x84, S32(D_80092360)) = 9;
    store_float(rdram, S32(D_80092360), 0x8c, 0.0f);
    store_float(rdram, S32(D_80092360), 0x90, 0.0f);
}

extern "C" void func_800682B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(0x103c, arg0) = arg1;
    MEM_W(0x1040, arg0) = arg2;
}

extern "C" void func_800682C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, arg1) = MEM_W(0x1040, arg0);
    ctx->r2 = MEM_W(0x103c, arg0);
}

extern "C" void func_800682D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(0x1044, arg0) = arg1;
    MEM_W(0x1048, arg0) = arg2;
}

extern "C" void func_800682F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x104c, arg0) = 0;
    MEM_W(0x1050, arg0) = 0;
}

extern "C" void func_80068308(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x104c, arg0);
}

extern "C" void func_80068314(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x1050, arg0);
}

extern "C" void func_80068320(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    ctx->r2 = S32(MEM_W(0, S32(D_80099AF4) + MEM_BU(0, D_80099983) * 4));
}

extern "C" void func_80068344(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    const int32_t temp_t6 = arg1 & 0xFF;
    if (temp_t6 != 0 && MEM_BU(0x13, S32(D_80099970)) > 0) {
        MEM_B(0x13, S32(D_80099970)) -= 1;
    }
    if (temp_t6 == 0 && MEM_BU(0x13, S32(D_80099970)) < 0xB) {
        ++MEM_B(0x13, S32(D_80099970));
    }
}

extern "C" void func_80068398(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_a3 = 0, var_a1 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, temp_v1 = 0, temp_v1_2 = 0, var_a1_2 = 0, var_v0 = 0, var_v1 = 0, temp_v0 = 0;
    MEM_W(0, S32(D_80092360)) = 2;
    MEM_W(4, S32(D_80092360)) = 2;
    MEM_W(8, S32(D_80092360)) = MEM_W(0x103c, arg0);
    MEM_W(0x28, S32(D_80092360)) = MEM_W(0x1040, arg0);
    MEM_W(0xc, S32(D_80092360)) = MEM_W(0x1044, arg0);
    MEM_W(0x2c, S32(D_80092360)) = MEM_W(0x1048, arg0);
    if (MEM_W(0x104c, arg0) < MEM_W(0x1050, arg0)) {
        MEM_W(0x48, S32(D_80092360)) = 1;
        MEM_W(0x4c, S32(D_80092360)) = 0;
    } else {
        MEM_W(0x48, S32(D_80092360)) = 0;
        MEM_W(0x4c, S32(D_80092360)) = 1;
    }
    if (MEM_BU(0, D_80099984) != 0) {
        temp_a0 = MEM_W(0x1044, arg0);
        temp_v1 = MEM_W(0x103c, arg0);
        if (temp_a0 < temp_v1) {
            MEM_W(0x1054, arg0) = MEM_H(0, S32(D_800962BC) + temp_v1 * 0x12) + 2;
        } else {
            MEM_W(0x1054, arg0) = MEM_H(0, S32(D_800962BC) + temp_a0 * 0x12) + 2;
        }
        var_v0 = MEM_W(0x1054, arg0);
        var_v1 = 2;
        if (var_v0 >= 0x22) {
            var_v0 = 0x21;
            MEM_W(0x1054, arg0) = 0x21;
        }
        var_a1 = var_v0 * 4 + S32(D_80096230);
        do {
            temp_a0_2 = MEM_W(0, var_a1);
            if ((MEM_W(0x103c, arg0) != temp_a0_2 && MEM_W(0x1044, arg0) != temp_a0_2) || temp_a0_2 == 0x22) {
                temp_v0 = S32(D_80092360) + var_v1 * 4;
                MEM_W(0x48, temp_v0) = var_v1;
                MEM_W(8, temp_v0) = temp_a0_2;
                MEM_W(0x28, temp_v0) = 0;
                ++var_v1;
            }
            var_a1 += 4;
        } while (var_v1 < 4);
        MEM_W(4, S32(D_80092360)) = 4;
    }
    MEM_W(0x70, S32(D_80092360)) = frame.call(func_80056F88, arg0 + MEM_W(0x1068, arg0) * 8 + 0xE08);
    MEM_W(0x74, S32(D_80092360)) = frame.call(func_80056FB8, arg0 + MEM_W(0x1068, arg0) * 8 + 0xE08);
    if (MEM_BU(0x10fc, arg0) != 0) {
        MEM_W(0x78, S32(D_80092360)) = 1;
        MEM_B(0x10fc, arg0) = 0U;
    } else {
        MEM_W(0x78, S32(D_80092360)) = 0;
    }
    MEM_W(0x7c, S32(D_80092360)) = frame.call(func_80056FDC, arg0 + MEM_W(0x1068, arg0) * 8 + 0xE08);
    MEM_W(0x88, S32(D_80092360)) = 0;
    MEM_W(0x84, S32(D_80092360)) = 4;
    MEM_W(0x80, S32(D_80092360)) = MEM_W(0, S32(D_80099AF4) + MEM_BU(0x13, S32(D_80099970)) * 4);
    store_float(rdram, S32(D_80092360), 0x8c, 0.0f);
    store_float(rdram, S32(D_80092360), 0x90, 0.0f);
    MEM_W(0x9c, S32(D_80092360)) = MEM_BU(0x15, S32(D_80099970));
    temp_v1_2 = MEM_W(0x103c, arg0);
    temp_a0_3 = MEM_W(0x1044, arg0);
    var_a3 = 0;
    var_a1_2 = temp_v1_2;
    if (temp_v1_2 < temp_a0_3) {
        var_a1_2 = temp_a0_3;
    }
    switch (MEM_W(0x80, S32(D_80092360))) {
    case 1:
    case 2:
        var_a3 = MEM_H(0, S32(D_800962BE) + var_a1_2 * 0x12);
        break;
    case 3:
        var_a3 = MEM_H(0, S32(D_800962C2) + var_a1_2 * 0x12);
        break;
    case 4:
        var_a3 = MEM_H(0, S32(D_800962C6) + var_a1_2 * 0x12);
        break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 15:
    case 20:
        var_a3 = MEM_H(0, S32(D_800962CA) + var_a1_2 * 0x12);
        break;
    }
    MEM_W(0x94, S32(D_80092360)) = var_a3 / 6;
    MEM_W(0x98, S32(D_80092360)) = var_a3 % 6;
    frame.call(func_80019EC4, D_80099B54, D_80092360, 0xA0);
}

extern "C" void func_800686C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = MEM_W(0, MEM_W(0, D_8007DD00));
    if (temp_v0 < 0x37B1) {
        frame.call(func_80019EC4, MEM_W(0, D_8007DD04), MEM_W(0, D_8007DD00), temp_v0);
    } else {
        frame.call(func_80019EC4, MEM_W(0, D_8007DD04), MEM_W(0, D_8007DD00), 0x37B0);
    }
    frame.call(func_80019EC4, D_80099B54, D_80092360, 0xA0);
    MEM_W(4, S32(D_80099B54)) = 1;
    MEM_W(0, S32(D_80099B54)) = 1;
    MEM_B(0x1075, arg0) = 1;
    const int32_t result1 = frame.call(func_800673D0, arg0, MEM_W(8, S32(D_80099B54)));
    const int32_t result2 = frame.call(func_800563BC, result1);
    frame.call(func_8006F63C, D_800A10C0, result2);
}

extern "C" void func_80068774(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    switch (arg1) {
    case 1:
        frame.call(func_80002200, MEM_W(0, D_8007DD00), 0x9A7020, 0);
        frame.call(func_80019EC4, D_80099B54, D_80097934, 0xA0);
        return;
    case 2:
        frame.call(func_80002200, MEM_W(0, D_8007DD00), 0x9A7A80, 0);
        frame.call(func_80019EC4, D_80099B54, D_800979D4, 0xA0);
        return;
    case 3:
        frame.call(func_80002200, MEM_W(0, D_8007DD00), 0x9A8B50, 0);
        frame.call(func_80019EC4, D_80099B54, D_80097A74, 0xA0);
        return;
    case 4:
        frame.call(func_80002200, MEM_W(0, D_8007DD00), 0x9AAF20, 0);
        frame.call(func_80019EC4, D_80099B54, D_80097B14, 0xA0);
        return;
    case 5:
        frame.call(func_80002200, MEM_W(0, D_8007DD00), 0x9AD520, 0);
        frame.call(func_80019EC4, D_80099B54, D_80097BB4, 0xA0);
        return;
    case 6:
        frame.call(func_80002200, MEM_W(0, D_8007DD00), 0x9AEA70, 0);
        frame.call(func_80019EC4, D_80099B54, D_80097C54, 0xA0);
    default:
        return;
    }
}

extern "C" void func_800688F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t temp_v0 = MEM_W(0, MEM_W(0, D_8007DD00));
    if (temp_v0 < 0x37B1) {
        frame.call(func_80019EC4, MEM_W(0, D_8007DD04), MEM_W(0, D_8007DD00), temp_v0);
    } else {
        frame.call(func_80019EC4, MEM_W(0, D_8007DD04), MEM_W(0, D_8007DD00), 0x37B0);
    }
    frame.call(func_80019EC4, D_80092360, D_80099B54, 0xA0);
    MEM_W(0x4c, S32(D_80092360)) = 0;
    MEM_W(0xc, S32(D_80092360)) = MEM_W(8, S32(D_80099B54));
    MEM_W(0x2c, S32(D_80092360)) = MEM_W(0x28, S32(D_80099B54));
    MEM_W(0x6c, S32(D_80092360)) = MEM_W(0x68, S32(D_80099B54));
    MEM_W(0x48, S32(D_80092360)) = 0;
    MEM_W(8, S32(D_80092360)) = MEM_W(0x106c, arg0);
    MEM_W(0x28, S32(D_80092360)) = frame.call(func_800563D8, arg0 + MEM_W(0x106c, arg0) * 0x14 + 0xB4C);
    MEM_W(4, S32(D_80092360)) = 2;
    MEM_W(0, S32(D_80092360)) = 2;
    MEM_W(0x88, S32(D_80092360)) = 0;
    MEM_B(0x1075, arg0) = 1;
    MEM_B(0x1076, arg0) = 0;
}

extern "C" void func_800689F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019EC4, D_80092360, D_80099B54, 0xA0);
    MEM_W(0, D_800923E8) = 1;
    MEM_B(0x1075, arg0) = 1;
    MEM_B(0x1076, arg0) = 1;
}

extern "C" void func_80068A40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_B(0x1075, arg0) = 0;
    MEM_B(0x1076, arg0) = 0;
}

extern "C" void func_80068A50(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F63C, D_800A10DC, MEM_BU(0x1076, arg0));
    ctx->r2 = MEM_BU(0x1076, arg0);
}

extern "C" void func_80068A84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_B(0x1076, arg0) = 0;
}

extern "C" void func_80068A90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x1074, arg0);
}

extern "C" void func_80068A9C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x1065, arg0);
}

extern "C" void func_80068EE4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    switch (arg1) {
    case 1:
        frame.call(func_80002200, MEM_W(0, D_8007DD00), 0x9A20D0, 0);
        frame.call(func_80019EC4, D_80092360, D_80097754, 0xA0);
        break;
    case 2:
        frame.call(func_80002200, MEM_W(0, D_8007DD00), 0x9A3470, 0);
        frame.call(func_80019EC4, D_80092360, D_800977F4, 0xA0);
        break;
    case 3:
        frame.call(func_80002200, MEM_W(0, D_8007DD00), 0x9A5F20, 0);
        frame.call(func_80019EC4, D_80092360, D_80097894, 0xA0);
        break;
    }
    MEM_W(0, D_800923E8) = 1;
    MEM_B(0x1064, arg0) = 1;
}

extern "C" void func_80068FD8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_s1 = 0;
    frame.call(func_80019EC4, D_80092360, D_80099B54, 0xA0);
    MEM_W(0x88, S32(D_80092360)) = 1;
    MEM_B(0x1064, arg0) = 1;
    frame.call(func_8006F63C, D_800A1158, MEM_W(0x84, S32(D_80092360)));
    frame.call(func_8006F63C, D_800A1168, MEM_W(0x94, S32(D_80092360)));
    frame.call(func_8006F63C, D_800A117C, MEM_W(0x98, S32(D_80092360)));
    const int32_t result1 = frame.call(func_800563BC, arg0 + MEM_W(8, S32(D_80092360)) * 0x14 + 0xB4C);
    frame.call(func_8006F63C, D_800A1194, result1);
    frame.call(func_8006F63C, D_800A11A0, MEM_W(0x68, S32(D_80092360)));
    int32_t var_s0 = S32(D_80092360);
    int32_t var_s2 = 0;
    if (MEM_W(4, S32(D_80092360)) > 0) {
        do {
            temp_s1 = var_s2 + 1;
            const int32_t result2 = frame.call(func_800673D0, arg0, MEM_W(8, S32(D_80092360) + MEM_W(0x48, var_s0) * 4));
            const int32_t result3 = frame.call(func_800563BC, result2);
            frame.call(func_8006F63C, D_800A11B4, temp_s1, result3);
            var_s2 = temp_s1;
            var_s0 += 4;
        } while (temp_s1 < MEM_W(4, S32(D_80092360)));
    }
}

extern "C" void func_80069120(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x1064, arg0);
}

extern "C" void func_8006912C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_B(0x1064, arg0) = 0;
}

extern "C" void func_80069138(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x1070, arg0) = arg1;
}

extern "C" void func_80069144(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_v1 = MEM_W(0x1070, arg0);
    if (temp_v1 >= 7) {
        ctx->r2 = arg0 + temp_v1 * 0x28 + 0x2C;
        return;
    }
    ctx->r2 = arg0 + temp_v1 * 0x28 + 0x2C;
}

extern "C" void func_80069184(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_800673FC, arg0, MEM_W(0x1068, arg0));
}

extern "C" void func_800691A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x1068, arg0);
}

extern "C" void func_800691B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = arg0 + MEM_W(0x106c, arg0) * 0x14 + 0xB4C;
}

extern "C" void func_800691D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x106c, arg0) = arg1;
}

extern "C" void func_800691DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x1068, arg0) = arg1;
}

extern "C" void func_800691E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    MEM_W(4, S32(D_80092360)) = 1;
    MEM_W(0, S32(D_80092360)) = 0;
    MEM_W(0x88, S32(D_80092360)) = 0;
    MEM_W(0x48, S32(D_80092360)) = 7;
    MEM_W(0x74, S32(D_80092360)) = 0;
    MEM_W(0x78, S32(D_80092360)) = 0;
    MEM_W(0x7c, S32(D_80092360)) = 0;
    MEM_W(0x80, S32(D_80092360)) = 0;
    if (arg1 == 0) {
        MEM_W(0x84, S32(D_80092360)) = 0xF;
        MEM_W(0x70, S32(D_80092360)) = 0xB;
        return;
    }
    MEM_W(0x84, S32(D_80092360)) = 0x10;
    MEM_W(0x70, S32(D_80092360)) = 0xC;
}

extern "C" void func_8006924C(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    MEM_W(4, S32(D_80092360)) = 1;
    MEM_W(8, S32(D_80092360)) = 0x21;
    MEM_W(0, S32(D_80092360)) = 0;
    MEM_W(0x88, S32(D_80092360)) = 1;
    MEM_W(0x48, S32(D_80092360)) = 0;
    MEM_W(0x74, S32(D_80092360)) = 2;
    MEM_W(0x78, S32(D_80092360)) = 0;
    MEM_W(0x7c, S32(D_80092360)) = 0;
    MEM_W(0x80, S32(D_80092360)) = 0;
    MEM_W(0x84, S32(D_80092360)) = 0xB;
    MEM_W(0x70, S32(D_80092360)) = 4;
}

extern "C" void func_800692A0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_B(0x10fc, arg0) = 1;
}

extern "C" void func_800692B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8006F63C, D_800A11BC);
    int32_t var_s0 = 0x11;
    do {
        const int32_t result1 = frame.call(func_800673D0, arg0, var_s0);
        frame.call(func_800565BC, result1, 1);
        ++var_s0;
    } while (var_s0 < 0x22);
    int32_t var_s1 = 0;
    int32_t var_s2 = arg0 + 0x144;
    do {
        frame.call(func_800569FC, var_s2, 1);
        var_s1 += 0x28;
        var_s2 += 0x28;
    } while (var_s1 != 0x140);
}

extern "C" void func_80069344(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8006F63C, D_800A11CC);
    int32_t var_s0 = 0;
    do {
        const int32_t result1 = frame.call(func_800673D0, arg0, var_s0);
        frame.call(func_800565BC, result1, 1);
        ++var_s0;
    } while (var_s0 < 0x11);
    int32_t var_s1 = 0;
    int32_t var_s2 = arg0 + 0x2C;
    do {
        frame.call(func_800569FC, var_s2, 1);
        var_s1 += 0x28;
        var_s2 += 0x28;
    } while (var_s1 != 0x140);
}

extern "C" void func_800693D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8006F63C, D_800A11DC);
    int32_t var_s0 = 0xA;
    do {
        frame.call(func_80066CF8, arg0, var_s0);
        ++var_s0;
    } while (var_s0 != 0x14);
}

extern "C" void func_80069434(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8006F63C, D_800A11F0);
    int32_t var_s0 = 0;
    do {
        frame.call(func_80066CF8, arg0, var_s0);
        ++var_s0;
    } while (var_s0 != 0xA);
}

extern "C" void func_80069490(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8006F63C, D_800A1204);
    int32_t var_s1 = arg0 + 0xE08;
    int32_t var_s0 = 0;
    do {
        frame.call(func_8005700C, var_s1, 1);
        var_s0 += 8;
        var_s1 += 8;
    } while (var_s0 != 0x1D0);
}

extern "C" void func_800694F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F63C, D_800A1214);
    const int32_t result1 = frame.call(func_800673D0, arg0, 0x22);
    frame.call(func_800565BC, result1, 1);
    frame.call(func_80056B9C, arg0 + 0x20C, 3);
}

extern "C" void func_80069540(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F63C, D_800A1228);
    const int32_t result1 = frame.call(func_800673D0, arg0, 0x10);
    frame.call(func_800565BC, result1, 1);
    frame.call(func_800569FC, arg0 + 0x11C, 1);
}

extern "C" void func_80069590(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F63C, D_800A123C, arg0);
    const int32_t temp_t6 = MEM_BU(0x10ff, arg0) == 0;
    const int32_t temp_t7 = temp_t6 & 0xFF;
    MEM_B(0x10ff, arg0) = temp_t6;
    if (temp_t7 != 0) {
        MEM_W(0x1060, arg0) = 9;
    }
}

extern "C" void func_800695DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F63C, D_800A1258);
    MEM_B(0x1100, arg0) = uint8_t(MEM_BU(0x1100, arg0) == 0);
}

extern "C" void func_80069610(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F63C, D_800A1274);
    MEM_B(0x10fe, arg0) = uint8_t(MEM_BU(0x10fe, arg0) == 0);
}

extern "C" void func_80069644(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006F63C, D_800A1288);
    MEM_B(0x10fd, arg0) = 1;
}

extern "C" void func_80069674(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_8006F63C, D_800A12A4);
}

extern "C" void func_800696C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_t7 = 0;
    int32_t var_v0 = 0;
    int32_t var_v1 = arg0;
    if (MEM_BU(0, arg0) != 0) {
        do {
            temp_t7 = MEM_BU(1, var_v1);
            ++var_v0;
            ++var_v1;
        } while (temp_t7 != 0);
    }
    const int32_t temp_v1 = var_v0 + 1;
    if (var_v0 >= 4) {
        const int32_t temp_a2 = var_v0 - 3;
        int32_t var_a1 = temp_v1;
        if (temp_a2 < temp_v1) {
            int32_t var_v1_2 = temp_v1 + arg0;
            do {
                const int32_t temp_t8 = MEM_BU(-1, var_v1_2);
                var_a1 -= 1;
                var_v1_2 -= 1;
                MEM_B(1, var_v1_2) = temp_t8;
            } while (temp_a2 < var_a1);
        }
        MEM_B(0, arg0 + var_a1) = 0x2C;
    }
    const int32_t temp_a1 = var_v0 + 2;
    if (var_v0 >= 7) {
        const int32_t temp_a2_2 = var_v0 - 6;
        int32_t var_v1_3 = temp_a1;
        if (temp_a2_2 < temp_a1) {
            int32_t var_v0_2 = temp_a1 + arg0;
            do {
                const int32_t temp_t1 = MEM_BU(-1, var_v0_2);
                var_v1_3 -= 1;
                var_v0_2 -= 1;
                MEM_B(1, var_v0_2) = temp_t1;
            } while (temp_a2_2 < var_v1_3);
        }
        MEM_B(0, arg0 + var_v1_3) = 0x2C;
    }
}

extern "C" void func_80069774(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t result1 = frame.call(func_800020B0, 0xA0E240);
    frame.call(func_8006C928, arg0 + 0x40, result1);
    const int32_t result2 = frame.call(func_800020B0, 0xA0E270);
    frame.call(func_8006C928, arg0 + 0x20, result2);
    frame.call(func_8006C928, arg0, 0x9B2890 - 0x9B27F0);
    const int32_t result3 = frame.call(func_800020B0, 0xA0F740);
    frame.call(func_8006C928, arg0 + 0xA0, result3);
    const int32_t result4 = frame.call(func_800020B0, 0xA139A0);
    frame.call(func_8006C928, arg0 + 0xC0, result4);
    const int32_t result5 = frame.call(func_800020B0, 0xA49730);
    frame.call(func_8006C928, arg0 + 0x180, result5);
    MEM_W(0x244, arg0) = frame.call(func_8003C9DC, 0xA4B1C0 - 0xA4AFC0);
    const int32_t temp_v0 = frame.call(func_800020B0, 0xA23F40);
    const int32_t temp_a0 = arg0 + 0x160;
    const int32_t sp20 = temp_a0;
    frame.call(func_8006C928, temp_a0, temp_v0);
    frame.call(func_8006CA58, temp_a0, 1);
    MEM_W(0x240, arg0) = frame.call(func_8003C9DC, 0xA23F40 - 0xA23D40);
    const int32_t result6 = frame.call(func_800020B0, 0xA0EE10);
    frame.call(func_8006C928, arg0 + 0x100, result6);
    const int32_t result7 = frame.call(func_800020B0, 0xA0EE10);
    frame.call(func_8006C928, arg0 + 0x120, result7);
    const int32_t result8 = frame.call(func_800020B0, 0xA0EE10);
    frame.call(func_8006C928, arg0 + 0x140, result8);
    const int32_t result9 = frame.call(func_800020B0, 0xA0E2C0);
    frame.call(func_8006C928, arg0 + 0x1A0, result9);
    const int32_t result10 = frame.call(func_800020B0, 0xA0E300);
    frame.call(func_8006C928, arg0 + 0x1C0, result10);
    const int32_t result11 = frame.call(func_800020B0, 0xA0ECC0);
    frame.call(func_8006C928, arg0 + 0x60, result11);
    const int32_t result12 = frame.call(func_800020B0, 0xA0EDE0);
    frame.call(func_8006C928, arg0 + 0x80, result12);
    const int32_t result13 = frame.call(func_800020B0, 0xA16C50);
    frame.call(func_8006C928, arg0 + 0xE0, result13);
}

extern "C" void func_8006994C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x60);
    const int32_t temp_a0 = arg0 + 0x40;
    const int32_t sp58 = temp_a0;
    frame.call(func_8006C958, temp_a0, 0xA0E240);
    const int32_t temp_a0_2 = arg0 + 0x20;
    const int32_t sp54 = temp_a0_2;
    frame.call(func_8006C958, temp_a0_2, 0xA0E270);
    const int32_t result1 = frame.call(func_8006CA28, arg0);
    frame.call(func_80002060, result1, 0x9B27F0, 0x9B2890, 0);
    const int32_t temp_a0_3 = arg0 + 0x60;
    const int32_t sp50 = temp_a0_3;
    frame.call(func_8006C958, temp_a0_3, 0xA0ECC0);
    const int32_t temp_a0_4 = arg0 + 0x80;
    const int32_t sp4C = temp_a0_4;
    frame.call(func_8006C958, temp_a0_4, 0xA0EDE0);
    const int32_t temp_a0_5 = arg0 + 0xA0;
    const int32_t sp48 = temp_a0_5;
    frame.call(func_8006C958, temp_a0_5, 0xA0F740);
    const int32_t temp_a0_6 = arg0 + 0xC0;
    const int32_t sp44 = temp_a0_6;
    frame.call(func_8006C958, temp_a0_6, 0xA139A0);
    const int32_t temp_a0_7 = arg0 + 0x180;
    const int32_t sp40 = temp_a0_7;
    frame.call(func_8006C958, temp_a0_7, 0xA49730);
    const int32_t temp_a0_8 = arg0 + 0x160;
    const int32_t sp3C = temp_a0_8;
    frame.call(func_8006C958, temp_a0_8, 0xA23F40);
    const int32_t temp_a0_9 = arg0 + 0x100;
    const int32_t sp38 = temp_a0_9;
    frame.call(func_8006C958, temp_a0_9, 0xA0EE10);
    const int32_t temp_a0_10 = arg0 + 0x120;
    const int32_t sp34 = temp_a0_10;
    frame.call(func_8006C958, temp_a0_10, 0xA0F150);
    const int32_t temp_a0_11 = arg0 + 0x140;
    const int32_t sp30 = temp_a0_11;
    frame.call(func_8006C958, temp_a0_11, 0xA0F460);
    const int32_t temp_a0_12 = arg0 + 0x1A0;
    const int32_t sp2C = temp_a0_12;
    frame.call(func_8006C958, temp_a0_12, 0xA0E2C0);
    const int32_t temp_a0_13 = arg0 + 0x1C0;
    const int32_t sp28 = temp_a0_13;
    frame.call(func_8006C958, temp_a0_13, 0xA0E300);
    const int32_t temp_a0_14 = arg0 + 0xE0;
    const int32_t sp24 = temp_a0_14;
    frame.call(func_8006C958, temp_a0_14, 0xA16C50);
    frame.call(func_80002060, MEM_W(0x240, arg0), 0xA23D40, 0xA23F40, 0);
    frame.call(func_80002060, MEM_W(0x244, arg0), 0xA4AFC0, 0xA4B1C0, 0);
    frame.call(func_8006C910, temp_a0_7, 0x20, 0x18, 4);
    frame.call(func_8006CA1C, temp_a0_7, MEM_W(0x244, arg0));
    frame.call(func_8006C910, temp_a0_8, 0x20, 0x40, 4);
    frame.call(func_8006CA1C, temp_a0_8, MEM_W(0x240, arg0));
    frame.call(func_8006CA58, temp_a0_8, 1);
    frame.call(func_8006C910, arg0, 0x130, 1, 1);
    frame.call(func_8006C910, temp_a0_2, 0x40, 2, 1);
    frame.call(func_8006C910, temp_a0, 0xC0, 0x16, 1);
    frame.call(func_8006C9C4, temp_a0, 0, 0, 0);
    frame.call(func_8006C910, temp_a0_3, 8, 0x10, 0);
    frame.call(func_8006CA58, temp_a0_3, 1);
    frame.call(func_8006C910, temp_a0_4, 0x10, 0x10, 1);
    frame.call(func_8006CA58, temp_a0_4, 1);
    frame.call(func_8006C9C4, temp_a0_4, 0, 0, 0);
    frame.call(func_8006C910, temp_a0_5, 0x20, 0x20, 0);
    frame.call(func_8006C910, temp_a0_6, 0x20, 0x20, 0);
    frame.call(func_8006C910, temp_a0_14, 0x20, 0x20, 1);
    frame.call(func_8006C9C4, temp_a0_14, 0xA0, 0xA0, 0xA0);
    frame.call(func_8006C910, temp_a0_9, 0x20, 0x1F, 0);
    frame.call(func_8006C910, temp_a0_10, 0x20, 0x1F, 0);
    frame.call(func_8006C910, temp_a0_11, 0x20, 0x1F, 0);
    frame.call(func_8006C910, temp_a0_12, 0xA0, 0xA, 1);
    frame.call(func_8006C9C4, temp_a0_12, 0xC, 0x30, 0x51);
    frame.call(func_8006C910, temp_a0_13, 0xA0, 0xA, 1);
    frame.call(func_8006C9C4, temp_a0_13, 0x8F, 0xB2, 0xCC);
    MEM_W(0x7c0, arg0) = 0xF1;
    MEM_W(0x7c4, arg0) = 0xF1;
    frame.call(func_8006F63C, D_800A1340, arg1);
}

extern "C" void func_80069CD0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    MEM_W(0, D_80099828) = 0;
}

extern "C" void func_80069CE4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x7cc, arg0) < MEM_W(0x7c8, arg0)) {
        frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
        MEM_W(0x7cc, arg0) += 5;
    }
}

extern "C" void func_80069D3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x7cc, arg0) > 0) {
        frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
        MEM_W(0x7cc, arg0) -= 5;
    }
}

extern "C" void func_80069D8C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x7d8, arg0) != 2) {
        frame.call(func_8006C870, arg0);
        return;
    }
    int32_t var_v0 = MEM_W(0x7c0, arg0);
    int32_t var_v1 = MEM_W(0, S32(D_80099C10) + MEM_W(0x7cc, arg0) * 4);
    const int32_t temp_t9 = var_v0 + 1;
    if (var_v0 < var_v1) {
        MEM_W(0x7c0, arg0) = temp_t9;
        var_v1 = MEM_W(0, S32(D_80099C10) + MEM_W(0x7cc, arg0) * 4);
        var_v0 = temp_t9;
    }
    if (var_v1 < var_v0) {
        MEM_W(0x7c0, arg0) = var_v0 - 1;
    }
}

extern "C" void func_80069E18(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    if (MEM_BU(0x7d4, arg0) != 0) {
        MEM_W(0x7d8, arg0) = arg1;
    }
}

extern "C" void func_80069E30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    switch (MEM_W(0, D_80099828)) {
    case 11:
    case 29:
    case 38:
    case 42:
        frame.call(func_8006A06C, arg0);
block_11:;
        frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
        break;
    case 4:
        frame.call(func_8006C580, arg0);
        goto block_11;
    case 17:
        frame.call(func_8006A16C, arg0);
        goto block_11;
    case 19:
        frame.call(func_8006AD94, arg0);
        goto block_11;
    case 7:
    case 8:
    case 9:
    case 18:
    case 28:
    case 31:
    case 36:
    case 37:
        frame.call(func_8006A64C, arg0, MEM_W(0, D_800DF930));
        goto block_11;
    case 20:
        frame.call(func_8006A64C, arg0, MEM_W(0, D_800DF930));
        goto block_11;
    case 21:
    case 22:
        frame.call(func_8006A9E0, arg0);
        goto block_11;
    case 23:
    case 25:
        frame.call(func_8006AB74, arg0);
        goto block_11;
    case 16:
    case 26:
    case 27:
    case 33:
    case 34:
    case 40:
    case 41:
        frame.call(func_8006AF4C, arg0);
        goto block_11;
    }
}

extern "C" void func_80069F18(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t result1 = 0, result2 = 0;
    MEM_B(0x7d4, arg0) = 1U;
    switch (MEM_W(0, D_80099828)) {
    case 11:
    case 29:
    case 38:
    case 42:
        frame.call(func_8006B18C, arg0);
        break;
    case 4:
        frame.call(func_8006C5D8, arg0);
        break;
    case 17:
        frame.call(func_8006B4DC, arg0);
        break;
    case 7:
    case 8:
    case 9:
    case 18:
    case 28:
    case 31:
    case 36:
    case 37:
        frame.call(func_8006B998, arg0, MEM_W(0, D_800DF92C), MEM_W(0, D_800DF930));
        break;
    case 19:
        frame.call(func_8006C378, arg0);
        break;
    case 20:
        frame.call(func_8006B998, arg0, MEM_W(0, D_800DF92C), MEM_W(0, D_800DF930));
        break;
    case 21:
        result1 = frame.call(func_80066DAC, D_80097D00, arg1);
        frame.call(func_8006BD64, arg0, result1);
        break;
    case 22:
        result2 = frame.call(func_80066D54, D_80097D00);
        frame.call(func_8006BD64, arg0, result2);
        break;
    case 23:
    case 25:
        frame.call(func_8006BF98, arg0);
        break;
    case 16:
    case 26:
    case 27:
    case 33:
    case 34:
    case 40:
    case 41:
        frame.call(func_8006AFDC, arg0);
        break;
    default:
        MEM_B(0x7d4, arg0) = 0U;
        break;
    }
    if (MEM_BU(0x7d4, arg0) != 0) {
        frame.call(func_80069E18, arg0, 1);
    }
}

extern "C" void func_8006A06C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8006C664, arg0);
    frame.call(func_80051028, arg0 + 0x248, 0x6E, MEM_W(0x7c0, arg0) + 0x12);
    frame.call(func_80051028, arg0 + 0x280, 0x6E, MEM_W(0x7c0, arg0) + 2);
    frame.call(func_80051028, arg0 + 0x2B8, 0xB2, MEM_W(0x7c0, arg0) + 0x11);
    frame.call(func_80051028, arg0 + 0x2F0, 0x6E, MEM_W(0x7c0, arg0) + 0x35);
    frame.call(func_80051028, arg0 + 0x328, 0x6E, MEM_W(0x7c0, arg0) + 0x25);
    frame.call(func_80051028, arg0 + 0x360, 0xB6, MEM_W(0x7c0, arg0) + 0x34);
    frame.call(func_80051028, arg0 + 0x398, 0x6E, MEM_W(0x7c0, arg0) + 0x58);
    frame.call(func_80051028, arg0 + 0x3D0, 0x6E, MEM_W(0x7c0, arg0) + 0x48);
    const int32_t temp_a0 = arg0 + 0x408;
    const int32_t sp20 = temp_a0;
    frame.call(func_80051028, temp_a0, 0xA0, MEM_W(0x7c0, arg0) + 0x57);
    const int32_t result1 = frame.call(func_80050F64, temp_a0);
    frame.call(func_80051028, arg0 + 0x440, result1 + 0xA2, MEM_W(0x7c0, arg0) + 0x5F);
}

extern "C" void func_8006A16C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_8006C664, arg0);
    const int32_t temp_a0 = arg0 + 0xE0;
    const int32_t sp2C = temp_a0;
    frame.call(func_8006CCD4, temp_a0, 0xF5, MEM_W(0x7c0, arg0) + 2, 0, 0);
    frame.call(func_80051028, arg0 + 0x248, 0x6E, MEM_W(0x7c0, arg0) + 0xF);
    frame.call(func_80051028, arg0 + 0x280, 0x73, MEM_W(0x7c0, arg0) + 0x16);
    frame.call(func_80051028, arg0 + 0x2B8, 0x6E, MEM_W(0x7c0, arg0) + 0x1D);
    frame.call(func_80051028, arg0 + 0x2F0, 0xF7, MEM_W(0x7c0, arg0) + 4);
    const int32_t temp_a0_2 = arg0 + 0x360;
    int32_t sp28 = temp_a0_2;
    const int32_t result1 = frame.call(func_80050F64, temp_a0_2);
    frame.call(func_80051028, temp_a0_2, ((0x28 - result1) >> 1) + 0xF2, MEM_W(0x7c0, arg0) + 0xF);
    frame.call(func_80051164, arg0 + 0x398, MEM_W(0x7dc, arg0) + 0xA4, MEM_W(0x7c0, arg0) + 0xF);
    frame.call(func_80051164, arg0 + 0x3D0, MEM_W(0x7dc, arg0) + 0xA4, MEM_W(0x7c0, arg0) + 0x16);
    frame.call(func_80051164, arg0 + 0x408, MEM_W(0x7dc, arg0) + 0xA4, MEM_W(0x7c0, arg0) + 0x1D);
    const int32_t temp_a0_3 = arg0 + 0x328;
    if (S32(frame.call(func_80066A10, D_80097D00)) != 0) {
        sp28 = temp_a0_3;
        int32_t sp30 = frame.call(func_80050F64, temp_a0_3);
        const int32_t result2 = frame.call(func_80050F64, temp_a0_3);
        frame.call(func_8006D22C, arg0 + 0x1A0, 0x69, MEM_W(0x7c0, arg0) + 2, 0x96 - sp30, result2 + 0xA);
        sp30 = frame.call(func_80050F64, temp_a0_3);
        const int32_t result3 = frame.call(func_80050F64, temp_a0_3);
        frame.call(func_8006D22C, arg0 + 0x1C0, 0x69, MEM_W(0x7c0, arg0) + 2, 0x96 - sp30, result3 + 0xA);
        frame.call(func_80051028, temp_a0_3, 0x6E, MEM_W(0x7c0, arg0) + 3);
        frame.call(func_8006CCD4, arg0 + 0xA0, 0xD1, MEM_W(0x7c0, arg0) + 2, 0, 0);
        frame.call(func_80051164, arg0 + 0x440, 0xF0, MEM_W(0x7c0, arg0) + 0x25);
        frame.call(func_80051028, arg0 + 0x478, 0x7C, MEM_W(0x7c0, arg0) + 0x2C);
        frame.call(func_80051028, arg0 + 0x4B0, 0x6E, MEM_W(0x7c0, arg0) + 0x33);
        frame.call(func_80051028, arg0 + 0x4E8, 0x82, MEM_W(0x7c0, arg0) + 0x3A);
        frame.call(func_80051028, arg0 + 0x520, 0x8A, MEM_W(0x7c0, arg0) + 0x41);
        const int32_t temp_a0_4 = arg0 + 0x20;
        sp28 = temp_a0_4;
        frame.call(func_8006C9C4, temp_a0_4, 0x14, 0x46, 0x14);
        frame.call(func_8006CCD4, temp_a0_4, 0xAA, MEM_W(0x7c0, arg0) + 0x2E, 0, 0);
        frame.call(func_8006CCD4, temp_a0_4, 0xAA, MEM_W(0x7c0, arg0) + 0x35, 0, 0);
        frame.call(func_8006CCD4, temp_a0_4, 0xAA, MEM_W(0x7c0, arg0) + 0x3C, 0, 0);
        frame.call(func_8006CCD4, temp_a0_4, 0xAA, MEM_W(0x7c0, arg0) + 0x43, 0, 0);
        frame.call(func_8006C9C4, temp_a0_4, 0x14, 0xC8, 0x14);
        const int32_t result4 = frame.call(func_80066A04, D_80097D00);
        const int32_t result5 = frame.call(func_80056434, result4);
        frame.call(func_8006DA18, temp_a0_4, 0xAA, MEM_W(0x7c0, arg0) + 0x2E, 1, result5 * 6, 2);
        const int32_t result6 = frame.call(func_80066A04, D_80097D00);
        const int32_t result7 = frame.call(func_80056450, result6);
        frame.call(func_8006DA18, temp_a0_4, 0xAA, MEM_W(0x7c0, arg0) + 0x35, 1, result7 * 6, 2);
        const int32_t result8 = frame.call(func_80066A04, D_80097D00);
        const int32_t result9 = frame.call(func_8005646C, result8);
        frame.call(func_8006DA18, temp_a0_4, 0xAA, MEM_W(0x7c0, arg0) + 0x3C, 1, result9 * 6, 2);
        const int32_t result10 = frame.call(func_80066A04, D_80097D00);
        const int32_t result11 = frame.call(func_80056488, result10);
        frame.call(func_8006DA18, temp_a0_4, 0xAA, MEM_W(0x7c0, arg0) + 0x43, 1, result11 * 6, 2);
        frame.call(func_8006CCD4, sp2C, 0xF5, MEM_W(0x7c0, arg0) + 0x25, 0, 0);
        frame.call(func_8006CCD4, arg0 + 0xC0, 0xF5, MEM_W(0x7c0, arg0) + 0x25, 0, 0);
        frame.call(func_8006CCD4, arg0 + 0x100, 0x6E, MEM_W(0x7c0, arg0) + 0x48, 0, 0);
        frame.call(func_8006CCD4, arg0 + 0x120, 0x91, MEM_W(0x7c0, arg0) + 0x48, 0, 0);
        frame.call(func_8006CCD4, arg0 + 0x140, 0xB4, MEM_W(0x7c0, arg0) + 0x48, 0, 0);
        frame.call(func_80051028, arg0 + 0x558, 0xE9, MEM_W(0x7c0, arg0) + 0x48);
        frame.call(func_80051028, arg0 + 0x590, 0xE6, MEM_W(0x7c0, arg0) + 0x4F);
        frame.call(func_80051114, arg0 + 0x5C8, MEM_W(0x7c0, arg0) + 0x56, 0x7E);
        frame.call(func_80051114, arg0 + 0x600, MEM_W(0x7c0, arg0) + 0x56, 0xA1);
        frame.call(func_80051114, arg0 + 0x638, MEM_W(0x7c0, arg0) + 0x56, 0xC4);
        frame.call(func_80051114, arg0 + 0x670, MEM_W(0x7c0, arg0) + 0x56, 0xF9);
    }
}

extern "C" void func_8006A64C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8006C664, arg0);
    if (S32(frame.call(func_800565E0, arg1)) == 0) {
        frame.call(func_80051028, arg0 + 0x248, 0x6E, MEM_W(0x7c0, arg0) + 2);
        frame.call(func_80051028, arg0 + 0x788, 0xAA, MEM_W(0x7c0, arg0) + 2);
    }
    frame.call(func_80051028, arg0 + 0x280, 0x7C, MEM_W(0x7c0, arg0) + 9);
    frame.call(func_80051028, arg0 + 0x2B8, 0x6E, MEM_W(0x7c0, arg0) + 0x10);
    frame.call(func_80051028, arg0 + 0x2F0, 0x82, MEM_W(0x7c0, arg0) + 0x17);
    frame.call(func_80051028, arg0 + 0x328, 0x8A, MEM_W(0x7c0, arg0) + 0x1E);
    frame.call(func_80051164, arg0 + 0x360, 0xA0, MEM_W(0x7c0, arg0) + 0x2C);
    frame.call(func_80051164, arg0 + 0x3D0, 0xA0, MEM_W(0x7c0, arg0) + 0x33);
    frame.call(func_80051164, arg0 + 0x408, 0xA0, MEM_W(0x7c0, arg0) + 0x3A);
    frame.call(func_80051114, arg0 + 0x440, MEM_W(0x7c0, arg0) + 0x25, 0xC8);
    frame.call(func_80051164, arg0 + 0x478, 0xA0, MEM_W(0x7c0, arg0) + 0x41);
    frame.call(func_80051164, arg0 + 0x4B0, 0xA0, MEM_W(0x7c0, arg0) + 0x48);
    frame.call(func_80051164, arg0 + 0x4E8, 0xA0, MEM_W(0x7c0, arg0) + 0x4F);
    frame.call(func_80051164, arg0 + 0x520, 0xA0, MEM_W(0x7c0, arg0) + 0x56);
    frame.call(func_80051164, arg0 + 0x558, 0xA0, MEM_W(0x7c0, arg0) + 0x5D);
    frame.call(func_80051028, arg0 + 0x590, 0xA5, MEM_W(0x7c0, arg0) + 0x2C);
    frame.call(func_80051028, arg0 + 0x600, 0xA5, MEM_W(0x7c0, arg0) + 0x33);
    frame.call(func_80051028, arg0 + 0x638, 0xA5, MEM_W(0x7c0, arg0) + 0x3A);
    frame.call(func_80051028, arg0 + 0x670, 0xA5, MEM_W(0x7c0, arg0) + 0x41);
    frame.call(func_80051028, arg0 + 0x6A8, 0xA5, MEM_W(0x7c0, arg0) + 0x48);
    frame.call(func_80051028, arg0 + 0x6E0, 0xA5, MEM_W(0x7c0, arg0) + 0x4F);
    frame.call(func_80051028, arg0 + 0x718, 0xA5, MEM_W(0x7c0, arg0) + 0x56);
    frame.call(func_80051028, arg0 + 0x750, 0xA5, MEM_W(0x7c0, arg0) + 0x5D);
    const int32_t temp_s2 = arg0 + 0x20;
    frame.call(func_8006C9C4, temp_s2, 0x14, 0x46, 0x14);
    int32_t var_s0 = 7;
    do {
        frame.call(func_8006CCD4, temp_s2, 0xAA, MEM_W(0x7c0, arg0) + var_s0 + 4, 0, 0);
        var_s0 += 7;
    } while (var_s0 != 0x23);
    frame.call(func_8006C9C4, temp_s2, 0x14, 0xC8, 0x14);
    const int32_t result1 = frame.call(func_80056434, arg1);
    frame.call(func_8006DA18, temp_s2, 0xAA, MEM_W(0x7c0, arg0) + 0xB, 1, result1 * 6, 2);
    const int32_t result2 = frame.call(func_80056450, arg1);
    frame.call(func_8006DA18, temp_s2, 0xAA, MEM_W(0x7c0, arg0) + 0x12, 1, result2 * 6, 2);
    const int32_t result3 = frame.call(func_8005646C, arg1);
    frame.call(func_8006DA18, temp_s2, 0xAA, MEM_W(0x7c0, arg0) + 0x19, 1, result3 * 6, 2);
    const int32_t result4 = frame.call(func_80056488, arg1);
    frame.call(func_8006DA18, temp_s2, 0xAA, MEM_W(0x7c0, arg0) + 0x20, 1, result4 * 6, 2);
    frame.call(func_8006CCD4, arg0 + 0xE0, 0xF5, MEM_W(0x7c0, arg0) + 2, 0, 0);
    frame.call(func_8006CCD4, arg0 + 0xC0, 0xF5, MEM_W(0x7c0, arg0) + 2, 0, 0);
}

extern "C" void func_8006A9E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8006C664, arg0);
    frame.call(func_80051028, arg0 + 0x248, 0x75, MEM_W(0x7c0, arg0) + 2);
    frame.call(func_80051028, arg0 + 0x600, 0xD7, MEM_W(0x7c0, arg0) + 2);
    frame.call(func_80051164, arg0 + 0x280, 0xE6, MEM_W(0x7c0, arg0) + 9);
    frame.call(func_80051164, arg0 + 0x2B8, 0xE6, MEM_W(0x7c0, arg0) + 0x10);
    frame.call(func_80051164, arg0 + 0x2F0, 0xE6, MEM_W(0x7c0, arg0) + 0x17);
    frame.call(func_80051164, arg0 + 0x328, 0xE6, MEM_W(0x7c0, arg0) + 0x1E);
    frame.call(func_80051028, arg0 + 0x360, 0x6E, MEM_W(0x7c0, arg0) + 9);
    frame.call(func_80051028, arg0 + 0x398, 0x6E, MEM_W(0x7c0, arg0) + 0x10);
    frame.call(func_80051028, arg0 + 0x3D0, 0x6E, MEM_W(0x7c0, arg0) + 0x17);
    frame.call(func_80051028, arg0 + 0x408, 0x6E, MEM_W(0x7c0, arg0) + 0x1E);
    frame.call(func_80051028, arg0 + 0x440, 0x9B, MEM_W(0x7c0, arg0) + 9);
    frame.call(func_80051028, arg0 + 0x478, 0x9B, MEM_W(0x7c0, arg0) + 0x10);
    frame.call(func_80051028, arg0 + 0x4B0, 0x9B, MEM_W(0x7c0, arg0) + 0x17);
    frame.call(func_80051028, arg0 + 0x4E8, 0x9B, MEM_W(0x7c0, arg0) + 0x1E);
    frame.call(func_80051028, arg0 + 0x520, 0xE9, MEM_W(0x7c0, arg0) + 9);
    frame.call(func_80051028, arg0 + 0x558, 0xE9, MEM_W(0x7c0, arg0) + 0x10);
    frame.call(func_80051028, arg0 + 0x590, 0xE9, MEM_W(0x7c0, arg0) + 0x17);
    frame.call(func_80051028, arg0 + 0x5C8, 0xE9, MEM_W(0x7c0, arg0) + 0x1E);
}

extern "C" void func_8006AB74(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8006C664, arg0);
    frame.call(func_80051114, arg0 + 0x248, MEM_W(0x7c0, arg0) + 2, 0xC8);
    frame.call(func_80051028, arg0 + 0x280, 0x6E, MEM_W(0x7c0, arg0) + 9);
    frame.call(func_80051028, arg0 + 0x440, 0x78, MEM_W(0x7c0, arg0) + 0x10);
    frame.call(func_80051164, arg0 + 0x600, 0x10E, MEM_W(0x7c0, arg0) + 0x10);
    frame.call(func_80051028, arg0 + 0x2B8, 0x6E, MEM_W(0x7c0, arg0) + 0x17);
    frame.call(func_80051028, arg0 + 0x478, 0x78, MEM_W(0x7c0, arg0) + 0x1E);
    frame.call(func_80051164, arg0 + 0x638, 0x10E, MEM_W(0x7c0, arg0) + 0x1E);
    frame.call(func_80051028, arg0 + 0x2F0, 0x6E, MEM_W(0x7c0, arg0) + 0x27);
    frame.call(func_80051028, arg0 + 0x4B0, 0x78, MEM_W(0x7c0, arg0) + 0x2E);
    frame.call(func_80051164, arg0 + 0x670, 0x10E, MEM_W(0x7c0, arg0) + 0x2E);
    frame.call(func_80051028, arg0 + 0x328, 0x6E, MEM_W(0x7c0, arg0) + 0x37);
    frame.call(func_80051028, arg0 + 0x4E8, 0x78, MEM_W(0x7c0, arg0) + 0x3E);
    frame.call(func_80051164, arg0 + 0x6A8, 0x10E, MEM_W(0x7c0, arg0) + 0x3E);
    frame.call(func_80051028, arg0 + 0x360, 0x6E, MEM_W(0x7c0, arg0) + 0x4A);
    frame.call(func_80051028, arg0 + 0x520, 0x78, MEM_W(0x7c0, arg0) + 0x51);
    frame.call(func_80051164, arg0 + 0x6E0, 0x10E, MEM_W(0x7c0, arg0) + 0x51);
    frame.call(func_80051028, arg0 + 0x398, 0x6E, MEM_W(0x7c0, arg0) + 0x5A);
    frame.call(func_80051028, arg0 + 0x558, 0x78, MEM_W(0x7c0, arg0) + 0x61);
    frame.call(func_80051164, arg0 + 0x718, 0x10E, MEM_W(0x7c0, arg0) + 0x61);
    frame.call(func_80051028, arg0 + 0x3D0, 0x6E, MEM_W(0x7c0, arg0) + 0x6D);
    frame.call(func_80051028, arg0 + 0x590, 0x78, MEM_W(0x7c0, arg0) + 0x74);
    frame.call(func_80051164, arg0 + 0x750, 0x10E, MEM_W(0x7c0, arg0) + 0x74);
    frame.call(func_80051028, arg0 + 0x408, 0x6E, MEM_W(0x7c0, arg0) + 0x7D);
    frame.call(func_80051028, arg0 + 0x5C8, 0x78, MEM_W(0x7c0, arg0) + 0x84);
    frame.call(func_80051164, arg0 + 0x788, 0x10E, MEM_W(0x7c0, arg0) + 0x84);
}

extern "C" void func_8006AD94(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8006C664, arg0);
    frame.call(func_8006CCD4, arg0 + 0x180, 0xF5, MEM_W(0x7c0, arg0) + 6, 0, 0);
    frame.call(func_80051028, arg0 + 0x248, 0x6E, MEM_W(0x7c0, arg0) + 2);
    frame.call(func_80051028, arg0 + 0x280, 0x6E, MEM_W(0x7c0, arg0) + 9);
    frame.call(func_80051028, arg0 + 0x2B8, 0x6E, MEM_W(0x7c0, arg0) + 0x10);
    frame.call(func_80051028, arg0 + 0x2F0, 0x6E, MEM_W(0x7c0, arg0) + 0x17);
    frame.call(func_80051028, arg0 + 0x328, 0x6E, MEM_W(0x7c0, arg0) + 0x1E);
    frame.call(func_8006DA18, arg0 + 0x160, 0x6E, MEM_W(0x7c0, arg0) + 0x25, 2, 0x20, 0x20);
    frame.call(func_80051028, arg0 + 0x360, 0x96, MEM_W(0x7c0, arg0) + 0x25);
    frame.call(func_80051028, arg0 + 0x398, 0x96, MEM_W(0x7c0, arg0) + 0x2C);
    frame.call(func_80051028, arg0 + 0x3D0, 0x96, MEM_W(0x7c0, arg0) + 0x33);
    frame.call(func_80051028, arg0 + 0x408, 0x96, MEM_W(0x7c0, arg0) + 0x3A);
    frame.call(func_80051028, arg0 + 0x440, 0x96, MEM_W(0x7c0, arg0) + 0x41);
    frame.call(func_8006CCD4, arg0 + 0xA0, 0xF5, MEM_W(0x7c0, arg0) + 0x48, 0, 0);
    frame.call(func_80051028, arg0 + 0x478, 0x6E, MEM_W(0x7c0, arg0) + 0x48);
    frame.call(func_80051028, arg0 + 0x4B0, 0x6E, MEM_W(0x7c0, arg0) + 0x4F);
    frame.call(func_80051028, arg0 + 0x4E8, 0x6E, MEM_W(0x7c0, arg0) + 0x56);
    frame.call(func_80051028, arg0 + 0x520, 0x6E, MEM_W(0x7c0, arg0) + 0x5D);
    frame.call(func_80051028, arg0 + 0x558, 0x6E, MEM_W(0x7c0, arg0) + 0x64);
}

extern "C" void func_8006AF4C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8006C664, arg0);
    frame.call(func_80051114, arg0 + 0x248, MEM_W(0x7c0, arg0) + 2, 0xC8);
    frame.call(func_80051114, arg0 + 0x280, MEM_W(0x7c0, arg0) + 9, 0xC8);
    frame.call(func_80051114, arg0 + 0x2B8, MEM_W(0x7c0, arg0) + 0x10, 0xC8);
    frame.call(func_80051114, arg0 + 0x2F0, MEM_W(0x7c0, arg0) + 0x17, 0xC8);
    frame.call(func_80051114, arg0 + 0x328, MEM_W(0x7c0, arg0) + 0x1E, 0xC8);
}

extern "C" void func_8006AFDC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0, var_s0_2 = 0, var_s1 = 0, var_s1_2 = 0;
    MEM_W(0x7cc, arg0) = 0;
    MEM_W(0x7d0, arg0) = 5;
    MEM_W(0x7c8, arg0) = 0;
    MEM_W(0x7c0, arg0) = MEM_W(0x7c4, arg0);
    var_s0 = 0;
    var_s1 = arg0 + 0x248;
    do {
        frame.call(func_80050B40, var_s1, var_s0, D_800A1358);
        ++var_s0;
        var_s1 += 0x38;
    } while (var_s0 < MEM_W(0x7d0, arg0));
    frame.call(func_80050B40, arg0 + 0x248, 0xA, D_800A135C);
    switch (MEM_W(0, D_80099828)) {
    case 26:
    case 27:
        frame.call(func_80050B40, arg0 + 0x280, 0xB, D_800A137C);
        break;
    case 34:
    case 41:
        frame.call(func_80050B40, arg0 + 0x280, 0xB, D_800A1398);
        break;
    case 16:
        frame.call(func_80050B40, arg0 + 0x280, 0xB, D_800A13B4);
        break;
    case 40:
        frame.call(func_80050B40, arg0 + 0x280, 0xB, D_800A13D4);
        break;
    case 33:
        frame.call(func_80050B40, arg0 + 0x280, 0xB, D_800A13F4);
        break;
    }
    frame.call(func_80050B40, arg0 + 0x2B8, 0xC, D_800A1414);
    frame.call(func_80050B40, arg0 + 0x328, 4, D_800A1434);
    var_s0_2 = 0;
    var_s1_2 = arg0 + 0x248;
    if (MEM_W(0x7d0, arg0) > 0) {
        do {
            frame.call(func_80050FC4, var_s1_2, 0x8F, 0xB2, 0xCC);
            ++var_s0_2;
            var_s1_2 += 0x38;
        } while (var_s0_2 < MEM_W(0x7d0, arg0));
    }
}

extern "C" void func_8006B18C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x68);
    MEM_W(0x7cc, arg0) = 0;
    MEM_W(0x7d0, arg0) = 0xA;
    MEM_W(0x7c8, arg0) = 6;
    MEM_W(0x7c0, arg0) = MEM_W(0x7c4, arg0);
    MEM_W(0, frame.local(0x64)) = frame.call(func_80069184, D_80097D00);
    frame.call(func_80050B40, arg0 + 0x248, 0, D_800A1444);
    const int32_t temp_s0 = arg0 + 0x280;
    const int32_t result1 = frame.call(func_80057098, MEM_W(0, frame.local(0x64)));
    frame.call(func_80050BDC, temp_s0, 0xC, result1, 0);
    frame.call(func_80051010, temp_s0, 1);
    const float temp_f0 = frame.call_float(func_80057048, MEM_W(0, frame.local(0x64)));
    store_float(rdram, frame.local(0x40), 0, temp_f0);
    const int32_t temp_v0 = frame.call(func_8006ED00, temp_f0 / 60.0f);
    frame.call(func_80074274, S32(frame.local(0x44)), D_800A1454, temp_v0, high_word(double(load_float(rdram, frame.local(0x40)) - float(temp_v0 * 0x3C))), low_word(double(load_float(rdram, frame.local(0x40)) - float(temp_v0 * 0x3C))));
    frame.call(func_80050D80, arg0 + 0x2B8, 0, S32(frame.local(0x44)));
    frame.call(func_80050B40, arg0 + 0x2F0, 2, D_800A1460);
    const int32_t temp_s0_2 = arg0 + 0x328;
    const int32_t result2 = frame.call(func_80057150, MEM_W(0, frame.local(0x64)));
    frame.call(func_80050BDC, temp_s0_2, 0xD, result2, 0);
    frame.call(func_80051010, temp_s0_2, 1);
    const float temp_f0_2 = frame.call_float(func_80057100, MEM_W(0, frame.local(0x64)));
    store_float(rdram, frame.local(0x40), 0, temp_f0_2);
    const int32_t temp_v0_2 = frame.call(func_8006ED00, temp_f0_2 / 60.0f);
    frame.call(func_80074274, S32(frame.local(0x44)), D_800A1470, temp_v0_2, high_word(double(load_float(rdram, frame.local(0x40)) - float(temp_v0_2 * 0x3C))), low_word(double(load_float(rdram, frame.local(0x40)) - float(temp_v0_2 * 0x3C))));
    frame.call(func_80050D80, arg0 + 0x360, 2, S32(frame.local(0x44)));
    frame.call(func_80050B40, arg0 + 0x398, 4, D_800A147C);
    const int32_t temp_s0_3 = arg0 + 0x3D0;
    const int32_t result3 = frame.call(func_80057208, MEM_W(0, frame.local(0x64)));
    frame.call(func_80050BDC, temp_s0_3, 0xE, result3, 0);
    frame.call(func_80051010, temp_s0_3, 1);
    if (MEM_BU(0, D_80099980) == 0x4D) {
        const float result4 = frame.call_float(func_800571B8, MEM_W(0, frame.local(0x64)));
        frame.call(func_80074274, S32(frame.local(0x44)), D_800A1488, high_word(double(result4 * load_float(rdram, D_800A18A8))), low_word(double(result4 * load_float(rdram, D_800A18A8))));
        frame.call(func_80050BDC, arg0 + 0x440, 0xF, D_800A1490, 0);
    } else {
        const float result5 = frame.call_float(func_800571B8, MEM_W(0, frame.local(0x64)));
        frame.call(func_80074274, S32(frame.local(0x44)), D_800A1494, high_word(double(result5 * load_float(rdram, D_800A18AC))), low_word(double(result5 * load_float(rdram, D_800A18AC))));
        frame.call(func_80050BDC, arg0 + 0x440, 0xF, D_800A149C, 0);
    }
    frame.call(func_80050D80, arg0 + 0x408, 3, S32(frame.local(0x44)));
    int32_t var_v0 = 0;
    int32_t var_s0 = arg0 + 0x248;
    if (MEM_W(0x7d0, arg0) > 0) {
        do {
            MEM_W(0, frame.local(0x38)) = var_v0;
            frame.call(func_80050FC4, var_s0, 0x8F, 0xB2, 0xCC);
            var_s0 += 0x38;
            ++var_v0;
        } while (var_v0 < MEM_W(0x7d0, arg0));
    }
    frame.call(func_8006F63C, D_800A14A0);
    frame.call_float(func_80057048, MEM_W(0, frame.local(0x64)));
    frame.call(func_8006F63C, D_800A14B8);
    frame.call_float(func_80057100, MEM_W(0, frame.local(0x64)));
    frame.call(func_8006F63C, D_800A14CC);
    frame.call_float(func_800571B8, MEM_W(0, frame.local(0x64)));
    frame.call(func_8006F63C, D_800A14E0);
}

extern "C" void func_8006B4DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x70);
    MEM_W(0x7cc, arg0) = 0;
    MEM_W(0x7c0, arg0) = MEM_W(0x7c4, arg0);
    if (S32(frame.call(func_80066A10, D_80097D00)) != 0) {
        MEM_W(0x7c8, arg0) = 0xA;
    } else {
        MEM_W(0x7c8, arg0) = 0;
    }
    MEM_W(0x7d0, arg0) = 0x14;
    frame.call(func_80050B40, arg0 + 0x248, 0, D_800A14F4);
    frame.call(func_80050B40, arg0 + 0x280, 1, D_800A1500);
    frame.call(func_80050B40, arg0 + 0x2B8, 2, D_800A150C);
    const int32_t temp_a0 = arg0 + 0x2F0;
    MEM_W(0, frame.local(0x30)) = temp_a0;
    frame.call(func_80050BDC, temp_a0, 0xB, D_800A1518, 0);
    const int32_t result1 = frame.call(func_80066C30, D_80097D00);
    const int32_t result2 = frame.call(func_80056930, result1);
    frame.call(func_80050BDC, arg0 + 0x328, 0xC, result2, 0);
    const int32_t result3 = frame.call(func_800665DC, D_80097D00);
    const int32_t result4 = frame.call(func_80056DE0, result3);
    frame.call(func_80074274, S32(frame.local(0x48)), D_800A1520, result4);
    frame.call(func_80050D80, arg0 + 0x360, 0, S32(frame.local(0x48)));
    const int32_t result5 = frame.call(func_800665DC, D_80097D00);
    const int32_t result6 = frame.call(func_80056D7C, result5);
    frame.call(func_80074274, S32(frame.local(0x48)), D_800A1524, result6);
    frame.call(func_800696C0, S32(frame.local(0x48)));
    const int32_t temp_a0_2 = arg0 + 0x398;
    MEM_W(0, frame.local(0x2C)) = temp_a0_2;
    frame.call(func_80050B40, temp_a0_2, 6, S32(frame.local(0x48)));
    int32_t var_s0 = arg0 + 0x3D0;
    const int32_t result7 = frame.call(func_800665DC, D_80097D00);
    if (S32(frame.call(func_80056DE0, result7)) == 1) {
        frame.call(func_80050B40, var_s0, 7, D_800A1528);
    } else {
        const int32_t result8 = frame.call(func_800665DC, D_80097D00);
        const int32_t result9 = frame.call(func_80056E9C, result8);
        frame.call(func_80074274, S32(frame.local(0x48)), D_800A152C, result9);
        frame.call(func_800696C0, S32(frame.local(0x48)));
        var_s0 = arg0 + 0x3D0;
        frame.call(func_80050B40, var_s0, 7, S32(frame.local(0x48)));
    }
    const int32_t result10 = frame.call(func_800665DC, D_80097D00);
    if (S32(frame.call(func_80056E9C, result10)) != 0) {
        MEM_W(0x7dc, arg0) = frame.call(func_80050F64, var_s0);
        const int32_t result11 = frame.call(func_800665DC, D_80097D00);
        const int32_t temp_s0 = frame.call(func_80056E9C, result11);
        const int32_t result12 = frame.call(func_800665DC, D_80097D00);
        const int32_t result13 = frame.call(func_80056D7C, result12);
        frame.call(func_80074274, S32(frame.local(0x48)), D_800A1530, temp_s0 - result13);
        frame.call(func_800696C0, S32(frame.local(0x48)));
        frame.call(func_80050B40, arg0 + 0x408, 8, S32(frame.local(0x48)));
    } else {
        MEM_W(0x7dc, arg0) = frame.call(func_80050F64, MEM_W(0, frame.local(0x2C)));
        frame.call(func_80050B40, arg0 + 0x408, 8, D_800A1534);
    }
    const int32_t result14 = frame.call(func_80066A04, D_80097D00);
    const int32_t result15 = frame.call(func_800563BC, result14);
    frame.call(func_80050B40, arg0 + 0x440, 9, result15);
    frame.call(func_80050B40, arg0 + 0x478, 0xA, D_800A1538);
    frame.call(func_80050B40, arg0 + 0x4B0, 0xB, D_800A1544);
    frame.call(func_80050B40, arg0 + 0x4E8, 0xC, D_800A1554);
    frame.call(func_80050B40, arg0 + 0x520, 0xD, D_800A1560);
    frame.call(func_80050B40, arg0 + 0x558, 0xE, D_800A1568);
    frame.call(func_80050B40, arg0 + 0x590, 0xF, D_800A1570);
    const int32_t result16 = frame.call(func_800665DC, D_80097D00);
    const int32_t result17 = frame.call(func_80056EE0, result16, 0);
    frame.call(func_80074274, S32(frame.local(0x48)), D_800A157C, result17);
    frame.call(func_80050D80, arg0 + 0x5C8, 1, S32(frame.local(0x48)));
    const int32_t result18 = frame.call(func_800665DC, D_80097D00);
    const int32_t result19 = frame.call(func_80056EE0, result18, 1);
    frame.call(func_80074274, S32(frame.local(0x48)), D_800A1580, result19);
    frame.call(func_80050D80, arg0 + 0x600, 2, S32(frame.local(0x48)));
    const int32_t result20 = frame.call(func_800665DC, D_80097D00);
    const int32_t result21 = frame.call(func_80056EE0, result20, 2);
    frame.call(func_80074274, S32(frame.local(0x48)), D_800A1584, result21);
    frame.call(func_80050D80, arg0 + 0x638, 3, S32(frame.local(0x48)));
    const int32_t result22 = frame.call(func_800665DC, D_80097D00);
    const int32_t result23 = frame.call(func_80056D30, result22);
    frame.call(func_80074274, S32(frame.local(0x48)), D_800A1588, result23);
    frame.call(func_80050D80, arg0 + 0x670, 4, S32(frame.local(0x48)));
    int32_t var_s0_2 = 0;
    int32_t var_s1 = arg0 + 0x248;
    do {
        frame.call(func_80050FC4, var_s1, 0x8F, 0xB2, 0xCC);
        var_s0_2 += 0x38;
        var_s1 += 0x38;
    } while (var_s0_2 < 0x150);
    int32_t var_s0_3 = 0x150;
    int32_t var_s1_2 = arg0 + 0x398;
    do {
        frame.call(func_80050FC4, var_s1_2, 0xAF, 0xAF, 0xAF);
        var_s0_3 += 0x38;
        var_s1_2 += 0x38;
    } while (var_s0_3 < 0x1F8);
    int32_t var_s0_4 = 0x1F8;
    int32_t var_s1_3 = arg0 + 0x440;
    do {
        frame.call(func_80050FC4, var_s1_3, 0x8F, 0xB2, 0xCC);
        var_s0_4 += 0x38;
        var_s1_3 += 0x38;
    } while (var_s0_4 != 0x498);
    frame.call(func_80051010, MEM_W(0, frame.local(0x30)), 1);
    const int32_t result24 = frame.call(func_80066C30, D_80097D00);
    frame.call(func_8006C518, arg0, result24);
}

extern "C" void func_8006BD64(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x68);
    int32_t temp_at = 0;
    MEM_W(0x7cc, arg0) = 0;
    MEM_W(0x7c8, arg0) = 0;
    MEM_W(0x7d0, arg0) = 0x12;
    MEM_W(0x7c0, arg0) = MEM_W(0x7c4, arg0);
    frame.call(func_80050B40, arg0 + 0x248, 0, D_800A163C);
    frame.call(func_80050B40, arg0 + 0x280, 1, D_800A1648);
    frame.call(func_80050B40, arg0 + 0x2B8, 2, D_800A1650);
    frame.call(func_80050B40, arg0 + 0x2F0, 3, D_800A1658);
    frame.call(func_80050B40, arg0 + 0x328, 4, D_800A1660);
    frame.call(func_80050B40, arg0 + 0x600, 0x11, D_800A1668);
    int32_t var_s0 = 0;
    int32_t var_s2 = arg0 + 0x360;
    do {
        const int32_t result1 = frame.call(func_80057580, arg1, var_s0);
        frame.call(func_80074274, S32(frame.local(0x50)), D_800A1678, result1);
        frame.call(func_800696C0, S32(frame.local(0x50)));
        const int32_t temp_s1 = var_s0 + 1;
        frame.call(func_80074274, S32(frame.local(0x5C)), D_800A167C, temp_s1, S32(frame.local(0x50)));
        frame.call(func_80050B40, var_s2, var_s0 + 5, S32(frame.local(0x5C)));
        temp_at = temp_s1 < 8;
        var_s0 = temp_s1;
        var_s2 += 0x38;
    } while (temp_at != 0);
    int32_t var_s0_2 = 0;
    int32_t var_s1 = arg0 + 0x520;
    do {
        const int32_t result2 = frame.call(func_800575E4, arg1, var_s0_2);
        frame.call(func_80074274, S32(frame.local(0x5C)), D_800A1684, result2);
        frame.call(func_800696C0, S32(frame.local(0x5C)));
        frame.call(func_80050B40, var_s1, var_s0_2 + 0xD, S32(frame.local(0x5C)));
        ++var_s0_2;
        var_s1 += 0x38;
    } while (var_s0_2 < 3);
    const int32_t result3 = frame.call(func_800575AC, arg1);
    frame.call(func_80074274, S32(frame.local(0x5C)), D_800A1688, result3);
    frame.call(func_800696C0, S32(frame.local(0x5C)));
    frame.call(func_80050B40, arg0 + 0x5C8, 0x10, S32(frame.local(0x5C)));
    int32_t var_s0_3 = 0;
    int32_t var_s1_2 = arg0 + 0x248;
    if (MEM_W(0x7d0, arg0) > 0) {
        do {
            frame.call(func_80050FC4, var_s1_2, 0x8F, 0xB2, 0xCC);
            ++var_s0_3;
            var_s1_2 += 0x38;
        } while (var_s0_3 < MEM_W(0x7d0, arg0));
    }
}

extern "C" void func_8006BF98(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x98);
    int32_t var_s0_2 = 0, var_s0_3 = 0;
    MEM_W(0x7cc, arg0) = 0;
    MEM_W(0x7c8, arg0) = 0xF;
    MEM_W(0x7d0, arg0) = 0x19;
    MEM_W(0x7c0, arg0) = MEM_W(0x7c4, arg0);
    int32_t var_v0 = 0;
    int32_t var_s0 = arg0 + 0x248;
    do {
        MEM_W(0, frame.local(0x6C)) = var_v0;
        frame.call(func_80050FC4, var_s0, 0x8F, 0xB2, 0xCC);
        var_s0 += 0x38;
        ++var_v0;
    } while (var_v0 < MEM_W(0x7d0, arg0));
    const int32_t result1 = frame.call(func_80066D54, D_80097D00);
    const int32_t result2 = frame.call(func_800574CC, result1);
    if (S32(frame.call(func_80057288, result2)) != 0) {
        frame.call(func_80050B40, arg0 + 0x248, 0, D_800A168C);
        int32_t var_s5 = arg0 + 0x280;
        int32_t var_s6 = arg0 + 0x440;
        int32_t var_s7 = arg0 + 0x600;
        int32_t var_s1 = 0;
        do {
            const int32_t result3 = frame.call(func_8006738C, D_80097D00, var_s1);
            const int32_t temp_s4 = frame.call(func_800563FC, result3);
            const int32_t result4 = frame.call(func_8006738C, D_80097D00, var_s1);
            const int32_t temp_s0 = frame.call(func_800563F0, result4);
            const int32_t result5 = frame.call(func_80066A04, D_80097D00);
            const int32_t result6 = frame.call(func_800563F0, result5);
            if (result6 == temp_s0) {
                var_s0_2 = var_s1 + 1;
                const int32_t result7 = frame.call(func_800665DC, D_80097D00);
                const int32_t result8 = frame.call(func_80056D24, result7);
                frame.call(func_80074274, S32(frame.local(0x70)), D_800A1698, var_s0_2, result8);
                frame.call(func_80050FC4, var_s5, 0xFF, 0x9C, 0x19);
                frame.call(func_80050FC4, var_s6, 0xFF, 0x9C, 0x19);
            } else {
                var_s0_2 = var_s1 + 1;
                const int32_t result9 = frame.call(func_80066C7C, D_80097D00, temp_s4);
                const int32_t result10 = frame.call(func_80056930, result9);
                frame.call(func_80074274, S32(frame.local(0x70)), D_800A16A0, var_s0_2, result10);
            }
            frame.call(func_80050B40, var_s5, var_s0_2, S32(frame.local(0x70)));
            const int32_t result11 = frame.call(func_8006738C, D_80097D00, var_s1);
            const int32_t result12 = frame.call(func_800563BC, result11);
            frame.call(func_80050B40, var_s6, var_s1 + 9, result12);
            const int32_t result13 = frame.call(func_8006738C, D_80097D00, var_s1);
            const int32_t result14 = frame.call(func_800563F0, result13);
            const int32_t result15 = frame.call(func_80067318, D_80097D00, result14);
            frame.call(func_80074274, S32(frame.local(0x70)), D_800A16A8, result15);
            frame.call(func_80050B40, var_s7, var_s1 + 0x11, S32(frame.local(0x70)));
            var_s1 = var_s0_2;
            var_s5 += 0x38;
            var_s6 += 0x38;
            var_s7 += 0x38;
        } while (var_s0_2 != 8);
        return;
    }
    frame.call(func_80050B40, arg0 + 0x248, 0, D_800A16AC);
    int32_t var_s5_2 = arg0 + 0x280;
    int32_t var_s6_2 = arg0 + 0x440;
    int32_t var_s7_2 = arg0 + 0x600;
    int32_t var_s1_2 = 0;
    do {
        const int32_t result16 = frame.call(func_80067220, D_80097D00, var_s1_2);
        const int32_t temp_s4_2 = frame.call(func_800563FC, result16);
        const int32_t result17 = frame.call(func_80067220, D_80097D00, var_s1_2);
        const int32_t temp_s0_2 = frame.call(func_800563F0, result17);
        const int32_t result18 = frame.call(func_80066A04, D_80097D00);
        const int32_t result19 = frame.call(func_800563F0, result18);
        if (result19 == temp_s0_2) {
            var_s0_3 = var_s1_2 + 1;
            const int32_t result20 = frame.call(func_800665DC, D_80097D00);
            const int32_t result21 = frame.call(func_80056D24, result20);
            frame.call(func_80074274, S32(frame.local(0x70)), D_800A16BC, var_s0_3, result21);
            frame.call(func_80050FC4, var_s5_2, 0xFF, 0x9C, 0x19);
            frame.call(func_80050FC4, var_s6_2, 0xFF, 0x9C, 0x19);
        } else {
            var_s0_3 = var_s1_2 + 1;
            const int32_t result22 = frame.call(func_80066C7C, D_80097D00, temp_s4_2);
            const int32_t result23 = frame.call(func_80056930, result22);
            frame.call(func_80074274, S32(frame.local(0x70)), D_800A16C4, var_s0_3, result23);
        }
        frame.call(func_80050B40, var_s5_2, var_s0_3, S32(frame.local(0x70)));
        const int32_t result24 = frame.call(func_80067220, D_80097D00, var_s1_2);
        const int32_t result25 = frame.call(func_800563BC, result24);
        frame.call(func_80050B40, var_s6_2, var_s1_2 + 9, result25);
        const int32_t result26 = frame.call(func_800672F8, D_80097D00, var_s1_2);
        frame.call(func_80074274, S32(frame.local(0x70)), D_800A16CC, result26);
        frame.call(func_80050B40, var_s7_2, var_s1_2 + 0x11, S32(frame.local(0x70)));
        var_s1_2 = var_s0_3;
        var_s5_2 += 0x38;
        var_s6_2 += 0x38;
        var_s7_2 += 0x38;
    } while (var_s0_3 != 8);
}
