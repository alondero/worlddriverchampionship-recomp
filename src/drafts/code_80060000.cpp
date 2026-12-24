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
