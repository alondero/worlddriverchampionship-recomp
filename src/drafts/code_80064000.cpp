#include "drafts.h"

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
