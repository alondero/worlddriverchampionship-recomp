#include "drafts.h"

extern "C" void func_8006018C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_t6 = 0;
    uint32_t temp_t7 = 0;
    temp_t6 = arg1 & 0xFF;
    temp_t7 = U32(MEM_W(0x594, arg0));
    switch (temp_t7) {
    case 0:
        if (temp_t6 != 0 && MEM_W(0, S32(D_80099970)) > 0) {
            MEM_W(0, S32(D_80099970)) -= 1;
        }
        if (temp_t6 == 0 && MEM_W(0, S32(D_80099970)) < 9) {
            ++MEM_W(0, S32(D_80099970));
            return;
        }
    default:
        return;
    case 1:
        if (temp_t6 != 0 && MEM_W(4, S32(D_80099970)) > 0) {
            MEM_W(4, S32(D_80099970)) -= 1;
        }
        if (temp_t6 == 0 && MEM_W(4, S32(D_80099970)) < 9) {
            ++MEM_W(4, S32(D_80099970));
            return;
        }
        break;
    case 2:
        if (MEM_BU(0x10, S32(D_80099970)) == 0x4D) {
            MEM_B(0x10, S32(D_80099970)) = 0x4BU;
            return;
        }
        MEM_B(0x10, S32(D_80099970)) = 0x4DU;
        return;
    case 3:
        if (MEM_BU(0x11, S32(D_80099970)) == 0x4C) {
            MEM_B(0x11, S32(D_80099970)) = 0x4EU;
            return;
        }
        MEM_B(0x11, S32(D_80099970)) = 0x4CU;
        return;
    case 4:
        if (temp_t6 != 0) {
            ++MEM_W(8, S32(D_80099970));
        } else {
            MEM_W(8, S32(D_80099970)) += 2;
        }
        MEM_W(8, S32(D_80099970)) = MEM_W(8, S32(D_80099970)) % 3;
        return;
    case 5:
        if (temp_t6 != 0) {
            ++MEM_W(0xc, S32(D_80099970));
        } else {
            MEM_W(0xc, S32(D_80099970)) += 2;
        }
        MEM_W(0xc, S32(D_80099970)) = MEM_W(0xc, S32(D_80099970)) % 3;
        return;
    case 6:
        MEM_B(0x12, S32(D_80099970)) = uint8_t(MEM_BU(0x12, S32(D_80099970)) == 0);
        break;
    }
}

extern "C" void func_80060348(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_v0 = 0;
    temp_v0 = MEM_W(0x594, arg0);
    switch (temp_v0) {
    case 0:
        frame.call(func_80068344, D_80097D00, arg1 & 0xFF);
        return;
    case 1:
        MEM_B(0x14, S32(D_80099970)) = uint8_t(MEM_BU(0x14, S32(D_80099970)) == 0);
        return;
    case 2:
        MEM_B(0x15, S32(D_80099970)) = uint8_t(MEM_BU(0x15, S32(D_80099970)) == 0);
        return;
    }
}

extern "C" void func_800603D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp18 = frame.call(func_80056F88, arg1);
    const int32_t result1 = frame.call(func_80056F88, arg1);
    frame.call(func_80002060, MEM_W(0x1e4, arg0 + arg2 * 4), MEM_W(0, S32(D_800959A0) + sp18 * 8), MEM_W(4, S32(D_800959A0) + result1 * 8), 0);
    sp18 = frame.call(func_80056F88, arg1);
    const int32_t result2 = frame.call(func_80056FB8, arg1);
    frame.call(func_8006C958, arg0 + (arg2 << 5) + 0xC0, MEM_W(0, S32(D_800959F0) + (sp18 * 0xC + result2 * 4)));
}

extern "C" void func_80060498(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t result1 = frame.call(func_80066D54, D_80097D00);
    const int32_t temp_v0 = frame.call(func_80057414, result1);
    const int32_t temp_a1 = S32(D_80095A68) + temp_v0 * 4;
    int32_t sp1C = temp_v0;
    frame.call(func_8006C958, arg0 + (arg1 << 5) + 0xC0, MEM_W(0, temp_a1));
    if (sp1C >= 0xA) {
        frame.call(func_80002060, MEM_W(0x1e4, arg0 + arg1 * 4), 0xA79510, 0xA79710, 0);
        return;
    }
    frame.call(func_80002060, MEM_W(0x1e4, arg0 + arg1 * 4), 0xA74B60, 0xA74D60, 0);
}

extern "C" void func_80060564(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v0_5 = 0;
    temp_v0 = MEM_W(0x5a8, arg0);
    switch (temp_v0) {
    case 0:
        temp_v0_2 = MEM_W(0x5ac, arg0);
        if (temp_v0_2 < 0x140) {
            MEM_W(0x5ac, arg0) = temp_v0_2 + 8;
            return;
        }
        MEM_W(0x5a8, arg0) = 4;
        MEM_W(0x588, arg0) = 0;
        return;
    case 1:
        temp_v0_3 = MEM_W(0x5ac, arg0);
        if (temp_v0_3 >= 0xB0) {
            MEM_W(0x5ac, arg0) = temp_v0_3 - 8;
            return;
        }
        MEM_W(0x5a8, arg0) = 4;
        return;
    case 3:
        temp_v0_4 = MEM_W(0x5b0, arg0);
        if (temp_v0_4 >= 0x38) {
            MEM_W(0x5b0, arg0) = temp_v0_4 - 6;
            return;
        }
        MEM_W(0x5a8, arg0) = 4;
        MEM_W(0x204, arg0) = MEM_W(0x204, arg0) == 0;
        MEM_W(0x5b0, arg0) = MEM_W(0x5ac, arg0);
        return;
    case 2:
        temp_v0_5 = MEM_W(0x5b0, arg0);
        if (temp_v0_5 < 0x127) {
            MEM_W(0x5b0, arg0) = temp_v0_5 + 6;
            return;
        }
        MEM_W(0x5a8, arg0) = 4;
        MEM_W(0x204, arg0) = MEM_W(0x204, arg0) == 0;
        MEM_W(0x5b0, arg0) = MEM_W(0x5ac, arg0);
        return;
    }
}

extern "C" void func_80060660(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t result1 = frame.call(func_8003C9DC, 0x9B2890 - 0x9B27F0);
    frame.call(func_8006CA34, arg0 + 0x348, result1);
    const int32_t result2 = frame.call(func_800020B0, 0xA0E340);
    const int32_t result3 = frame.call(func_8003C9DC, result2);
    frame.call(func_8006CA34, arg0 + 0x368, result3);
    const int32_t result4 = frame.call(func_800020B0, 0xA0E6C0);
    const int32_t result5 = frame.call(func_8003C9DC, result4);
    frame.call(func_8006CA34, arg0 + 0x388, result5);
    const int32_t result6 = frame.call(func_800020B0, 0xA0E730);
    const int32_t result7 = frame.call(func_8003C9DC, result6);
    frame.call(func_8006CA34, arg0 + 0x3A8, result7);
    MEM_W(0x3e8, arg0) = frame.call(func_8003C9DC, 0xA0E6C0 - 0xA0E4C0);
    const int32_t result8 = frame.call(func_800020B0, 0xA0E290);
    const int32_t result9 = frame.call(func_8003C9DC, result8);
    frame.call(func_8006CA34, arg0 + 0x3C8, result9);
    MEM_W(0, D_800DF9B4) = frame.call(func_8003C9DC, 0x7000);
}

extern "C" void func_80060754(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    const int32_t temp_a0 = arg0 + 0x3C8;
    const int32_t sp30 = temp_a0;
    const int32_t result1 = frame.call(func_8006CA28, temp_a0);
    frame.call(func_80002200, result1, 0xA0E290, 0);
    const int32_t temp_a0_2 = arg0 + 0x348;
    const int32_t sp2C = temp_a0_2;
    const int32_t result2 = frame.call(func_8006CA28, temp_a0_2);
    frame.call(func_80002060, result2, 0x9B27F0, 0x9B2890, 0);
    const int32_t temp_a0_3 = arg0 + 0x368;
    const int32_t sp28 = temp_a0_3;
    const int32_t result3 = frame.call(func_8006CA28, temp_a0_3);
    frame.call(func_80002200, result3, 0xA0E340, 0);
    const int32_t temp_a0_4 = arg0 + 0x388;
    const int32_t sp24 = temp_a0_4;
    const int32_t result4 = frame.call(func_8006CA28, temp_a0_4);
    frame.call(func_80002200, result4, 0xA0E6C0, 0);
    const int32_t temp_a0_5 = arg0 + 0x3A8;
    const int32_t sp20 = temp_a0_5;
    const int32_t result5 = frame.call(func_8006CA28, temp_a0_5);
    frame.call(func_80002200, result5, 0xA0E730, 0);
    frame.call(func_80002060, MEM_W(0x3e8, arg0), 0xA0E4C0, 0xA0E6C0, 0);
    frame.call(func_8006C910, temp_a0, 0x80, 0xA, 1);
    frame.call(func_8006C9C4, temp_a0, 0, 0, 0);
    frame.call(func_8006C910, temp_a0_3, 0x20, 0x1E, 4);
    frame.call(func_8006CA1C, temp_a0_3, MEM_W(0x3e8, arg0));
    frame.call(func_8006C910, temp_a0_4, 0x20, 0x12, 4);
    frame.call(func_8006CA1C, temp_a0_4, MEM_W(0x3e8, arg0));
    frame.call(func_8006C910, temp_a0_5, 0x20, 0x15, 4);
    frame.call(func_8006CA1C, temp_a0_5, MEM_W(0x3e8, arg0));
    frame.call(func_8006C910, temp_a0_2, 0x130, 1, 1);
    frame.call(func_8006C9C4, temp_a0_2, 0xFF, 0x9C, 0x19);
}

extern "C" void func_800608EC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_s0 = 0;
    int32_t var_v0 = arg0;
    do {
        ++var_s0;
        var_v0 += 4;
        MEM_W(0x3e8, var_v0) = 3;
        MEM_W(0x3f8, var_v0) = 5;
    } while (var_s0 < 4);
    MEM_B(0x4d2, arg0) = 0;
    MEM_W(0x3c, S32(D_800DF980)) = S32(D_800DF958);
    int32_t var_s0_2 = 0;
    do {
        const int32_t temp_t7 = MEM_W(0x34, S32(D_800DF980)) + var_s0_2;
        ++var_s0_2;
        MEM_B(0, temp_t7) = 0;
    } while (var_s0_2 < 0xB00);
    frame.call(func_80061E90, arg0);
    frame.call(osCreateMesgQueue_recomp, D_800DF940, D_800DF970, 1);
    frame.call(osCreateMesgQueue_recomp, D_800DF958, D_800DF974, 1);
    MEM_W(0x418, arg0) = 0;
    MEM_W(0x40c, arg0) = 0xB;
    MEM_B(0x4d1, arg0) = 0;
    MEM_W(0x414, arg0) = 0;
    MEM_B(0x4d7, arg0) = 0;
    MEM_B(0x4d8, arg0) = 0;
    int32_t var_s0_3 = 0;
    int32_t var_s1 = arg0;
    do {
        frame.call(func_80050BDC, var_s1, var_s0_3, D_800A03D0, 0);
        ++var_s0_3;
        var_s1 += 0x38;
    } while (var_s0_3 < 0xF);
    int32_t var_s0_4 = 0;
    int32_t var_v0_2 = arg0;
    MEM_W(0, D_800927A4) = MEM_W(0, S32(D_80099970)) * 7;
    MEM_W(0, D_8009297C) = MEM_W(4, S32(D_80099970)) * 7;
    do {
        ++var_s0_4;
        var_v0_2 += 4;
        MEM_W(0x41c, var_v0_2) = 1;
    } while (var_s0_4 != 3);
}

extern "C" void func_80060A60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x4d3, arg0);
}

extern "C" void func_80060A6C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x4d4, arg0);
}

extern "C" void func_80060A78(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80061F5C, arg0);
    frame.call(func_8006F63C, D_800A03D4, MEM_BU(0x4d0, arg0));
    ctx->r2 = MEM_BU(0x4d0, arg0);
}

extern "C" void func_80060AB4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(0x4d2, arg0) = 0;
    MEM_B(0x4d9, arg0) = 0;
    MEM_W(0x40c, arg0) = 0xB;
    MEM_B(0x4d0, arg0) = 0;
    MEM_W(0x42c, arg0) = 0;
    MEM_W(0x418, arg0) = 0;
    MEM_W(0x430, arg0) = 0;
    MEM_B(0x4d3, arg0) = 0;
    MEM_B(0x4d4, arg0) = 0;
    MEM_B(0x4d5, arg0) = 0;
    MEM_B(0x4d6, arg0) = 0;
    MEM_B(0x4da, arg0) = 0;
    MEM_B(0x4db, arg0) = 0;
    MEM_B(0x4d8, arg0) = 0;
    frame.call(func_80061E90, arg0);
    int32_t var_v1 = 0;
    int32_t var_v0 = arg0;
    do {
        ++var_v1;
        var_v0 += 4;
        MEM_W(0x3e8, var_v0) = 3;
        MEM_W(0x3f8, var_v0) = 5;
    } while (var_v1 < 4);
    int32_t var_v1_2 = 0;
    do {
        const int32_t temp_t8 = MEM_W(0x34, S32(D_800DF980)) + var_v1_2;
        ++var_v1_2;
        MEM_B(0, temp_t8) = 0;
    } while (var_v1_2 < 0xB00);
    int32_t var_v1_3 = 0;
    int32_t var_v0_2 = arg0;
    do {
        ++var_v1_3;
        var_v0_2 += 4;
        MEM_W(0x41c, var_v0_2) = 1;
    } while (var_v1_3 != 3);
}

extern "C" void func_80060B84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t3 = 0, temp_v0 = 0, temp_v1 = 0, var_v0 = 0;
    uint32_t temp_t7 = 0;
    temp_t7 = U32(MEM_W(0x40c, arg0));
    MEM_B(0x4d8, arg0) = int8_t(arg1 & 0xFF);
    MEM_W(0x410, arg0) = 1;
    switch (temp_t7) {
    case 11:
        if (MEM_BU(0x4d4, arg0) == 0) {
            frame.call(func_80061F5C, arg0);
            frame.call(func_80061E90, arg0);
            return;
        }
    default:
        return;
    case 0:
        if (S32(frame.call(func_80062060, arg0)) != 0) {
            MEM_W(0x418, arg0) = 0;
            if (MEM_W(0x3ec, arg0) != 0) {
                var_v0 = 0;
                if (MEM_W(0x3ec, arg0 + 0 * 4) != 1 && 0 < 4) {
loop_8:;
                    temp_t3 = var_v0 + 1;
                    MEM_W(0x418, arg0) = temp_t3;
                    temp_v1 = MEM_W(0x3ec, arg0 + temp_t3 * 4);
                    var_v0 = temp_t3;
                    if (temp_v1 != 0 && temp_v1 != 1) {
                        if (temp_t3 < 4) {
                            goto loop_8;
                        }
                    }
                }
            }
            temp_v0 = MEM_W(0x418, arg0);
            if (temp_v0 >= 4) {
                frame.call(func_8006F63C, D_800A03EC);
                MEM_W(0x40c, arg0) = 0xBU;
                MEM_W(0x418, arg0) = 0;
                frame.call(func_80064DE8, arg0, 2);
            } else if (MEM_W(0x3ec, arg0 + temp_v0 * 4) == 1) {
                MEM_W(0x40c, arg0) = 0xBU;
                frame.call(func_80064DE8, arg0, 4);
                MEM_W(0x40c, arg0) = 3U;
            } else {
                MEM_W(0x40c, arg0) = 3U;
            }
            frame.call(func_8006F63C, D_800A0404, MEM_W(0x418, arg0) + 1);
            return;
        }
        break;
    case 3:
        if (S32(frame.call(func_800622CC, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 2U;
            return;
        }
        break;
    case 2:
        if (S32(frame.call(func_80062420, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 1U;
            return;
        }
        break;
    case 1:
        if (S32(frame.call(func_800625C8, arg0)) != 0) {
            if (MEM_W(0x3fc, arg0 + MEM_W(0x418, arg0) * 4) != 0) {
                MEM_W(0x40c, arg0) = 0xBU;
                frame.call(func_80063654, arg0);
            }
            MEM_W(0x40c, arg0) = 4U;
            return;
        }
        break;
    case 4:
        if (S32(frame.call(func_8006286C, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 6U;
            return;
        }
        break;
    case 6:
        if (S32(frame.call(func_80062CD0, arg0, 1, 0)) != 0) {
            frame.call(func_80063654, arg0);
            MEM_W(0x40c, arg0) = 0xBU;
            return;
        }
        break;
    case 5:
        if (S32(frame.call(func_80062AD8, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 7U;
            return;
        }
        break;
    case 7:
        if (S32(frame.call(func_80062CD0, arg0, 0, 1)) != 0) {
            MEM_W(0x40c, arg0) = 0xBU;
            MEM_B(0x4d6, arg0) = 0;
            MEM_B(0x4d9, arg0) = 0;
            frame.call(func_80064DE8, arg0, 0x12);
            MEM_B(0x4d4, arg0) = 1U;
        }
        break;
    }
}

extern "C" void func_80060E0C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t2 = 0, temp_t2_2 = 0, temp_t8 = 0, temp_v1 = 0, temp_v1_2 = 0, var_v0 = 0, var_v0_2 = 0, var_v0_3 = 0, var_v1 = 0;
    uint32_t temp_t7 = 0;
    temp_t7 = U32(MEM_W(0x40c, arg0));
    MEM_W(0x410, arg0) = 0;
    MEM_B(0x4d7, arg0) = uint8_t(arg1 & 0xFF);
    switch (temp_t7) {
    case 11:
        if (MEM_BU(0x4d3, arg0) == 0) {
            frame.call(func_80061F5C, arg0);
            frame.call(func_80061E90, arg0);
            return;
        }
    default:
        return;
    case 0:
        if (S32(frame.call(func_80062060, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 1U;
            return;
        }
        break;
    case 1:
        if (S32(frame.call(func_800625C8, arg0)) != 0) {
            MEM_W(0x418, arg0) = 0;
            var_v0 = 0;
            if (MEM_W(0x3fc, arg0 + 0 * 4) != 0) {
loop_8:;
                temp_t2 = var_v0 + 1;
                temp_at = temp_t2 < 4;
                MEM_W(0x418, arg0) = temp_t2;
                var_v0 = temp_t2;
                if (temp_at != 0) {
                    if (MEM_W(0x3fc, arg0 + temp_t2 * 4) != 0) {
                        goto loop_8;
                    }
                }
            }
            if (var_v0 >= 4) {
                MEM_W(0x418, arg0) = 0;
                temp_v1 = MEM_W(0x3ec, arg0 + 0 * 4);
                var_v0_2 = 0;
                if (temp_v1 != 1 && temp_v1 != 0) {
loop_13:;
                    temp_t8 = var_v0_2 + 1;
                    temp_at_2 = temp_t8 < 4;
                    MEM_W(0x418, arg0) = temp_t8;
                    var_v0_2 = temp_t8;
                    if (temp_at_2 != 0) {
                        temp_v1_2 = MEM_W(0x3ec, arg0 + temp_t8 * 4);
                        if (temp_v1_2 != 1) {
                            if (temp_v1_2 != 0) {
                                goto loop_13;
                            }
                        }
                    }
                }
                if (var_v0_2 >= 4) {
                    MEM_W(0x418, arg0) = 0;
                }
                if (MEM_BU(0x4d7, arg0) != 0) {
                    MEM_B(0x4d3, arg0) = 1U;
                }
                MEM_W(0x40c, arg0) = 0xBU;
                frame.call(func_8006F63C, D_800A0414);
                frame.call(func_80064DE8, arg0, 1);
            }
            MEM_W(0x40c, arg0) = 4U;
            return;
        }
        break;
    case 4:
        if (S32(frame.call(func_8006286C, arg0)) != 0) {
            MEM_W(0x42c, arg0) = 0;
            MEM_W(0x40c, arg0) = 6U;
            return;
        }
        break;
    case 6:
        if (MEM_BU(0x4d7, arg0) != 0) {
            if (S32(frame.call(func_80062CD0, arg0, 1, 1)) != 0) {
                frame.call(func_80064044, arg0);
                frame.call(func_800643DC);
                frame.call(func_80064274, arg0);
                MEM_B(0x4d2, arg0) = 1;
                MEM_W(0x40c, arg0) = 0xBU;
                MEM_B(0x4d7, arg0) = 0U;
                return;
            }
        } else if (S32(frame.call(func_80062CD0, arg0, 1, 0)) != 0) {
            frame.call(func_80063654, arg0);
            MEM_W(0x42c, arg0) = 0;
            var_v0_3 = 0;
            var_v1 = MEM_W(0x42c, arg0);
            do {
                ++var_v0_3;
                temp_t2_2 = var_v1 + 1;
                if (MEM_W(0x420, arg0 + var_v1 * 4) != 0) {
                    MEM_W(0x42c, arg0) = temp_t2_2;
                    var_v1 = temp_t2_2;
                }
            } while (var_v0_3 != 3);
            if (var_v1 >= 3) {
                MEM_W(0x42c, arg0) = 0;
            }
            MEM_W(0x40c, arg0) = 0xBU;
            return;
        }
        break;
    case 10:
        if (S32(frame.call(func_80062CD0, arg0, 1, 1)) != 0) {
            frame.call(func_80064044, arg0);
            frame.call(func_800643DC);
            frame.call(func_80064274, arg0);
            frame.call(func_80064424, arg0);
            MEM_W(0x40c, arg0) = 0xBU;
            frame.call(func_80064DE8, arg0, 0xF);
            MEM_B(0x4d5, arg0) = 0;
            MEM_B(0x4d3, arg0) = 1U;
        }
        break;
    }
}

extern "C" void func_800610CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t4 = 0, temp_v0 = 0, temp_v1 = 0, var_v0 = 0;
    uint32_t temp_t8 = 0;
    temp_t8 = U32(MEM_W(0x40c, arg0));
    MEM_B(0x4db, arg0) = int8_t(arg1 & 0xFF);
    MEM_W(0x410, arg0) = 3;
    switch (temp_t8) {
    case 11:
        if (MEM_BU(0x4d4, arg0) == 0) {
            frame.call(func_80061F5C, arg0);
            frame.call(func_80061E90, arg0);
            return;
        }
    default:
        return;
    case 0:
        if (S32(frame.call(func_80062060, arg0)) != 0) {
            MEM_W(0x418, arg0) = 0;
            if (MEM_W(0x3ec, arg0) != 0) {
                var_v0 = 0;
                if (MEM_W(0x3ec, arg0 + 0 * 4) != 1 && 0 < 4) {
loop_8:;
                    temp_t4 = var_v0 + 1;
                    MEM_W(0x418, arg0) = temp_t4;
                    temp_v1 = MEM_W(0x3ec, arg0 + temp_t4 * 4);
                    var_v0 = temp_t4;
                    if (temp_v1 != 0 && temp_v1 != 1) {
                        if (temp_t4 < 4) {
                            goto loop_8;
                        }
                    }
                }
            }
            temp_v0 = MEM_W(0x418, arg0);
            if (temp_v0 >= 4) {
                frame.call(func_8006F63C, D_800A042C);
                MEM_W(0x40c, arg0) = 0xBU;
                MEM_W(0x418, arg0) = 0;
                frame.call(func_80064DE8, arg0, 2);
            } else if (MEM_W(0x3ec, arg0 + temp_v0 * 4) == 1) {
                MEM_W(0x40c, arg0) = 0xBU;
                frame.call(func_80064DE8, arg0, 4);
                MEM_W(0x40c, arg0) = 3U;
            } else {
                MEM_W(0x40c, arg0) = 3U;
            }
            frame.call(func_8006F63C, D_800A0444, MEM_W(0x418, arg0) + 1);
            return;
        }
        break;
    case 3:
        if (S32(frame.call(func_800622CC, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 2U;
            return;
        }
        break;
    case 2:
        if (S32(frame.call(func_80062420, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 1U;
            return;
        }
        break;
    case 1:
        if (S32(frame.call(func_800625C8, arg0)) != 0) {
            if (MEM_W(0x3fc, arg0 + MEM_W(0x418, arg0) * 4) != 1) {
                MEM_W(0x40c, arg0) = 0xBU;
                frame.call(func_80063654, arg0);
            }
            MEM_W(0x40c, arg0) = 4U;
            return;
        }
        break;
    case 4:
        if (S32(frame.call(func_8006286C, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 6U;
            return;
        }
        break;
    case 6:
        if (S32(frame.call(func_80062CD0, arg0, 1, 0)) != 0) {
            frame.call(func_80063654, arg0);
            MEM_W(0x40c, arg0) = 0xBU;
            return;
        }
        break;
    case 5:
        if (S32(frame.call(func_80062AD8, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 7U;
            return;
        }
        break;
    case 7:
        if (S32(frame.call(func_80062CD0, arg0, 0, 1)) != 0) {
            MEM_W(0x40c, arg0) = 0xBU;
            MEM_B(0x4d6, arg0) = 0;
            MEM_B(0x4d9, arg0) = 0;
            frame.call(func_80064DE8, arg0, 0x12);
            MEM_B(0x4d4, arg0) = 1U;
        }
        break;
    }
}

extern "C" void func_8006135C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t3 = 0, temp_t9 = 0, temp_v1 = 0, temp_v1_2 = 0, var_v0 = 0, var_v0_2 = 0;
    uint32_t temp_t8 = 0;
    temp_t8 = U32(MEM_W(0x40c, arg0));
    MEM_B(0x4db, arg0) = int8_t(arg1 & 0xFF);
    MEM_W(0x410, arg0) = 2;
    switch (temp_t8) {
    case 11:
        if (MEM_BU(0x4d3, arg0) == 0) {
            frame.call(func_80061F5C, arg0);
            frame.call(func_80061E90, arg0);
            return;
        }
    default:
        return;
    case 0:
        if (S32(frame.call(func_80062060, arg0)) != 0) {
            MEM_W(0x40c, arg0) = 1U;
            frame.call(func_8006F63C, D_800A0454, MEM_W(0x418, arg0), 1);
            return;
        }
        break;
    case 1:
        if (S32(frame.call(func_800625C8, arg0)) != 0) {
            MEM_W(0x418, arg0) = 0;
            var_v0 = 0;
            if (MEM_W(0x3fc, arg0 + 0 * 4) != 1) {
loop_8:;
                temp_t3 = var_v0 + 1;
                temp_at = temp_t3 < 4;
                MEM_W(0x418, arg0) = temp_t3;
                var_v0 = temp_t3;
                if (temp_at != 0) {
                    if (MEM_W(0x3fc, arg0 + temp_t3 * 4) != 1) {
                        goto loop_8;
                    }
                }
            }
            if (var_v0 >= 4) {
                MEM_W(0x418, arg0) = 0;
                temp_v1 = MEM_W(0x3ec, arg0 + 0 * 4);
                var_v0_2 = 0;
                if (temp_v1 != 1 && temp_v1 != 0) {
loop_13:;
                    temp_t9 = var_v0_2 + 1;
                    temp_at_2 = temp_t9 < 4;
                    MEM_W(0x418, arg0) = temp_t9;
                    var_v0_2 = temp_t9;
                    if (temp_at_2 != 0) {
                        temp_v1_2 = MEM_W(0x3ec, arg0 + temp_t9 * 4);
                        if (temp_v1_2 != 1) {
                            if (temp_v1_2 != 0) {
                                goto loop_13;
                            }
                        }
                    }
                }
                if (var_v0_2 >= 4) {
                    MEM_W(0x418, arg0) = 0;
                }
                MEM_W(0x40c, arg0) = 0xBU;
                frame.call(func_8006F63C, D_800A0470);
                frame.call(func_80064DE8, arg0, 1);
            }
            MEM_W(0x40c, arg0) = 4U;
            return;
        }
        break;
    case 4:
        if (S32(frame.call(func_8006286C, arg0)) != 0) {
            MEM_W(0x42c, arg0) = 0;
            MEM_W(0x40c, arg0) = 6U;
            return;
        }
        break;
    case 6:
        if (S32(frame.call(func_80062CD0, arg0, 1, 0)) != 0) {
            frame.call(func_80063654, arg0);
            MEM_W(0x42c, arg0) = 0;
            MEM_W(0x40c, arg0) = 0xBU;
            return;
        }
        break;
    case 10:
        if (S32(frame.call(func_80062CD0, arg0, 1, 1)) != 0) {
            frame.call(func_80064D38, arg0);
            MEM_W(0x40c, arg0) = 0xBU;
            frame.call(func_80064DE8, arg0, 0xF);
            MEM_W(0x40c, arg0) = 0xBU;
            MEM_B(0x4d5, arg0) = 0;
            MEM_B(0x4d3, arg0) = 1U;
        }
        break;
    }
}

extern "C" void func_8006157C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0x3ec, arg0 + MEM_W(0x418, arg0) * 4) == 1) {
        MEM_W(0, S32(D_800DF980)) = 9;
        MEM_W(0x14, S32(D_800DF980)) = MEM_W(0x418, arg0);
        frame.call(osSendMesg_recomp, D_800DF940, D_800DF980, 1);
        frame.call(osRecvMesg_recomp, D_800DF958, D_800DF978, 1);
        MEM_W(0x444, arg0) = MEM_W(0, D_800DF984);
        if (MEM_W(0, D_800DF984) != 0) {
            frame.call(func_80064DE8, arg0, 8);
            return;
        }
        frame.call(func_80064DE8, arg0, 0x1B);
        MEM_B(0x4d2, arg0) = 0;
        MEM_W(0x40c, arg0) = 0;
    }
}

extern "C" void func_80061630(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_v0 = 0;
    if (MEM_BU(0x4da, arg0) != 0) {
        MEM_B(0x4da, arg0) = 0U;
        MEM_B(0x4d9, arg0) = 0;
        frame.call(func_80063654, arg0);
        var_v0 = 1;
    }
    ctx->r2 = var_v0;
}

extern "C" void func_8006166C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_a1 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0;
    temp_v1 = arg0 + MEM_W(0x418, arg0) * 4;
    temp_a1 = MEM_W(0x3ec, temp_v1);
    if (temp_a1 == 3 || temp_a1 == 2) {
        ctx->r2 = 0;
        return;
    }
    temp_v0 = MEM_W(0x410, arg0);
    switch (temp_v0) {
    case 1:
        if (MEM_BU(0x4d6, arg0) != 0 || MEM_BU(0x4d4, arg0) != 0) {
            ctx->r2 = 0;
            return;
        }
        if (MEM_BU(0x4da, arg0) == 0 && MEM_W(0x3fc, temp_v1) == 0 && (MEM_W(0x420, arg0 + MEM_W(0x42c, arg0) * 4) == 0 || MEM_BU(0x4d8, arg0) != 0)) {
            frame.call(func_80064DE8, arg0, 0x15);
            MEM_B(0x4da, arg0) = 1U;
            ctx->r2 = 0;
            return;
        }
        if (temp_a1 == 1) {
            ctx->r2 = 0;
            return;
        }
        if (MEM_BU(0x4d2, arg0) != 0) {
            if (MEM_W(0x3fc, temp_v1) == 4) {
                ctx->r2 = 0;
                return;
            }
            if (MEM_BU(0x4d8, arg0) != 0) {
                frame.call(func_800644A0);
                frame.call(func_8006497C);
                frame.call(func_80064800);
                frame.call(func_8006F63C, D_800A0488);
            } else {
                frame.call(func_800649C4, arg0);
            }
            MEM_W(0x40c, arg0) = 5;
            MEM_B(0x4da, arg0) = 0U;
            MEM_B(0x4d6, arg0) = 1U;
            goto block_57;
        }
block_57:;
        default:
            ctx->r2 = 1;
            return;
    case 3:
        if (MEM_BU(0x4d6, arg0) != 0 || MEM_BU(0x4d4, arg0) != 0) {
            ctx->r2 = 0;
            return;
        }
        if (MEM_BU(0x4da, arg0) == 0 && MEM_W(0x3fc, temp_v1) == 1) {
            frame.call(func_80064DE8, arg0, 0x15);
            MEM_B(0x4da, arg0) = 1U;
            ctx->r2 = 0;
            return;
        }
        if (temp_a1 == 1) {
            ctx->r2 = 0;
            return;
        }
        if (MEM_BU(0x4d2, arg0) != 0) {
            frame.call(func_8006F63C, D_800A0498, temp_a1, 1, 3);
            if (MEM_W(0x3fc, arg0 + MEM_W(0x418, arg0) * 4) == 4) {
                ctx->r2 = 0;
                return;
            }
            frame.call(func_80064DE8, arg0, 0x17);
            frame.call(func_80064C20, arg0);
            MEM_W(0x40c, arg0) = 5;
            MEM_B(0x4da, arg0) = 0U;
            MEM_B(0x4d6, arg0) = 1U;
            goto block_57;
        }
        goto block_57;
    case 0:
        if (MEM_BU(0x4d5, arg0) != 0 || MEM_BU(0x4d3, arg0) != 0) {
            ctx->r2 = 0;
            return;
        }
        if (MEM_W(0x3fc, temp_v1) != 0) {
            ctx->r2 = 0;
            return;
        }
        if (MEM_BU(0x4d2, arg0) != 0) {
            MEM_W(0x40c, arg0) = 0xA;
            MEM_B(0x4d5, arg0) = 1U;
        }
        goto block_57;
    case 2:
        temp_v0_2 = MEM_BU(0x4db, arg0);
        if (temp_v0_2 == 0 && MEM_W(0, D_800DFA64) == 5) {
            frame.call(func_80044504, 6, 0x3F, 0x4000, 0x20000);
            ctx->r2 = 0;
            return;
        }
        if (temp_v0_2 != 0 && MEM_W(0, D_800DFA64) != 5) {
            frame.call(func_80044504, 6, 0x3F, 0x4000, 0x20000);
            ctx->r2 = 0;
            return;
        }
        frame.call(func_8006F63C, D_800A04A8, MEM_BU(0x4d3, arg0), 1, 3);
        frame.call(func_8006F63C, D_800A04BC, MEM_W(0x418, arg0));
        if (MEM_BU(0x4d5, arg0) != 0 || MEM_BU(0x4d3, arg0) != 0) {
            ctx->r2 = 0;
            return;
        }
        if (MEM_W(0x3fc, arg0 + MEM_W(0x418, arg0) * 4) != 1) {
            ctx->r2 = 0;
            return;
        }
        if (MEM_BU(0x4d2, arg0) != 0) {
            frame.call(func_80064DE8, arg0, 0x18);
            MEM_W(0x40c, arg0) = 0xA;
            MEM_B(0x4d5, arg0) = 1U;
        }
        goto block_57;
    }
}

extern "C" void func_80061A0C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_a1 = 0, temp_hi = 0, temp_t2 = 0, temp_t6 = 0, temp_t8 = 0, temp_v0 = 0, var_s0 = 0, var_s1 = 0, var_v0 = 0;
    temp_v0 = MEM_W(0x42c, arg0);
    temp_a1 = MEM_W(0x410, arg0);
    var_s0 = 0;
    temp_t6 = temp_v0 + 2;
    temp_t8 = temp_t6 % 3;
    MEM_W(0x42c, arg0) = temp_t6;
    MEM_W(0x42c, arg0) = temp_t8;
    var_v0 = temp_t8;
    if (temp_a1 == 0 && MEM_W(0x420, arg0 + temp_t8 * 4) != 0 && temp_v0 != temp_t8) {
loop_3:;
        temp_t2 = var_v0 + 2;
        temp_hi = temp_t2 % 3;
        MEM_W(0x42c, arg0) = temp_t2;
        MEM_W(0x42c, arg0) = temp_hi;
        if (temp_a1 == 0) {
            var_v0 = temp_hi;
            if (MEM_W(0x420, arg0 + temp_hi * 4) != 0) {
                if (temp_v0 != temp_hi) {
                    goto loop_3;
                }
            }
        }
    }
    var_s1 = arg0;
    do {
        frame.call(func_80050FC4, var_s1, 0x8F, 0xB2, 0xCC);
        var_s0 += 0x38;
        var_s1 += 0x38;
    } while (var_s0 != 0x2A0);
}

extern "C" void func_80061B30(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_a1 = 0, temp_hi = 0, temp_t4 = 0, temp_t7 = 0, temp_t9 = 0, temp_v0 = 0, var_s0 = 0, var_s1 = 0, var_v0 = 0;
    temp_v0 = MEM_W(0x42c, arg0);
    temp_a1 = MEM_W(0x410, arg0);
    var_s0 = 0;
    temp_t7 = temp_v0 + 1;
    temp_t9 = temp_t7 % 3;
    MEM_W(0x42c, arg0) = temp_v0;
    MEM_W(0x42c, arg0) = temp_t7;
    MEM_W(0x42c, arg0) = temp_t9;
    var_v0 = temp_t9;
    if (temp_a1 == 0 && MEM_W(0x420, arg0 + temp_t9 * 4) != 0 && temp_v0 != temp_t9) {
loop_3:;
        temp_t4 = var_v0 + 1;
        temp_hi = temp_t4 % 3;
        MEM_W(0x42c, arg0) = var_v0;
        MEM_W(0x42c, arg0) = temp_t4;
        MEM_W(0x42c, arg0) = temp_hi;
        if (temp_a1 == 0) {
            var_v0 = temp_hi;
            if (MEM_W(0x420, arg0 + temp_hi * 4) != 0) {
                if (temp_v0 != temp_hi) {
                    goto loop_3;
                }
            }
        }
    }
    var_s1 = arg0;
    do {
        frame.call(func_80050FC4, var_s1, 0x8F, 0xB2, 0xCC);
        var_s0 += 0x38;
        var_s1 += 0x38;
    } while (var_s0 != 0x2A0);
}

extern "C" void func_80061C64(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_t1 = 0, temp_t3 = 0, temp_t5 = 0, temp_t9 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_v1_3 = 0, var_v0 = 0, var_a1 = 0;
    if (MEM_BU(0x4d3, arg0) == 0 && ((temp_v0 = MEM_W(0x418, arg0), temp_v1 = MEM_W(0x3ec, arg0 + temp_v0 * 4), temp_t9 = temp_v0 + 3, temp_v1 == 0) || temp_v1 == 1)) {
        MEM_W(0x418, arg0) = temp_t9;
        temp_t1 = temp_t9 % 4;
        MEM_W(0x418, arg0) = temp_t1;
        var_a1 = arg0 + temp_t1 * 4;
        temp_v1_2 = MEM_W(0x3ec, var_a1);
        var_v0 = temp_t1;
        if (temp_v1_2 != 0 && temp_v1_2 != 1) {
loop_5:;
            temp_t3 = var_v0 + 3;
            MEM_W(0x418, arg0) = temp_t3;
            temp_t5 = temp_t3 % 4;
            var_a1 = arg0 + temp_t5 * 4;
            MEM_W(0x418, arg0) = temp_t5;
            temp_v1_3 = MEM_W(0x3ec, var_a1);
            var_v0 = temp_t5;
            if (temp_v1_3 != 0) {
                if (temp_v1_3 != 1) {
                    goto loop_5;
                }
            }
        }
        if (temp_v0 != var_v0) {
            MEM_B(0x4d9, arg0) = 0;
            temp_v0_2 = MEM_W(0x3fc, var_a1);
            if (temp_v0_2 == 0 || temp_v0_2 == 1) {
                MEM_W(0x40c, arg0) = 4;
                MEM_B(0x4d2, arg0) = 0;
                return;
            }
            frame.call(func_80063654, arg0);
        }
    }
}

extern "C" void func_80061D68(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_t1 = 0, temp_t3 = 0, temp_t5 = 0, temp_t9 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_v1_3 = 0, var_v0 = 0, var_a1 = 0;
    if (MEM_BU(0x4d3, arg0) == 0 && ((temp_v0 = MEM_W(0x418, arg0), temp_v1 = MEM_W(0x3ec, arg0 + temp_v0 * 4), temp_t9 = temp_v0 + 1, temp_v1 == 0) || temp_v1 == 1)) {
        MEM_W(0x418, arg0) = temp_t9;
        temp_t1 = temp_t9 % 4;
        MEM_W(0x418, arg0) = temp_t1;
        var_a1 = arg0 + temp_t1 * 4;
        temp_v1_2 = MEM_W(0x3ec, var_a1);
        var_v0 = temp_t1;
        if (temp_v1_2 != 0 && temp_v1_2 != 1) {
loop_5:;
            temp_t3 = var_v0 + 1;
            MEM_W(0x418, arg0) = temp_t3;
            temp_t5 = temp_t3 % 4;
            var_a1 = arg0 + temp_t5 * 4;
            MEM_W(0x418, arg0) = temp_t5;
            temp_v1_3 = MEM_W(0x3ec, var_a1);
            var_v0 = temp_t5;
            if (temp_v1_3 != 0) {
                if (temp_v1_3 != 1) {
                    goto loop_5;
                }
            }
        }
        if (temp_v0 != var_v0) {
            MEM_B(0x4d9, arg0) = 0;
            temp_v0_2 = MEM_W(0x3fc, var_a1);
            if (temp_v0_2 == 0 || temp_v0_2 == 1) {
                MEM_W(0x40c, arg0) = 4;
                MEM_B(0x4d2, arg0) = 0;
                return;
            }
            frame.call(func_80063654, arg0);
        }
    }
}

extern "C" void func_80061E6C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8006302C, arg0);
}

extern "C" void func_80061E90(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0x0, ctx->r29) = ctx->r4;
    const Frame frame(rdram, ctx, 0x10);
    int32_t var_v1 = S32(D_800B7400);
    int32_t var_a1 = S32(frame.local(0xC));
    do {
        if (MEM_W(0x28, var_v1) != 0) {
            MEM_B(0, var_a1) = 0;
        } else {
            MEM_B(0, var_a1) = 1;
        }
        var_a1 += 1;
        var_v1 += 0x7C;
    } while (U32(var_a1) < U32(S32(frame.local(0x10))));
    if (MEM_BU(0x44c, MEM_W(0, frame.local(0x10))) != MEM_BU(0, frame.local(0xC))) {
        MEM_B(0x44c, MEM_W(0, frame.local(0x10))) = MEM_BU(0, frame.local(0xC));
        MEM_B(0x4d1, MEM_W(0, frame.local(0x10))) = 0;
        MEM_W(0x414, MEM_W(0, frame.local(0x10))) = 0;
        MEM_W(0x40c, MEM_W(0, frame.local(0x10))) = 0;
    }
    if (MEM_BU(0x44d, MEM_W(0, frame.local(0x10))) != MEM_BU(0, frame.local(0xD))) {
        MEM_B(0x44d, MEM_W(0, frame.local(0x10))) = MEM_BU(0, frame.local(0xD));
        MEM_W(0x40c, MEM_W(0, frame.local(0x10))) = 0;
        MEM_W(0x414, MEM_W(0, frame.local(0x10))) = 0;
        MEM_B(0x4d1, MEM_W(0, frame.local(0x10))) = 0;
    }
    if (MEM_BU(0x44e, MEM_W(0, frame.local(0x10))) != MEM_BU(0, frame.local(0xE))) {
        MEM_B(0x44e, MEM_W(0, frame.local(0x10))) = MEM_BU(0, frame.local(0xE));
        MEM_W(0x40c, MEM_W(0, frame.local(0x10))) = 0;
        MEM_W(0x414, MEM_W(0, frame.local(0x10))) = 0;
        MEM_B(0x4d1, MEM_W(0, frame.local(0x10))) = 0;
    }
    if (MEM_BU(0x44f, MEM_W(0, frame.local(0x10))) != MEM_BU(0, frame.local(0xF))) {
        MEM_B(0x44f, MEM_W(0, frame.local(0x10))) = MEM_BU(0, frame.local(0xF));
        MEM_W(0x40c, MEM_W(0, frame.local(0x10))) = 0;
        MEM_W(0x414, MEM_W(0, frame.local(0x10))) = 0;
        MEM_B(0x4d1, MEM_W(0, frame.local(0x10))) = 0;
    }
}

extern "C" void func_80061F5C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_t0 = 0;
    int32_t var_v1 = S32(D_800AAAD0);
    int32_t var_v0 = 0;
    do {
        if (MEM_BU(2, var_v1) & 1) {
            var_t0 = (var_t0 | (1 << var_v0)) & 0xFF;
        }
        ++var_v0;
        var_v1 += 4;
    } while (var_v0 < 4);
    const int32_t temp_a3 = var_t0;
    if (var_t0 == 0 && MEM_BU(0x4d0, arg0) == 0) {
        const int32_t sp18 = temp_a3;
        const uint8_t sp27 = uint8_t(var_t0);
        frame.call(func_80064DE8, arg0, 2);
    }
    const int32_t temp_a2 = MEM_BU(0x4d0, arg0);
    int32_t var_v0_2 = 0;
    if (temp_a2 == temp_a3) {
        MEM_B(0x4d1, arg0) = 0;
    } else {
        do {
            if ((temp_a2 ^ temp_a3) & 0xFF & (1 << var_v0_2)) {
                MEM_B(0x448, arg0 + var_v0_2) = 0;
                const int32_t temp_v1 = arg0 + var_v0_2 * 4;
                MEM_W(0x3ec, temp_v1) = 3;
                MEM_W(0x3fc, temp_v1) = 5;
                MEM_B(0x4d2, arg0) = 0;
            }
            ++var_v0_2;
        } while (var_v0_2 < 4);
        MEM_B(0x4d0, arg0) = uint8_t(var_t0);
        MEM_B(0x4d1, arg0) = 0;
        MEM_W(0x40c, arg0) = 0;
    }
}

extern "C" void func_80062060(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_v1 = 0, var_v1 = 0;
    uint32_t temp_t9 = 0;
    MEM_W(0, D_80092EB8) = 1;
    var_v1 = MEM_W(0x414, arg0);
    if (var_v1 < 4) {
        if (MEM_BU(0x4d0, arg0) & (1 << var_v1)) {
            if (MEM_BU(0x4d1, arg0) == 0) {
                MEM_W(0, S32(D_800DF980)) = 0;
                MEM_W(0x14, S32(D_800DF980)) = MEM_W(0x414, arg0);
                frame.call(osSendMesg_recomp, D_800DF940, D_800DF980, 1);
                MEM_B(0x4d1, arg0) = 1U;
            }
            if (S32(frame.call(osRecvMesg_recomp, D_800DF958, D_800DF978, 0)) != 0) {
                ctx->r2 = 0;
                return;
            }
            MEM_W(0x444, arg0) = U32(MEM_W(4, S32(D_800DF980)));
            MEM_W(0x3fc, arg0 + MEM_W(0x414, arg0) * 4) = 5;
            temp_t9 = U32(MEM_W(0x444, arg0));
            switch (temp_t9) {
            case 3:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 11:
                break;
            case 0:
                frame.call(func_8006F63C, D_800A04D0, MEM_W(0x414, arg0) + 1);
                temp_v1 = MEM_W(0x414, arg0);
                frame.call(func_80019EC4, arg0 + (temp_v1 << 5) + 0x450, temp_v1 * 0x68 + 0xC + S32(D_800AAC98), 0x20);
                MEM_B(0x448, arg0 + MEM_W(0x414, arg0)) = 1;
                MEM_W(0x3ec, arg0 + MEM_W(0x414, arg0) * 4) = 0;
                break;
            case 1:
                frame.call(func_8006F63C, D_800A04F0, MEM_W(0x414, arg0) + 1);
                break;
            case 2:
                break;
            case 4:
                break;
            case 10:
                MEM_W(0, S32(D_800DF980)) = 8;
                MEM_W(0x14, S32(D_800DF980)) = MEM_W(0x414, arg0);
                frame.call(osSendMesg_recomp, D_800DF940, D_800DF980, 1);
                frame.call(osRecvMesg_recomp, D_800DF958, D_800DF978, 1);
                if (MEM_W(0, D_800DF984) == 0) {
                    MEM_W(0x3ec, arg0 + MEM_W(0x414, arg0) * 4) = 2;
                    frame.call(func_8006F63C, D_800A050C, MEM_W(0x414, arg0));
                } else {
                    MEM_W(0x3ec, arg0 + MEM_W(0x414, arg0) * 4) = 1;
                    frame.call(func_8006F63C, D_800A0524, MEM_W(0x414, arg0));
                }
                break;
            }
            var_v1 = MEM_W(0x414, arg0);
            goto block_16;
        }
block_16:;
        MEM_W(0x414, arg0) = var_v1 + 1;
        MEM_B(0x4d1, arg0) = 0U;
        ctx->r2 = 0;
        return;
    }
    MEM_B(0x4d9, arg0) = 0;
    MEM_W(0x414, arg0) = 0;
    MEM_B(0x4d1, arg0) = 0U;
    MEM_W(0, D_80092EB8) = 0;
    ctx->r2 = 1;
}

extern "C" void func_800622CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp24 = 0, sp20 = 0, var_v1 = 0;
    MEM_W(0, D_80092EB8) = 1;
    var_v1 = MEM_W(0x414, arg0);
    if (var_v1 < 4) {
        if (MEM_W(0x3ec, arg0 + var_v1 * 4) == 0) {
            sp24 = 0;
            sp20 = 0;
            if (MEM_BU(0x4d1, arg0) == 0) {
                MEM_W(0, S32(D_800DF980)) = 3;
                MEM_W(0x18, S32(D_800DF980)) = 0;
                MEM_W(0x1c, S32(D_800DF980)) = 0;
                MEM_W(0x3c, S32(D_800DF980)) = S32(D_800DF958);
                MEM_W(0x14, S32(D_800DF980)) = MEM_W(0x414, arg0);
                frame.call(osSendMesg_recomp, D_800DF940, D_800DF980, 1);
                MEM_B(0x4d1, arg0) = 1U;
            }
            if (S32(frame.call(osRecvMesg_recomp, D_800DF958, D_800DF978, 0)) != 0) {
                ctx->r2 = 0;
                return;
            }
            if (MEM_W(4, S32(D_800DF980)) == 0) {
                sp24 = MEM_W(0x18, S32(D_800DF980));
                sp20 = MEM_W(0x1c, S32(D_800DF980));
                frame.call(func_8006F63C, D_800A053C, MEM_W(0x414, arg0) + 1, MEM_W(0x18, S32(D_800DF980)) - MEM_W(0x1c, S32(D_800DF980)), D_800DF980);
            }
            if (sp24 == sp20) {
                MEM_W(0x3fc, arg0 + MEM_W(0x414, arg0) * 4) = 4;
            }
            var_v1 = MEM_W(0x414, arg0);
            goto block_11;
        }
block_11:;
        MEM_W(0x414, arg0) = var_v1 + 1;
        MEM_B(0x4d1, arg0) = 0U;
        ctx->r2 = 0;
        return;
    }
    MEM_B(0x4d1, arg0) = 0U;
    MEM_W(0x414, arg0) = 0;
    MEM_W(0, D_80092EB8) = 0;
    ctx->r2 = 1;
}

extern "C" void func_80062420(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp24 = 0, var_v0 = 0, var_v1 = 0;
    MEM_W(0, D_80092EB8) = 1;
    var_v1 = MEM_W(0x414, arg0);
    if (var_v1 < 4) {
        if (MEM_W(0x3ec, arg0 + var_v1 * 4) == 0) {
            sp24 = 0;
            if (MEM_BU(0x4d1, arg0) == 0) {
                MEM_W(0, S32(D_800DF980)) = 2;
                MEM_W(0x18, S32(D_800DF980)) = 0;
                MEM_W(0x3c, S32(D_800DF980)) = S32(D_800DF958);
                MEM_W(0x14, S32(D_800DF980)) = MEM_W(0x414, arg0);
                frame.call(osSendMesg_recomp, D_800DF940, D_800DF980, 1);
                MEM_B(0x4d1, arg0) = 1U;
            }
            if (S32(frame.call(osRecvMesg_recomp, D_800DF958, D_800DF978, 0)) != 0) {
                ctx->r2 = 0;
                return;
            }
            if (MEM_W(4, S32(D_800DF980)) == 0) {
                sp24 = MEM_W(0x18, S32(D_800DF980)) >> 8;
            }
            frame.call(func_8006F63C, D_800A0560, MEM_W(0x414, arg0) + 1, sp24, D_800DF980);
            var_v0 = MEM_W(0x410, arg0);
            if (var_v0 == 1 && sp24 < 0xB) {
                MEM_W(0x3fc, arg0 + MEM_W(0x414, arg0) * 4) = 4;
                var_v0 = MEM_W(0x410, arg0);
            }
            if (var_v0 == 3 && sp24 < 0x6E) {
                MEM_W(0x3fc, arg0 + MEM_W(0x414, arg0) * 4) = 4;
            }
            var_v1 = MEM_W(0x414, arg0);
            if (MEM_W(0x3fc, arg0 + var_v1 * 4) == 4) {
                frame.call(func_8006F63C, D_800A0584, var_v1 + 1);
                var_v1 = MEM_W(0x414, arg0);
            }
            goto block_16;
        }
block_16:;
        MEM_W(0x414, arg0) = var_v1 + 1;
        MEM_B(0x4d1, arg0) = 0U;
        ctx->r2 = 0;
        return;
    }
    MEM_B(0x4d1, arg0) = 0U;
    MEM_W(0x414, arg0) = 0;
    MEM_W(0, D_80092EB8) = 0;
    ctx->r2 = 1;
}

extern "C" void func_800625C8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_v0 = 0, temp_v0_2 = 0, var_v1 = 0, temp_v0_3 = 0;
    MEM_W(0, D_80092EB8) = 1;
    var_v1 = MEM_W(0x414, arg0);
    if (var_v1 < 4) {
        if (MEM_W(0x3ec, arg0 + var_v1 * 4) == 0) {
            if (MEM_BU(0x4d1, arg0) == 0) {
                MEM_W(0, S32(D_800DF980)) = 1;
                MEM_H(0x10, S32(D_800DF980)) = 0x3544;
                MEM_W(0xc, S32(D_800DF980)) = 0x4E574F45;
                MEM_W(0x14, S32(D_800DF980)) = MEM_W(0x414, arg0);
                frame.call(func_8006F63C, D_800A05A0, MEM_W(0x18, S32(D_800DF980)));
                frame.call(func_8006F63C, D_800A05A8, MEM_W(0x1c, S32(D_800DF980)));
                temp_v0 = MEM_W(0x410, arg0);
                switch (temp_v0) {
                case 0:
                case 1:
                    MEM_W(0x28, S32(D_800DF980)) = S32(D_80099A74);
                    break;
                case 2:
                case 3:
                    MEM_W(0x28, S32(D_800DF980)) = S32(D_80099A64);
                    break;
                }
                MEM_W(0x2c, S32(D_800DF980)) = S32(D_80099A84);
                MEM_W(8, S32(D_800DF980)) = 0;
                MEM_W(0x3c, S32(D_800DF980)) = S32(D_800DF958);
                frame.call(osSendMesg_recomp, D_800DF940, D_800DF980, 1);
                MEM_B(0x4d1, arg0) = 1U;
            }
            if (S32(frame.call(osRecvMesg_recomp, D_800DF958, D_800DF978, 0)) != 0) {
                ctx->r2 = 0;
                return;
            }
            switch (MEM_W(4, S32(D_800DF980))) {
            case 0:
                frame.call(func_8006F63C, D_800A05B0, MEM_W(0x414, arg0) + 1, MEM_W(8, S32(D_800DF980)), arg0);
                temp_v0_2 = MEM_W(0x410, arg0);
                switch (temp_v0_2) {
                case 0:
                case 1:
                    MEM_W(0x3fc, arg0 + MEM_W(0x414, arg0) * 4) = 0;
                    break;
                case 2:
                case 3:
                    MEM_W(0x3fc, arg0 + MEM_W(0x414, arg0) * 4) = 1;
                    break;
                }
                MEM_W(0x434, arg0 + MEM_W(0x414, arg0) * 4) = MEM_W(8, S32(D_800DF980));
            default:
block_30:;
                var_v1 = MEM_W(0x414, arg0);
                break;
            case 1:
                goto block_30;
            case 3:
                goto block_30;
            case 5:
                var_v1 = MEM_W(0x414, arg0);
                temp_v0_3 = arg0 + var_v1 * 4;
                if (MEM_W(0x3fc, temp_v0_3) != 4) {
                    MEM_W(0x3fc, temp_v0_3) = 3;
                    frame.call(func_8006F63C, D_800A05D0, MEM_W(0x414, arg0) + 1);
                    goto block_30;
                }
                break;
            }
            goto block_31;
        }
block_31:;
        MEM_W(0x414, arg0) = var_v1 + 1;
        MEM_B(0x4d1, arg0) = 0U;
        ctx->r2 = 0;
        return;
    }
    MEM_B(0x4d1, arg0) = 0U;
    MEM_W(0x414, arg0) = 0;
    MEM_W(0, D_80092EB8) = 0;
    ctx->r2 = 1;
}

extern "C" void func_8006286C(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0x0, ctx->r29) = ctx->r4;
    const Frame frame(rdram, ctx, 0x58);
    int32_t var_s1 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0, var_s3 = 0, temp_s0 = 0, var_s0 = 0, var_s0_2 = 0, var_s2 = 0;
    temp_v0 = MEM_W(0x418, MEM_W(0, frame.local(0x58)));
    if (temp_v0 >= 4 || (temp_v1 = MEM_W(0x3fc, MEM_W(0, frame.local(0x58)) + temp_v0 * 4), temp_v1 != 0) && temp_v1 != 1) {
        MEM_B(0x4d1, MEM_W(0, frame.local(0x58))) = 0U;
        MEM_W(0, D_80092EB8) = 0;
        goto block_24;
    }
    if (MEM_BU(0x4d1, MEM_W(0, frame.local(0x58))) == 0) {
        MEM_W(0x38, S32(D_800DF980)) = S32(D_800DF9C0);
        MEM_W(0x14, S32(D_800DF980)) = MEM_W(0x418, MEM_W(0, frame.local(0x58)));
        MEM_W(0, S32(D_800DF980)) = 4;
        MEM_W(8, S32(D_800DF980)) = MEM_W(0x434, MEM_W(0, frame.local(0x58)) + MEM_W(0x418, MEM_W(0, frame.local(0x58))) * 4);
        frame.call(osSendMesg_recomp, D_800DF940, D_800DF980, 1);
        MEM_B(0x4d1, MEM_W(0, frame.local(0x58))) = 1U;
        frame.call(func_8006F63C, D_800A05E8, MEM_W(8, S32(D_800DF980)), MEM_W(0x418, MEM_W(0, frame.local(0x58))) + 1);
    }
    if (S32(frame.call(osRecvMesg_recomp, D_800DF958, D_800DF978, 0)) != 0) {
        MEM_W(0, D_80092EB8) = 1;
        ctx->r2 = 0;
        return;
    }
    switch (U32(MEM_W(4, S32(D_800DF980)))) {
    case 0:
        var_s3 = 0;
        if (MEM_BU(0, D_800DF9CE) != 0) {
            var_s1 = S32(D_800DF9C0);
            var_s2 = MEM_BU(0xe, S32(D_800DF9C0));
            var_s0 = S32(frame.local(0x44));
            do {
                temp_v0_2 = frame.call(func_80064FBC, MEM_W(0, frame.local(0x58)), var_s2 & 0xFF);
                var_s2 = MEM_BU(0xf, var_s1);
                MEM_B(0, var_s0) = int8_t(temp_v0_2);
                ++var_s3;
                var_s1 += 1;
                var_s0 += 1;
            } while (var_s2 != 0);
        }
        temp_s0 = S32(S32(frame.local(0x44)) + var_s3 * 1);
        MEM_B(0, temp_s0) = 0x20;
        var_s0_2 = temp_s0 + 1;
        if (MEM_BU(0, D_800DF9CA) != 0) {
            MEM_B(1, temp_s0) = frame.call(func_80064FBC, MEM_W(0, frame.local(0x58)), MEM_BU(0, D_800DF9CA));
            var_s0_2 += 1;
        }
        if (U32(var_s0_2) < U32(S32(frame.local(0x58)))) {
            do {
                var_s0_2 += 1;
                MEM_B(-1, var_s0_2) = 0;
            } while (U32(var_s0_2) < U32(S32(frame.local(0x58))));
        }
        frame.call(func_8006F63C, D_800A0614, S32(frame.local(0x44)));
block_23:;
        MEM_W(0, D_80092EB8) = 0;
        MEM_B(0x4d1, MEM_W(0, frame.local(0x58))) = 0U;
block_24:;
        ctx->r2 = 1;
        return;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        frame.call(func_8006F63C, D_800A0624);
        if (MEM_W(0x430, MEM_W(0, frame.local(0x58))) < 2) {
            MEM_W(0x40c, MEM_W(0, frame.local(0x58))) = 0;
            MEM_W(0, D_80092EB8) = 0;
            MEM_B(0x4d1, MEM_W(0, frame.local(0x58))) = 0U;
            ++MEM_W(0x430, MEM_W(0, frame.local(0x58)));
            ctx->r2 = 0;
            return;
        }
        MEM_B(0x4d3, MEM_W(0, frame.local(0x58))) = 1;
        goto block_23;
    default:
        MEM_B(0x4d3, MEM_W(0, frame.local(0x58))) = 1;
        frame.call(func_8006F63C, D_800A064C);
        goto block_23;
    }
}

extern "C" void func_80062AD8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0, var_v0 = 0;
    MEM_W(0, D_80092EB8) = 1;
    temp_v0 = MEM_W(0x418, arg0);
    if (temp_v0 >= 4) {
        MEM_W(0, D_80092EB8) = 0;
        MEM_B(0x4d1, arg0) = 0U;
        goto block_22;
    }
    temp_v1 = MEM_W(0x3fc, arg0 + temp_v0 * 4);
    if (temp_v1 == 0 || temp_v1 == 1) {
        MEM_W(0, D_80092EB8) = 0;
        MEM_B(0x4d1, arg0) = 0U;
        ctx->r2 = 1;
        return;
    }
    if (MEM_BU(0x4d1, arg0) == 0) {
        MEM_W(0, S32(D_800DF980)) = 5;
        MEM_H(0x10, S32(D_800DF980)) = 0x3544;
        MEM_W(0xc, S32(D_800DF980)) = 0x4E574F45;
        MEM_W(0x14, S32(D_800DF980)) = MEM_W(0x418, arg0);
        temp_v0_2 = MEM_W(0x410, arg0);
        switch (temp_v0_2) {
        case 1:
            MEM_W(0x28, S32(D_800DF980)) = S32(D_80099A74);
            MEM_W(0x2c, S32(D_800DF980)) = S32(D_80099A84);
            MEM_W(0x20, S32(D_800DF980)) = 0xB00;
            break;
        case 3:
            MEM_W(0x28, S32(D_800DF980)) = S32(D_80099A64);
            MEM_W(0x2c, S32(D_800DF980)) = S32(D_80099A84);
            MEM_W(0x20, S32(D_800DF980)) = 0x7000;
            break;
        }
        MEM_W(8, S32(D_800DF980)) = 0;
        frame.call(osSendMesg_recomp, D_800DF940, D_800DF980, 1);
        MEM_B(0x4d1, arg0) = 1U;
        frame.call(func_8006F63C, D_800A0664);
    }
    if (S32(frame.call(osRecvMesg_recomp, D_800DF958, D_800DF978, 0)) != 0) {
        ctx->r2 = 0;
        return;
    }
    switch (U32(MEM_W(4, S32(D_800DF980)))) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        break;
    case 0:
        MEM_W(0x434, arg0 + MEM_W(0x418, arg0) * 4) = MEM_W(8, S32(D_800DF980));
        var_v0 = MEM_W(0x410, arg0);
        if (var_v0 == 1) {
            MEM_W(0x3fc, arg0 + MEM_W(0x418, arg0) * 4) = 0;
            var_v0 = MEM_W(0x410, arg0);
        }
        if (var_v0 == 3) {
            MEM_W(0x3fc, arg0 + MEM_W(0x418, arg0) * 4) = 1;
        }
        frame.call(func_8006F63C, D_800A0678);
        break;
    }
    MEM_B(0x4d1, arg0) = 0U;
    MEM_W(0, D_80092EB8) = 0;
block_22:;
    ctx->r2 = 1;
}

extern "C" void func_80062CD0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_a1 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0;
    temp_v0 = MEM_W(0x418, arg0);
    if (temp_v0 >= 4) {
        MEM_B(0x4d1, arg0) = 0U;
        MEM_W(0, D_80092EB8) = 0;
        goto block_38;
    }
    temp_v1 = MEM_W(0x3fc, arg0 + temp_v0 * 4);
    if (temp_v1 != 0 && temp_v1 != 1) {
        MEM_B(0x4d1, arg0) = 0U;
        MEM_W(0, D_80092EB8) = 0;
        ctx->r2 = 1;
        return;
    }
    if (MEM_BU(0x4d1, arg0) == 0) {
        MEM_W(0, S32(D_800DF980)) = 6;
        MEM_W(0x14, S32(D_800DF980)) = MEM_W(0x418, arg0);
        temp_a1 = MEM_W(0x434, arg0 + MEM_W(0x418, arg0) * 4);
        MEM_W(8, S32(D_800DF980)) = temp_a1;
        frame.call(func_8006F63C, D_800A069C, temp_a1);
        if (uint8_t(arg1) != 0) {
            MEM_W(0x18, S32(D_800DF980)) = 0;
            frame.call(func_8006F63C, D_800A06B0, MEM_W(0x418, arg0));
        } else {
            MEM_W(0x18, S32(D_800DF980)) = 1;
            frame.call(func_8006F63C, D_800A06D0, MEM_W(0x418, arg0));
        }
        temp_v0_2 = MEM_W(0x410, arg0);
        switch (temp_v0_2) {
        case 1:
            if (uint8_t(arg1) != 0) {
                frame.call(func_8006F63C, D_800A06F0);
                MEM_W(0x1c, S32(D_800DF980)) = 0;
                MEM_W(0x20, S32(D_800DF980)) = 0xC0;
            } else {
                frame.call(func_8006F63C, D_800A070C);
                MEM_W(0x1c, S32(D_800DF980)) = 0;
                MEM_W(0x20, S32(D_800DF980)) = 0xB00;
            }
            break;
        case 0:
            if (uint8_t(arg2) != 0) {
                frame.call(func_8006F63C, D_800A0718);
                MEM_W(0x1c, S32(D_800DF980)) = 0;
                MEM_W(0x20, S32(D_800DF980)) = 0xB00;
            } else {
                frame.call(func_8006F63C, D_800A0724);
                MEM_W(0x1c, S32(D_800DF980)) = 0;
                MEM_W(0x20, S32(D_800DF980)) = 0xC0;
            }
            break;
        case 2:
        case 3:
            if (uint8_t(arg2) != 0) {
                frame.call(func_8006F63C, D_800A0740);
                MEM_W(0x1c, S32(D_800DF980)) = 0;
                MEM_W(0x20, S32(D_800DF980)) = 0x7000;
            } else {
                frame.call(func_8006F63C, D_800A0764);
                MEM_W(0x1c, S32(D_800DF980)) = 0;
                MEM_W(0x20, S32(D_800DF980)) = 0xA0;
            }
            break;
        }
        MEM_W(0x3c, S32(D_800DF980)) = S32(D_800DF958);
        frame.call(osSendMesg_recomp, D_800DF940, D_800DF980, 1);
        MEM_B(0x4d1, arg0) = 1U;
    }
    if (S32(frame.call(osRecvMesg_recomp, D_800DF958, D_800DF978, 0)) != 0) {
        MEM_W(0, D_80092EB8) = 1;
        ctx->r2 = 0;
        return;
    }
    switch (U32(MEM_W(4, S32(D_800DF980)))) {
    case 0:
        if (uint8_t(arg1) != 0) {
            frame.call(func_8006F63C, D_800A078C);
            frame.call(func_8006F63C, D_800A07A0, MEM_W(0x34, S32(D_800DF980)));
        } else {
            frame.call(func_8006F63C, D_800A07A4);
            frame.call(func_8006F63C, D_800A07B8, MEM_W(0x34, S32(D_800DF980)));
        }
        break;
    case 1:
        MEM_B(0x4d3, arg0) = 1;
        frame.call(func_8006F63C, D_800A07BC);
        break;
    case 2:
        MEM_B(0x4d3, arg0) = 1;
        frame.call(func_8006F63C, D_800A07D8);
        break;
    case 4:
        MEM_B(0x4d3, arg0) = 1;
        frame.call(func_8006F63C, D_800A07F4);
        break;
    case 3:
        MEM_B(0x4d3, arg0) = 1;
        frame.call(func_8006F63C, D_800A0810);
        break;
    case 5:
        MEM_B(0x4d3, arg0) = 1;
        frame.call(func_8006F63C, D_800A082C);
        break;
    case 6:
        MEM_B(0x4d3, arg0) = 1;
        frame.call(func_8006F63C, D_800A0848);
        break;
    }
    MEM_B(0x4d1, arg0) = 0U;
    MEM_W(0, D_80092EB8) = 0;
block_38:;
    ctx->r2 = 1;
}

extern "C" void func_8006302C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    int32_t temp_s0_2 = 0, temp_s0_3 = 0, temp_s0_4 = 0, temp_s1 = 0, temp_s3 = 0, temp_s4 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v1 = 0, var_s0 = 0, var_s1 = 0, var_s3 = 0, var_s3_2 = 0, var_s4 = 0, var_s4_2 = 0, var_s5 = 0, var_s6 = 0, var_v0 = 0, temp_s0 = 0;
    if (MEM_BU(0x4d4, arg0) == 0) {
        var_s3 = 0;
        var_s1 = 0x32;
        if (MEM_BU(0x4d3, arg0) == 0) {
            var_s4 = arg0;
            do {
                frame.call(func_8006CCD4, arg0 + 0x368, var_s1, 0x46, 0, 0);
                temp_s0 = arg0 + var_s3 * 4;
                if (MEM_BU(0x44c, var_s4) == 0) {
                    temp_s0_2 = arg0 + 0x3C8;
                    frame.call(func_8006D22C, temp_s0_2, var_s1, 0x46, 0, 0x20);
                    frame.call(func_8006D22C, temp_s0_2, var_s1, 0x50, 0, 0x20);
                    frame.call(func_8006D22C, temp_s0_2, var_s1, 0x5A, 0, 0x20);
                } else {
                    var_v0 = MEM_W(0x3ec, temp_s0);
                    if (var_v0 == 0 || var_v0 == 1) {
                        frame.call(func_8006CCD4, arg0 + 0x388, var_s1, 0x63, 0, 0);
                        var_v0 = MEM_W(0x3ec, temp_s0);
                    }
                    if (var_v0 == 2) {
                        frame.call(func_8006CCD4, arg0 + 0x3A8, var_s1, 0x63, 0, 0);
                    }
                }
                ++var_s3;
                var_s1 += 0x3C;
                ++var_s4;
            } while (var_s3 != 4);
            temp_v0 = MEM_W(0x418, arg0);
            temp_v1 = MEM_W(0x3ec, arg0 + temp_v0 * 4);
            if ((temp_v1 == 0 || temp_v1 == 1) && MEM_BU(0x44c, arg0 + temp_v0) != 0) {
                temp_s0_3 = arg0 + 0x348;
                frame.call(func_8006D22C, temp_s0_3, temp_v0 * 0x3C + 0x31, 0x45, 0, 0x22);
                frame.call(func_8006D22C, temp_s0_3, MEM_W(0x418, arg0) * 0x3C + 0x31, 0x46, 0, 0x22);
                frame.call(func_8006D22C, temp_s0_3, MEM_W(0x418, arg0) * 0x3C + 0x31, 0x74, 0, 0x22);
                frame.call(func_8006D22C, temp_s0_3, MEM_W(0x418, arg0) * 0x3C + 0x31, 0x75, 0, 0x22);
                frame.call(func_8006CA7C, temp_s0_3, MEM_W(0x418, arg0) * 0x3C + 0x31, 0x45, 1, 0x31);
                frame.call(func_8006CA7C, temp_s0_3, MEM_W(0x418, arg0) * 0x3C + 0x32, 0x45, 1, 0x31);
                frame.call(func_8006CA7C, temp_s0_3, MEM_W(0x418, arg0) * 0x3C + 0x51, 0x45, 1, 0x31);
                frame.call(func_8006CA7C, temp_s0_3, MEM_W(0x418, arg0) * 0x3C + 0x52, 0x45, 1, 0x31);
            }
        }
    }
    temp_s0_4 = arg0 + 0x230;
    if (MEM_BU(0x4d9, arg0) != 0) {
        frame.call(func_80050FC4, temp_s0_4, 0xFF, 0x9C, 0x19);
        temp_s1 = arg0 + 0x268;
        frame.call(func_80050FC4, temp_s1, 0xFF, 0x9C, 0x19);
        temp_s3 = arg0 + 0x2A0;
        frame.call(func_80050FC4, temp_s3, 0xFF, 0x9C, 0x19);
        temp_s4 = arg0 + 0x2D8;
        frame.call(func_80050FC4, temp_s4, 0xFF, 0x9C, 0x19);
        if (MEM_BU(0x4d4, arg0) != 0 || MEM_BU(0x4d3, arg0) != 0) {
            frame.call(func_80051114, temp_s0_4, 0x69, 0);
            frame.call(func_80051114, temp_s1, 0x73, 0);
            frame.call(func_80051114, temp_s3, 0x7D, 0);
            frame.call(func_80051114, temp_s4, 0x87, 0);
            return;
        }
        frame.call(func_80051114, temp_s0_4, 0x87, 0);
        frame.call(func_80051114, temp_s1, 0x91, 0);
        frame.call(func_80051114, temp_s3, 0x9B, 0);
        frame.call(func_80051114, temp_s4, 0xA5, 0);
        return;
    }
    if (MEM_BU(0x4d2, arg0) != 0) {
        temp_v0_2 = MEM_W(0x410, arg0);
        switch (temp_v0_2) {
        case 0:
        case 1:
            frame.call(func_80051028, arg0 + 0x2A0, 0x14, 0x7E);
            frame.call(func_80051028, arg0 + 0x2D8, 0xAD, 0x7E);
            var_s3_2 = arg0;
            var_s0 = 0x87;
            var_s4_2 = arg0 + 0xA8;
            var_s5 = arg0 + 0x150;
            var_s6 = arg0 + 0x1F8;
            do {
                frame.call(func_80050FC4, arg0 + MEM_W(0x42c, arg0) * 0x38, 0xFF, 0x9C, 0x19);
                frame.call(func_80050FC4, arg0 + MEM_W(0x42c, arg0) * 0x38 + 0xA8, 0xFF, 0x9C, 0x19);
                frame.call(func_80050FC4, arg0 + MEM_W(0x42c, arg0) * 0x38 + 0x150, 0xFF, 0x9C, 0x19);
                frame.call(func_80050FC4, arg0 + MEM_W(0x42c, arg0) * 0x38 + 0x1F8, 0xFF, 0x9C, 0x19);
                frame.call(func_80051028, var_s3_2, 0x19, var_s0);
                frame.call(func_80051114, var_s4_2, var_s0, 0xC1);
                frame.call(func_80051114, var_s5, var_s0, 0xF3);
                frame.call(func_80051114, var_s6, var_s0, 0x11C);
                var_s0 += 0xC;
                var_s3_2 += 0x38;
                var_s4_2 += 0x38;
                var_s5 += 0x38;
                var_s6 += 0x38;
            } while (var_s0 != 0xAB);
            return;
        case 2:
        case 3:
            frame.call(func_80051028, arg0, 0x19, 0x8C);
            frame.call(func_80051028, arg0 + 0x38, 0x2D, 0x96);
            frame.call(func_80051028, arg0 + 0x70, 0x2D, 0xA0);
            break;
        }
    }
}

extern "C" void func_800635C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80050B40, arg0 + 0x2A0, 0, D_800A0864);
    frame.call(func_80050B40, arg0 + 0x2D8, 1, D_800A087C);
    int32_t var_s0 = arg0 + 0x2A0;
    int32_t var_s1 = 0;
    do {
        frame.call(func_80050FC4, var_s0, 0x8F, 0xB2, 0xCC);
        frame.call(func_80051010, var_s0, 1);
        var_s1 += 0x38;
        var_s0 += 0x38;
    } while (var_s1 != 0x70);
}

extern "C" void func_80063654(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0xc8);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, temp_a0 = 0, temp_s0 = 0, temp_s4 = 0, temp_v0_2 = 0, temp_v0_3 = 0, temp_v1 = 0, var_a1 = 0, var_fp = 0, var_fp_2 = 0, var_s0 = 0, var_s0_2 = 0, var_s1 = 0, var_s1_2 = 0, var_s1_3 = 0, var_s1_4 = 0, var_s2 = 0, var_s2_2 = 0, var_s2_3 = 0, var_s2_4 = 0, var_s2_5 = 0, var_s4 = 0, var_v0 = 0, var_v1 = 0, temp_v0 = 0;
    uint32_t temp_t2 = 0;
    MEM_W(0, S32(frame.local(0x98))) = MEM_W(0, S32(D_80099A88));
    MEM_W(4, S32(frame.local(0x98))) = MEM_W(4, S32(D_80099A88));
    MEM_W(8, S32(frame.local(0x98))) = MEM_W(8, S32(D_80099A88));
    MEM_B(0xc, S32(frame.local(0x98))) = MEM_BU(0xc, S32(D_80099A88));
    frame.call(func_8006F63C, D_800A0898, MEM_W(0x418, arg0));
    temp_v1 = MEM_W(0x418, arg0);
    temp_v0 = arg0 + temp_v1 * 4;
    temp_a0 = MEM_W(0x3ec, temp_v0);
    if (temp_a0 == 3 || temp_a0 == 2) {
        frame.call(func_80064DE8, arg0, 2);
        return;
    }
    if (temp_v1 < 4) {
        temp_t2 = U32(MEM_W(0x3fc, temp_v0));
        switch (temp_t2) {
        case 0:
            frame.call(func_8006F63C, D_800A08AC, temp_v1 + 1, 3);
            var_s1 = 0;
            var_s2 = arg0;
            if (MEM_BU(0x4d8, arg0) != 0) {
                do {
                    frame.call(func_80050BDC, var_s2, var_s1, D_800A08C8, 0);
                    ++var_s1;
                    var_s2 += 0x38;
                } while (var_s1 != 0xF);
                frame.call(func_80050BDC, arg0 + 0x38, 1, D_800A08CC, 0);
            } else {
                frame.call(func_800635C4, arg0);
                var_s2_2 = arg0;
                MEM_W(0, frame.local(0x4C)) = var_s2_2 + 0x1F8;
                MEM_W(0, frame.local(0x50)) = var_s2_2 + 0x150;
                var_s1_2 = 0;
                MEM_W(0, frame.local(0x60)) = 0;
                MEM_W(0, frame.local(0x5C)) = var_s2_2;
                var_fp = var_s2_2 + 0xA8;
                do {
                    var_s0 = 0;
                    frame.call(func_80019EC4, D_80099988, MEM_W(0, D_800DF9B4) + MEM_W(0, frame.local(0x60)), 0x30);
                    frame.call(func_80051DD0, S32(frame.local(0x98)), D_80099988);
                    if (MEM_BU(0, frame.local(0x98)) != 0) {
loop_12:;
                        ++var_s0;
                        if (MEM_BU(0, S32(frame.local(0x98)) + var_s0 * 1) != 0) {
                            if (var_s0 != 0xD) {
                                goto loop_12;
                            }
                        }
                    }
                    frame.call(func_8006F63C, D_800A08E8, MEM_W(0, frame.local(0x60)));
                    if (var_s0 > 0) {
                        frame.call(func_8006F63C, D_800A08F8, var_s1_2, D_80099988);
                        MEM_W(0x420, MEM_W(0, frame.local(0x5C))) = 0;
                        temp_s0 = MEM_W(0x18, S32(D_80099988));
                        MEM_W(0, frame.local(0x58)) = MEM_BU(0x2c, S32(D_80099988));
                        MEM_H(0, frame.local(0x8E)) = MEM_H(0x28, S32(D_80099988));
                        if (MEM_BU(0x2c, S32(D_80099988)) == 0) {
                            MEM_W(0, frame.local(0x58)) = 0x1E;
                        }
                        var_s4 = var_s1_2 + 1;
                        frame.call(func_80074274, S32(frame.local(0xAC)), D_800A0908, var_s4, S32(frame.local(0x98)));
                        frame.call(func_80050BDC, var_s2_2, var_s1_2, S32(frame.local(0xAC)), 0);
                        frame.call(func_80074274, S32(frame.local(0xAC)), D_800A0910, temp_s0 / 60 / 60, temp_s0 / 60 % 60, temp_s0 % 60);
                        frame.call(func_80050BDC, var_fp, var_s1_2 + 3, S32(frame.local(0xAC)), 0);
                        frame.call(func_80074274, S32(frame.local(0xAC)), D_800A0920, MEM_W(0, frame.local(0x58)));
                        frame.call(func_80050BDC, MEM_W(0, frame.local(0x50)), var_s1_2 + 6, S32(frame.local(0xAC)), 0);
                        frame.call(func_80074274, S32(frame.local(0xAC)), D_800A0924, MEM_H(0, frame.local(0x8E)));
                        frame.call(func_80050BDC, MEM_W(0, frame.local(0x4C)), var_s1_2 + 9, S32(frame.local(0xAC)), 0);
                    } else {
                        MEM_W(0x420, MEM_W(0, frame.local(0x5C))) = 1;
                        frame.call(func_8006F63C, D_800A0928, var_s1_2);
                        frame.call(func_80051DD0, S32(frame.local(0x98)), D_800A093C);
                        var_s4 = var_s1_2 + 1;
                        frame.call(func_80074274, S32(frame.local(0xAC)), D_800A094C, var_s4, S32(frame.local(0x98)));
                        frame.call(func_80050BDC, var_s2_2, var_s1_2, S32(frame.local(0xAC)), 0);
                        frame.call(func_80050BDC, var_fp, var_s1_2 + 3, D_800A0954, 0);
                        frame.call(func_80050BDC, MEM_W(0, frame.local(0x50)), var_s1_2 + 6, D_800A0960, 0);
                        frame.call(func_80050BDC, MEM_W(0, frame.local(0x4C)), var_s1_2 + 9, D_800A0964, 0);
                    }
                    MEM_W(0, frame.local(0x4C)) += 0x38;
                    MEM_W(0, frame.local(0x50)) += 0x38;
                    MEM_W(0, frame.local(0x5C)) += 4;
                    MEM_W(0, frame.local(0x60)) += 0x40;
                    var_s1_2 = var_s4;
                    var_s2_2 += 0x38;
                    var_fp += 0x38;
                } while (var_s4 < 3);
                var_a1 = 1;
                var_v0 = 0;
                var_v1 = arg0;
                if (MEM_W(0x410, arg0) == 0) {
                    do {
                        var_v0 += 4;
                        if (MEM_W(0x420, var_v1) == 0) {
                            var_a1 = 0;
                        }
                        var_v1 += 4;
                    } while (var_v0 != 0xC);
                    if (var_a1 != 0) {
                        MEM_W(0x3fc, arg0 + MEM_W(0x418, arg0) * 4) = 3;
                        frame.call(func_80064DE8, arg0, 1);
                    }
                }
            }
            break;
        case 1:
            frame.call(func_80019EC4, D_800DF9E0, MEM_W(0, D_800DF9B4), 0xA0);
            if (MEM_BU(0x4db, arg0) != 0) {
                if (MEM_W(0x84, S32(D_800DF9E0)) == 5) {
                    frame.call(func_80050BDC, arg0, 0, D_800A0968, 0);
                } else {
                    frame.call(func_80050BDC, arg0, 0, D_800A0984, 0);
                    frame.call(func_8006F63C, D_800A09A0);
                }
            } else if (MEM_W(0x84, S32(D_800DF9E0)) == 5) {
                frame.call(func_80050BDC, arg0, 0, D_800A09C4, 0);
            } else if (MEM_W(0x84, S32(D_800DF9E0)) == 4) {
                frame.call(func_80050BDC, arg0, 0, D_800A09E0, 0);
            } else {
                frame.call(func_80050BDC, arg0, 0, D_800A0A04, 0);
            }
            result1 = frame.call(func_800673D0, D_80097D00, MEM_W(8, S32(D_800DF9E0)));
            result2 = frame.call(func_800563BC, result1);
            frame.call(func_80050BDC, arg0 + 0x38, 1, result2, 0);
            if (MEM_W(0x7c, S32(D_800DF9E0)) != 0) {
                result3 = frame.call(func_80067410, D_80097D00, MEM_W(0x70, S32(D_800DF9E0)));
                frame.call(func_80074274, S32(frame.local(0xAC)), D_800A0A20, result3, MEM_W(0x74, S32(D_800DF9E0)) + 0x41);
            } else {
                result4 = frame.call(func_80067410, D_80097D00, MEM_W(0x70, S32(D_800DF9E0)));
                frame.call(func_80074274, S32(frame.local(0xAC)), D_800A0A28, result4, MEM_W(0x74, S32(D_800DF9E0)) + 0x41);
            }
            frame.call(func_80050BDC, arg0 + 0x70, 2, S32(frame.local(0xAC)), 0);
            break;
        case 3:
            temp_v0_2 = MEM_W(0x410, arg0);
            switch (temp_v0_2) {
            case 1:
                var_s1_3 = 0;
                var_s2_3 = arg0;
                if (MEM_BU(0x4d8, arg0) != 0) {
                    do {
                        frame.call(func_80050BDC, var_s2_3, var_s1_3, D_800A0A30, 0);
                        ++var_s1_3;
                        var_s2_3 += 0x38;
                    } while (var_s1_3 != 0xF);
                    frame.call(func_80050BDC, arg0 + 0x38, 1, D_800A0A34, 0);
                } else {
                    frame.call(func_800635C4, arg0);
                    var_s2_4 = arg0;
                    MEM_W(0, frame.local(0x4C)) = var_s2_4 + 0x1F8;
                    MEM_W(0, frame.local(0x50)) = var_s2_4 + 0x150;
                    var_s1_4 = 0;
                    var_fp_2 = var_s2_4 + 0xA8;
                    do {
                        temp_s4 = var_s1_4 + 1;
                        frame.call(func_80074274, S32(frame.local(0xAC)), D_800A0A54, temp_s4);
                        frame.call(func_80050BDC, var_s2_4, var_s1_4, S32(frame.local(0xAC)), 0);
                        frame.call(func_80050BDC, var_fp_2, var_s1_4 + 3, D_800A0A60, 0);
                        frame.call(func_80050BDC, MEM_W(0, frame.local(0x50)), var_s1_4 + 6, D_800A0A6C, 0);
                        frame.call(func_80050BDC, MEM_W(0, frame.local(0x4C)), var_s1_4 + 9, D_800A0A70, 0);
                        MEM_W(0, frame.local(0x4C)) += 0x38;
                        MEM_W(0, frame.local(0x50)) += 0x38;
                        var_s1_4 = temp_s4;
                        var_s2_4 += 0x38;
                        var_fp_2 += 0x38;
                    } while (temp_s4 != 3);
                }
                break;
            case 3:
                if (MEM_BU(0x4db, arg0) != 0) {
                    frame.call(func_80050BDC, arg0, 0, D_800A0A74, 0);
                } else {
                    frame.call(func_80050BDC, arg0, 0, D_800A0A90, 0);
                }
                frame.call(func_80050BDC, arg0 + 0x38, 1, D_800A0AB0, 0);
                frame.call(func_80050BDC, arg0 + 0x70, 2, D_800A0AB4, 0);
                frame.call(func_80050FC4, arg0, 0x8F, 0xB2, 0xCC);
                frame.call(func_80051010, arg0, 1);
                break;
            case 0:
                frame.call(func_8006F63C, D_800A0AB8, temp_v1 + 1, 3);
                frame.call(func_80064DE8, arg0, 1);
                break;
            case 2:
                if (MEM_BU(0x4db, arg0) != 0) {
                    frame.call(func_8006F63C, D_800A0ADC, temp_v1 + 1, 3);
                    frame.call(func_80064DE8, arg0, 0x19);
                } else {
                    frame.call(func_8006F63C, D_800A0AFC, temp_v1 + 1, 3);
                    frame.call(func_80064DE8, arg0, 0x1A);
                }
                break;
            }
            break;
        case 4:
            frame.call(func_8006F63C, D_800A0B1C, 2, 3);
            temp_v0_3 = MEM_W(0x410, arg0);
            switch (temp_v0_3) {
            case 1:
                frame.call(func_80064DE8, arg0, 9);
                break;
            case 3:
                frame.call(func_80064DE8, arg0, 0xC);
                break;
            }
            break;
        case 5:
            frame.call(func_8006F63C, D_800A0B2C, 2, 3);
            if (MEM_W(0x3ec, arg0 + MEM_W(0x418, arg0) * 4) == 1) {
                frame.call(func_80064DE8, arg0, 4);
            }
            break;
        default:
            frame.call(func_8006F63C, D_800A0B3C, 2, 3);
            break;
        }
        var_s0_2 = 0;
        var_s2_5 = arg0;
        do {
            frame.call(func_80050FC4, var_s2_5, 0x8F, 0xB2, 0xCC);
            frame.call(func_80051010, var_s2_5, 1);
            var_s0_2 += 0x38;
            var_s2_5 += 0x38;
        } while (var_s0_2 != 0x2A0);
    }
    MEM_B(0x4d2, arg0) = 1;
}
