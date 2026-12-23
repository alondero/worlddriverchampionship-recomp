#include "drafts.h"

extern "C" void func_80010964(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t8 = 0;
    if (MEM_W(0x7c, MEM_W(0, D_8007E570)) == 0 && MEM_W(0, D_8007E574) == 2 && MEM_W(0, D_8007DF70) != 0) {
        int32_t sp1C = 0;
        if (sp1C < MEM_W(0, D_80080D90)) {
            do {
                if (MEM_W(0, S32(D_800BB368) + sp1C * 0x18A0) != 0) {
                    frame.call(func_800093D8, MEM_W(0, S32(D_800BB368) + sp1C * 0x18A0));
                }
                temp_t8 = sp1C + 1;
                sp1C = temp_t8;
            } while (temp_t8 < MEM_W(0, D_80080D90));
        }
    }
}

extern "C" void func_80010A5C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t temp_t5 = 0, var_s0 = 0;
    if (MEM_W(0x64, arg0) == 0 || MEM_W(0x7c, arg0) != 0 && MEM_W(-0x13a0, arg0) != 0) {
        return;
    }
    frame.call(func_8000F8BC, arg0);
    MEM_W(0, D_8007E570) = arg0;
    MEM_W(0, D_8007ED6C) = MEM_W(0x2dc, arg0);
    frame.call(func_80011D54, MEM_W(0x2dc, arg0), float(MEM_W(8, arg0)), float(MEM_W(0xc, arg0)), load_float(rdram, arg0, 0x60));
    frame.call(func_8000F87C, arg0);
    frame.call(func_800118D8);
    if (MEM_W(0x84, arg0) != 0) {
        var_s0 = -MEM_W(8, arg0);
    } else {
        var_s0 = MEM_W(8, arg0);
    }
    frame.call(func_80023E40, MEM_W(0, arg0), MEM_W(4, arg0), var_s0, MEM_W(0xc, arg0));
    const int32_t temp_t1 = MEM_W(0x2dc, arg0);
    frame.call(func_8000DBA0, arg0, temp_t1 + 0x30, temp_t1);
    frame.call(func_8001A97C, arg0 + 0x1C, D_800B2A40);
    MEM_H(0x5c, arg0) = MEM_HU(0, D_8007ED64);
    MEM_W(0x18, arg0) = MEM_W(0, D_8007ED60);
    const int32_t temp_t8 = MEM_W(0, D_8007ED40);
    MEM_W(0, D_8007ED40) = temp_t8 + 8;
    const int32_t sp34 = temp_t8;
    MEM_W(0, sp34) = 0x06000010;
    MEM_W(4, sp34) = MEM_HU(0, D_8007ED64);
    const int32_t temp_t2 = MEM_W(0, D_8007ED40);
    MEM_W(0, D_8007ED40) = temp_t2 + 8;
    const int32_t sp30 = temp_t2;
    MEM_W(0, sp30) = 0x0403F870;
    MEM_W(4, sp30) = MEM_W(0, D_8007ED68) & 0xFFFFFF;
    if (MEM_W(0x8c, arg0) != 1) {
        frame.call(func_8002AC60, 2, 0x40, 0xC0, 0xFF, D_8009A4C0);
        frame.call(func_80022C90, D_800821B0);
    }
    frame.call(func_8002AC60, 2, 0x60, 0x40, 0x20, D_8009A4CC);
    frame.call(func_8002343C);
    frame.call(func_80023ABC, S32(D_800821B0) + 0x10);
    if (MEM_W(0x7c, arg0) == 0) {
        frame.call(func_8002AC60, 2, 0xFF, 0x90, 0, D_8009A4D8);
        int32_t sp2C = 0;
        if (sp2C < MEM_W(0x300, MEM_W(0, D_800821B0))) {
            do {
                frame.call(func_800224F0, MEM_W(0x2fc, MEM_W(0, D_800821B0)) + sp2C * 0x28);
                temp_t5 = sp2C + 1;
                sp2C = temp_t5;
            } while (temp_t5 < MEM_W(0x300, MEM_W(0, D_800821B0)));
        }
    }
    frame.call(func_8002AC60, 2, 0, 0xC0, 0, D_8009A4E4);
    if (MEM_W(0, D_800923E4) != 0xA) {
        frame.call(func_800108B4);
        if (MEM_W(0, D_8007E574) == 2 && MEM_W(0x7c, arg0) == 0) {
            frame.call(func_80010964);
        }
    }
}

extern "C" void func_80010EA0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80010DA0, arg0);
}

extern "C" void func_80010ECC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x70);
    int32_t sp6C = 0, sp68 = 0, sp64 = 0, sp60 = 0, sp5C = 0, sp58 = 0, temp_s3 = 0, temp_t8_2 = 0, var_s0 = 0, var_s1 = 0, var_s2 = 0, var_s3 = 0, temp_t5 = 0, temp_t8 = 0, temp_t4 = 0, temp_t4_2 = 0;
    float temp_f20 = 0, var_f20 = 0;
    if (MEM_W(0x64, arg0) == 0 || MEM_W(0x7c, arg0) != 0 && MEM_W(-0x13a0, arg0) != 0) {
        return;
    }
    if (MEM_W(0x84, arg0) != 0) {
        MEM_W(0, D_8007EF58) = -1;
    } else {
        MEM_W(0, D_8007EF58) = 0;
    }
    if (MEM_W(0x7c, arg0) != 0) {
        MEM_W(0, D_8007F750) = 1;
    } else {
        MEM_W(0, D_8007F750) = 0;
    }
    if (MEM_W(0, D_8007F750) < MEM_W(0, D_8007F74C)) {
        MEM_W(0, D_8007F750) = MEM_W(0, D_8007F74C);
    }
    MEM_W(0, D_8007E570) = arg0;
    MEM_W(0, D_8007ED6C) = MEM_W(0x2dc, arg0);
    MEM_W(0, D_8007ED60) = MEM_W(0x18, arg0);
    MEM_H(0, D_8007ED64) = MEM_HU(0x5c, arg0);
    frame.call(func_8001A97C, D_800B2A40, arg0 + 0x1C);
    if (MEM_W(0, D_8007E92C) != 0) {
        var_s3 = 0;
    } else {
        var_s3 = 0x80;
    }
    MEM_W(0, D_8007EF4C) = var_s3 | (MEM_W(0, D_8007EF4C) & 0xFF7F);
    if (MEM_W(0, D_8007E574) == 2 && MEM_W(0x7c, arg0) == 0) {
        sp64 = 0x20;
    } else {
        sp64 = 0x8000;
    }
    MEM_W(0, D_8007EF4C) = (MEM_W(0, D_8007EF4C) & 0x7FDF) | sp64;
    frame.call(func_800119FC);
    MEM_W(0, D_8007ED98) = 0;
    frame.call(func_800245AC, MEM_W(0, arg0), MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0xc, arg0));
    if (MEM_W(0x8c, arg0) == 1 || load_float(rdram, MEM_W(0x2dc, arg0), 8) < -0.5f) {
        temp_t5 = MEM_BU(0x90, arg0);
        temp_t8 = MEM_BU(0x13ff, arg0);
        frame.call(func_800241D4, MEM_W(0, arg0), MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0xc, arg0), (((MEM_BU(0x13fc, arg0) - temp_t5) * temp_t8) >> 8) + temp_t5, (((MEM_BU(0x13fd, arg0) - MEM_BU(0x91, arg0)) * temp_t8) >> 8) + MEM_BU(0x91, arg0), (((MEM_BU(0x13fe, arg0) - MEM_BU(0x92, arg0)) * temp_t8) >> 8) + MEM_BU(0x92, arg0));
    }
    frame.call(func_80026000, MEM_W(0, D_8007ED60));
    MEM_W(0, D_8007EF44) = 0x80000000U / U32(MEM_HU(0, D_8007ED64) << 5);
    sp68 = 0;
    temp_t4 = MEM_W(0x68, arg0);
    sp6C = temp_t4;
    if (temp_t4 != 0) {
        do {
            if (MEM_W(0, D_8007ED98) == 0 && MEM_W(4, sp6C) & 0x100) {
                frame.call(func_80010EA0, arg0);
            }
            if (sp68 == 0 && MEM_W(4, sp6C) & 0x200) {
                sp60 = frame.call(func_8002D198, 2);
                frame.call(func_80026FB0, 0, D_8007E680, sp60, 0);
                temp_t8_2 = sp60;
                sp60 = temp_t8_2 + 8;
                sp5C = temp_t8_2;
                MEM_W(0, sp5C) = 0xF8000000;
                MEM_W(4, sp5C) = ((MEM_BU(0x13fc, MEM_W(0, D_8007E570)) & 0xFF) << 0x18) | ((MEM_BU(0x13fd, MEM_W(0, D_8007E570)) & 0xFF) << 0x10) | ((MEM_BU(0x13fe, MEM_W(0, D_8007E570)) & 0xFF) << 8) | 0x80;
                sp58 = sp60;
                MEM_W(0, sp58) = 0xDF000000;
                MEM_W(4, sp58) = 0;
                sp68 = 1;
            }
            temp_s3 = MEM_W(4, sp6C);
            switch (temp_s3) {
            case 0x301:
                frame.call(func_8002AC60, 2, 0x60, 0x40, 0x20, D_8009A4F0);
                frame.call(func_80027800, sp6C + 8);
                break;
            case 0x300:
                frame.call(func_8002AC60, 2, 0, 0xC0, 0, D_8009A4FC);
                frame.call(func_800282F0, sp6C + 8);
                break;
            case 0x304:
                frame.call(func_8002AC60, 2, 0x30, 0x30, 0x30, D_8009A508);
                frame.call(func_80025730, sp6C + 8);
                break;
            case 0x305:
                frame.call(func_8002AC60, 2, 0xFF, 0x90, 0, D_8009A520);
                frame.call(func_800257C0, sp6C + 8);
                break;
            case 0x306:
                frame.call(func_8002AC60, 2, 0xC0, 0xC0, 0xC0, D_8009A52C);
                frame.call(func_80009094, sp6C + 8);
                break;
            case 0x307:
                frame.call(func_8002AC60, 2, 0x80, 0xFF, 0x80, D_8009A538);
                frame.call(func_80029E2C);
                break;
            case 0x102:
                frame.call(func_8002AC60, 2, 0x40, 0xC0, 0xFF, D_8009A548);
                frame.call(func_800255E0, sp6C + 8);
                break;
            }
            temp_t4_2 = MEM_W(0, sp6C);
            sp6C = temp_t4_2;
        } while (temp_t4_2 != 0);
    }
    if (MEM_W(0x7c, arg0) == 0 && MEM_W(0x14, MEM_W(0, D_8007FD54)) & 4) {
        var_s0 = 0;
        if (MEM_W(0, D_80080D90) > 0) {
            do {
                if (MEM_W(0, S32(D_800BAAD8) + var_s0 * 0x18A0) != 0) {
                    var_s2 = 4;
                } else {
                    var_s2 = 2;
                }
                var_s1 = 0;
                if (var_s2 > 0) {
                    do {
                        temp_f20 = load_float(rdram, arg0 + var_s0 * 0x1F0 + var_s1 * 0x7C, 0x3a0);
                        if (temp_f20 < 16.0f) {
                            var_f20 = 6.25f;
                        } else {
                            var_f20 = 100.0f / temp_f20;
                        }
                        store_float(rdram, arg0 + var_s0 * 0x1F0 + var_s1 * 0x7C, 0x3d0, load_float(rdram, arg0 + var_s0 * 0x1F0 + var_s1 * 0x7C, 0x3c8) * var_f20);
                        frame.call(func_8002A3A8, arg0 + var_s0 * 0x1F0 + var_s1 * 0x7C + 0x370);
                        ++var_s1;
                    } while (var_s1 < var_s2);
                }
                ++var_s0;
            } while (var_s0 < MEM_W(0, D_80080D90));
        }
    }
    if (MEM_W(0x7c, arg0) == 0 && MEM_W(0, D_8007E574) == 2 && MEM_W(0x14, MEM_W(0, D_8007FD54)) & 2) {
        frame.call(func_8002A3A8, arg0 + 0x2F4);
    }
    frame.call(func_80024734, MEM_W(0, arg0), MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0xc, arg0));
    if (MEM_W(0x7c, arg0) != 0) {
        frame.call(func_800245AC, MEM_W(0, arg0) - 1, MEM_W(4, arg0) - 1, MEM_W(8, arg0) + 2, MEM_W(0xc, arg0) + 2);
        frame.call(func_80024734, MEM_W(0, arg0) - 1, MEM_W(4, arg0) - 1, MEM_W(8, arg0) + 2, MEM_W(0xc, arg0) + 2);
        frame.call(func_800245AC, MEM_W(0, arg0), MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0xc, arg0));
    }
    frame.call(func_8002AC60, 2, 0xFF, 0, 0x80, D_8009A554);
    frame.call(func_8002E13C);
    frame.call(func_8002AC60, 2, 0xFF, 0xFF, 0, 0);
}

extern "C" void func_8001172C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8000E148, arg0, 0x50, 0x3C, 0xA0, 0x78);
    frame.call(func_8000F988, arg0, 384.0f);
    frame.call(func_8000E020, arg0, 0);
    frame.call(func_8000E06C, arg0, 0);
    MEM_W(0x88, arg0) = 0;
    frame.call(func_8000E18C, arg0, 0);
    frame.call(func_8000E1A0, arg0, 0x50, 0x70, 0xB0);
    frame.call(func_8000E1BC, arg0, 0);
    MEM_W(0x2dc, arg0) = 0;
    MEM_W(0x2e0, arg0) = 0;
    MEM_W(0x2e4, arg0) = 0;
    MEM_W(0x2c0, arg0) = 0;
    MEM_W(0x2b0, arg0) = 0;
    MEM_W(0x2b4, arg0) = 5;
    MEM_W(0x2b8, arg0) = -1;
    MEM_W(0x140c, arg0) = 1;
    MEM_W(0x1410, arg0) = 1;
    MEM_W(0x1414, arg0) = 0;
    MEM_W(0x2e8, arg0) = 0;
    MEM_W(0x2ec, arg0) = 0;
    frame.call(func_80011E4C, arg0 + 0x9C);
    frame.call(func_80012884, arg0 + 0x224);
    frame.call(func_80012258, arg0 + 0x11C);
    MEM_W(0x78, arg0) = 0;
    MEM_W(0x1400, arg0) = 0;
    frame.call(func_8002AA84, arg0);
}

extern "C" void func_80011870(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0;
    int32_t sp1C = 0;
    do {
        frame.call(func_8001172C, sp1C * 0x1418 + S32(D_800ABE40));
        const int32_t temp_t0 = sp1C + 1;
        temp_at = temp_t0 < 4;
        sp1C = temp_t0;
    } while (temp_at != 0);
}

extern "C" void func_800118D8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    if (MEM_W(0, D_8007DF78) != 0) {
        const int32_t temp_s0 = frame.call(func_8002D084);
        MEM_W(0, D_8007E8D4) = temp_s0;
        frame.call(func_80070920, D_800B2980, temp_s0, 0.0f, 0.0f, 0.0f, load_float(rdram, MEM_W(0, D_8007ED6C)), load_float(rdram, MEM_W(0, D_8007ED6C), 4), load_float(rdram, MEM_W(0, D_8007ED6C), 8), load_float(rdram, MEM_W(0, D_8007ED6C), 0x20), load_float(rdram, MEM_W(0, D_8007ED6C), 0x24), load_float(rdram, MEM_W(0, D_8007ED6C), 0x28));
        MEM_B(0x15, temp_s0) = 0U;
        MEM_B(0x11, temp_s0) = MEM_BU(0x15, temp_s0);
    }
    int32_t var_s1 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            frame.call(func_80011C3C, var_s1 * 0x18A0 + S32(D_800BA7F0));
            ++var_s1;
        } while (var_s1 < MEM_W(0, D_80080D90));
    }
}

extern "C" void func_800119E8(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
}

extern "C" void func_800119FC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const float result1 = frame.call_float(func_80014498, load_float(rdram, MEM_W(0, D_8007ED6C)), load_float(rdram, MEM_W(0, D_8007ED6C), 4));
    MEM_W(0, D_8007F998) = ((MEM_W(0x50, MEM_W(0, D_8007ED6C)) >> 6) - TRUNC_W_S(result1 * load_float(rdram, D_8009A610)) + 0x1FF) & 0x1FF;
    MEM_W(0x34, S32(D_800B49D0)) = 0x10000 / MEM_H(0, MEM_W(0, D_8007ED60));
    MEM_W(0x38, S32(D_800B49D0)) = 0x10000 / MEM_H(2, MEM_W(0, D_8007ED60));
    MEM_W(0x2c, S32(D_800B49D0)) = -MEM_H(8, MEM_W(0, D_8007ED60));
    MEM_W(0x30, S32(D_800B49D0)) = -MEM_H(0xa, MEM_W(0, D_8007ED60));
    frame.call(func_80029E50);
    int32_t var_s0 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            frame.call(func_800119E8);
            ++var_s0;
        } while (var_s0 < MEM_W(0, D_80080D90));
    }
}

extern "C" void func_80011BA0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x9fc, arg0) = 0;
    MEM_W(0x9f8, arg0) = 0;
}

extern "C" void func_80011BB8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            frame.call(func_80011BA0, var_s0 * 0x18A0 + S32(D_800BA7F0));
            ++var_s0;
        } while (var_s0 < MEM_W(0, D_80080D90));
    }
}

extern "C" void func_80011C3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    store_float(rdram, arg0, 0x630, frame.call_float(wdc_distance3, MEM_W(0, D_8007ED6C) + 0x30, arg0 + 0x44));
    frame.call(func_8001A0C8, S32(frame.local(0x1C)), arg0 + 0x44, MEM_W(0, D_8007ED6C) + 0x30);
    store_float(rdram, arg0, 0x624, frame.call_float(func_8001A090, MEM_W(0, D_8007ED6C), S32(frame.local(0x1C))));
    store_float(rdram, arg0, 0x628, frame.call_float(func_8001A090, MEM_W(0, D_8007ED6C) + 0x10, S32(frame.local(0x1C))));
}

extern "C" void func_80011CD0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8001AA70, arg0);
}

extern "C" void func_80011CF0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F60, arg0 + 0x30, arg1);
}

extern "C" void func_80011D14(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F80, arg0 + 0x30, std::bit_cast<int32_t>(arg1), std::bit_cast<int32_t>(arg2), arg3);
}

extern "C" void func_80011E4C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80011CD0, arg0);
    store_float(rdram, arg0, 0x60, 1.0f);
    frame.call(func_80011FF4, arg0, load_float(rdram, D_8007D834));
    frame.call(func_80019F60, arg0 + 0x40, arg0 + 0x30);
    MEM_W(0x4c, arg0) = 1;
    MEM_W(0x50, arg0) = 0;
}

extern "C" void func_80011EAC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_8001A0C8, S32(frame.local(0x28)), arg2, arg1);
    const float temp_f0 = frame.call_float(wdc_length3, S32(frame.local(0x28)));
    if (temp_f0 != 0.0f) {
        frame.call(func_8001A108, arg0, S32(frame.local(0x28)), temp_f0);
        const int32_t temp_a0 = arg0 + 0x10;
        MEM_W(0, frame.local(0x24)) = temp_a0;
        frame.call(func_8001A174, temp_a0, arg3, arg0);
        frame.call(func_8001A2AC, temp_a0);
        frame.call(func_8001A174, arg0 + 0x20, arg0, MEM_W(0, frame.local(0x24)));
        frame.call(func_80019F60, arg0 + 0x30, arg1);
    }
}

extern "C" void func_80011F50(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80011EAC, arg0, arg0 + 0x30, arg1, D_8007E6E0);
}

extern "C" void func_80011F7C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80011CF0, arg0, arg1);
    MEM_W(0x4c, arg0) = 1;
}

extern "C" void func_80011FA8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    store_float(rdram, arg0, 0x6c, frame.call_float(func_80071250, load_float(rdram, arg0, 0x68)));
    const float temp_f0 = frame.call_float(func_80071410, load_float(rdram, arg0, 0x68));
    const float temp_f2 = load_float(rdram, arg0, 0x6c);
    store_float(rdram, arg0, 0x70, temp_f0);
    store_float(rdram, arg0, 0x74, temp_f2 / temp_f0);
    store_float(rdram, arg0, 0x78, temp_f0 / temp_f2);
}

extern "C" void func_80011FF4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x18);
    store_float(rdram, arg0, 0x64, arg1);
    store_float(rdram, arg0, 0x68, arg1 * load_float(rdram, arg0, 0x60));
    frame.call(func_80011FA8, arg0);
}

extern "C" void func_80012024(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x18);
    store_float(rdram, arg0, 0x60, arg1);
    store_float(rdram, arg0, 0x68, load_float(rdram, arg0, 0x64) * arg1);
    frame.call(func_80011FA8, arg0);
}

extern "C" void func_80012054(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80011E4C, arg0);
    MEM_W(0x80, arg0) = 0;
    store_float(rdram, arg0, 0x88, 0.0f);
}

extern "C" void func_80012080(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x80, arg0) = arg1;
}

extern "C" void func_8001208C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    store_float(rdram, arg0, 0x88, arg1);
}

extern "C" void func_800120A0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    float var_f12 = arg1;
    if (load_float(rdram, D_8009A624) < var_f12) {
        do {
            var_f12 -= load_float(rdram, D_8009A624);
        } while (load_float(rdram, D_8009A624) < var_f12);
    }
    if (var_f12 < 0.0f) {
        do {
            var_f12 += load_float(rdram, D_8009A624);
        } while (var_f12 < 0.0f);
    }
    store_float(rdram, arg0, 0xfc, var_f12);
    store_float(rdram, arg0, 0x104, var_f12 + load_float(rdram, arg0, 0x100));
}

extern "C" void func_8001210C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    float var_f12 = arg1;
    if (load_float(rdram, D_8009A628) < var_f12) {
        do {
            var_f12 -= load_float(rdram, D_8009A628);
        } while (load_float(rdram, D_8009A628) < var_f12);
    }
    if (var_f12 < 0.0f) {
        do {
            var_f12 += load_float(rdram, D_8009A628);
        } while (var_f12 < 0.0f);
    }
    store_float(rdram, arg0, 0x100, var_f12);
    store_float(rdram, arg0, 0x104, load_float(rdram, arg0, 0xfc) + var_f12);
}

extern "C" void func_80012178(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800121A8, arg0, load_float(rdram, arg1), load_float(rdram, arg1, 4), MEM_W(8, arg1));
}

extern "C" void func_800121A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F80, arg0 + 0xA0, std::bit_cast<int32_t>(arg1), std::bit_cast<int32_t>(arg2), arg3);
}

extern "C" void func_800121E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80012218, arg0, load_float(rdram, arg1), load_float(rdram, arg1, 4), MEM_W(8, arg1));
}

extern "C" void func_80012218(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019F80, arg0 + 0xAC, std::bit_cast<int32_t>(arg1), std::bit_cast<int32_t>(arg2), arg3);
}

extern "C" void func_80012258(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80012054, arg0);
    MEM_W(0xf8, arg0) = 1;
    MEM_W(0xa0, arg0) = 0;
    MEM_W(0xa4, arg0) = 0;
    MEM_W(0xa8, arg0) = 0;
    MEM_W(0xac, arg0) = 0;
    MEM_W(0xb0, arg0) = 0;
    MEM_W(0xb4, arg0) = 0;
    store_float(rdram, arg0, 0x98, 0.0f);
    store_float(rdram, arg0, 0x9c, 0.0f);
    store_float(rdram, arg0, 0xfc, 0.0f);
    store_float(rdram, arg0, 0x100, 0.0f);
    store_float(rdram, arg0, 0x8c, 1.0f);
    store_float(rdram, arg0, 0x90, 1.0f);
    store_float(rdram, arg0, 0x94, 1.0f);
    frame.call(func_8001A97C, arg0 + 0xB8, arg0);
}

extern "C" void func_800122D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    store_float(rdram, arg0, 0x90, arg1);
    store_float(rdram, arg0, 0x94, arg1 * load_float(rdram, arg0, 0x8c));
}

extern "C" void func_800122F4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    store_float(rdram, arg0, 0x8c, arg1);
    store_float(rdram, arg0, 0x94, load_float(rdram, arg0, 0x90) * arg1);
    store_float(rdram, arg0, 0x9c, load_float(rdram, arg0, 0x98) * arg1);
}

extern "C" void func_80012324(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    store_float(rdram, arg0, 0x98, arg1);
    store_float(rdram, arg0, 0x9c, arg1 * load_float(rdram, arg0, 0x8c));
}

extern "C" void func_80012344(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0xf8, arg0) = 1;
}

extern "C" void func_80012884(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80012054, arg0);
}

extern "C" void func_800128A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8001A0C8, S32(frame.local(0x1C)), MEM_W(0x80, arg0) + 0x30, arg0 + 0x30);
    store_float(rdram, frame.local(0x24), 0, load_float(rdram, frame.local(0x24)) + load_float(rdram, arg0, 0x88));
    store_float(rdram, arg0, 0x84, frame.call_float(func_8001A090, arg0, S32(frame.local(0x1C))));
    frame.call(func_80011FF4, arg0, load_float(rdram, D_8007D834));
}

extern "C" void func_80012908(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x38);
    frame.call(func_8001A0C8, S32(frame.local(0x2C)), arg1, arg0 + 0x30);
    if (load_float(rdram, frame.local(0x2C)) == 0.0f && load_float(rdram, frame.local(0x30)) == 0.0f) {
        frame.call(func_80019F80, arg0 + 0x20, 0x3F800000, 0, 0);
        if (load_float(rdram, frame.local(0x34)) > 0.0f) {
            frame.call(func_80019F80, arg0, 0, 0, 0x3F800000);
            frame.call(func_80019F80, arg0 + 0x10, 0, 0xBF800000, 0);
            return;
        }
        frame.call(func_80019F80, arg0, 0, 0, 0xBF800000);
        frame.call(func_80019F80, arg0 + 0x10, 0, 0x3F800000, 0);
        return;
    }
    const float temp_f0 = frame.call_float(wdc_length3, S32(frame.local(0x2C)));
    const float temp_a2 = temp_f0;
    store_float(rdram, arg0, 0x84, temp_f0);
    frame.call(func_8001A108, arg0, S32(frame.local(0x2C)), temp_a2);
    const int32_t temp_a3 = arg0 + 0x10;
    MEM_W(0, frame.local(0x28)) = temp_a3;
    frame.call(func_8001A174, temp_a3, D_8007E6E0, arg0);
    frame.call(func_8001A174, arg0 + 0x20, arg0, MEM_W(0, frame.local(0x28)));
    frame.call(func_80011FF4, arg0, load_float(rdram, D_8007D834));
}

extern "C" void func_80012A48(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80019F60, S32(frame.local(0x1C)), MEM_W(0x80, arg0) + 0x30);
    store_float(rdram, frame.local(0x24), 0, load_float(rdram, frame.local(0x24)) + load_float(rdram, arg0, 0x88));
    frame.call(func_80012908, arg0, S32(frame.local(0x1C)));
}

extern "C" void func_80012A94(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    float temp_f0 = load_float(rdram, arg0, 0x84);
    if (temp_f0 <= 10.0f) {
        store_float(rdram, arg0, 0x84, 9.0f);
    } else {
        store_float(rdram, arg0, 0x84, temp_f0 - 1.0f);
    }
    frame.call(func_80011FF4, arg0, load_float(rdram, D_8007D834) * load_float(rdram, D_8009A638) + load_float(rdram, D_8007D834) * load_float(rdram, D_8009A634) / (0.25f + load_float(rdram, arg0, 0x84) * 0.125f));
}

extern "C" void func_80012B3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    arg1 = 0;
    int32_t var_v0 = MEM_W(0, arg0);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0;
    int32_t var_s2 = arg0 + 4;
    if (var_v0 > 0) {
        do {
            ++var_s0;
        } while (var_s0 < var_v0);
        var_s0 = 0;
    }
    int32_t var_s3 = arg0 + 0x14;
    if (var_v0 > 0) {
        do {
            store_float(rdram, var_s1, 0x10, frame.call_float(wdc_distance3, var_s2, var_s3));
            var_v0 = MEM_W(0, arg0);
            ++var_s0;
            var_s1 += 0x10;
            var_s2 += 0x10;
            var_s3 += 0x10;
        } while (var_s0 < var_v0);
    }
    store_float(rdram, arg0 + var_v0 * 0x10, 0x10, 0.0f);
}

extern "C" void func_80012BEC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    float temp_f0 = 0, temp_f10 = 0, temp_f16 = 0, temp_f2 = 0, temp_f4 = 0, temp_f8 = 0, var_f0 = 0;
    int32_t temp_a2 = 0, temp_t0 = 0, var_a1 = 0, var_a2 = 0, var_v0 = 0, var_v1 = 0, var_v0_2 = 0, var_v0_3 = 0;
    if (MEM_W(0, arg0) & 0x1000) {
        frame.call(func_8002FD08, arg0 + 4, arg1);
        frame.call(func_80012B3C, MEM_W(4, arg0));
        var_v0 = MEM_W(0, arg0);
        if (var_v0 & 0x200) {
            temp_a2 = MEM_W(4, arg0);
            MEM_W(0, temp_a2) -= 1;
            var_v0 = MEM_W(0, arg0);
        }
        var_f0 = 0.0f;
        if (var_v0 & 0x40) {
            var_a2 = MEM_W(4, arg0);
            var_a1 = MEM_W(0, var_a2) >> 1;
        } else {
            var_a2 = MEM_W(4, arg0);
            var_a1 = MEM_W(0, var_a2);
        }
        var_v1 = 0;
        if (var_a1 > 0) {
            temp_t0 = var_a1 & 3;
            if (temp_t0 != 0) {
                var_v0_2 = var_a2 + 0 * 0x10;
                do {
                    temp_f4 = load_float(rdram, var_v0_2, 0x10);
                    ++var_v1;
                    var_v0_2 += 0x10;
                    var_f0 += temp_f4;
                } while (temp_t0 != var_v1);
                if (var_v1 != var_a1) {
                    goto block_11;
                }
            } else {
block_11:;
                var_v0_3 = var_a2 + var_v1 * 0x10;
                do {
                    temp_f8 = load_float(rdram, var_v0_3, 0x20);
                    temp_f10 = load_float(rdram, var_v0_3, 0x30);
                    temp_f0 = var_f0 + load_float(rdram, var_v0_3, 0x10);
                    temp_f16 = load_float(rdram, var_v0_3, 0x40);
                    var_v1 += 4;
                    var_v0_3 += 0x40;
                    var_f0 = temp_f0 + temp_f8 + temp_f10 + temp_f16;
                } while (var_v1 != var_a1);
            }
        }
        temp_f2 = load_float(rdram, arg0, 8);
        if (temp_f2 != 0.0f) {
            store_float(rdram, arg0, 8, var_f0 / temp_f2);
            return;
        }
        store_float(rdram, arg0, 8, 0.0f);
    }
}

extern "C" void func_80012D20(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const float temp_f20 = load_float(rdram, D_8009A660);
    int32_t var_s1 = S32(D_800B0EB0);
    int32_t var_s0 = 0;
    do {
        const float temp_f0 = frame.call_float(func_80071250, float(var_s0) * temp_f20);
        ++var_s0;
        var_s1 += 4;
        store_float(rdram, var_s1, -4, temp_f0);
    } while (var_s0 != 0x100);
    store_float(rdram, S32(D_800B0EB0), 0, 0.0f);
    store_float(rdram, S32(D_800B0EB0), 0x400, 1.0f);
    frame.call_float(func_8001A620, 0.0f);
}

extern "C" void func_80012DB8(uint8_t* rdram, recomp_context* ctx) {
    const float arg1 = ctx->f14.fl;
    float var_f14 = arg1;
    if (var_f14 >= 1.0f) {
        do {
            var_f14 -= 1.0f;
        } while (var_f14 >= 1.0f);
    }
    if (var_f14 == 0.0f) {
        return;
    }
    float var_f20 = 1.0f;
    if (1.0f < 30.0f) {
        do {
            const float temp_f6 = var_f14 - var_f20;
            var_f20 += 1.0f;
        } while (var_f20 < 30.0f);
    }
}

extern "C" void func_80012E74(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8001A0C8, S32(frame.local(0x24)), arg2, arg1);
    frame.call(func_8001A0C8, S32(frame.local(0x18)), arg3, arg1);
    frame.call(func_8001A174, arg0, S32(frame.local(0x24)), S32(frame.local(0x18)));
}

extern "C" void func_80012ECC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8001A0C8, S32(frame.local(0x24)), arg2, arg1);
    frame.call(func_8001A0C8, S32(frame.local(0x18)), arg3, arg1);
    frame.call(func_8001A174, arg0, S32(frame.local(0x24)), S32(frame.local(0x18)));
    frame.call(func_8001A2AC, arg0);
}

extern "C" void func_80012F2C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x68);
    const float sp64 = frame.call_float(func_80071250, arg1);
    const float temp_f0 = frame.call_float(func_80071410, arg1);
    const float temp_f4 = load_float(rdram, arg0);
    const float temp_f18 = 1.0f - temp_f0;
    const float sp58 = temp_f4;
    const float sp54 = load_float(rdram, arg0, 4);
    const float sp50 = load_float(rdram, arg0, 8);
    const float temp_f16 = load_float(rdram, arg2);
    const float temp_f12 = load_float(rdram, arg2, 4);
    const float temp_f14 = load_float(rdram, arg2, 8);
    const float temp_f2 = temp_f18 * temp_f16;
    const float temp_f8 = sp64 * temp_f14;
    const float sp20 = temp_f2 * temp_f12;
    const float temp_f4_2 = sp64 * temp_f12;
    const float sp18 = temp_f8;
    const float sp24 = temp_f2 * temp_f14;
    const float sp1C = temp_f4_2;
    store_float(rdram, arg0, 0, (temp_f2 * temp_f16 + temp_f0) * sp58 + sp54 * (sp20 + temp_f8) + sp50 * (sp24 - temp_f4_2));
    const float sp4C = temp_f16;
    const float temp_f2_2 = temp_f18 * temp_f12 * temp_f14;
    const float temp_f16_2 = sp64 * sp4C;
    store_float(rdram, arg0, 4, (sp20 - temp_f8) * temp_f4 + sp54 * (temp_f18 * temp_f12 * temp_f12 + temp_f0) + sp50 * (temp_f2_2 + temp_f16_2));
    store_float(rdram, arg0, 8, (sp24 + sp1C) * sp58 + sp54 * (temp_f2_2 - temp_f16_2) + sp50 * (temp_f18 * temp_f14 * temp_f14 + temp_f0));
}

extern "C" void func_800130AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x20);
    const float sp1C = frame.call_float(func_80071250, arg1);
    const float temp_f0 = frame.call_float(func_80071410, arg1);
    const float temp_f2 = load_float(rdram, arg0);
    const float temp_f12 = load_float(rdram, arg0, 4);
    const float temp_f10 = temp_f12 * temp_f0;
    const float temp_f16 = temp_f2 * sp1C;
    store_float(rdram, arg0, 0, temp_f2 * temp_f0 + temp_f12 * sp1C);
    store_float(rdram, arg0, 4, temp_f10 - temp_f16);
}

extern "C" void func_80013544(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float temp_f0 = load_float(rdram, arg1);
    const float temp_f2 = load_float(rdram, arg1, 4);
    const float temp_f12 = load_float(rdram, arg1, 8);
    store_float(rdram, arg0, 0, load_float(rdram, arg2, 0x30) + (temp_f0 * load_float(rdram, arg2) + temp_f2 * load_float(rdram, arg2, 0x10) + temp_f12 * load_float(rdram, arg2, 0x20)));
    store_float(rdram, arg0, 4, load_float(rdram, arg2, 0x34) + (temp_f0 * load_float(rdram, arg2, 4) + temp_f2 * load_float(rdram, arg2, 0x14) + temp_f12 * load_float(rdram, arg2, 0x24)));
    store_float(rdram, arg0, 8, load_float(rdram, arg2, 0x38) + (temp_f0 * load_float(rdram, arg2, 8) + temp_f2 * load_float(rdram, arg2, 0x18) + temp_f12 * load_float(rdram, arg2, 0x28)));
}

extern "C" void func_80013644(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(0x0, ctx->r29) = ctx->r4;
    const Frame frame(rdram, ctx, 0x60);
    int32_t var_t0 = arg1;
    if (MEM_W(0, frame.local(0x60)) != arg1) {
        int32_t var_v1 = MEM_W(0, frame.local(0x60));
        if (MEM_W(0, frame.local(0x60)) != arg2) {
            int32_t var_a3 = 0;
            int32_t var_t0_2 = arg1;
            do {
                int32_t var_a0 = var_v1;
                int32_t var_a1 = arg2;
                int32_t var_v0 = 1;
                float var_f18 = load_float(rdram, var_a1) * load_float(rdram, var_t0_2);
                if (1 != 4) {
                    do {
                        store_float(rdram, var_a0, 0, var_f18);
                        const float temp_f12 = load_float(rdram, var_a0);
                        ++var_v0;
                        const float temp_f14 = load_float(rdram, var_t0_2, 4) * load_float(rdram, var_a1, 0x10);
                        var_a0 += 4;
                        var_a1 += 4;
                        store_float(rdram, var_a0, -4, temp_f12 + temp_f14);
                        store_float(rdram, var_a0, -4, load_float(rdram, var_a0, -4) + load_float(rdram, var_t0_2, 8) * load_float(rdram, var_a1, 0x1c));
                        store_float(rdram, var_a0, -4, load_float(rdram, var_a0, -4) + load_float(rdram, var_t0_2, 0xc) * load_float(rdram, var_a1, 0x2c));
                        var_f18 = load_float(rdram, var_a1) * load_float(rdram, var_t0_2);
                    } while (var_v0 != 4);
                }
                store_float(rdram, var_a0, 0, var_f18);
                const int32_t temp_a0 = var_a0 + 4;
                const int32_t temp_a1 = var_a1 + 4;
                store_float(rdram, temp_a0, -4, load_float(rdram, var_a0) + load_float(rdram, var_t0_2, 4) * load_float(rdram, var_a1, 0x10));
                store_float(rdram, temp_a0, -4, load_float(rdram, temp_a0, -4) + load_float(rdram, var_t0_2, 8) * load_float(rdram, temp_a1, 0x1c));
                store_float(rdram, temp_a0, -4, load_float(rdram, temp_a0, -4) + load_float(rdram, var_t0_2, 0xc) * load_float(rdram, temp_a1, 0x2c));
                var_a3 += 0x10;
                var_v1 += 0x10;
                var_t0_2 += 0x10;
            } while (var_a3 != 0x40);
            return;
        }
    }
    int32_t var_v1_2 = S32(frame.local(0x20));
    do {
        int32_t var_a1_2 = arg2;
        int32_t var_a3_2 = var_v1_2;
        int32_t var_v0_2 = 1;
        float var_f18_2 = load_float(rdram, var_a1_2) * load_float(rdram, var_t0);
        if (1 != 4) {
            do {
                store_float(rdram, var_a3_2, 0, var_f18_2);
                const float temp_f12_2 = load_float(rdram, var_a3_2);
                ++var_v0_2;
                const float temp_f14_2 = load_float(rdram, var_t0, 4) * load_float(rdram, var_a1_2, 0x10);
                var_a1_2 += 4;
                var_a3_2 += 4;
                store_float(rdram, var_a3_2, -4, temp_f12_2 + temp_f14_2);
                store_float(rdram, var_a3_2, -4, load_float(rdram, var_a3_2, -4) + load_float(rdram, var_t0, 8) * load_float(rdram, var_a1_2, 0x1c));
                store_float(rdram, var_a3_2, -4, load_float(rdram, var_a3_2, -4) + load_float(rdram, var_t0, 0xc) * load_float(rdram, var_a1_2, 0x2c));
                var_f18_2 = load_float(rdram, var_a1_2) * load_float(rdram, var_t0);
            } while (var_v0_2 != 4);
        }
        store_float(rdram, var_a3_2, 0, var_f18_2);
        const int32_t temp_a1_2 = var_a1_2 + 4;
        const int32_t temp_a3 = var_a3_2 + 4;
        store_float(rdram, temp_a3, -4, load_float(rdram, var_a3_2) + load_float(rdram, var_t0, 4) * load_float(rdram, var_a1_2, 0x10));
        store_float(rdram, temp_a3, -4, load_float(rdram, temp_a3, -4) + load_float(rdram, var_t0, 8) * load_float(rdram, temp_a1_2, 0x1c));
        store_float(rdram, temp_a3, -4, load_float(rdram, temp_a3, -4) + load_float(rdram, var_t0, 0xc) * load_float(rdram, temp_a1_2, 0x2c));
        var_v1_2 += 0x10;
        var_t0 += 0x10;
    } while (U32(var_v1_2) < U32(S32(frame.local(0x60))));
    int32_t var_v1_3 = MEM_W(0, frame.local(0x60));
    int32_t var_a1_3 = S32(frame.local(0x20));
    do {
        const float temp_f16 = load_float(rdram, var_a1_3);
        var_a1_3 += 0x10;
        var_v1_3 += 0x10;
        store_float(rdram, var_v1_3, -0x10, temp_f16);
        store_float(rdram, var_v1_3, -0xc, load_float(rdram, var_a1_3, -0xc));
        store_float(rdram, var_v1_3, -8, load_float(rdram, var_a1_3, -8));
        store_float(rdram, var_v1_3, -4, load_float(rdram, var_a1_3, -4));
    } while (var_a1_3 != S32(frame.local(0x60)));
}

extern "C" void func_800138A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    float temp_f0 = 0, temp_f12 = 0, temp_f14 = 0, temp_f2 = 0;
    int32_t temp_v0 = 0, var_a0 = 0;
    var_a0 = arg0;
    temp_v0 = var_a0 + 0x30;
loop_1:;
    temp_f0 = load_float(rdram, var_a0);
    temp_f2 = load_float(rdram, var_a0, 4);
    temp_f12 = load_float(rdram, var_a0, 8);
    temp_f14 = load_float(rdram, var_a0, 0xc);
    store_float(rdram, var_a0, 0, load_float(rdram, arg1, 0x30) * temp_f14 + (temp_f0 * load_float(rdram, arg1) + temp_f2 * load_float(rdram, arg1, 0x10) + temp_f12 * load_float(rdram, arg1, 0x20)));
    store_float(rdram, var_a0, 4, load_float(rdram, arg1, 0x34) * temp_f14 + (temp_f0 * load_float(rdram, arg1, 4) + temp_f2 * load_float(rdram, arg1, 0x14) + temp_f12 * load_float(rdram, arg1, 0x24)));
    store_float(rdram, var_a0, 8, load_float(rdram, arg1, 0x38) * temp_f14 + (temp_f0 * load_float(rdram, arg1, 8) + temp_f2 * load_float(rdram, arg1, 0x18) + temp_f12 * load_float(rdram, arg1, 0x28)));
    store_float(rdram, var_a0, 0xc, load_float(rdram, arg1, 0x3c) * temp_f14 + (temp_f0 * load_float(rdram, arg1, 0xc) + temp_f2 * load_float(rdram, arg1, 0x1c) + temp_f12 * load_float(rdram, arg1, 0x2c)));
    if (var_a0 != temp_v0) {
        var_a0 += 0x10;
        goto loop_1;
    }
}

extern "C" void func_80013998(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    float temp_f0 = 0, temp_f12 = 0, temp_f14 = 0, temp_f16 = 0, temp_f18 = 0, temp_f2 = 0;
    int32_t temp_v0 = 0, var_a0 = 0;
    var_a0 = arg0;
    temp_v0 = var_a0 + 0x30;
loop_1:;
    temp_f0 = load_float(rdram, var_a0);
    temp_f2 = load_float(rdram, var_a0, 4);
    temp_f12 = load_float(rdram, var_a0, 8);
    temp_f14 = load_float(rdram, arg1, 0x20) * temp_f12 + (temp_f0 * load_float(rdram, arg1) + temp_f2 * load_float(rdram, arg1, 0x10));
    temp_f16 = load_float(rdram, arg1, 0x24) * temp_f12 + (temp_f0 * load_float(rdram, arg1, 4) + temp_f2 * load_float(rdram, arg1, 0x14));
    temp_f18 = load_float(rdram, arg1, 0x28) * temp_f12 + (temp_f0 * load_float(rdram, arg1, 8) + temp_f2 * load_float(rdram, arg1, 0x18));
    if (var_a0 != temp_v0) {
        store_float(rdram, var_a0, 0, temp_f14);
        store_float(rdram, var_a0, 4, temp_f16);
        store_float(rdram, var_a0, 8, temp_f18);
        var_a0 += 0x10;
        goto loop_1;
    }
    store_float(rdram, var_a0, 0, load_float(rdram, arg1, 0x30) + temp_f14);
    store_float(rdram, var_a0, 4, load_float(rdram, arg1, 0x34) + temp_f16);
    store_float(rdram, var_a0, 8, load_float(rdram, arg1, 0x38) + temp_f18);
}

extern "C" void func_80013A50(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x60);
    int32_t temp_a1 = 0, var_a1 = 0, var_a1_2 = 0, var_v1 = 0, var_v1_2 = 0, var_a0 = 0, var_a0_2 = 0, var_a2 = 0, var_a3 = 0, var_t0 = 0, var_t1 = 0, var_v0 = 0;
    float temp_f12 = 0, temp_f14 = 0, temp_f6 = 0, var_f18 = 0;
    var_v1 = S32(frame.local(0x20));
    var_t0 = 0;
    var_t1 = arg1;
    do {
        var_a1 = var_v1;
        var_a3 = arg2;
        var_a0 = 4;
        var_f18 = load_float(rdram, var_a3) * load_float(rdram, var_t1);
        if (4 != 0xC) {
            do {
                store_float(rdram, var_a1, 0, var_f18);
                temp_f12 = load_float(rdram, var_a1);
                var_a0 += 4;
                temp_f14 = load_float(rdram, var_t1, 4) * load_float(rdram, var_a3, 0x10);
                var_a1 += 4;
                var_a3 += 4;
                store_float(rdram, var_a1, -4, temp_f12 + temp_f14);
                store_float(rdram, var_a1, -4, load_float(rdram, var_a1, -4) + load_float(rdram, var_t1, 8) * load_float(rdram, var_a3, 0x1c));
                var_f18 = load_float(rdram, var_a3) * load_float(rdram, var_t1);
            } while (var_a0 != 0xC);
        }
        store_float(rdram, var_a1, 0, var_f18);
        temp_a1 = var_a1 + 4;
        store_float(rdram, temp_a1, -4, load_float(rdram, var_a1) + load_float(rdram, var_t1, 4) * load_float(rdram, var_a3, 0x10));
        store_float(rdram, temp_a1, -4, load_float(rdram, temp_a1, -4) + load_float(rdram, var_t1, 8) * load_float(rdram, var_a3, 0x20));
        var_t0 += 0x10;
        var_v1 += 0x10;
        var_t1 += 0x10;
    } while (var_t0 < 0x30);
    var_v1_2 = S32(frame.local(0x20));
    var_a0_2 = arg0;
    do {
        var_v0 = 0;
        var_a1_2 = var_v1_2;
        var_a2 = var_a0_2;
loop_6:;
        temp_f6 = load_float(rdram, var_a1_2);
        ++var_v0;
        var_a1_2 += 4;
        var_a2 += 4;
        store_float(rdram, var_a2, -4, temp_f6);
        if (var_v0 != 3) {
            goto loop_6;
        }
        var_v1_2 += 0x10;
        var_a0_2 += 0x10;
    } while (var_v1_2 != S32(frame.local(0x50)));
}

extern "C" void func_80013B78(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const Frame frame(rdram, ctx, 0x58);
    const float sp54 = frame.call_float(func_8001A674, arg1);
    const float sp48 = frame.call_float(func_8001A620, arg1);
    const float sp50 = frame.call_float(func_8001A674, arg2);
    const float sp44 = frame.call_float(func_8001A620, arg2);
    const float sp40 = frame.call_float(func_8001A620, arg3);
    const float temp_f0 = frame.call_float(func_8001A674, arg3);
    const float temp_f4 = sp50 * temp_f0;
    store_float(rdram, arg0, 8, -sp44);
    store_float(rdram, arg0, 0xc, 0.0f);
    store_float(rdram, arg0, 0, temp_f4);
    store_float(rdram, arg0, 4, sp50 * sp40);
    const float temp_f4_2 = sp48 * temp_f0;
    const float temp_f18 = sp54 * sp40;
    const float sp20 = temp_f4_2;
    store_float(rdram, arg0, 0x10, temp_f4_2 * sp44 - temp_f18);
    const float temp_f4_3 = sp48 * sp40;
    const float temp_f10 = sp54 * temp_f0;
    const float sp24 = temp_f4_3;
    const float sp28 = temp_f10;
    store_float(rdram, arg0, 0x14, temp_f4_3 * sp44 + temp_f10);
    store_float(rdram, arg0, 0x1c, 0.0f);
    store_float(rdram, arg0, 0x18, sp48 * sp50);
    store_float(rdram, arg0, 0x20, temp_f10 * sp44 + temp_f4_3);
    store_float(rdram, arg0, 0x24, temp_f18 * sp44 - sp20);
    store_float(rdram, arg0, 0x2c, 0.0f);
    store_float(rdram, arg0, 0x30, 0.0f);
    store_float(rdram, arg0, 0x34, 0.0f);
    store_float(rdram, arg0, 0x38, 0.0f);
    store_float(rdram, arg0, 0x3c, 1.0f);
    store_float(rdram, arg0, 0x28, sp54 * sp50);
}

extern "C" void func_80013CC4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x68);
    store_float(rdram, arg0, 0, arg1);
    store_float(rdram, arg0, 4, 0.0f);
    store_float(rdram, arg0, 8, 0.0f);
    store_float(rdram, arg0, 0xc, 0.0f);
    store_float(rdram, arg0, 0x10, 0.0f);
    store_float(rdram, arg0, 0x14, arg1);
    store_float(rdram, arg0, 0x18, 0.0f);
    store_float(rdram, arg0, 0x1c, 0.0f);
    store_float(rdram, arg0, 0x20, 0.0f);
    store_float(rdram, arg0, 0x24, 0.0f);
    store_float(rdram, arg0, 0x28, arg1);
    store_float(rdram, arg0, 0x2c, 0.0f);
    store_float(rdram, arg0, 0x30, load_float(rdram, arg2));
    store_float(rdram, arg0, 0x34, load_float(rdram, arg2, 4));
    store_float(rdram, arg0, 0x3c, 1.0f);
    store_float(rdram, arg0, 0x38, load_float(rdram, arg2, 8));
    const float temp_f0 = load_float(rdram, arg3);
    if (temp_f0 != 0.0f || load_float(rdram, arg3, 4) != 0.0f || load_float(rdram, arg3, 8) != 0.0f) {
        frame.call(func_80013B78, S32(frame.local(0x28)), temp_f0, load_float(rdram, arg3, 4), load_float(rdram, arg3, 8));
        store_float(rdram, frame.local(0x58), 0, load_float(rdram, arg4));
        store_float(rdram, frame.local(0x5C), 0, load_float(rdram, arg4, 4));
        store_float(rdram, frame.local(0x60), 0, load_float(rdram, arg4, 8));
        frame.call(func_800138A4, arg0, S32(frame.local(0x28)));
        return;
    }
    store_float(rdram, arg0, 0x30, load_float(rdram, arg0, 0x30) + load_float(rdram, arg4));
    store_float(rdram, arg0, 0x34, load_float(rdram, arg0, 0x34) + load_float(rdram, arg4, 4));
    store_float(rdram, arg0, 0x38, load_float(rdram, arg0, 0x38) + load_float(rdram, arg4, 8));
}

extern "C" void func_80013E04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const Frame frame(rdram, ctx, 0x48);
    if (arg5 == 1.0f) {
        frame.call(func_80013CC4, arg0, arg1, arg2, arg3, arg4);
        return;
    }
    arg1 *= arg5;
    frame.call(func_8001A148, S32(frame.local(0x3C)), arg2, arg5);
    frame.call(func_8001A148, S32(frame.local(0x30)), arg3, arg5);
    frame.call(func_8001A148, S32(frame.local(0x24)), arg4, arg5);
    frame.call(func_80013CC4, arg0, arg1, S32(frame.local(0x3C)), S32(frame.local(0x30)), S32(frame.local(0x24)));
}

extern "C" void func_80013EB8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x58);
    float var_f12 = 0.0f;
    float var_f14 = 0.0f;
    const float sp3C = load_float(rdram, arg1, 0x28);
    const float sp38 = load_float(rdram, arg1);
    const float sp34 = load_float(rdram, arg1, 0x14);
    float temp_f0 = sp3C * (sp38 * sp34);
    if (temp_f0 >= 0.0f) {
        var_f14 = 0.0f + temp_f0;
    } else {
        var_f12 = 0.0f + temp_f0;
    }
    const float temp_f16 = load_float(rdram, arg1, 0x20);
    const float sp2C = load_float(rdram, arg1, 4);
    const float sp28 = load_float(rdram, arg1, 0x18);
    float temp_f0_2 = temp_f16 * (sp2C * sp28);
    if (temp_f0_2 >= 0.0f) {
        var_f14 += temp_f0_2;
    } else {
        var_f12 += temp_f0_2;
    }
    const float sp24 = load_float(rdram, arg1, 0x24);
    const float temp_f2 = load_float(rdram, arg1, 8);
    const float sp1C = load_float(rdram, arg1, 0x10);
    float temp_f0_3 = sp24 * (temp_f2 * sp1C);
    if (temp_f0_3 >= 0.0f) {
        var_f14 += temp_f0_3;
    } else {
        var_f12 += temp_f0_3;
    }
    float temp_f0_4 = temp_f16 * (-temp_f2 * sp34);
    if (temp_f0_4 >= 0.0f) {
        var_f14 += temp_f0_4;
    } else {
        var_f12 += temp_f0_4;
    }
    float temp_f0_5 = sp3C * (-sp2C * sp1C);
    if (temp_f0_5 >= 0.0f) {
        var_f14 += temp_f0_5;
    } else {
        var_f12 += temp_f0_5;
    }
    float temp_f0_6 = sp24 * (-sp38 * sp28);
    if (temp_f0_6 >= 0.0f) {
        var_f14 += temp_f0_6;
    } else {
        var_f12 += temp_f0_6;
    }
    const float temp_f2_2 = var_f14 + var_f12;
    const float temp_f16_2 = temp_f2_2 / (var_f14 - var_f12);
    float sp44 = temp_f16_2;
    if (temp_f16_2 < 0.0f) {
        sp44 = -temp_f16_2;
    }
    if (temp_f2_2 == 0.0f || sp44 < load_float(rdram, D_8009A664)) {
        frame.call(func_8003C8A8, D_8009A640);
        return;
    }
    const float temp_f0_7 = 1.0f / temp_f2_2;
    store_float(rdram, arg0, 0, (sp34 * sp3C - sp24 * sp28) * temp_f0_7);
    store_float(rdram, arg0, 0x10, -(load_float(rdram, arg1, 0x10) * load_float(rdram, arg1, 0x28) - load_float(rdram, arg1, 0x20) * load_float(rdram, arg1, 0x18)) * temp_f0_7);
    store_float(rdram, arg0, 0x20, (load_float(rdram, arg1, 0x10) * load_float(rdram, arg1, 0x24) - load_float(rdram, arg1, 0x20) * load_float(rdram, arg1, 0x14)) * temp_f0_7);
    store_float(rdram, arg0, 4, -(load_float(rdram, arg1, 4) * load_float(rdram, arg1, 0x28) - load_float(rdram, arg1, 0x24) * load_float(rdram, arg1, 8)) * temp_f0_7);
    store_float(rdram, arg0, 0x14, (load_float(rdram, arg1) * load_float(rdram, arg1, 0x28) - load_float(rdram, arg1, 0x20) * load_float(rdram, arg1, 8)) * temp_f0_7);
    store_float(rdram, arg0, 0x24, -(load_float(rdram, arg1) * load_float(rdram, arg1, 0x24) - load_float(rdram, arg1, 0x20) * load_float(rdram, arg1, 4)) * temp_f0_7);
    store_float(rdram, arg0, 8, (load_float(rdram, arg1, 4) * load_float(rdram, arg1, 0x18) - load_float(rdram, arg1, 0x14) * load_float(rdram, arg1, 8)) * temp_f0_7);
    store_float(rdram, arg0, 0x18, -(load_float(rdram, arg1) * load_float(rdram, arg1, 0x18) - load_float(rdram, arg1, 0x10) * load_float(rdram, arg1, 8)) * temp_f0_7);
    store_float(rdram, arg0, 0x28, (load_float(rdram, arg1) * load_float(rdram, arg1, 0x14) - load_float(rdram, arg1, 0x10) * load_float(rdram, arg1, 4)) * temp_f0_7);
    store_float(rdram, arg0, 0x30, -(load_float(rdram, arg0, 0x20) * load_float(rdram, arg1, 0x38) + (load_float(rdram, arg1, 0x30) * load_float(rdram, arg0) + load_float(rdram, arg1, 0x34) * load_float(rdram, arg0, 0x10))));
    store_float(rdram, arg0, 0x34, -(load_float(rdram, arg0, 0x24) * load_float(rdram, arg1, 0x38) + (load_float(rdram, arg1, 0x30) * load_float(rdram, arg0, 4) + load_float(rdram, arg1, 0x34) * load_float(rdram, arg0, 0x14))));
    store_float(rdram, arg0, 0xc, 0.0f);
    store_float(rdram, arg0, 0x1c, 0.0f);
    store_float(rdram, arg0, 0x2c, 0.0f);
    store_float(rdram, arg0, 0x3c, 1.0f);
    store_float(rdram, arg0, 0x38, -(load_float(rdram, arg0, 0x28) * load_float(rdram, arg1, 0x38) + (load_float(rdram, arg1, 0x30) * load_float(rdram, arg0, 8) + load_float(rdram, arg1, 0x34) * load_float(rdram, arg0, 0x18))));
}
