#include "drafts.h"

extern "C" void func_8003003C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800364A0, arg0 + 0xBA4, arg0 + 0x14, (MEM_W(4, arg0) - S32(D_80081030)) >> 7);
}

extern "C" void func_8003007C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0x3c4, arg0) = 0;
    frame.call(func_8001A97C, arg0 + 0x54, arg0 + 0x14);
    int32_t var_s1 = arg0 + 0x94;
    int32_t var_s0 = 0;
    do {
        frame.call(func_8002FFD4, var_s1);
        var_s0 += 0x84;
        var_s1 += 0x84;
    } while (var_s0 != 0x210);
}

extern "C" void func_800300DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80031920, arg0 + 0x14, MEM_W(0x2e0, arg0));
    frame.call(func_8003007C, arg0);
    frame.call(func_80009824, arg0 + 0x2F4);
    frame.call(func_8003003C, arg0);
}

extern "C" void func_80030124(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_800300DC, arg0);
    frame.call(func_80007764, arg0);
    MEM_W(0xb6c, arg0) = 0;
    MEM_W(0x5e0, arg0) = 0;
    MEM_W(0x2e8, arg0) = 0;
    MEM_W(0x2e4, arg0) = 0;
    MEM_W(0x2ec, arg0) = 0;
    MEM_W(0x2f0, arg0) = 0;
    MEM_W(0xac8, arg0) = 0;
    store_float(rdram, arg0, 0x378, 0.0f);
    store_float(rdram, arg0, 0x37c, 0.0f);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0 + 0x94;
    store_float(rdram, arg0, 0x380, load_float(rdram, D_8009B190));
    do {
        frame.call(func_8002FFE8, var_s1);
        var_s0 += 0x84;
        var_s1 += 0x84;
    } while (var_s0 != 0x210);
    MEM_W(0xc, arg0) = -1;
    MEM_W(0x10, arg0) = 0;
    MEM_W(0xb70, arg0) = 0xFF;
    MEM_W(0xb74, arg0) = 0;
    MEM_W(0xb78, arg0) = 0;
    store_float(rdram, arg0, 0x3dc, 0.0f);
}

extern "C" void func_800301E4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x2e0, arg0) = arg1;
}

extern "C" void func_800301F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (arg1 != MEM_W(0x2e8, arg0)) {
        MEM_W(0x2e8, arg0) = arg1;
        frame.call(func_8000DB88, arg0);
    }
}

extern "C" void func_8003021C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_a0 = 0, var_v0 = 0;
    int32_t temp_v0 = MEM_W(0x2ec, arg0);
    if (temp_v0 >= 2) {
        var_v0 = temp_v0 - 2;
    } else {
        var_v0 = 0;
    }
    if (MEM_W(0x2e8, arg0) != 0) {
        const int32_t temp_t8 = TRUNC_W_S(load_float(rdram, arg0, 0x3b4)) >> 1;
        if (temp_t8 < 0) {
            var_a0 = -temp_t8;
        } else {
            var_a0 = temp_t8;
        }
        var_v0 += var_a0;
        if (var_v0 >= 0x100) {
            var_v0 = 0xFF;
        }
    }
    MEM_W(0x2ec, arg0) = var_v0;
    if (temp_v0 >> 3 != var_v0 >> 3) {
        frame.call(func_8000DB88, arg0);
    }
}

extern "C" void func_800302B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (arg1 != MEM_W(0x2f0, arg0)) {
        MEM_W(0x2f0, arg0) = arg1;
        frame.call(func_8000DB88, arg0);
    }
}

extern "C" void func_800302E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0 + 0x94;
    if (MEM_W(0x2f4, arg0) != 0) {
        frame.call(func_80019F60, arg0 + 0x44, arg0 + 0x36C);
        const int32_t temp_s0 = arg0 + 0x34;
        frame.call(func_8001A1C4, temp_s0, temp_s0, arg0 + 0x360, 0.81f);
        frame.call(func_8001A2AC, temp_s0);
        const int32_t temp_s1 = arg0 + 0x24;
        const int32_t temp_a2 = arg0 + 0x14;
        const int32_t sp28 = temp_a2;
        frame.call(func_8001A174, temp_s1, temp_s0, temp_a2);
        frame.call(func_8001A2AC, temp_s1);
        frame.call(func_8001A174, sp28, temp_s1, temp_s0);
        frame.call(func_8001A2AC, sp28);
        if (MEM_W(0, D_8007DF40) == 0) {
            store_float(rdram, arg0, 0x4c, load_float(rdram, arg0, 0x4c) - load_float(rdram, arg0, 0x2dc));
        }
    } else {
        do {
            frame.call(func_8002FFD4, var_s1);
            var_s0 += 0x84;
            var_s1 += 0x84;
        } while (var_s0 != 0x210);
    }
}

extern "C" void func_800303C8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    const int32_t temp_s1 = arg0 + 0x388;
    frame.call(func_8001A0C8, temp_s1, arg0 + 0x44, arg0 + 0x84);
    const int32_t temp_a0 = arg0 + 0x394;
    const int32_t sp24 = temp_a0;
    frame.call(func_80019D98, temp_a0, temp_s1, arg0 + 0x14);
    store_float(rdram, arg0, 0x3a0, load_float(rdram, arg0, 0x394) / load_float(rdram, arg0, 0x380));
    const int32_t temp_a0_2 = arg0 + 0x3A8;
    const int32_t sp20 = temp_a0_2;
    const float temp_f0 = 1.0f / load_float(rdram, D_800B75F0);
    const float sp2C = temp_f0;
    frame.call(func_8001A148, temp_a0_2, temp_s1, temp_f0);
    frame.call(func_8001A148, arg0 + 0x3B4, sp24, sp2C);
    store_float(rdram, arg0, 0x3c0, load_float(rdram, arg0, 0x3a0) * sp2C);
    store_float(rdram, arg0, 0x3a4, frame.call_float(wdc_length3, temp_a0_2));
    const float temp_f2 = load_float(rdram, arg0, 0x3a4);
    store_float(rdram, arg0, 0x384, frame.call_float(wdc_length3, temp_s1));
    if (load_float(rdram, arg0, 0x3dc) < temp_f2) {
        store_float(rdram, arg0, 0x3dc, temp_f2);
    }
}

extern "C" void func_800304A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    store_float(rdram, arg0, 0x378, load_float(rdram, arg0, 0x378) + load_float(rdram, arg0, 0x3a0));
    float var_f0 = load_float(rdram, arg0, 0x378);
    if (load_float(rdram, D_8009B194) < var_f0) {
        do {
            store_float(rdram, arg0, 0x378, var_f0 - load_float(rdram, D_8009B194));
            var_f0 = load_float(rdram, arg0, 0x378);
        } while (load_float(rdram, D_8009B194) < var_f0);
    }
    if (var_f0 < 0.0f) {
        do {
            store_float(rdram, arg0, 0x378, var_f0 + load_float(rdram, D_8009B194));
            var_f0 = load_float(rdram, arg0, 0x378);
        } while (var_f0 < 0.0f);
    }
}

extern "C" void func_80030528(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    float var_f0 = 0, var_f12 = 0, var_f2 = 0;
    const float temp_f20 = load_float(rdram, D_8009B198);
    int32_t var_s0 = 0;
    int32_t var_s2 = arg0 + 0x94;
    int32_t var_s3 = arg0 + 0xC4;
    int32_t var_s4 = 0;
    do {
        if (var_s0 & 1) {
            var_f2 = temp_f20;
            var_f12 = load_float(rdram, arg0, 0x378) + temp_f20;
        } else {
            var_f2 = 0.0f;
            var_f12 = load_float(rdram, arg0, 0x378);
        }
        if (var_s0 & 2) {
            var_f0 = 0.0f;
        } else {
            var_f0 = load_float(rdram, arg0, 0x37c);
        }
        frame.call(func_80013B78, var_s2, var_f2, var_f12, var_f0);
        frame.call(func_8001A000, var_s3, MEM_W(0, arg0) + var_s4 + 0x14);
        frame.call(func_80013998, var_s2, arg0 + 0x14);
        ++var_s0;
        var_s2 += 0x84;
        var_s3 += 0x84;
        var_s4 += 0xC;
    } while (var_s0 != 4);
}

extern "C" void func_8003062C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x80);
    float temp_f0 = 0, temp_f10 = 0, temp_f12 = 0, temp_f18 = 0, temp_f2 = 0, temp_f6 = 0;
    int32_t temp_a1 = 0, temp_f18_2 = 0, temp_f4 = 0, var_a1 = 0, var_a3 = 0, var_t1 = 0, var_a2 = 0, var_v1 = 0;
    if (MEM_W(0x2f4, arg0) != 0) {
        if (!(MEM_W(0x9f8, arg0) & 1)) {
            temp_a1 = arg0 + 0xC6C;
            if (MEM_W(0, D_8007DF40) == 0) {
                frame.call(func_800142F8, arg0 + 0x5E4, arg0 + 0x360, arg0 + 0x14);
                frame.call(func_80019F60, arg0 + 0x614, arg0 + 0x36C);
            } else {
                MEM_W(0, frame.local(0x30)) = temp_a1;
                frame.call(func_80012ECC, S32(frame.local(0x70)), temp_a1, arg0 + 0xC84, arg0 + 0xC78);
                frame.call(func_80012ECC, S32(frame.local(0x64)), MEM_W(0, frame.local(0x30)) + 0xC, MEM_W(0, frame.local(0x30)) + 0x18, MEM_W(0, frame.local(0x30)) + 0x24);
                frame.call(func_8001A1C0, S32(frame.local(0x70)), S32(frame.local(0x70)), S32(frame.local(0x64)));
                frame.call(func_8001A2AC, S32(frame.local(0x70)));
                frame.call(func_800142F8, arg0 + 0x5E4, S32(frame.local(0x70)), arg0 + 0x14);
                frame.call(func_8001A320, arg0 + 0x614, arg0 + 0x36C);
                store_float(rdram, arg0, 0x61c, (load_float(rdram, MEM_W(0, frame.local(0x30)), 0x2c) + (load_float(rdram, MEM_W(0, frame.local(0x30)), 8) + load_float(rdram, MEM_W(0, frame.local(0x30)), 0x14) + load_float(rdram, MEM_W(0, frame.local(0x30)), 0x20))) * 0.25f);
            }
            MEM_W(0x9f8, arg0) |= 1;
        }
        if (arg2 != 0 && !(MEM_W(0x9f8, arg0) & 2)) {
            frame.call(func_80019D98, S32(frame.local(0x38)), arg1, arg0 + 0x5E4);
            temp_f2 = load_float(rdram, frame.local(0x38));
            temp_f12 = load_float(rdram, frame.local(0x3C));
            var_a3 = 0;
            var_t1 = 0;
            do {
                var_a2 = arg0 + var_t1;
                var_a1 = 0;
                var_v1 = arg0 + 0x920;
loop_10:;
                temp_f0 = load_float(rdram, var_a2, 0x6ac);
                temp_f10 = load_float(rdram, var_a2, 0x6a4);
                temp_f6 = load_float(rdram, var_a2, 0x6a8);
                temp_f18 = temp_f2 * temp_f0;
                var_a2 += 0x18;
                temp_f4 = TRUNC_W_S(temp_f10 + temp_f18);
                temp_f18_2 = TRUNC_W_S(temp_f6 + temp_f12 * temp_f0);
                if (var_a3 == 0) {
                    MEM_H(0, var_v1) = int16_t(temp_f4);
                    goto block_26;
                }
                if (var_a1 < 0x48) {
                    if (var_a1 < 0x2A) {
                        if (MEM_H(0, var_v1) < temp_f4) {
                            goto block_17;
                        }
                    } else if (temp_f4 < MEM_H(0, var_v1)) {
block_17:;
                        MEM_H(0, var_v1) = int16_t(temp_f4);
                    }
                    if (MEM_H(2, var_v1) < temp_f18_2) {
                        goto block_26;
                    }
                } else {
                    if (var_a1 < 0x72) {
                        if (MEM_H(0, var_v1) < temp_f4) {
                            goto block_24;
                        }
                    } else if (temp_f4 < MEM_H(0, var_v1)) {
block_24:;
                        MEM_H(0, var_v1) = int16_t(temp_f4);
                    }
                    if (temp_f18_2 < MEM_H(2, var_v1)) {
block_26:;
                        MEM_H(2, var_v1) = int16_t(temp_f18_2);
                    }
                }
                var_a1 += 6;
                var_v1 += 6;
                if (var_a1 != 0x90) {
                    goto loop_10;
                }
                ++var_a3;
                var_t1 += 0xC;
            } while (var_a3 != 2);
            MEM_W(0x9f8, arg0) |= 2;
        }
    }
}

extern "C" void func_800308A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8001A97C, arg0 + 0x54, arg0 + 0x14);
}

extern "C" void func_800308CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8000A1C0, arg0 + 0x2F4, arg0 + 0x84, arg0 + 0x44);
    MEM_W(0x304, arg0) = 0;
}

extern "C" void func_80030900(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8001A040, arg0 + 0x44, arg1, std::bit_cast<int32_t>(arg2));
}

extern "C" void func_8003092C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x68);
    frame.call(func_80070730, S32(frame.local(0x28)), arg1, load_float(rdram, arg2), load_float(rdram, arg2, 4), load_float(rdram, arg2, 8));
    const int32_t temp_a0 = arg0 + 0x14;
    frame.call(func_80013A50, temp_a0, temp_a0, S32(frame.local(0x28)));
}

extern "C" void func_80030984(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8003092C, arg0, arg1, arg0 + 0x34);
}

extern "C" void func_800309AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8003092C, arg0, arg1, arg0 + 0x24);
}

extern "C" void func_800309D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8003092C, arg0, arg1, arg0 + 0x14);
}

extern "C" void func_800309FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80015C04, arg0 + 0x2F4, arg0 + 0x3C4, arg0 + 0x3CC, arg0 + 0x3C8, arg0 + 0x3D0);
}

extern "C" void func_80030A3C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s1 = S32(D_800BA7F0);
    int32_t var_s0 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            frame.call(func_80031674, var_s1);
            ++var_s0;
            var_s1 += 0x18A0;
        } while (var_s0 < MEM_W(0, D_80080D90));
    }
}

extern "C" void func_80030AB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, D_800C6D18) = 0;
    MEM_W(0, D_800C6CF0) = 0;
    MEM_W(0x63c, arg0) = S32(D_80080DA0);
    MEM_W(0x640, arg0) = 3;
    MEM_W(0x634, arg0) = arg0 + 0x8F0;
    MEM_W(0x638, arg0) = 8;
    MEM_W(0x64c, arg0) = S32(D_800C6D18);
    MEM_W(0x650, arg0) = 1;
    MEM_W(0x644, arg0) = S32(D_800C6CF0);
    MEM_W(0x648, arg0) = 1;
    MEM_W(0x65c, arg0) = arg0 + 0x634;
    MEM_W(0x674, arg0) = S32(D_80080E00);
    MEM_W(0x678, arg0) = 8;
    MEM_W(0x66c, arg0) = arg0 + 0x920;
    MEM_W(0x670, arg0) = 0x18;
    MEM_W(0x684, arg0) = S32(D_800C6D18);
    MEM_W(0x688, arg0) = 1;
    MEM_W(0x67c, arg0) = S32(D_800C6CF0);
    MEM_W(0x680, arg0) = 1;
    MEM_W(0x694, arg0) = arg0 + 0x66C;
}

extern "C" void func_80030B50(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_8002FCF0, arg0 + 0x7C, arg1);
    frame.call(func_8002FCF0, arg0 + 0x84, arg1);
    frame.call(func_8002FCF0, arg0 + 0x80, arg1);
    frame.call(func_8002FCF0, arg0 + 0x88, arg1);
    frame.call(func_8002FCF0, arg0 + 0x8C, arg1);
    frame.call(func_8002FCF0, arg0 + 0x90, arg1);
    frame.call(func_8002FCF0, arg0 + 0x94, arg1);
    frame.call(func_8002FCF0, arg0 + 0x98, arg1);
    int32_t var_s0 = 0;
    int32_t var_s1 = arg0 + 0xF4;
    do {
        if (var_s0 >= 0x1E0 && var_s0 < 0x210) {
            frame.call(func_8002FCF0, var_s1, arg1);
        } else {
            frame.call(func_8002FED8, var_s1, arg1);
        }
        var_s0 += 0x10;
        var_s1 += 0x10;
    } while (var_s0 != 0x290);
    frame.call(func_80031B00, arg0 + 0x9C, arg1);
    frame.call(func_80031B00, arg0 + 0xC4, arg1);
}

extern "C" void func_80030C54(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_80002168, MEM_W(0, D_8007ED50), 0x20000);
    int32_t var_s0 = MEM_W(0, D_8007ED50) + 0x20000;
    frame.call(func_80002200, var_s0, arg0, 0);
    int32_t var_s1 = 0;
    int32_t var_s2 = MEM_W(0x18, arg1);
    if (MEM_W(0x1c, arg1) > 0) {
        do {
            const int32_t temp_v0 = MEM_W(0, var_s2);
            const int32_t temp_s3 = ((U32(MEM_W(0x14, temp_v0)) >> 0xC) & 0xFFF) * 2 + 2;
            frame.call(func_80019EC4, MEM_W(4, temp_v0), var_s0, temp_s3);
            var_s0 += temp_s3;
            ++var_s1;
            var_s2 += 4;
        } while (var_s1 < MEM_W(0x1c, arg1));
    }
}

extern "C" void func_80030D20(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80002060, arg1, arg0, arg0 + 0x20, 0x20);
}

extern "C" void func_80030D54(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80030D20, arg0, MEM_W(0x7c, arg1));
    const int32_t temp_s0 = arg0 + 0x20;
    frame.call(func_80030D20, temp_s0, MEM_W(0x80, arg1));
    const int32_t temp_s0_2 = temp_s0 + 0x20;
    frame.call(func_80030D20, temp_s0_2, MEM_W(0x84, arg1));
    const int32_t temp_s0_3 = temp_s0_2 + 0x20;
    frame.call(func_80030D20, temp_s0_3, MEM_W(0x88, arg1));
    const int32_t temp_s0_4 = temp_s0_3 + 0x20;
    frame.call(func_80030D20, temp_s0_4, MEM_W(0x8c, arg1));
    const int32_t temp_s0_5 = temp_s0_4 + 0x20;
    frame.call(func_80030D20, temp_s0_5, MEM_W(0x90, arg1));
    const int32_t temp_s0_6 = temp_s0_5 + 0x20;
    frame.call(func_80030D20, temp_s0_6, MEM_W(0x94, arg1));
    frame.call(func_80030D20, temp_s0_6 + 0x20, MEM_W(0x98, arg1));
}

extern "C" void func_80030DF8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80030D54, MEM_W(0x24, MEM_W(4, arg0) + arg1 * 8), MEM_W(0, arg0));
    MEM_H(0, MEM_W(0x7c, MEM_W(0, arg0))) = 0;
    MEM_H(0, MEM_W(0x84, MEM_W(0, arg0))) = 0;
    MEM_H(0, MEM_W(0x80, MEM_W(0, arg0))) = 0;
    MEM_H(0, MEM_W(0x88, MEM_W(0, arg0))) = 0;
    MEM_H(0, MEM_W(0x8c, MEM_W(0, arg0))) = 0;
    MEM_H(0, MEM_W(0x90, MEM_W(0, arg0))) = 0;
    MEM_H(0, MEM_W(0x94, MEM_W(0, arg0))) = 0;
    MEM_H(0, MEM_W(0x98, MEM_W(0, arg0))) = 0;
    frame.call(func_80031674, arg0);
    MEM_W(8, arg0) = arg1;
}

extern "C" void func_80030EA8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x70);
    int32_t sp24 = 0, var_a1_2 = 0, temp_a3 = 0, temp_t0 = 0, var_v0_2 = 0, var_v1_3 = 0, temp_v0_10 = 0, temp_v0_2 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v0_5 = 0, temp_v0_6 = 0, temp_v0_7 = 0, temp_v0_8 = 0, temp_v0_9 = 0, var_a0 = 0, var_a1 = 0, var_a2 = 0, var_a3 = 0, var_t1 = 0, var_t2 = 0, temp_a0 = 0, temp_a1 = 0, temp_a2 = 0, temp_lo = 0, temp_lo_2 = 0, temp_lo_3 = 0, temp_lo_4 = 0, temp_t5 = 0, temp_t6 = 0, temp_t7 = 0, temp_t8 = 0, temp_t9 = 0, temp_v0 = 0, var_ra = 0, var_ra_2 = 0, var_t0 = 0, var_t3 = 0, var_v0 = 0, var_v0_3 = 0, var_v1 = 0, temp_a2_2 = 0, temp_t3 = 0, temp_t3_2 = 0, temp_v0_11 = 0, temp_v1 = 0, var_a0_2 = 0, var_v1_2 = 0;
    float temp_f0 = 0, temp_f0_2 = 0, temp_f2 = 0, temp_f2_2 = 0, var_f0 = 0;
    if (arg3 != 0) {
        if (MEM_W(0, D_80080F00) == 0) {
            frame.call(func_80002150, D_800C6CF8, 0);
            MEM_W(0xb68, arg0) = 1;
            MEM_W(0, D_80080F00) = arg0;
            goto block_7;
        }
        if (MEM_W(0, D_80080F00) != arg0) {
            frame.call(func_8003C8A8, D_8009B1A0);
        }
    } else if (MEM_W(0, D_80080F00) != 0) {
        frame.call(func_8003C8A8, D_8009B1DC);
    } else {
block_7:;
        MEM_W(0, D_800C6CF4) = 0;
    }
    frame.call(func_80002168, MEM_W(0, D_8007ED50), 0x20000);
    var_v1 = MEM_W(0, D_800C6CF4);
    if (var_v1 != 0) {
        MEM_W(0, D_800C6CF4) = var_v1;
        if (var_v1 != 1) {
            MEM_W(0, D_800C6CF4) = var_v1;
            if (var_v1 != 2) {
                MEM_W(0, D_800C6CF4) = var_v1;
                if (var_v1 != 3) {
                } else {
                    goto block_18;
                }
            } else {
                goto block_16;
            }
        } else {
            goto block_14;
        }
    } else {
        frame.call(func_800020B0, MEM_W(0x14, arg1));
        MEM_W(0, D_800C6CF4) = 1;
block_14:;
        frame.call(func_80002200, MEM_W(0, arg0), MEM_W(0x14, arg1), 0);
        temp_a1 = MEM_W(0, arg0);
        sp24 = temp_a1;
        frame.call(func_80030B50, temp_a1, temp_a1);
        var_v1 = 2;
        if (MEM_W(0, D_80080F00) == 0) {
            MEM_W(0, D_800C6CF4) = 2;
block_16:;
            frame.call(func_80030C54, MEM_W(0x1c, arg1), MEM_W(0, arg0) + 0x9C);
            var_v1 = 3;
            if (MEM_W(0, D_80080F00) == 0) {
                MEM_W(0, D_800C6CF4) = 3;
block_18:;
                temp_v0 = MEM_W(0, arg0);
                temp_a0 = arg0 + 0x2D4;
                sp24 = temp_a0;
                frame.call(func_8001A008, temp_a0, temp_v0 + 0x14, temp_v0 + 0x20);
                frame.call(func_8001A000, temp_a0, MEM_W(0, arg0) + 0x2C);
                frame.call(func_8001A000, temp_a0, MEM_W(0, arg0) + 0x38);
                frame.call(func_8001A140, temp_a0, 0x3E800000);
                var_a0 = 0;
                var_t1 = 0;
                var_a1 = 0;
                var_t2 = 0;
                var_a2 = 0x7F;
                store_float(rdram, arg0, 0x2dc, load_float(rdram, arg0, 0x2dc) - load_float(rdram, D_8009B21C));
                var_a3 = 0;
                var_ra = 0;
                sp24 = MEM_W(0, arg0);
                do {
                    if ((var_ra < 0x1D || var_ra >= 0x21) && var_ra != 0x17 && var_ra != 0x18) {
                        temp_v1 = MEM_W(0xf4, sp24 + var_ra * 0x10);
                        var_v0 = 0;
                        temp_t3 = MEM_W(0, temp_v1);
                        temp_t5 = MEM_W(4, temp_v1) - 5;
                        if (temp_t5 > 0) {
                            if (temp_t5 & 1) {
                                temp_v0_2 = MEM_H(0, temp_t3);
                                if (temp_v0_2 < var_a0) {
                                    var_a0 = temp_v0_2;
                                }
                                if (var_t1 < temp_v0_2) {
                                    var_t1 = temp_v0_2;
                                }
                                temp_v0_3 = MEM_H(2, temp_t3);
                                if (temp_v0_3 < var_a1) {
                                    var_a1 = temp_v0_3;
                                }
                                if (var_t2 < temp_v0_3) {
                                    var_t2 = temp_v0_3;
                                }
                                temp_v0_4 = MEM_H(4, temp_t3);
                                if (temp_v0_4 < var_a2) {
                                    var_a2 = temp_v0_4;
                                }
                                if (var_a3 < temp_v0_4) {
                                    var_a3 = temp_v0_4;
                                }
                                var_v0 = 1;
                                if (temp_t5 != 1) {
                                    goto block_38;
                                }
                            } else {
block_38:;
                                var_t0 = var_v0 * 6;
                                var_v1_2 = temp_t3 + var_t0;
                                do {
                                    temp_v0_5 = MEM_H(0, var_v1_2);
                                    var_t0 += 0xC;
                                    if (temp_v0_5 < var_a0) {
                                        var_a0 = temp_v0_5;
                                    }
                                    if (var_t1 < temp_v0_5) {
                                        var_t1 = temp_v0_5;
                                    }
                                    temp_v0_6 = MEM_H(2, var_v1_2);
                                    if (temp_v0_6 < var_a1) {
                                        var_a1 = temp_v0_6;
                                    }
                                    if (var_t2 < temp_v0_6) {
                                        var_t2 = temp_v0_6;
                                    }
                                    temp_v0_7 = MEM_H(4, var_v1_2);
                                    if (temp_v0_7 < var_a2) {
                                        var_a2 = temp_v0_7;
                                    }
                                    if (var_a3 < temp_v0_7) {
                                        var_a3 = temp_v0_7;
                                    }
                                    temp_v0_8 = MEM_H(6, var_v1_2);
                                    if (temp_v0_8 < var_a0) {
                                        var_a0 = temp_v0_8;
                                    }
                                    if (var_t1 < temp_v0_8) {
                                        var_t1 = temp_v0_8;
                                    }
                                    temp_v0_9 = MEM_H(8, var_v1_2);
                                    if (temp_v0_9 < var_a1) {
                                        var_a1 = temp_v0_9;
                                    }
                                    if (var_t2 < temp_v0_9) {
                                        var_t2 = temp_v0_9;
                                    }
                                    temp_v0_10 = MEM_H(0xa, var_v1_2);
                                    if (temp_v0_10 < var_a2) {
                                        var_a2 = temp_v0_10;
                                    }
                                    if (var_a3 < temp_v0_10) {
                                        var_a3 = temp_v0_10;
                                    }
                                    var_v1_2 += 0xC;
                                } while (var_t0 != temp_t5 * 6);
                            }
                        }
                    }
                    ++var_ra;
                } while (var_ra != 0x29);
                temp_v0_11 = MEM_W(0xf4, sp24);
                temp_t3_2 = MEM_W(4, temp_v0_11) * 6 + MEM_W(0, temp_v0_11);
                temp_t6 = (var_a1 * 7) >> 3;
                temp_t9 = (var_t2 * 7) >> 3;
                MEM_H(-0x1c, temp_t3_2) = int16_t(temp_t9);
                MEM_H(-0x10, temp_t3_2) = int16_t(temp_t9);
                MEM_H(-0x16, temp_t3_2) = int16_t(temp_t6);
                temp_t7 = (var_a0 * 0xF) >> 4;
                MEM_H(-0xa, temp_t3_2) = int16_t(temp_t6);
                temp_t8 = (var_t1 * 0xF) >> 4;
                MEM_H(-0x12, temp_t3_2) = int16_t(temp_t7);
                MEM_H(-0xc, temp_t3_2) = int16_t(temp_t7);
                MEM_H(-0x1e, temp_t3_2) = int16_t(temp_t8);
                MEM_H(-0x18, temp_t3_2) = int16_t(temp_t8);
                temp_lo = var_a0 * 9 / 10;
                temp_lo_2 = var_t2 * 4 / 5;
                MEM_H(-0x1a, temp_t3_2) = 0;
                MEM_H(-0x14, temp_t3_2) = 0;
                temp_lo_3 = var_a1 * 4 / 5;
                MEM_H(-0xe, temp_t3_2) = 0;
                MEM_H(-8, temp_t3_2) = 0;
                store_float(rdram, arg0, 0x2a8, float(var_a1));
                MEM_H(0x8f0, arg0) = int16_t(temp_lo);
                store_float(rdram, arg0, 0x2a4, float(var_a0));
                MEM_H(0x8f2, arg0) = var_t2;
                temp_lo_4 = var_t1 * 9 / 10;
                store_float(rdram, arg0, 0x2b8, float(var_a3 - var_a2));
                MEM_H(0x8f4, arg0) = 0;
                MEM_H(0x8f6, arg0) = var_a0;
                store_float(rdram, arg0, 0x2b0, float(var_t1));
                MEM_H(0x8f8, arg0) = int16_t(temp_lo_2);
                MEM_H(0x8fa, arg0) = 0;
                MEM_H(0x8fc, arg0) = var_a0;
                MEM_H(0x8fe, arg0) = int16_t(temp_lo_3);
                store_float(rdram, arg0, 0x2b4, float(var_t2));
                MEM_H(0x900, arg0) = 0;
                MEM_H(0x902, arg0) = int16_t(temp_lo);
                MEM_H(0x904, arg0) = var_a1;
                MEM_H(0x906, arg0) = 0;
                MEM_H(0x908, arg0) = int16_t(temp_lo_4);
                MEM_H(0x90a, arg0) = var_a1;
                MEM_H(0x90c, arg0) = 0;
                MEM_H(0x90e, arg0) = var_t1;
                MEM_H(0x910, arg0) = int16_t(temp_lo_3);
                MEM_H(0x912, arg0) = 0;
                MEM_H(0x914, arg0) = var_t1;
                MEM_H(0x916, arg0) = int16_t(temp_lo_2);
                MEM_H(0x918, arg0) = 0;
                MEM_H(0x91a, arg0) = int16_t(temp_lo_4);
                MEM_H(0x91c, arg0) = var_t2;
                MEM_H(0x91e, arg0) = 0;
                store_float(rdram, arg0, 0x2ac, 0.0f);
                var_t3 = 0;
                do {
                    temp_a2 = arg0 + var_t3;
                    var_a1_2 = S32(D_80080F04);
                    var_a0_2 = var_t3 + S32(D_80080F04);
                    var_v0_2 = temp_a2 + 0x6A4;
                    var_v1_3 = temp_a2 + 0x7C4;
loop_67:;
                    temp_f2 = load_float(rdram, var_a0_2);
                    temp_a2_2 = var_a0_2;
                    temp_a3 = var_v0_2;
                    temp_t0 = var_v1_3;
                    if (temp_f2 >= 0.0f) {
                        var_f0 = load_float(rdram, arg0, 0x2b0) * temp_f2;
                        store_float(rdram, var_v0_2, 0, var_f0);
                    } else {
                        var_f0 = load_float(rdram, arg0, 0x2a4) * -temp_f2;
                        store_float(rdram, var_v0_2, 0, var_f0);
                    }
                    store_float(rdram, var_v1_3, 0, var_f0);
                    var_a1_2 += 0x18;
                    temp_f0 = load_float(rdram, arg0, 0x2b4) * load_float(rdram, temp_a2_2, 4);
                    var_a0_2 += 0x18;
                    var_v0_2 += 0x18;
                    var_v1_3 += 0x18;
                    store_float(rdram, temp_a3, 4, temp_f0);
                    store_float(rdram, temp_t0, 4, -temp_f0);
                    temp_f2_2 = load_float(rdram, arg0, 0x2ac);
                    temp_f0_2 = temp_f2_2 + (load_float(rdram, arg0, 0x2b8) - temp_f2_2) * load_float(rdram, temp_a2_2, 8);
                    store_float(rdram, temp_a3, 8, temp_f0_2);
                    store_float(rdram, temp_t0, 8, temp_f0_2);
                    if (U32(var_a1_2) < U32(S32(D_80081024))) {
                        goto loop_67;
                    }
                    var_t3 += 0xC;
                } while (var_t3 < 0x18);
                var_ra_2 = 0;
                var_v0_3 = arg0;
                do {
                    var_ra_2 += 4;
                    MEM_H(0x92a, var_v0_3) = 0;
                    MEM_H(0x930, var_v0_3) = 0;
                    MEM_H(0x936, var_v0_3) = 0;
                    var_v0_3 += 0x18;
                    MEM_H(0x90c, var_v0_3) = 0;
                } while (var_ra_2 != 0x18);
                frame.call(func_8001A140, arg0 + 0x2A4, 0x3B800000);
                frame.call(func_8001A140, arg0 + 0x2B0, 0x3B800000);
                store_float(rdram, arg0, 0x2bc, load_float(rdram, arg0, 0x2a4) * 0.5f);
                store_float(rdram, arg0, 0x2c0, load_float(rdram, arg0, 0x2a8) * load_float(rdram, D_8009B220));
                store_float(rdram, arg0, 0x2c4, load_float(rdram, arg0, 0x2ac) * load_float(rdram, D_8009B220));
                store_float(rdram, arg0, 0x2c8, load_float(rdram, arg0, 0x2b0) * load_float(rdram, D_8009B224));
                store_float(rdram, arg0, 0x2cc, load_float(rdram, arg0, 0x2b4) * load_float(rdram, D_8009B220));
                store_float(rdram, arg0, 0x2d0, load_float(rdram, arg0, 0x2b8) * load_float(rdram, D_8009B220));
                MEM_W(4, arg0) = arg1;
                frame.call(func_80030DF8, arg0, arg2);
                MEM_W(0xb68, arg0) = 0;
                var_v1 = 4;
                MEM_W(0, D_80080F00) = 0;
            }
        }
    }
    MEM_W(0, D_800C6CF4) = var_v1;
    ctx->r2 = var_v1 == 4;
}

extern "C" void func_80031640(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_80030EA8, arg0, (arg1 << 7) + S32(D_80081030), arg2, arg3);
}

extern "C" void func_80031920(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = MEM_W(0, D_800821B0) + arg1 * 0x18 + 0x174;
    frame.call(func_80019F80, arg0 + 0x20, 0, 0, 0x3F800000);
    frame.call(func_8001A0C8, arg0 + 0x10, temp_s0 + 0xC, temp_s0);
    frame.call(func_8001A174, arg0, arg0 + 0x10, arg0 + 0x20);
    frame.call(func_8001A2AC, arg0);
    frame.call(func_8001A174, arg0 + 0x10, arg0 + 0x20, arg0);
    frame.call(func_8001A2AC, arg0 + 0x10);
    frame.call(func_8001A1C0, arg0 + 0x30, temp_s0, temp_s0 + 0xC);
    frame.call(func_8001A040, arg0 + 0x30, arg0, 0xC0000000);
}

extern "C" void func_80031A00(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
}

extern "C" void func_80031A14(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t3 = 0, temp_t4 = 0;
    frame.call(func_80008A20, arg0 + 0x10);
    int32_t sp1C = 0;
    if (MEM_W(0x170, MEM_W(0, D_800821B0)) > 0) {
        do {
            frame.call(func_8002BF10, MEM_W(0x16c, MEM_W(0, D_800821B0)) + sp1C * 0x30);
            temp_t3 = sp1C + 1;
            sp1C = temp_t3;
        } while (temp_t3 < MEM_W(0x170, MEM_W(0, D_800821B0)));
    }
    sp1C = 0;
    if (MEM_W(0x37c, MEM_W(0, D_800821B0)) > 0) {
        do {
            frame.call(func_8002C06C, MEM_W(0x380, MEM_W(0, D_800821B0)) + sp1C * 0x10);
            temp_t4 = sp1C + 1;
            sp1C = temp_t4;
        } while (temp_t4 < MEM_W(0x37c, MEM_W(0, D_800821B0)));
    }
}

extern "C" void func_80031B00(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FCF0, arg0, arg1);
    frame.call(func_8002FD78, MEM_W(0, arg0), arg1, MEM_W(0xc, arg0));
    frame.call(func_8002FCF0, arg0 + 4, arg1);
    frame.call(func_8002FD78, MEM_W(4, arg0), arg1, MEM_W(0xc, arg0));
    frame.call(func_8002FCF0, arg0 + 8, arg1);
    frame.call(func_8002FD78, MEM_W(8, arg0), arg1, MEM_W(0xc, arg0));
    frame.call(func_8002FCF0, arg0 + 0x10, arg1);
    frame.call(func_8002FDE4, MEM_W(0x10, arg0), arg1, MEM_W(0x14, arg0));
    frame.call(func_8002FCF0, arg0 + 0x18, arg1);
    frame.call(func_8002FDE4, MEM_W(0x18, arg0), arg1, MEM_W(0x1c, arg0));
    frame.call(func_8002FCF0, arg0 + 0x20, arg1);
    frame.call(func_8002FDE4, MEM_W(0x20, arg0), arg1, MEM_W(0x24, arg0));
}

extern "C" void func_80031BFC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FCF0, arg0, arg1);
    frame.call(func_8002FCF0, arg0 + 0x10, arg1);
    frame.call(func_8002FCF0, arg0 + 8, arg1);
    frame.call(func_8002FD78, MEM_W(8, arg0), arg1, MEM_W(0xc, arg0));
    int32_t var_s0 = 0;
    if (MEM_W(0xc, arg0) > 0) {
        do {
            frame.call(func_80032998, MEM_W(0, MEM_W(8, arg0) + var_s0 * 4), arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(0xc, arg0));
    }
}

extern "C" void func_80031CB8(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    arg0 = 0;
    arg1 = 0;
}

extern "C" void func_80031CD0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FCF0, arg0 + 4, arg1);
    int32_t var_s0 = 0;
    if (MEM_W(8, arg0) > 0) {
        do {
            frame.call(func_80031CB8);
            ++var_s0;
        } while (var_s0 < MEM_W(8, arg0));
    }
}

extern "C" void func_80031D68(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    arg0 = 0;
    arg1 = 0;
}

extern "C" void func_80031D80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FCF0, arg0, arg1);
    int32_t var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            frame.call(func_80031D68);
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
}

extern "C" void func_80031E0C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FD08, arg0, arg1);
    frame.call(func_8002FD08, arg0 + 4, arg1);
}

extern "C" void func_80031E50(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            frame.call(func_80031E0C, MEM_W(0x10, arg0) + var_s0 * 0xC, arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
}

extern "C" void func_80031ED0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FD08, arg0 + 0x18, arg1);
    frame.call(func_8002FD08, arg0 + 0x20, arg1);
    int32_t var_s0 = 0;
    if (MEM_BU(0x1e, arg0) > 0) {
        do {
            frame.call(func_8002FED8, MEM_W(0x18, arg0) + var_s0 * 0x10, arg1);
            ++var_s0;
        } while (var_s0 < MEM_BU(0x1e, arg0));
    }
    int32_t var_s0_2 = 0;
    if (MEM_BU(0x1f, arg0) > 0) {
        do {
            frame.call(func_800328FC, MEM_W(0x20, arg0) + var_s0_2 * 0x14);
            ++var_s0_2;
        } while (var_s0_2 < MEM_BU(0x1f, arg0));
    }
    frame.call(func_8002FED8, arg0 + 8, arg1);
}

extern "C" void func_80031FC8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FCF0, arg0, arg1);
    frame.call(func_8002FCF0, arg0 + 0x10, arg1);
    frame.call(func_8002FCF0, arg0 + 8, arg1);
    frame.call(func_8002FD78, MEM_W(8, arg0), arg1, MEM_W(0xc, arg0));
    int32_t var_s0 = 0;
    if (MEM_W(0xc, arg0) > 0) {
        do {
            frame.call(func_80034EEC, MEM_W(0, MEM_W(8, arg0) + var_s0 * 4), arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(0xc, arg0));
    }
}

extern "C" void func_80032084(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FCF0, arg0, arg1);
    frame.call(func_8002FCF0, arg0 + 0x18, arg1);
    frame.call(func_8002FCF0, arg0 + 8, arg1);
    frame.call(func_8002FD78, MEM_W(8, arg0), arg1, MEM_W(0xc, arg0));
    int32_t var_s0 = 0;
    if (MEM_W(0xc, arg0) > 0) {
        do {
            frame.call(func_80034F24, MEM_W(0, MEM_W(8, arg0) + var_s0 * 4), arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(0xc, arg0));
    }
}

extern "C" void func_80032140(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FCF0, arg0, arg1);
    frame.call(func_8002FCF0, arg0 + 0x14, arg1);
    frame.call(func_8002FCF0, arg0 + 8, arg1);
    frame.call(func_8002FD78, MEM_W(8, arg0), arg1, MEM_W(0xc, arg0));
    int32_t var_s0 = 0;
    if (MEM_W(0xc, arg0) > 0) {
        do {
            frame.call(func_80034F5C, MEM_W(0, MEM_W(8, arg0) + var_s0 * 4), arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(0xc, arg0));
    }
}

extern "C" void func_800321FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8002FCF0, arg0, arg1);
    frame.call(func_8002FCF0, arg0 + 0x10, arg1);
    frame.call(func_8002FCF0, arg0 + 8, arg1);
    frame.call(func_8002FD78, MEM_W(8, arg0), arg1, MEM_W(0xc, arg0));
    int32_t var_s0 = 0;
    if (MEM_W(0xc, arg0) > 0) {
        do {
            frame.call(func_80034F94, MEM_W(0, MEM_W(8, arg0) + var_s0 * 4), arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(0xc, arg0));
    }
}

extern "C" void func_800322B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            frame.call(func_80031E0C, MEM_W(0x10, arg0) + var_s0 * 0xC, arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
}

extern "C" void func_80032338(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            frame.call(func_80031E0C, MEM_W(0x18, arg0) + var_s0 * 0xC, arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
}

extern "C" void func_800323B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            frame.call(func_80031E0C, MEM_W(0x14, arg0) + var_s0 * 0xC, arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
}

extern "C" void func_80032438(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            frame.call(func_80031E0C, MEM_W(0x10, arg0) + var_s0 * 0xC, arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
}

extern "C" void func_800324B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FD08, arg0, arg1);
    frame.call(func_8002FD08, arg0 + 4, arg1);
}

extern "C" void func_800324FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_80031B00, arg0 + 0xF4, arg1);
    frame.call(func_80031B00, arg0 + 0x11C, arg1);
    frame.call(func_80031B00, arg0 + 0x144, arg1);
    frame.call(func_8002FED8, arg0 + 0xC, arg1);
    frame.call(func_80031BFC, arg0 + 0x20, arg1);
    frame.call(func_80031FC8, arg0 + 0x34, arg1);
    frame.call(func_80032084, arg0 + 0x4C, arg1);
    frame.call(func_80032140, arg0 + 0x68, arg1);
    frame.call(func_80032140, arg0 + 0x80, arg1);
    frame.call(func_80032140, arg0 + 0x98, arg1);
    frame.call(func_80032140, arg0 + 0xB0, arg1);
    frame.call(func_800321FC, arg0 + 0xC8, arg1);
    frame.call(func_80031CD0, arg0 + 0xDC, arg1);
    frame.call(func_80031D80, arg0 + 0xE8, arg1);
    frame.call(func_8002FCF0, arg0 + 0x304, arg1);
    int32_t var_s0 = 0;
    if (MEM_W(0x308, arg0) > 0) {
        do {
            frame.call(func_800324B8, MEM_W(0x304, arg0) + var_s0 * 0xC, arg1);
            ++var_s0;
        } while (var_s0 < MEM_W(0x308, arg0));
    }
    frame.call(func_8002FCF0, arg0 + 0x16C, arg1);
    int32_t var_s0_2 = 0;
    if (MEM_W(0x170, arg0) > 0) {
        do {
            frame.call(func_80036374, MEM_W(0x16c, arg0) + var_s0_2 * 0x30, arg1);
            ++var_s0_2;
        } while (var_s0_2 < MEM_W(0x170, arg0));
    }
    frame.call(func_8002FCF0, arg0 + 0x2FC, arg1);
    int32_t var_s0_3 = 0;
    if (MEM_W(0x300, arg0) > 0) {
        do {
            frame.call(func_80025B9C, MEM_W(0x2fc, arg0) + var_s0_3 * 0x28, arg1);
            ++var_s0_3;
        } while (var_s0_3 < MEM_W(0x300, arg0));
    }
    frame.call(func_8002FCF0, arg0 + 0x36C, arg1);
    frame.call(func_8001A3E8, S32(frame.local(0x24)), arg0 + 0x324, arg0 + 0x30C);
    frame.call(func_8001A360, arg0 + 0x324, S32(frame.local(0x24)));
    frame.call(func_8001A3E0, arg0 + 0x30C, S32(frame.local(0x24)));
    frame.call(func_8001A3E8, S32(frame.local(0x24)), arg0 + 0x330, arg0 + 0x318);
    frame.call(func_8001A360, arg0 + 0x330, S32(frame.local(0x24)));
    frame.call(func_8001A3E0, arg0 + 0x318, S32(frame.local(0x24)));
    frame.call(func_8001A3E8, S32(frame.local(0x24)), arg0 + 0x354, arg0 + 0x33C);
    frame.call(func_8001A360, arg0 + 0x354, S32(frame.local(0x24)));
    frame.call(func_8001A3E0, arg0 + 0x33C, S32(frame.local(0x24)));
    frame.call(func_8001A3E8, S32(frame.local(0x24)), arg0 + 0x360, arg0 + 0x348);
    frame.call(func_8001A360, arg0 + 0x360, S32(frame.local(0x24)));
    frame.call(func_8001A3E0, arg0 + 0x348, S32(frame.local(0x24)));
    frame.call(func_8002FCF0, arg0 + 0x2F4, arg1);
    int32_t var_s0_4 = 0;
    if (MEM_W(0x2f8, arg0) > 0) {
        do {
            frame.call(func_8003291C);
            ++var_s0_4;
        } while (var_s0_4 < MEM_W(0x2f8, arg0));
    }
    frame.call(func_8002FCF0, arg0 + 0x380, arg1);
    int32_t var_s0_5 = 0;
    if (MEM_W(0x37c, arg0) > 0) {
        do {
            frame.call(func_800328C4, MEM_W(0x380, arg0) + var_s0_5 * 0x10, arg1);
            ++var_s0_5;
        } while (var_s0_5 < MEM_W(0x37c, arg0));
    }
}

extern "C" void func_800328C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FCF0, arg0 + 0xC, arg1);
}

extern "C" void func_800328FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    arg1 = 0;
    MEM_B(0, arg0) += 0x7B;
}

extern "C" void func_8003291C(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    arg0 = 0;
    arg1 = 0;
}

extern "C" void func_80032934(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FD08, arg0, arg1);
    frame.call(func_8002FD08, arg0 + 8, arg1);
    frame.call(func_8002FD08, arg0 + 0x10, arg1);
    frame.call(func_8002FD08, arg0 + 0x18, arg1);
}

extern "C" void func_80032998(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FCF0, arg0 + 4, arg1);
}

extern "C" void func_800329D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x68);
    int32_t temp_at = 0, temp_t7 = 0;
    MEM_W(0, frame.local(0x2C)) = MEM_W(4, arg0) >> 1;
    MEM_W(0, frame.local(0x28)) = 0;
    if (MEM_W(0, frame.local(0x28)) < MEM_W(0, frame.local(0x2C))) {
        do {
            const int32_t temp_t6 = MEM_W(0, arg0) + MEM_W(0, frame.local(0x28)) * 0x38;
            copy_words(rdram, S32(frame.local(0x30)), temp_t6, 0x30);
            MEM_W(0x30, S32(frame.local(0x30))) = MEM_W(0x30, temp_t6);
            MEM_W(0x34, S32(frame.local(0x30))) = MEM_W(0x34, temp_t6);
            const int32_t temp_t0 = MEM_W(0, arg0);
            const int32_t temp_t6_2 = temp_t0 + (MEM_W(4, arg0) - MEM_W(0, frame.local(0x28))) * 0x38;
            const int32_t temp_t3 = temp_t0 + MEM_W(0, frame.local(0x28)) * 0x38;
            copy_words(rdram, temp_t3, temp_t6_2 - 0x38, 0x30);
            const int32_t temp_t6_3 = temp_t6_2 + 0x30;
            MEM_W(0x30, temp_t3) = MEM_W(-0x38, temp_t6_3);
            MEM_W(0x34, temp_t3) = MEM_W(-0x34, temp_t6_3);
            const int32_t temp_t1 = MEM_W(0, arg0) + (MEM_W(4, arg0) - MEM_W(0, frame.local(0x28))) * 0x38;
            copy_words(rdram, temp_t1 - 0x38, S32(frame.local(0x30)), 0x30);
            const int32_t temp_t1_2 = temp_t1 + 0x30;
            MEM_W(-0x38, temp_t1_2) = MEM_W(0x30, S32(frame.local(0x30)));
            MEM_W(-0x34, temp_t1_2) = MEM_W(0x34, S32(frame.local(0x30)));
            const int32_t temp_t2 = MEM_W(0, frame.local(0x28)) + 1;
            temp_at = temp_t2 < MEM_W(0, frame.local(0x2C));
            MEM_W(0, frame.local(0x28)) = temp_t2;
        } while (temp_at != 0);
    }
    const int32_t temp_s0 = 1 << MEM_W(0, D_800821B8);
    MEM_W(0, frame.local(0x28)) = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            if (!(MEM_HU(0x34, MEM_W(0, arg0) + MEM_W(0, frame.local(0x28)) * 0x38) & temp_s0)) {
                frame.call(func_80033358, MEM_W(0, arg0) + MEM_W(0, frame.local(0x28)) * 0x38 + MEM_W(0, D_800821B8) * 4 + 0x24);
            }
            temp_t7 = MEM_W(0, frame.local(0x28)) + 1;
            MEM_W(0, frame.local(0x28)) = temp_t7;
        } while (temp_t7 < MEM_W(4, arg0));
    }
}

extern "C" void func_80032C04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    int32_t var_s0 = MEM_W(0, arg0);
    if (var_s0 != 0) {
        const int32_t temp_s1 = var_s0;
        do {
            const int32_t temp_s2 = MEM_W(0, var_s0);
            MEM_W(0, var_s0) = MEM_W(4, var_s0);
            MEM_W(4, var_s0) = temp_s2;
            frame.call(func_80019F60, S32(frame.local(0x28)), var_s0 + 8);
            frame.call(func_80019F60, var_s0 + 8, var_s0 + 0x14);
            frame.call(func_80019F60, var_s0 + 0x14, S32(frame.local(0x28)));
            var_s0 = temp_s2;
        } while (var_s0 != temp_s1);
    }
}

extern "C" void func_80032C90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t var_t0 = 0;
    int32_t var_a3 = 0;
    if (MEM_W(8, arg0) > 0) {
        do {
            const int32_t temp_t1 = MEM_W(4, arg0) + var_a3 * 0x2C;
            if (MEM_HU(0x28, temp_t1) & (1 << arg2)) {
            } else {
                if (var_t0 != 0) {
                    MEM_W(0, var_t0) = temp_t1;
                    MEM_W(4, temp_t1) = var_t0;
                } else {
                    MEM_W(0, arg0) = temp_t1;
                }
                var_t0 = temp_t1;
            }
            ++var_a3;
        } while (var_a3 < MEM_W(8, arg0));
    }
    MEM_W(0, var_t0) = MEM_W(0, arg0);
    MEM_W(4, MEM_W(0, arg0)) = var_t0;
    ctx->r2 = arg1;
}

extern "C" void func_80032D40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    arg2 = 0;
    ctx->r2 = arg1;
}

extern "C" void func_80032D60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t temp_at = 0;
    MEM_W(0, frame.local(0x2C)) = (MEM_W(8, arg0) + 1) >> 1;
    MEM_W(0, frame.local(0x34)) = 0;
    MEM_W(0, frame.local(0x30)) = MEM_W(8, arg0);
    if (MEM_W(0, frame.local(0x2C)) > 0) {
        do {
            frame.call(func_80019F60, S32(frame.local(0x20)), arg0 + MEM_W(0, frame.local(0x34)) * 0x18 + 0x28);
            frame.call(func_80019F60, arg0 + MEM_W(0, frame.local(0x34)) * 0x18 + 0x28, arg0 + MEM_W(0, frame.local(0x30)) * 0x18 + 0x28);
            frame.call(func_80019F60, arg0 + MEM_W(0, frame.local(0x30)) * 0x18 + 0x28, S32(frame.local(0x20)));
            MEM_W(0, frame.local(0x30)) -= 1;
            MEM_W(0, frame.local(0x1C)) = MEM_HU(0x3e, arg0 + MEM_W(0, frame.local(0x34)) * 0x18);
            MEM_H(0x3e, arg0 + MEM_W(0, frame.local(0x34)) * 0x18) = MEM_HU(0x3e, arg0 + MEM_W(0, frame.local(0x30)) * 0x18);
            MEM_H(0x3e, arg0 + MEM_W(0, frame.local(0x30)) * 0x18) = int16_t(MEM_W(0, frame.local(0x1C)));
            MEM_W(0, frame.local(0x1C)) = MEM_HU(0x3c, arg0 + MEM_W(0, frame.local(0x34)) * 0x18);
            MEM_H(0x3c, arg0 + MEM_W(0, frame.local(0x34)) * 0x18) = MEM_HU(0x3c, arg0 + MEM_W(0, frame.local(0x30)) * 0x18);
            MEM_H(0x3c, arg0 + MEM_W(0, frame.local(0x30)) * 0x18) = int16_t(MEM_W(0, frame.local(0x1C)));
            const int32_t temp_t1 = MEM_W(0, frame.local(0x34)) + 1;
            temp_at = temp_t1 < MEM_W(0, frame.local(0x2C));
            MEM_W(0, frame.local(0x34)) = temp_t1;
        } while (temp_at != 0);
    }
}

extern "C" void func_80032F3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_at = 0;
    MEM_W(0, frame.local(0x24)) = (MEM_W(8, arg0) + 1) >> 1;
    MEM_W(0, frame.local(0x2C)) = 0;
    MEM_W(0, frame.local(0x28)) = MEM_W(8, arg0);
    if (MEM_W(0, frame.local(0x24)) > 0) {
        do {
            frame.call(func_8001A320, S32(frame.local(0x1C)), arg0 + MEM_W(0, frame.local(0x2C)) * 8 + 0x14);
            frame.call(func_8001A320, arg0 + MEM_W(0, frame.local(0x2C)) * 8 + 0x14, arg0 + MEM_W(0, frame.local(0x28)) * 8 + 0x14);
            frame.call(func_8001A320, arg0 + MEM_W(0, frame.local(0x28)) * 8 + 0x14, S32(frame.local(0x1C)));
            MEM_W(0, frame.local(0x28)) -= 1;
            const int32_t temp_t8 = MEM_W(0, frame.local(0x2C)) + 1;
            temp_at = temp_t8 < MEM_W(0, frame.local(0x24));
            MEM_W(0, frame.local(0x2C)) = temp_t8;
        } while (temp_at != 0);
    }
    store_float(rdram, frame.local(0x18), 0, load_float(rdram, arg0, 0xc));
    store_float(rdram, arg0, 0xc, load_float(rdram, arg0, 0x10));
    store_float(rdram, arg0, 0x10, load_float(rdram, frame.local(0x18)));
}

extern "C" void func_80033034(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_s0 = MEM_W(0x10, arg0);
    if (var_s0 != 0) {
        const int32_t temp_s1 = var_s0;
        do {
            frame.call(func_80032D60, var_s0);
            const int32_t temp_s2 = MEM_W(0, var_s0);
            MEM_W(0, var_s0) = MEM_W(4, var_s0);
            MEM_W(4, var_s0) = temp_s2;
            var_s0 = temp_s2;
        } while (var_s0 != temp_s1);
    }
    MEM_W(0x10, arg0) = MEM_W(0, MEM_W(0x10, arg0));
    frame.call(func_80034A08, arg0);
}

extern "C" void func_800330BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    if (MEM_W(4, arg0) != 0 && MEM_W(0x10, arg0) != 0) {
        int32_t var_s0 = MEM_W(0x10, arg0);
        if (var_s0 != 0) {
            const int32_t temp_s1 = var_s0;
            do {
                frame.call(func_80032F3C, var_s0);
                const int32_t temp_s2 = MEM_W(0, var_s0);
                MEM_W(0, var_s0) = MEM_W(4, var_s0);
                MEM_W(4, var_s0) = temp_s2;
                var_s0 = temp_s2;
            } while (var_s0 != temp_s1);
        }
        MEM_W(0x10, arg0) = MEM_W(0, MEM_W(0x10, arg0));
    }
}

extern "C" void func_80033158(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t temp_at = 0;
    MEM_W(0, frame.local(0x2C)) = (MEM_W(0, arg0) + 1) >> 1;
    MEM_W(0, frame.local(0x34)) = 0;
    MEM_W(0, frame.local(0x30)) = MEM_W(0, arg0);
    if (MEM_W(0, frame.local(0x2C)) > 0) {
        do {
            frame.call(func_80019F60, S32(frame.local(0x20)), arg0 + MEM_W(0, frame.local(0x34)) * 0x10 + 4);
            frame.call(func_80019F60, arg0 + MEM_W(0, frame.local(0x34)) * 0x10 + 4, arg0 + MEM_W(0, frame.local(0x30)) * 0x10 + 4);
            frame.call(func_80019F60, arg0 + MEM_W(0, frame.local(0x30)) * 0x10 + 4, S32(frame.local(0x20)));
            MEM_W(0, frame.local(0x30)) -= 1;
            store_float(rdram, frame.local(0x1C), 0, load_float(rdram, arg0 + MEM_W(0, frame.local(0x34)) * 0x10, 0x10));
            store_float(rdram, arg0 + MEM_W(0, frame.local(0x34)) * 0x10, 0x10, load_float(rdram, arg0 + MEM_W(0, frame.local(0x30)) * 0x10, 0x10));
            store_float(rdram, arg0 + MEM_W(0, frame.local(0x30)) * 0x10, 0x10, load_float(rdram, frame.local(0x1C)));
            const int32_t temp_t4 = MEM_W(0, frame.local(0x34)) + 1;
            temp_at = temp_t4 < MEM_W(0, frame.local(0x2C));
            MEM_W(0, frame.local(0x34)) = temp_t4;
        } while (temp_at != 0);
    }
}

extern "C" void func_80033280(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, arg0) & 0x1000) {
        frame.call(func_80033158, MEM_W(4, arg0));
    }
}

extern "C" void func_800332C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t9 = 0;
    int32_t sp1C = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            if (MEM_W(0, MEM_W(0, arg0) + sp1C * 4) != 0) {
                frame.call(func_80033280, MEM_W(0, MEM_W(0, arg0) + sp1C * 4));
            }
            temp_t9 = sp1C + 1;
            sp1C = temp_t9;
        } while (temp_t9 < MEM_W(4, arg0));
    }
}

extern "C" void func_80033358(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    if (MEM_HU(0, arg0) != 0xFFFF) {
        MEM_H(2, arg0) = uint16_t(MEM_W(8, MEM_W(0, MEM_W(0x4c, MEM_W(0, D_800821B0)) + MEM_HU(0, arg0) * 4)) - MEM_HU(2, arg0) - 1);
    }
}

extern "C" void func_800333A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t3 = 0, temp_t4 = 0;
    int32_t sp1C = 0;
    if (MEM_W(0xc, arg0) > 0) {
        do {
            frame.call(func_80033358, MEM_W(8, arg0) + sp1C * 0x14 + 0x10);
            temp_t3 = sp1C + 1;
            sp1C = temp_t3;
        } while (temp_t3 < MEM_W(0xc, arg0));
    }
    sp1C = 0;
    if (MEM_W(0x1c, arg0) > 0) {
        do {
            frame.call(func_80033358, MEM_W(0x18, arg0) + sp1C * 4);
            temp_t4 = sp1C + 1;
            sp1C = temp_t4;
        } while (temp_t4 < MEM_W(0x1c, arg0));
    }
}

extern "C" void func_80033470(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_t6 = 0;
    int32_t sp1C = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            const int32_t sp18 = MEM_W(0, MEM_W(0, arg0) + sp1C * 4);
            if (sp18 != 0) {
                frame.call(func_800333A8, sp18);
            }
            temp_t6 = sp1C + 1;
            sp1C = temp_t6;
        } while (temp_t6 < MEM_W(4, arg0));
    }
}

extern "C" void func_800334F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            MEM_W(0, MEM_W(0, arg0) + var_s0 * 4) = 0;
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
    int32_t var_s0_2 = 0;
    if (MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) > 0) {
        do {
            const int32_t temp_s1 = MEM_HU(0, MEM_W(4, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) + var_s0_2 * 2);
            const int32_t temp_s2 = frame.call(func_800020B0, MEM_W(0, MEM_W(0x10, arg0) + temp_s1 * 0xC));
            frame.call(func_80002200, arg1, MEM_W(0, MEM_W(0x10, arg0) + temp_s1 * 0xC), 0);
            MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4) = MEM_W(8, MEM_W(0x10, arg0) + temp_s1 * 0xC);
            frame.call(func_8002FD08, MEM_W(0, arg0) + temp_s1 * 4, arg1);
            frame.call(func_80032934, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4), arg1);
            arg1 += temp_s2;
            const int32_t temp_t1 = MEM_W(0x1c, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4)) * 4;
            const int32_t temp_s3 = MEM_W(4, MEM_W(0x10, arg0) + temp_s1 * 0xC) + arg2 * temp_t1;
            frame.call(func_80002060, MEM_W(0x18, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4)), temp_s3, temp_s3 + temp_t1, temp_t1);
            ++var_s0_2;
        } while (var_s0_2 < MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)));
    }
    ctx->r2 = arg1;
}

extern "C" void func_8003373C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    int32_t sp28 = 0, temp_t1 = 0, temp_s2 = 0, var_s0 = 0, var_s0_2 = 0, temp_s1 = 0;
    var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            MEM_W(0, MEM_W(0, arg0) + var_s0 * 4) = 0;
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
    arg1 = (arg1 + 0xF) & ~0xF;
    sp28 = 0;
    var_s0_2 = 0;
    if (MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) > 0) {
        do {
            temp_s1 = MEM_HU(0, MEM_W(4, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) + var_s0_2 * 2);
            temp_s2 = frame.call(func_800020B0, MEM_W(0, MEM_W(0x10, arg0) + temp_s1 * 0xC));
            frame.call(func_80002200, arg1, MEM_W(0, MEM_W(0x10, arg0) + temp_s1 * 0xC), 0);
            MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4) = MEM_W(8, MEM_W(0x10, arg0) + temp_s1 * 0xC);
            frame.call(func_8002FD08, MEM_W(0, arg0) + temp_s1 * 4, arg1);
            frame.call(func_80031ED0, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4), arg1);
            arg1 += temp_s2;
            if (sp28 != 0) {
                MEM_W(0, sp28) = MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4);
                MEM_W(4, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4)) = sp28;
            }
            sp28 = MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4);
            ++var_s0_2;
        } while (var_s0_2 < MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)));
    }
    MEM_W(0x14, arg0) = MEM_W(0, MEM_W(0, arg0) + MEM_HU(0, MEM_W(4, MEM_W(0, MEM_W(8, arg0) + arg2 * 4))) * 4);
    if (sp28 != 0) {
        MEM_W(0, sp28) = MEM_W(0x14, arg0);
        MEM_W(4, MEM_W(0x14, arg0)) = sp28;
    }
    temp_t1 = MEM_W(0x14, arg0);
    sp28 = temp_t1;
    if (temp_t1 != 0) {
loop_9:;
        sp28 = MEM_W(0, sp28);
        if (MEM_W(0x14, arg0) == sp28) {
        } else if (sp28 != 0) {
            goto loop_9;
        }
    }
    ctx->r2 = arg1;
}

extern "C" void func_80033A18(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0xc8);
    int32_t var_s4 = 0, var_s4_2 = 0, temp_t0 = 0, temp_at = 0, temp_at_2 = 0, temp_at_3 = 0, temp_at_4 = 0, temp_at_5 = 0, temp_at_6 = 0, temp_s2 = 0, temp_s3 = 0, temp_t3 = 0, temp_t3_2 = 0, temp_t3_3 = 0, temp_t5 = 0, temp_t5_2 = 0, temp_t6 = 0, temp_t9 = 0, var_s0 = 0, var_s0_2 = 0, var_s0_3 = 0, var_s0_4 = 0, var_s0_5 = 0, var_s0_6 = 0, var_s0_7 = 0, var_s5 = 0, temp_s1 = 0, var_t8 = 0, temp_t0_2 = 0, temp_t4 = 0;
    var_s0 = 0;
    if (MEM_W(4, arg0) > 0) {
        do {
            MEM_W(0, MEM_W(0, arg0) + var_s0 * 4) = 0;
            ++var_s0;
        } while (var_s0 < MEM_W(4, arg0));
    }
    var_s4 = 0;
    var_s0_2 = 0;
    if (MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) > 0) {
        do {
            temp_s1 = MEM_HU(0, MEM_W(4, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)) + var_s0_2 * 2);
            temp_s2 = frame.call(func_800020B0, MEM_W(0, MEM_W(0x18, arg0) + temp_s1 * 0xC));
            frame.call(func_80002200, arg1, MEM_W(0, MEM_W(0x18, arg0) + temp_s1 * 0xC), 0);
            MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4) = MEM_W(8, MEM_W(0x18, arg0) + temp_s1 * 0xC);
            frame.call(func_8002FD08, MEM_W(0, arg0) + temp_s1 * 4, arg1);
            frame.call(func_8001659C, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4), arg1);
            arg1 += temp_s2;
            if (var_s4 != 0) {
                MEM_W(0, var_s4) = MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4);
                MEM_W(4, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4)) = var_s4;
            }
            var_s4 = MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4);
            temp_t3 = MEM_W(0x1c, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4)) * 2;
            temp_s3 = MEM_W(4, MEM_W(0x18, arg0) + temp_s1 * 0xC) + arg2 * temp_t3;
            frame.call(func_80002060, MEM_W(0x20, MEM_W(0, MEM_W(0, arg0) + temp_s1 * 4)), temp_s3, temp_s3 + temp_t3, temp_t3);
            ++var_s0_2;
        } while (var_s0_2 < MEM_W(0, MEM_W(0, MEM_W(8, arg0) + arg2 * 4)));
    }
    MEM_W(0x10, arg0) = MEM_W(0, MEM_W(0, arg0) + MEM_HU(0, MEM_W(4, MEM_W(0, MEM_W(8, arg0) + arg2 * 4))) * 4);
    if (var_s4 != 0) {
        MEM_W(0, var_s4) = MEM_W(0x10, arg0);
        MEM_W(4, MEM_W(0x10, arg0)) = var_s4;
    }
    var_s4_2 = MEM_W(0x10, arg0);
    if (var_s4_2 != 0) {
loop_9:;
        var_s4_2 = MEM_W(0, var_s4_2);
        if (MEM_W(0x10, arg0) == var_s4_2) {
        } else if (var_s4_2 != 0) {
            goto loop_9;
        }
    }
    frame.call(func_80034A08, arg0);
    if (MEM_W(0, D_800821B0) + 0x4C == arg0) {
        MEM_W(0, frame.local(0xB0)) = MEM_W(0x10, arg0);
        MEM_W(0, frame.local(0xAC)) = arg1;
        if (MEM_W(0, frame.local(0xB0)) != 0) {
            MEM_W(0, frame.local(0xA0)) = 0;
            if (MEM_W(0, frame.local(0xA0)) < 2) {
                do {
                    MEM_W(0, frame.local(0x9C)) = 0;
                    if (MEM_W(0, frame.local(0xA0)) != 0) {
                        MEM_W(0, frame.local(0xA8)) = MEM_W(0, frame.local(0xB0));
                        do {
                            MEM_W(0x24, MEM_W(0, frame.local(0xA8))) = MEM_W(0, frame.local(0x9C)) * 2 + MEM_W(0, frame.local(0xAC));
                            var_s0_3 = 0;
                            if (MEM_W(8, MEM_W(0, frame.local(0xA8))) > 0) {
                                do {
                                    MEM_W(0, frame.local(0x98)) = MEM_HU(0x3c, MEM_W(0, frame.local(0xA8)) + var_s0_3 * 0x18);
                                    MEM_H(0x3c, MEM_W(0, frame.local(0xA8)) + var_s0_3 * 0x18) = int16_t(MEM_W(0, frame.local(0x9C)));
                                    temp_t4 = MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x98)) * 2;
                                    MEM_W(0, frame.local(0x9C)) = MEM_W(0, frame.local(0x9C)) + (MEM_H(0, temp_t4) * 2 + MEM_H(2, temp_t4) * 2) + 1;
                                    ++var_s0_3;
                                } while (var_s0_3 < MEM_W(8, MEM_W(0, frame.local(0xA8))));
                            }
                            MEM_W(0, frame.local(0xA8)) = MEM_W(0, MEM_W(0, frame.local(0xA8)));
                        } while (MEM_W(0, frame.local(0xA8)) != MEM_W(0, frame.local(0xB0)));
                        MEM_W(0, frame.local(0xA8)) = MEM_W(0, frame.local(0xB0));
                        do {
                            var_s0_4 = 0;
                            if (MEM_W(8, MEM_W(0, frame.local(0xA8))) > 0) {
                                do {
                                    MEM_H(0, MEM_W(0, frame.local(0xAC)) + MEM_HU(0x3c, MEM_W(0, frame.local(0xA8)) + var_s0_4 * 0x18) * 2) = 0;
                                    ++var_s0_4;
                                } while (var_s0_4 < MEM_W(8, MEM_W(0, frame.local(0xA8))));
                            }
                            MEM_W(0, frame.local(0xA8)) = MEM_W(0, MEM_W(0, frame.local(0xA8)));
                        } while (MEM_W(0, frame.local(0xA8)) != MEM_W(0, frame.local(0xB0)));
                        frame.call(func_8006F63C, D_8009C5B0, MEM_W(0, frame.local(0x9C)) * 2);
                        if (MEM_W(0, frame.local(0x9C)) >= 0x2801) {
                            frame.call(func_8003C8A8, D_8009C5D0);
                        }
                        arg1 = ((MEM_W(0, frame.local(0x9C)) + 7) & ~7) * 2 + MEM_W(0, frame.local(0xAC));
                    } else {
                        MEM_W(0, frame.local(0xA8)) = MEM_W(0, frame.local(0xB0));
                        do {
                            var_s0_5 = 0;
                            if (MEM_W(8, MEM_W(0, frame.local(0xA8))) > 0) {
                                do {
                                    MEM_H(0x3c, MEM_W(0, frame.local(0xA8)) + var_s0_5 * 0x18) = int16_t(MEM_W(0, frame.local(0x9C)));
                                    MEM_H(0, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x9C)) * 2) = 0;
                                    MEM_H(2, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x9C)) * 2) = 0;
                                    MEM_H(4, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x9C)) * 2) = -1;
                                    MEM_W(0, frame.local(0x9C)) += 3;
                                    ++var_s0_5;
                                } while (var_s0_5 < MEM_W(8, MEM_W(0, frame.local(0xA8))));
                            }
                            MEM_W(0, frame.local(0xA8)) = MEM_W(0, MEM_W(0, frame.local(0xA8)));
                        } while (MEM_W(0, frame.local(0xA8)) != MEM_W(0, frame.local(0xB0)));
                    }
                    var_s0_6 = 0;
                    if (MEM_W(0, MEM_W(0, MEM_W(0x28, MEM_W(0, D_800821B0)) + arg2 * 4)) > 0) {
                        do {
                            MEM_W(0, frame.local(0x94)) = MEM_HU(0, MEM_W(4, MEM_W(0, MEM_W(0x28, MEM_W(0, D_800821B0)) + arg2 * 4)) + var_s0_6 * 2);
                            MEM_W(0, frame.local(0x90)) = MEM_W(0, MEM_W(0x20, MEM_W(0, D_800821B0)) + MEM_W(0, frame.local(0x94)) * 4);
                            MEM_W(0, frame.local(0x8C)) = MEM_W(8, MEM_W(0, frame.local(0x90)));
                            MEM_W(0, frame.local(0x88)) = MEM_W(0, MEM_W(0, frame.local(0x90)));
                            MEM_W(0, frame.local(0x84)) = MEM_W(4, MEM_W(0, frame.local(0x90)));
                            MEM_W(0, frame.local(0x80)) = 0;
                            if (MEM_W(0, frame.local(0x80)) < MEM_W(0, frame.local(0x84))) {
                                do {
                                    if (MEM_B(8, MEM_W(0, frame.local(0x88))) == -0x80) {
                                        MEM_H(0, frame.local(0x72)) = MEM_H(6, MEM_W(0, frame.local(0x88)));
                                        MEM_W(0, frame.local(0xA4)) = 0;
                                        do {
                                            MEM_H(0, frame.local(0x70)) = MEM_H(0, MEM_W(0x10, MEM_W(0, frame.local(0x90))) + MEM_H(0, frame.local(0x72)) * 0xC + MEM_W(0, frame.local(0xA4)) * 4);
                                            var_s5 = MEM_H(0, frame.local(0x70)) + 1 == 0;
                                            if (var_s5 == 0) {
                                                var_s5 = MEM_W(0, MEM_W(0x20, MEM_W(0, D_800821B0)) + MEM_H(0, frame.local(0x70)) * 4) == 0;
                                            }
                                            MEM_W(0x74, frame.local(0) + MEM_W(0, frame.local(0xA4)) * 4) = var_s5;
                                            temp_t3_2 = MEM_W(0, frame.local(0xA4)) + 1;
                                            temp_at_3 = temp_t3_2 < 3;
                                            MEM_W(0, frame.local(0xA4)) = temp_t3_2;
                                        } while (temp_at_3 != 0);
                                    } else {
                                        MEM_W(0, frame.local(0xA4)) = 0;
                                        do {
                                            MEM_W(0x74, frame.local(0) + MEM_W(0, frame.local(0xA4)) * 4) = MEM_B(6, MEM_W(0, frame.local(0x88)) + MEM_W(0, frame.local(0xA4))) == 0;
                                            temp_t9 = MEM_W(0, frame.local(0xA4)) + 1;
                                            temp_at_4 = temp_t9 < 3;
                                            MEM_W(0, frame.local(0xA4)) = temp_t9;
                                        } while (temp_at_4 != 0);
                                    }
                                    MEM_W(0, frame.local(0xA4)) = 0;
loop_42:;
                                    if (MEM_W(0x74, frame.local(0) + MEM_W(0, frame.local(0xA4)) * 4) != 0) {
                                        MEM_W(0, frame.local(0x6C)) = -1;
                                        MEM_W(0, frame.local(0x68)) = -1;
                                        MEM_W(0, frame.local(0x64)) = MEM_W(0, frame.local(0xA4));
                                        if (MEM_W(0, frame.local(0xA4)) < 2) {
                                            MEM_W(0, frame.local(0x60)) = MEM_W(0, frame.local(0xA4)) + 1;
                                        } else {
                                            MEM_W(0, frame.local(0x60)) = 0;
                                        }
                                        MEM_W(0, frame.local(0x5C)) = MEM_HU(0, MEM_W(0, frame.local(0x88)) + MEM_W(0, frame.local(0x64)) * 2);
                                        MEM_W(0, frame.local(0x58)) = MEM_HU(0, MEM_W(0, frame.local(0x88)) + MEM_W(0, frame.local(0x60)) * 2);
                                        MEM_W(0, frame.local(0x54)) = 0;
                                        if (MEM_W(0, frame.local(0x54)) < 2) {
                                            do {
                                                if (MEM_W(0, frame.local(0x54)) != 0) {
                                                    MEM_W(0, frame.local(0x50)) = MEM_HU(0x10, MEM_W(0, frame.local(0x8C)) + MEM_W(0, frame.local(0x58)) * 0x14);
                                                    var_t8 = MEM_HU(0x12, MEM_W(0, frame.local(0x8C)) + MEM_W(0, frame.local(0x58)) * 0x14);
                                                } else {
                                                    MEM_W(0, frame.local(0x50)) = MEM_HU(0x10, MEM_W(0, frame.local(0x8C)) + MEM_W(0, frame.local(0x5C)) * 0x14);
                                                    var_t8 = MEM_HU(0x12, MEM_W(0, frame.local(0x8C)) + MEM_W(0, frame.local(0x5C)) * 0x14);
                                                }
                                                MEM_W(0, frame.local(0x4C)) = var_t8;
                                                if (MEM_W(0, frame.local(0x50)) == 0xFFFF) {
                                                    MEM_W(0, frame.local(0x48)) = MEM_W(0x18, MEM_W(0, frame.local(0x90))) + MEM_W(0, frame.local(0x4C)) * 4;
                                                    MEM_W(0, frame.local(0x50)) = MEM_HU(0, MEM_W(0, frame.local(0x48)));
                                                    MEM_W(0, frame.local(0x4C)) = MEM_HU(2, MEM_W(0, frame.local(0x48)));
                                                }
                                                MEM_W(0, frame.local(0x44)) = MEM_W(0, MEM_W(0x4c, MEM_W(0, D_800821B0)) + MEM_W(0, frame.local(0x50)) * 4);
                                                if (MEM_W(0, frame.local(0x44)) != 0 && (MEM_W(0, frame.local(0x50)) != MEM_W(0, frame.local(0x6C)) || MEM_W(0, frame.local(0x4C)) != MEM_W(0, frame.local(0x68)))) {
                                                    MEM_W(0, frame.local(0x6C)) = MEM_W(0, frame.local(0x50));
                                                    MEM_W(0, frame.local(0x68)) = MEM_W(0, frame.local(0x4C));
                                                    MEM_W(0, frame.local(0x40)) = MEM_HU(0x3c, MEM_W(0, frame.local(0x44)) + MEM_W(0, frame.local(0x4C)) * 0x18);
                                                    if (MEM_W(0, frame.local(0xA0)) != 0) {
                                                        MEM_W(0, frame.local(0x3C)) = MEM_H(0, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2);
                                                        if (MEM_W(0, frame.local(0x3C)) != 0) {
                                                            MEM_W(0, frame.local(0x38)) = MEM_H(-2, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2);
                                                            if (MEM_H(-2, MEM_W(0, frame.local(0xAC)) + (MEM_W(0, frame.local(0x40)) + MEM_W(0, frame.local(0x38))) * 2) != MEM_W(0, frame.local(0x94))) {
                                                                goto block_60;
                                                            }
                                                            MEM_H(-2, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = int16_t(MEM_W(0, frame.local(0x5C)));
                                                            MEM_H(0, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = int16_t(MEM_W(0, frame.local(0x58)));
                                                            MEM_H(2, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = int16_t(MEM_W(0, frame.local(0x38)) - 2);
                                                            MEM_H(4, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = int16_t(MEM_W(0, frame.local(0x3C)) - 2);
                                                            MEM_W(0, frame.local(0x40)) += 2;
                                                        } else {
block_60:;
                                                            MEM_H(0, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = int16_t(MEM_W(0, frame.local(0x94)));
                                                            MEM_H(2, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = int16_t(MEM_W(0, frame.local(0x5C)));
                                                            MEM_H(4, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = int16_t(MEM_W(0, frame.local(0x58)));
                                                            MEM_H(6, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = -3;
                                                            MEM_H(8, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = int16_t(MEM_W(0, frame.local(0x3C)) - 4);
                                                            MEM_W(0, frame.local(0x40)) += 4;
                                                        }
                                                        MEM_H(0x3c, MEM_W(0, frame.local(0x44)) + MEM_W(0, frame.local(0x4C)) * 0x18) = int16_t(MEM_W(0, frame.local(0x40)));
                                                    } else {
                                                        temp_t0 = MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2;
                                                        ++MEM_H(0, temp_t0);
                                                        if (MEM_H(4, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) != MEM_W(0, frame.local(0x94))) {
                                                            temp_t0_2 = MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2;
                                                            ++MEM_H(2, temp_t0_2);
                                                            MEM_H(4, MEM_W(0, frame.local(0xAC)) + MEM_W(0, frame.local(0x40)) * 2) = int16_t(MEM_W(0, frame.local(0x94)));
                                                        }
                                                    }
                                                }
                                                temp_t6 = MEM_W(0, frame.local(0x54)) + 1;
                                                temp_at_5 = temp_t6 < 2;
                                                MEM_W(0, frame.local(0x54)) = temp_t6;
                                            } while (temp_at_5 != 0);
                                        }
                                    }
                                    temp_t3_3 = MEM_W(0, frame.local(0xA4)) + 1;
                                    temp_at_6 = temp_t3_3 < 3;
                                    MEM_W(0, frame.local(0xA4)) = temp_t3_3;
                                    if (temp_at_6 != 0) {
                                        goto loop_42;
                                    }
                                    temp_t5 = MEM_W(0, frame.local(0x80)) + 1;
                                    temp_at_2 = temp_t5 < MEM_W(0, frame.local(0x84));
                                    MEM_W(0, frame.local(0x88)) += 0xA;
                                    MEM_W(0, frame.local(0x80)) = temp_t5;
                                } while (temp_at_2 != 0);
                            }
                            ++var_s0_6;
                        } while (var_s0_6 < MEM_W(0, MEM_W(0, MEM_W(0x28, MEM_W(0, D_800821B0)) + arg2 * 4)));
                    }
                    temp_t5_2 = MEM_W(0, frame.local(0xA0)) + 1;
                    temp_at = temp_t5_2 < 2;
                    MEM_W(0, frame.local(0xA0)) = temp_t5_2;
                } while (temp_at != 0);
            }
            MEM_W(0, frame.local(0xA8)) = MEM_W(0, frame.local(0xB0));
            do {
                var_s0_7 = 0;
                if (MEM_W(8, MEM_W(0, frame.local(0xA8))) > 0) {
                    do {
                        MEM_W(0, frame.local(0x34)) = MEM_H(0, MEM_W(0, frame.local(0xAC)) + MEM_HU(0x3c, MEM_W(0, frame.local(0xA8)) + var_s0_7 * 0x18) * 2);
                        MEM_H(0, MEM_W(0, frame.local(0xAC)) + MEM_HU(0x3c, MEM_W(0, frame.local(0xA8)) + var_s0_7 * 0x18) * 2) = -1;
                        MEM_H(0x3c, MEM_W(0, frame.local(0xA8)) + var_s0_7 * 0x18) += MEM_W(0, frame.local(0x34));
                        MEM_H(0x3c, MEM_W(0, frame.local(0xA8)) + var_s0_7 * 0x18) -= (MEM_W(0x24, MEM_W(0, frame.local(0xA8))) - MEM_W(0, frame.local(0xAC))) >> 1;
                        ++var_s0_7;
                    } while (var_s0_7 < MEM_W(8, MEM_W(0, frame.local(0xA8))));
                }
                MEM_W(0, frame.local(0xA8)) = MEM_W(0, MEM_W(0, frame.local(0xA8)));
            } while (MEM_W(0, frame.local(0xA8)) != MEM_W(0, frame.local(0xB0)));
        }
    }
    ctx->r2 = arg1;
}
