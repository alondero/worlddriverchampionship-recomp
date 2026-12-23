#include "drafts.h"

extern "C" void func_80004038(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80003988, arg0);
    frame.call(func_80003F98, arg0 + 0x60);
    MEM_W(0, D_8007DF94) = 0;
}

extern "C" void func_80004070(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80003BB0, arg0);
    frame.call(func_80003FDC, arg0 + 0x60);
    MEM_W(0, D_8007DFA0) = 0;
    MEM_W(0, D_8007DF9C) = 0;
    MEM_W(0, D_8007DF98) = 0;
    MEM_W(0, D_8007DFA4) = 0;
    MEM_W(0, D_8007DF94) = 2;
}

extern "C" void func_800040CC(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    MEM_W(0, D_8007DF94) = 0;
}

extern "C" void func_800040E0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    arg0 = 0;
    int32_t var_s0 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            frame.call(func_80005EDC, var_s0 * 0x18A0 + S32(D_800BA7F0));
            ++var_s0;
        } while (var_s0 < MEM_W(0, D_80080D90));
    }
    ++MEM_H(0, D_8007DD10);
    if (MEM_W(0, D_800923E4) != 2 && MEM_W(0, D_800923E4) != 3 && MEM_W(0, D_800923E4) != 0x12 && MEM_W(0, D_800923E4) != 0x13) {
    } else if (MEM_W(0xa24, S32(D_800BA7F0)) == 7) {
        if (MEM_W(0xb744, S32(D_800BA7F0)) >= 0x385 && MEM_HU(0, D_8007DD14) < 0xFFFF) {
            ++MEM_H(0, D_8007DD14);
        }
    } else {
        MEM_H(0, D_8007DD14) = 0;
    }
}

extern "C" void func_80004240(uint8_t* rdram, recomp_context* ctx) {
    const float sp1C = 0.0f;
    const float sp18 = (1.0f - sp1C) * 0.5f;
    const float sp14 = 0.25f;
    float sp10 = 0.0f;
    float spC = 0.0f;
    float sp8 = 0.0f;
    int32_t var_a0 = 0;
    if (0 < 5) {
        do {
            const float temp_f18 = sp10 * sp10;
            spC = temp_f18;
            const float temp_f8 = spC * sp10;
            sp8 = temp_f8;
            store_float(rdram, S32(D_800AB270) + var_a0 * 0x10, 0, -sp18 * sp8 + 2.0f * sp18 * spC - sp18 * sp10);
            store_float(rdram, S32(D_800AB274) + var_a0 * 0x10, 0, (2.0f - sp18) * sp8 + (sp18 - 3.0f) * spC + 1.0f);
            store_float(rdram, S32(D_800AB278) + var_a0 * 0x10, 0, (sp18 - 2.0f) * sp8 + (3.0f - 2.0f * sp18) * temp_f18 + sp18 * sp10);
            store_float(rdram, S32(D_800AB27C) + var_a0 * 0x10, 0, sp18 * temp_f8 - sp18 * spC);
            sp10 += sp14;
            ++var_a0;
        } while (var_a0 < 5);
    }
}

extern "C" void func_8000440C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_s1 = 0;
    store_float(rdram, frame.local(0x20), 0, load_float(rdram, D_8009A180));
    int32_t var_s0 = 0;
    if (MEM_W(8, arg1) > 0) {
        do {
            frame.call(func_8001A3E8, S32(frame.local(0x28)), arg1 + var_s0 * 8 + 0x14, arg0 + 0x44);
            store_float(rdram, frame.local(0x24), 0, frame.call_float(func_8001A5CC, S32(frame.local(0x28))));
            if (load_float(rdram, frame.local(0x24)) < load_float(rdram, frame.local(0x20))) {
                store_float(rdram, frame.local(0x20), 0, load_float(rdram, frame.local(0x24)));
                var_s1 = var_s0;
            }
            ++var_s0;
        } while (var_s0 < MEM_W(8, arg1));
    }
    ctx->r2 = var_s1;
}

extern "C" void func_800044D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x38);
    store_float(rdram, S32(frame.local(0x2C)), 0, load_float(rdram, arg2) - load_float(rdram, arg1));
    store_float(rdram, S32(frame.local(0x2C)), 4, load_float(rdram, arg2, 4) - load_float(rdram, arg1, 4));
    store_float(rdram, S32(frame.local(0x24)), 0, load_float(rdram, S32(frame.local(0x2C)), 4));
    store_float(rdram, S32(frame.local(0x24)), 4, -load_float(rdram, S32(frame.local(0x2C))));
    frame.call(func_8001A520, S32(frame.local(0x24)));
    store_float(rdram, S32(frame.local(0x1C)), 0, load_float(rdram, arg1) - load_float(rdram, arg0));
    store_float(rdram, S32(frame.local(0x1C)), 4, load_float(rdram, arg1, 4) - load_float(rdram, arg0, 4));
    if (frame.call_float(func_8001A480, S32(frame.local(0x1C)), S32(frame.local(0x24))) < 0.0f) {
        const float result1 = frame.call_float(func_8001A480, S32(frame.local(0x1C)), S32(frame.local(0x24)));
        store_float(rdram, frame.local(0x34), 0, -result1);
    } else {
        store_float(rdram, frame.local(0x34), 0, frame.call_float(func_8001A480, S32(frame.local(0x1C)), S32(frame.local(0x24))));
    }
}

extern "C" void func_800045F4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0x48, arg0) = arg2;
    if (MEM_W(0x48, arg0) == 0) {
        return;
    }
    frame.call(func_8001A320, arg0 + 0x28, arg1 + 0x44);
    if (arg3 < MEM_W(8, MEM_W(0x48, arg0)) - 3) {
        frame.call(func_8001A320, arg0 + 0x30, MEM_W(0x48, arg0) + arg3 * 8 + 0x1C);
        frame.call(func_8001A320, arg0 + 0x38, MEM_W(0x48, arg0) + arg3 * 8 + 0x24);
        frame.call(func_8001A320, arg0 + 0x40, MEM_W(0x48, arg0) + arg3 * 8 + 0x2C);
        MEM_W(0x4c, arg0) = 3;
    } else if (MEM_W(8, MEM_W(0x48, arg0)) == arg3 + 3) {
        frame.call(func_8001A320, arg0 + 0x30, MEM_W(0x48, arg0) + arg3 * 8 + 0x1C);
        frame.call(func_8001A320, arg0 + 0x38, MEM_W(0x48, arg0) + arg3 * 8 + 0x24);
        MEM_W(0x48, arg0) = MEM_W(0, MEM_W(0x48, arg0));
        frame.call(func_8001A320, arg0 + 0x40, MEM_W(0x48, arg0) + 0x14);
        MEM_W(0x4c, arg0) = 0;
    } else if (MEM_W(8, MEM_W(0x48, arg0)) == arg3 + 2) {
        frame.call(func_8001A320, arg0 + 0x30, MEM_W(0x48, arg0) + arg3 * 8 + 0x1C);
        MEM_W(0x48, arg0) = MEM_W(0, MEM_W(0x48, arg0));
        frame.call(func_8001A320, arg0 + 0x38, MEM_W(0x48, arg0) + 0x14);
        frame.call(func_8001A320, arg0 + 0x40, MEM_W(0x48, arg0) + 0x1C);
        MEM_W(0x4c, arg0) = 1;
    } else if (MEM_W(8, MEM_W(0x48, arg0)) == arg3 + 1) {
        MEM_W(0x48, arg0) = MEM_W(0, MEM_W(0x48, arg0));
        frame.call(func_8001A320, arg0 + 0x30, MEM_W(0x48, arg0) + 0x14);
        frame.call(func_8001A320, arg0 + 0x38, MEM_W(0x48, arg0) + 0x1C);
        frame.call(func_8001A320, arg0 + 0x40, MEM_W(0x48, arg0) + 0x24);
        MEM_W(0x4c, arg0) = 2;
    }
    frame.call(func_80004894, arg0);
    store_float(rdram, arg0, 0x50, load_float(rdram, MEM_W(0x48, arg0), 0xc) * load_float(rdram, D_8009A184));
}

extern "C" void func_80004894(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_a1 = 0;
    if (0 < 5) {
        do {
            store_float(rdram, arg0 + var_a1 * 8, 0, load_float(rdram, arg0, 0x40) * load_float(rdram, var_a1 * 0x10 + S32(D_800AB270), 0xc) + (load_float(rdram, var_a1 * 0x10 + S32(D_800AB270)) * load_float(rdram, arg0, 0x28) + load_float(rdram, var_a1 * 0x10 + S32(D_800AB270), 4) * load_float(rdram, arg0, 0x30) + load_float(rdram, var_a1 * 0x10 + S32(D_800AB270), 8) * load_float(rdram, arg0, 0x38)));
            store_float(rdram, arg0 + var_a1 * 8, 4, load_float(rdram, arg0, 0x44) * load_float(rdram, var_a1 * 0x10 + S32(D_800AB270), 0xc) + (load_float(rdram, var_a1 * 0x10 + S32(D_800AB270)) * load_float(rdram, arg0, 0x2c) + load_float(rdram, var_a1 * 0x10 + S32(D_800AB270), 4) * load_float(rdram, arg0, 0x34) + load_float(rdram, var_a1 * 0x10 + S32(D_800AB270), 8) * load_float(rdram, arg0, 0x3c)));
            ++var_a1;
        } while (var_a1 < 5);
    }
}

extern "C" void func_800049A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    uint8_t sp1F = 0;
    if (MEM_W(0x48, arg0) == 0) {
        ctx->r2 = 0;
        return;
    }
    ++MEM_W(0x4c, arg0);
    if (MEM_W(0x4c, arg0) == MEM_W(8, MEM_W(0x48, arg0))) {
        MEM_W(0x48, arg0) = MEM_W(0, MEM_W(0x48, arg0));
        MEM_W(0x4c, arg0) = 0;
        store_float(rdram, arg0, 0x50, load_float(rdram, MEM_W(0x48, arg0), 0xc) * load_float(rdram, D_8009A188));
        sp1F = 1;
    }
    frame.call(func_8001A320, arg0 + 0x28, arg0 + 0x30);
    frame.call(func_8001A320, arg0 + 0x30, arg0 + 0x38);
    frame.call(func_8001A320, arg0 + 0x38, arg0 + 0x40);
    frame.call(func_8001A320, arg0 + 0x40, MEM_W(0x48, arg0) + MEM_W(0x4c, arg0) * 8 + 0x14);
    frame.call(func_80004894, arg0);
    ctx->r2 = sp1F;
}

extern "C" void func_80004AAC(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const float arg1 = ctx->f14.fl;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    float var_f16 = 0, var_f16_2 = 0;
    float sp4 = 0.0f;
    if (arg1 - arg0 < 0.0f) {
        var_f16 = -(arg1 - arg0);
    } else {
        var_f16 = arg1 - arg0;
    }
    if (var_f16 < arg2) {
        sp4 = arg1;
    } else {
        if (arg1 - arg0 < 0.0f) {
            var_f16_2 = -1.0f;
        } else {
            var_f16_2 = 1.0f;
        }
        sp4 = var_f16_2 * arg2 + arg0;
    }
}

extern "C" void func_80004B68(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const Frame frame(rdram, ctx, 0x30);
    const int32_t sp2C = arg0 + 0xBA4;
    frame.call(func_80016780, sp2C, 0);
    store_float(rdram, sp2C, 0x36c, 0.0f);
    store_float(rdram, sp2C, 0x228, arg2);
    store_float(rdram, sp2C, 0x218, 0.0f);
    store_float(rdram, sp2C, 0x214, load_float(rdram, sp2C, 0x218));
    if (arg1 == 1 || arg1 == 3) {
        float sp28 = frame.call_float(func_80017530, (load_float(rdram, sp2C, 0x3c) + load_float(rdram, sp2C, 0x38)) * 0.5f, sp2C, MEM_W(0x240, sp2C), load_float(rdram, arg0, 0xb08));
        if (arg1 == 3) {
            sp28 = -sp28;
            if (MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4) >= 0x11) {
                const int32_t temp_t3 = MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4);
                if (temp_t3 == 0x21 || temp_t3 == 0x22) {
                    sp28 *= load_float(rdram, D_8009A18C);
                } else {
                    sp28 *= 0.5f;
                }
            }
        } else if (arg1 == 1) {
            if (load_float(rdram, arg0, 0xa28) > 50.0f) {
                const int32_t temp_t9 = MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4);
                if (temp_t9 == 0x21 || temp_t9 == 0x22) {
                    if (load_float(rdram, arg0, 0x3a4) < load_float(rdram, D_8009A190)) {
                        if (MEM_HU(0, D_8007DD10) & 0x1F) {
                            sp28 *= 0.5f;
                        } else {
                            sp28 = 0.0f;
                        }
                    } else if (load_float(rdram, arg0, 0x3a4) < load_float(rdram, D_8009A194)) {
                        if (MEM_HU(0, D_8007DD10) & 0x1F) {
                            sp28 *= load_float(rdram, D_8009A198);
                        } else {
                            sp28 = 0.0f;
                        }
                    }
                } else if (load_float(rdram, arg0, 0x3a4) < load_float(rdram, D_8009A19C)) {
                    if (MEM_HU(0, D_8007DD10) & 0x1F) {
                        sp28 *= 0.5f;
                    } else {
                        sp28 = 0.0f;
                    }
                }
            }
        } else if (MEM_W(0xad4, arg0) == 3 && MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4) >= 0x11) {
            const int32_t temp_t8 = MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4);
            if (temp_t8 == 0x21 || temp_t8 == 0x22) {
                if (MEM_HU(0, D_8007DD10) & 0x1F) {
                    sp28 *= 0.5f;
                } else {
                    sp28 = 0.0f;
                }
            } else {
                sp28 *= 0.5f;
            }
        }
        const float temp_f20 = sp28 * 0.5f + 100.0f;
        store_float(rdram, sp2C, 0x220, temp_f20);
        store_float(rdram, sp2C, 0x21c, temp_f20);
    } else {
        store_float(rdram, sp2C, 0x220, 0.0f);
        store_float(rdram, sp2C, 0x21c, load_float(rdram, sp2C, 0x220));
    }
    if (arg1 == 2) {
        store_float(rdram, sp2C, 0x204, 1000.0f);
        store_float(rdram, sp2C, 0x208, 1000.0f);
        store_float(rdram, sp2C, 0x20c, load_float(rdram, D_8009A1A0));
        store_float(rdram, sp2C, 0x210, load_float(rdram, D_8009A1A4));
    } else {
        store_float(rdram, sp2C, 0x204, 20.0f);
        store_float(rdram, sp2C, 0x208, 20.0f);
        store_float(rdram, sp2C, 0x20c, 100.0f);
        store_float(rdram, sp2C, 0x210, 100.0f);
    }
}

extern "C" void func_80004FF8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    MEM_H(0, D_8007DD10) = 0;
    MEM_H(0, D_8007DD14) = 0;
    int32_t var_s0 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            MEM_W(0, S32(D_800BB2BC) + var_s0 * 0x18A0) = var_s0;
            ++var_s0;
        } while (var_s0 < MEM_W(0, D_80080D90));
    }
    frame.call(func_80002060, D_800AB2C0, MEM_W(0, D_800923F4) * 0x1B0 * 4 + MEM_W(0, D_800923F8) * 0x48 * 4 + 0xAA2B0, 0xB29B0, 0x120);
    if (MEM_W(0, D_800923E4) == 4) {
        frame.call(func_80019EC4, S32(D_800AB2C0) + 0x48, S32(D_800AB2C0) + 0x24, 0x48);
    }
}

extern "C" void func_80005114(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(0xad0, arg0) = 1;
    MEM_W(0xad4, arg0) = 0;
    MEM_W(0xae4, arg0) = 0;
    MEM_H(0xb12, arg0) = 0;
    MEM_B(0xb10, arg0) = 0;
    MEM_B(0xb11, arg0) = 0;
    const int32_t temp_t4 = MEM_W(0xacc, arg0);
    if (temp_t4 == 0 || temp_t4 == 3 || temp_t4 == 4 || temp_t4 == 7) {
        MEM_W(0, frame.local(0x28)) = 2;
    } else {
        const int32_t temp_t7 = MEM_W(0xacc, arg0);
        if (temp_t7 == 2 || temp_t7 == 6) {
            MEM_W(0, frame.local(0x28)) = 0;
        } else {
            MEM_W(0, frame.local(0x28)) = 1;
        }
    }
    MEM_W(0, frame.local(0x18)) = MEM_W(0x78, MEM_W(0, D_800821B0) + MEM_W(0, frame.local(0x28)) * 0x18);
    MEM_W(0xadc, arg0) = MEM_W(0, frame.local(0x28));
    MEM_W(0, frame.local(0x2C)) = 0;
    frame.call(func_8001A3E8, S32(frame.local(0x1C)), MEM_W(0, frame.local(0x18)) + MEM_W(0, frame.local(0x2C)) * 8 + 0x14, arg0 + 0x44);
    store_float(rdram, frame.local(0x24), 0, frame.call_float(func_8001A5CC, S32(frame.local(0x1C))));
    if (load_float(rdram, frame.local(0x24)) > 1600.0f) {
        MEM_W(0, frame.local(0x18)) = MEM_W(4, MEM_W(0, frame.local(0x18)));
        MEM_W(0, frame.local(0x2C)) = MEM_W(8, MEM_W(0, frame.local(0x18))) - 1;
    }
    frame.call(func_800045F4, arg0 + 0xB14, arg0, MEM_W(0, frame.local(0x18)), MEM_W(0, frame.local(0x2C)));
    MEM_W(0, frame.local(0x2C)) = frame.call(func_8000440C, arg0, MEM_W(0, frame.local(0x18)));
    store_float(rdram, arg0, 0xaf8, frame.call_float(func_80007448, arg0, MEM_W(0, frame.local(0x18)), MEM_W(0, frame.local(0x2C))));
    if (load_float(rdram, arg0, 0xaf8) < 0.0f) {
        MEM_W(0xad8, arg0) = 1;
    } else if (load_float(rdram, arg0, 0xaf8) > 0.0f) {
        MEM_W(0xad8, arg0) = -1;
    } else {
        MEM_W(0xad8, arg0) = 0;
    }
    store_float(rdram, arg0, 0xaf4, 0.0f);
    store_float(rdram, arg0, 0xaf0, load_float(rdram, arg0, 0xaf4));
    MEM_W(0xae0, arg0) = 1;
    store_float(rdram, arg0, 0xaec, 0.0f);
    store_float(rdram, arg0, 0xae8, 0.0f);
    store_float(rdram, arg0, 0xb04, 1.0f);
    store_float(rdram, arg0, 0xb08, 1.0f);
    store_float(rdram, arg0, 0xb0c, load_float(rdram, S32(D_8007DD18) + MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4) * 4) * load_float(rdram, arg0, 0xb64));
    frame.call(func_8001A320, arg0 + 0xAFC, arg0 + 0x44);
}

extern "C" void func_800053B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x90);
    float temp_f8 = 0, var_f20 = 0, var_f20_2 = 0, var_f20_3 = 0, var_f20_4 = 0, var_f20_5 = 0;
    int32_t var_s0 = 0, var_s1 = 0;
    MEM_W(0, frame.local(0x84)) = MEM_W(0xacc, arg0);
    store_float(rdram, frame.local(0x7C), 0, load_float(rdram, D_8009A1A8));
    frame.call(func_8001A524, S32(frame.local(0x74)), arg0 + 0x14);
    var_s0 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            if (var_s0 * 0x18A0 + S32(D_800BA7F0) != arg0 && load_float(rdram, var_s0 * 0x18A0 + S32(D_800BA7F0), 0x3a4) + load_float(rdram, D_8009A1AC) < load_float(rdram, arg0, 0x3a4)) {
                if (load_float(rdram, var_s0 * 0x18A0 + S32(D_800BA7F0), 0x4c) - load_float(rdram, arg0, 0x4c) < 0.0f) {
                    var_f20 = -(load_float(rdram, var_s0 * 0x18A0 + S32(D_800BA7F0), 0x4c) - load_float(rdram, arg0, 0x4c));
                } else {
                    var_f20 = load_float(rdram, S32(D_800BA83C) + var_s0 * 0x18A0) - load_float(rdram, arg0, 0x4c);
                }
                if (var_f20 < 3.0f) {
                    frame.call(func_8001A3E8, S32(frame.local(0x64)), var_s0 * 0x18A0 + 0x44 + S32(D_800BA7F0), arg0 + 0x44);
                    frame.call(func_8001A520, S32(frame.local(0x64)));
                    frame.call(func_8001A524, S32(frame.local(0x74)), arg0 + 0x14);
                    if (frame.call_float(func_8001A480, S32(frame.local(0x74)), S32(frame.local(0x64))) > 0.5f) {
                        frame.call(func_8001A3E8, S32(frame.local(0x6C)), var_s0 * 0x18A0 + 0x44 + S32(D_800BA7F0), arg0 + 0x44);
                        store_float(rdram, frame.local(0x80), 0, frame.call_float(func_8001A5CC, S32(frame.local(0x6C))));
                        if (load_float(rdram, frame.local(0x80)) < load_float(rdram, frame.local(0x7C))) {
                            store_float(rdram, frame.local(0x7C), 0, load_float(rdram, frame.local(0x80)));
                            MEM_W(0, frame.local(0x84)) = MEM_W(0, S32(D_800BB2BC) + var_s0 * 0x18A0);
                        }
                    }
                }
            }
            ++var_s0;
        } while (var_s0 < MEM_W(0, D_80080D90));
    }
    if (MEM_W(0xacc, arg0) != MEM_W(0, frame.local(0x84))) {
        frame.call(func_8001A3E8, S32(frame.local(0x64)), MEM_W(0, frame.local(0x84)) * 0x18A0 + 0x44 + S32(D_800BA7F0), arg0 + 0x44);
        frame.call(func_8001A5F0, S32(frame.local(0x50)), arg0 + 0x3A8);
        frame.call(func_8001A520, S32(frame.local(0x50)));
        store_float(rdram, frame.local(0x60), 0, frame.call_float(func_8001A480, S32(frame.local(0x50)), S32(frame.local(0x64))));
        frame.call(func_8001A524, S32(frame.local(0x48)), MEM_W(0, frame.local(0x84)) * 0x18A0 + 0x14 + S32(D_800BA7F0));
        store_float(rdram, frame.local(0x58), 0, frame.call_float(func_8001A480, S32(frame.local(0x74)), S32(frame.local(0x48))));
        if (load_float(rdram, frame.local(0x58)) < 0.0f) {
            var_f20_2 = -load_float(rdram, frame.local(0x58));
        } else {
            var_f20_2 = load_float(rdram, frame.local(0x58));
        }
        store_float(rdram, frame.local(0x5C), 0, 4.5f - var_f20_2 * 1.5f);
        if (S32(frame.call(func_80005DE4, S32(frame.local(0x50)), S32(frame.local(0x64)))) != 0) {
            store_float(rdram, frame.local(0x44), 0, load_float(rdram, arg0, 0x3a4) - load_float(rdram, S32(D_800BAB94) + MEM_W(0, frame.local(0x84)) * 0x18A0));
            if (load_float(rdram, frame.local(0x44)) < 0.0f) {
                if (load_float(rdram, frame.local(0x60)) > 0.0f) {
                    store_float(rdram, arg0, 0xaec, 1.0f);
                } else {
                    store_float(rdram, arg0, 0xaec, -1.0f);
                }
                ctx->r2 = 0;
                return;
            }
        }
        if (load_float(rdram, frame.local(0x60)) < 0.0f) {
            var_f20_3 = -load_float(rdram, frame.local(0x60));
        } else {
            var_f20_3 = load_float(rdram, frame.local(0x60));
        }
        if (var_f20_3 < load_float(rdram, frame.local(0x5C))) {
            frame.call(func_8001A524, S32(frame.local(0x3C)), S32(frame.local(0x64)));
            store_float(rdram, frame.local(0x38), 0, frame.call_float(wdc_length2, S32(frame.local(0x64))));
            if (MEM_W(0, frame.local(0x84)) < MEM_W(0, D_80092360) && load_float(rdram, frame.local(0x38)) < 13.0f) {
                if (load_float(rdram, frame.local(0x60)) < 0.0f) {
                    var_f20_4 = -load_float(rdram, frame.local(0x60));
                } else {
                    var_f20_4 = load_float(rdram, frame.local(0x60));
                }
                if (var_f20_4 < 3.0f) {
                    if (S32(frame.call(func_80005DE4, S32(frame.local(0x50)), S32(frame.local(0x64)))) != 0) {
                        if (load_float(rdram, frame.local(0x60)) > 0.0f) {
                            store_float(rdram, arg0, 0xaec, 1.0f);
                        } else {
                            store_float(rdram, arg0, 0xaec, -1.0f);
                        }
                    } else {
                        store_float(rdram, arg0, 0xaec, 0.0f);
                    }
                    if (load_float(rdram, frame.local(0x38)) > 9.0f) {
                        ctx->r2 = 0;
                        return;
                    }
                    ctx->r2 = 2;
                    return;
                }
                goto block_40;
            }
block_40:;
            if (load_float(rdram, frame.local(0x38)) < 11.5f) {
                goto block_49;
            }
            temp_f8 = load_float(rdram, arg0, 0x3a4) - load_float(rdram, S32(D_800BAB94) + MEM_W(0, frame.local(0x84)) * 0x18A0);
            if (temp_f8 < 0.0f) {
                store_float(rdram, frame.local(0x30), 0, -temp_f8);
            } else {
                store_float(rdram, frame.local(0x30), 0, load_float(rdram, arg0, 0x3a4) - load_float(rdram, S32(D_800BAB94) + MEM_W(0, frame.local(0x84)) * 0x18A0));
            }
            if (load_float(rdram, frame.local(0x30)) < load_float(rdram, D_8009A1B0)) {
                var_f20_5 = load_float(rdram, D_8009A1B4);
            } else {
                var_f20_5 = load_float(rdram, frame.local(0x30));
            }
            store_float(rdram, frame.local(0x34), 0, load_float(rdram, frame.local(0x38)) / var_f20_5);
            if (load_float(rdram, frame.local(0x34)) < 2.5f) {
block_49:;
                if (load_float(rdram, frame.local(0x60)) > 0.0f) {
                    MEM_W(0xad8, arg0) = 1;
                    store_float(rdram, S32(frame.local(0x50)), 0, -load_float(rdram, S32(frame.local(0x50))));
                    store_float(rdram, S32(frame.local(0x50)), 4, -load_float(rdram, S32(frame.local(0x50)), 4));
                } else {
                    MEM_W(0xad8, arg0) = -1;
                }
                var_s1 = 0;
                if (MEM_W(0, D_80080D90) > 0) {
loop_53:;
                    if (MEM_W(0xacc, var_s1 * 0x18A0 + S32(D_800BA7F0)) != MEM_W(0, frame.local(0x84)) && var_s1 * 0x18A0 + S32(D_800BA7F0) != arg0) {
                        frame.call(func_8001A3E8, S32(frame.local(0x64)), var_s1 * 0x18A0 + 0x44 + S32(D_800BA7F0), arg0 + 0x44);
                        if (S32(frame.call(func_80005DE4, S32(frame.local(0x50)), S32(frame.local(0x64)))) != 0) {
                            store_float(rdram, S32(frame.local(0x50)), 0, -load_float(rdram, S32(frame.local(0x50))));
                            store_float(rdram, S32(frame.local(0x50)), 4, -load_float(rdram, S32(frame.local(0x50)), 4));
                            if (MEM_W(0xad8, arg0) == 1) {
                                MEM_W(0xad8, arg0) = -1;
                            } else {
                                MEM_W(0xad8, arg0) = 1;
                            }
                            if (S32(frame.call(func_80005DE4, S32(frame.local(0x50)), S32(frame.local(0x64)))) != 0) {
                                MEM_W(0xad8, arg0) = 0;
                                if (MEM_W(0, frame.local(0x84)) < MEM_W(0, D_80092360)) {
                                    ctx->r2 = 2;
                                    return;
                                }
                                ctx->r2 = 0;
                                return;
                            }
                            goto block_63;
                        }
                    }
block_63:;
                    ++var_s1;
                    if (var_s1 >= MEM_W(0, D_80080D90)) {
                        goto block_64;
                    }
                    goto loop_53;
                }
block_64:;
                ctx->r2 = 4;
                return;
            }
            goto block_65;
        }
        goto block_65;
    }
block_65:;
    MEM_W(0xad8, arg0) = 0;
    ctx->r2 = 5;
}

extern "C" void func_80005CA8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_s0 = 0;
    frame.call(func_8001A524, S32(frame.local(0x2C)), arg0 + 0x24);
    if (load_float(rdram, arg0, 0xaf8) < 0.0f) {
        store_float(rdram, S32(frame.local(0x2C)), 0, -load_float(rdram, S32(frame.local(0x2C))));
        store_float(rdram, S32(frame.local(0x2C)), 4, -load_float(rdram, S32(frame.local(0x2C)), 4));
    }
    var_s0 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
loop_3:;
        if (var_s0 * 0x18A0 + S32(D_800BA7F0) != arg0) {
            frame.call(func_8001A3E8, S32(frame.local(0x24)), var_s0 * 0x18A0 + 0x44 + S32(D_800BA7F0), arg0 + 0x44);
            if (S32(frame.call(func_80005DE4, S32(frame.local(0x2C)), S32(frame.local(0x24)))) != 0) {
                ctx->r2 = 0;
                return;
            }
        }
        ++var_s0;
        if (var_s0 >= MEM_W(0, D_80080D90)) {
            goto block_7;
        }
        goto loop_3;
    }
block_7:;
    ctx->r2 = 1;
}

extern "C" void func_80005DE4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x38);
    float var_f20 = 0;
    store_float(rdram, frame.local(0x30), 0, frame.call_float(wdc_length2, arg1));
    frame.call(func_8001A524, S32(frame.local(0x24)), arg1);
    store_float(rdram, frame.local(0x34), 0, frame.call_float(func_8001A480, arg0, S32(frame.local(0x24))));
    if (load_float(rdram, frame.local(0x30)) < 11.0f && load_float(rdram, D_8009A1B8) < load_float(rdram, frame.local(0x34))) {
        if (load_float(rdram, frame.local(0x34)) < load_float(rdram, D_8009A1BC)) {
            var_f20 = load_float(rdram, D_8009A1C0);
        } else {
            var_f20 = load_float(rdram, frame.local(0x34));
        }
        store_float(rdram, frame.local(0x2C), 0, 3.5f / var_f20);
        if (load_float(rdram, frame.local(0x30)) < load_float(rdram, frame.local(0x2C))) {
            ctx->r2 = 1;
            return;
        }
        goto block_7;
    }
block_7:;
    ctx->r2 = 0;
}

extern "C" void func_80005EDC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x98);
    float temp_f10 = 0, temp_f16 = 0, temp_f4 = 0, temp_f4_2 = 0, temp_f6 = 0, temp_f8 = 0, temp_f8_2 = 0, var_f20 = 0, var_f20_10 = 0, var_f20_11 = 0, var_f20_2 = 0, var_f20_3 = 0, var_f20_4 = 0, var_f20_5 = 0, var_f20_6 = 0, var_f20_7 = 0, var_f20_8 = 0, var_f20_9 = 0, var_f8 = 0;
    int32_t temp_at = 0, temp_t0 = 0, temp_t2 = 0, temp_t5 = 0, temp_t5_2 = 0, temp_t6 = 0, temp_t6_3 = 0, temp_t7 = 0, temp_t7_2 = 0, temp_t9 = 0, temp_t9_2 = 0, temp_t3 = 0, temp_t6_2 = 0;
    store_float(rdram, frame.local(0x70), 0, 0.0f);
    store_float(rdram, frame.local(0x6C), 0, 0.0f);
    store_float(rdram, frame.local(0x68), 0, 0.0f);
    store_float(rdram, frame.local(0x60), 0, load_float(rdram, arg0, 0xb0c));
    MEM_W(0, frame.local(0x5C)) = 0;
    if (MEM_W(0xac8, arg0) == 0 || MEM_W(0, D_80092CC8) != 0) {
        return;
    }
    if (MEM_W(0, D_80092360) == 2) {
        if (MEM_W(0xa24, S32(D_800BA7F0)) < MEM_W(0x22c4, S32(D_800BA7F0))) {
            MEM_W(0, frame.local(0x5C)) = 0;
        } else {
            MEM_W(0, frame.local(0x5C)) = 1;
        }
    }
    store_float(rdram, frame.local(0x64), 0, load_float(rdram, arg0, 0xa28) - load_float(rdram, S32(D_800BB218) + MEM_W(0, frame.local(0x5C)) * 0x18A0));
    frame.call(func_8001A524, arg0 + 0xAF0, arg0 + 0x3B4);
    if (((MEM_HU(0, D_8007DD10) + MEM_W(0xacc, arg0)) & 0x7F) == 0x7F) {
        frame.call(func_8001A3E8, S32(frame.local(0x50)), arg0 + 0x44, arg0 + 0xAFC);
        store_float(rdram, frame.local(0x70), 0, frame.call_float(func_8001A5CC, S32(frame.local(0x50))));
        if (load_float(rdram, frame.local(0x70)) < 4.0f) {
            MEM_H(0xb12, arg0) = 0U;
            if (MEM_W(0xad4, arg0) == 2) {
                MEM_W(0xad4, arg0) = 3;
            } else {
                MEM_W(0xad4, arg0) = 2;
            }
        }
        frame.call(func_8001A320, arg0 + 0xAFC, arg0 + 0x44);
    }
    temp_t6 = arg0 + MEM_W(0xae0, arg0) * 8;
    frame.call(func_8001A3E8, S32(frame.local(0x48)), temp_t6 + 0xB14, temp_t6 + 0xB0C);
    frame.call(func_8001A520, S32(frame.local(0x48)));
    store_float(rdram, S32(frame.local(0x40)), 0, load_float(rdram, S32(frame.local(0x48)), 4));
    store_float(rdram, S32(frame.local(0x40)), 4, -load_float(rdram, S32(frame.local(0x48))));
    temp_t2 = MEM_W(0xad4, arg0);
    if (temp_t2 == 0 || temp_t2 == 1) {
        MEM_B(0, frame.local(0x5B)) = frame.call(func_800053B8, arg0);
        if (MEM_BU(0, frame.local(0x5B)) == 4) {
            MEM_W(0xad4, arg0) = 1;
            if (MEM_W(0xad8, arg0) == -1) {
                if (load_float(rdram, arg0, 0xaf8) > -4.5f) {
                    store_float(rdram, arg0, 0xaf8, load_float(rdram, arg0, 0xaf8) - load_float(rdram, D_8009A1C4));
                }
            } else if (MEM_W(0xad8, arg0) == 1 && load_float(rdram, arg0, 0xaf8) < 4.5f) {
                store_float(rdram, arg0, 0xaf8, load_float(rdram, arg0, 0xaf8) + load_float(rdram, D_8009A1C8));
            }
        } else {
            temp_f16 = load_float(rdram, arg0, 0xaf8);
            if (temp_f16 < 0.0f) {
                var_f20 = -temp_f16;
            } else {
                var_f20 = load_float(rdram, arg0, 0xaf8);
            }
            if (load_float(rdram, D_8009A1CC) < var_f20 && ((MEM_HU(0, D_8007DD10) + MEM_W(0xacc, arg0)) & 1) == 1 && S32(frame.call(func_80005CA8, arg0)) != 0) {
                if (load_float(rdram, arg0, 0xaf8) < 0.0f) {
                    store_float(rdram, arg0, 0xaf8, load_float(rdram, arg0, 0xaf8) + load_float(rdram, D_8009A1D0));
                    if (load_float(rdram, arg0, 0xaf8) >= 0.0f) {
                        store_float(rdram, arg0, 0xaf8, 0.0f);
                        MEM_W(0xad8, arg0) = 0;
                        MEM_W(0xad4, arg0) = 0;
                    }
                } else if (load_float(rdram, arg0, 0xaf8) > 0.0f) {
                    store_float(rdram, arg0, 0xaf8, load_float(rdram, arg0, 0xaf8) - load_float(rdram, D_8009A1D4));
                    if (load_float(rdram, arg0, 0xaf8) <= 0.0f) {
                        store_float(rdram, arg0, 0xaf8, 0.0f);
                        MEM_W(0xad8, arg0) = 0;
                        MEM_W(0xad4, arg0) = 0;
                    }
                }
            }
        }
    } else {
        store_float(rdram, arg0, 0xaf8, 0.0f);
        MEM_W(0xad8, arg0) = 0;
    }
    store_float(rdram, S32(frame.local(0x38)), 0, load_float(rdram, arg0 + MEM_W(0xae0, arg0) * 8, 0xb14) + load_float(rdram, S32(frame.local(0x40))) * load_float(rdram, arg0, 0xaf8) - load_float(rdram, arg0, 0x44));
    store_float(rdram, S32(frame.local(0x38)), 4, load_float(rdram, arg0 + MEM_W(0xae0, arg0) * 8, 0xb18) + load_float(rdram, S32(frame.local(0x40)), 4) * load_float(rdram, arg0, 0xaf8) - load_float(rdram, arg0, 0x48));
    store_float(rdram, frame.local(0x70), 0, frame.call_float(func_8001A480, S32(frame.local(0x38)), S32(frame.local(0x48))));
    frame.call(func_8001A524, S32(frame.local(0x8C)), S32(frame.local(0x38)));
    store_float(rdram, S32(frame.local(0x8C)), 8, 0.0f);
    frame.call(func_8001A524, S32(frame.local(0x80)), arg0 + 0x14);
    store_float(rdram, S32(frame.local(0x80)), 8, 0.0f);
    frame.call(func_8001A174, S32(frame.local(0x74)), S32(frame.local(0x80)), S32(frame.local(0x8C)));
    store_float(rdram, frame.local(0x6C), 0, frame.call_float(func_8001A480, S32(frame.local(0x8C)), S32(frame.local(0x80))));
    if (MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4) >= 0x11) {
        temp_f6 = load_float(rdram, arg0, 0x3a4) * load_float(rdram, D_8009A1D8);
        if (temp_f6 < load_float(rdram, D_8009A1DC)) {
            var_f20_2 = temp_f6;
        } else {
            var_f20_2 = load_float(rdram, D_8009A1E0);
        }
        var_f8 = var_f20_2 * load_float(rdram, S32(frame.local(0x74)), 8);
    } else {
        temp_f4 = load_float(rdram, arg0, 0x3a4) * load_float(rdram, D_8009A1E4);
        if (temp_f4 < 1.75f) {
            var_f20_3 = temp_f4;
        } else {
            var_f20_3 = 1.75f;
        }
        var_f8 = var_f20_3 * load_float(rdram, S32(frame.local(0x74)), 8);
    }
    store_float(rdram, frame.local(0x68), 0, var_f8);
    temp_t9 = MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4);
    if (temp_t9 == 0x21 || temp_t9 == 0x22) {
        if (load_float(rdram, frame.local(0x68)) < 0.0f) {
            var_f20_4 = -load_float(rdram, frame.local(0x68));
        } else {
            var_f20_4 = load_float(rdram, frame.local(0x68));
        }
        if (load_float(rdram, D_8009A1E8) < var_f20_4) {
            store_float(rdram, frame.local(0x68), 0, load_float(rdram, frame.local(0x68)) * load_float(rdram, D_8009A1EC));
        }
    }
    if ((load_float(rdram, frame.local(0x68)) < load_float(rdram, D_8009A1F0) && load_float(rdram, arg0, 0xbd0) < load_float(rdram, D_8009A1F4)) || load_float(rdram, D_8009A1F8) < load_float(rdram, frame.local(0x68)) && load_float(rdram, D_8009A1FC) < load_float(rdram, arg0, 0xbd0)) {
        if (load_float(rdram, frame.local(0x68)) < 0.0f) {
            var_f20_5 = -load_float(rdram, frame.local(0x68));
        } else {
            var_f20_5 = load_float(rdram, frame.local(0x68));
        }
        if (load_float(rdram, D_8009A200) < var_f20_5) {
            store_float(rdram, frame.local(0x68), 0, load_float(rdram, frame.local(0x68)) * load_float(rdram, D_8009A204));
        }
    }
    if (load_float(rdram, frame.local(0x68)) > 0.5f) {
        store_float(rdram, frame.local(0x68), 0, 0.5f);
    } else if (load_float(rdram, frame.local(0x68)) < -0.5f) {
        store_float(rdram, frame.local(0x68), 0, -0.5f);
    }
    temp_t7 = MEM_W(0xad4, arg0);
    if (temp_t7 == 0 || temp_t7 == 1) {
        frame.call(func_800301F0, arg0, 0);
        frame.call(func_800302B4, arg0, 0);
        if (load_float(rdram, frame.local(0x6C)) < load_float(rdram, D_8009A208)) {
            MEM_H(0xb12, arg0) = 0U;
            store_float(rdram, arg0, 0xae8, load_float(rdram, frame.local(0x68)));
            MEM_W(0xad4, arg0) = 2;
            frame.call(func_800301F0, arg0, 1);
        }
    }
    if (MEM_W(0xae4, arg0) < 0x6E) {
        if (load_float(rdram, frame.local(0x68)) < 0.0f) {
            var_f20_6 = -load_float(rdram, frame.local(0x68));
        } else {
            var_f20_6 = load_float(rdram, frame.local(0x68));
        }
        if (load_float(rdram, D_8009A20C) < var_f20_6) {
            store_float(rdram, frame.local(0x68), 0, load_float(rdram, frame.local(0x68)) * (float(MEM_W(0xae4, arg0)) / 110.0f));
        }
    }
    store_float(rdram, arg0, 0xaec, load_float(rdram, frame.local(0x68)));
    if (MEM_W(0, D_8007DF88) == 0) {
        MEM_B(0, frame.local(0x37)) = 0;
        switch (MEM_W(0, D_800923E4)) {
        case 2:
        case 3:
        case 4:
        case 18:
        case 19:
            if (MEM_W(0, S32(D_800AB2C4) + MEM_W(0xacc, arg0) * 0x24) >= MEM_W(0xae4, arg0)) {
                store_float(rdram, arg0, 0xb04, load_float(rdram, S32(D_800AB2C0) + MEM_W(0xacc, arg0) * 0x24));
            } else {
                store_float(rdram, arg0, 0xb04, load_float(rdram, S32(D_800AB2C8) + MEM_W(0xacc, arg0) * 0x24));
            }
            if (MEM_HU(0, D_8007DD14) >= 0x97 && load_float(rdram, frame.local(0x64)) > 200.0f) {
                store_float(rdram, arg0, 0xb04, load_float(rdram, arg0, 0xb04) * load_float(rdram, D_8009A258));
                MEM_B(0, frame.local(0x37)) = 1;
            }
            MEM_B(0xb11, arg0) = MEM_BU(0, frame.local(0x37));
            store_float(rdram, frame.local(0x60), 0, load_float(rdram, frame.local(0x60)) * load_float(rdram, arg0, 0xb04));
            if (MEM_W(0, S32(D_800AB2D0) + MEM_W(0xacc, arg0) * 0x24) >= MEM_W(0xae4, arg0)) {
                store_float(rdram, arg0, 0xb08, load_float(rdram, S32(D_800AB2CC) + MEM_W(0xacc, arg0) * 0x24));
            } else {
                temp_t7_2 = MEM_W(0xae4, arg0);
                temp_t6_2 = MEM_W(0xacc, arg0) * 0x24 + S32(D_800AB2C0);
                temp_t5 = MEM_W(0x10, temp_t6_2);
                if (temp_t5 < temp_t7_2 && MEM_W(0x18, temp_t6_2) + temp_t5 >= temp_t7_2) {
                    store_float(rdram, arg0, 0xb08, load_float(rdram, S32(D_800AB2D4) + MEM_W(0xacc, arg0) * 0x24));
                } else {
                    store_float(rdram, arg0, 0xb08, load_float(rdram, S32(D_800AB2DC) + MEM_W(0xacc, arg0) * 0x24));
                }
            }
            if (MEM_BU(0, frame.local(0x37)) != 0) {
                store_float(rdram, arg0, 0xb08, load_float(rdram, arg0, 0xb08) * load_float(rdram, D_8009A25C));
            }
            break;
        default:
            store_float(rdram, arg0, 0xb04, 1.0f);
            store_float(rdram, arg0, 0xb08, 1.0f);
            break;
        }
    }
    if (load_float(rdram, frame.local(0x60)) < load_float(rdram, D_8009A260)) {
        store_float(rdram, frame.local(0x60), 0, load_float(rdram, D_8009A264));
    }
    if (MEM_W(0, D_8007DF88) == 0 && (temp_t9_2 = MEM_W(0xad4, arg0), temp_t9_2 != 2) && temp_t9_2 != 3) {
        if (MEM_W(0xae4, arg0) >= 0x385 && load_float(rdram, S32(D_800AB2E0) + MEM_W(0xacc, arg0) * 0x24) > 0.0f) {
            temp_t3 = MEM_W(0, frame.local(0x5C)) * 0x18A0 + S32(D_800BA7F0);
            if (MEM_W(0xac8, temp_t3) == 0 && MEM_W(0xa24, temp_t3) < MEM_W(0xa24, arg0)) {
                if (load_float(rdram, frame.local(0x64)) < -60.0f) {
                    store_float(rdram, arg0, 0xb04, 1.0f);
                    store_float(rdram, frame.local(0x60), 0, load_float(rdram, arg0, 0xb0c));
                    switch (MEM_W(0, D_800923E4)) {
                    case 2:
                    case 3:
                    case 4:
                    case 18:
                    case 19:
                        temp_f8 = load_float(rdram, arg0, 0xb08);
                        if (load_float(rdram, S32(D_800AB2E0) + MEM_W(0xacc, arg0) * 0x24) < temp_f8) {
                            store_float(rdram, arg0, 0xb08, temp_f8);
                        } else {
                            store_float(rdram, arg0, 0xb08, load_float(rdram, S32(D_800AB2E0) + MEM_W(0xacc, arg0) * 0x24));
                        }
                        break;
                    default:
                        break;
                    }
                    MEM_B(0xb10, arg0) = 1;
                } else {
                    MEM_B(0xb10, arg0) = 0;
                }
            } else {
                MEM_B(0xb10, arg0) = 0;
            }
        } else {
            MEM_B(0xb10, arg0) = 0;
        }
    } else if (MEM_W(0, D_8007DF88) != 0) {
        store_float(rdram, arg0, 0xb04, 1.0f);
        store_float(rdram, arg0, 0xb08, 1.0f);
        MEM_B(0xb10, arg0) = 0;
    }
    temp_t5_2 = MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4);
    if (temp_t5_2 == 0x21 || temp_t5_2 == 0x22) {
        if (MEM_W(0, D_800923D0) == 9) {
            if (load_float(rdram, arg0, 0xb64) < load_float(rdram, D_8009A2B0)) {
                store_float(rdram, frame.local(0x60), 0, load_float(rdram, arg0, 0xb64) * load_float(rdram, D_8009A2B4));
            }
        } else if (load_float(rdram, arg0, 0xb64) < load_float(rdram, D_8009A2B8)) {
            store_float(rdram, frame.local(0x60), 0, load_float(rdram, arg0, 0xb64));
        }
    }
    if (load_float(rdram, frame.local(0x60)) + 2.0f < load_float(rdram, arg0, 0x3a4) || MEM_BU(0, frame.local(0x5B)) == 2) {
        MEM_W(0xad0, arg0) = 2;
        frame.call(func_800301F0, arg0, 1);
        frame.call(func_800302B4, arg0, 0);
    } else if (!(load_float(rdram, frame.local(0x60)) + load_float(rdram, D_8009A2BC) < load_float(rdram, arg0, 0x3a4))) {
        temp_f8_2 = load_float(rdram, arg0, 0xaf4);
        if (temp_f8_2 < 0.0f) {
            var_f20_7 = -temp_f8_2;
        } else {
            var_f20_7 = load_float(rdram, arg0, 0xaf4);
        }
        if (load_float(rdram, D_8009A2C0) < var_f20_7 || MEM_BU(0, frame.local(0x5B)) == 0) {
            goto block_140;
        }
        MEM_W(0xad0, arg0) = 1;
        frame.call(func_800301F0, arg0, 0);
        frame.call(func_800302B4, arg0, 0);
    } else {
block_140:;
        MEM_W(0xad0, arg0) = 0;
        frame.call(func_800301F0, arg0, 0);
        frame.call(func_800302B4, arg0, 0);
    }
    if (MEM_W(0, D_800923E4) == 7) {
        if (load_float(rdram, frame.local(0x70)) < 0.0f) {
            var_f20_8 = -load_float(rdram, frame.local(0x70));
        } else {
            var_f20_8 = load_float(rdram, frame.local(0x70));
        }
        if (var_f20_8 > 40.0f && load_float(rdram, arg0, 0xa2c) < 0.0f) {
            frame.call(func_8006F63C, D_8009A170);
            MEM_W(0xae0, arg0) -= 1;
            if (MEM_W(0xae0, arg0) == 0) {
                MEM_B(0, frame.local(0x36)) = 0;
                if (MEM_W(0xb5c, arg0) != 0) {
                    MEM_W(0xb60, arg0) -= 1;
                    if (MEM_W(0xb60, arg0) < 0) {
                        MEM_W(0xb5c, arg0) = MEM_W(4, MEM_W(0xb5c, arg0));
                        MEM_W(0xb60, arg0) = MEM_W(8, MEM_W(0xb5c, arg0)) - 1;
                        store_float(rdram, arg0, 0xb64, load_float(rdram, MEM_W(0xb5c, arg0), 0xc) * load_float(rdram, D_8009A2C4));
                        MEM_B(0, frame.local(0x36)) = 1;
                    }
                    frame.call(func_8001A320, arg0 + 0xB54, arg0 + 0xB4C);
                    frame.call(func_8001A320, arg0 + 0xB4C, arg0 + 0xB44);
                    frame.call(func_8001A320, arg0 + 0xB44, arg0 + 0xB3C);
                    MEM_W(0, frame.local(0x30)) = MEM_W(0xb5c, arg0);
                    MEM_W(0, frame.local(0x2C)) = MEM_W(0xb60, arg0);
                    MEM_W(0, frame.local(0x28)) = 0;
                    if (MEM_W(0, frame.local(0x28)) < 3) {
                        do {
                            MEM_W(0, frame.local(0x2C)) -= 1;
                            if (MEM_W(0, frame.local(0x2C)) < 0) {
                                MEM_W(0, frame.local(0x30)) = MEM_W(4, MEM_W(0, frame.local(0x30)));
                                MEM_W(0, frame.local(0x2C)) = MEM_W(8, MEM_W(0, frame.local(0x30))) - 1;
                            }
                            temp_t0 = MEM_W(0, frame.local(0x28)) + 1;
                            temp_at = temp_t0 < 3;
                            MEM_W(0, frame.local(0x28)) = temp_t0;
                        } while (temp_at != 0);
                    }
                    frame.call(func_8001A320, arg0 + 0xB3C, MEM_W(0, frame.local(0x30)) + MEM_W(0, frame.local(0x2C)) * 8 + 0x14);
                    frame.call(func_80004894, arg0 + 0xB14);
                }
                if (MEM_BU(0, frame.local(0x36)) != 0) {
                    store_float(rdram, arg0, 0xb0c, load_float(rdram, S32(D_8007DD18) + MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4) * 4) * load_float(rdram, arg0, 0xb64));
                }
                MEM_W(0xae0, arg0) = 4;
            }
        }
    }
    if (load_float(rdram, frame.local(0x70)) < 0.0f) {
        var_f20_9 = -load_float(rdram, frame.local(0x70));
    } else {
        var_f20_9 = load_float(rdram, frame.local(0x70));
    }
    if (var_f20_9 < 4.5f + load_float(rdram, arg0, 0x3a4) * load_float(rdram, D_8009A2C8) || frame.call_float(func_8001A480, S32(frame.local(0x48)), S32(frame.local(0x8C))) < 0.0f) {
        ++MEM_W(0xae0, arg0);
        if (MEM_W(0xae0, arg0) >= 5) {
            MEM_B(0, frame.local(0x27)) = frame.call(func_800049A8, arg0 + 0xB14);
            if (MEM_BU(0, frame.local(0x27)) != 0) {
                store_float(rdram, arg0, 0xb0c, load_float(rdram, S32(D_8007DD18) + MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4) * 4) * load_float(rdram, arg0, 0xb64));
            }
            MEM_W(0xae0, arg0) = 1;
        }
    }
    if (MEM_W(0xad4, arg0) == 2) {
        frame.call(func_800301F0, arg0, 0);
        frame.call(func_800302B4, arg0, 1);
        temp_f10 = load_float(rdram, arg0, 0xaf4);
        if (temp_f10 < 0.0f) {
            var_f20_10 = -temp_f10;
        } else {
            var_f20_10 = load_float(rdram, arg0, 0xaf4);
        }
        if (var_f20_10 < load_float(rdram, D_8009A2CC)) {
            MEM_W(0xad0, arg0) = 3;
        } else {
            MEM_W(0xad0, arg0) = 0;
        }
        if (load_float(rdram, frame.local(0x68)) < 0.0f) {
            store_float(rdram, frame.local(0x68), 0, 0.5f);
        } else {
            store_float(rdram, frame.local(0x68), 0, -0.5f);
        }
        if (load_float(rdram, frame.local(0x6C)) > 0.25f || MEM_HU(0xb12, arg0) >= 0x79) {
            MEM_H(0xb12, arg0) = 0U;
            MEM_W(0xad4, arg0) = 3;
            frame.call(func_800302B4, arg0, 0);
            frame.call(func_800301F0, arg0, 1);
        }
        ++MEM_H(0xb12, arg0);
    } else if (MEM_W(0xad4, arg0) == 3) {
        frame.call(func_800301F0, arg0, 0);
        frame.call(func_800302B4, arg0, 0);
        temp_f4_2 = load_float(rdram, arg0, 0xaf4);
        if (temp_f4_2 < 0.0f) {
            var_f20_11 = -temp_f4_2;
        } else {
            var_f20_11 = load_float(rdram, arg0, 0xaf4);
        }
        if (var_f20_11 < load_float(rdram, D_8009A2D0)) {
            MEM_W(0xad0, arg0) = 1;
        } else {
            MEM_W(0xad0, arg0) = 0;
        }
        temp_t6_3 = MEM_W(0, S32(D_80092368) + MEM_W(0xacc, arg0) * 4);
        if (temp_t6_3 == 0x21 || temp_t6_3 == 0x22) {
            if (load_float(rdram, frame.local(0x68)) < 0.0f) {
                store_float(rdram, frame.local(0x68), 0, load_float(rdram, D_8009A2D4));
            } else {
                store_float(rdram, frame.local(0x68), 0, load_float(rdram, D_8009A2D8));
            }
        } else if (load_float(rdram, frame.local(0x68)) < 0.0f) {
            store_float(rdram, frame.local(0x68), 0, load_float(rdram, D_8009A2DC));
        } else {
            store_float(rdram, frame.local(0x68), 0, load_float(rdram, D_8009A2E0));
        }
        if (load_float(rdram, frame.local(0x6C)) > 0.5f) {
            MEM_W(0xad4, arg0) = 0;
        } else if (MEM_HU(0xb12, arg0) >= 0x79) {
            MEM_H(0xb12, arg0) = 0U;
            MEM_W(0xad4, arg0) = 2;
        }
        ++MEM_H(0xb12, arg0);
    }
    frame.call(func_80004B68, arg0, MEM_W(0xad0, arg0), load_float(rdram, frame.local(0x68)));
    if (MEM_W(0xae4, arg0) < 0x7FFFFFFE) {
        ++MEM_W(0xae4, arg0);
    }
}

extern "C" void func_80007448(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x48);
    frame.call(func_8001A320, S32(frame.local(0x2C)), arg1 + arg2 * 8 + 0x14);
    if (arg2 + 1 >= MEM_W(8, arg1)) {
        frame.call(func_8001A320, S32(frame.local(0x24)), MEM_W(0, arg1) + 0x14);
    } else {
        frame.call(func_8001A320, S32(frame.local(0x24)), arg1 + arg2 * 8 + 0x1C);
    }
    frame.call(func_8001A3E8, S32(frame.local(0x3C)), S32(frame.local(0x24)), S32(frame.local(0x2C)));
    frame.call(func_8001A520, S32(frame.local(0x3C)));
    store_float(rdram, S32(frame.local(0x34)), 0, load_float(rdram, S32(frame.local(0x3C)), 4));
    store_float(rdram, S32(frame.local(0x34)), 4, -load_float(rdram, S32(frame.local(0x3C))));
    frame.call(func_8001A3E8, S32(frame.local(0x1C)), arg0 + 0x44, S32(frame.local(0x24)));
    const float temp_f0 = frame.call_float(func_8001A480, S32(frame.local(0x1C)), S32(frame.local(0x34)));
    store_float(rdram, frame.local(0x44), 0, temp_f0);
    ctx->f0.fl = temp_f0;
}

extern "C" void func_80007550(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    if (MEM_W(0, D_80092CC8) == 0) {
        const int32_t temp_v0 = arg0 + MEM_W(0xa18, arg0) * 4;
        store_float(rdram, temp_v0, 0xa44, load_float(rdram, temp_v0, 0xa44) + load_float(rdram, S32(D_800B7400), 0x1f0));
        store_float(rdram, arg0, 0xac0, load_float(rdram, arg0, 0xac0) + load_float(rdram, S32(D_800B7400), 0x1f0));
    }
}

extern "C" void func_8000759C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = MEM_W(0x40, arg0);
    int32_t var_s1 = arg0 + var_s0 * 4;
    if (var_s0 < MEM_W(0, D_80080D90)) {
        do {
            frame.call(func_80007550, MEM_W(0, var_s1));
            ++var_s0;
            var_s1 += 4;
        } while (var_s0 < MEM_W(0, D_80080D90));
    }
}

extern "C" void func_80007608(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_a1 = arg0 + 0x84;
    const int32_t temp_a2 = arg0 + 0x44;
    if (MEM_W(0, D_8007DDF4) != MEM_W(0xa18, arg0)) {
        const int32_t sp20 = temp_a2;
        const int32_t sp24 = temp_a1;
        if (S32(frame.call(func_80007FAC, MEM_W(0xa3c, arg0), temp_a1, temp_a2)) != 0) {
            frame.call(func_8006F63C, D_8009A2F0, temp_a1, temp_a2);
            const int32_t temp_v0 = MEM_W(0xa3c, arg0);
            MEM_W(0xa38, arg0) = temp_v0;
            MEM_W(0xa3c, arg0) = MEM_W(0, temp_v0);
            if (MEM_W(0xa40, arg0) == temp_v0) {
                frame.call(func_8006F63C, D_8009A304);
                MEM_W(0xa40, arg0) = MEM_W(0xa3c, arg0);
                if (MEM_W(0x20, MEM_W(0xa38, arg0)) & 1) {
                    frame.call(func_8006F63C, D_8009A320);
                    ++MEM_W(0xa18, arg0);
                }
                const int32_t temp_v0_2 = MEM_W(0xa18, arg0);
                MEM_W(0xa20, arg0) = temp_v0_2;
                if (MEM_W(0, D_8007DDF4) == temp_v0_2) {
                }
            } else if (MEM_W(0x20, temp_v0) & 1) {
                MEM_W(0xa20, arg0) = MEM_W(0xa18, arg0);
            }
        } else if (S32(frame.call(func_80007FAC, MEM_W(0xa38, arg0), temp_a1, temp_a2)) != 0) {
            const int32_t temp_v0_3 = MEM_W(0xa38, arg0);
            if (MEM_W(0x20, temp_v0_3) & 1) {
                MEM_W(0xa20, arg0) = MEM_W(0xa18, arg0) - 1;
            } else if (MEM_W(0xa40, arg0) == temp_v0_3) {
                MEM_W(0xa20, arg0) = MEM_W(0xa18, arg0);
            }
            frame.call(func_8006F63C, D_8009A338);
            const int32_t temp_v0_4 = MEM_W(0xa38, arg0);
            MEM_W(0xa3c, arg0) = temp_v0_4;
            MEM_W(0xa38, arg0) = MEM_W(4, temp_v0_4);
        }
    }
}

extern "C" void func_80007764(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_t7 = MEM_W(0xdc, MEM_W(0, D_800821B0));
    MEM_W(0xa3c, arg0) = temp_t7;
    MEM_W(0xa38, arg0) = MEM_W(4, temp_t7);
    MEM_W(0xa18, arg0) = 0;
    MEM_W(0xa1c, arg0) = 0;
    MEM_W(0xa20, arg0) = -1;
    store_float(rdram, arg0, 0xa44, 0.0f);
    store_float(rdram, arg0, 0xac0, 0.0f);
    store_float(rdram, arg0, 0xabc, 0.0f);
    MEM_W(0xa40, arg0) = MEM_W(0, temp_t7);
}

extern "C" void func_800077AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    float var_f14_2 = 0;
    if (MEM_W(0x3c4, arg0) != 0) {
        frame.call(func_8001A3E8, S32(frame.local(0x30)), arg0 + 0x44, D_8007DE00);
        store_float(rdram, frame.local(0x2C), 0, load_float(rdram, arg0, 0xa28));
        const float result1 = frame.call_float(func_8001A5CC, S32(frame.local(0x30)));
        if (result1 < load_float(rdram, D_8007DE10)) {
            const float temp_f0 = frame.call_float(func_8001A480, S32(frame.local(0x30)), D_8007DE08);
            float var_f14 = temp_f0;
            if (MEM_W(0xa3c, arg0) == MEM_W(0xa40, arg0) && temp_f0 < 0.0f) {
                var_f14 = temp_f0 + load_float(rdram, MEM_W(0, D_800821B0), 0x60);
            }
            var_f14_2 = var_f14 + float(MEM_W(0xa18, arg0)) * load_float(rdram, MEM_W(0, D_800821B0), 0x60);
        } else {
            const int32_t temp_v0 = MEM_W(0x3c4, arg0);
            var_f14_2 = load_float(rdram, arg0, 0x3cc) + load_float(rdram, temp_v0 + MEM_W(0x3c8, arg0) * 0x18, 0x38) + load_float(rdram, temp_v0, 0x10) + float(MEM_W(0xa20, arg0)) * load_float(rdram, MEM_W(0, D_800821B0), 0x60);
        }
        const float temp_f0_2 = var_f14_2 - load_float(rdram, frame.local(0x2C));
        store_float(rdram, arg0, 0xa2c, temp_f0_2);
        const float temp_f12 = load_float(rdram, MEM_W(0, D_800821B0), 0x60);
        const float temp_f16 = temp_f12 * 0.5f;
        if (temp_f16 < temp_f0_2) {
            float var_f0 = load_float(rdram, arg0, 0xa2c);
            do {
                store_float(rdram, arg0, 0xa2c, var_f0 - temp_f12);
                var_f0 = load_float(rdram, arg0, 0xa2c);
            } while (temp_f16 < var_f0);
        }
        float var_f0_2 = load_float(rdram, arg0, 0xa2c);
        const float temp_f2 = -temp_f16;
        if (var_f0_2 < temp_f2) {
            do {
                store_float(rdram, arg0, 0xa2c, var_f0_2 + temp_f12);
                var_f0_2 = load_float(rdram, arg0, 0xa2c);
            } while (var_f0_2 < temp_f2);
        }
        store_float(rdram, arg0, 0xa28, var_f14_2);
        store_float(rdram, arg0, 0xa30, var_f14_2 - load_float(rdram, D_800BB218));
        float var_f0_3 = load_float(rdram, arg0, 0xa30);
        if (var_f0_3 < temp_f2) {
            do {
                store_float(rdram, arg0, 0xa30, var_f0_3 + temp_f12);
                var_f0_3 = load_float(rdram, arg0, 0xa30);
            } while (var_f0_3 < temp_f2);
        }
        const float temp_f2_2 = -temp_f2;
        if (temp_f2_2 < var_f0_3) {
            do {
                store_float(rdram, arg0, 0xa30, var_f0_3 - temp_f12);
                var_f0_3 = load_float(rdram, arg0, 0xa30);
            } while (temp_f2_2 < var_f0_3);
        }
    }
}

extern "C" void func_800079D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_a1 = 0, temp_v0 = 0, var_a0 = 0, var_a0_2 = 0, var_v1 = 0;
    var_a1 = arg1;
    var_v1 = arg0 + var_a1 * 4;
    temp_v0 = MEM_W(0x20, var_v1);
    if (var_a1 > 0) {
        var_a0 = MEM_W(0x1c, var_v1);
        if (load_float(rdram, var_a0, 0xa30) < load_float(rdram, temp_v0, 0xa30)) {
loop_2:;
            MEM_W(0x20, var_v1) = var_a0;
            MEM_W(0xa34, var_a0) = var_a1;
            var_a1 -= 1;
            var_v1 -= 4;
            if (var_a1 > 0) {
                var_a0 = MEM_W(0x1c, var_v1);
                if (load_float(rdram, var_a0, 0xa30) < load_float(rdram, temp_v0, 0xa30)) {
                    goto loop_2;
                }
            }
        }
    }
    if (var_a1 < MEM_W(0, D_80080D90) - 1) {
        var_a0_2 = MEM_W(0x24, var_v1);
        if (load_float(rdram, temp_v0, 0xa30) < load_float(rdram, var_a0_2, 0xa30)) {
loop_6:;
            MEM_W(0x20, var_v1) = var_a0_2;
            MEM_W(0xa34, var_a0_2) = var_a1;
            ++var_a1;
            var_v1 += 4;
            if (var_a1 < MEM_W(0, D_80080D90) - 1) {
                var_a0_2 = MEM_W(0x24, var_v1);
                if (load_float(rdram, temp_v0, 0xa30) < load_float(rdram, var_a0_2, 0xa30)) {
                    goto loop_6;
                }
            }
        }
    }
    MEM_W(0x20, var_v1) = temp_v0;
    MEM_W(0xa34, temp_v0) = var_a1;
}

extern "C" void func_80007AB8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_v0 = 0, var_a1 = 0, var_a2 = 0, temp_v1 = 0, var_v0 = 0, var_v0_2 = 0;
    var_a1 = arg1;
    temp_v0 = MEM_W(0x40, arg0);
    var_a2 = arg0 + var_a1 * 4;
    if (var_a1 >= temp_v0) {
        temp_v1 = MEM_W(0, var_a2);
        if (temp_v0 < var_a1) {
            var_v0 = MEM_W(-4, var_a2);
            if (load_float(rdram, var_v0, 0xa28) < load_float(rdram, temp_v1, 0xa28)) {
loop_3:;
                MEM_W(0, var_a2) = var_v0;
                MEM_W(0xa24, var_v0) = var_a1;
                var_a1 -= 1;
                var_a2 -= 4;
                if (MEM_W(0x40, arg0) < var_a1) {
                    var_v0 = MEM_W(-4, var_a2);
                    if (load_float(rdram, var_v0, 0xa28) < load_float(rdram, temp_v1, 0xa28)) {
                        goto loop_3;
                    }
                }
            }
        }
        if (var_a1 < MEM_W(0, D_80080D90) - 1) {
            var_v0_2 = MEM_W(4, var_a2);
            if (load_float(rdram, temp_v1, 0xa28) < load_float(rdram, var_v0_2, 0xa28)) {
loop_7:;
                MEM_W(0, var_a2) = var_v0_2;
                MEM_W(0xa24, var_v0_2) = var_a1;
                ++var_a1;
                var_a2 += 4;
                if (var_a1 < MEM_W(0, D_80080D90) - 1) {
                    var_v0_2 = MEM_W(4, var_a2);
                    if (load_float(rdram, temp_v1, 0xa28) < load_float(rdram, var_v0_2, 0xa28)) {
                        goto loop_7;
                    }
                }
            }
        }
        MEM_W(0, var_a2) = temp_v1;
        MEM_W(0xa24, temp_v1) = var_a1;
    }
}

extern "C" void func_80007BB8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800079D4, D_8007DDB0, MEM_W(0xa34, arg0));
    frame.call(func_80007AB8, D_8007DDB0, MEM_W(0xa24, arg0));
}

extern "C" void func_80007BFC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    float var_f0 = 0;
    int32_t var_a3_2 = 0;
    const int32_t temp_v0 = MEM_W(0xa1c, arg0);
    int32_t var_a3 = MEM_W(0xa18, arg0);
    if (temp_v0 != var_a3) {
        const float temp_f2 = load_float(rdram, arg0, 0xabc);
        if (temp_f2 == 0.0f || (var_f0 = load_float(rdram, arg0 + temp_v0 * 4, 0xa44), var_f0 < temp_f2)) {
            frame.call(func_8006F63C, D_8009A34C);
            var_a3 = MEM_W(0xa18, arg0);
            const int32_t temp_v0_2 = arg0 + MEM_W(0xa1c, arg0) * 4;
            store_float(rdram, arg0, 0xabc, load_float(rdram, temp_v0_2, 0xa44));
            var_f0 = load_float(rdram, temp_v0_2, 0xa44);
        }
        if (MEM_W(0x48, S32(D_8007DDB0)) == 0) {
            frame.call(func_8006F63C, D_8009A358, (arg0 - S32(D_800BA7F0)) / 6304, var_a3, var_a3, high_word(double(var_f0)), low_word(double(var_f0)), high_word(double(load_float(rdram, arg0, 0xac0))), low_word(double(load_float(rdram, arg0, 0xac0))));
            var_a3_2 = MEM_W(0xa18, arg0);
            if (var_a3_2 >= MEM_W(0x44, S32(D_8007DDB0))) {
                var_a3_2 = MEM_W(0x44, S32(D_8007DDB0)) - 1;
                MEM_W(0xa18, arg0) = var_a3_2;
                MEM_W(0xa20, arg0) = var_a3_2;
                int32_t var_v1 = 0;
                if (var_a3_2 > 0) {
                    int32_t var_v0 = arg0;
                    do {
                        const float temp_f18 = load_float(rdram, var_v0, 0xa48);
                        ++var_v1;
                        var_v0 += 4;
                        store_float(rdram, var_v0, 0xa40, temp_f18);
                        var_a3_2 = MEM_W(0xa18, arg0);
                    } while (var_v1 < var_a3_2);
                }
            }
        } else {
            if (MEM_W(0x44, S32(D_8007DDB0)) == var_a3) {
                const int32_t temp_lo = (arg0 - S32(D_800BA7F0)) / 6304;
                const int32_t sp34 = temp_lo;
                frame.call(func_8006F63C, D_8009A384, temp_lo, MEM_W(0xa24, arg0) + 1, var_a3, high_word(double(var_f0)), low_word(double(var_f0)), high_word(double(load_float(rdram, arg0, 0xac0))), low_word(double(load_float(rdram, arg0, 0xac0))));
                ++MEM_W(0x40, S32(D_8007DDB0));
                if (MEM_W(0xac8, arg0) == 0) {
                    MEM_W(0x78, S32(D_8007DFA8)) &= ~(1 << temp_lo);
                    MEM_W(0xac8, arg0) = 1;
                    MEM_B(0x189c, arg0) &= 0xFFFE;
                    frame.call(func_80005114, arg0);
                }
            } else {
                frame.call(func_8006F63C, D_8009A3C8, (arg0 - S32(D_800BA7F0)) / 6304, var_a3 + 1, var_a3, high_word(double(var_f0)), low_word(double(var_f0)), high_word(double(load_float(rdram, arg0, 0xac0))), low_word(double(load_float(rdram, arg0, 0xac0))));
            }
            var_a3_2 = MEM_W(0xa18, arg0);
        }
        MEM_W(0xa1c, arg0) = var_a3_2;
        store_float(rdram, arg0 + var_a3_2 * 4, 0xa44, 0.0f);
    }
}

extern "C" void func_80007E34(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    const int32_t temp_v1 = MEM_W(0xdc, MEM_W(0, D_800821B0));
    int32_t var_v0 = temp_v1;
    do {
        if (MEM_W(0x20, var_v0) & 1) {
            MEM_W(0x4c, arg0) = var_v0;
        }
        MEM_H(0x2a, var_v0) = -1;
        var_v0 = MEM_W(0, var_v0);
    } while (var_v0 != temp_v1);
    const int32_t temp_s0 = MEM_W(0x4c, arg0);
    frame.call(func_8001A4C0, arg0 + 0x50, temp_s0 + 8, temp_s0 + 0x14);
    const int32_t temp_s0_2 = MEM_W(0x4c, arg0);
    const int32_t temp_s1 = arg0 + 0x58;
    frame.call(func_8001A3E8, temp_s1, temp_s0_2 + 0x14, temp_s0_2 + 8);
    store_float(rdram, arg0, 0x60, frame.call_float(func_8001A5CC, temp_s1));
    frame.call(func_8001A608, temp_s1, temp_s1);
    frame.call(func_8001A520, temp_s1);
    MEM_W(0x40, arg0) = 0;
    if (arg1 != 0) {
        MEM_W(0x44, arg0) = arg1;
        MEM_W(0x48, arg0) = 1;
    } else {
        MEM_W(0x44, arg0) = 3;
        MEM_W(0x48, arg0) = 0;
    }
    const int32_t temp_s3 = MEM_W(0, D_80080D90);
    int32_t var_s0 = S32(D_800BA7F0);
    const int32_t temp_at = temp_s3 > 0;
    MEM_W(0, D_80080D90) = 0;
    if (temp_at != 0) {
        do {
            frame.call(func_800077AC, var_s0);
            store_float(rdram, var_s0, 0xa2c, 0.0f);
            MEM_W(0xa24, var_s0) = MEM_W(0, D_80080D90);
            MEM_W(0, arg0 + MEM_W(0, D_80080D90) * 4) = var_s0;
            MEM_W(0xa34, var_s0) = MEM_W(0, D_80080D90);
            MEM_W(0x20, arg0 + MEM_W(0, D_80080D90) * 4) = var_s0;
            ++MEM_W(0, D_80080D90);
            frame.call(func_80007BB8, var_s0);
            var_s0 += 0x18A0;
        } while (MEM_W(0, D_80080D90) < temp_s3);
    }
}

extern "C" void func_80007FAC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    ctx->r2 = frame.call(func_80014AA8, arg0 + 8, arg0 + 0x14, arg1, arg2);
}

extern "C" void func_80007FE4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(MEM_W(0xa24, arg0) < MEM_W(0, D_8007DDF0));
}
