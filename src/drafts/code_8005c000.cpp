#include "drafts.h"

extern "C" void func_8005C038(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = 0;
    const int32_t temp_a3 = MEM_W(0x174, arg0);
    if ((temp_a3 == 0 || (sp1C = frame.call(func_800563F0, temp_a3), S32(frame.call(func_800563F0, arg1)) != sp1C) || uint8_t(arg2) != 0) && MEM_BU(0x1e0, arg0) == 0) {
        MEM_B(0x1e0, arg0) = 1U;
        MEM_W(0x174, arg0) = arg1;
    }
}

extern "C" void func_8005C0BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8005BE5C, arg0, arg1, 1, 0);
}

extern "C" void func_8005C0E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    switch (arg1) {
    case 17:
        if (S32(frame.call(func_80066A10, D_80097D00)) != 0) {
            if (MEM_W(0x158, arg0) == 4) {
                MEM_W(0x158, arg0) = 0;
                return;
            }
        } else {
            if (MEM_W(0x158, arg0) == 3) {
                MEM_W(0x158, arg0) = 2;
                return;
            }
            default:
                return;
        }
        break;
    case 7:
    case 8:
    case 9:
    case 18:
    case 20:
    case 24:
    case 28:
    case 30:
    case 36:
    case 37:
        if (MEM_W(0x158, arg0) == 4) {
            MEM_W(0x158, arg0) = 0;
            return;
        }
        break;
    case 0:
    case 4:
    case 19:
    case 21:
    case 26:
    case 29:
    case 32:
    case 33:
    case 34:
    case 38:
    case 41:
    case 42:
    case 43:
        if (MEM_W(0x158, arg0) == 3) {
            MEM_W(0x158, arg0) = 2;
        }
        break;
    }
}

extern "C" void func_8005C2B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0x158, arg0) = 1;
    if (MEM_W(0x1dc, arg0) != 0) {
        int32_t var_v0 = MEM_W(0x14c, arg0);
        if (var_v0 == 1) {
            frame.call(func_800163E8, arg0, 60.0f);
            var_v0 = MEM_W(0x14c, arg0);
        }
        MEM_W(0x14c, arg0) = var_v0 + 1;
    } else {
        int32_t var_v0_2 = MEM_W(0x14c, arg0);
        if (var_v0_2 == 2) {
            frame.call(func_800163E8, arg0, -60.0f);
            var_v0_2 = MEM_W(0x14c, arg0);
        }
        MEM_W(0x14c, arg0) = var_v0_2 + 2;
    }
    MEM_W(0x14c, arg0) = MEM_W(0x14c, arg0) % 3;
    store_float(rdram, arg0, 0x148, 0.0f);
}

extern "C" void func_8005C360(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    const int32_t result1 = frame.call(func_800020B0, 0xA0E290);
    frame.call(func_8006C928, arg0 + 0x40, result1);
    frame.call(func_8006C928, arg0 + 0x60, 0x9B2890 - 0x9B27F0);
    const int32_t result2 = frame.call(func_800020B0, 0xA7BDA0);
    frame.call(func_8006C928, arg0 + 0x80, result2);
    const int32_t result3 = frame.call(func_800020B0, 0xA7BDA0);
    frame.call(func_8006C928, arg0 + 0xA0, result3);
    MEM_W(0x200, arg0) = frame.call(func_8003C9DC, 0xA7C440 - 0xA7C240);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0 + 0xC0;
    int32_t var_s2 = arg0;
    do {
        const int32_t result4 = frame.call(func_800020B0, 0xA16C80);
        frame.call(func_8006C928, var_s1, result4);
        var_s0 += 0x20;
        var_s1 += 0x20;
        var_s2 += 4;
        MEM_W(0x1e0, var_s2) = frame.call(func_8003C9DC, 0xA1A2B0 - 0xA1A0B0);
    } while (var_s0 != 0xE0);
    const int32_t result5 = frame.call(func_800020B0, 0xA0ED50);
    frame.call(func_8006C928, arg0, result5);
    const int32_t result6 = frame.call(func_800020B0, 0xA0EDE0);
    frame.call(func_8006C928, arg0 + 0x20, result6);
    const int32_t result7 = frame.call(func_800020B0, 0xA0E9B0);
    frame.call(func_8006C928, arg0 + 0x1A0, result7);
    MEM_W(0x1e0, arg0) = frame.call(func_8003C9DC, 0xA0EA00 - 0xA0E9E0);
    const int32_t result8 = frame.call(func_800020B0, 0xA0EA00);
    frame.call(func_8006C928, arg0 + 0x1C0, result8);
}

extern "C" void func_8005C508(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x50);
    const int32_t temp_a0 = arg0 + 0x1A0;
    const int32_t sp44 = temp_a0;
    frame.call(func_8006C958, temp_a0, 0xA0E9B0);
    frame.call(func_80002060, MEM_W(0x1e0, arg0), 0xA0E9E0, 0xA0EA00, 0);
    const int32_t temp_a0_2 = arg0 + 0x1C0;
    const int32_t sp40 = temp_a0_2;
    frame.call(func_8006C958, temp_a0_2, 0xA0EA00);
    const int32_t temp_s0 = arg0 + 0x40;
    frame.call(func_8006C958, temp_s0, 0xA0E290);
    const int32_t temp_s1 = arg0 + 0x60;
    const int32_t result1 = frame.call(func_8006CA28, temp_s1);
    frame.call(func_80002060, result1, 0x9B27F0, 0x9B2890, 0);
    frame.call(func_80002060, MEM_W(0x1e4, arg0), 0xA54130, 0xA54330, 0);
    frame.call(func_8006C958, arg0 + 0xC0, 0xA54330);
    frame.call(func_8006C958, arg0, 0xA0ED50);
    const int32_t temp_a0_3 = arg0 + 0x20;
    const int32_t sp34 = temp_a0_3;
    frame.call(func_8006C958, temp_a0_3, 0xA0EDE0);
    frame.call(func_8006C910, temp_s1, 0x130, 1, 1);
    frame.call(func_8006C910, temp_s0, 0x80, 0xA, 1);
    frame.call(func_8006C9C4, temp_s0, 0, 0, 0);
    const int32_t temp_s0_2 = arg0 + 0x80;
    frame.call(func_8006C958, temp_s0_2, 0xA7BDA0);
    const int32_t temp_s1_2 = arg0 + 0xA0;
    frame.call(func_8006C958, temp_s1_2, 0xA7BDA0);
    frame.call(func_80002060, MEM_W(0x200, arg0), 0xA7C240, 0xA7C440, 0);
    frame.call(func_8006CA1C, temp_s0_2, MEM_W(0x200, arg0));
    frame.call(func_8006CA1C, temp_s1_2, MEM_W(0x200, arg0));
    frame.call(func_8006C910, temp_s0_2, 0x28, 0x2D, 4);
    frame.call(func_8006C910, temp_s1_2, 0x28, 0x2D, 4);
    int32_t var_s0 = arg0 + 0xC0;
    int32_t var_s1 = 0;
    int32_t var_s2 = arg0;
    do {
        frame.call(func_8006C910, var_s0, 0x78, 0x2D, 4);
        frame.call(func_8006CA1C, var_s0, MEM_W(0x1e4, var_s2));
        var_s1 += 4;
        var_s0 += 0x20;
        var_s2 += 4;
    } while (var_s1 != 0x1C);
    frame.call(func_8006C910, sp44, 0xB0, 0xA, 3);
    frame.call(func_8006CA1C, sp44, MEM_W(0x1e0, arg0));
    frame.call(func_8006C910, sp40, 8, 0x14, 0);
    frame.call(func_8006CA58, sp40, 1);
    frame.call(func_8006C910, arg0, 8, 0x10, 0);
    frame.call(func_8006CA58, arg0, 1);
    frame.call(func_8006C910, sp34, 0x10, 0x10, 1);
    frame.call(func_8006CA58, sp34, 1);
    MEM_W(0x588, arg0) = 0;
    MEM_W(0x590, arg0) = 0;
    MEM_W(0x204, arg0) = 0;
    MEM_W(0x5a8, arg0) = 4;
    MEM_W(0x5ac, arg0) = 0x147;
}

extern "C" void func_8005C7B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x5a8, arg0) != 4) {
        frame.call(func_80060564, arg0);
    }
}

extern "C" void func_8005C7E4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    switch (U32(MEM_W(0, D_80099828))) {
    case 0:
        frame.call(func_8005E0E0, arg0);
        break;
    case 3:
        frame.call(func_8005DF70, arg0);
        break;
    case 2:
        frame.call(func_8005DEF4, arg0);
        break;
    case 19:
        frame.call(func_8005D0A8, arg0);
        break;
    case 21:
        frame.call(func_8005D12C, arg0);
        break;
    case 23:
    case 25:
        frame.call(func_8005D3F8, arg0);
        break;
    case 7:
    case 8:
    case 28:
    case 31:
    case 37:
        frame.call(func_8005D684, arg0);
        break;
    case 13:
        frame.call(func_8005D450, arg0);
        break;
    case 4:
    case 11:
    case 29:
    case 38:
    case 42:
        frame.call(func_8005D598, arg0);
        break;
    case 22:
        frame.call(func_8005D79C, arg0);
        break;
    case 24:
        frame.call(func_8005DD60, arg0);
        break;
    case 32:
    case 35:
    case 39:
        frame.call(func_8005E088, arg0);
        break;
    }
    if (MEM_BU(0x5b9, arg0) != 0) {
        MEM_B(0x5b9, arg0) = 0U;
        MEM_W(0x204, arg0) = MEM_W(0x204, arg0) == 0;
    }
}

extern "C" void func_8005C904(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, result2 = 0, sp24 = 0, var_s0 = 0, var_v0 = 0;
    MEM_W(0x588, arg0) = 0;
    MEM_W(0x5b0, arg0) = 0xAF;
    MEM_W(0x594, arg0) = arg1;
    MEM_B(0x5b8, arg0) = 1U;
    switch (U32(MEM_W(0, D_80099828))) {
    case 0:
        frame.call(func_8005E148, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 3:
        frame.call(func_8005F910, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 2:
        frame.call(func_8005F7CC, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 19:
        frame.call(func_8005E248, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 21:
        frame.call(func_8005E384, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 23:
    case 25:
        result1 = frame.call(func_80066D54, D_80097D00);
        result2 = frame.call(func_80057514, result1);
        MEM_W(0x588, arg0) = result2 + 1;
        frame.call(func_8005E384, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 7:
    case 8:
    case 28:
    case 31:
    case 37:
        frame.call(func_8005E708, arg0);
        break;
    case 13:
        frame.call(func_8005E7A8, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 4:
    case 29:
    case 38:
    case 42:
        frame.call(func_8005EF20, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 11:
        frame.call(func_8005ECEC, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 22:
        frame.call(func_8005F2C4, arg0);
        break;
    case 24:
        frame.call(func_8005F5A4, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 39:
        frame.call(func_8005FC04, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 32:
        MEM_W(0x5b4, arg0) = MEM_W(0x594, arg0);
        frame.call(func_8005FE44, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    case 35:
        frame.call(func_8005FE44, arg0);
        MEM_B(0x5b9, arg0) = 1;
        break;
    default:
        MEM_B(0x5b8, arg0) = 0U;
        break;
    }
    var_v0 = 0;
    var_s0 = arg0 + 0x208;
    if (MEM_W(0x590, arg0) > 0) {
        do {
            sp24 = var_v0;
            frame.call(func_80050FC4, var_s0, 0x8F, 0xB2, 0xCC);
            var_s0 += 0x38;
            ++var_v0;
        } while (var_v0 < MEM_W(0x590, arg0));
    }
    if (MEM_BU(0x5b8, arg0) != 0) {
        MEM_W(0x5a8, arg0) = 1;
    }
}

extern "C" void func_8005CADC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t4 = 0, temp_t9 = 0;
    if (MEM_W(0x5a8, arg0) == 4) {
        switch (MEM_W(0, D_80099828)) {
        case 3:
            ++MEM_W(0x588, arg0);
            frame.call(func_80060348, arg0, 0);
            frame.call(func_8005F910, arg0);
            break;
        case 13:
            ++MEM_W(0x588, arg0);
            frame.call(func_8006018C, arg0, 0);
            frame.call(func_8005E7A8, arg0);
            break;
        case 21:
            temp_t4 = MEM_W(0x588, arg0) + 1;
            temp_at = temp_t4 < MEM_W(0x58c, arg0);
            MEM_W(0x588, arg0) = temp_t4;
            if (temp_at != 0) {
                MEM_W(0x5a8, arg0) = 3;
            }
            frame.call(func_8005E384, arg0);
            break;
        case 4:
        case 29:
        case 38:
        case 42:
            frame.call(func_8005F11C, arg0, 0);
            frame.call(func_8005EF20, arg0);
            break;
        case 11:
            temp_t9 = MEM_W(0x588, arg0) + 1;
            temp_at_2 = temp_t9 < MEM_W(0x58c, arg0);
            MEM_W(0x588, arg0) = temp_t9;
            if (temp_at_2 != 0) {
                MEM_W(0x5a8, arg0) = 3;
            }
            frame.call(func_8005ECEC, arg0);
            break;
        }
        if (MEM_BU(0x5be, arg0) != 0) {
            frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
        }
    }
}

extern "C" void func_8005CC1C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t4 = 0, temp_t8 = 0;
    if (MEM_W(0x5a8, arg0) == 4) {
        switch (MEM_W(0, D_80099828)) {
        case 3:
            MEM_W(0x588, arg0) -= 1;
            frame.call(func_80060348, arg0, 1);
            frame.call(func_8005F910, arg0);
            break;
        case 13:
            MEM_W(0x588, arg0) -= 1;
            frame.call(func_8006018C, arg0, 1);
            frame.call(func_8005E7A8, arg0);
            break;
        case 21:
            temp_t4 = MEM_W(0x588, arg0) - 1;
            MEM_W(0x588, arg0) = temp_t4;
            if (temp_t4 >= 0) {
                MEM_W(0x5a8, arg0) = 2;
            }
            frame.call(func_8005E384, arg0);
            break;
        case 4:
        case 29:
        case 38:
        case 42:
            frame.call(func_8005F11C, arg0, 1);
            frame.call(func_8005EF20, arg0);
            break;
        case 11:
            temp_t8 = MEM_W(0x588, arg0) - 1;
            MEM_W(0x588, arg0) = temp_t8;
            if (temp_t8 >= 0) {
                MEM_W(0x5a8, arg0) = 2;
            }
            frame.call(func_8005ECEC, arg0);
            break;
        }
        if (MEM_BU(0x5bd, arg0) != 0) {
            frame.call(func_80044504, 6, 0x3E, 0x4000, 0x20000);
        }
    }
}

extern "C" void func_8005CD4C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x5a8, arg0) = arg1;
}

extern "C" void func_8005CD58(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_W(0x588, arg0);
}

extern "C" void func_8005CD64(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_v0 = MEM_W(0x5a8, arg0);
    if (temp_v0 == 3) {
        frame.call(func_800245AC, MEM_W(0x5ac, arg0), 0xC0, 0x78, 0x82);
        frame.call(func_8006DA18, arg0 + (MEM_W(0x204, arg0) << 5) + 0xC0, MEM_W(0x5b0, arg0), 0x60, 3, 0x78, 0xF);
        frame.call(func_8006DA18, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, MEM_W(0x5b0, arg0) + 0x78, 0x60, 3, 0x78, 0xF);
        frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
    } else if (temp_v0 == 2) {
        frame.call(func_800245AC, MEM_W(0x5ac, arg0), 0xC0, 0x78, 0x82);
        frame.call(func_8006DA18, arg0 + (MEM_W(0x204, arg0) << 5) + 0xC0, MEM_W(0x5b0, arg0), 0x60, 3, 0x78, 0xF);
        frame.call(func_8006DA18, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, MEM_W(0x5b0, arg0) - 0x78, 0x60, 3, 0x78, 0xF);
        frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
    } else {
        frame.call(func_8006DA18, arg0 + (MEM_W(0x204, arg0) << 5) + 0xC0, MEM_W(0x5ac, arg0), 0x60, 3, 0x78, 0xF);
    }
    const int32_t temp_s1 = arg0 + 0x40;
    frame.call(func_8006DA18, temp_s1, MEM_W(0x5ac, arg0), 0x56, 1, 0x78, 0xA);
    frame.call(func_8006DA18, temp_s1, MEM_W(0x5ac, arg0), 0x8D, 1, 0x78, 0xA);
    const int32_t temp_s1_2 = arg0 + 0x60;
    frame.call(func_8006C9C4, temp_s1_2, 0x70, 0x8A, 0xA0);
    frame.call(func_8006CA7C, temp_s1_2, MEM_W(0x5ac, arg0), 0x55, 1, 0x42);
    frame.call(func_8006CA7C, temp_s1_2, MEM_W(0x5ac, arg0) + 0x78, 0x55, 1, 0x43);
    frame.call(func_8006D22C, temp_s1_2, MEM_W(0x5ac, arg0), 0x97, 0, 0x79);
    frame.call(func_8006C9C4, temp_s1_2, 0x98, 0xBD, 0xD9);
    frame.call(func_8006D22C, temp_s1_2, MEM_W(0x5ac, arg0), 0x55, 0, 0x79);
}

extern "C" void func_8005CFEC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    MEM_B(0x5bd, arg0) = uint8_t(arg1);
    MEM_B(0x5be, arg0) = uint8_t(arg2);
    frame.call(func_8006CCD4, arg0, MEM_W(0x5ac, arg0) + 3, 0x84, 1, 0);
    frame.call(func_8006CCD4, arg0, MEM_W(0x5ac, arg0) + 0x6E, 0x84, 0, 0);
    if (uint8_t(arg1) == 0) {
        frame.call(func_8006CCD4, arg0 + 0x20, MEM_W(0x5ac, arg0) + 3, 0x84, 0, 0);
    }
    if (uint8_t(arg2) == 0) {
        frame.call(func_8006CCD4, arg0 + 0x20, MEM_W(0x5ac, arg0) + 0x6E, 0x84, 0, 0);
    }
}

extern "C" void func_8005D0A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8005CD64, arg0);
    const int32_t temp_a0 = arg0 + 0x208;
    int32_t sp20 = temp_a0;
    const int32_t result1 = frame.call(func_80050F64, temp_a0);
    frame.call(func_80051028, temp_a0, MEM_W(0x5ac, arg0) + ((0x78 - result1) >> 1), 0x59);
    const int32_t temp_a0_2 = arg0 + 0x240;
    sp20 = temp_a0_2;
    const int32_t result2 = frame.call(func_80050F64, temp_a0_2);
    frame.call(func_80051028, temp_a0_2, MEM_W(0x5ac, arg0) + ((0x78 - result2) >> 1), 0x90);
}

extern "C" void func_8005D12C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t sp2C = 0;
    if (MEM_W(0x588, arg0) == 0) {
        frame.call(func_8005CD64, arg0);
        if (MEM_BU(0x5ba, arg0) != 0) {
            if (MEM_W(0x5a8, arg0) == 2) {
                frame.call(func_800245AC, MEM_W(0x5ac, arg0), 0xC0, 0x78, 0x82);
                frame.call(func_8006DA18, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0x80, MEM_W(0x5b0, arg0) - 0x74, 0x60, 3, 0x28, 0xF);
                frame.call(func_8006CA7C, arg0 + 0x60, MEM_W(0x5ac, arg0), 0x55, 1, 0x42);
                frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
            } else if (MEM_BU(0x5b9, arg0) != 0) {
                frame.call(func_8006DA18, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0x80, MEM_W(0x5ac, arg0) + 4, 0x60, 3, 0x28, 0xF);
            } else {
                frame.call(func_8006DA18, arg0 + (MEM_W(0x204, arg0) << 5) + 0x80, MEM_W(0x5ac, arg0) + 4, 0x60, 3, 0x28, 0xF);
            }
        }
        frame.call(func_8005CFEC, arg0, 0, 1);
        const int32_t temp_a0 = arg0 + 0x240;
        sp2C = temp_a0;
        const int32_t result1 = frame.call(func_80050F64, temp_a0);
        frame.call(func_80051028, temp_a0, MEM_W(0x5ac, arg0) + ((0x78 - result1) >> 1), 0x8E);
        return;
    }
    frame.call(func_8005CD64, arg0);
    if (MEM_W(0x5a8, arg0) == 3 && MEM_W(0x588, arg0) == 1 && MEM_BU(0x5ba, arg0) != 0) {
        frame.call(func_800245AC, MEM_W(0x5ac, arg0), 0xC0, 0x78, 0x82);
        frame.call(func_8006DA18, arg0 + (MEM_W(0x204, arg0) << 5) + 0x80, MEM_W(0x5b0, arg0) + 4, 0x60, 3, 0x28, 0xF);
        frame.call(func_8006CA7C, arg0 + 0x60, MEM_W(0x5ac, arg0), 0x55, 1, 0x42);
        frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
    }
    const int32_t temp_a0_2 = arg0 + 0x208;
    sp2C = temp_a0_2;
    const int32_t result2 = frame.call(func_80050F64, temp_a0_2);
    frame.call(func_80051028, temp_a0_2, MEM_W(0x5ac, arg0) + ((0x78 - result2) >> 1), 0x57);
    const int32_t temp_a0_3 = arg0 + 0x240;
    sp2C = temp_a0_3;
    const int32_t result3 = frame.call(func_80050F64, temp_a0_3);
    frame.call(func_80051028, temp_a0_3, MEM_W(0x5ac, arg0) + ((0x78 - result3) >> 1), 0x8E);
    if (MEM_W(0x58c, arg0) != MEM_W(0x588, arg0) + 1) {
        frame.call(func_8005CFEC, arg0, 1, 1);
        return;
    }
    frame.call(func_8005CFEC, arg0, 1, 0);
}

extern "C" void func_8005D3F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8005CD64, arg0);
    frame.call(func_80051114, arg0 + 0x208, 0x57, MEM_W(0x5ac, arg0) + 0x3C);
    frame.call(func_80051114, arg0 + 0x240, 0x8E, MEM_W(0x5ac, arg0) + 0x3C);
}

extern "C" void func_8005D450(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_v0 = 0;
    frame.call(func_8005CD64, arg0);
    temp_v0 = MEM_W(0x594, arg0);
    switch (temp_v0) {
    case 0:
        if (MEM_W(0, D_80099970) == 0) {
            frame.call(func_8005CFEC, arg0, 0, 1);
        } else if (MEM_W(0, D_80099970) == 9) {
            frame.call(func_8005CFEC, arg0, 1, 0);
        } else {
            frame.call(func_8005CFEC, arg0, 1, 1);
        }
        break;
    case 1:
        if (MEM_W(0, D_80099974) == 0) {
            frame.call(func_8005CFEC, arg0, 0, 1);
        } else if (MEM_W(0, D_80099974) == 9) {
            frame.call(func_8005CFEC, arg0, 1, 0);
        } else {
            frame.call(func_8005CFEC, arg0, 1, 1);
        }
        break;
    default:
        frame.call(func_8005CFEC, arg0, 1, 1);
        break;
    }
    frame.call(func_80051114, arg0 + 0x208, 0x57, MEM_W(0x5ac, arg0) + 0x3C);
    frame.call(func_80051114, arg0 + 0x240, 0x8E, MEM_W(0x5ac, arg0) + 0x3C);
    frame.call(func_80051114, arg0 + 0x278, 0x6F, MEM_W(0x5ac, arg0) + 0x3D);
}

extern "C" void func_8005D598(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8005CD64, arg0);
    if (MEM_W(0, D_80099828) == 0xB) {
        const int32_t temp_v0 = MEM_W(0x588, arg0);
        if (temp_v0 == 0) {
            frame.call(func_8005CFEC, arg0, 0, 1);
        } else if (MEM_W(0x58c, arg0) == temp_v0 + 1) {
            frame.call(func_8005CFEC, arg0, 1, 0);
        } else {
            frame.call(func_8005CFEC, arg0, 1, 1);
        }
    } else {
        frame.call(func_8005CFEC, arg0, MEM_BU(0x5bb, arg0), MEM_BU(0x5bc, arg0));
    }
    frame.call(func_80051114, arg0 + 0x208, 0x57, MEM_W(0x5ac, arg0) + 0x3C);
    if (MEM_W(0, D_80099828) != 0x2A) {
        frame.call(func_80051114, arg0 + 0x240, 0x8E, MEM_W(0x5ac, arg0) + 0x3C);
    }
}

extern "C" void func_8005D684(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    const int32_t temp_a0 = arg0 + 0x1C0;
    if (MEM_W(0x5a8, arg0) == 4) {
        int32_t sp2C = temp_a0;
        frame.call(func_8006CCD4, temp_a0, MEM_W(0x5ac, arg0), 0x41, 1, 0);
        frame.call(func_8006D22C, arg0 + 0x1A0, MEM_W(0x5ac, arg0) + 8, 0x41, 0, 0x68);
        frame.call(func_8006CCD4, temp_a0, MEM_W(0x5ac, arg0) + 0x70, 0x41, 0, 0);
        frame.call(func_80051114, arg0 + 0x208, 0x42, MEM_W(0x5ac, arg0) + 0x3C);
        frame.call(func_8006CCD4, arg0, MEM_W(0x5ac, arg0) + 3, 0x42, 1, 0);
        frame.call(func_8006CCD4, arg0, MEM_W(0x5ac, arg0) + 0x6E, 0x42, 0, 0);
        const int32_t temp_a0_2 = arg0 + 0x20;
        if (MEM_BU(0x5bb, arg0) == 0) {
            sp2C = temp_a0_2;
            frame.call(func_8006CCD4, temp_a0_2, MEM_W(0x5ac, arg0) + 3, 0x42, 0, 0);
            frame.call(func_8006CCD4, temp_a0_2, MEM_W(0x5ac, arg0) + 0x6E, 0x42, 0, 0);
        }
    }
}

extern "C" void func_8005D79C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_800245AC, 0x18, 0, 0x3E, 0x1E0);
    frame.call(func_8006DA18, arg0 + 0xC0, -0x1E, 0x64, 3, 0x78, 0xF);
    const int32_t temp_s0 = arg0 + 0x40;
    frame.call(func_8006CCD4, temp_s0, 0x18, 0x5A, 0, 0);
    frame.call(func_8006CCD4, temp_s0, 0x18, 0x91, 0, 0);
    frame.call(func_800245AC, 0x5E, 0, 0x3E, 0x1E0);
    frame.call(func_8006DA18, arg0 + 0xE0, 0x41, 0x49, 3, 0x78, 0xF);
    frame.call(func_8006DA18, arg0 + 0x140, 0x41, 0x7A, 3, 0x78, 0xF);
    frame.call(func_800245AC, 0xA4, 0, 0x3E, 0x1E0);
    frame.call(func_8006DA18, arg0 + 0x100, 0x87, 0x49, 3, 0x78, 0xF);
    frame.call(func_8006DA18, arg0 + 0x160, 0x87, 0x7A, 3, 0x78, 0xF);
    frame.call(func_800245AC, 0xEA, 0, 0x3E, 0x1E0);
    frame.call(func_8006DA18, arg0 + 0x120, 0xCD, 0x49, 3, 0x78, 0xF);
    frame.call(func_8006DA18, arg0 + 0x180, 0xCD, 0x7A, 3, 0x78, 0xF);
    frame.call(func_800245AC, 0, 0, 0x140, 0x1E0);
    const int32_t temp_s0_2 = arg0 + 0x60;
    frame.call(func_8006C9C4, temp_s0_2, 5, 5, 5);
    frame.call(func_8006D22C, temp_s0_2, 0x17, 0x59, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0x17, 0x9A, 0, 0x40);
    frame.call(func_8006CA7C, temp_s0_2, 0x17, 0x59, 1, 0x41);
    frame.call(func_8006CA7C, temp_s0_2, 0x56, 0x59, 1, 0x41);
    frame.call(func_8006D22C, temp_s0_2, 0x5D, 0x49, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0xA3, 0x49, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0xE9, 0x49, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0x5D, 0x7A, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0xA3, 0x7A, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0xE9, 0x7A, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0x5D, 0x76, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0xA3, 0x76, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0xE9, 0x76, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0x5D, 0xA7, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0xA3, 0xA7, 0, 0x40);
    frame.call(func_8006D22C, temp_s0_2, 0xE9, 0xA7, 0, 0x40);
    frame.call(func_8006CA7C, temp_s0_2, 0x5D, 0x49, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0x9C, 0x49, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0xA3, 0x49, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0xE2, 0x49, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0xE9, 0x49, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0x128, 0x49, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0x5D, 0x7A, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0x9C, 0x7A, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0xA3, 0x7A, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0xE2, 0x7A, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0xE9, 0x7A, 1, 0x2D);
    frame.call(func_8006CA7C, temp_s0_2, 0x128, 0x7A, 1, 0x2D);
    frame.call(func_80051114, arg0 + 0x208, 0x92, 0x37);
    frame.call(func_80051114, arg0 + 0x240, 0x5B, 0x37);
    frame.call(func_80051114, arg0 + 0x278, 0x66, 0x7D);
    frame.call(func_80051114, arg0 + 0x3C8, 0x6D, 0x7D);
    frame.call(func_80051114, arg0 + 0x2B0, 0x66, 0xC3);
    frame.call(func_80051114, arg0 + 0x400, 0x6D, 0xC3);
    frame.call(func_80051114, arg0 + 0x2E8, 0x66, 0x109);
    frame.call(func_80051114, arg0 + 0x438, 0x6D, 0x109);
    frame.call(func_80051114, arg0 + 0x320, 0x97, 0x7D);
    frame.call(func_80051114, arg0 + 0x470, 0x9E, 0x7D);
    frame.call(func_80051114, arg0 + 0x358, 0x97, 0xC3);
    frame.call(func_80051114, arg0 + 0x4A8, 0x9E, 0xC3);
    frame.call(func_80051114, arg0 + 0x390, 0x97, 0x109);
    frame.call(func_80051114, arg0 + 0x4E0, 0x9E, 0x109);
}

extern "C" void func_8005DD60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8006F63C, D_8009FA20, 0xC3 - MEM_W(0x5ac, arg0));
    frame.call(func_8006DA18, arg0 + (MEM_W(0x204, arg0) << 5) + 0xC0, 0xC3 - MEM_W(0x5ac, arg0), 0x7D, 3, 0x78, 0xF);
    if (MEM_BU(0x5ba, arg0) != 0) {
        frame.call(func_8006DA18, arg0 + (MEM_W(0x204, arg0) << 5) + 0x80, 0xC7 - MEM_W(0x5ac, arg0), 0x7D, 3, 0x28, 0xF);
    }
    const int32_t temp_s1 = arg0 + 0x60;
    frame.call(func_8006C9C4, temp_s1, 0x98, 0xBD, 0xD9);
    frame.call(func_8006D22C, temp_s1, 0xC3 - MEM_W(0x5ac, arg0), 0x7D, 0, 0x78);
    frame.call(func_8006C9C4, temp_s1, 0x70, 0x8A, 0xA0);
    frame.call(func_8006D22C, temp_s1, 0xC3 - MEM_W(0x5ac, arg0), 0xAA, 0, 0x78);
    frame.call(func_8006CA7C, temp_s1, 0xC3 - MEM_W(0x5ac, arg0), 0x7D, 1, 0x2E);
    frame.call(func_8006CA7C, temp_s1, 0x13B - MEM_W(0x5ac, arg0), 0x7D, 1, 0x2E);
    frame.call(func_80051028, arg0 + 0x208, 0xC3 - MEM_W(0x5ac, arg0), 0x64);
    frame.call(func_80051028, arg0 + 0x240, 0xC3 - MEM_W(0x5ac, arg0), 0x6D);
}

extern "C" void func_8005DEF4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8005CD64, arg0);
    frame.call(func_80051028, arg0 + 0x208, MEM_W(0x5ac, arg0) + 0xF, 0x57);
    frame.call(func_80051028, arg0 + 0x240, MEM_W(0x5ac, arg0) + 0xF, 0x8E);
    frame.call(func_80051164, arg0 + 0x278, MEM_W(0x5ac, arg0) + 0x69, 0x57);
    frame.call(func_80051164, arg0 + 0x2B0, MEM_W(0x5ac, arg0) + 0x69, 0x8E);
}

extern "C" void func_8005DF70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_v0 = 0;
    frame.call(func_8005CD64, arg0);
    temp_v0 = MEM_W(0x594, arg0);
    switch (temp_v0) {
    case 0:
        if (S32(frame.call(func_80068320)) == 1) {
            frame.call(func_8005CFEC, arg0, 0, 1);
        } else if (S32(frame.call(func_80068320)) == 0x14) {
            frame.call(func_8005CFEC, arg0, 1, 0);
        } else {
            frame.call(func_8005CFEC, arg0, 1, 1);
        }
        break;
    case 3:
        frame.call(func_8005CFEC, arg0, 0, 0);
        break;
    default:
        frame.call(func_8005CFEC, arg0, 1, 1);
        break;
    }
    frame.call(func_80051114, arg0 + 0x208, 0x57, MEM_W(0x5ac, arg0) + 0x3C);
    frame.call(func_80051114, arg0 + 0x240, 0x8E, MEM_W(0x5ac, arg0) + 0x3C);
    frame.call(func_80051114, arg0 + 0x278, 0x6F, MEM_W(0x5ac, arg0) + 0x3D);
}

extern "C" void func_8005E088(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8005CD64, arg0);
    frame.call(func_80051114, arg0 + 0x208, 0x57, MEM_W(0x5ac, arg0) + 0x3C);
    frame.call(func_80051114, arg0 + 0x240, 0x8E, MEM_W(0x5ac, arg0) + 0x3C);
}

extern "C" void func_8005E0E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8005CD64, arg0);
    frame.call(func_80051114, arg0 + 0x208, 0x68, MEM_W(0x5ac, arg0) + 0x4C);
    frame.call(func_80051114, arg0 + 0x240, 0x72, MEM_W(0x5ac, arg0) + 0x4C);
    frame.call(func_80051114, arg0 + 0x278, 0x7C, MEM_W(0x5ac, arg0) + 0x4C);
}

extern "C" void func_8005E148(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0x9B4E80);
    frame.call(func_80002060, MEM_W(0x1e4, arg0 + (MEM_W(0x204, arg0) == 0) * 4), 0x9B50E0, 0x9B52E0, 0);
    const int32_t temp_a0 = arg0 + 0x208;
    const int32_t sp28 = temp_a0;
    frame.call(func_80050BDC, temp_a0, 0xA, D_8009FA30, 0);
    const int32_t temp_a0_2 = arg0 + 0x240;
    const int32_t sp24 = temp_a0_2;
    frame.call(func_80050BDC, temp_a0_2, 0xB, D_8009FA3C, 0);
    const int32_t temp_a0_3 = arg0 + 0x278;
    const int32_t sp20 = temp_a0_3;
    frame.call(func_80050BDC, temp_a0_3, 0xC, D_8009FA4C, 0);
    frame.call(func_80050FC4, temp_a0, 0x8F, 0xB2, 0xCC);
    frame.call(func_80050FC4, temp_a0_2, 0x8F, 0xB2, 0xCC);
    frame.call(func_80050FC4, temp_a0_3, 0x8F, 0xB2, 0xCC);
}

extern "C" void func_8005E248(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    const int32_t temp_v0 = frame.call(func_80056968, MEM_W(0, D_800DF92C));
    int32_t sp34 = temp_v0;
    frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, MEM_W(0, S32(D_800957BC) + temp_v0 * 4));
    if (sp34 >= 7) {
        frame.call(func_80002060, MEM_W(0x1e4, arg0 + (MEM_W(0x204, arg0) == 0) * 4), 0xA1A0B0, 0xA1A2B0, 0);
    } else {
        frame.call(func_80002060, MEM_W(0x1e4, arg0 + (MEM_W(0x204, arg0) == 0) * 4), 0xA189E0, 0xA18BE0, 0);
    }
    const int32_t temp_a0 = arg0 + 0x208;
    const int32_t temp_t6 = sp34 * 4;
    const int32_t sp28 = temp_t6;
    const int32_t sp2C = temp_a0;
    frame.call(func_80050B40, temp_a0, 0x14, MEM_W(0, S32(D_800956CC) + temp_t6));
    const int32_t temp_a0_2 = arg0 + 0x240;
    const int32_t sp24 = temp_a0_2;
    frame.call(func_80050B40, temp_a0_2, 0x15, MEM_W(0, S32(D_80095708) + sp28));
    frame.call(func_80050FC4, temp_a0, 0x8F, 0xB2, 0xCC);
    frame.call(func_80050FC4, temp_a0_2, 0x8F, 0xB2, 0xCC);
}

extern "C" void func_8005E384(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, result5 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, temp_a2 = 0, temp_t1 = 0, temp_v0 = 0, temp_v0_10 = 0, temp_v0_11 = 0, temp_v0_12 = 0, temp_v0_13 = 0, temp_v0_14 = 0, temp_v0_15 = 0, temp_v0_2 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v0_5 = 0, temp_v0_6 = 0, temp_v0_7 = 0, temp_v0_8 = 0, temp_v0_9 = 0, temp_v1 = 0;
    if (MEM_W(0x588, arg0) < 0) {
        MEM_W(0x588, arg0) = 0;
        return;
    }
    result1 = frame.call(func_80066D54, D_80097D00);
    temp_v0 = frame.call(func_80057508, result1);
    temp_a0 = MEM_W(0x588, arg0);
    temp_v1 = temp_v0 + 1;
    MEM_W(0x58c, arg0) = temp_v1;
    if (temp_a0 >= temp_v1) {
        MEM_W(0x588, arg0) = temp_v1 - 1;
        return;
    }
    if (temp_a0 == 0) {
        temp_a2 = MEM_W(0x204, arg0);
        MEM_W(0x590, arg0) = 2;
        frame.call(func_80060498, arg0, temp_a2 == 0);
        result2 = frame.call(func_80066D54, D_80097D00);
        temp_v0_2 = frame.call(func_80057624, result2);
        switch (temp_v0_2) {
        case 0:
            frame.call(func_80050BDC, arg0 + 0x240, 0xB, D_8009FA58, 0);
            frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0x80, 0xA7BDA0);
            MEM_B(0x5ba, arg0) = 1;
            return;
        case 1:
            frame.call(func_80050BDC, arg0 + 0x240, 0xB, D_8009FA64, 0);
            frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0x80, 0xA7B940);
            MEM_B(0x5ba, arg0) = 1;
            return;
        case 2:
            frame.call(func_80050BDC, arg0 + 0x240, 0xB, D_8009FA70, 0);
            frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0x80, 0xA7B4A0);
            MEM_B(0x5ba, arg0) = 1;
            return;
        default:
            frame.call(func_80050BDC, arg0 + 0x240, 0xB, D_8009FA7C, 0);
            MEM_B(0x5ba, arg0) = 0;
            return;
        }
    } else {
        temp_v0_3 = frame.call(func_80066D54, D_80097D00);
        temp_v0_4 = frame.call(func_800574B8, temp_v0_3, MEM_W(0x588, arg0) - 1);
        frame.call(func_800603D0, arg0, temp_v0_4, MEM_W(0x204, arg0) == 0);
        temp_t1 = MEM_W(0x204, arg0) == 0;
        frame.call(func_8006CA1C, arg0 + (temp_t1 << 5) + 0xC0, MEM_W(0x1e4, arg0 + temp_t1 * 4));
        MEM_W(0x590, arg0) = 2;
        result3 = frame.call(func_80066D54, D_80097D00);
        temp_v0_5 = frame.call(func_80057508, result3);
        frame.call(func_80074274, S32(frame.local(0x44)), D_8009FA84, MEM_W(0x588, arg0), temp_v0_5);
        temp_a0_2 = arg0 + 0x208;
        MEM_W(0, frame.local(0x24)) = temp_a0_2;
        frame.call(func_80050BDC, temp_a0_2, 0xA, S32(frame.local(0x44)), 0);
        temp_v0_6 = frame.call(func_80066D54, D_80097D00);
        temp_v0_7 = frame.call(func_800574B8, temp_v0_6, MEM_W(0x588, arg0) - 1);
        if (S32(frame.call(func_80056FDC, temp_v0_7)) != 0) {
            temp_v0_8 = frame.call(func_80066D54, D_80097D00);
            temp_v0_9 = frame.call(func_800574B8, temp_v0_8, MEM_W(0x588, arg0) - 1);
            MEM_W(0, frame.local(0x34)) = frame.call(func_80056F4C, temp_v0_9);
            temp_v0_10 = frame.call(func_80066D54, D_80097D00);
            temp_v0_11 = frame.call(func_800574B8, temp_v0_10, MEM_W(0x588, arg0) - 1);
            result4 = frame.call(func_80056FB8, temp_v0_11);
            frame.call(func_80074274, S32(frame.local(0x44)), D_8009FA94, MEM_W(0, frame.local(0x34)), result4 + 0x41);
        } else {
            temp_v0_12 = frame.call(func_80066D54, D_80097D00);
            temp_v0_13 = frame.call(func_800574B8, temp_v0_12, MEM_W(0x588, arg0) - 1);
            MEM_W(0, frame.local(0x34)) = frame.call(func_80056F4C, temp_v0_13);
            temp_v0_14 = frame.call(func_80066D54, D_80097D00);
            temp_v0_15 = frame.call(func_800574B8, temp_v0_14, MEM_W(0x588, arg0) - 1);
            result5 = frame.call(func_80056FB8, temp_v0_15);
            frame.call(func_80074274, S32(frame.local(0x44)), D_8009FA9C, MEM_W(0, frame.local(0x34)), result5 + 0x41);
        }
        temp_a0_3 = arg0 + 0x240;
        MEM_W(0, frame.local(0x28)) = temp_a0_3;
        frame.call(func_80050BDC, temp_a0_3, 0xB, S32(frame.local(0x44)), 0);
        frame.call(func_80050FC4, MEM_W(0, frame.local(0x24)), 0xAF, 0xAF, 0xAF);
        frame.call(func_80050FC4, MEM_W(0, frame.local(0x28)), 0xAF, 0xAF, 0xAF);
    }
}

extern "C" void func_8005E7A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, var_a0 = 0, var_v0 = 0;
    uint32_t temp_t9 = 0;
    frame.call(func_80002060, MEM_W(0x1e4, arg0 + (MEM_W(0x204, arg0) == 0) * 4), 0xA4E190, 0xA4E390, 0);
    MEM_W(0x590, arg0) = 0;
    temp_a0 = arg0 + 0x208;
    MEM_W(0, frame.local(0x28)) = temp_a0;
    frame.call(func_80050BDC, temp_a0, 0xA, D_8009FAB0, 0);
    temp_a0_2 = arg0 + 0x240;
    MEM_W(0, frame.local(0x24)) = temp_a0_2;
    frame.call(func_80050BDC, temp_a0_2, 0xB, D_8009FAB4, 0);
    temp_a0_3 = arg0 + 0x278;
    MEM_W(0, frame.local(0x20)) = temp_a0_3;
    frame.call(func_80050BDC, temp_a0_3, 0xC, D_8009FAB8, 0);
    temp_t9 = U32(MEM_W(0x594, arg0));
    switch (temp_t9) {
    case 0:
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xA, D_8009FABC, 0);
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FAC4, 0);
        frame.call(func_80074274, S32(frame.local(0x34)), D_8009FACC, MEM_W(0, D_80099970));
        frame.call(func_80050D80, MEM_W(0, frame.local(0x20)), 0, S32(frame.local(0x34)));
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4C500);
        break;
    case 1:
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xA, D_8009FAD0, 0);
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FAD4, 0);
        frame.call(func_80074274, S32(frame.local(0x34)), D_8009FADC, MEM_W(0, D_80099974));
        frame.call(func_80050D80, MEM_W(0, frame.local(0x20)), 0, S32(frame.local(0x34)));
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4E390);
        break;
    case 2:
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xA, D_8009FAE0, 0);
        if (MEM_BU(0, D_80099980) == 0x4D) {
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FAEC, 0);
        } else {
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FAF0, 0);
        }
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4B940);
        break;
    case 3:
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xA, D_8009FAF4, 0);
        if (MEM_BU(0, D_80099981) != 0x4C) {
            if (MEM_BU(0, D_80099981) == 0x4E) {
                frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB04, 0);
            }
        } else {
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB0C, 0);
        }
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4D8D0);
        break;
    case 4:
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xA, D_8009FB20, 0);
        switch (MEM_W(0, D_80099978)) {
        case 0:
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB30, 0);
            break;
        case 1:
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB3C, 0);
            break;
        case 2:
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB44, 0);
            break;
        }
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4B1C0);
        break;
    case 5:
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xA, D_8009FB48, 0);
        switch (MEM_W(0, D_8009997C)) {
        case 0:
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB54, 0);
            break;
        case 1:
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB5C, 0);
            break;
        case 2:
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB70, 0);
            break;
        }
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4D330);
        break;
    case 6:
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xA, D_8009FB78, 0);
        if (MEM_BU(0, D_80099982) != 0) {
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB88, 0);
        } else {
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x24)), 0xB, D_8009FB8C, 0);
        }
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4CC30);
        break;
    }
    var_v0 = 0;
    var_a0 = arg0 + 0x208;
    do {
        MEM_W(0, frame.local(0x28)) = var_v0;
        MEM_W(0, frame.local(0x24)) = var_a0;
        frame.call(func_80050FC4, var_a0, 0x8F, 0xB2, 0xCC);
        var_v0 += 0x38;
        var_a0 += 0x38;
    } while (var_v0 != 0xA8);
    MEM_W(0, D_800927A4) = MEM_W(0, D_80099970) * 7;
    MEM_W(0, D_8009297C) = MEM_W(0, D_80099974) * 7;
}

extern "C" void func_8005ECEC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x50);
    if (MEM_W(0x594, arg0) < 9) {
        MEM_W(0x58c, arg0) = 6;
    } else {
        MEM_W(0x58c, arg0) = 4;
    }
    int32_t var_v0 = MEM_W(0x588, arg0);
    if (var_v0 < 0) {
        MEM_W(0x588, arg0) = 0;
        var_v0 = 0;
    }
    const int32_t temp_v1 = MEM_W(0x58c, arg0);
    if (var_v0 >= temp_v1) {
        var_v0 = temp_v1 - 1;
        MEM_W(0x588, arg0) = var_v0;
    }
    const int32_t temp_a1 = MEM_W(0x594, arg0) * 6 + var_v0;
    MEM_W(0, frame.local(0x4C)) = temp_a1;
    frame.call(func_800691DC, D_80097D00, temp_a1);
    const int32_t result1 = frame.call(func_800673FC, D_80097D00, temp_a1);
    frame.call(func_800603D0, arg0, result1, MEM_W(0x204, arg0) == 0);
    const int32_t result2 = frame.call(func_800673FC, D_80097D00, temp_a1);
    if (S32(frame.call(func_80056FDC, result2)) != 0) {
        const int32_t result3 = frame.call(func_800673FC, D_80097D00, MEM_W(0, frame.local(0x4C)));
        MEM_W(0, frame.local(0x30)) = frame.call(func_80056F4C, result3);
        const int32_t result4 = frame.call(func_800673FC, D_80097D00, MEM_W(0, frame.local(0x4C)));
        const int32_t result5 = frame.call(func_80056FB8, result4);
        frame.call(func_80074274, S32(frame.local(0x3C)), D_8009FB90, MEM_W(0, frame.local(0x30)), result5 + 0x41);
    } else {
        const int32_t result6 = frame.call(func_800673FC, D_80097D00, MEM_W(0, frame.local(0x4C)));
        MEM_W(0, frame.local(0x30)) = frame.call(func_80056F4C, result6);
        const int32_t result7 = frame.call(func_800673FC, D_80097D00, MEM_W(0, frame.local(0x4C)));
        const int32_t result8 = frame.call(func_80056FB8, result7);
        frame.call(func_80074274, S32(frame.local(0x3C)), D_8009FB98, MEM_W(0, frame.local(0x30)), result8 + 0x41);
    }
    const int32_t temp_a0 = arg0 + 0x208;
    MEM_W(0, frame.local(0x28)) = temp_a0;
    frame.call(func_80050BDC, temp_a0, 0xA, S32(frame.local(0x3C)), 0);
    if (MEM_W(0, D_80099828) == 4) {
        const int32_t result9 = frame.call(func_80068320);
        frame.call(func_80074274, S32(frame.local(0x3C)), D_8009FBA0, result9);
    } else {
        const int32_t result10 = frame.call(func_800673FC, D_80097D00, MEM_W(0, frame.local(0x4C)));
        const int32_t result11 = frame.call(func_80057024, result10);
        frame.call(func_80074274, S32(frame.local(0x3C)), D_8009FBA8, result11);
    }
    const int32_t temp_a0_2 = arg0 + 0x240;
    MEM_W(0, frame.local(0x24)) = temp_a0_2;
    frame.call(func_80050BDC, temp_a0_2, 0xB, S32(frame.local(0x3C)), 0);
    frame.call(func_80050FC4, MEM_W(0, frame.local(0x28)), 0x8F, 0xB2, 0xCC);
    frame.call(func_80050FC4, MEM_W(0, frame.local(0x24)), 0x8F, 0xB2, 0xCC);
}

extern "C" void func_8005F2C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x78);
    frame.call(func_80060498, arg0, 0);
    const int32_t result1 = frame.call(func_80066D54, D_80097D00);
    const int32_t result2 = frame.call(func_800574CC, result1);
    const int32_t result3 = frame.call(func_80057024, result2);
    frame.call(func_80074274, S32(frame.local(0x68)), D_8009FBB0, result3);
    frame.call(func_80050BDC, arg0 + 0x208, 0xA, S32(frame.local(0x68)), 0);
    const int32_t result4 = frame.call(func_80066D54, D_80097D00);
    const int32_t result5 = frame.call(func_80057508, result4);
    frame.call(func_80074274, S32(frame.local(0x68)), D_8009FBB8, result5);
    frame.call(func_80050BDC, arg0 + 0x240, 0xB, S32(frame.local(0x68)), 0);
    int32_t var_s1 = 0;
    const int32_t result6 = frame.call(func_80066D54, D_80097D00);
    if (S32(frame.call(func_80057508, result6)) > 0) {
        const int32_t temp_v0 = arg0 + 0 * 0x38;
        int32_t var_s3 = temp_v0 + 0x278;
        int32_t var_s4 = temp_v0 + 0x3C8;
        do {
            const int32_t result7 = frame.call(func_80066D54, D_80097D00);
            const int32_t temp_v0_2 = frame.call(func_800574B8, result7, var_s1);
            const int32_t temp_s2 = var_s1 + 1;
            const int32_t temp_s0 = temp_v0_2;
            frame.call(func_800603D0, arg0, temp_v0_2, temp_s2);
            const int32_t result8 = frame.call(func_80056F4C, temp_s0);
            frame.call(func_80050B40, var_s3, var_s1 + 0x14, result8);
            if (S32(frame.call(func_80056FDC, temp_s0)) != 0) {
                const int32_t result9 = frame.call(func_80056FB8, temp_s0);
                frame.call(func_80074274, S32(frame.local(0x68)), D_8009FBC4, result9 + 0x41);
            } else {
                const int32_t result10 = frame.call(func_80056FB8, temp_s0);
                frame.call(func_80074274, S32(frame.local(0x68)), D_8009FBC8, result10 + 0x41);
            }
            frame.call(func_80050BDC, var_s4, var_s1 + 0xC, S32(frame.local(0x68)), 0);
            var_s1 = temp_s2;
            var_s3 += 0x38;
            var_s4 += 0x38;
        } while (var_s1 < S32(frame.call(func_80057508, frame.call(func_80066D54, D_80097D00))));
    }
    MEM_W(0x590, arg0) = 0xE;
    if (var_s1 < 6) {
        const int32_t temp_v0_3 = arg0 + var_s1 * 0x38;
        int32_t var_s0 = arg0 + var_s1 * 4;
        int32_t var_s2 = arg0 + (var_s1 << 5) + 0xE0;
        int32_t var_s3_2 = temp_v0_3 + 0x278;
        int32_t var_s4_2 = temp_v0_3 + 0x3C8;
        do {
            frame.call(func_80002060, MEM_W(0x1e8, var_s0), 0xA1E6C0, 0xA1E8C0, 0);
            frame.call(func_8006C958, var_s2, 0xA1DF70);
            frame.call(func_80050B40, var_s3_2, var_s1 + 0x16, D_8009FBCC);
            frame.call(func_80050BDC, var_s4_2, var_s1 + 0xC, D_8009FBD0, 0);
            ++var_s1;
            var_s3_2 += 0x38;
            var_s4_2 += 0x38;
            var_s0 += 4;
            var_s2 += 0x20;
        } while (var_s1 < 6);
    }
    int32_t var_s1_2 = 0;
    int32_t var_s0_2 = arg0 + 0x208;
    if (MEM_W(0x590, arg0) > 0) {
        do {
            frame.call(func_80050FC4, var_s0_2, 0x8F, 0xB2, 0xCC);
            frame.call(func_80051010, var_s0_2, 1);
            ++var_s1_2;
            var_s0_2 += 0x38;
        } while (var_s1_2 < MEM_W(0x590, arg0));
    }
}

extern "C" void func_8005F5A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s1 = 0, var_s2 = 0;
    MEM_B(0x5ba, arg0) = 0;
    frame.call(func_80060498, arg0, MEM_W(0x204, arg0) == 0);
    const int32_t result1 = frame.call(func_80066A04, D_80097D00);
    const int32_t result2 = frame.call(func_800563F0, result1);
    const int32_t temp_v0 = frame.call(func_80067254, D_80097D00, result2);
    if (temp_v0 != 0) {
        if (temp_v0 != 1) {
            var_s2 = arg0 + 0x208;
            if (temp_v0 != 2) {
                frame.call(func_80050BDC, var_s2, 0xA, D_8009FC4C, 0);
                var_s1 = arg0 + 0x240;
                frame.call(func_80050BDC, var_s1, 0xB, D_8009FC5C, 0);
                MEM_B(0x5ba, arg0) = 0;
            } else {
                frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0x80, 0xA7B4A0);
                var_s2 = arg0 + 0x208;
                frame.call(func_80050BDC, var_s2, 0xA, D_8009FC24, 0);
                var_s1 = arg0 + 0x240;
                frame.call(func_80050BDC, var_s1, 0xB, D_8009FC38, 0);
                MEM_B(0x5ba, arg0) = 1;
            }
        } else {
            frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0x80, 0xA7B940);
            var_s2 = arg0 + 0x208;
            frame.call(func_80050BDC, var_s2, 0xA, D_8009FBFC, 0);
            var_s1 = arg0 + 0x240;
            frame.call(func_80050BDC, var_s1, 0xB, D_8009FC10, 0);
            MEM_B(0x5ba, arg0) = 1;
        }
    } else {
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0x80, 0xA7BDA0);
        var_s2 = arg0 + 0x208;
        frame.call(func_80050BDC, var_s2, 0xA, D_8009FBD4, 0);
        var_s1 = arg0 + 0x240;
        frame.call(func_80050BDC, var_s1, 0xB, D_8009FBE8, 0);
        MEM_B(0x5ba, arg0) = 1;
    }
    frame.call(func_80050FC4, var_s2, 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, var_s1, 0xFF, 0x9C, 0x19);
    frame.call(func_80051010, var_s2, 1);
    frame.call(func_80051010, var_s1, 1);
}

extern "C" void func_8005F7CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    frame.call(func_80002060, MEM_W(0x1e4, arg0 + (MEM_W(0x204, arg0) == 0) * 4), 0xA4E190, 0xA4E390, 0);
    frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA50AF0);
    frame.call(func_80050BDC, arg0 + 0x208, 0xA, D_8009FC70, 0);
    frame.call(func_80050BDC, arg0 + 0x240, 0xB, D_8009FC7C, 0);
    const int32_t result1 = frame.call(func_80068308, D_80097D00);
    frame.call(func_80074274, S32(frame.local(0x38)), D_8009FC88, result1);
    frame.call(func_80050BDC, arg0 + 0x278, 0xC, S32(frame.local(0x38)), 0);
    const int32_t result2 = frame.call(func_80068314, D_80097D00);
    frame.call(func_80074274, S32(frame.local(0x38)), D_8009FC8C, result2);
    frame.call(func_80050BDC, arg0 + 0x2B0, 0xD, S32(frame.local(0x38)), 0);
    int32_t var_s1 = arg0 + 0x208;
    int32_t var_s0 = 0;
    do {
        frame.call(func_80050FC4, var_s1, 0x8F, 0xB2, 0xCC);
        var_s0 += 0x38;
        var_s1 += 0x38;
    } while (var_s0 != 0xE0);
}

extern "C" void func_8005F910(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    int32_t result1 = 0, result2 = 0, result3 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, temp_v0 = 0;
    frame.call(func_80002060, MEM_W(0x1e4, arg0 + (MEM_W(0x204, arg0) == 0) * 4), 0xA4E190, 0xA4E390, 0);
    temp_a0 = arg0 + 0x208;
    MEM_W(0, frame.local(0x2C)) = temp_a0;
    frame.call(func_80050BDC, temp_a0, 0xA, D_8009FC90, 0);
    temp_a0_2 = arg0 + 0x240;
    MEM_W(0, frame.local(0x28)) = temp_a0_2;
    frame.call(func_80050BDC, temp_a0_2, 0xB, D_8009FC94, 0);
    temp_a0_3 = arg0 + 0x278;
    MEM_W(0, frame.local(0x24)) = temp_a0_3;
    frame.call(func_80050BDC, temp_a0_3, 0xC, D_8009FC98, 0);
    temp_v0 = MEM_W(0x594, arg0);
    switch (temp_v0) {
    case 0:
        frame.call(func_80050BDC, temp_a0, 0xA, D_8009FC9C, 0);
        result1 = frame.call(func_80068320);
        frame.call(func_80074274, S32(frame.local(0x34)), D_8009FCA8, result1);
        frame.call(func_80050D80, MEM_W(0, frame.local(0x24)), 0, S32(frame.local(0x34)));
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4FA20);
        break;
    case 1:
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x2C)), 0xA, D_8009FCAC, 0);
        if (MEM_BU(0, D_80099984) != 0) {
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xB, D_8009FCBC, 0);
        } else {
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xB, D_8009FCC0, 0);
        }
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4EA90);
        break;
    case 2:
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x2C)), 0xA, D_8009FCC4, 0);
        if (MEM_BU(0, D_80099985) != 0) {
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xB, D_8009FCD0, 0);
        } else {
            frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xB, D_8009FCD4, 0);
        }
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA4F140);
        break;
    case 3:
        result2 = frame.call(func_80068308, D_80097D00);
        frame.call(func_80074274, S32(frame.local(0x34)), D_8009FCD8, result2);
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x2C)), 0xA, S32(frame.local(0x34)), 0);
        result3 = frame.call(func_80068314, D_80097D00);
        frame.call(func_80074274, S32(frame.local(0x34)), D_8009FCE8, result3);
        frame.call(func_80050BDC, MEM_W(0, frame.local(0x28)), 0xB, S32(frame.local(0x34)), 0);
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA50010);
        break;
    }
    frame.call(func_80050FC4, MEM_W(0, frame.local(0x2C)), 0x8F, 0xB2, 0xCC);
    frame.call(func_80050FC4, MEM_W(0, frame.local(0x28)), 0x8F, 0xB2, 0xCC);
}

extern "C" void func_8005FC04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, result2 = 0, result3 = 0, temp_a2 = 0, var_s0 = 0, var_s1 = 0;
    temp_a2 = MEM_W(0x594, arg0);
    MEM_W(0x590, arg0) = 2;
    switch (temp_a2) {
    case 0:
        frame.call(func_80002060, MEM_W(0x1e4, arg0 + (MEM_W(0x204, arg0) == 0) * 4), 0xA1E6C0, 0xA1E8C0, 0);
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA1DDC0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FCF8, 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FD04, 0);
        break;
    case 1:
        result1 = frame.call(func_800673FC, D_80097D00, 1);
        frame.call(func_800603D0, arg0, result1, MEM_W(0x204, arg0) == 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FD14, 0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FD1C, 0);
        break;
    case 2:
        result2 = frame.call(func_800673FC, D_80097D00, 0xE);
        frame.call(func_800603D0, arg0, result2, MEM_W(0x204, arg0) == 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FD28, 0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FD30, 0);
        break;
    case 3:
        result3 = frame.call(func_800673FC, D_80097D00, 0x30);
        frame.call(func_800603D0, arg0, result3, MEM_W(0x204, arg0) == 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FD44, 0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FD4C, 0);
        break;
    }
    var_s1 = 0;
    var_s0 = arg0 + 0x208;
    if (MEM_W(0x590, arg0) > 0) {
        do {
            frame.call(func_80050FC4, var_s0, 0x8F, 0xB2, 0xCC);
            frame.call(func_80051010, var_s0, 1);
            ++var_s1;
            var_s0 += 0x38;
        } while (var_s1 < MEM_W(0x590, arg0));
    }
}

extern "C" void func_8005FE44(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, result5 = 0, result6 = 0, var_s0 = 0, var_s1 = 0;
    uint32_t temp_t7 = 0;
    temp_t7 = U32(MEM_W(0x5b4, arg0));
    MEM_W(0x590, arg0) = 2;
    switch (temp_t7) {
    case 0:
        frame.call(func_80002060, MEM_W(0x1e4, arg0 + (MEM_W(0x204, arg0) == 0) * 4), 0xA1E6C0, 0xA1E8C0, 0);
        frame.call(func_8006C958, arg0 + ((MEM_W(0x204, arg0) == 0) << 5) + 0xC0, 0xA1DDC0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FD54, 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FD60, 0);
        break;
    case 1:
        result1 = frame.call(func_800673FC, D_80097D00, 0x30);
        frame.call(func_800603D0, arg0, result1, MEM_W(0x204, arg0) == 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FD70, 0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FD78, 0);
        break;
    case 2:
        result2 = frame.call(func_800673FC, D_80097D00, 0x1E);
        frame.call(func_800603D0, arg0, result2, MEM_W(0x204, arg0) == 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FD80, 0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FD88, 0);
        break;
    case 3:
        result3 = frame.call(func_800673FC, D_80097D00, 0x37);
        frame.call(func_800603D0, arg0, result3, MEM_W(0x204, arg0) == 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FD90, 0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FD98, 0);
        break;
    case 4:
        result4 = frame.call(func_800673FC, D_80097D00, 6);
        frame.call(func_800603D0, arg0, result4, MEM_W(0x204, arg0) == 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FDA8, 0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FDB0, 0);
        break;
    case 5:
        result5 = frame.call(func_800673FC, D_80097D00, 0x1A);
        frame.call(func_800603D0, arg0, result5, MEM_W(0x204, arg0) == 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FDBC, 0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FDC4, 0);
        break;
    case 6:
        result6 = frame.call(func_800673FC, D_80097D00, 0x2A);
        frame.call(func_800603D0, arg0, result6, MEM_W(0x204, arg0) == 0);
        frame.call(func_80050BDC, arg0 + 0x240, 8, D_8009FDD0, 0);
        frame.call(func_80050BDC, arg0 + 0x208, 7, D_8009FDD8, 0);
        break;
    }
    var_s1 = 0;
    var_s0 = arg0 + 0x208;
    if (MEM_W(0x590, arg0) > 0) {
        do {
            frame.call(func_80050FC4, var_s0, 0x8F, 0xB2, 0xCC);
            frame.call(func_80051010, var_s0, 1);
            ++var_s1;
            var_s0 += 0x38;
        } while (var_s1 < MEM_W(0x590, arg0));
    }
}
