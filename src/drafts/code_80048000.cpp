#include "drafts.h"

extern "C" void func_8004815C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t sp2C = 0, sp28 = 0, temp_t2 = 0, temp_t3 = 0;
    if (MEM_W(0, D_800923E4) == 0x11 || MEM_W(0, D_800923E4) == 0x12 || MEM_W(0, D_800923E4) == 0x13) {
        return;
    }
    if (MEM_W(0, D_80092CB0) != 0) {
        sp2C = 0;
        if (sp2C < MEM_W(0, D_80080D94)) {
            do {
                sp28 = sp2C * 0x7C + S32(D_800B7400);
                frame.call(func_8000351C, sp2C * 0x7C + S32(D_800B7400));
                if (S32(frame.call(func_80003658, sp28, 0x10)) != 0) {
                    frame.call(func_8004C560);
                }
                if (S32(frame.call(func_80003658, sp28, 0x20)) != 0 && MEM_W(0, D_800923E8) != 0 && MEM_W(0, D_80092CB0) == 8) {
                    MEM_W(0, D_80092CB0) = 0;
                }
                if (S32(frame.call(func_80003658, sp28, 2)) != 0) {
                    switch (MEM_W(0, D_80092CB0)) {
                    case 3:
                    case 4:
                    case 5:
                        break;
                    case 8:
                        frame.call(func_8006F63C, D_8009D85C, MEM_W(0, D_800DF3E8));
                        frame.call(func_80050FC4, MEM_W(0, D_800DF3E8) * 0x38 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
                        ++MEM_W(0, D_800DF3E8);
                        if (MEM_W(0, D_800DF3E8) >= 2) {
                            MEM_W(0, D_800DF3E8) -= 2;
                        }
                        frame.call(func_80050FC4, MEM_W(0, D_800DF3E8) * 0x38 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
                        break;
                    }
                }
                if (S32(frame.call(func_80003658, sp28, 8)) != 0) {
                    switch (MEM_W(0, D_80092CB0)) {
                    case 3:
                    case 4:
                    case 5:
                        break;
                    case 8:
                        frame.call(func_8006F63C, D_8009D874, MEM_W(0, D_800DF3E8));
                        frame.call(func_80050FC4, MEM_W(0, D_800DF3E8) * 0x38 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
                        MEM_W(0, D_800DF3E8) -= 1;
                        if (MEM_W(0, D_800DF3E8) < 0) {
                            MEM_W(0, D_800DF3E8) += 2;
                        }
                        frame.call(func_80050FC4, MEM_W(0, D_800DF3E8) * 0x38 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
                        break;
                    }
                }
                temp_t3 = MEM_W(0, D_80080D94);
                temp_t2 = sp2C + 1;
                sp2C = temp_t2;
            } while (temp_t2 < temp_t3);
        }
        frame.call(func_80048D88);
    }
}

extern "C" void func_800484DC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, D_80092C68) = 0;
    MEM_B(0, D_80092C70) = 1;
    MEM_W(0, D_80092C74) = arg0;
}

extern "C" void func_80048508(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, temp_a0_4 = 0;
    if (MEM_W(0, D_80092CB0) != 0 || MEM_W(0, D_800923E4) == 0xF || MEM_W(0, D_800923E4) == 0x10 || MEM_W(0, D_800923E4) == 0xA) {
        if (MEM_BU(0, D_80092C70) != 0) {
            if (MEM_W(0, D_80092C68) >= 4) {
                MEM_W(0, D_800927A4) = 0;
            } else {
                MEM_W(0, D_800927A4) = MEM_W(0, D_800927A4) >> 1;
            }
            if (MEM_W(0, D_80092C68) >= 9) {
                MEM_B(0, D_80092C70) = 0;
                if (MEM_W(0, D_80099970) != 0) {
                    MEM_B(0, D_80092C6C) = 1;
                    frame.call(func_800441D8, MEM_W(0, D_80092C74));
                    frame.call(func_8006F63C, D_8009D88C, MEM_W(0, D_80092C74));
                } else if (MEM_W(0, D_80092C74) == 0xB) {
                    frame.call(func_80021850);
                    MEM_B(0, D_80092C6C) = 1;
                    frame.call(func_800441D8, MEM_W(0, D_80092C74));
                    frame.call(func_8006F63C, D_8009D8A0, MEM_W(0, D_80092C74));
                } else {
                    frame.call(func_800217CC);
                }
            }
            ++MEM_W(0, D_80092C68);
        }
        if (MEM_BU(0, D_80092C6C) != 0 && S32(frame.call(func_80044264)) != 0) {
            MEM_W(0, D_800927A4) = MEM_W(0, D_80099970) * 7;
            MEM_B(0, D_80092C6C) = 0;
            MEM_W(0, D_80092C64) = 0;
            if (MEM_W(0, D_80092C74) == 0xB && MEM_W(0, D_80099970) == 0) {
                MEM_W(0, D_800927A4) = 0x23;
            }
        }
        if (MEM_BU(0, D_80092C70) == 0 && MEM_BU(0, D_80092C6C) == 0) {
            switch (MEM_W(0, D_80092C74)) {
            case 12:
                ++MEM_W(0, D_80092C64);
                if (MEM_W(0, D_80092C64) >= 0x3A4) {
                    temp_a0 = S32(D_80092ED0) + MEM_W(0, D_80092EE4) * 4;
                    ++MEM_W(0, D_80092EE4);
                    frame.call(func_800484DC, MEM_W(0, temp_a0));
                    MEM_W(0, D_80092EE4) = MEM_W(0, D_80092EE4) % 5;
                }
                break;
            case 13:
                ++MEM_W(0, D_80092C64);
                if (MEM_W(0, D_80092C64) >= 0x3FD) {
                    temp_a0_2 = S32(D_80092ED0) + MEM_W(0, D_80092EE4) * 4;
                    ++MEM_W(0, D_80092EE4);
                    frame.call(func_800484DC, MEM_W(0, temp_a0_2));
                    MEM_W(0, D_80092EE4) = MEM_W(0, D_80092EE4) % 5;
                }
                break;
            case 14:
                ++MEM_W(0, D_80092C64);
                if (MEM_W(0, D_80092C64) >= 0x3DF) {
                    temp_a0_3 = S32(D_80092ED0) + MEM_W(0, D_80092EE4) * 4;
                    ++MEM_W(0, D_80092EE4);
                    frame.call(func_800484DC, MEM_W(0, temp_a0_3));
                    MEM_W(0, D_80092EE4) = MEM_W(0, D_80092EE4) % 5;
                }
                break;
            case 18:
                ++MEM_W(0, D_80092C64);
                if (MEM_W(0, D_80092C64) >= 0x47) {
                    temp_a0_4 = S32(D_80092ED0) + MEM_W(0, D_80092EE4) * 4;
                    ++MEM_W(0, D_80092EE4);
                    frame.call(func_800484DC, MEM_W(0, temp_a0_4));
                    MEM_W(0, D_80092EE4) = MEM_W(0, D_80092EE4) % 5;
                }
                break;
            }
        }
    }
    if (MEM_W(0, D_8007E0AC) != 0) {
        if ((MEM_W(0, D_800923E4) == 0xB || MEM_W(0, D_800923E4) == 0xF || MEM_W(0, D_800923E4) == 0x10) && ((((++MEM_W(0, D_800DF3F0), MEM_W(0, D_800DF3F0)), MEM_BU(0, D_80092C78) != 0) && MEM_W(0, D_800DF3F0) >= 0xF1) || MEM_BU(0, D_80092C78) == 0 && MEM_W(0, D_800DF3F0) >= 0x79)) {
            MEM_B(0, D_80092C78) = MEM_BU(0, D_80092C78) == 0;
            MEM_W(0, D_800DF3F0) = 0;
            if (MEM_BU(0, D_80092C78) != 0) {
                frame.call(func_80048A34);
            }
        }
        return;
    }
    if (MEM_W(0, D_80092CB0) != 0 && MEM_BU(0, D_80092C7C) != 0) {
        frame.call(func_800498DC);
        MEM_B(0, D_80092C7C) = 0;
    }
}

extern "C" void func_80048A34(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0, temp_at_2 = 0;
    if ((MEM_W(0, D_80092C60) == 0 && MEM_W(0, D_80092C84) > 0) || MEM_W(0, D_80092C60) == 1 && MEM_W(0, D_80092C84) >= 8 || MEM_W(0, D_80092C60) == 8 && MEM_W(0, D_80092C84) >= 9 || MEM_W(0, D_80092C60) == 9 && MEM_W(0, D_80092C84) >= 0x24) {
        MEM_B(0, D_80092C78) = 0;
        frame.call(func_8000A218);
        return;
    }
    frame.call(func_8006F63C, D_8009D8B4, MEM_W(0, D_80092C84));
    frame.call(func_80002060, S32(D_800DE9B0) + 0x1A0, MEM_W(0, D_80092C84) * 0x28 + 0xCE4 + 0xA37E0, 0xAA2B0, 0x28);
    int32_t sp1C = 0;
    if (sp1C < 0xA) {
        do {
            frame.call(func_80002060, sp1C * 0x28 + 0x10 + S32(D_800DE9B0), MEM_W(0x1a0, sp1C * 4 + S32(D_800DE9B0)) + 0xA37E0, 0xAA2B0, 0x28);
            const int32_t temp_t8 = sp1C + 1;
            temp_at = temp_t8 < 0xA;
            sp1C = temp_t8;
        } while (temp_at != 0);
    }
    sp1C = 0;
    do {
        if (MEM_BU(0, S32(D_800DE9C0) + sp1C * 0x28) == 0x3B) {
            MEM_B(0, S32(D_800DE9A0) + sp1C) = 1;
        } else if (MEM_BU(0, S32(D_800DE9C0) + sp1C * 0x28) == 0x25) {
            MEM_B(0, S32(D_800DE9A0) + sp1C) = 2;
        } else if (MEM_BU(0, S32(D_800DE9C0) + sp1C * 0x28) == 0x24) {
            MEM_B(0, S32(D_800DE9A0) + sp1C) = 3;
        } else {
            MEM_B(0, S32(D_800DE9A0) + sp1C) = 0;
        }
        frame.call(func_80050E24, sp1C * 0x38 + S32(D_800DED48), sp1C, sp1C * 0x28 + 0x10 + S32(D_800DE9B0));
        const int32_t temp_t3 = MEM_BU(0, S32(D_800DE9A0) + sp1C);
        if (temp_t3 == 0 || temp_t3 == 3) {
            frame.call(func_80050FC4, sp1C * 0x38 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
        } else {
            frame.call(func_80050FC4, sp1C * 0x38 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
        }
        const int32_t temp_t1 = sp1C + 1;
        temp_at_2 = temp_t1 < 0xA;
        sp1C = temp_t1;
    } while (temp_at_2 != 0);
    ++MEM_W(0, D_80092C84);
}

extern "C" void func_80048D88(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    switch (MEM_W(0, D_80092CB0)) {
    case 1:
        ++MEM_W(0, D_800DF3F0);
        if (MEM_W(0, D_800DF3F0) >= 0x3C) {
            ++MEM_W(0, D_80092CB0);
            MEM_B(0, D_80092C78) = 0;
            MEM_B(0, D_80092C7C) = 1;
        }
        break;
    case 2:
        ++MEM_W(0, D_800DF3F0);
        if (MEM_W(0, D_800DF3F0) >= 0xF0) {
            if (MEM_W(0, D_800923E4) == 5 || MEM_W(0, D_800923E4) == 4) {
                MEM_W(0, D_80092CB0) = 8;
                MEM_B(0, D_80092C78) = 0;
                MEM_B(0, D_80092C7C) = 1;
            } else {
                ++MEM_W(0, D_80092CB0);
                MEM_B(0, D_80092C78) = 0;
                MEM_B(0, D_80092C7C) = 1;
            }
        }
        break;
    case 3:
    case 4:
    case 5:
        ++MEM_W(0, D_800DF3F0);
        if (MEM_W(0, D_800DF3F0) >= 0x3C) {
            MEM_W(0, D_800DF3F0) = -0x3C;
            if (MEM_W(0, D_800DF3E0) > 0) {
                if (MEM_W(0, D_800923E4) != 1 && MEM_W(0, D_800923E4) != 3) {
                    ++MEM_W(0, D_80092CB0);
                } else {
                    MEM_W(0, D_80092CB0) = 8;
                }
                MEM_B(0, D_80092C78) = 0;
                MEM_B(0, D_80092C7C) = 1;
            } else {
                MEM_W(0, D_800DF3E4) = 0xA;
            }
        }
        if (MEM_W(0, D_800DF3E0) < MEM_W(0, D_800DF3E4)) {
            MEM_W(0, D_800DF3E0) += 2;
        }
        if (MEM_W(0, D_800DF3E4) < MEM_W(0, D_800DF3E0)) {
            MEM_W(0, D_800DF3E0) -= 2;
        }
        break;
    case 6:
        if (MEM_BU(0, D_800DF3F4) != 0 && MEM_W(0, D_800DF3F0) < 0x3C) {
            ++MEM_W(0, D_800DF3F0);
        } else {
            if (MEM_BU(0, D_800DF3F4) != 0) {
                frame.call(func_8004BED4);
            }
            if (MEM_BU(0, D_800DF3F4) == 0) {
                ++MEM_W(0, D_800DF3F0);
                if (MEM_W(0, D_800DF3F0) >= 0x78) {
                    ++MEM_W(0, D_80092CB0);
                    MEM_B(0, D_80092C78) = 0;
                    MEM_B(0, D_80092C7C) = 1;
                }
            }
        }
        break;
    case 7:
        ++MEM_W(0, D_800DF3F0);
        if (MEM_W(0, D_800DF3F0) >= 0x78) {
            ++MEM_W(0, D_80092CB0);
            MEM_B(0, D_80092C78) = 0;
            MEM_B(0, D_80092C7C) = 1;
        }
        break;
    }
}

extern "C" void func_8004912C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_t3 = 0, temp_t8 = 0;
    if (MEM_W(0, D_800923E8) != 0) {
        MEM_W(0, D_80092CB0) = 8;
    } else {
        int32_t sp24 = 0;
        if (sp24 < MEM_W(0, D_80092364)) {
            do {
                const int32_t sp20 = TRUNC_W_S(load_float(rdram, S32(D_8007E128) + sp24 * 0x8C) * 100.0f);
                store_float(rdram, S32(D_8007E128) + sp24 * 0x8C, 0, float(sp20) / 100.0f);
                temp_t8 = sp24 + 1;
                sp24 = temp_t8;
            } while (temp_t8 < MEM_W(0, D_80092364));
        }
        const int32_t sp1C = MEM_W(0x80, S32(D_8007E0B0));
        if (sp1C < 7 && load_float(rdram, S32(D_8007E0B0), 0x78) == load_float(rdram, MEM_W(0x464, sp1C * 4 + S32(D_8007E0B0)) * 0x8C + S32(D_8007E0B0), 0x78)) {
            store_float(rdram, S32(D_8007E0B0), 0x78, load_float(rdram, S32(D_8007E0B0), 0x78) + load_float(rdram, D_8009DCF0));
        }
        MEM_W(0, D_80092CB0) = 1;
        MEM_B(0, D_800DF40F) = 0;
    }
    MEM_B(0, D_80092C7C) = 0;
    int32_t sp18 = 0;
    if (sp18 < MEM_W(0, D_80080D94)) {
        do {
            frame.call(func_80003658, sp18 * 0x7C + S32(D_800B7400), 0x30);
            temp_t3 = sp18 + 1;
            sp18 = temp_t3;
        } while (temp_t3 < MEM_W(0, D_80080D94));
    }
    frame.call(func_800498DC);
    MEM_W(0, D_800DF3E0) = 0;
    MEM_W(0, D_800DF3E4) = 0;
    MEM_W(0, D_800DF3E8) = 0;
}

extern "C" void func_80049348(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x88);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, result5 = 0, result6 = 0, result7 = 0, result8 = 0, result9 = 0, result10 = 0, result13 = 0, temp_at = 0, temp_s1 = 0, temp_s1_2 = 0, temp_s2 = 0, temp_s2_2 = 0, temp_s2_3 = 0, temp_t8 = 0;
    float result11 = 0, result12 = 0;
    MEM_W(0, D_80092CB0) = 0;
    MEM_W(0, D_800DF3E0) = 0;
    MEM_W(0, D_800DF3F0) = 0;
    MEM_B(0, D_80092C78) = 1;
    MEM_W(0, D_80092C88) = 0;
    if (MEM_W(0, D_800923E4) == 0xB) {
        MEM_W(0, D_80092C84) = 1;
        MEM_W(0, D_80092C60) = 1;
        frame.call(func_80048A34);
    }
    if (MEM_W(0, D_800923E4) == 0xF) {
        if (MEM_BU(0, D_80092C8C) != 0) {
            MEM_B(0, D_80092C8C) = 0;
            return;
        }
        MEM_W(0, D_80092C84) = 1;
        MEM_W(0, D_80092C60) = 0;
        MEM_B(0, D_80092C78) = 0;
        MEM_W(0, D_800DF3F0) = 0;
        frame.call(func_800484DC, 0xB);
        goto block_6;
    }
block_6:;
    if (MEM_W(0, D_800923E4) == 0x10) {
        MEM_W(0, D_80092C84) = 9;
        MEM_W(0, D_80092C60) = 9;
        MEM_B(0, D_80092C78) = 1;
        MEM_W(0, D_800DF3F0) = 0;
        frame.call(func_80048A34);
        frame.call(func_800484DC, 0xB);
    }
    if (MEM_W(0, D_800923E4) == 0xA) {
        frame.call(func_800484DC, 0x10);
        result1 = frame.call(func_80066D54, D_80097D00);
        result2 = frame.call(func_800573F8, result1);
        frame.call(func_80050E24, D_800DED48, 0, result2);
        result3 = frame.call(func_80066D54, D_80097D00);
        MEM_W(0, frame.local(0x5C)) = frame.call(func_800574CC, result3);
        if (S32(frame.call(func_80056FDC, MEM_W(0, frame.local(0x5C)))) != 0) {
            temp_s2 = frame.call(func_80056F4C, MEM_W(0, frame.local(0x5C)));
            temp_s1 = frame.call(func_80056FB8, MEM_W(0, frame.local(0x5C)));
            result4 = frame.call(func_80057024, MEM_W(0, frame.local(0x5C)));
            frame.call(func_80074274, S32(frame.local(0x60)), D_8009D8C4, temp_s2, temp_s1 + 0x41, result4);
        } else {
            temp_s2_2 = frame.call(func_80056F4C, MEM_W(0, frame.local(0x5C)));
            temp_s1_2 = frame.call(func_80056FB8, MEM_W(0, frame.local(0x5C)));
            result5 = frame.call(func_80057024, MEM_W(0, frame.local(0x5C)));
            frame.call(func_80074274, S32(frame.local(0x60)), D_8009D8D8, temp_s2_2, temp_s1_2 + 0x41, result5);
        }
        frame.call(func_80050E24, S32(D_800DED48) + 0x38, 1, S32(frame.local(0x60)));
        result6 = frame.call(func_80066D54, D_80097D00);
        temp_s2_3 = frame.call(func_80057514, result6);
        result7 = frame.call(func_80066D54, D_80097D00);
        result8 = frame.call(func_80057508, result7);
        frame.call(func_80074274, S32(frame.local(0x60)), D_8009D8E8, temp_s2_3 + 1, result8);
        frame.call(func_80050E24, S32(D_800DED48) + 0x70, 2, S32(frame.local(0x60)));
        store_float(rdram, frame.local(0x58), 0, frame.call_float(func_80057048, MEM_W(0, frame.local(0x5C))));
        MEM_W(0, frame.local(0x54)) = frame.call(func_8006ED00, load_float(rdram, frame.local(0x58)) / 60.0f);
        frame.call(func_80074274, S32(frame.local(0x60)), D_8009D8F8, MEM_W(0, frame.local(0x54)), high_word(double(load_float(rdram, frame.local(0x58)) - float(MEM_W(0, frame.local(0x54)) * 0x3C))), low_word(double(load_float(rdram, frame.local(0x58)) - float(MEM_W(0, frame.local(0x54)) * 0x3C))));
        frame.call(func_80050E24, S32(D_800DED48) + 0xA8, 3, D_8009D904);
        frame.call(func_80050EC4, S32(D_800DED48) + 0x150, 0, S32(frame.local(0x60)));
        result9 = frame.call(func_80057098, MEM_W(0, frame.local(0x5C)));
        frame.call(func_80050EC4, S32(D_800DED48) + 0x1F8, 1, result9);
        store_float(rdram, frame.local(0x58), 0, frame.call_float(func_80057100, MEM_W(0, frame.local(0x5C))));
        MEM_W(0, frame.local(0x54)) = frame.call(func_8006ED00, load_float(rdram, frame.local(0x58)) / 60.0f);
        frame.call(func_80074274, S32(frame.local(0x60)), D_8009D914, MEM_W(0, frame.local(0x54)), high_word(double(load_float(rdram, frame.local(0x58)) - float(MEM_W(0, frame.local(0x54)) * 0x3C))), low_word(double(load_float(rdram, frame.local(0x58)) - float(MEM_W(0, frame.local(0x54)) * 0x3C))));
        frame.call(func_80050E24, S32(D_800DED48) + 0xE0, 4, D_8009D920);
        frame.call(func_80050EC4, S32(D_800DED48) + 0x188, 2, S32(frame.local(0x60)));
        result10 = frame.call(func_80057150, MEM_W(0, frame.local(0x5C)));
        frame.call(func_80050EC4, S32(D_800DED48) + 0x230, 3, result10);
        if (MEM_BU(0, D_80099980) == 0x4D) {
            result11 = frame.call_float(func_800571B8, MEM_W(0, frame.local(0x5C)));
            frame.call(func_80074274, S32(frame.local(0x60)), D_8009D930, high_word(double(result11 * load_float(rdram, D_8009DCF4))), low_word(double(result11 * load_float(rdram, D_8009DCF4))));
        } else {
            result12 = frame.call_float(func_800571B8, MEM_W(0, frame.local(0x5C)));
            frame.call(func_80074274, S32(frame.local(0x60)), D_8009D93C, high_word(double(result12 * load_float(rdram, D_8009DCF8))), low_word(double(result12 * load_float(rdram, D_8009DCF8))));
        }
        frame.call(func_80050E24, S32(D_800DED48) + 0x118, 5, D_8009D948);
        frame.call(func_80050EC4, S32(D_800DED48) + 0x1C0, 4, S32(frame.local(0x60)));
        result13 = frame.call(func_80057208, MEM_W(0, frame.local(0x5C)));
        frame.call(func_80050EC4, S32(D_800DED48) + 0x268, 5, result13);
        MEM_W(0, frame.local(0x50)) = 0;
        if (MEM_W(0, frame.local(0x50)) < 0xC) {
            do {
                frame.call(func_80050FC4, MEM_W(0, frame.local(0x50)) * 0x38 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
                temp_t8 = MEM_W(0, frame.local(0x50)) + 1;
                temp_at = temp_t8 < 0xC;
                MEM_W(0, frame.local(0x50)) = temp_t8;
            } while (temp_at != 0);
        }
        MEM_W(0, D_800DF414) = -1;
        MEM_W(0, D_800DF410) = -1;
    }
}

extern "C" void func_800498DC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t result6 = 0, result1 = 0, result2 = 0, result3 = 0, result4 = 0, result5 = 0, sp2C = 0, temp_at = 0, temp_t3 = 0;
    MEM_W(0, D_800DF3DC) = 0;
    MEM_W(0, D_800DF3D8) = 0;
    MEM_W(0, D_800DF3F0) = 0;
    MEM_W(0, D_800DF3E4) = -0x5A;
    MEM_W(0, D_800DF3E0) = -0x5A;
    switch (MEM_W(0, D_80092CB0)) {
    case 1:
        if (MEM_W(0, D_800923E4) == 4) {
            return;
        }
        if (MEM_W(0x80, S32(D_8007E0B0)) == 0) {
            frame.call(func_800484DC, 0xC);
        } else if (MEM_W(0x80, S32(D_8007E0B0)) == 7) {
            frame.call(func_800484DC, 0xE);
        } else {
            frame.call(func_800484DC, 0xD);
        }
        MEM_W(0, D_800DF3D8) = 1;
        frame.call(func_80050FC4, D_800DED48, 0xFF, 0x9C, 0x19);
        if (MEM_W(0, D_800923E4) == 1) {
            frame.call(func_80066190, D_80097D00);
            sp2C = 0;
            if (sp2C < 8) {
loop_11:;
                result1 = frame.call(func_8006738C, D_80097D00, sp2C);
                result2 = frame.call(func_800563F0, result1);
                if (MEM_W(8, S32(D_80092360)) == result2) {
                    frame.call(func_80050E24, D_800DED48, 0, MEM_W(0, S32(D_80092C90) + sp2C * 4));
                } else {
                    temp_t3 = sp2C + 1;
                    temp_at = temp_t3 < 8;
                    sp2C = temp_t3;
                    if (temp_at != 0) {
                        goto loop_11;
                    }
                }
            }
        } else {
            frame.call(func_80050E24, D_800DED48, 0, MEM_W(0, S32(D_80092C90) + MEM_W(0x80, S32(D_8007E0B0)) * 4));
        }
        return;
    case 2:
        if (MEM_W(0, D_800923E4) == 4) {
            frame.call(func_80049CC8);
        } else {
            frame.call(func_8004A1B4);
        }
        break;
    case 3:
        frame.call(func_8004A7D4);
        break;
    case 4:
        frame.call(func_8004ADF0);
        break;
    case 5:
        frame.call(func_800674E0, D_80097D00);
        frame.call(func_8004B2F4);
        break;
    case 6:
        frame.call(func_8004B7A4);
        break;
    case 7:
        result3 = frame.call(func_800665DC, D_80097D00);
        frame.call(func_80056E3C, result3);
        result4 = frame.call(func_800665DC, D_80097D00);
        result5 = frame.call(func_80056DE0, result4);
        if (result5 == MEM_W(0, D_800DF408)) {
            ++MEM_W(0, D_80092CB0);
            frame.call(func_800498DC);
        } else {
            frame.call(func_8004BDA4);
        }
        break;
    case 8:
        MEM_W(0, D_800DF3D8) = 3;
        MEM_W(0, D_800DF3E8) = 0;
        frame.call(func_80050E24, D_800DED48, 0, D_8009D954);
        if (MEM_W(0, D_800923E4) == 2 && (result6 = frame.call(func_80066D54, D_80097D00), S32(frame.call(func_80057520, result6)) == 0) && MEM_W(0, D_800923E8) == 0) {
            frame.call(func_80050E24, S32(D_800DED48) + 0x38, 1, D_8009D960);
        } else {
            frame.call(func_80050E24, S32(D_800DED48) + 0x38, 1, D_8009D96C);
        }
        frame.call(func_80050FC4, D_800DED48, 0xFF, 0x9C, 0x19);
        frame.call(func_80050FC4, S32(D_800DED48) + 0x38, 0xC8, 0xC8, 0xC8);
        break;
    default:
        break;
    }
}

extern "C" void func_80049CC8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x60);
    int32_t temp_at = 0, temp_t2 = 0, temp_t9 = 0;
    if (MEM_BU(0, D_80099981) != 0x4C) {
        frame.call(func_8000FBE0, 1, MEM_W(0, D_8007E574) / 2);
    }
    MEM_W(0, frame.local(0x5C)) = S32(D_800ABE40);
    MEM_W(0x2e8, S32(D_800ABE40)) = 0;
    MEM_W(0x2f0, MEM_W(0, frame.local(0x5C))) = 0;
    MEM_W(0x2ec, MEM_W(0, frame.local(0x5C))) = 1;
    MEM_W(0, frame.local(0x58)) = S32(D_800ABE40) + 0x2830;
    MEM_W(0x2b18, S32(D_800ABE40)) = 0;
    MEM_W(0x2f0, MEM_W(0, frame.local(0x58))) = 0;
    MEM_W(0x2ec, MEM_W(0, frame.local(0x58))) = 1;
    MEM_W(0, frame.local(0x40)) = 0;
    MEM_W(0, D_800DF3DC) = 8;
    MEM_W(0, D_800DF3D8) = 0xC;
    frame.call(func_80050CDC, D_800DED48, 0, D_8009D978);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x38, 1, D_8009D97C);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x70, 2, D_8009D980);
    frame.call(func_80050CDC, S32(D_800DED48) + 0xA8, 3, D_8009D984);
    if (load_float(rdram, S32(D_8007E0B0), 0x104) == load_float(rdram, S32(D_8007E0B0), 0x78)) {
        store_float(rdram, S32(D_8007E0B0), 0x104, load_float(rdram, S32(D_8007E0B0), 0x104) - load_float(rdram, D_8009DD1C));
    }
    MEM_W(0, frame.local(0x40)) = 0;
    do {
        MEM_W(0, frame.local(0x3C)) = MEM_W(0, S32(D_8007E510) + MEM_W(0, frame.local(0x40)) * 4);
        store_float(rdram, frame.local(0x38), 0, load_float(rdram, S32(D_8007E128) + MEM_W(0, frame.local(0x3C)) * 0x8C));
        MEM_W(0, frame.local(0x34)) = frame.call(func_8006ED00, load_float(rdram, frame.local(0x38)) / 60.0f);
        const int32_t result1 = frame.call(func_800673D0, D_80097D00, MEM_W(0, S32(D_80092368) + MEM_W(0, frame.local(0x3C)) * 4));
        const int32_t result2 = frame.call(func_800563BC, result1);
        frame.call(func_8006F63C, D_8009D988, result2, MEM_W(0, frame.local(0x3C)), high_word(double(load_float(rdram, frame.local(0x38)))), low_word(double(load_float(rdram, frame.local(0x38)))));
        frame.call(func_80074274, S32(frame.local(0x44)), D_8009D9A8, MEM_W(0, frame.local(0x34)), high_word(double(load_float(rdram, frame.local(0x38)) - float(MEM_W(0, frame.local(0x34)) * 0x3C))), low_word(double(load_float(rdram, frame.local(0x38)) - float(MEM_W(0, frame.local(0x34)) * 0x3C))));
        frame.call(func_80050D80, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800DEB88), MEM_W(0, frame.local(0x40)), S32(frame.local(0x44)));
        const int32_t result3 = frame.call(func_800673D0, D_80097D00, MEM_W(0, S32(D_80092368) + MEM_W(0, frame.local(0x3C)) * 4));
        MEM_W(0, frame.local(0x30)) = frame.call(func_800563FC, result3);
        if (MEM_W(0x80, S32(D_8007E0B0)) == MEM_W(0, frame.local(0x40))) {
            frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + 0xE0 + S32(D_800DED48), MEM_W(0, frame.local(0x40)), D_8009D9B4);
        } else if (MEM_W(0x10c, S32(D_8007E0B0)) == MEM_W(0, frame.local(0x40))) {
            frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + 0xE0 + S32(D_800DED48), MEM_W(0, frame.local(0x40)), D_8009D9C0);
        } else {
            frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + 0xE0 + S32(D_800DED48), MEM_W(0, frame.local(0x40)), D_8009D9CC);
        }
        const int32_t result4 = frame.call(func_800673D0, D_80097D00, MEM_W(0, S32(D_80092368) + MEM_W(0, frame.local(0x3C)) * 4));
        const int32_t result5 = frame.call(func_800563BC, result4);
        frame.call(func_80050EC4, MEM_W(0, frame.local(0x40)) * 0x38 + 0x1C0 + S32(D_800DED48), MEM_W(0, frame.local(0x40)), result5);
        const int32_t temp_t8 = MEM_W(0, frame.local(0x40)) + 1;
        temp_at = temp_t8 < 4;
        MEM_W(0, frame.local(0x40)) = temp_t8;
    } while (temp_at != 0);
    MEM_W(0, frame.local(0x40)) = 0;
    if (MEM_W(0, D_800DF3D8) > 0) {
        do {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
            temp_t9 = MEM_W(0, frame.local(0x40)) + 1;
            MEM_W(0, frame.local(0x40)) = temp_t9;
        } while (temp_t9 < MEM_W(0, D_800DF3D8));
    }
    MEM_W(0, frame.local(0x40)) = 0;
    if (MEM_W(0, D_800DF3DC) > 0) {
        do {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800DEB88), 0xC8, 0xC8, 0xC8);
            temp_t2 = MEM_W(0, frame.local(0x40)) + 1;
            MEM_W(0, frame.local(0x40)) = temp_t2;
        } while (temp_t2 < MEM_W(0, D_800DF3DC));
    }
    frame.call(func_80050E24, S32(D_800DED48) + 0x578, 8, D_8009D9D8);
    frame.call(func_80050FC4, S32(D_800DED48) + 0x578, 0xFF, 0x9C, 0x19);
}

extern "C" void func_8004A1B4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0, temp_t6 = 0, temp_t6_2 = 0;
    MEM_W(0, frame.local(0x30)) = 0;
    MEM_W(0, D_800DF3EC) = -1;
    MEM_B(0, S32(D_800DF40C)) = 0;
    MEM_B(1, S32(D_800DF40C)) = 0;
    MEM_B(2, S32(D_800DF40C)) = 0;
    MEM_B(0, D_800DF40F) = frame.call(func_80067710, D_80097D00, D_800DF40C);
    if (MEM_BU(0, D_80099981) != 0x4C) {
        frame.call(func_8000FBE0, 1, MEM_W(0, D_8007E574) / 2);
    }
    MEM_W(0, frame.local(0x2C)) = S32(D_800ABE40);
    MEM_W(0x2e8, S32(D_800ABE40)) = 0;
    MEM_W(0x2f0, MEM_W(0, frame.local(0x2C))) = 0;
    MEM_W(0x2ec, MEM_W(0, frame.local(0x2C))) = 1;
    MEM_W(0, frame.local(0x28)) = S32(D_800ABE40) + 0x2830;
    MEM_W(0x2b18, S32(D_800ABE40)) = 0;
    MEM_W(0x2f0, MEM_W(0, frame.local(0x28))) = 0;
    MEM_W(0x2ec, MEM_W(0, frame.local(0x28))) = 1;
    MEM_W(0, D_800DF3D8) = 0xE;
    frame.call(func_80050E24, D_800DED48, 0, D_8009D9E8);
    frame.call(func_80050E24, S32(D_800DED48) + 0x38, 1, D_8009D9F4);
    frame.call(func_80050E24, S32(D_800DED48) + 0x70, 2, D_8009DA00);
    frame.call(func_80050E24, S32(D_800DED48) + 0xA8, 3, D_8009DA0C);
    store_float(rdram, frame.local(0x24), 0, load_float(rdram, S32(D_8007E0B0), 0x78));
    MEM_W(0, frame.local(0x20)) = frame.call(func_8006ED00, load_float(rdram, frame.local(0x24)) / 60.0f);
    frame.call(func_80074274, S32(frame.local(0x34)), D_8009DA1C, MEM_W(0, frame.local(0x20)), high_word(double(load_float(rdram, frame.local(0x24)) - float(MEM_W(0, frame.local(0x20)) * 0x3C))), low_word(double(load_float(rdram, frame.local(0x24)) - float(MEM_W(0, frame.local(0x20)) * 0x3C))));
    frame.call(func_80050E24, S32(D_800DED48) + 0xE0, 4, S32(frame.local(0x34)));
    if (MEM_BU(0, D_80099980) == 0x4D) {
        frame.call(func_80074274, S32(frame.local(0x34)), D_8009DA28, high_word(double(load_float(rdram, S32(D_8007E0B0), 0x88) * load_float(rdram, D_8009DD20))), low_word(double(load_float(rdram, S32(D_8007E0B0), 0x88) * load_float(rdram, D_8009DD20))));
        frame.call(func_80050E24, S32(D_800DED48) + 0x118, 5, S32(frame.local(0x34)));
        frame.call(func_80074274, S32(frame.local(0x34)), D_8009DA34, high_word(double(load_float(rdram, S32(D_8007E0B0), 0x84) * load_float(rdram, D_8009DD24))), low_word(double(load_float(rdram, S32(D_8007E0B0), 0x84) * load_float(rdram, D_8009DD24))));
        frame.call(func_80050E24, S32(D_800DED48) + 0x150, 6, S32(frame.local(0x34)));
    } else {
        frame.call(func_80074274, S32(frame.local(0x34)), D_8009DA40, high_word(double(load_float(rdram, S32(D_8007E0B0), 0x88) * load_float(rdram, D_8009DD28))), low_word(double(load_float(rdram, S32(D_8007E0B0), 0x88) * load_float(rdram, D_8009DD28))));
        frame.call(func_80050E24, S32(D_800DED48) + 0x118, 5, S32(frame.local(0x34)));
        frame.call(func_80074274, S32(frame.local(0x34)), D_8009DA4C, high_word(double(load_float(rdram, S32(D_8007E0B0), 0x84) * load_float(rdram, D_8009DD2C))), low_word(double(load_float(rdram, S32(D_8007E0B0), 0x84) * load_float(rdram, D_8009DD2C))));
        frame.call(func_80050E24, S32(D_800DED48) + 0x150, 6, S32(frame.local(0x34)));
    }
    if (MEM_W(0, D_800923E0) < 6) {
        frame.call(func_8006F63C, D_8009DA58, MEM_W(0, D_800923E0), 5);
        MEM_W(0, frame.local(0x30)) = 0;
        if (MEM_W(0, D_800923E0) > 0) {
            do {
                store_float(rdram, frame.local(0x24), 0, load_float(rdram, S32(D_8007E0B0) + MEM_W(0, frame.local(0x30)) * 4));
                MEM_W(0, frame.local(0x20)) = frame.call(func_8006ED00, load_float(rdram, frame.local(0x24)) / 60.0f);
                frame.call(func_80074274, S32(frame.local(0x34)), D_8009DA6C, MEM_W(0, frame.local(0x30)) + 1, MEM_W(0, frame.local(0x20)), high_word(double(load_float(rdram, frame.local(0x24)) - float(MEM_W(0, frame.local(0x20)) * 0x3C))), low_word(double(load_float(rdram, frame.local(0x24)) - float(MEM_W(0, frame.local(0x20)) * 0x3C))));
                frame.call(func_80050E24, MEM_W(0, frame.local(0x30)) * 0x38 + 0x188 + S32(D_800DED48), MEM_W(0, frame.local(0x30)) + 7, S32(frame.local(0x34)));
                if (load_float(rdram, S32(D_8007E0B0), 0x7c) == load_float(rdram, MEM_W(0, frame.local(0x30)) * 4 + S32(D_8007E0B0))) {
                    MEM_W(0, D_800DF3EC) = MEM_W(0, frame.local(0x30));
                }
                temp_t6 = MEM_W(0, frame.local(0x30)) + 1;
                MEM_W(0, frame.local(0x30)) = temp_t6;
            } while (temp_t6 < MEM_W(0, D_800923E0));
        }
    } else {
        frame.call(func_8006F63C, D_8009DA7C, MEM_W(0, D_800923E0), 5);
        MEM_W(0, frame.local(0x30)) = 0;
        do {
            store_float(rdram, frame.local(0x24), 0, load_float(rdram, S32(D_8007E098) + (MEM_W(0, frame.local(0x30)) + MEM_W(0, D_800923E0)) * 4));
            MEM_W(0, frame.local(0x20)) = frame.call(func_8006ED00, load_float(rdram, frame.local(0x24)) / 60.0f);
            frame.call(func_80074274, S32(frame.local(0x34)), D_8009DA94, MEM_W(0, frame.local(0x30)) + 1, MEM_W(0, frame.local(0x20)), high_word(double(load_float(rdram, frame.local(0x24)) - float(MEM_W(0, frame.local(0x20)) * 0x3C))), low_word(double(load_float(rdram, frame.local(0x24)) - float(MEM_W(0, frame.local(0x20)) * 0x3C))));
            frame.call(func_80050E24, MEM_W(0, frame.local(0x30)) * 0x38 + 0x188 + S32(D_800DED48), MEM_W(0, frame.local(0x30)) + 7, S32(frame.local(0x34)));
            const int32_t temp_t7 = MEM_W(0, frame.local(0x30)) + 1;
            temp_at = temp_t7 < 5;
            MEM_W(0, frame.local(0x30)) = temp_t7;
        } while (temp_at != 0);
    }
    frame.call(func_80050EC4, S32(D_800DED48) + 0x2D8, 0, D_8009DAA4);
    MEM_W(0, frame.local(0x30)) = 0;
    if (MEM_W(0, D_800DF3D8) > 0) {
        do {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x30)) * 0x38 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
            temp_t6_2 = MEM_W(0, frame.local(0x30)) + 1;
            MEM_W(0, frame.local(0x30)) = temp_t6_2;
        } while (temp_t6_2 < MEM_W(0, D_800DF3D8));
    }
    if (MEM_W(0, D_800DF3EC) >= 0) {
        frame.call(func_80050FC4, MEM_W(0, D_800DF3EC) * 0x38 + 0x188 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
    }
}

extern "C" void func_8004A7D4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x60);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t4 = 0, temp_t7 = 0;
    if (S32(frame.call(func_800664E8, D_80097D00)) != 0) {
        MEM_W(0, frame.local(0x5C)) = 2;
        if (MEM_W(0, frame.local(0x5C)) < 8) {
            do {
                store_float(rdram, S32(D_8007E128) + MEM_W(0, frame.local(0x5C)) * 0x8C, 0, float(MEM_W(0, frame.local(0x5C))) + 180.0f);
                MEM_W(0, S32(D_8007E130) + MEM_W(0, frame.local(0x5C)) * 0x8C) = MEM_W(0, frame.local(0x5C));
                MEM_W(0, S32(D_8007E510) + MEM_W(0, frame.local(0x5C)) * 4) = MEM_W(0, frame.local(0x5C));
                const int32_t temp_t5 = MEM_W(0, frame.local(0x5C)) + 1;
                temp_at = temp_t5 < 8;
                MEM_W(0, frame.local(0x5C)) = temp_t5;
            } while (temp_at != 0);
        }
    }
    MEM_W(0, frame.local(0x44)) = 0;
    MEM_W(0, D_800DF3DC) = 8;
    MEM_W(0, D_800DF3D8) = 0x18;
    frame.call(func_80050CDC, D_800DED48, 0, D_8009DAB0);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x38, 1, D_8009DAB4);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x70, 2, D_8009DAB8);
    frame.call(func_80050CDC, S32(D_800DED48) + 0xA8, 3, D_8009DABC);
    frame.call(func_80050CDC, S32(D_800DED48) + 0xE0, 4, D_8009DAC0);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x118, 5, D_8009DAC4);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x150, 6, D_8009DAC8);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x188, 7, D_8009DACC);
    MEM_W(0, frame.local(0x44)) = 0;
    do {
        MEM_W(0, frame.local(0x40)) = MEM_W(0, S32(D_8007E510) + MEM_W(0, frame.local(0x44)) * 4);
        store_float(rdram, frame.local(0x3C), 0, load_float(rdram, S32(D_8007E128) + MEM_W(0, frame.local(0x40)) * 0x8C));
        MEM_W(0, frame.local(0x38)) = frame.call(func_8006ED00, load_float(rdram, frame.local(0x3C)) / 60.0f);
        const int32_t result1 = frame.call(func_800673D0, D_80097D00, MEM_W(0, S32(D_80092368) + MEM_W(0, frame.local(0x40)) * 4));
        const int32_t result2 = frame.call(func_800563BC, result1);
        frame.call(func_8006F63C, D_8009DAD0, result2, MEM_W(0, frame.local(0x40)), high_word(double(load_float(rdram, frame.local(0x3C)))), low_word(double(load_float(rdram, frame.local(0x3C)))));
        frame.call(func_80074274, S32(frame.local(0x48)), D_8009DAF0, MEM_W(0, frame.local(0x38)), high_word(double(load_float(rdram, frame.local(0x3C)) - float(MEM_W(0, frame.local(0x38)) * 0x3C))), low_word(double(load_float(rdram, frame.local(0x3C)) - float(MEM_W(0, frame.local(0x38)) * 0x3C))));
        frame.call(func_80050D80, MEM_W(0, frame.local(0x44)) * 0x38 + S32(D_800DEB88), MEM_W(0, frame.local(0x44)), S32(frame.local(0x48)));
        const int32_t result3 = frame.call(func_800673D0, D_80097D00, MEM_W(0, S32(D_80092368) + MEM_W(0, frame.local(0x40)) * 4));
        MEM_W(0, frame.local(0x34)) = frame.call(func_800563FC, result3);
        if (MEM_W(0x80, S32(D_8007E0B0)) == MEM_W(0, frame.local(0x44)) && MEM_W(0, D_800923E4) == 2) {
            const int32_t result4 = frame.call(func_800665DC, D_80097D00);
            const int32_t result5 = frame.call(func_80056D24, result4);
            frame.call(func_80050E24, MEM_W(0, frame.local(0x44)) * 0x38 + 0x1C0 + S32(D_800DED48), MEM_W(0, frame.local(0x44)), result5);
        } else {
            const int32_t result6 = frame.call(func_80066C7C, D_80097D00, MEM_W(0, frame.local(0x34)));
            const int32_t result7 = frame.call(func_80056930, result6);
            frame.call(func_80050E24, MEM_W(0, frame.local(0x44)) * 0x38 + 0x1C0 + S32(D_800DED48), MEM_W(0, frame.local(0x44)), result7);
        }
        const int32_t result8 = frame.call(func_800673D0, D_80097D00, MEM_W(0, S32(D_80092368) + MEM_W(0, frame.local(0x40)) * 4));
        const int32_t result9 = frame.call(func_800563BC, result8);
        frame.call(func_80050EC4, MEM_W(0, frame.local(0x44)) * 0x38 + 0x380 + S32(D_800DED48), MEM_W(0, frame.local(0x44)), result9);
        const int32_t temp_t2 = MEM_W(0, frame.local(0x44)) + 1;
        temp_at_2 = temp_t2 < 8;
        MEM_W(0, frame.local(0x44)) = temp_t2;
    } while (temp_at_2 != 0);
    MEM_W(0, frame.local(0x44)) = 0;
    if (MEM_W(0, D_800DF3D8) > 0) {
        do {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x44)) * 0x38 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
            temp_t7 = MEM_W(0, frame.local(0x44)) + 1;
            MEM_W(0, frame.local(0x44)) = temp_t7;
        } while (temp_t7 < MEM_W(0, D_800DF3D8));
    }
    MEM_W(0, frame.local(0x44)) = 0;
    if (MEM_W(0, D_800DF3DC) > 0) {
        do {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x44)) * 0x38 + S32(D_800DEB88), 0xC8, 0xC8, 0xC8);
            temp_t4 = MEM_W(0, frame.local(0x44)) + 1;
            MEM_W(0, frame.local(0x44)) = temp_t4;
        } while (temp_t4 < MEM_W(0, D_800DF3DC));
    }
    frame.call(func_80050FC4, MEM_W(0x80, S32(D_8007E0B0)) * 0x38 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, MEM_W(0x80, S32(D_8007E0B0)) * 0x38 + 0x1C0 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, MEM_W(0x80, S32(D_8007E0B0)) * 0x38 + 0x380 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, MEM_W(0x80, S32(D_8007E0B0)) * 0x38 + S32(D_800DEB88), 0xFF, 0x9C, 0x19);
    frame.call(func_80050E24, S32(D_800DED48) + 0x578, 8, D_8009DAFC);
    frame.call(func_80050FC4, S32(D_800DED48) + 0x578, 0xFF, 0x9C, 0x19);
}

extern "C" void func_8004ADF0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x78);
    int32_t temp_at = 0;
    MEM_W(0, frame.local(0x40)) = 0;
    MEM_W(0, D_800DF3D8) = 0x18;
    frame.call(func_80050CDC, D_800DED48, 0, D_8009DB0C);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x38, 1, D_8009DB10);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x70, 2, D_8009DB14);
    frame.call(func_80050CDC, S32(D_800DED48) + 0xA8, 3, D_8009DB18);
    frame.call(func_80050CDC, S32(D_800DED48) + 0xE0, 4, D_8009DB1C);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x118, 5, D_8009DB20);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x150, 6, D_8009DB24);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x188, 7, D_8009DB28);
    MEM_W(0, frame.local(0x40)) = 0;
    do {
        MEM_W(0, frame.local(0x3C)) = MEM_W(0, S32(D_8007E510) + MEM_W(0, frame.local(0x40)) * 4);
        const int32_t temp_s2 = frame.call(func_80067318, D_80097D00, MEM_W(0, S32(D_80092368) + MEM_W(0, frame.local(0x3C)) * 4));
        const int32_t result1 = frame.call(func_80066D54, D_80097D00);
        const int32_t result2 = frame.call(func_800575C8, result1, MEM_W(0, frame.local(0x40)));
        frame.call(func_80074274, S32(frame.local(0x44)), D_8009DB2C, temp_s2, result2);
        frame.call(func_80050D80, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800DEB88), MEM_W(0, frame.local(0x40)), S32(frame.local(0x44)));
        const int32_t result3 = frame.call(func_800673D0, D_80097D00, MEM_W(0, S32(D_80092368) + MEM_W(0, frame.local(0x3C)) * 4));
        MEM_W(0, frame.local(0x38)) = frame.call(func_800563FC, result3);
        if (MEM_W(0x80, S32(D_8007E0B0)) == MEM_W(0, frame.local(0x40))) {
            const int32_t result4 = frame.call(func_800665DC, D_80097D00);
            const int32_t result5 = frame.call(func_80056D24, result4);
            frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + 0x1C0 + S32(D_800DED48), MEM_W(0, frame.local(0x40)), result5);
        } else {
            const int32_t result6 = frame.call(func_80066C7C, D_80097D00, MEM_W(0, frame.local(0x38)));
            const int32_t result7 = frame.call(func_80056930, result6);
            frame.call(func_80050E24, MEM_W(0, frame.local(0x40)) * 0x38 + 0x1C0 + S32(D_800DED48), MEM_W(0, frame.local(0x40)), result7);
        }
        const int32_t result8 = frame.call(func_800673D0, D_80097D00, MEM_W(0, S32(D_80092368) + MEM_W(0, frame.local(0x3C)) * 4));
        const int32_t result9 = frame.call(func_800563BC, result8);
        frame.call(func_80050EC4, MEM_W(0, frame.local(0x40)) * 0x38 + 0x380 + S32(D_800DED48), MEM_W(0, frame.local(0x40)), result9);
        frame.call(func_80050FC4, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
        frame.call(func_80050FC4, MEM_W(0, frame.local(0x40)) * 0x38 + S32(D_800DEB88), 0xC8, 0xC8, 0xC8);
        frame.call(func_80050FC4, MEM_W(0, frame.local(0x40)) * 0x38 + 0x1C0 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
        frame.call(func_80050FC4, MEM_W(0, frame.local(0x40)) * 0x38 + 0x380 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
        const int32_t temp_t9 = MEM_W(0, frame.local(0x40)) + 1;
        temp_at = temp_t9 < 8;
        MEM_W(0, frame.local(0x40)) = temp_t9;
    } while (temp_at != 0);
    MEM_W(0, frame.local(0x34)) = MEM_W(0x80, S32(D_8007E0B0));
    frame.call(func_80050FC4, MEM_W(0, frame.local(0x34)) * 0x38 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, MEM_W(0, frame.local(0x34)) * 0x38 + S32(D_800DEB88), 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, MEM_W(0, frame.local(0x34)) * 0x38 + 0x1C0 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, MEM_W(0, frame.local(0x34)) * 0x38 + 0x380 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
    frame.call(func_80050E24, S32(D_800DED48) + 0x578, 8, D_8009DB38);
    frame.call(func_80050FC4, S32(D_800DED48) + 0x578, 0xFF, 0x9C, 0x19);
    frame.call(func_80050E24, S32(D_800DED48) + 0x5B0, 9, D_8009DB44);
    frame.call(func_80050FC4, S32(D_800DED48) + 0x5B0, 0xC8, 0xC8, 0xC8);
}

extern "C" void func_8004B2F4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x70);
    int32_t temp_at = 0;
    MEM_W(0, frame.local(0x38)) = 0;
    MEM_W(0, D_800DF3D8) = 8;
    frame.call(func_80050CDC, D_800DED48, 0, D_8009DB48);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x38, 1, D_8009DB4C);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x70, 2, D_8009DB50);
    frame.call(func_80050CDC, S32(D_800DED48) + 0xA8, 3, D_8009DB54);
    frame.call(func_80050CDC, S32(D_800DED48) + 0xE0, 4, D_8009DB58);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x118, 5, D_8009DB5C);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x150, 6, D_8009DB60);
    frame.call(func_80050CDC, S32(D_800DED48) + 0x188, 7, D_8009DB64);
    MEM_W(0, frame.local(0x38)) = 0;
    do {
        const int32_t result1 = frame.call(func_800672F8, D_80097D00, MEM_W(0, frame.local(0x38)));
        frame.call(func_80074274, S32(frame.local(0x3C)), D_8009DB68, result1);
        frame.call(func_80050D80, MEM_W(0, frame.local(0x38)) * 0x38 + S32(D_800DEB88), MEM_W(0, frame.local(0x38)), S32(frame.local(0x3C)));
        const int32_t result2 = frame.call(func_80067220, D_80097D00, MEM_W(0, frame.local(0x38)));
        const int32_t result3 = frame.call(func_800563BC, result2);
        frame.call(func_80050EC4, MEM_W(0, frame.local(0x38)) * 0x38 + 0x380 + S32(D_800DED48), MEM_W(0, frame.local(0x38)), result3);
        const int32_t result4 = frame.call(func_80067220, D_80097D00, MEM_W(0, frame.local(0x38)));
        MEM_W(0, frame.local(0x34)) = frame.call(func_800563FC, result4);
        const int32_t result5 = frame.call(func_80066C7C, D_80097D00, MEM_W(0, frame.local(0x34)));
        const int32_t result6 = frame.call(func_80056930, result5);
        frame.call(func_80050E24, MEM_W(0, frame.local(0x38)) * 0x38 + 0x1C0 + S32(D_800DED48), MEM_W(0, frame.local(0x38)), result6);
        const int32_t result7 = frame.call(func_80067220, D_80097D00, MEM_W(0, frame.local(0x38)));
        const int32_t temp_s1 = frame.call(func_800563F0, result7);
        const int32_t result8 = frame.call(func_80066A04, D_80097D00);
        const int32_t result9 = frame.call(func_800563F0, result8);
        if (result9 == temp_s1) {
            const int32_t result10 = frame.call(func_800665DC, D_80097D00);
            const int32_t result11 = frame.call(func_80056D24, result10);
            frame.call(func_80050E24, MEM_W(0, frame.local(0x38)) * 0x38 + 0x1C0 + S32(D_800DED48), MEM_W(0, frame.local(0x38)), result11);
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x38)) * 0x38 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x38)) * 0x38 + S32(D_800DEB88), 0xFF, 0x9C, 0x19);
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x38)) * 0x38 + 0x1C0 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x38)) * 0x38 + 0x380 + S32(D_800DED48), 0xFF, 0x9C, 0x19);
        } else {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x38)) * 0x38 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x38)) * 0x38 + S32(D_800DEB88), 0xC8, 0xC8, 0xC8);
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x38)) * 0x38 + 0x1C0 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x38)) * 0x38 + 0x380 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
        }
        const int32_t temp_t9 = MEM_W(0, frame.local(0x38)) + 1;
        temp_at = temp_t9 < 8;
        MEM_W(0, frame.local(0x38)) = temp_t9;
    } while (temp_at != 0);
    frame.call(func_80050E24, S32(D_800DED48) + 0x578, 8, D_8009DB70);
    frame.call(func_80050FC4, S32(D_800DED48) + 0x578, 0xFF, 0x9C, 0x19);
    frame.call(func_80050E24, S32(D_800DED48) + 0x5B0, 9, D_8009DB80);
    frame.call(func_80050FC4, S32(D_800DED48) + 0x5B0, 0xC8, 0xC8, 0xC8);
}

extern "C" void func_8004B7A4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x78);
    int32_t result1 = 0, result2 = 0, result3 = 0, result4 = 0, result5 = 0, result6 = 0, result7 = 0, result8 = 0, result9 = 0, result10 = 0, result11 = 0, result12 = 0, result13 = 0, result14 = 0, result15 = 0, result16 = 0, result17 = 0, result18 = 0, temp_at = 0, temp_s2 = 0, temp_t5 = 0;
    MEM_W(0, frame.local(0x40)) = frame.call(func_80067254, D_80097D00, MEM_W(8, S32(D_80092360)));
    result1 = frame.call(func_80066D54, D_80097D00);
    if (S32(frame.call(func_80057520, result1)) != 0) {
        switch (MEM_W(0, frame.local(0x40))) {
        case 0:
            result2 = frame.call(func_80066D54, D_80097D00);
            frame.call(func_80057608, result2, 0);
            break;
        case 1:
            result3 = frame.call(func_80066D54, D_80097D00);
            frame.call(func_80057608, result3, 1);
            break;
        case 2:
            result4 = frame.call(func_80066D54, D_80097D00);
            frame.call(func_80057608, result4, 2);
            break;
        }
    }
    result5 = frame.call(func_80066D54, D_80097D00);
    MEM_W(0, S32(D_800DF3F8)) = frame.call(func_80057580, result5, MEM_W(0x80, S32(D_8007E0B0)));
    MEM_W(4, S32(D_800DF3F8)) = 0;
    if (MEM_W(0x48, S32(D_80092360)) == 0) {
        result6 = frame.call(func_80066D54, D_80097D00);
        MEM_W(4, S32(D_800DF3F8)) = frame.call(func_800575AC, result6);
    }
    MEM_W(8, S32(D_800DF3F8)) = 0;
    frame.call(func_80050E24, D_800DED48, 0, D_8009DB84);
    result7 = frame.call(func_80066D54, D_80097D00);
    temp_s2 = frame.call(func_800573F8, result7);
    result8 = frame.call(func_80066D54, D_80097D00);
    result9 = frame.call(func_80057514, result8);
    frame.call(func_80074274, S32(frame.local(0x44)), D_8009DB94, temp_s2, result9 + 1);
    frame.call(func_80050E24, S32(D_800DED48) + 0x38, 1, S32(frame.local(0x44)));
    frame.call(func_80050E24, S32(D_800DED48) + 0x70, 2, MEM_W(0, S32(D_80092C90) + MEM_W(0x80, S32(D_8007E0B0)) * 4));
    frame.call(func_80074274, S32(frame.local(0x44)), D_8009DBA4, MEM_W(0, S32(D_800DF3F8)));
    frame.call(func_80050E24, S32(D_800DED48) + 0xA8, 3, S32(frame.local(0x44)));
    frame.call(func_80050E24, S32(D_800DED48) + 0xE0, 4, D_8009DBA8);
    frame.call(func_80074274, S32(frame.local(0x44)), D_8009DBB4, MEM_W(4, S32(D_800DF3F8)));
    frame.call(func_80050E24, S32(D_800DED48) + 0x118, 5, S32(frame.local(0x44)));
    frame.call(func_80050E24, S32(D_800DED48) + 0x150, 6, D_8009DBB8);
    result10 = frame.call(func_800665DC, D_80097D00);
    result11 = frame.call(func_80056D7C, result10);
    frame.call(func_80074274, S32(frame.local(0x44)), D_8009DBC8, result11);
    frame.call(func_80050E24, S32(D_800DED48) + 0x188, 7, S32(frame.local(0x44)));
    frame.call(func_80050E24, S32(D_800DED48) + 0x1C0, 8, D_8009DBCC);
    result12 = frame.call(func_800665DC, D_80097D00);
    result13 = frame.call(func_80056DE0, result12);
    frame.call(func_80074274, S32(frame.local(0x44)), D_8009DBD8, result13);
    frame.call(func_80050E24, S32(D_800DED48) + 0x1F8, 9, S32(frame.local(0x44)));
    frame.call(func_80050E24, S32(D_800DED48) + 0x230, 0xA, D_8009DBDC);
    result14 = frame.call(func_800665DC, D_80097D00);
    result15 = frame.call(func_80056E9C, result14);
    frame.call(func_80074274, S32(frame.local(0x44)), D_8009DBE8, result15);
    frame.call(func_80050E24, S32(D_800DED48) + 0x268, 0xB, S32(frame.local(0x44)));
    frame.call(func_80050FC4, D_800DED48, 0xFF, 0x9C, 0x19);
    MEM_W(0, frame.local(0x3C)) = 1;
    if (MEM_W(0, frame.local(0x3C)) < 0xC) {
        do {
            frame.call(func_80050FC4, MEM_W(0, frame.local(0x3C)) * 0x38 + S32(D_800DED48), 0xC8, 0xC8, 0xC8);
            temp_t5 = MEM_W(0, frame.local(0x3C)) + 1;
            temp_at = temp_t5 < 0xC;
            MEM_W(0, frame.local(0x3C)) = temp_t5;
        } while (temp_at != 0);
    }
    MEM_B(0, D_800DF3F4) = 1;
    frame.call(func_80050E24, S32(D_800DED48) + 0x2A0, 0xC, D_8009DBEC);
    frame.call(func_80050E24, S32(D_800DED48) + 0x2D8, 0xD, D_8009DBF0);
    result16 = frame.call(func_80066D54, D_80097D00);
    if (S32(frame.call(func_80057520, result16)) != 0) {
        switch (MEM_W(0, frame.local(0x40))) {
        case 0:
            frame.call(func_80050E24, S32(D_800DED48) + 0x2A0, 0xC, D_8009DBF4);
            break;
        case 1:
            frame.call(func_80050E24, S32(D_800DED48) + 0x2A0, 0xC, D_8009DC00);
            break;
        case 2:
            frame.call(func_80050E24, S32(D_800DED48) + 0x2A0, 0xC, D_8009DC10);
            break;
        }
        if (MEM_W(0, frame.local(0x40)) < 3) {
            result17 = frame.call(func_80066D54, D_80097D00);
            MEM_W(8, S32(D_800DF3F8)) = frame.call(func_800575E4, result17, MEM_W(0, frame.local(0x40)));
            frame.call(func_80074274, S32(frame.local(0x44)), D_8009DC20, MEM_W(8, S32(D_800DF3F8)));
            frame.call(func_80050E24, S32(D_800DED48) + 0x2D8, 0xD, S32(frame.local(0x44)));
        }
    }
    MEM_W(0, D_800DF404) = 0;
    result18 = frame.call(func_800665DC, D_80097D00);
    MEM_W(0, D_800DF408) = frame.call(func_80056DE0, result18);
}

extern "C" void func_8004BDA4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    frame.call(func_800484DC, 0x12);
    frame.call(func_80050E24, D_800DED48, 0, D_8009DC24);
    frame.call(func_80050E24, S32(D_800DED48) + 0x38, 1, D_8009DC38);
    frame.call(func_80050E24, S32(D_800DED48) + 0x70, 2, D_8009DC54);
    const int32_t result1 = frame.call(func_800665DC, D_80097D00);
    const int32_t result2 = frame.call(func_80056DE0, result1);
    frame.call(func_80074274, S32(frame.local(0x2C)), D_8009DC68, result2);
    frame.call(func_80050D80, D_800DEB88, 0, S32(frame.local(0x2C)));
    frame.call(func_80050FC4, D_800DED48, 0xFF, 0x9C, 0x19);
    frame.call(func_80050FC4, S32(D_800DED48) + 0x38, 0xC8, 0xC8, 0xC8);
    frame.call(func_80050FC4, S32(D_800DED48) + 0x70, 0xC8, 0xC8, 0xC8);
    frame.call(func_80050FC4, D_800DEB88, 0xFF, 0x9C, 0x19);
}

extern "C" void func_8004BED4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x48);
    int32_t result1 = 0, result2 = 0, result3 = 0, temp_t8 = 0;
    if (MEM_W(0, S32(D_800DF3F8) + MEM_W(0, D_800DF404) * 4) > 0) {
        MEM_H(0, D_8007E868) = 0x40;
        MEM_W(0, frame.local(0x28)) = 0;
        if (MEM_W(0, S32(D_800DF3F8) + MEM_W(0, D_800DF404) * 4) >= 0x989681) {
            MEM_W(0, frame.local(0x28)) = 0x4C4B40;
        } else if (MEM_W(0, S32(D_800DF3F8) + MEM_W(0, D_800DF404) * 4) >= 0xF4241) {
            MEM_W(0, frame.local(0x28)) = 0x7A120;
        } else if (MEM_W(0, S32(D_800DF3F8) + MEM_W(0, D_800DF404) * 4) >= 0x186A1) {
            MEM_W(0, frame.local(0x28)) = 0xC350;
        } else if (MEM_W(0, S32(D_800DF3F8) + MEM_W(0, D_800DF404) * 4) >= 0x2711) {
            MEM_W(0, frame.local(0x28)) = 0x1388;
        } else if (MEM_W(0, S32(D_800DF3F8) + MEM_W(0, D_800DF404) * 4) >= 0x3E9) {
            MEM_W(0, frame.local(0x28)) = 0x1F4;
        } else if (MEM_W(0, S32(D_800DF3F8) + MEM_W(0, D_800DF404) * 4) >= 0x65) {
            MEM_W(0, frame.local(0x28)) = 0x32;
        } else {
            MEM_W(0, frame.local(0x28)) = 0xA;
        }
        result1 = frame.call(func_800665DC, D_80097D00);
        frame.call(func_80056DB0, result1, MEM_W(0, frame.local(0x28)));
        temp_t8 = MEM_W(0, D_800DF404) * 4 + S32(D_800DF3F8);
        MEM_W(0, temp_t8) -= MEM_W(0, frame.local(0x28));
        frame.call(func_80074274, S32(frame.local(0x2C)), D_8009DC6C, MEM_W(0, S32(D_800DF3F8) + MEM_W(0, D_800DF404) * 4));
        switch (MEM_W(0, D_800DF404)) {
        case 0:
            frame.call(func_80050E24, S32(D_800DED48) + 0xA8, 3, S32(frame.local(0x2C)));
            break;
        case 1:
            frame.call(func_80050E24, S32(D_800DED48) + 0x118, 5, S32(frame.local(0x2C)));
            break;
        case 2:
            frame.call(func_80050E24, S32(D_800DED48) + 0x2D8, 0xD, S32(frame.local(0x2C)));
            break;
        }
        result2 = frame.call(func_800665DC, D_80097D00);
        result3 = frame.call(func_80056D7C, result2);
        frame.call(func_80074274, S32(frame.local(0x2C)), D_8009DC70, result3);
        frame.call(func_80050E24, S32(D_800DED48) + 0x188, 7, S32(frame.local(0x2C)));
    } else {
        ++MEM_W(0, D_800DF404);
        if (MEM_W(0, D_800DF404) >= 3) {
            MEM_B(0, D_800DF3F4) = 0;
        }
    }
}
