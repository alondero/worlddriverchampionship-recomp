#include "drafts.h"

extern "C" void func_80058650(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_t0 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_t9 = 0;
    switch (MEM_W(0, D_80099828)) {
    case 19:
        if (MEM_W(0, D_80099AF0) == 1) {
            MEM_W(0, D_800DF92C) = frame.call(func_80066C7C, D_80097D00, 0);
            return;
        }
        MEM_W(0, D_800DF92C) = frame.call(func_80066C7C, D_80097D00, 7);
        return;
    case 7:
    case 8:
    case 28:
    case 31:
    case 37:
        temp_t9 = MEM_BU(0x17ed, arg0) == 0;
        temp_t0 = temp_t9 & 0xFF;
        MEM_B(0x17ed, arg0) = temp_t9;
        if (temp_t0 != 0) {
            frame.call(func_80069138, D_80097D00, 0);
        } else {
            frame.call(func_80069138, D_80097D00, 7);
        }
        temp_v0 = frame.call(func_80069144, D_80097D00);
        MEM_W(0, D_800DF92C) = temp_v0;
        temp_v0_2 = frame.call(func_80056BC0, temp_v0, 0);
        MEM_W(0, D_800DF930) = temp_v0_2;
        frame.call(func_8005BE5C, arg0 + 0x100, temp_v0_2, 1, 0);
    default:
        return;
    }
}

extern "C" void func_80058774(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80069CE4, arg0 + 0x7C0);
}

extern "C" void func_80058798(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80069D3C, arg0 + 0x7C0);
}

extern "C" void func_800587BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t result1 = 0, sp18 = 0, temp_a0 = 0;
    switch (MEM_W(0, D_80099828)) {
    case 7:
    case 8:
    case 28:
    case 31:
    case 37:
        temp_a0 = arg0 + 0x100;
        sp18 = temp_a0;
        if (S32(frame.call(func_8005BFB8, temp_a0)) == 3) {
            frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
            MEM_W(0, D_800DF930) = frame.call(func_80056BEC, MEM_W(0, D_800DF92C));
            result1 = frame.call(func_80056C58, MEM_W(0, D_800DF92C));
            frame.call(func_80069F18, arg0 + 0x7C0, result1);
            frame.call(func_8005C904, arg0 + 0xFA0, MEM_W(0x17a0, arg0));
            frame.call(func_8005BE5C, sp18, MEM_W(0, D_800DF930), 1, 0);
            return;
        }
    default:
        return;
    case 11:
    case 29:
    case 38:
    case 42:
        frame.call(func_8005CC1C, arg0 + 0xFA0);
        frame.call(func_80069F18, arg0 + 0x7C0, MEM_W(0x17a0, arg0));
        return;
    case 3:
    case 4:
    case 13:
    case 21:
        frame.call(func_8005CC1C, arg0 + 0xFA0);
        return;
    case 16:
    case 26:
    case 27:
    case 33:
    case 34:
    case 40:
    case 41:
        frame.call(func_80061C64, arg0 + 0x2E4);
        break;
    }
}

extern "C" void func_800588CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t result1 = 0, sp18 = 0, temp_a0 = 0;
    switch (MEM_W(0, D_80099828)) {
    case 7:
    case 8:
    case 28:
    case 31:
    case 37:
        temp_a0 = arg0 + 0x100;
        sp18 = temp_a0;
        if (S32(frame.call(func_8005BFB8, temp_a0)) == 3) {
            frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
            MEM_W(0, D_800DF930) = frame.call(func_80056C24, MEM_W(0, D_800DF92C));
            result1 = frame.call(func_80056C58, MEM_W(0, D_800DF92C));
            frame.call(func_80069F18, arg0 + 0x7C0, result1);
            frame.call(func_8005C904, arg0 + 0xFA0, MEM_W(0x17a0, arg0));
            frame.call(func_8005BE5C, sp18, MEM_W(0, D_800DF930), 0, 0);
            return;
        }
    default:
        return;
    case 11:
    case 29:
    case 38:
    case 42:
        frame.call(func_8005CADC, arg0 + 0xFA0);
        frame.call(func_80069F18, arg0 + 0x7C0, MEM_W(0x17a0, arg0));
        return;
    case 3:
    case 4:
    case 13:
    case 21:
        frame.call(func_8005CADC, arg0 + 0xFA0);
        return;
    case 16:
    case 26:
    case 27:
    case 33:
    case 34:
    case 40:
    case 41:
        frame.call(func_80061D68, arg0 + 0x2E4);
        break;
    }
}

extern "C" void func_800589DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, result2 = 0, sp24 = 0, sp1C = 0, temp_a0 = 0, temp_a1 = 0;
    if (S32(frame.call(func_8006969C, D_80097D00)) != 0 && MEM_W(0, D_80099828) == 0x17) {
        result1 = frame.call(func_80066D54, D_80097D00);
        frame.call(func_800574E4, result1);
        frame.call(func_8005C904, arg0 + 0xFA0, 0);
    }
    switch (MEM_W(0, D_80099828)) {
    case 16:
    case 26:
    case 27:
    case 33:
    case 34:
    case 40:
    case 41:
        frame.call(func_8006157C, arg0 + 0x2E4);
        return;
    case 7:
    case 8:
    case 18:
    case 20:
    case 28:
    case 31:
    case 37:
        temp_a0 = arg0 + 0x100;
        sp1C = temp_a0;
        if (S32(frame.call(func_8005BFB8, temp_a0)) == 3) {
            result2 = frame.call(func_800563D8, MEM_W(0, D_800DF930));
            temp_a1 = (result2 + 1) % 3;
            sp24 = temp_a1;
            frame.call(func_800563E4, MEM_W(0, D_800DF930), temp_a1);
            frame.call(func_8005BFEC, sp1C, temp_a1);
        }
    default:
        return;
    }
}

extern "C" void func_80058AD0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg1 = ctx->r5;
    if (arg1 >= 0xB5) {
        ctx->r2 = S32(S32(D_8009F03C));
        return;
    }
    ctx->r2 = S32(MEM_W(0, S32(D_80098FC0) + arg1 * 0xC));
}

extern "C" void func_80058B08(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    if (MEM_BU(0x17ad, arg0) != 0) {
        ctx->r2 = MEM_W(0x17a4, arg0);
        return;
    }
    ctx->r2 = MEM_W(0x17a0, arg0);
}

extern "C" void func_80058B28(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x17ed, arg0);
}

extern "C" void func_80058B40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_80061630, arg0 + 0x2E4);
}

extern "C" void func_80058B64(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_80060A60, arg0 + 0x2E4);
}

extern "C" void func_80058B88(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_80060A6C, arg0 + 0x2E4);
}

extern "C" void func_80058BAC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, result5 = 0, result6 = 0, result7 = 0, result8 = 0, result9 = 0, result10 = 0, result11 = 0, result12 = 0, result13 = 0, result14 = 0, result15 = 0, temp_a0 = 0, temp_a1 = 0, temp_v0 = 0, var_a0 = 0, var_v0 = 0, var_v1 = 0, temp_a3 = 0;
    temp_a0 = arg0 + 0x100;
    MEM_W(0, frame.local(0x28)) = temp_a0;
    frame.call(func_8005C0E0, temp_a0, arg1);
    frame.call(func_80044504, 6, 0x3C, 0x4000, 0x20000);
    MEM_W(0x17f4, arg0) = arg1;
    if (MEM_W(0, D_80099828) == 1 || MEM_W(0, D_80099828) == 0xA || MEM_W(0, D_80099828) == 0x12 || MEM_W(0, D_80099828) == 0x19) {
        MEM_B(0x17ac, arg0) = 1;
    } else {
        MEM_B(0x17ac, arg0) = 0;
    }
    var_v0 = MEM_W(0x17f4, arg0);
    switch (var_v0) {
    case 9:
        if (MEM_W(0, D_80099828) == 0x1C) {
            result1 = frame.call(func_800691B0, D_80097D00);
            frame.call(func_8005BE5C, MEM_W(0, frame.local(0x28)), result1, 0, 0);
            result2 = frame.call(func_800691B0, D_80097D00);
            result3 = frame.call(func_800563FC, result2);
            MEM_W(0, D_800DF92C) = frame.call(func_80066C7C, D_80097D00, result3);
        } else {
            result4 = frame.call(func_800691B0, D_80097D00);
            frame.call(func_8005C038, MEM_W(0, frame.local(0x28)), result4, 0);
        }
block_24:;
        var_v0 = MEM_W(0x17f4, arg0);
        break;
    case 36:
        if (MEM_W(0, D_80099828) == 0x25) {
            result5 = frame.call(func_800691B0, D_80097D00);
            frame.call(func_8005BE5C, MEM_W(0, frame.local(0x28)), result5, 0, 0);
            result6 = frame.call(func_800691B0, D_80097D00);
            result7 = frame.call(func_800563FC, result6);
            MEM_W(0, D_800DF92C) = frame.call(func_80066C7C, D_80097D00, result7);
        } else {
            result8 = frame.call(func_800691B0, D_80097D00);
            frame.call(func_8005C038, MEM_W(0, frame.local(0x28)), result8, 0);
        }
        goto block_24;
    case 30:
        if (MEM_W(0, D_80099828) == 0x1F) {
            result9 = frame.call(func_800691B0, D_80097D00);
            frame.call(func_8005BE5C, MEM_W(0, frame.local(0x28)), result9, 0, 0);
            result10 = frame.call(func_800691B0, D_80097D00);
            result11 = frame.call(func_800563FC, result10);
            MEM_W(0, D_800DF92C) = frame.call(func_80066C7C, D_80097D00, result11);
        } else {
            result12 = frame.call(func_800691B0, D_80097D00);
            frame.call(func_8005C038, MEM_W(0, frame.local(0x28)), result12, 1);
        }
        goto block_24;
    case 17:
        if (S32(frame.call(func_80066A10, D_80097D00)) != 0) {
            result13 = frame.call(func_80066A04, D_80097D00);
            frame.call(func_8005C038, MEM_W(0, frame.local(0x28)), result13, 0);
        }
        goto block_24;
    case 7:
        result14 = frame.call(func_800682C0, D_80097D00, S32(frame.local(0x3C)));
        temp_v0 = frame.call(func_800673D0, D_80097D00, result14);
        MEM_W(0, D_800DF930) = temp_v0;
        result15 = frame.call(func_800563FC, temp_v0);
        MEM_W(0, D_800DF92C) = frame.call(func_80066C7C, D_80097D00, result15);
        frame.call(func_800563E4, MEM_W(0, D_800DF930), MEM_W(0, frame.local(0x3C)));
        frame.call(func_8005BE5C, MEM_W(0, frame.local(0x28)), MEM_W(0, D_800DF930), 0, 1);
        goto block_24;
    }
    MEM_B(0x17ad, arg0) = 1;
    temp_a3 = var_v0 * 8 + S32(D_80098E40);
    temp_a1 = MEM_W(4, temp_a3);
    var_v1 = 0;
    if (temp_a1 > 0) {
        var_a0 = MEM_W(0, temp_a3);
loop_27:;
        if (MEM_W(0, D_80099828) == MEM_W(0, S32(D_80098FB8) + var_a0 * 0xC)) {
            MEM_W(0x17a4, arg0) = var_v1;
        } else {
            ++var_v1;
            ++var_a0;
            if (var_v1 < temp_a1) {
                goto loop_27;
            }
        }
    }
    switch (MEM_W(0, D_80099828)) {
    case 4:
    case 29:
    case 38:
    case 42:
        frame.call(func_800691DC, D_80097D00, MEM_W(0x17f0, arg0));
        return;
    case 16:
    case 35:
        MEM_W(0x17a4, arg0) = 0;
        return;
    case 36:
        MEM_W(0x17a4, arg0) = 3;
    default:
        return;
    }
}

extern "C" void func_80058F9C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x17ac, arg0);
}

extern "C" void func_80058FA8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t temp_v0 = (MEM_W(0, S32(D_80098E40) + MEM_W(0, D_80099828) * 8) + MEM_W(0x17a0, arg0)) * 0xC + S32(D_80098FB8);
    const int32_t temp_a1 = MEM_W(0, temp_v0);
    MEM_W(0x17f4, arg0) = temp_a1;
    MEM_B(0x17ac, arg0) = MEM_BU(4, temp_v0);
    frame.call(func_800598F4, arg0, temp_a1);
    frame.call(func_8005C0E0, arg0 + 0x100, MEM_W(0x17f4, arg0));
    int32_t var_v1 = MEM_W(0x17f4, arg0);
    if (MEM_W(0, D_80099828) != var_v1) {
        frame.call(func_80044504, 6, 0x3D, 0x4000, 0x20000);
        MEM_B(0x17ad, arg0) = 0;
        MEM_B(0x17ae, arg0) = 1;
        MEM_W(0x179c, arg0) = 0;
        var_v1 = MEM_W(0x17f4, arg0);
        MEM_W(0x17a4, arg0) = MEM_W(0x17a0, arg0);
    }
    ctx->r2 = var_v1;
}

extern "C" void func_80059890(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800665BC, D_80097D00, arg1);
}

extern "C" void func_800598B8(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    const int32_t result1 = frame.call(func_800665DC, D_80097D00);
    ctx->r2 = frame.call(func_80056D24, result1);
}

extern "C" void func_800598E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = arg0 + 0x100;
}

extern "C" void func_8005A888(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = MEM_W(4, S32(D_80098E40) + MEM_W(0, D_80099828) * 8);
    MEM_W(0x17a8, arg0) = temp_v0;
    if (temp_v0 != 0) {
        int32_t var_s0 = arg0 + 0x1560;
        MEM_W(0x17b0, arg0) = 0;
        int32_t var_s1 = 0;
        if (temp_v0 > 0) {
            int32_t var_s2 = MEM_W(0, S32(D_80098E40) + MEM_W(0, D_80099828) * 8) * 0xC + S32(D_80098FB8);
            do {
                frame.call(func_80050BDC, var_s0, var_s1, MEM_W(8, var_s2), 0);
                frame.call(func_80050FC4, var_s0, 0x8F, 0xB2, 0xCC);
                const int32_t result1 = frame.call(func_80050F64, var_s0);
                if (MEM_W(0x17b0, arg0) < result1) {
                    MEM_W(0x17b0, arg0) = frame.call(func_80050F64, var_s0);
                }
                ++var_s1;
                var_s0 += 0x38;
                var_s2 += 0xC;
            } while (var_s1 < MEM_W(0x17a8, arg0));
        }
        MEM_W(0x17b0, arg0) += 0xF;
    }
}

extern "C" void func_8005A990(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_v1 = 0;
    int32_t temp_v0 = MEM_W(0x17a8, arg0);
    if (temp_v0 != 0 && ((temp_v1 = MEM_W(0x17e4, arg0), temp_v1 == 0) || temp_v1 == 2)) {
        int32_t var_v1 = 1;
        if (temp_v0 >= 2) {
            int32_t var_v0 = arg0 + 4;
            do {
                ++var_v1;
                var_v0 += 4;
                MEM_W(0x17b0, var_v0) = MEM_W(0x17b4, arg0);
            } while (var_v1 < MEM_W(0x17a8, arg0));
        }
    }
}

extern "C" void func_8005AC94(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_v0 = 0;
    MEM_W(0x17b0, arg0) = 0;
    int32_t var_s1 = 0;
    if (MEM_BU(0x17ed, arg0) != 0) {
        MEM_W(0x17a8, arg0) = 7;
        int32_t var_s2 = S32(D_80098E04);
        int32_t var_s1_2 = 0;
        int32_t var_s0 = arg0 + 0x1560;
        do {
            frame.call(func_80050BDC, var_s0, var_s1_2, MEM_W(0x20, var_s2), 0);
            frame.call(func_80050FC4, var_s0, 0x8F, 0xB2, 0xCC);
            const int32_t result1 = frame.call(func_80050F64, var_s0);
            if (MEM_W(0x17b0, arg0) < result1) {
                MEM_W(0x17b0, arg0) = frame.call(func_80050F64, var_s0);
            }
            ++var_s1_2;
            var_s0 += 0x38;
            var_s2 += 4;
        } while (var_s1_2 < MEM_W(0x17a8, arg0));
        var_v0 = MEM_W(0x17b0, arg0);
    } else {
        MEM_W(0x17a8, arg0) = 8;
        int32_t var_s2_2 = S32(D_80098E04);
        int32_t var_s0_2 = arg0 + 0x1560;
        do {
            frame.call(func_80050BDC, var_s0_2, var_s1, MEM_W(0, var_s2_2), 0);
            frame.call(func_80050FC4, var_s0_2, 0x8F, 0xB2, 0xCC);
            const int32_t result2 = frame.call(func_80050F64, var_s0_2);
            if (MEM_W(0x17b0, arg0) < result2) {
                MEM_W(0x17b0, arg0) = frame.call(func_80050F64, var_s0_2);
            }
            ++var_s1;
            var_s0_2 += 0x38;
            var_s2_2 += 4;
        } while (var_s1 < MEM_W(0x17a8, arg0));
        var_v0 = MEM_W(0x17b0, arg0);
    }
    MEM_W(0x17b0, arg0) = var_v0 + 0xF;
    int32_t var_s0_3 = arg0 + 0x1758;
    if (MEM_BU(0x17ed, arg0) != 0) {
        var_s0_3 = arg0 + 0x1758;
        frame.call(func_80050BDC, var_s0_3, 9, D_8009F0E0, 0);
    } else {
        frame.call(func_80050BDC, var_s0_3, 9, D_8009F0E4, 0);
    }
    frame.call(func_80050FC4, var_s0_3, 0x8F, 0xB2, 0xCC);
}

extern "C" void func_8005AFB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x88);
    const int32_t temp_v0 = frame.call(func_80066BE0);
    MEM_W(0x17a8, arg0) = temp_v0;
    MEM_W(0x17b0, arg0) = 0;
    int32_t var_s1 = 0;
    if (temp_v0 > 0) {
        int32_t var_s2 = arg0 + 0x1560;
        do {
            int32_t var_s0 = frame.call(func_80066C7C, D_80097D00, var_s1);
            if (MEM_W(0, D_80099AF0) == 0) {
                var_s0 = frame.call(func_80066C7C, D_80097D00, var_s1 + 7);
            }
            if (S32(frame.call(func_80056980, var_s0)) != 0) {
                const int32_t result1 = frame.call(func_80056930, var_s0);
                frame.call(func_80074274, S32(frame.local(0x54)), D_8009F100, result1);
            } else {
                const int32_t result2 = frame.call(func_80056930, var_s0);
                frame.call(func_80074274, S32(frame.local(0x54)), D_8009F104, result2);
            }
            frame.call(func_80050BDC, var_s2, var_s1, S32(frame.local(0x54)), 0);
            frame.call(func_80050FC4, var_s2, 0x8F, 0xB2, 0xCC);
            const int32_t result3 = frame.call(func_80050F64, var_s2);
            if (MEM_W(0x17b0, arg0) < result3) {
                MEM_W(0x17b0, arg0) = frame.call(func_80050F64, var_s2);
            }
            ++var_s1;
            var_s2 += 0x38;
        } while (var_s1 < MEM_W(0x17a8, arg0));
    }
    MEM_W(0x17b0, arg0) += 0xF;
}

extern "C" void func_8005B134(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(0x17a8, arg0) = 0xA;
    MEM_W(0x17b0, arg0) = 0;
    int32_t var_s1 = 0;
    int32_t var_s3 = 0;
    int32_t var_s0 = arg0 + 0x1560;
    do {
        const int32_t result1 = frame.call(func_800673FC, D_80097D00, var_s3);
        const int32_t result2 = frame.call(func_80056F4C, result1);
        frame.call(func_80050BDC, var_s0, var_s1, result2, 0);
        frame.call(func_80050FC4, var_s0, 0x8F, 0xB2, 0xCC);
        const int32_t result3 = frame.call(func_80050F64, var_s0);
        if (MEM_W(0x17b0, arg0) < result3) {
            MEM_W(0x17b0, arg0) = frame.call(func_80050F64, var_s0);
        }
        ++var_s1;
        var_s3 += 6;
        var_s0 += 0x38;
    } while (var_s1 < MEM_W(0x17a8, arg0));
    MEM_W(0x17b0, arg0) += 0xF;
}

extern "C" void func_8005B340(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_t1 = 0, temp_t1_2 = 0, temp_t2 = 0, temp_t5 = 0, temp_t8 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, var_a0 = 0, var_a0_2 = 0, var_a1 = 0, var_a1_2 = 0, var_v0 = 0, var_v0_3 = 0, var_v1 = 0, var_v1_2 = 0, var_v0_2 = 0, var_v0_4 = 0;
    temp_v0 = MEM_W(0x17e4, arg0);
    switch (temp_v0) {
    case 0:
        temp_v0_2 = MEM_W(0x17e8, arg0);
        if (temp_v0_2 >= 0x18) {
            MEM_W(0x17e4, arg0) = 2;
            MEM_W(0x17e8, arg0) = 0;
            frame.call(func_8005906C, arg0);
            return;
        }
        MEM_W(0x17e8, arg0) = temp_v0_2 + 1;
        MEM_W(0x17b4, arg0) -= MEM_W(0, S32(D_8009988C) + temp_v0_2 * 4);
        return;
    case 1:
        var_a1 = MEM_W(0x17e0, arg0);
        var_v0 = MEM_W(0x17dc, arg0);
        if (var_a1 == var_v0) {
            MEM_W(0x17e4, arg0) = 3;
            MEM_W(0x17e8, arg0) = 0;
            MEM_W(0x17dc, arg0) = 0;
            MEM_W(0x17e0, arg0) = 1;
            frame.call(func_8005906C, arg0);
            return;
        }
        temp_t5 = var_v0 + 1;
        if (var_v0 + MEM_W(0x17e8, arg0) >= 0x18) {
            MEM_W(0x17dc, arg0) = temp_t5;
            var_a1 = MEM_W(0x17e0, arg0);
            var_v0 = temp_t5;
        }
        var_v1 = var_v0;
        if (var_v0 < var_a1) {
            var_a0 = var_v0 * 4;
            var_v0_2 = arg0 + var_a0;
            do {
                temp_t1 = MEM_W(0, S32(D_8009982C) + MEM_W(0x17e8, arg0) * 4 + -var_a0);
                ++var_v1;
                var_a0 += 4;
                MEM_W(0x17b4, var_v0_2) -= temp_t1;
                var_a1 = MEM_W(0x17e0, arg0);
                var_v0_2 += 4;
            } while (var_v1 < var_a1);
        }
        ++MEM_W(0x17e8, arg0);
        if (var_a1 < MEM_W(0x17a8, arg0)) {
            MEM_W(0x17e0, arg0) = var_a1 + 1;
            return;
        }
        return;
    case 3:
        var_a1_2 = MEM_W(0x17e0, arg0);
        var_v0_3 = MEM_W(0x17dc, arg0);
        if (var_a1_2 == var_v0_3) {
            MEM_W(0x17e4, arg0) = 4;
            return;
        }
        temp_t2 = var_v0_3 + 1;
        if (var_v0_3 + MEM_W(0x17e8, arg0) >= 0x18) {
            MEM_W(0x17dc, arg0) = temp_t2;
            var_a1_2 = MEM_W(0x17e0, arg0);
            var_v0_3 = temp_t2;
        }
        var_v1_2 = var_v0_3;
        if (var_v0_3 < var_a1_2) {
            var_a0_2 = var_v0_3 * 4;
            var_v0_4 = arg0 + var_a0_2;
            do {
                temp_t1_2 = MEM_W(0x17b4, var_v0_4);
                ++var_v1_2;
                temp_t8 = MEM_W(0, S32(D_80099888) + MEM_W(0x17e8, arg0) * -4 + var_a0_2);
                var_a0_2 += 4;
                var_v0_4 += 4;
                MEM_W(0x17b0, var_v0_4) = temp_t1_2 + temp_t8;
                var_a1_2 = MEM_W(0x17e0, arg0);
            } while (var_v1_2 < var_a1_2);
        }
        ++MEM_W(0x17e8, arg0);
        if (var_a1_2 < MEM_W(0x17a8, arg0)) {
            MEM_W(0x17e0, arg0) = var_a1_2 + 1;
            return;
        }
        break;
    case 2:
        temp_v0_3 = MEM_W(0x17e8, arg0);
        if (temp_v0_3 >= 0x18) {
            MEM_W(0x17e4, arg0) = 4;
            return;
        }
        MEM_W(0x17e8, arg0) = temp_v0_3 + 1;
        MEM_W(0x17b4, arg0) += MEM_W(0, S32(D_800998E8) + -(temp_v0_3 * 4));
        break;
    }
}

extern "C" void func_8005B5C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8004DD40, arg0 + 0x130);
    MEM_W(0x158, arg0) = 4;
    store_float(rdram, arg0, 0x134, load_float(rdram, D_8009F920));
    store_float(rdram, arg0, 0x140, 2.0f);
    store_float(rdram, arg0, 0x138, 0.0f);
    store_float(rdram, arg0, 0x13c, 4.0f);
    frame.call(func_8001620C, arg0, MEM_W(0x5c, MEM_W(0, D_800821B0)), 0, 0.0f);
    frame.call(func_800163E8, arg0, 7.0f);
    frame.call(func_80012080, MEM_W(0x130, arg0), arg0 + 0xE4);
    frame.call(func_800121A8, MEM_W(0x130, arg0), 0.0f, 1.8f, 0);
    MEM_W(0x160, arg0) = -1;
    MEM_W(0x164, arg0) = -1;
    MEM_W(0x168, arg0) = -1;
    MEM_W(0x154, arg0) = 0;
    MEM_W(0x14c, arg0) = 0;
    MEM_W(0x16c, arg0) = 0;
    MEM_W(0x170, arg0) = 0;
    MEM_W(0x1dc, arg0) = 1;
    MEM_W(0x1d8, arg0) = 0;
    MEM_B(0x1e0, arg0) = 0;
    store_float(rdram, arg0, 0x148, 0.5f);
    store_float(rdram, arg0, 0x144, 1.0f);
}

extern "C" void func_8005B6B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    float result1 = 0, temp_f0 = 0, temp_f0_2 = 0, temp_f8 = 0;
    int32_t temp_a0 = 0, temp_at = 0, temp_at_2 = 0, temp_t1_2 = 0, temp_t4 = 0, temp_t6 = 0, temp_v0 = 0, temp_v0_2 = 0, var_v1 = 0, temp_t7 = 0, var_v0 = 0;
    uint32_t temp_t1 = 0;
    frame.call(func_8001208C, MEM_W(0x130, arg0), 0.8f);
    temp_t7 = MEM_BU(0, D_80099968) == 0;
    MEM_B(0, D_80099968) = temp_t7;
    if (MEM_BU(0x1e0, arg0) != 0 && MEM_W(0x174, arg0) != 0 && temp_t7 & 0xFF) {
        frame.call(func_8005C198, arg0);
    }
    temp_t1 = U32(MEM_W(0x158, arg0));
    switch (temp_t1) {
    case 4:
        frame.call(func_800120A0, MEM_W(0x130, arg0), 1.55f);
        frame.call(func_80012324, MEM_W(0x130, arg0), load_float(rdram, arg0, 0x140));
        frame.call(func_800122D4, MEM_W(0x130, arg0), load_float(rdram, arg0, 0x13c));
        MEM_W(0x170, arg0) = 0;
        store_float(rdram, arg0, 0x148, 0.5f);
        return;
    case 3:
        result1 = frame.call_float(func_80071410, load_float(rdram, arg0, 0x144) * 2.0f);
        frame.call(func_80012324, MEM_W(0x130, arg0), result1 * load_float(rdram, D_8009F938) + load_float(rdram, D_8009F93C));
        store_float(rdram, arg0, 0x144, load_float(rdram, arg0, 0x144) + load_float(rdram, D_800B75F0) * 0.25f);
        frame.call(func_800120A0, MEM_W(0x130, arg0), 2.2f);
        store_float(rdram, arg0, 0x138, load_float(rdram, arg0, 0x138) + load_float(rdram, D_800B75F0));
        return;
    case 0:
        MEM_W(0x1dc, arg0) = 1;
        store_float(rdram, arg0, 0x140, load_float(rdram, arg0, 0x140) - load_float(rdram, D_8009F940));
        store_float(rdram, arg0, 0x13c, load_float(rdram, arg0, 0x13c) + load_float(rdram, D_8009F944));
        frame.call(func_80012324, MEM_W(0x130, arg0), load_float(rdram, arg0, 0x140));
        frame.call(func_800122D4, MEM_W(0x130, arg0), load_float(rdram, arg0, 0x13c));
        temp_f0 = load_float(rdram, arg0, 0x148);
        if (temp_f0 < 1.0f) {
            store_float(rdram, arg0, 0x148, temp_f0 + load_float(rdram, D_8009F948));
        } else {
            store_float(rdram, arg0, 0x148, 1.0f);
        }
        store_float(rdram, arg0, 0x134, load_float(rdram, arg0, 0x134) + load_float(rdram, D_8009F94C));
        frame.call(func_800120A0, MEM_W(0x130, arg0), load_float(rdram, arg0, 0x134));
        temp_t4 = MEM_W(0x154, arg0) + 1;
        temp_at = temp_t4 < 0x3C;
        MEM_W(0x154, arg0) = temp_t4;
        if (temp_at == 0) {
            MEM_W(0x154, arg0) = 0;
            store_float(rdram, arg0, 0x148, 1.0f);
            store_float(rdram, arg0, 0x13c, 4.5f);
            store_float(rdram, arg0, 0x140, load_float(rdram, D_8009F950));
            store_float(rdram, arg0, 0x134, load_float(rdram, D_8009F954));
            MEM_W(0x158, arg0) = 3U;
            store_float(rdram, arg0, 0x144, load_float(rdram, D_8009F958));
            frame.call(func_800121A8, MEM_W(0x130, arg0), 0.0f, 1.8f, 0);
            frame.call(func_800122D4, MEM_W(0x130, arg0), 4.5f);
            frame.call(func_800120A0, MEM_W(0x130, arg0), 2.2f);
            return;
        }
    default:
        return;
    case 1:
        if (MEM_W(0x1d8, arg0) >= 2) {
            frame.call(func_800120A0, MEM_W(0x130, arg0), 2.2f);
            store_float(rdram, arg0, 0x148, load_float(rdram, arg0, 0x148) + load_float(rdram, D_800998F0));
        } else {
            frame.call(func_800120A0, MEM_W(0x130, arg0), 2.2f);
            temp_v0 = MEM_W(0x16c, arg0);
            temp_f8 = load_float(rdram, S32(D_800998F0) + (temp_v0 >> 1) * 4);
            MEM_W(0x16c, arg0) = temp_v0 + 1;
            store_float(rdram, arg0, 0x148, load_float(rdram, arg0, 0x148) + temp_f8);
        }
        if (MEM_W(0x16c, arg0) >= 0x3C || load_float(rdram, arg0, 0x148) >= 1.0f) {
            temp_v0_2 = MEM_W(0x1d8, arg0) - 1;
            MEM_W(0x1d8, arg0) = temp_v0_2;
            if (temp_v0_2 == 0) {
                store_float(rdram, arg0, 0x148, 1.0f);
                MEM_W(0x158, arg0) = 3U;
            } else {
                MEM_W(0x158, arg0) = 1U;
                store_float(rdram, arg0, 0x148, 0.0f);
                var_v1 = 1;
                if (temp_v0_2 > 0) {
                    var_v0 = arg0 + 4;
                    do {
                        temp_a0 = MEM_W(0x178, var_v0);
                        if (temp_a0 != 0) {
                            MEM_W(0x174, var_v0) = temp_a0;
                        }
                        temp_t6 = MEM_W(0x1a8, var_v0);
                        ++var_v1;
                        var_v0 += 4;
                        MEM_W(0x1a0, var_v0) = temp_t6;
                    } while (MEM_W(0x1d8, arg0) >= var_v1);
                }
                frame.call(func_8005C038, arg0, MEM_W(0x178, arg0), 0);
                MEM_W(0x1dc, arg0) = MEM_W(0x1a8, arg0);
                frame.call(func_8005C2B8, arg0);
            }
            MEM_W(0x16c, arg0) = 0;
            return;
        }
        break;
    case 2:
        MEM_W(0x1dc, arg0) = 1;
        store_float(rdram, arg0, 0x140, load_float(rdram, arg0, 0x140) + load_float(rdram, D_8009F95C));
        store_float(rdram, arg0, 0x13c, load_float(rdram, arg0, 0x13c) - load_float(rdram, D_8009F960));
        frame.call(func_80012324, MEM_W(0x130, arg0), load_float(rdram, arg0, 0x140));
        frame.call(func_800122D4, MEM_W(0x130, arg0), load_float(rdram, arg0, 0x13c));
        temp_f0_2 = load_float(rdram, arg0, 0x148);
        if (temp_f0_2 > 0.5f) {
            store_float(rdram, arg0, 0x148, temp_f0_2 - load_float(rdram, D_8009F964));
        } else {
            store_float(rdram, arg0, 0x148, 0.5f);
        }
        store_float(rdram, arg0, 0x134, load_float(rdram, arg0, 0x134) - load_float(rdram, D_8009F968));
        frame.call(func_800120A0, MEM_W(0x130, arg0), load_float(rdram, arg0, 0x134));
        temp_t1_2 = MEM_W(0x154, arg0) + 1;
        temp_at_2 = temp_t1_2 < 0x3C;
        MEM_W(0x154, arg0) = temp_t1_2;
        if (temp_at_2 == 0) {
            MEM_W(0x154, arg0) = 0;
            MEM_W(0x158, arg0) = 4U;
            store_float(rdram, arg0, 0x148, 0.5f);
            MEM_W(0x1d8, arg0) = 0;
            store_float(rdram, arg0, 0x134, load_float(rdram, D_8009F96C));
            store_float(rdram, arg0, 0x13c, 4.0f);
            store_float(rdram, arg0, 0x140, 2.0f);
        }
        break;
    }
}

extern "C" void func_8005BB74(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    float result1 = 0, temp_f16 = 0;
    int32_t var_s0 = 0, var_s1 = 0, var_s3 = 0, var_s4 = 0, var_s5 = 0, temp_s0 = 0, temp_s1 = 0, temp_s2 = 0, temp_v0 = 0, var_s2 = 0, var_s6 = 0;
    if (MEM_W(0, D_80099828) != 0x18) {
        frame.call(func_800163E8, arg0, 0.25f);
    }
    temp_s0 = arg0 + 0x4C;
    frame.call(func_80019EC4, temp_s0, arg0, 0x4C);
    temp_s2 = arg0 + 0x98;
    frame.call(func_80019EC4, temp_s2, arg0, 0x4C);
    temp_s1 = arg0 + 0xE4;
    frame.call(func_80019EC4, temp_s1, arg0, 0x4C);
    temp_v0 = MEM_W(0x14c, arg0);
    switch (temp_v0) {
    case 0:
        frame.call(func_800163E8, temp_s0, 20.0f);
        frame.call(func_800163E8, temp_s2, -20.0f);
        if (MEM_W(0x1dc, arg0) != 0) {
            frame.call(func_800163E8, temp_s1, load_float(rdram, arg0, 0x148) * 20.0f + -20.0f);
        } else {
            frame.call(func_800163E8, temp_s1, 20.0f - load_float(rdram, arg0, 0x148) * 20.0f);
        }
        break;
    case 1:
        frame.call(func_800163E8, temp_s0, 20.0f);
        frame.call(func_800163E8, temp_s2, 40.0f);
        if (MEM_W(0x1dc, arg0) != 0) {
            frame.call(func_800163E8, temp_s1, load_float(rdram, arg0, 0x148) * 20.0f);
        } else {
            frame.call(func_800163E8, temp_s1, 40.0f - load_float(rdram, arg0, 0x148) * 20.0f);
        }
        break;
    case 2:
        frame.call(func_800163E8, temp_s0, -40.0f);
        frame.call(func_800163E8, temp_s2, -20.0f);
        if (MEM_W(0x1dc, arg0) != 0) {
            frame.call(func_800163E8, temp_s1, load_float(rdram, arg0, 0x148) * 20.0f + -40.0f);
        } else {
            frame.call(func_800163E8, temp_s1, load_float(rdram, arg0, 0x148) * -20.0f);
        }
        break;
    }
    var_s1 = S32(D_800BA854);
    var_s5 = S32(D_800BA834);
    var_s4 = S32(D_800BA824);
    var_s0 = S32(D_800BA804);
    var_s3 = S32(D_800BA7F0);
    var_s2 = arg0;
    var_s6 = arg0 + 0x30;
    do {
        frame.call(func_800142F8, var_s0, var_s4, var_s2);
        frame.call(func_80019F60, var_s5, var_s6);
        result1 = frame.call_float(func_8001A090, var_s1, var_s0);
        temp_f16 = result1 * 16.0f;
        var_s1 += 0x18A0;
        var_s3 += 0x18A0;
        var_s0 += 0x18A0;
        var_s4 += 0x18A0;
        var_s2 += 0x4C;
        var_s5 += 0x18A0;
        var_s6 += 0x4C;
        store_float(rdram, var_s3, -0x1524, temp_f16);
    } while (var_s1 != S32(D_800BF234));
}

extern "C" void func_8005BE5C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_s1 = 0;
    const int32_t temp_s0 = MEM_W(0x174, arg0);
    if (temp_s0 == 0 || (temp_s1 = frame.call(func_800563F0, temp_s0), S32(frame.call(func_800563F0, arg1)) != temp_s1) || uint8_t(arg3) != 0) {
        int32_t var_s4 = 0;
        int32_t var_a1 = MEM_W(0x1d8, arg0);
        int32_t var_s0 = 1;
        int32_t var_s2 = arg0 + 4;
        if (var_a1 >= 2) {
            do {
                const int32_t temp_s1_2 = frame.call(func_800563F0, MEM_W(0x178, var_s2));
                const int32_t result1 = frame.call(func_800563F0, arg1);
                if (result1 == temp_s1_2) {
                    MEM_W(0x1d8, arg0) = var_s0 + 1;
                    var_s4 = 1;
                }
                var_a1 = MEM_W(0x1d8, arg0);
                ++var_s0;
                var_s2 += 4;
            } while (var_s0 < var_a1);
        }
        const int32_t temp_t8 = var_a1 - 1;
        if (var_a1 >= 3) {
            MEM_W(0x1d8, arg0) = temp_t8;
            var_a1 = temp_t8;
        }
        if (var_s4 == 0) {
            MEM_W(0x1a8, arg0 + var_a1 * 4) = arg2;
            MEM_W(0x178, arg0 + MEM_W(0x1d8, arg0) * 4) = arg1;
            var_a1 = MEM_W(0x1d8, arg0) + 1;
            MEM_W(0x1d8, arg0) = var_a1;
        }
        if (var_a1 >= 0xC) {
            frame.call(func_8006F63C, D_8009F8F0, var_a1);
        }
        if (MEM_W(0x158, arg0) != 1) {
            frame.call(func_8005C038, arg0, arg1, uint8_t(arg3));
            MEM_W(0x1dc, arg0) = arg2;
            frame.call(func_8005C2B8, arg0);
        }
    }
}

extern "C" void func_8005BFB8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x158, arg0);
}

extern "C" void func_8005BFC4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_v0 = MEM_W(0x158, arg0);
    int32_t var_v1 = temp_v0 != 3;
    if (var_v1 != 0) {
        var_v1 = temp_v0 != 4;
    }
    ctx->r2 = var_v1 & 0xFF;
}

extern "C" void func_8005BFEC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80030DF8, MEM_W(0x14c, arg0) * 0x18A0 + S32(D_800BA7F0), arg1);
}
