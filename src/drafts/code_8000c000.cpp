#include "drafts.h"

extern "C" void func_8000C050(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(0x37c, MEM_W(0, D_800821B0)) > 0) {
        do {
            frame.call(func_8002BF30, MEM_W(0x380, MEM_W(0, D_800821B0)) + var_s0 * 0x10, arg0);
            ++var_s0;
        } while (var_s0 < MEM_W(0x37c, MEM_W(0, D_800821B0)));
    }
}

extern "C" void func_8000C164(uint8_t* rdram, recomp_context* ctx) {
    int32_t var_a0 = 0;
    if (0 < 2) {
        do {
            if (MEM_W(0, S32(D_800BAAD4) + MEM_W(0, S32(D_800ABE30) + var_a0 * 4) * 0x18A0) != 0) {
                MEM_W(0x2e4, MEM_W(0, var_a0 * 4 + S32(D_800ABE30)) * 0x18A0 + S32(D_800BA7F0)) -= 1;
            }
            ++var_a0;
        } while (var_a0 < 2);
    }
}

extern "C" void func_8000C2AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp24 = 0;
    if (MEM_W(0, D_8007DF94) == 2 && MEM_W(0, D_800923E4) != 0x11 && MEM_W(0, D_800923E4) != 0x12 && MEM_W(0, D_800923E4) != 0x13 && MEM_W(0, D_80092CB0) == 0 && S32(frame.call(func_80003658, arg0, 0x10)) != 0) {
        frame.call(func_8004C1F4);
    }
    if (MEM_W(0, D_8007DF94) == 2) {
        if (MEM_W(0, D_8007DFA0) != 0) {
            sp24 = MEM_W(0, D_8007DFA4) == 0;
        } else {
            sp24 = MEM_W(0, D_8007DF9C);
            if (MEM_W(0, D_8007DF9C) == 0) {
                MEM_W(0, D_8007DF9C) = MEM_W(0, D_8007DF98);
            } else {
                MEM_W(0, D_8007DF9C) -= 1;
            }
        }
        MEM_W(0, D_8007DFA4) = 0;
    } else {
        sp24 = MEM_W(0, D_8007D794);
    }
    if (sp24 == 0) {
        switch (MEM_W(0, D_8007DF94)) {
        case 1:
            frame.call(func_80003DA4, D_8007DFA8, D_800B7400);
            break;
        case 2:
            frame.call(func_80003E74, D_8007DFA8, D_800B7400);
            break;
        }
        if (MEM_W(0, D_800923E4) == 5) {
            frame.call(func_80003E74, D_8007E028, D_800B7400);
        }
        frame.call(func_8000C164);
    }
    ctx->r2 = sp24;
}

extern "C" void func_8000C480(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = 0, sp18 = 0, temp_at = 0, temp_t6 = 0;
    if (MEM_W(0, D_80080D94) != 0) {
        sp1C = MEM_W(0, D_80080D94);
    } else {
        sp1C = 1;
    }
    if (MEM_W(0, D_800923E4) == 5) {
        sp1C = 1;
    }
    sp18 = 0;
    if (sp18 < sp1C) {
loop_6:;
        if (S32(frame.call(func_80007FE4, sp18 * 0x18A0 + S32(D_800BA7F0))) == 0) {
        } else {
            temp_t6 = sp18 + 1;
            temp_at = temp_t6 < sp1C;
            sp18 = temp_t6;
            if (temp_at != 0) {
                goto loop_6;
            }
        }
    }
    ctx->r2 = sp18 == sp1C;
}

extern "C" void func_8000CF70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x70);
    float temp_f0 = 0, var_f0 = 0;
    int32_t temp_a0 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_a2 = 0, temp_a3 = 0, var_v1 = 0, var_v1_2 = 0, temp_t0 = 0, temp_v0 = 0, temp_v0_2 = 0;
    temp_v0 = MEM_W(0x7c, arg0);
    if (MEM_W(0x2f4, temp_v0) != 0) {
        var_v1 = MEM_W(0x70, arg0);
        temp_t0 = MEM_BU(9, MEM_W(0xe30, temp_v0 + (arg0 - temp_v0 - 0x94) / 132 * 4));
        switch (temp_t0) {
        case 1:
            if (MEM_W(0, D_8007DF5C) == 0) {
                var_v1 = var_v1 >> 2;
                var_f0 = load_float(rdram, temp_v0, 0x3b4);
                if (var_f0 < 0.0f) {
                    var_f0 = -var_f0;
                }
                if (load_float(rdram, D_8009A4A0) < var_f0) {
                    var_v1 += 8;
                }
            }
            break;
        case 4:
            var_v1 = 0;
            break;
        }
        if (var_v1 != 0 || MEM_W(0x74, arg0) != 0) {
            MEM_W(0, frame.local(0x6C)) = temp_t0;
            MEM_W(0, frame.local(0x68)) = var_v1;
            frame.call(func_8001A04C, S32(frame.local(0x58)), arg0 + 0x30, temp_v0 + 0x360, -load_float(rdram, temp_v0, 0x380));
            temp_a1 = arg0 + 0x58;
            temp_a2 = arg0 + 0x64;
            if (MEM_W(0x74, arg0) != 0) {
                MEM_W(0, frame.local(0x34)) = temp_a1;
                MEM_W(0, frame.local(0x30)) = temp_a2;
                frame.call(func_8001A1C0, S32(frame.local(0x40)), temp_a1, temp_a2);
                frame.call(func_8001A0C8, S32(frame.local(0x40)), S32(frame.local(0x58)), S32(frame.local(0x40)));
            } else {
                temp_v0_2 = MEM_W(0x7c, arg0);
                if (load_float(rdram, temp_v0_2, 0x3b4) < 0.0f) {
                    frame.call(func_80019F94, S32(frame.local(0x40)), temp_v0_2 + 0x14);
                    MEM_W(0, frame.local(0x30)) = arg0 + 0x64;
                    MEM_W(0, frame.local(0x34)) = arg0 + 0x58;
                } else {
                    frame.call(func_80019F60, S32(frame.local(0x40)), temp_v0_2 + 0x14);
                    MEM_W(0, frame.local(0x30)) = arg0 + 0x64;
                    MEM_W(0, frame.local(0x34)) = arg0 + 0x58;
                }
            }
            frame.call(func_8001A174, S32(frame.local(0x4C)), MEM_W(0x7c, arg0) + 0x360, S32(frame.local(0x40)));
            temp_f0 = frame.call_float(wdc_length3, S32(frame.local(0x4C)));
            if (temp_f0 > 0.000009953976f) {
                frame.call(func_8001A140, S32(frame.local(0x4C)), std::bit_cast<int32_t>(load_float(rdram, D_8009A4A4) / temp_f0));
            } else {
                frame.call(func_8001A148, S32(frame.local(0x4C)), MEM_W(0x7c, arg0) + 0x24, 0.11f);
            }
            temp_a0 = arg0 + 0x40;
            MEM_W(0, frame.local(0x2C)) = temp_a0;
            frame.call(func_80019F60, temp_a0, MEM_W(0, frame.local(0x34)));
            frame.call(func_80019F60, arg0 + 0x4C, MEM_W(0, frame.local(0x30)));
            frame.call(func_8001A0C8, MEM_W(0, frame.local(0x34)), S32(frame.local(0x58)), S32(frame.local(0x4C)));
            frame.call(func_8001A008, MEM_W(0, frame.local(0x30)), S32(frame.local(0x58)), S32(frame.local(0x4C)));
            temp_a3 = MEM_W(0x74, arg0);
            if (temp_a3 != 0) {
                if (MEM_W(0x78, arg0) != 0) {
                    MEM_W(0x80, arg0) = frame.call(func_80008C54, MEM_W(0, frame.local(0x2C)), MEM_W(0x80, arg0), MEM_W(0, frame.local(0x68)), temp_a3, MEM_W(0, frame.local(0x6C)));
                    MEM_W(0x78, arg0) -= 1;
                } else {
                    MEM_W(0x80, arg0) = frame.call(func_80008C04, MEM_W(0, frame.local(0x2C)), MEM_W(0x80, arg0), MEM_W(0, frame.local(0x68)), temp_a3, MEM_W(0, frame.local(0x6C)));
                    MEM_W(0x78, arg0) = 5;
                }
            } else {
                MEM_W(0, frame.local(0x68)) = (MEM_W(0, frame.local(0x68)) >> 2) + 1;
            }
            var_v1_2 = MEM_W(0, frame.local(0x68));
        } else {
            temp_a1_2 = MEM_W(0x80, arg0);
            MEM_W(0, frame.local(0x68)) = var_v1;
            if (temp_a1_2 != 0) {
                MEM_W(0, frame.local(0x68)) = var_v1;
                MEM_W(0x80, arg0) = frame.call(func_80008BD4, arg0 + 0x58, temp_a1_2);
            }
            var_v1_2 = MEM_W(0, frame.local(0x68));
            MEM_W(0x78, arg0) = 0;
        }
        MEM_W(0x74, arg0) = var_v1_2;
    }
}

extern "C" void func_8000D260(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0xb0);
    int32_t temp_v0 = 0;
    if (MEM_W(0xac8, arg0) != 0) {
        MEM_W(0x104, arg0) = 0;
        MEM_W(0x188, arg0) = 0;
        if (load_float(rdram, arg0, 0xac0) > 6.0f && ((temp_v0 = MEM_W(0, D_800BB224) - MEM_W(0xa34, arg0), temp_v0 < 3 == 0) || temp_v0 < -1 || frame.call_float(func_8001A22C, arg0 + 0x44, D_800BA834) > 25600.0f)) {
            MEM_W(0x20c, arg0) = 0;
            MEM_W(0x290, arg0) = 0;
        }
    }
    int32_t var_s6 = 0;
    if (MEM_W(0xb78, arg0) != 0) {
        const float temp_f2 = load_float(rdram, arg0, 0x3a4);
        if (temp_f2 > 1.0f) {
            MEM_W(0, frame.local(0xA4)) = TRUNC_W_S(2.0f * (temp_f2 - 1.0f));
        } else {
            MEM_W(0, frame.local(0xA4)) = TRUNC_W_S(0.0f);
        }
        const float temp_f26 = load_float(rdram, D_8009A4A8);
        const float temp_f22 = load_float(rdram, D_8009A4AC);
        int32_t var_fp = arg0;
        do {
            const int32_t temp_s4 = MEM_BU(9, MEM_W(0xe30, var_fp));
            const int32_t temp_v0_2 = arg0 + var_s6 * 0x84;
            if (temp_s4 != 1) {
                int32_t temp_s5 = MEM_W(0x104, temp_v0_2) - MEM_W(0, frame.local(0xA4));
                const int32_t temp_s0 = temp_v0_2 + 0xC4;
                if (temp_s5 >= 0x31) {
                    const int32_t temp_s1 = arg0 + 0x24;
                    frame.call(func_8001A280, S32(frame.local(0x84)), arg0 + 0x44, temp_s0);
                    frame.call(func_80019F60, S32(frame.local(0x90)), temp_s0);
                    const float result1 = frame.call_float(func_8001A090, temp_s1, S32(frame.local(0x84)));
                    frame.call(func_8001A040, S32(frame.local(0x90)), temp_s1, std::bit_cast<int32_t>(result1 * (-0.75f * (load_float(rdram, S32(D_8007E540) + MEM_W(0xb74, arg0) * 4) - temp_f22))));
                    frame.call(func_8001A140, S32(frame.local(0x84)), MEM_W(0, S32(D_8007E540) + MEM_W(0xb74, arg0) * 4));
                    const int32_t temp_v0_3 = MEM_W(0xb74, arg0);
                    if (temp_v0_3 < 6) {
                        MEM_W(0xb74, arg0) = temp_v0_3 + 1;
                    } else {
                        MEM_W(0xb74, arg0) = 0;
                    }
                    frame.call(func_8001A040, S32(frame.local(0x84)), arg0 + 0x3A8, 0x3F000000);
                    store_float(rdram, frame.local(0x98), 0, load_float(rdram, frame.local(0x98)) - temp_f26);
                    frame.call(func_80008ED8, MEM_W(0xb78, arg0), S32(frame.local(0x90)), temp_s5, S32(frame.local(0x84)), temp_s4 == 0, MEM_W(0x9c0, arg0));
                }
            }
            ++var_s6;
            var_fp += 4;
        } while (var_s6 != 4);
    }
    int32_t var_s1 = arg0 + 0x94;
    int32_t var_s0 = 0;
    do {
        frame.call(func_8000CF70, var_s1);
        var_s0 += 0x84;
        var_s1 += 0x84;
    } while (var_s0 != 0x210);
}

extern "C" void func_8000D530(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    int32_t temp_a0 = 0, temp_a0_3 = 0, temp_t2 = 0, temp_t6 = 0, temp_t6_2 = 0, temp_t6_3 = 0, temp_t6_4 = 0, temp_t6_5 = 0, temp_t7 = 0, temp_t7_2 = 0, temp_t7_3 = 0, temp_t7_4 = 0, temp_t7_5 = 0, temp_t8 = 0, temp_t8_2 = 0, temp_t8_3 = 0, temp_t9 = 0, temp_t9_2 = 0, temp_t9_3 = 0, temp_t9_4 = 0, var_t1 = 0, var_a3 = 0, var_a3_2 = 0, temp_a0_2 = 0, temp_a0_4 = 0, temp_a0_5 = 0, temp_a0_6 = 0, temp_a0_7 = 0, var_s0 = 0, var_s0_2 = 0;
    uint32_t temp_v0 = 0;
    temp_t6 = (U32(arg3) >> 0x10) & 0xFF;
    temp_t7 = (U32(arg3) >> 8) & 0xFF;
    temp_v0 = U32(arg3) >> 0x18;
    var_t1 = 0;
    if (arg2 > 0) {
        temp_t2 = arg2 & 3;
        if (temp_t2 != 0) {
            temp_a0 = 0 * 2;
            var_a3 = arg1 + temp_a0;
            var_s0 = arg0 + temp_a0;
            do {
                temp_a0_2 = MEM_HU(0, var_a3);
                ++var_t1;
                var_a3 += 2;
                temp_t9 = (temp_a0_2 >> 8) & 0xF8;
                temp_t6_2 = (temp_a0_2 >> 3) & 0xF8;
                temp_t7_2 = (temp_a0_2 * 4) & 0xF8;
                var_s0 += 2;
                MEM_H(-2, var_s0) = int16_t((((temp_t9 | (temp_t9 >> 5)) * temp_v0) & 0xF800) | ((U32((temp_t6_2 | (temp_t6_2 >> 5)) * temp_t6) >> 5) & 0x7C0) | ((U32((temp_t7_2 | (temp_t7_2 >> 5)) * temp_t7) >> 0xA) & 0x3E) | (temp_a0_2 & 1));
            } while (temp_t2 != var_t1);
            if (var_t1 != arg2) {
                goto block_5;
            }
        } else {
block_5:;
            temp_a0_3 = var_t1 * 2;
            var_a3_2 = arg1 + temp_a0_3;
            var_s0_2 = arg0 + temp_a0_3;
            do {
                temp_a0_4 = MEM_HU(0, var_a3_2);
                var_s0_2 += 8;
                var_a3_2 += 8;
                temp_t8 = (temp_a0_4 >> 8) & 0xF8;
                temp_t6_3 = (temp_a0_4 >> 3) & 0xF8;
                temp_t9_2 = (temp_a0_4 * 4) & 0xF8;
                MEM_H(-8, var_s0_2) = int16_t((((temp_t8 | (temp_t8 >> 5)) * temp_v0) & 0xF800) | ((U32((temp_t6_3 | (temp_t6_3 >> 5)) * temp_t6) >> 5) & 0x7C0) | ((U32((temp_t9_2 | (temp_t9_2 >> 5)) * temp_t7) >> 0xA) & 0x3E) | (temp_a0_4 & 1));
                temp_a0_5 = MEM_HU(-6, var_a3_2);
                temp_t9_3 = (temp_a0_5 >> 8) & 0xF8;
                temp_t8_2 = (temp_a0_5 >> 3) & 0xF8;
                temp_t7_3 = (temp_a0_5 * 4) & 0xF8;
                MEM_H(-6, var_s0_2) = int16_t((((temp_t9_3 | (temp_t9_3 >> 5)) * temp_v0) & 0xF800) | ((U32((temp_t8_2 | (temp_t8_2 >> 5)) * temp_t6) >> 5) & 0x7C0) | ((U32((temp_t7_3 | (temp_t7_3 >> 5)) * temp_t7) >> 0xA) & 0x3E) | (temp_a0_5 & 1));
                temp_a0_6 = MEM_HU(-4, var_a3_2);
                temp_t7_4 = (temp_a0_6 >> 8) & 0xF8;
                temp_t9_4 = (temp_a0_6 >> 3) & 0xF8;
                temp_t6_4 = (temp_a0_6 * 4) & 0xF8;
                MEM_H(-4, var_s0_2) = int16_t((((temp_t7_4 | (temp_t7_4 >> 5)) * temp_v0) & 0xF800) | ((U32((temp_t9_4 | (temp_t9_4 >> 5)) * temp_t6) >> 5) & 0x7C0) | ((U32((temp_t6_4 | (temp_t6_4 >> 5)) * temp_t7) >> 0xA) & 0x3E) | (temp_a0_6 & 1));
                temp_a0_7 = MEM_HU(-2, var_a3_2);
                temp_t6_5 = (temp_a0_7 >> 8) & 0xF8;
                temp_t7_5 = (temp_a0_7 >> 3) & 0xF8;
                temp_t8_3 = (temp_a0_7 * 4) & 0xF8;
                MEM_H(-2, var_s0_2) = int16_t((((temp_t6_5 | (temp_t6_5 >> 5)) * temp_v0) & 0xF800) | ((U32((temp_t7_5 | (temp_t7_5 >> 5)) * temp_t6) >> 5) & 0x7C0) | ((U32((temp_t8_3 | (temp_t8_3 >> 5)) * temp_t7) >> 0xA) & 0x3E) | (temp_a0_7 & 1));
            } while (var_s0_2 != arg2 * 2 + arg0);
        }
    }
}

extern "C" void func_8000D84C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t temp_t6 = arg0 & 0xFFFF;
    const int32_t temp_t7 = arg1 & 0xFFFF;
    const int32_t temp_t0 = temp_t7 >> 0xB;
    const int32_t temp_t9 = (temp_t7 >> 1) & 0x1F;
    const int32_t temp_t8 = (temp_t7 >> 6) & 0x1F;
    ctx->r2 = (((((((temp_t6 >> 0xB) - temp_t0) * arg2) >> 8) + temp_t0) << 0xB) + (((((((temp_t6 >> 6) & 0x1F) - temp_t8) * arg2) >> 8) + temp_t8) << 6) + ((((((temp_t6 >> 1) & 0x1F) - temp_t9) * arg2) >> 8) + temp_t9) * 2 + 1) & 0xFFFF;
}

extern "C" void func_8000D8F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_a1 = 0, temp_v0 = 0, temp_v1 = 0;
    uint32_t temp_a2 = 0, temp_a3 = 0;
    temp_a2 = U32(MEM_W(0x9c0, arg0));
    temp_a3 = U32(MEM_W(0x9c4, arg0));
    temp_v0 = (temp_a2 >> 0x18) - (temp_a3 >> 0x18);
    temp_v1 = ((temp_a2 >> 0x10) & 0xFF) - ((temp_a3 >> 0x10) & 0xFF);
    temp_a1 = ((temp_a2 >> 8) & 0xFF) - ((temp_a3 >> 8) & 0xFF);
    if (temp_v0 * temp_v0 + temp_v1 * temp_v1 + temp_a1 * temp_a1 >= 0xC1) {
        ++MEM_W(0xb6c, arg0);
        goto block_3;
    }
    if (MEM_W(0xb6c, arg0) != MEM_W(0x5e0, arg0)) {
block_3:;
        if (MEM_W(0xb68, arg0) == 0) {
            MEM_H(0x484, arg0) = frame.call(func_8000D84C, 0xF8DF, MEM_HU(4, MEM_W(0x84, MEM_W(0, arg0))), 0);
            if (MEM_W(0x2e8, arg0) != 0) {
                frame.call(func_80019EC4, arg0 + 0x46C, MEM_W(0x98, MEM_W(0, arg0)) + 0xC, 8);
                frame.call(func_80019EC4, arg0 + 0x474, MEM_W(0x98, MEM_W(0, arg0)) + 0x14, 6);
            } else {
                frame.call(func_8000D530, arg0 + 0x46C, MEM_W(0x94, MEM_W(0, arg0)) + 0xC, 4, S32(U32(MEM_W(0x9c0, arg0))));
            }
            if (MEM_W(0x14, MEM_W(0, D_8007FD54)) & 4) {
                frame.call(func_80019EC4, arg0 + 0x444, MEM_W(0x90, MEM_W(0, arg0)) + 4, 0x1C);
                if (MEM_W(0x2e8, arg0) == 0) {
                    frame.call(func_80019EC4, arg0 + 0x474, MEM_W(0x98, MEM_W(0, arg0)) + 0x1A, 6);
                }
                frame.call(func_80019EC4, arg0 + 0x47A, MEM_W(0x98, MEM_W(0, arg0)) + 0x1A, 6);
            } else {
                frame.call(func_8000D530, arg0 + 0x444, MEM_W(0x8c, MEM_W(0, arg0)) + 4, 0xE, S32(U32(MEM_W(0x9c0, arg0))));
                if (MEM_W(0x2e8, arg0) == 0) {
                    frame.call(func_8000D530, arg0 + 0x474, MEM_W(0x94, MEM_W(0, arg0)) + 0x1A, 3, S32(U32(MEM_W(0x9c0, arg0))));
                }
                frame.call(func_8000D530, arg0 + 0x47A, MEM_W(0x94, MEM_W(0, arg0)) + 0x1A, 3, S32(U32(MEM_W(0x9c0, arg0))));
            }
            frame.call(func_8000D530, arg0 + 0x464, MEM_W(0x94, MEM_W(0, arg0)) + 4, 2, S32(U32(MEM_W(0x9c0, arg0))));
            if (MEM_W(0x2f0, arg0) != 0 && MEM_W(0xde4, arg0) <= 0) {
                frame.call(func_80019EC4, arg0 + 0x468, MEM_W(0x98, MEM_W(0, arg0)) + 8, 4);
            } else {
                frame.call(func_8000D530, arg0 + 0x468, MEM_W(0x94, MEM_W(0, arg0)) + 8, 2, S32(U32(MEM_W(0x9c0, arg0))));
            }
            MEM_W(0x5e0, arg0) = MEM_W(0xb6c, arg0);
            MEM_W(0x9c4, arg0) = U32(MEM_W(0x9c0, arg0));
        }
    }
}

extern "C" void func_8000DB88(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ++MEM_W(0xb6c, arg0);
}

extern "C" void func_8000DBA0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0xc8);
    int32_t var_a0_3 = 0, temp_t2 = 0, temp_t3 = 0, temp_t4 = 0, var_a0 = 0, var_a0_2 = 0, var_a0_4 = 0, var_a1 = 0, var_a2 = 0, var_s0 = 0, var_s1 = 0, var_s5 = 0, var_v0_2 = 0, var_v1 = 0, temp_ra = 0, temp_t8 = 0, var_a3 = 0, temp_v1_3 = 0, temp_t7 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_v1_4 = 0, var_v0 = 0;
    uint32_t temp_t6 = 0, var_t1 = 0;
    MEM_W(0, frame.local(0xC4)) = frame.call(func_8002AD30, 2);
    frame.call(func_8002AC60, 2, 0x80, 0x80, 0x80, D_8009A4B0);
    var_s5 = 0;
    var_a0 = (MEM_W(0x14, MEM_W(0, D_8007FD54)) & 1) != 0;
    if (var_a0 != 0) {
        var_a0 = MEM_W(0, D_8007EF54) != 0;
    }
    MEM_W(0, D_8007EF50) = var_a0;
    if (var_a0 != 0) {
        store_float(rdram, frame.local(0xA8), 0, 0.0f);
        MEM_W(0, frame.local(0xAC)) = 0;
        MEM_W(0, frame.local(0xB0)) = 0;
        MEM_W(0, frame.local(0xB4)) = 0;
        MEM_W(0, frame.local(0xB8)) = 0;
        MEM_W(0, frame.local(0xBC)) = 0;
        frame.call(func_8001A04C, S32(frame.local(0x94)), arg1, arg2, load_float(rdram, MEM_W(0, D_8007E570), 0x60));
        var_s1 = 0;
        do {
            var_s0 = 0xC;
loop_5:;
            var_a0_2 = arg1;
            if (var_s1 != 0) {
                var_a0_2 = S32(frame.local(0x94));
            }
            temp_v1 = MEM_W(0, D_800821B0) + var_s0;
            if (S32(frame.call(func_80014890, var_a0_2, MEM_W(0, D_800821B0) + 0x30C, temp_v1 + 0x30C, temp_v1 + 0x318)) != 0) {
                if (var_s1 != 0) {
                    var_a0_3 = S32(frame.local(0x94));
                } else {
                    var_a0_3 = arg1;
                }
                temp_v1_2 = MEM_W(0, D_800821B0) + var_s0;
                frame.call(func_80015170, var_a0_3, MEM_W(0, D_800821B0) + 0x30C, temp_v1_2 + 0x30C, temp_v1_2 + 0x318, MEM_W(0, D_800821B0) + 0x33C, temp_v1_2 + 0x33C, temp_v1_2 + 0x348, var_s1 * 0xC + S32(frame.local(0xA8)));
                ++var_s5;
            } else {
                var_s0 += 0xC;
                if (var_s0 < 0x24) {
                    goto loop_5;
                }
            }
            ++var_s1;
        } while (var_s1 < 2);
        if (var_s5 == 2) {
            var_t1 = 0xFFFF;
            var_a0_4 = 0;
            temp_ra = MEM_W(0x36c, MEM_W(0, D_800821B0));
            temp_t2 = MEM_W(0x370, MEM_W(0, D_800821B0));
            var_a1 = TRUNC_W_S(load_float(rdram, S32(frame.local(0xA8))) * 1024.0f);
            var_a2 = TRUNC_W_S(load_float(rdram, S32(frame.local(0xA8)), 4) * 1024.0f);
            temp_t3 = (TRUNC_W_S(load_float(rdram, S32(frame.local(0xA8)), 0xc) * 1024.0f) - var_a1) >> 8;
            temp_t4 = (TRUNC_W_S(load_float(rdram, S32(frame.local(0xA8)), 0x10) * 1024.0f) - var_a2) >> 8;
loop_16:;
            var_a1 += temp_t3;
            var_a2 += temp_t4;
            if (var_a1 < 0 || var_a1 >= temp_t2 << 0xA || var_a2 < 0 || var_a2 >= MEM_W(0x374, MEM_W(0, D_800821B0)) << 0xA) {
                var_a3 = (var_t1 >> 8) ^ 0xFF;
                if (var_a0_4 == 0) {
                    MEM_B(0, temp_ra) = 0;
                    var_a0_4 = 1;
                }
                var_v0 = var_a0_4 + temp_ra;
                if (var_a0_4 < 0x100) {
                    temp_v1_3 = MEM_BU(-1, var_v0);
                    do {
                        ++var_a0_4;
                        var_v0 += 1;
                        MEM_B(-1, var_v0) = temp_v1_3;
                    } while (var_a0_4 < 0x100);
                }
            } else {
                temp_t7 = arg0 + var_a0_4;
                ++var_a0_4;
                temp_t6 = ((MEM_BU(0, (var_a1 >> 0xA) + (var_a2 >> 0xA) * temp_t2 + temp_ra) + 0xF01) * var_t1) >> 0xC;
                temp_t8 = (temp_t6 >> 8) ^ 0xFF;
                var_t1 = temp_t6;
                var_a3 = temp_t8;
                MEM_B(0x12f8, temp_t7) = temp_t8;
                if (var_a0_4 < 0x100) {
                    goto loop_16;
                }
            }
            MEM_B(0x13ff, arg0) = var_a3;
            MEM_W(0x13f8, arg0) = 0x100;
        } else {
            goto block_29;
        }
    } else {
block_29:;
        MEM_B(0x13ff, arg0) = 0;
        MEM_B(0x12f8, arg0) = 0;
        MEM_W(0x13f8, arg0) = 1;
        var_v1 = 0;
        var_v0_2 = arg0;
        do {
            var_v1 += 4;
            MEM_B(0x12f9, var_v0_2) = 0;
            MEM_B(0x12fa, var_v0_2) = 0;
            MEM_B(0x12fb, var_v0_2) = 0;
            var_v0_2 += 4;
            MEM_B(0x12f4, var_v0_2) = 0;
        } while (var_v1 != 0x100);
    }
    temp_v1_4 = MEM_W(0, D_8007ED40);
    MEM_W(0, D_8007ED40) = temp_v1_4 + 8;
    MEM_W(0, temp_v1_4) = 0x040FF730;
    MEM_W(4, temp_v1_4) = (arg0 + 0x12F8) & 0xFFFFFF;
    MEM_B(0x13fc, arg0) = MEM_BU(0x378, MEM_W(0, D_800821B0));
    MEM_B(0x13fd, arg0) = MEM_BU(0x379, MEM_W(0, D_800821B0));
    MEM_B(0x13fe, arg0) = MEM_BU(0x37a, MEM_W(0, D_800821B0));
    MEM_H(6, MEM_W(0, D_8007ED60)) = 0x555;
    MEM_H(0xe, MEM_W(0, D_8007ED60)) = -0x80;
    frame.call(func_8002AD88, 2, MEM_W(0, frame.local(0xC4)));
}

extern "C" void func_8000E000(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x84, arg0) = MEM_W(0x7c, arg0) ^ MEM_W(0x80, arg0);
}

extern "C" void func_8000E020(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0x7c, arg0) = arg1 != 0;
    frame.call(func_8000E000, arg0);
}

extern "C" void func_8000E06C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0x80, arg0) = arg1 != 0;
    frame.call(func_8000E000, arg0);
}

extern "C" void func_8000E0B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0x78, arg0) != arg1) {
        MEM_W(0x4c, MEM_W(0x2dc, arg0)) = 1;
        if (arg1 != 0) {
            frame.call(func_8001210C, arg0 + 0x11C, 3.1415927f);
        } else {
            frame.call(func_8001210C, arg0 + 0x11C, 0.0f);
        }
        MEM_W(0x78, arg0) = arg1;
    }
}

extern "C" void func_8000E148(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    MEM_W(0, arg0) = arg1;
    MEM_W(4, arg0) = arg2;
    MEM_W(8, arg0) = arg3;
    MEM_W(0xc, arg0) = arg4;
    MEM_W(0x10, arg0) = MEM_W(0, arg0) + MEM_W(8, arg0);
    MEM_W(0x14, arg0) = MEM_W(4, arg0) + MEM_W(0xc, arg0);
}

extern "C" void func_8000E18C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x8c, arg0) = arg1;
}

extern "C" void func_8000E1A0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    MEM_B(0x90, arg0) = int8_t(arg1);
    MEM_B(0x91, arg0) = int8_t(arg2);
    MEM_B(0x92, arg0) = int8_t(arg3);
}

extern "C" void func_8000E1BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x64, arg0) = arg1;
}

extern "C" void func_8000E1D0(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007E58C) = 0;
    store_float(rdram, D_8007E590, 0, 0.0f);
}

extern "C" void func_8000F7A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    if (MEM_W(0x4c, MEM_W(0x2dc, arg0)) != 0) {
        MEM_W(0x140c, arg0) = 2;
    } else if (MEM_W(0x140c, arg0) != 0) {
        MEM_W(0x140c, arg0) -= 1;
    }
    MEM_W(0x1410, arg0) = 1;
}

extern "C" void func_8000F7F0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t2 = 0;
    int32_t sp1C = 0;
    if (sp1C < MEM_W(0, D_8007E574)) {
        do {
            frame.call(func_8000F7A4, sp1C * 0x1418 + S32(D_800ABE40));
            temp_t2 = sp1C + 1;
            sp1C = temp_t2;
        } while (temp_t2 < MEM_W(0, D_8007E574));
    }
}

extern "C" void func_8000F87C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    store_float(rdram, arg0, 0x98, float(MEM_W(8, arg0) >> 1) * (1.0f / load_float(rdram, MEM_W(0x2dc, arg0), 0x7c)));
}

extern "C" void func_8000F8BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x68, arg0) = 0;
    MEM_W(0x6c, arg0) = arg0 + 0x68;
}

extern "C" void func_8000F8D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, MEM_W(0x6c, arg0)) = arg1;
    MEM_W(0, arg1) = 0;
    MEM_W(0x6c, arg0) = arg1;
}

extern "C" void func_8000F8F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x2dc, arg0) = arg1;
}

extern "C" void func_8000F90C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0;
    int32_t sp1C = 0;
    do {
        frame.call(func_8000E06C, sp1C * 0x1418 + S32(D_800ABE40), arg0);
        const int32_t temp_t0 = sp1C + 1;
        temp_at = temp_t0 < 4;
        sp1C = temp_t0;
    } while (temp_at != 0);
    MEM_W(0, D_8007E588) = arg0;
}

extern "C" void func_8000F988(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    store_float(rdram, arg0, 0x60, arg1);
}

extern "C" void func_8000F9A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    switch (arg1) {
    case 0:
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
    case 8:
        frame.call(func_8000F8F8, arg0, arg0 + 0x9C);
        break;
    case 7:
        frame.call(func_8000F8F8, arg0, arg0 + 0x224);
        break;
    case 3:
        frame.call(func_8000F8F8, arg0, arg0 + 0x11C);
        break;
    }
    if (MEM_W(0x88, arg0) != 0) {
        var_s0 = arg1 == 0;
        if (var_s0 != 0) {
            var_s0 = MEM_W(0, D_8007E574) == 2;
        }
        frame.call(func_8000E1BC, MEM_W(0x88, arg0), var_s0);
    }
    if ((MEM_W(0x74, arg0) != 0 || arg1 != 1) && (MEM_W(0x74, arg0) != 1 || arg1 != 0)) {
        MEM_W(0x4c, MEM_W(0x2dc, arg0)) = 1;
    }
    MEM_W(0x74, arg0) = arg1;
}

extern "C" void func_8000FAE8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0x2e0, arg0) = arg1;
    frame.call(func_80012080, arg0 + 0x224, arg1 + 0x14);
    frame.call(func_8001208C, arg0 + 0x224, load_float(rdram, arg1, 0x2dc) + load_float(rdram, D_8009A5E4));
    frame.call(func_80012080, arg0 + 0x11C, arg1 + 0x14);
    frame.call(func_800122D4, arg0 + 0x11C, 6.5f);
    frame.call(func_80012324, arg0 + 0x11C, load_float(rdram, arg1, 0x2dc) + load_float(rdram, D_8009A5E8));
    frame.call(func_8001208C, arg0 + 0x11C, load_float(rdram, arg1, 0x2dc) + load_float(rdram, D_8009A5EC));
    frame.call(func_80012354, arg0 + 0x11C, 0, arg1);
}

extern "C" void func_8000FBE0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, D_8007E57C) = arg0;
    MEM_W(0, D_8007E584) = arg1;
}

extern "C" void func_8000FC00(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007D758) = 0;
}
