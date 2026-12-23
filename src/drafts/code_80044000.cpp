#include "drafts.h"

extern "C" void func_80044070(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s1 = 0x3C;
    int32_t var_s0 = S32(D_800929A0);
    int32_t var_s2 = 0x3C;
    do {
        const int32_t temp_a0 = var_s1 & 0xFFFF;
        ++var_s1;
        frame.call(func_800427B8, temp_a0, MEM_W(0, var_s0));
        ++var_s2;
        var_s0 += 8;
    } while (var_s2 != 0x92);
}

extern "C" void func_800440DC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80042680);
    MEM_B(0, D_80092978) = 1;
    frame.call(func_80044070);
    frame.call(func_80044130, 0);
    MEM_W(0, D_8009297C) = 0x40;
    MEM_W(0, D_800927A4) = 0x40;
    MEM_W(0, D_800927A0) = 0;
}

extern "C" void func_80044130(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_v0 = 0, var_a3 = 0;
    var_a3 = arg0;
    if (var_a3 == -1) {
        if (MEM_W(0, D_80092994) != -1) {
            var_a3 = MEM_W(0, D_80092994);
            goto block_4;
        }
    } else {
        MEM_W(0, D_80092994) = var_a3;
block_4:;
        temp_v0 = var_a3 * 4;
        MEM_W(0, S32(D_800DE620)) = 0xC0F890;
        MEM_W(4, S32(D_800DE620)) = MEM_W(0, S32(D_800928E0) + temp_v0);
        MEM_W(8, S32(D_800DE620)) = MEM_W(0, S32(D_8009292C) + temp_v0);
        frame.call(osSendMesg_recomp, D_800CA5A8, D_800DE620, 1);
        frame.call(osRecvMesg_recomp, D_800CA5C8, 0, 1);
        frame.call(func_800423B4);
    }
}

extern "C" void func_800441D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_v0 = 0, var_a3 = 0;
    var_a3 = arg0;
    if (var_a3 == -1) {
        if (MEM_W(0, D_80092994) != -1) {
            var_a3 = MEM_W(0, D_80092994);
            goto block_4;
        }
    } else {
        MEM_W(0, D_80092994) = var_a3;
block_4:;
        temp_v0 = var_a3 * 4;
        MEM_W(0, S32(D_800DE620)) = 0xC0F890;
        MEM_W(4, S32(D_800DE620)) = MEM_W(0, S32(D_800928E0) + temp_v0);
        MEM_W(8, S32(D_800DE620)) = MEM_W(0, S32(D_8009292C) + temp_v0);
        frame.call(osSendMesg_recomp, D_800CA5A8, D_800DE620, 1);
    }
}

extern "C" void func_80044264(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t result1 = frame.call(osRecvMesg_recomp, D_800CA5C8, 0, 0);
    if (result1 == -1) {
        ctx->r2 = 0;
        return;
    }
    frame.call(func_800423B4);
    ctx->r2 = 1;
}

extern "C" void func_800442B0(uint8_t* rdram, recomp_context* ctx) {
    int32_t temp_a1 = 0, var_a0 = 0, var_a2 = 0, var_v0 = 0, temp_a0 = 0, var_t5 = 0, temp_a1_2 = 0, temp_a2 = 0, temp_t0 = 0, var_a3 = 0, temp_t7 = 0, temp_v1 = 0;
    var_v0 = 0;
    do {
        temp_v1 = S32(D_80092980) + var_v0 * 6;
        var_a0 = MEM_H(4, temp_v1);
        temp_a1 = MEM_H(2, temp_v1);
        temp_a2 = var_a0 - temp_a1;
        var_a3 = -temp_a2;
        if (float(temp_a2) >= 0.0f) {
            var_a3 = temp_a2;
        }
        temp_t0 = var_a3 / 8;
        var_a2 = int16_t(temp_t0);
        if (int16_t(temp_t0) == 0) {
            var_a2 = 1;
        }
        temp_t7 = MEM_HU(0, temp_v1);
        switch (temp_t7) {
        case 5:
            temp_a0 = MEM_W(0, S32(D_8009298C) + var_v0 * 4);
            temp_a1_2 = MEM_W(0, temp_a0);
            if (temp_a1_2 != 0) {
                MEM_W(0, temp_a0) = temp_a1_2 - 1;
            }
            MEM_H(2, temp_v1) = 0;
            break;
        case 4:
            MEM_W(0, MEM_W(0, S32(D_8009298C) + var_v0 * 4)) = 0;
            MEM_H(2, temp_v1) = 0;
            break;
        case 3:
            MEM_W(0, MEM_W(0, S32(D_8009298C) + var_v0 * 4)) = var_a0;
            MEM_H(2, temp_v1) = MEM_H(4, temp_v1);
            break;
        case 0:
            MEM_H(4, temp_v1) = int16_t(temp_a1);
            MEM_W(0, MEM_W(0, S32(D_8009298C) + var_v0 * 4)) = int16_t(temp_a1);
            break;
        case 2:
            if (var_a0 > 0) {
                MEM_H(4, temp_v1) = int16_t(var_a0 - int16_t(var_a0 / 8));
                var_a0 = MEM_H(4, temp_v1);
            }
            var_t5 = MEM_W(0, S32(D_8009298C) + var_v0 * 4);
block_22:;
            MEM_W(0, var_t5) = var_a0;
            break;
        case 1:
            if (var_a0 < temp_a1) {
                MEM_H(4, temp_v1) = int16_t(var_a0 + var_a2);
                goto block_20;
            }
            if (temp_a1 < var_a0) {
                MEM_H(4, temp_v1) = int16_t(var_a0 - var_a2);
block_20:;
                var_a0 = MEM_H(4, temp_v1);
            }
            var_t5 = MEM_W(0, S32(D_8009298C) + var_v0 * 4);
            goto block_22;
        }
        var_v0 = int16_t(var_v0 + 1);
    } while (var_v0 < 2);
}

extern "C" void func_80044468(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t temp_v0 = int16_t(arg0) * 6 + S32(D_80092980);
    MEM_H(0, temp_v0) = int16_t(arg1);
    if (int16_t(arg2) != -1) {
        MEM_H(2, temp_v0) = int16_t(arg2);
    }
}

extern "C" void func_800444BC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800440DC);
    frame.call(func_80044468, 0, 0, 0x20);
    frame.call(func_80044468, 1, 0, 0x40);
    frame.call(func_800442B0);
}

extern "C" void func_80044504(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0, frame.local(0x1C)) = uint16_t(arg0);
    frame.call(func_80042880, uint16_t(arg0), uint16_t(arg1), 0, arg3);
    frame.call(func_80042A44, MEM_HU(0, frame.local(0x1E)), arg3 >> 1);
    frame.call(func_80042A8C, MEM_HU(0, frame.local(0x1E)), uint16_t(arg2), uint16_t(arg2));
}

extern "C" void func_80044564(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0, frame.local(0x1C)) = uint16_t(arg0);
    frame.call(func_80042880, uint16_t(arg0), uint16_t(arg1), 1, arg3);
    frame.call(func_80042A44, MEM_HU(0, frame.local(0x1E)), arg3 >> 1);
    frame.call(func_80042A8C, MEM_HU(0, frame.local(0x1E)), uint16_t(arg2), uint16_t(arg2));
}

extern "C" void func_800445C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80042A44, int16_t(arg0) & 0xFFFF, 0);
}

extern "C" void func_80044F60(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_8007D794) != 0 && MEM_BU(0, D_800DE995) != 0) {
        frame.call(func_80046A04, 0);
    }
}

extern "C" void func_80044FA8(uint8_t* rdram, recomp_context* ctx) {
    if (MEM_W(0, D_8007D794) != 0) {
    }
}

extern "C" void func_80044FC8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_s0 = 0;
    if (MEM_W(0, D_8007D794) != 0) {
        frame.call(func_800241C0);
        if (MEM_W(0, D_8007E578) == 1 != MEM_W(0, D_80099C60)) {
            MEM_W(0, D_80099C60) = MEM_W(0, D_8007E578) == 1;
            if (MEM_W(0, D_80099C60) != 0) {
                MEM_W(0, D_800DE988) = 0x1E;
            } else {
                MEM_W(0, D_800DE988) = 0x5A;
            }
            if (MEM_W(0, D_80099C60) != 0) {
                MEM_W(0, D_800DE98C) = 0x61;
            } else {
                MEM_W(0, D_800DE98C) = 0x5F;
            }
            if (MEM_W(0, D_80099C60) != 0) {
                var_s0 = S32(D_8009D640);
            } else {
                var_s0 = S32(D_8009D648);
            }
            frame.call(func_80050E24, S32(D_800DE630) + 0x1F8, 9, var_s0);
        }
        frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
        frame.call(func_8006D22C, D_800DE968, MEM_W(0, D_800DE98C), MEM_W(0, D_800DE988), 0, 0x82);
        frame.call(func_8006D22C, D_800DE968, MEM_W(0, D_800DE98C), MEM_W(0, D_800DE988) + 0x16, 0, 0x82);
        frame.call(func_8006D22C, D_800DE968, MEM_W(0, D_800DE98C), MEM_W(0, D_800DE988) + 0x2C, 0, 0x82);
        frame.call(func_8006C9C4, D_800DE948, 0x98, 0xBD, 0xD9);
        frame.call(func_8006D22C, D_800DE948, MEM_W(0, D_800DE98C), MEM_W(0, D_800DE988) - 2, 0, 0x83);
        frame.call(func_8006C9C4, D_800DE948, 3, 0x16, 0x2E);
        frame.call(func_8006D22C, D_800DE948, MEM_W(0, D_800DE98C), MEM_W(0, D_800DE988) - 1, 0, 0x82);
        frame.call(func_8006C9C4, D_800DE948, 0x70, 0x8A, 0xA0);
        frame.call(func_8006D22C, D_800DE948, MEM_W(0, D_800DE98C), MEM_W(0, D_800DE988) + 0x41, 0, 0x83);
        frame.call(func_8006CA7C, D_800DE948, MEM_W(0, D_800DE98C), MEM_W(0, D_800DE988) - 1, 1, 0x43);
        frame.call(func_8006CA7C, D_800DE948, MEM_W(0, D_800DE98C) + 0x82, MEM_W(0, D_800DE988) - 1, 1, 0x43);
        if (MEM_BU(0, D_800DE994) == 0) {
            if ((MEM_W(0, D_800923E4) == 0 || MEM_W(0, D_800923E4) == 8 || MEM_W(0, D_800923E4) == 9 || MEM_W(0, D_800923E4) == 1) && MEM_W(0, D_800923E8) == 0) {
                frame.call(func_80051028, D_800DE630, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 5);
                frame.call(func_80051028, S32(D_800DE630) + 0x70, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x10);
                frame.call(func_80051028, S32(D_800DE630) + 0x188, MEM_W(0, D_800DE98C) + 0x6A, MEM_W(0, D_800DE988) + 0x10);
                frame.call(func_80051028, S32(D_800DE630) + 0xA8, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x1B);
                frame.call(func_80051028, S32(D_800DE630) + 0x1C0, MEM_W(0, D_800DE98C) + 0x6A, MEM_W(0, D_800DE988) + 0x1B);
                frame.call(func_80051028, S32(D_800DE630) + 0xE0, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x26);
                frame.call(func_80051028, S32(D_800DE630) + 0x1F8, MEM_W(0, D_800DE98C) + 0x5B, MEM_W(0, D_800DE988) + 0x26);
                frame.call(func_80051028, S32(D_800DE630) + 0x118, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x31);
                return;
            }
            if (MEM_W(0, D_800923E8) == 0) {
                frame.call(func_80051028, D_800DE630, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 2);
                frame.call(func_80051028, S32(D_800DE630) + 0x38, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0xC);
                frame.call(func_80051028, S32(D_800DE630) + 0x150, MEM_W(0, D_800DE98C) + 0x6A, MEM_W(0, D_800DE988) + 0xC);
                frame.call(func_80051028, S32(D_800DE630) + 0x70, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x16);
                frame.call(func_80051028, S32(D_800DE630) + 0x188, MEM_W(0, D_800DE98C) + 0x6A, MEM_W(0, D_800DE988) + 0x16);
                frame.call(func_80051028, S32(D_800DE630) + 0xA8, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x20);
                frame.call(func_80051028, S32(D_800DE630) + 0x1C0, MEM_W(0, D_800DE98C) + 0x6A, MEM_W(0, D_800DE988) + 0x20);
                frame.call(func_80051028, S32(D_800DE630) + 0xE0, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x2A);
                frame.call(func_80051028, S32(D_800DE630) + 0x1F8, MEM_W(0, D_800DE98C) + 0x5B, MEM_W(0, D_800DE988) + 0x2A);
                frame.call(func_80051028, S32(D_800DE630) + 0x118, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x34);
            } else {
                frame.call(func_80051028, D_800DE630, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 7);
                frame.call(func_80051028, S32(D_800DE630) + 0x70, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x15);
                frame.call(func_80051028, S32(D_800DE630) + 0x188, MEM_W(0, D_800DE98C) + 0x6A, MEM_W(0, D_800DE988) + 0x15);
                frame.call(func_80051028, S32(D_800DE630) + 0xA8, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x23);
                frame.call(func_80051028, S32(D_800DE630) + 0x1C0, MEM_W(0, D_800DE98C) + 0x6A, MEM_W(0, D_800DE988) + 0x23);
                frame.call(func_80051028, S32(D_800DE630) + 0xE0, MEM_W(0, D_800DE98C) + 5, MEM_W(0, D_800DE988) + 0x31);
                frame.call(func_80051028, S32(D_800DE630) + 0x1F8, MEM_W(0, D_800DE98C) + 0x5B, MEM_W(0, D_800DE988) + 0x31);
            }
        } else {
            ++MEM_W(0, D_80092C54);
            if (MEM_W(0, D_80092C54) >= 4) {
                MEM_W(0, D_80092C54) = 0;
            }
            if (MEM_W(0, D_80092C54) == 1) {
                frame.call(func_80050FC4, MEM_W(0, D_800DE940) * 0x38 + 0x230 + S32(D_800DE630), 0xFF, 0x9C, 0x19);
            }
            if (MEM_W(0, D_80092C54) == 0) {
                frame.call(func_80050FC4, MEM_W(0, D_800DE940) * 0x38 + 0x230 + S32(D_800DE630), 0xC8, 0xC8, 0xC8);
            }
            frame.call(func_80051114, S32(D_800DE630) + 0x2A0, MEM_W(0, D_800DE988) + 0xA, 0);
            frame.call(func_80051028, S32(D_800DE630) + 0x230, 0x7D, MEM_W(0, D_800DE988) + 0x25);
            frame.call(func_80051028, S32(D_800DE630) + 0x268, 0xAF, MEM_W(0, D_800DE988) + 0x25);
        }
    }
}

extern "C" void func_800461C8(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007D794) = MEM_W(0, D_80092C50);
    if (MEM_W(0, D_8007D794) != 0) {
    }
}

extern "C" void func_800461F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_at = 0, temp_t3 = 0;
    MEM_W(0, D_80092C50) = MEM_W(0, D_8007D794) == 0;
    if (MEM_W(0, D_80092C50) != 0) {
        MEM_W(0, D_80092C58) = arg0;
        MEM_W(0, D_800DE940) = 0;
        MEM_W(0, D_800DE990) = 0;
        if (MEM_W(0, D_800923E8) != 0) {
            MEM_W(0, D_800DE998) = 5;
        } else {
            MEM_W(0, D_800DE998) = 6;
        }
        frame.call(func_8004654C);
        int32_t sp24 = 0;
        if (sp24 < 0xE) {
            do {
                frame.call(func_80050FC4, sp24 * 0x38 + S32(D_800DE630), 0xC8, 0xC8, 0xC8);
                const int32_t temp_t7 = sp24 + 1;
                temp_at = temp_t7 < 0xE;
                sp24 = temp_t7;
            } while (temp_at != 0);
        }
        frame.call(func_80050FC4, D_800DE630, 0xFF, 0x9C, 0x19);
        sp24 = 0;
        if (MEM_W(0, D_80080D94) > 0) {
            do {
                frame.call(func_80003658, sp24 * 0x7C + S32(D_800B7400), 0x10);
                temp_t3 = sp24 + 1;
                sp24 = temp_t3;
            } while (temp_t3 < MEM_W(0, D_80080D94));
        }
    } else {
        MEM_W(0, D_80092C58) = -1;
    }
}

extern "C" void func_80046374(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(0, D_8007D794) = 0;
    MEM_W(0, D_80092C50) = 0;
    MEM_W(0, D_80092C58) = -1;
    MEM_W(0, D_80099C60) = MEM_W(0, D_8007E578) == 1;
    if (MEM_W(0, D_80099C60) != 0) {
        MEM_W(0, D_800DE988) = 0x1E;
    } else {
        MEM_W(0, D_800DE988) = 0x59;
    }
    if (MEM_W(0, D_80099C60) != 0) {
        MEM_W(0, D_800DE98C) = 0x61;
    } else {
        MEM_W(0, D_800DE98C) = 0x5F;
    }
    frame.call(func_80050710, 8, 8);
    frame.call(func_80050810, 0, 0, 0, 0xE, 8);
    const int32_t result1 = frame.call(func_800020B0, 0xA0E240);
    const int32_t result2 = frame.call(func_8003C9DC, result1);
    frame.call(func_8006CA34, D_800DE968, result2);
    const int32_t result3 = frame.call(func_8003C9DC, 0x9B2890 - 0x9B27F0);
    frame.call(func_8006CA34, D_800DE948, result3);
    const int32_t result4 = frame.call(func_8006CA28, D_800DE968);
    frame.call(func_80002200, result4, 0xA0E240, 0);
    frame.call(func_8006C910, D_800DE968, 0xC0, 0x16, 1);
    frame.call(func_8006C9C4, D_800DE968, 0, 0, 0);
    const int32_t result5 = frame.call(func_8006CA28, D_800DE948);
    frame.call(func_80002060, result5, 0x9B27F0, 0x9B2890, 0);
    frame.call(func_8006C910, D_800DE948, 0x130, 1, 1);
    frame.call(func_8004654C);
}

extern "C" void func_80046900(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_800DE940) = 0;
    MEM_B(0, D_800DE994) = 1;
    frame.call(func_80050E24, S32(D_800DE630) + 0x230, 0xA, D_8009D738);
    frame.call(func_80050E24, S32(D_800DE630) + 0x268, 0xB, D_8009D73C);
    switch (U32(MEM_W(0, D_800923E4))) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
        frame.call(func_80050E24, S32(D_800DE630) + 0x2A0, 0xC, D_8009D740);
        break;
    case 2:
        frame.call(func_80050E24, S32(D_800DE630) + 0x2A0, 0xC, D_8009D750);
        break;
    default:
        break;
    }
    frame.call(func_80050FC4, S32(D_800DE630) + 0x230, 0xFF, 0x9C, 0x19);
}

extern "C" void func_80046A04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    MEM_B(0, D_800DE995) = 0;
    switch (MEM_W(0, D_800DE940)) {
    case 2:
        if (uint8_t(arg0) != 0) {
            if (MEM_W(0, D_80099970) > 0) {
                frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
                MEM_W(0, D_80099970) -= 1;
                if (MEM_W(0, D_80099970) == 0) {
                    frame.call(func_800217CC);
                }
            }
        } else if (MEM_W(0, D_80099970) < 9) {
            frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
            ++MEM_W(0, D_80099970);
            if (MEM_W(0, D_80099970) == 1) {
                frame.call(func_80021850);
            }
        }
        MEM_W(0, D_800927A4) = MEM_W(0, D_80099970) * 7;
        frame.call(func_80074274, S32(frame.local(0x28)), D_8009D760, MEM_W(0, D_80099970));
        frame.call(func_80050E24, S32(D_800DE630) + 0x188, 7, S32(frame.local(0x28)));
        break;
    case 3:
        if (uint8_t(arg0) != 0) {
            if (MEM_W(0, D_80099974) > 0) {
                MEM_W(0, D_80099974) -= 1;
                frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
            }
        } else if (MEM_W(0, D_80099974) < 9) {
            ++MEM_W(0, D_80099974);
            frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
        }
        MEM_W(0, D_8009297C) = MEM_W(0, D_80099974) * 7;
        frame.call(func_80074274, S32(frame.local(0x28)), D_8009D764, MEM_W(0, D_80099974));
        frame.call(func_80050E24, S32(D_800DE630) + 0x1C0, 8, S32(frame.local(0x28)));
        break;
    case 4:
        frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
        if (MEM_W(0, D_80099C60) != 0) {
            MEM_B(0, D_80099981) = 0x4C;
        } else {
            MEM_B(0, D_80099981) = 0x4E;
        }
        if (MEM_BU(0, D_80099981) == 0x4C) {
            MEM_B(0, D_80099981) = 0x4E;
            MEM_W(0, frame.local(0x24)) = 0;
        } else {
            MEM_B(0, D_80099981) = 0x4C;
            MEM_W(0, frame.local(0x24)) = 1;
        }
        frame.call(func_8000FBE0, MEM_W(0, frame.local(0x24)), MEM_W(0, D_8007E574) / 2);
        break;
    }
}

extern "C" void func_80046D00(uint8_t* rdram, recomp_context* ctx) {
    if (MEM_W(0, D_80092CB0) != 0) {
    }
}

extern "C" void func_80046D20(uint8_t* rdram, recomp_context* ctx) {
    if (MEM_W(0, D_80092CB0) != 0) {
    }
}
