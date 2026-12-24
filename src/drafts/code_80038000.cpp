#include "drafts.h"

extern "C" void func_800380A4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80037F20, S32(0x80025410));
    frame.call(func_80037F20, S32(0x8002703c));
    frame.call(func_80037F20, S32(0x80026208));
}

extern "C" void func_800380E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    const int32_t temp_a0 = arg0 & 0xFF;
    copy_words(rdram, S32(frame.local(0x4)), S32(D_80092420), 0x3C);
    MEM_W(0x3c, S32(frame.local(0x4))) = MEM_W(0x3c, S32(D_80092420));
    MEM_H(0x40, S32(frame.local(0x4))) = MEM_HU(0x40, S32(D_80092420));
    if (temp_a0 < 0x42) {
        ctx->r2 = MEM_BU(4, frame.local(0) + temp_a0);
        return;
    }
    ctx->r2 = 0x2A;
}

extern "C" void func_80038164(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0;
    frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009C8C0);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009C8CC);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x700, 0x20, D_8009C8E8);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x738, 0x21, D_8009C908);
    int32_t sp1C = 0x1E;
    if (sp1C < 0x22) {
        do {
            frame.call(func_80050FC4, sp1C * 0x38 + S32(D_800C6D40), 0xFF, 0x9C, 0x19);
            const int32_t temp_t2 = sp1C + 1;
            temp_at = temp_t2 < 0x22;
            sp1C = temp_t2;
        } while (temp_at != 0);
    }
}

extern "C" void func_8003824C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0;
    frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009C920);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009C93C);
    int32_t sp1C = 0x1E;
    if (sp1C < 0x20) {
        do {
            frame.call(func_80050FC4, sp1C * 0x38 + S32(D_800C6D40), 0xFF, 0x9C, 0x19);
            const int32_t temp_t2 = sp1C + 1;
            temp_at = temp_t2 < 0x20;
            sp1C = temp_t2;
        } while (temp_at != 0);
    }
}

extern "C" void func_800382FC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0;
    frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009C954);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009C960);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x700, 0x20, D_8009C97C);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x738, 0x21, D_8009C994);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x770, 0x22, D_8009C9A8);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x7A8, 0x23, D_8009C9B4);
    int32_t sp1C = 0x1E;
    if (sp1C < 0x22) {
        do {
            frame.call(func_80050FC4, sp1C * 0x38 + S32(D_800C6D40), 0xFF, 0x9C, 0x19);
            const int32_t temp_t2 = sp1C + 1;
            temp_at = temp_t2 < 0x22;
            sp1C = temp_t2;
        } while (temp_at != 0);
    }
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x770, 0xAF, 0xAF, 0xAF);
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x7A8, 0xAF, 0xAF, 0xAF);
}

extern "C" void func_80038454(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    frame.call(func_8002C3B8, D_800B7400);
    frame.call(func_8000351C, D_800B7400);
    const int32_t sp3C = frame.call(func_80003658, D_800B7400, 0x4000);
    const int32_t sp38 = frame.call(func_80003658, D_800B7400, 0x10);
    const int32_t sp34 = frame.call(func_80003658, D_800B7400, 8);
    const int32_t sp30 = frame.call(func_80003658, D_800B7400, 2);
    if (sp3C != 0 || sp38 != 0) {
        ctx->r2 = S32(MEM_W(0, D_80092468) + 1);
        return;
    }
    if (sp34 != 0 || sp30 != 0) {
        frame.call(func_80050FC4, MEM_W(0, D_80092468) * 0x38 + 0x770 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
        MEM_W(0, D_80092468) = MEM_W(0, D_80092468) == 0;
    }
    frame.call(func_80024038);
    frame.call(func_80024094);
    frame.call(func_80024D38);
    frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
    if (MEM_BU(0, D_80092464) != 0) {
        frame.call(func_80050FC4, MEM_W(0, D_80092468) * 0x38 + 0x770 + S32(D_800C6D40), 0x64, 0x64, 0x64);
    } else {
        frame.call(func_80050FC4, MEM_W(0, D_80092468) * 0x38 + 0x770 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
    }
    MEM_B(0, D_80092464) = MEM_BU(0, D_80092464) == 0;
    frame.call(func_8002430C, 0, 0, 0);
    frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
    frame.call(func_80038B3C, 0x4B, 4);
    frame.call(func_80051114, S32(D_800C6D40) + 0x770, 0x87, 0);
    frame.call(func_80051114, S32(D_800C6D40) + 0x7A8, 0x91, 0);
    frame.call(func_80024FCC);
    ctx->r2 = 0;
}

extern "C" void func_800386C0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0;
    frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009C9C0);
    frame.call(func_80074274, S32(frame.local(0x20)), D_8009C9DC, MEM_W(0, D_80092414) + 1);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, S32(frame.local(0x20)));
    frame.call(func_80050E24, S32(D_800C6D40) + 0x700, 0x20, D_8009C9FC);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x738, 0x21, D_8009CA18);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x770, 0x22, D_8009CA28);
    MEM_W(0, frame.local(0x1C)) = 0x1E;
    if (MEM_W(0, frame.local(0x1C)) < 0x22) {
        do {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x1C)) * 0x38 + S32(D_800C6D40), 0xFF, 0x9C, 0x19);
            const int32_t temp_t2 = MEM_W(0, frame.local(0x1C)) + 1;
            temp_at = temp_t2 < 0x22;
            MEM_W(0, frame.local(0x1C)) = temp_t2;
        } while (temp_at != 0);
    }
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x770, 0xAF, 0xAF, 0xAF);
}

extern "C" void func_800387F8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_8002C3B8, D_800B7400);
    const int32_t sp34 = frame.call(func_80003658, D_800B7400, 0x4000);
    const int32_t sp30 = frame.call(func_80003658, D_800B7400, 0x10);
    if (sp34 != 0 || sp30 != 0) {
        ctx->r2 = 1;
        return;
    }
    frame.call(func_80024038);
    frame.call(func_80024094);
    frame.call(func_80024D38);
    frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
    if (MEM_BU(0, D_8009246C) != 0) {
        frame.call(func_80050FC4, S32(D_800C6D40) + 0x770, 0x64, 0x64, 0x64);
    } else {
        frame.call(func_80050FC4, S32(D_800C6D40) + 0x770, 0xAF, 0xAF, 0xAF);
    }
    MEM_B(0, D_8009246C) = MEM_BU(0, D_8009246C) == 0;
    frame.call(func_8002430C, 0, 0, 0);
    frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
    frame.call(func_80038B3C, 0x37, 4);
    frame.call(func_80051114, S32(D_800C6D40) + 0x770, 0x87, 0);
    frame.call(func_80024FCC);
    ctx->r2 = 0;
}

extern "C" void func_8003897C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t sp2C = 0;
    sp2C = 1;
    frame.call(func_8002C250, D_800B7400);
    frame.call(func_80024038);
    frame.call(func_80024094);
    frame.call(func_80024D38);
    frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
    switch (arg0) {
    case 0:
        frame.call(func_8002430C, 0, 0, 0);
        frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
        frame.call(func_80038B3C, 0x2D, 4);
        break;
    case 3:
        frame.call(func_8002430C, 0, 0, 0);
        frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
        frame.call(func_80038B3C, 0x19, 2);
        break;
    case 1:
        frame.call(func_8002430C, 0, 0, 0);
        frame.call(func_80051114, D_800C6D40, 0x64, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x38, 0x6E, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x70, 0x78, 0);
        break;
    default:
        frame.call(func_8002430C, 0, 0, 0);
        sp2C = 0;
        break;
    }
    frame.call(func_80024FCC);
    ctx->r2 = sp2C;
}

extern "C" void func_80038B3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_at = 0;
    const int32_t sp24 = (0xF0 - arg0) >> 1;
    frame.call(func_8006CCD4, D_800C7620, 0x32, sp24, 0, 0);
    frame.call(func_8006CCD4, D_800C7620, 0x32, sp24 + arg0, 0, 0);
    frame.call(func_8006CA7C, D_800C7620, 0x32, sp24, 1, arg0);
    frame.call(func_8006CA7C, D_800C7620, 0x10D, sp24, 1, arg0);
    int32_t sp20 = 0;
    if (sp20 < arg1) {
        do {
            frame.call(func_80051114, sp20 * 0x38 + 0x690 + S32(D_800C6D40), sp24 + sp20 * 0xA + 3, 0);
            const int32_t temp_t3 = sp20 + 1;
            temp_at = temp_t3 < arg1;
            sp20 = temp_t3;
        } while (temp_at != 0);
    }
}

extern "C" void func_80038C68(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t sp4 = 0, sp0 = 0, temp_t2 = 0, temp_t2_2 = 0;
    if (arg0 & 0xFF) {
        sp4 = MEM_W(0, D_80092414);
        if (sp4 >= 0) {
loop_2:;
            sp4 -= 1;
            temp_t2 = MEM_W(0, S32(D_800C77A8) + sp4 * 4);
            if (temp_t2 == 0 || temp_t2 == 2) {
            } else if (sp4 >= 0) {
                goto loop_2;
            }
        }
        if (sp4 >= 0) {
            MEM_W(0, D_80092414) = sp4;
            ctx->r2 = 1;
            return;
        }
        goto block_16;
    }
    sp0 = MEM_W(0, D_80092414);
    if (sp0 < 4) {
loop_10:;
        ++sp0;
        temp_t2_2 = MEM_W(0, S32(D_800C77A8) + sp0 * 4);
        if (temp_t2_2 == 0 || temp_t2_2 == 2) {
        } else if (sp0 < 4) {
            goto loop_10;
        }
    }
    if (sp0 < 4) {
        MEM_W(0, D_80092414) = sp0;
        ctx->r2 = 1;
        return;
    }
block_16:;
    ctx->r2 = 0;
}

extern "C" void func_80038DA4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0;
    int32_t sp18 = 0;
    const int32_t sp1C = frame.call(func_800720B0, MEM_W(0, D_80092414) * 0x68 + S32(D_800AAC98), MEM_W(0, D_80092418), D_800C77D8);
    if (sp1C == 0) {
        if (MEM_BU(0, S32(D_800C77E6) + sp18) != 0) {
            do {
                MEM_B(0, arg0 + sp18) = frame.call(func_800380E0, MEM_BU(0, S32(D_800C77E6) + sp18));
                ++sp18;
            } while (MEM_BU(0, S32(D_800C77E6) + sp18) != 0);
        }
        if (MEM_BU(0xa, S32(D_800C77D8)) != 0) {
            MEM_B(0, arg0 + sp18) = 0x2E;
            ++sp18;
            MEM_B(0, arg0 + sp18) = frame.call(func_800380E0, MEM_BU(0xa, S32(D_800C77D8)));
            ++sp18;
        }
    }
    if (sp18 < 0x14) {
        do {
            MEM_B(0, arg0 + sp18) = 0;
            const int32_t temp_t9 = sp18 + 1;
            temp_at = temp_t9 < 0x14;
            sp18 = temp_t9;
        } while (temp_at != 0);
    }
}

extern "C" void func_80038F0C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x60);
    frame.call(func_80038DA4, S32(frame.local(0x18)));
    frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009CA30);
    frame.call(func_80074274, S32(frame.local(0x2C)), D_8009CA44, S32(frame.local(0x18)));
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, S32(frame.local(0x2C)));
    frame.call(func_80050E24, S32(D_800C6D40) + 0x700, 0x20, D_8009CA48);
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x690, 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x6C8, 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x700, 0xFF, 0x9C, 0x19);
}

extern "C" void func_80038FEC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x70);
    frame.call(func_8002C3B8, D_800B7400);
    if (S32(frame.call(func_80003658, D_800B7400, 0x8000)) != 0) {
        MEM_W(0, frame.local(0x6C)) = 0;
        frame.call(func_80038DA4, S32(frame.local(0x58)));
        frame.call(func_80074274, S32(frame.local(0x24)), D_8009CA6C, S32(frame.local(0x58)));
        frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, S32(frame.local(0x24)));
        frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009CA70);
        frame.call(func_80050E24, S32(D_800C6D40) + 0x700, 0x20, D_8009CA84);
        if (S32(frame.call(func_800720B0, MEM_W(0, D_80092414) * 0x68 + S32(D_800AAC98), MEM_W(0, D_80092418), D_800C77F8)) != 0) {
            frame.call(func_8006F63C, D_8009CA9C);
        }
        if (S32(frame.call(func_800742D0, MEM_W(0, D_80092414) * 0x68 + S32(D_800AAC98), MEM_HU(0, D_800C7800), MEM_W(0, D_800C77FC), S32(D_800C77F8) + 0xE, S32(D_800C77F8) + 0xA)) != 0) {
            frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009CAC0);
            frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009CAD8);
        }
        if (MEM_W(0, frame.local(0x6C)) == 0) {
            do {
                frame.call(func_8002C3B8, D_800B7400);
                frame.call(func_80024038);
                frame.call(func_80024094);
                frame.call(func_80024D38);
                frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
                frame.call(func_8002430C, 0, 0, 0);
                frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
                frame.call(func_80038B3C, 0x23, 3);
                frame.call(func_80024FCC);
                MEM_W(0, frame.local(0x6C)) = frame.call(func_80003658, D_800B7400, 0x10);
            } while (MEM_W(0, frame.local(0x6C)) == 0);
        }
        ctx->r2 = 1;
        return;
    }
    if (S32(frame.call(func_80003658, D_800B7400, 0x20)) != 0) {
        ctx->r2 = 1;
        return;
    }
    frame.call(func_80024038);
    frame.call(func_80024094);
    frame.call(func_80024D38);
    frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
    frame.call(func_8002430C, 0, 0, 0);
    frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
    frame.call(func_80051114, S32(D_800C6D40) + 0x5E8, 0x32, 0);
    frame.call(func_80051114, S32(D_800C6D40) + 0x620, 0x3C, 0);
    frame.call(func_80038B3C, 0x23, 3);
    frame.call(func_80024FCC);
    ctx->r2 = 0;
}

extern "C" void func_80039318(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const int32_t result1 = frame.call(func_800734D0, MEM_W(0, D_80092414) * 0x68 + S32(D_800AAC98));
    const int32_t sp34 = result1 == 0;
    if (sp34 != 0) {
        frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009CADC);
    } else {
        frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009CAF0);
    }
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009CB00);
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x690, 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x6C8, 0xFF, 0x9C, 0x19);
    frame.call(func_8002C3B8, D_800B7400);
    int32_t sp30 = frame.call(func_80003658, D_800B7400, 0x10);
    if (sp30 == 0) {
        do {
            frame.call(func_80024038);
            frame.call(func_80024094);
            frame.call(func_80024D38);
            frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
            frame.call(func_8002430C, 0, 0, 0);
            frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
            frame.call(func_80038B3C, 0x19, 2);
            frame.call(func_80024FCC);
            frame.call(func_8002C3B8, D_800B7400);
            sp30 = frame.call(func_80003658, D_800B7400, 0x10);
        } while (sp30 == 0);
    }
}

extern "C" void func_800394EC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0;
    frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009CB14);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009CB34);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x700, 0x20, D_8009CB50);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x230, 0xA, D_8009CB74);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x268, 0x14, D_8009CB88);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x2A0, 0xB, D_8009CB98);
    int32_t sp1C = 0;
    if (sp1C < 3) {
        do {
            frame.call(func_80050FC4, sp1C * 0x38 + S32(D_800C6D40), 0xFF, 0x9C, 0x19);
            const int32_t temp_t1 = sp1C + 1;
            temp_at = temp_t1 < 3;
            sp1C = temp_t1;
        } while (temp_at != 0);
    }
}

extern "C" void func_80039608(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x80);
    int32_t temp_at = 0, temp_t2 = 0;
    frame.call(func_80050E24, S32(D_800C6D40) + 0x578, 0x19, D_8009CBAC);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x5B0, 0x1A, D_8009CBC4);
    frame.call(func_80074274, S32(frame.local(0x4C)), D_8009CBE4, MEM_W(0, D_80092414) + 1);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x5E8, 0x1B, S32(frame.local(0x4C)));
    frame.call(func_80050E24, S32(D_800C6D40) + 0x620, 0x1C, D_8009CC08);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009CC0C);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x7A8, 0x23, D_8009CC24);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009CC34);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x700, 0x20, D_8009CC48);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x738, 0x21, D_8009CC60);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x770, 0x22, D_8009CC68);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x7E0, 0x24, D_8009CC84);
    MEM_W(0, frame.local(0x48)) = 0x19;
    if (MEM_W(0, frame.local(0x48)) < 0x25) {
        do {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x48)) * 0x38 + S32(D_800C6D40), 0xFF, 0x9C, 0x19);
            temp_t2 = MEM_W(0, frame.local(0x48)) + 1;
            temp_at = temp_t2 < 0x25;
            MEM_W(0, frame.local(0x48)) = temp_t2;
        } while (temp_at != 0);
    }
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x6C8, 0xAF, 0xAF, 0xAF);
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x700, 0xAF, 0xAF, 0xAF);
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x738, 0xAF, 0xAF, 0xAF);
    frame.call(func_8002C3B8, D_800B7400);
    MEM_W(0, frame.local(0x44)) = frame.call(func_80003658, D_800B7400, 0x10);
    MEM_B(0, frame.local(0x43)) = 1;
    MEM_W(0, frame.local(0x3C)) = 0;
    MEM_B(0, frame.local(0x3B)) = 0;
    if (MEM_W(0, frame.local(0x44)) == 0) {
loop_3:;
        frame.call(func_8002C3B8, D_800B7400);
        frame.call(func_8000351C, D_800B7400);
        MEM_W(0, frame.local(0x44)) = frame.call(func_80003658, D_800B7400, 0x10);
        MEM_W(0, frame.local(0x34)) = frame.call(func_80003658, D_800B7400, 8);
        MEM_W(0, frame.local(0x30)) = frame.call(func_80003658, D_800B7400, 2);
        if (MEM_W(0, frame.local(0x30)) != 0) {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x3C)) * 0x38 + 0x6C8 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
            ++MEM_W(0, frame.local(0x3C));
            MEM_W(0, frame.local(0x3C)) = MEM_W(0, frame.local(0x3C)) % 3;
        }
        if (MEM_W(0, frame.local(0x34)) != 0) {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x3C)) * 0x38 + 0x6C8 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
            MEM_W(0, frame.local(0x3C)) += 2;
            MEM_W(0, frame.local(0x3C)) = MEM_W(0, frame.local(0x3C)) % 3;
        }
        frame.call(wdc_pfs_is_plug, D_800AAAB0, S32(frame.local(0x3B)));
        if (!(MEM_BU(0, frame.local(0x3B)) & (1 << MEM_W(0, D_80092414)))) {
            ctx->r2 = 2;
            return;
        }
        frame.call(func_80024038);
        frame.call(func_80024094);
        if (MEM_BU(0, frame.local(0x43)) != 0) {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x3C)) * 0x38 + 0x6C8 + S32(D_800C6D40), 0x64, 0x64, 0x64);
        } else {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x3C)) * 0x38 + 0x6C8 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
        }
        MEM_B(0, frame.local(0x43)) = MEM_BU(0, frame.local(0x43)) == 0;
        frame.call(func_80024D38);
        frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
        frame.call(func_8002430C, 0, 0, 0);
        frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
        frame.call(func_80038B3C, 0x87, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x578, 0x39, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x5B0, 0x43, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x5E8, 0x4D, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x620, 0x57, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x6C8, 0x61, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x690, 0x6B, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x7A8, 0x75, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x620, 0x7F, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x700, 0x89, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x620, 0x93, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x738, 0x9D, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x770, 0xA7, 0);
        frame.call(func_80051114, S32(D_800C6D40) + 0x7E0, 0xB1, 0);
        frame.call(func_80024FCC);
        if (MEM_W(0, frame.local(0x44)) != 0) {
            goto block_13;
        }
        goto loop_3;
    }
block_13:;
    ctx->r2 = MEM_W(0, frame.local(0x3C));
}

extern "C" void func_80039C00(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t sp2C = 0, temp_at = 0, temp_s0 = 0, temp_t3 = 0, temp_t6 = 0;
    frame.call(func_8006C9C4, D_800C7620, 0xFF, 0x9C, 0x19);
    sp2C = 0;
    if (sp2C < 4) {
        do {
            frame.call(func_8006CCD4, D_800C76A0, sp2C * 0x3C + 0x32, 0x14, 0, 0);
            if (MEM_BU(0, S32(D_80092410) + sp2C) == 0) {
                frame.call(func_8006D22C, D_800C7600, sp2C * 0x3C + 0x32, 0x14, 0, 0x20);
                frame.call(func_8006D22C, D_800C7600, sp2C * 0x3C + 0x32, 0x23, 0, 0x20);
            }
            temp_t6 = MEM_W(0, S32(D_800C77A8) + sp2C * 4);
            if (temp_t6 == 0 || temp_t6 == 2) {
                frame.call(func_8006CCD4, D_800C7680, sp2C * 0x3C + 0x32, 0x31, 0, 0);
            }
            if (MEM_W(0, S32(D_800C77A8) + sp2C * 4) == 1) {
                frame.call(func_8006CCD4, D_800C76C0, sp2C * 0x3C + 0x32, 0x31, 0, 0);
            }
            temp_t3 = sp2C + 1;
            temp_at = temp_t3 < 4;
            sp2C = temp_t3;
        } while (temp_at != 0);
    }
    temp_s0 = MEM_W(0, S32(D_800C77A8) + MEM_W(0, D_80092414) * 4);
    switch (temp_s0) {
    case 0:
    case 2:
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x13, 0, 0x20);
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x14, 0, 0x20);
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x42, 0, 0x20);
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x43, 0, 0x20);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x31, 0x13, 1, 0x31);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x13, 1, 0x31);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x51, 0x13, 1, 0x31);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x52, 0x13, 1, 0x31);
        break;
    case 3:
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x13, 0, 0x20);
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x14, 0, 0x20);
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x31, 0, 0x20);
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x32, 0, 0x20);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x31, 0x13, 1, 0x20);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x13, 1, 0x20);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x51, 0x13, 1, 0x20);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x52, 0x13, 1, 0x20);
        break;
    case 1:
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x13, 0, 0x20);
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x14, 0, 0x20);
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x45, 0, 0x20);
        frame.call(func_8006D22C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x46, 0, 0x20);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x31, 0x13, 1, 0x34);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x32, 0x13, 1, 0x34);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x51, 0x13, 1, 0x34);
        frame.call(func_8006CA7C, D_800C7620, MEM_W(0, D_80092414) * 0x3C + 0x52, 0x13, 1, 0x34);
        break;
    }
    frame.call(func_8006C9C4, D_800C7620, 0x98, 0xBD, 0xD9);
}

extern "C" void func_8003A384(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_at = 0;
    frame.call(func_80051114, S32(D_800C6D40) + 0x5E8, 0x48, 0);
    frame.call(func_80051028, S32(D_800C6D40) + 0x620, 0x23, 0x52);
    frame.call(func_80051028, S32(D_800C6D40) + 0x770, 0xBB, 0x52);
    frame.call(func_80051114, S32(D_800C6D40) + 0x7A8, 0x5C, 0);
    frame.call(func_80051028, S32(D_800C6D40) + 0x658, 0x2B, 0x66);
    frame.call(func_80051114, S32(D_800C6D40) + 0x690, 0x66, 0);
    frame.call(func_80051164, S32(D_800C6D40) + 0x6C8, 0x115, 0x66);
    frame.call(func_80051114, S32(D_800C6D40) + 0x700, 0xCD, 0);
    frame.call(func_80051114, S32(D_800C6D40) + 0x738, 0xD7, 0);
    const int32_t sp2C = MEM_W(0, D_80092418) - MEM_W(0, D_8009241C);
    if (MEM_BU(0, D_80092470) != 0) {
        frame.call(func_80050FC4, sp2C * 0x38 + S32(D_800C6D40), 0x64, 0x64, 0x64);
    } else {
        frame.call(func_80050FC4, sp2C * 0x38 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
    }
    MEM_B(0, D_80092470) = MEM_BU(0, D_80092470) == 0;
    int32_t sp28 = 0;
    if (sp28 < 9) {
        do {
            frame.call(func_80051028, sp28 * 0x38 + S32(D_800C6D40), 0x4B, sp28 * 0xA + 0x70);
            frame.call(func_80051164, sp28 * 0x38 + 0x1F8 + S32(D_800C6D40), 0x110, sp28 * 0xA + 0x70);
            frame.call(func_80051164, sp28 * 0x38 + 0x3F0 + S32(D_800C6D40), 0x42, sp28 * 0xA + 0x70);
            const int32_t temp_t8 = sp28 + 1;
            temp_at = temp_t8 < 9;
            sp28 = temp_t8;
        } while (temp_at != 0);
    }
}

extern "C" void func_8003A5F0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x68);
    int32_t temp_at = 0, temp_at_2 = 0, temp_at_3 = 0, temp_at_4 = 0, temp_t2 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t7 = 0;
    frame.call(func_80050E24, S32(D_800C6D40) + 0x5E8, 0x1B, D_8009CC90);
    frame.call(func_80074274, S32(frame.local(0x48)), D_8009CCB0, MEM_W(0, D_80092414) + 1);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x620, 0x1C, S32(frame.local(0x48)));
    frame.call(func_80050E24, S32(D_800C6D40) + 0x658, 0x1D, D_8009CCCC);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009CCD4);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009CCE0);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x700, 0x20, D_8009CCE8);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x738, 0x21, D_8009CD08);
    MEM_W(0, frame.local(0x44)) = 0;
    if (S32(frame.call(wdc_pfs_free_blocks, MEM_W(0, D_80092414) * 0x68 + S32(D_800AAC98), S32(frame.local(0x44)))) == 0) {
        frame.call(func_80074274, S32(frame.local(0x48)), D_8009CD20, MEM_W(0, frame.local(0x44)) >> 8);
    } else {
        frame.call(func_80074274, S32(frame.local(0x48)), D_8009CD30);
    }
    frame.call(func_80050E24, S32(D_800C6D40) + 0x770, 0x22, S32(frame.local(0x48)));
    frame.call(func_80050E24, S32(D_800C6D40) + 0x7A8, 0x23, D_8009CD50);
    MEM_W(0, frame.local(0x40)) = 0;
    if (MEM_W(0, frame.local(0x40)) < 9) {
        do {
            MEM_B(0, S32(D_800C7710) + (MEM_W(0, frame.local(0x40)) + MEM_W(0, D_8009241C))) = 1;
            MEM_W(0, frame.local(0x64)) = frame.call(func_800720B0, MEM_W(0, D_80092414) * 0x68 + S32(D_800AAC98), MEM_W(0, frame.local(0x40)) + MEM_W(0, D_8009241C), D_800C6D20);
            switch (MEM_W(0, frame.local(0x64))) {
            case 0:
                MEM_W(0, frame.local(0x28)) = 0;
                if (MEM_BU(0, S32(D_800C6D2E) + MEM_W(0, frame.local(0x28))) != 0) {
                    do {
                        MEM_B(0x2c, frame.local(0) + MEM_W(0, frame.local(0x28))) = frame.call(func_800380E0, MEM_BU(0, S32(D_800C6D2E) + MEM_W(0, frame.local(0x28))));
                        ++MEM_W(0, frame.local(0x28));
                    } while (MEM_BU(0, S32(D_800C6D2E) + MEM_W(0, frame.local(0x28))) != 0);
                }
                if (MEM_BU(0xa, S32(D_800C6D20)) != 0) {
                    MEM_B(0x2c, frame.local(0) + MEM_W(0, frame.local(0x28))) = 0x2E;
                    ++MEM_W(0, frame.local(0x28));
                    MEM_B(0x2c, frame.local(0) + MEM_W(0, frame.local(0x28))) = frame.call(func_800380E0, MEM_BU(0xa, S32(D_800C6D20)));
                    ++MEM_W(0, frame.local(0x28));
                }
                if (MEM_W(0, frame.local(0x28)) < 0x14) {
                    do {
                        MEM_B(0x2c, frame.local(0) + MEM_W(0, frame.local(0x28))) = 0;
                        temp_t6 = MEM_W(0, frame.local(0x28)) + 1;
                        temp_at_2 = temp_t6 < 0x14;
                        MEM_W(0, frame.local(0x28)) = temp_t6;
                    } while (temp_at_2 != 0);
                }
                frame.call(func_80074274, S32(frame.local(0x24)), D_8009CD6C, U32(MEM_W(0, S32(D_800C6D20))) >> 8);
                frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + 0x1F8 + S32(D_800C6D40), MEM_W(0, frame.local(0x40)) + 9, S32(frame.local(0x24)));
                frame.call(func_80074274, S32(frame.local(0x20)), D_8009CD70, MEM_W(0, D_8009241C) + MEM_W(0, frame.local(0x40)) + 1);
                frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800C6D40), MEM_W(0, frame.local(0x40)), S32(frame.local(0x2C)));
                frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + 0x3F0 + S32(D_800C6D40), MEM_W(0, frame.local(0x40)) + 0x12, S32(frame.local(0x20)));
                MEM_B(0, S32(D_800C7710) + (MEM_W(0, frame.local(0x40)) + MEM_W(0, D_8009241C))) = 0;
                break;
            case 1:
                break;
            case 2:
                break;
            case 4:
                break;
            case 3:
                break;
            case 5:
                frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800C6D40), MEM_W(0, frame.local(0x40)), D_8009CD74);
                frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + 0x1F8 + S32(D_800C6D40), MEM_W(0, frame.local(0x40)) + 9, D_8009CD7C);
                frame.call(func_80074274, S32(frame.local(0x1C)), D_8009CD80, MEM_W(0, D_8009241C) + MEM_W(0, frame.local(0x40)) + 1);
                frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + 0x3F0 + S32(D_800C6D40), MEM_W(0, frame.local(0x40)) + 0x12, S32(frame.local(0x1C)));
                break;
            default:
                break;
            }
            temp_t2 = MEM_W(0, frame.local(0x40)) + 1;
            temp_at = temp_t2 < 9;
            MEM_W(0, frame.local(0x40)) = temp_t2;
        } while (temp_at != 0);
    }
    MEM_W(0, frame.local(0x40)) = 0;
    do {
        frame.call(func_80050FC4, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
        temp_t6_2 = MEM_W(0, frame.local(0x40)) + 1;
        temp_at_3 = temp_t6_2 < 0x1B;
        MEM_W(0, frame.local(0x40)) = temp_t6_2;
    } while (temp_at_3 != 0);
    MEM_W(0, frame.local(0x40)) = 0x1B;
    do {
        frame.call(func_80050FC4, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800C6D40), 0xFF, 0x9C, 0x19);
        temp_t7 = MEM_W(0, frame.local(0x40)) + 1;
        temp_at_4 = temp_t7 < 0x24;
        MEM_W(0, frame.local(0x40)) = temp_t7;
    } while (temp_at_4 != 0);
}

extern "C" void func_8003AB80(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0, temp_at_2 = 0, temp_s0 = 0, temp_t3 = 0, temp_t6 = 0, temp_t8 = 0;
    MEM_B(0, frame.local(0x47)) = 0;
    MEM_W(0, frame.local(0x40)) = -1;
    frame.call(wdc_pfs_is_plug, D_800AAAB0, S32(frame.local(0x46)));
    MEM_W(0, frame.local(0x3C)) = 0;
    if (MEM_W(0, frame.local(0x3C)) < 4) {
        do {
            if (MEM_BU(0, frame.local(0x46)) & (1 << MEM_W(0, frame.local(0x3C)))) {
                if (MEM_W(0, S32(D_800C77A8) + MEM_W(0, frame.local(0x3C)) * 4) == 3) {
                    MEM_B(0, frame.local(0x47)) = 1;
                    MEM_W(0, frame.local(0x40)) = MEM_W(0, frame.local(0x3C));
                }
            } else if (MEM_W(0, S32(D_800C77A8) + MEM_W(0, frame.local(0x3C)) * 4) != 3) {
                MEM_B(0, frame.local(0x47)) = 1;
            }
            temp_t3 = MEM_W(0, frame.local(0x3C)) + 1;
            temp_at = temp_t3 < 4;
            MEM_W(0, frame.local(0x3C)) = temp_t3;
        } while (temp_at != 0);
    }
    if (MEM_BU(0, frame.local(0x47)) != 0) {
        frame.call(func_8003B984);
        if (MEM_W(0, frame.local(0x40)) != -1 && MEM_W(0, S32(D_800C77A8) + MEM_W(0, frame.local(0x40)) * 4) != 1) {
            MEM_W(0, D_80092414) = MEM_W(0, frame.local(0x40));
        } else {
            frame.call(func_8003B8DC);
        }
        frame.call(func_8003A5F0);
    }
    frame.call(func_8002C3B8, D_800B7400);
    frame.call(func_8000351C, D_800B7400);
    MEM_W(0, frame.local(0x38)) = frame.call(func_80003658, D_800B7400, 8);
    MEM_W(0, frame.local(0x34)) = frame.call(func_80003658, D_800B7400, 2);
    MEM_W(0, frame.local(0x30)) = frame.call(func_80003658, D_800B7400, 0x10);
    MEM_W(0, frame.local(0x2C)) = frame.call(func_80003658, D_800B7400, 0x8000);
    if (S32(frame.call(func_80003658, D_800B7400, 4)) != 0 && S32(frame.call(func_80038C68, 1)) != 0) {
        frame.call(func_8003A5F0);
    }
    if (S32(frame.call(func_80003658, D_800B7400, 1)) != 0 && S32(frame.call(func_80038C68, 0)) != 0) {
        frame.call(func_8003A5F0);
    }
    MEM_W(0, frame.local(0x3C)) = 0;
    do {
        if (MEM_W(0, S32(D_800B7428) + MEM_W(0, frame.local(0x3C)) * 0x7C) != 0) {
            MEM_B(0, S32(D_80092410) + MEM_W(0, frame.local(0x3C))) = 0;
        } else {
            MEM_B(0, S32(D_80092410) + MEM_W(0, frame.local(0x3C))) = 1;
        }
        temp_t6 = MEM_W(0, frame.local(0x3C)) + 1;
        temp_at_2 = temp_t6 < 4;
        MEM_W(0, frame.local(0x3C)) = temp_t6;
    } while (temp_at_2 != 0);
    MEM_W(0, D_8007ED78) = 0;
    if (MEM_W(0xf8, S32(D_800B7400)) & 0x400) {
        frame.call(func_800032B0, S32(D_800B7400) + 0xF8, 0x400);
        MEM_W(0, D_8007ED78) = 1;
    }
    if (MEM_W(0, S32(D_800C77A8) + MEM_W(0, D_80092414) * 4) == 0) {
        if (MEM_W(0, frame.local(0x34)) != 0 && MEM_W(0, D_80092418) < 0xF) {
            frame.call(func_80050FC4, (MEM_W(0, D_80092418) - MEM_W(0, D_8009241C)) * 0x38 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
            ++MEM_W(0, D_80092418);
            if (MEM_W(0, D_8009241C) + 8 < MEM_W(0, D_80092418)) {
                ++MEM_W(0, D_8009241C);
                frame.call(func_8003A5F0);
            }
        }
        if (MEM_W(0, frame.local(0x38)) != 0 && MEM_W(0, D_80092418) > 0) {
            frame.call(func_80050FC4, (MEM_W(0, D_80092418) - MEM_W(0, D_8009241C)) * 0x38 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
            MEM_W(0, D_80092418) -= 1;
            if (MEM_W(0, D_80092418) < MEM_W(0, D_8009241C)) {
                MEM_W(0, D_8009241C) -= 1;
                frame.call(func_8003A5F0);
            }
        }
    }
    if (S32(frame.call(func_80003658, D_800B7400, 0x4000)) != 0) {
        ctx->r2 = 1;
        return;
    }
    if (MEM_W(0, S32(D_800C77A8) + MEM_W(0, D_80092414) * 4) == 2) {
        frame.call(func_800394EC);
        if (MEM_W(0, frame.local(0x2C)) != 0) {
            frame.call(func_80039318);
            frame.call(func_8003B984);
            frame.call(func_8003A5F0);
        }
    }
    if (MEM_W(0, frame.local(0x30)) != 0 && MEM_BU(0, S32(D_800C7710) + MEM_W(0, D_80092418)) == 0) {
        frame.call(func_80038F0C);
        if (S32(frame.call(func_80038FEC)) == 0) {
            do {
            } while (S32(frame.call(func_80038FEC)) == 0);
        }
        frame.call(func_8003A5F0);
    }
    temp_t8 = MEM_W(0, S32(D_800C77A8) + MEM_W(0, D_80092414) * 4);
    if (temp_t8 == 3 || temp_t8 == 1) {
        frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0, D_8009CD84);
        frame.call(func_80050FC4, S32(D_800C6D40) + 0x690, 0xFF, 0x9C, 0x19);
    }
    frame.call(func_80024038);
    frame.call(func_80024094);
    frame.call(func_80024D38);
    frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
    frame.call(func_8002430C, 0, 0, 0);
    frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
    frame.call(func_80039C00);
    if (MEM_W(0, S32(D_800C77A8) + MEM_W(0, D_80092414) * 4) == 0) {
        if (MEM_W(0, D_8009241C) > 0) {
            frame.call(func_8006CCD4, D_800C76E0, 0x23, 0x73, 0, 1);
        }
        if (MEM_W(0, D_8009241C) < 7) {
            frame.call(func_8006CCD4, D_800C76E0, 0x23, 0xBB, 0, 0);
        }
    }
    temp_s0 = MEM_W(0, S32(D_800C77A8) + MEM_W(0, D_80092414) * 4);
    switch (temp_s0) {
    case 2:
        frame.call(func_80038B3C, 0x24, 3);
        break;
    case 1:
    case 3:
        frame.call(func_80038B3C, 0xF, 1);
        break;
    case 0:
        frame.call(func_8003A384);
        break;
    }
    frame.call(func_80024FCC);
    ctx->r2 = 0;
}

extern "C" void func_8003B264(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x50);
    int32_t result1 = 0, result2 = 0, temp_at = 0, temp_at_2 = 0, temp_t2 = 0, temp_t9 = 0;
    MEM_W(0, frame.local(0x4C)) = 0;
    MEM_W(0, frame.local(0x48)) = 0;
    MEM_W(0, frame.local(0x44)) = 0;
    MEM_W(0, frame.local(0x40)) = 0;
    MEM_W(0, frame.local(0x3C)) = 0;
    frame.call(func_8003B984);
    MEM_W(0, frame.local(0x38)) = 0;
    if (MEM_W(0, frame.local(0x38)) < 4) {
loop_1:;
        MEM_W(0, frame.local(0x4C)) = 0;
        MEM_W(0, frame.local(0x40)) = 0;
        if (MEM_W(0, S32(D_800C77A8) + MEM_W(0, frame.local(0x38)) * 4) != 0) {
            goto block_22;
        }
        frame.call(func_8006F63C, D_8009CDA8, MEM_W(0, frame.local(0x38)) + 1);
        if (S32(frame.call(wdc_pfs_free_blocks, MEM_W(0, frame.local(0x38)) * 0x68 + S32(D_800AAC98), S32(frame.local(0x4C)))) == 0) {
            MEM_W(0, frame.local(0x4C)) = MEM_W(0, frame.local(0x4C)) >> 8;
        }
        if (S32(frame.call(wdc_pfs_num_files, MEM_W(0, frame.local(0x38)) * 0x68 + S32(D_800AAC98), S32(frame.local(0x44)), S32(frame.local(0x48)))) == 0) {
            MEM_W(0, frame.local(0x40)) = MEM_W(0, frame.local(0x44)) - MEM_W(0, frame.local(0x48));
        }
        frame.call(func_8006F63C, D_8009CDB8, MEM_W(0, frame.local(0x40)), MEM_W(0, frame.local(0x4C)));
        if (MEM_W(0, frame.local(0x40)) >= 2 && MEM_W(0, frame.local(0x4C)) >= 0x7B) {
            ctx->r2 = 1;
            return;
        }
        MEM_W(0, frame.local(0x34)) = 0;
        MEM_W(0, frame.local(0x30)) = 0;
        result1 = frame.call(wdc_pfs_find_file, MEM_W(0, frame.local(0x38)) * 0x68 + S32(D_800AAC98), 0x3544, 0x4E574F45, D_80099A74, D_80099A84, S32(frame.local(0x3C)));
        MEM_W(0, frame.local(0x34)) = result1 == 0;
        result2 = frame.call(wdc_pfs_find_file, MEM_W(0, frame.local(0x38)) * 0x68 + S32(D_800AAC98), 0x3544, 0x4E574F45, D_80099A64, D_80099A84, S32(frame.local(0x3C)));
        MEM_W(0, frame.local(0x30)) = result2 == 0;
        frame.call(func_8006F63C, D_8009CDD8, MEM_W(0, frame.local(0x34)), MEM_W(0, frame.local(0x30)));
        if (MEM_W(0, frame.local(0x34)) != 0 && MEM_W(0, frame.local(0x30)) != 0) {
            ctx->r2 = 1;
            return;
        }
        if (MEM_W(0, frame.local(0x34)) != 0 && MEM_W(0, frame.local(0x40)) > 0 && MEM_W(0, frame.local(0x4C)) >= 0x70) {
            ctx->r2 = 1;
            return;
        }
        if (MEM_W(0, frame.local(0x30)) != 0 && MEM_W(0, frame.local(0x40)) > 0 && MEM_W(0, frame.local(0x4C)) >= 0xB) {
            ctx->r2 = 1;
            return;
        }
block_22:;
        temp_t2 = MEM_W(0, frame.local(0x38)) + 1;
        temp_at = temp_t2 < 4;
        MEM_W(0, frame.local(0x38)) = temp_t2;
        if (temp_at == 0) {
            goto block_23;
        }
        goto loop_1;
    }
block_23:;
    frame.call(func_80050E24, S32(D_800C6D40) + 0x690, 0x1E, D_8009CDEC);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x6C8, 0x1F, D_8009CE0C);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x700, 0x20, D_8009CE2C);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x738, 0x21, D_8009CE48);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x770, 0x22, D_8009CE6C);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x7A8, 0x23, D_8009CE90);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x7E0, 0x24, D_8009CE94);
    frame.call(func_80050E24, S32(D_800C6D40) + 0x818, 0x25, D_8009CEAC);
    MEM_W(0, frame.local(0x2C)) = 0x1E;
    if (MEM_W(0, frame.local(0x2C)) < 0x23) {
        do {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x2C)) * 0x38 + S32(D_800C6D40), 0xFF, 0x9C, 0x19);
            temp_t9 = MEM_W(0, frame.local(0x2C)) + 1;
            temp_at_2 = temp_t9 < 0x23;
            MEM_W(0, frame.local(0x2C)) = temp_t9;
        } while (temp_at_2 != 0);
    }
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x7E0, 0xAF, 0xAF, 0xAF);
    frame.call(func_80050FC4, S32(D_800C6D40) + 0x818, 0xAF, 0xAF, 0xAF);
    ctx->r2 = 0;
}

extern "C" void func_8003B6A0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    frame.call(func_8002C3B8, D_800B7400);
    frame.call(func_8000351C, D_800B7400);
    const int32_t sp3C = frame.call(func_80003658, D_800B7400, 8);
    const int32_t sp38 = frame.call(func_80003658, D_800B7400, 2);
    const int32_t sp34 = frame.call(func_80003658, D_800B7400, 0x10);
    const int32_t sp30 = frame.call(func_80003658, D_800B7400, 0x4000);
    if (sp3C != 0 || sp38 != 0) {
        frame.call(func_80050FC4, MEM_W(0, D_80092478) * 0x38 + 0x7E0 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
        MEM_W(0, D_80092478) = MEM_W(0, D_80092478) == 0;
    }
    if (sp34 != 0 || sp30 != 0) {
        ctx->r2 = S32(MEM_W(0, D_80092478) + 1);
        return;
    }
    if (MEM_BU(0, D_80092474) != 0) {
        frame.call(func_80050FC4, MEM_W(0, D_80092478) * 0x38 + 0x7E0 + S32(D_800C6D40), 0x64, 0x64, 0x64);
    } else {
        frame.call(func_80050FC4, MEM_W(0, D_80092478) * 0x38 + 0x7E0 + S32(D_800C6D40), 0xAF, 0xAF, 0xAF);
    }
    MEM_B(0, D_80092474) = MEM_BU(0, D_80092474) == 0;
    frame.call(func_80024038);
    frame.call(func_80024094);
    frame.call(func_80024D38);
    frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
    frame.call(func_8002430C, 0, 0, 0);
    frame.call(func_8006DA18, D_800C7640, 0, 0, 0x78, 0x20, 0x14);
    frame.call(func_80038B3C, 0x55, 8);
    frame.call(func_80024FCC);
    ctx->r2 = 0;
}

extern "C" void func_8003B8DC(uint8_t* rdram, recomp_context* ctx) {
    int32_t sp4 = 0, temp_at = 0, temp_t2 = 0, temp_t5 = 0;
    if (MEM_W(0, S32(D_800C77A8) + MEM_W(0, D_80092414) * 4) == 0) {
        return;
    }
    MEM_W(0, D_80092414) = 0;
    sp4 = 0;
    if (sp4 < 4) {
loop_3:;
        temp_t2 = MEM_W(0, S32(D_800C77A8) + sp4 * 4);
        if (temp_t2 == 0 || temp_t2 == 2) {
            MEM_W(0, D_80092414) = sp4;
        } else {
            temp_t5 = sp4 + 1;
            temp_at = temp_t5 < 4;
            sp4 = temp_t5;
            if (temp_at != 0) {
                goto loop_3;
            }
        }
    }
}

extern "C" void func_8003B984(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t0 = 0, temp_t2 = 0;
    MEM_B(0, frame.local(0x22)) = 0;
    frame.call(wdc_pfs_is_plug, D_800AAAB0, S32(frame.local(0x23)));
    MEM_W(0, frame.local(0x1C)) = 0;
    if (MEM_W(0, frame.local(0x1C)) < 4) {
        do {
            MEM_B(0, S32(D_800C77A0) + MEM_W(0, frame.local(0x1C))) = 0;
            MEM_W(0, S32(D_800C77A8) + MEM_W(0, frame.local(0x1C)) * 4) = 3;
            if (MEM_BU(0, frame.local(0x23)) & (1 << MEM_W(0, frame.local(0x1C)))) {
                MEM_W(0, frame.local(0x24)) = frame.call(wdc_pfs_init, D_800AAAB0, MEM_W(0, frame.local(0x1C)) * 0x68 + S32(D_800AAC98), MEM_W(0, frame.local(0x1C)));
                switch (MEM_W(0, frame.local(0x24))) {
                case 0:
                    frame.call(func_8006F63C, D_8009CEC0, MEM_W(0, frame.local(0x1C)));
                    frame.call(func_80019EC4, (MEM_W(0, frame.local(0x1C)) << 5) + S32(D_800C7720), MEM_W(0, frame.local(0x1C)) * 0x68 + 0xC + S32(D_800AAC98), 0x20);
                    MEM_B(0, S32(D_800C77A0) + MEM_W(0, frame.local(0x1C))) = 1;
                    MEM_B(0, frame.local(0x22)) = 1;
                    MEM_W(0, S32(D_800C77A8) + MEM_W(0, frame.local(0x1C)) * 4) = 0;
                    break;
                case 1:
                    break;
                case 2:
                    break;
                case 4:
                    break;
                case 10:
                    MEM_W(0, frame.local(0x24)) = frame.call(wdc_motor_init, D_800AAAB0, MEM_W(0, frame.local(0x1C)) * 0x68 + S32(D_800AAAF8), MEM_W(0, frame.local(0x1C)));
                    if (MEM_W(0, frame.local(0x24)) == 0) {
                        MEM_W(0, S32(D_800C77A8) + MEM_W(0, frame.local(0x1C)) * 4) = 1;
                        frame.call(func_8006F63C, D_8009CEE0, MEM_W(0, frame.local(0x1C)));
                    } else {
                        frame.call(func_8006F63C, D_8009CEFC, MEM_W(0, frame.local(0x1C)));
                        MEM_W(0, S32(D_800C77A8) + MEM_W(0, frame.local(0x1C)) * 4) = 2;
                        MEM_B(0, frame.local(0x22)) = 1;
                    }
                    break;
                default:
                case 3:
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
                case 11:
                    break;
                }
            }
            temp_t2 = MEM_W(0, frame.local(0x1C)) + 1;
            temp_at = temp_t2 < 4;
            MEM_W(0, frame.local(0x1C)) = temp_t2;
        } while (temp_at != 0);
    }
    frame.call(func_8002C3B8, D_800B7400);
    MEM_W(0, frame.local(0x1C)) = 0;
    do {
        if (MEM_W(0, S32(D_800B7428) + MEM_W(0, frame.local(0x1C)) * 0x7C) != 0) {
            MEM_B(0, S32(D_80092410) + MEM_W(0, frame.local(0x1C))) = 0;
        } else {
            MEM_B(0, S32(D_80092410) + MEM_W(0, frame.local(0x1C))) = 1;
        }
        temp_t0 = MEM_W(0, frame.local(0x1C)) + 1;
        temp_at_2 = temp_t0 < 4;
        MEM_W(0, frame.local(0x1C)) = temp_t0;
    } while (temp_at_2 != 0);
    ctx->r2 = MEM_BU(0, frame.local(0x22));
}
