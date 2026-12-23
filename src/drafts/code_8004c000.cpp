#include "drafts.h"

extern "C" void func_8004C1F4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_8007D794) != 0) {
        return;
    }
    if (MEM_W(0, D_800923E4) == 0xB) {
        frame.call(func_8000A218);
        return;
    }
    MEM_W(0, D_80092CB0) = 8;
    frame.call(func_800498DC);
}

extern "C" void func_8004C264(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_800923E8) = 1;
    const int32_t temp_a0 = S32(D_80092ED0) + MEM_W(0, D_80092EE4) * 4;
    ++MEM_W(0, D_80092EE4);
    frame.call(func_80044130, MEM_W(0, temp_a0));
    MEM_W(0, D_80092EE4) = MEM_W(0, D_80092EE4) % 5;
    frame.call(func_80001D70, S32(0x800369e0));
}

extern "C" void func_8004C2E0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t result2 = 0, result3 = 0;
    MEM_W(0x68, S32(D_80099B54)) = MEM_W(0x68, S32(D_80092360));
    frame.call(func_8006F63C, D_8009DC74, MEM_W(0, D_80099BD8));
    const int32_t result1 = frame.call(func_80066D54, D_80097D00);
    if (S32(frame.call(func_80057520, result1)) != 0) {
        if ((result2 = frame.call(func_80066D54, D_80097D00), S32(frame.call(func_80057414, result2)) == 9) && MEM_W(0x80, S32(D_8007E0B0)) == 0) {
            MEM_W(0, D_80099828) = 0x2B;
            frame.call(func_800691E8, D_80097D00, 0);
            MEM_W(0, D_80092C84) = 0;
            MEM_W(0, D_80092C60) = 0;
            MEM_B(0, D_80092C78) = 1;
            MEM_W(0, D_800DF3F0) = 0;
            frame.call(func_80048A34);
            frame.call(func_80065F5C, D_80097D00);
            frame.call(func_80001D70, S32(0x800369e0));
            MEM_B(0, D_80092C8C) = 1;
        } else if ((result3 = frame.call(func_80066D54, D_80097D00), S32(frame.call(func_80057414, result3)) == 0x13) && MEM_W(0x80, S32(D_8007E0B0)) == 0) {
            MEM_W(0, D_80099828) = 0x2B;
            const int32_t result4 = frame.call(func_800665DC, D_80097D00);
            if (S32(frame.call(func_80056DE0, result4)) == 1) {
                frame.call(func_800691E8, D_80097D00, 1);
                MEM_W(0, D_80092C84) = 9;
                MEM_W(0, D_80092C60) = 9;
            } else {
                frame.call(func_800691E8, D_80097D00, 0);
                MEM_W(0, D_80092C84) = 8;
                MEM_W(0, D_80092C60) = 8;
                MEM_B(0, D_80092C8C) = 1;
            }
            MEM_B(0, D_80092C78) = 1;
            MEM_W(0, D_800DF3F0) = 0;
            frame.call(func_80048A34);
            frame.call(func_80065F5C, D_80097D00);
            frame.call(func_80001D70, S32(0x800369e0));
        } else {
            frame.call(func_80065F5C, D_80097D00);
            MEM_W(0, D_80099828) = 0x18;
            frame.call(func_80001D70, S32(0x8004e8bc));
        }
    } else {
        MEM_W(0, D_80099828) = 0x17;
        frame.call(func_800660CC, D_80097D00);
        frame.call(func_80067F94, D_80097D00, 0xA);
        frame.call(func_80001D70, S32(0x800369e0));
    }
}

extern "C" void func_8004C560(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    int32_t result1 = 0, result2 = 0, result3 = 0, temp_at = 0, temp_t8 = 0;
    MEM_W(0, D_800DF3F0) = 0;
    switch (MEM_W(0, D_80092CB0)) {
    case 1:
block_49:;
        ++MEM_W(0, D_80092CB0);
        MEM_W(0, D_800DF3E0) = 0;
        MEM_W(0, D_800DF3E4) = 0;
        MEM_B(0, D_80092C78) = 0;
        MEM_B(0, D_80092C7C) = 1;
        return;
    case 2:
        if (MEM_W(0, D_800923E4) == 5 || MEM_W(0, D_800923E4) == 4) {
            MEM_W(0, D_80092CB0) = 8;
            MEM_B(0, D_80092C78) = 0;
            MEM_B(0, D_80092C7C) = 1;
            return;
        }
        goto block_49;
    case 3:
        if (MEM_W(0, D_800DF3E0) < 0) {
            MEM_W(0, D_800DF3F0) = -0x3C;
            MEM_W(0, D_800DF3E0) = 0xA;
            MEM_W(0, D_800DF3E4) = 0xA;
            return;
        }
        if (MEM_W(0, D_800923E4) != 1 && MEM_W(0, D_800923E4) != 3) {
            ++MEM_W(0, D_80092CB0);
        } else {
            MEM_W(0, D_80092CB0) = 8;
        }
        MEM_W(0, D_800DF3E0) = 0;
        MEM_W(0, D_800DF3E4) = 0;
        MEM_B(0, D_80092C78) = 0;
        MEM_B(0, D_80092C7C) = 1;
        return;
    case 4:
    case 5:
        if (MEM_W(0, D_800DF3E0) < 0) {
            MEM_W(0, D_800DF3F0) = -0x3C;
            MEM_W(0, D_800DF3E0) = 0xA;
            MEM_W(0, D_800DF3E4) = 0xA;
            return;
        }
        goto block_49;
    case 6:
        if (MEM_BU(0, D_800DF3F4) != 0) {
            MEM_W(0, frame.local(0x34)) = 0;
            if (MEM_W(0, frame.local(0x34)) < 3) {
                do {
                    result1 = frame.call(func_800665DC, D_80097D00);
                    frame.call(func_80056DB0, result1, MEM_W(0, S32(D_800DF3F8) + MEM_W(0, frame.local(0x34)) * 4));
                    temp_t8 = MEM_W(0, frame.local(0x34)) + 1;
                    temp_at = temp_t8 < 3;
                    MEM_W(0, frame.local(0x34)) = temp_t8;
                } while (temp_at != 0);
            }
            MEM_B(0, D_800DF3F4) = 0;
            frame.call(func_80050E24, S32(D_800DED48) + 0xA8, 3, D_8009DCA4);
            frame.call(func_80050E24, S32(D_800DED48) + 0x118, 5, D_8009DCA8);
            frame.call(func_80050E24, S32(D_800DED48) + 0x2D8, 0xD, D_8009DCAC);
            result2 = frame.call(func_800665DC, D_80097D00);
            result3 = frame.call(func_80056D7C, result2);
            frame.call(func_80074274, S32(frame.local(0x28)), D_8009DCB0, result3);
            frame.call(func_80050E24, S32(D_800DED48) + 0x188, 7, S32(frame.local(0x28)));
            return;
        }
        goto block_49;
    case 8:
        MEM_W(0, D_80092C88) = 0;
        switch (MEM_W(0, D_800DF3E8)) {
        case 0:
            frame.call(func_8000A200, S32(0x8004c264));
            break;
        case 1:
            if (S32(frame.call(func_80069120, D_80097D00)) != 0) {
                MEM_W(0, D_80099828) = 0x27;
                frame.call(func_8006912C, D_80097D00);
            } else {
                switch (MEM_W(0, D_800923E4)) {
                case 4:
                    frame.call(func_80066254, D_80097D00);
                    break;
                case 2:
                    frame.call(func_8000A200, S32(0x8004c2e0));
                    break;
                case 5:
                    if (S32(frame.call(func_80068A50, D_80097D00)) != 0) {
                        MEM_W(0, D_80099828) = 0x23;
                        frame.call(func_80068A84, D_80097D00);
                    } else {
                        frame.call(func_800661D4, D_80097D00);
                        if (MEM_BU(0, D_800DF40F) != 0) {
                            MEM_W(0x144, S32(D_80098FB8)) = MEM_W(0, D_80099828);
                            MEM_W(0, D_80099828) = 0xF;
                        }
                    }
                    break;
                case 3:
                    frame.call(func_800662EC, D_80097D00);
                    if (MEM_BU(0, D_800DF40F) != 0) {
                        MEM_W(0x144, S32(D_80098FB8)) = MEM_W(0, D_80099828);
                        MEM_W(0, D_80099828) = 0xF;
                    }
                    break;
                }
            }
            break;
        }
        frame.call(func_8000A218);
        goto block_49;
    default:
        goto block_49;
    }
}

extern "C" void func_8004CA40(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    int32_t var_a1 = 0, var_ra = 0, var_s0 = 0, var_t0 = 0, var_t3 = 0, var_t4 = 0, var_t5 = 0, temp_v1 = 0, var_s1 = 0, var_a2 = 0, var_t2 = 0, temp_a0 = 0, temp_v0 = 0;
    float temp_f0 = 0, temp_f2 = 0;
    frame.call(func_8002D970, D_80092D10);
    var_a2 = 0;
    var_t2 = 0;
    if (MEM_W(0, D_80080D94) > 0) {
        var_s1 = S32(D_800ABE30);
        var_t0 = S32(D_800DF430);
        var_a1 = S32(D_80092360);
        var_s0 = S32(D_800DF428);
        var_ra = S32(D_800DF420);
        var_t5 = S32(D_800DF448);
        var_t4 = S32(D_800DF440);
        var_t3 = S32(D_800DF438);
        do {
            temp_v0 = S32(D_800ABE40) + var_a2 * 2 * 0x1418;
            temp_f0 = load_float(rdram, temp_v0, 0x1ac);
            temp_f2 = load_float(rdram, temp_v0, 0x1b4);
            store_float(rdram, var_t3, 0, temp_f0);
            store_float(rdram, var_t4, 0, temp_f2);
            store_float(rdram, var_t5, 0, load_float(rdram, temp_v0, 0x218));
            store_float(rdram, var_ra, 0, temp_f0 * load_float(rdram, D_8009DD58));
            store_float(rdram, var_s0, 0, temp_f2 * 0.25f);
            if (MEM_W(0x48, var_a1) & 1) {
                store_float(rdram, var_t0, 0, load_float(rdram, D_8009DD54));
            } else {
                store_float(rdram, var_t0, 0, load_float(rdram, D_8009DD50));
            }
            temp_a0 = S32(D_800BA7F0) + MEM_W(0, var_s1) * 0x18A0;
            if (MEM_W(0xac8, temp_a0) == 0 || MEM_W(0x84, S32(D_80092360)) == 7) {
                temp_v1 = var_t2 + S32(D_800DF450);
                if (MEM_W(0x88, S32(D_80092360)) != 0 || MEM_W(0x84, S32(D_80092360)) == 5 && var_a2 == 1) {
                    MEM_W(0, temp_v1) = 0;
                    if (MEM_W(0x68, var_a1) == 2) {
                        goto block_15;
                    }
                    goto block_16;
                }
                if (MEM_W(0, D_8007E574) == 2 && MEM_W(0, D_80099978) != 2) {
                    MEM_W(0, temp_v1) = 0;
                    if (MEM_W(0, D_80099978) == 1) {
block_15:;
                        MEM_W(0x68, var_a1) = 2;
                        MEM_B(0x189c, temp_a0) |= 1;
                    } else {
                        goto block_16;
                    }
                } else if (MEM_BU(0x189c, temp_a0) & 1) {
                    MEM_W(0, temp_v1) = 2;
                } else {
                    MEM_W(0, temp_v1) = 1;
                }
            } else {
block_16:;
                MEM_W(0x68, var_a1) = 1;
                MEM_B(0x189c, temp_a0) &= 0xFFFE;
            }
            ++var_a2;
            var_t2 += 4;
            var_t3 += 4;
            var_t4 += 4;
            var_t5 += 4;
            var_ra += 4;
            var_s0 += 4;
            var_a1 += 4;
            var_t0 += 4;
            var_s1 += 4;
        } while (var_a2 < MEM_W(0, D_80080D94));
    }
    store_float(rdram, D_80092CC0, 0, 7.0f);
    MEM_W(0, D_80092CC8) = 1;
    MEM_W(0, D_80092CC4) = 0;
}

extern "C" void func_8004CCC4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x50);
    if (MEM_W(0, D_8007D794) == 0 && load_float(rdram, D_80092CC0) != 0.0f) {
        ++MEM_W(0, D_80092D34);
        int32_t var_s4 = S32(D_800ABF5C);
        store_float(rdram, D_80092CC0, 0, load_float(rdram, D_80092CC0) - load_float(rdram, D_800B75F0));
        float var_f0 = load_float(rdram, D_80092CC0);
        if (var_f0 < 0.0f) {
            store_float(rdram, D_80092CC0, 0, 0.0f);
            var_f0 = load_float(rdram, D_80092CC0);
        }
        const float temp_f20 = var_f0 * load_float(rdram, D_8009DD5C);
        int32_t var_s5 = 0;
        const float temp_f20_2 = temp_f20 * temp_f20;
        if (MEM_W(0, D_8007E574) > 0) {
            do {
                const int32_t temp_s3 = var_s5 >> 1;
                const int32_t temp_s0 = temp_s3 * 4;
                const float temp_f0 = load_float(rdram, S32(D_800DF438) + temp_s0);
                frame.call(func_800122D4, var_s4, temp_f0 + (load_float(rdram, S32(D_800DF420) + temp_s0) - temp_f0) * temp_f20_2);
                const float temp_f0_2 = load_float(rdram, S32(D_800DF440) + temp_s0);
                frame.call(func_80012324, var_s4, temp_f0_2 + (load_float(rdram, S32(D_800DF428) + temp_s0) - temp_f0_2) * temp_f20_2);
                const float temp_f0_3 = load_float(rdram, S32(D_800DF448) + temp_s0);
                frame.call(func_800120A0, var_s4, temp_f0_3 + (load_float(rdram, S32(D_800DF430) + temp_s0) - temp_f0_3) * temp_f20_2);
                const int32_t temp_s2 = temp_s0 + S32(D_800DF450);
                if (MEM_W(0, temp_s2) != 0) {
                    const int32_t temp_s1 = temp_s3 * 0x7C + S32(D_800B7400);
                    if (S32(frame.call(func_80003658, temp_s1, 0x4010)) != 0) {
                        const int32_t temp_v1 = MEM_W(0, temp_s2);
                        MEM_W(0x68, S32(D_80092360) + temp_s0) = temp_v1;
                        if (temp_v1 == 2) {
                            const int32_t temp_v0 = S32(D_800BA7F0) + MEM_W(0, S32(D_800ABE30) + temp_s0) * 0x18A0;
                            MEM_B(0x189c, temp_v0) |= 1;
                        } else {
                            const int32_t temp_v0_2 = S32(D_800BA7F0) + MEM_W(0, S32(D_800ABE30) + temp_s0) * 0x18A0;
                            MEM_B(0x189c, temp_v0_2) &= 0xFFFE;
                        }
                        MEM_W(0, temp_s2) = 0;
                    } else {
                        frame.call(func_8000351C, temp_s1);
                        if (S32(frame.call(func_80003658, temp_s1, 5)) != 0) {
                            MEM_W(0, temp_s2) = 3 - MEM_W(0, temp_s2);
                        }
                    }
                }
                if (load_float(rdram, D_80092CC0) < 1.0f) {
                    MEM_W(0, D_80092CC8) = 0;
                    const int32_t temp_v1_2 = MEM_W(0, temp_s2);
                    if (temp_v1_2 != 0) {
                        MEM_W(0x68, S32(D_80092360) + temp_s0) = temp_v1_2;
                        MEM_W(0, temp_s2) = 0;
                        const int32_t temp_v0_3 = S32(D_800BA7F0) + MEM_W(0, S32(D_800ABE30) + temp_s0) * 0x18A0;
                        if (temp_v1_2 == 2) {
                            MEM_B(0x189c, temp_v0_3) |= 1;
                        } else {
                            MEM_B(0x189c, temp_v0_3) &= 0xFFFE;
                        }
                    }
                }
                var_s5 += 2;
                var_s4 += 0x2830;
            } while (var_s5 < MEM_W(0, D_8007E574));
        }
    }
}

extern "C" void func_8004D020(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    if (load_float(rdram, D_80092CC0) != 0.0f && MEM_W(0, D_8007E570) == S32(D_800ABE40)) {
        int32_t var_v0 = MEM_W(0, D_80092CC4);
        if (load_float(rdram, D_80092CC0) < 1.0f) {
            var_v0 = 4;
        } else if (load_float(rdram, D_80092CC0) < 2.0f) {
            var_v0 = 3;
        } else if (load_float(rdram, D_80092CC0) < 3.0f) {
            var_v0 = 2;
        } else if (load_float(rdram, D_80092CC0) < 4.0f) {
            var_v0 = 1;
        }
        if (var_v0 != 0 && var_v0 != MEM_W(0, D_80092CC4)) {
            const int32_t sp1C = var_v0;
            frame.call(func_800218CC, MEM_BU(0, S32(D_80092D3B) + var_v0 * 4));
            MEM_W(0, D_80092CC4) = var_v0;
        }
    }
}

extern "C" void func_8004D120(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t sp2C = 0, sp28 = 0, sp1C = 0, sp18 = 0, temp_t0 = 0, temp_a0 = 0, temp_t3 = 0, temp_t7 = 0, temp_t8 = 0, var_v0 = 0;
    if (load_float(rdram, D_80092CC0) != 0.0f) {
        var_v0 = MEM_W(0, D_8007E570);
        if (MEM_W(0x7c, var_v0) == 0) {
            if (MEM_W(8, MEM_W(0, D_8007D75C)) >= 0x201) {
                MEM_W(0, D_8007FE80) = 1;
            }
            if (MEM_W(0xc, MEM_W(0, D_8007D75C)) >= 0x101) {
                MEM_W(0, D_8007FE84) = 1;
            }
            temp_t8 = (MEM_W(0, var_v0) + (MEM_W(8, var_v0) >> 1)) >> MEM_W(0, D_8007FE80);
            sp2C = temp_t8;
            temp_t7 = ((MEM_W(4, var_v0) + (MEM_W(0xc, var_v0) >> 1)) >> MEM_W(0, D_8007FE84)) - 9;
            sp28 = temp_t7;
            if (load_float(rdram, D_80092CC0) < 1.0f) {
                frame.call(func_8002E0F0, D_80092D10, D_80092DC4, temp_t8, temp_t7);
                goto block_17;
            }
            if (!(load_float(rdram, D_80092CC0) < load_float(rdram, D_8009DD60))) {
                if (load_float(rdram, D_80092CC0) < 2.0f) {
                    frame.call(func_8002E0F0, D_80092D10, D_80092DBC, sp2C, sp28);
                    goto block_17;
                }
                if (!(load_float(rdram, D_80092CC0) < load_float(rdram, D_8009DD64))) {
                    if (load_float(rdram, D_80092CC0) < 3.0f) {
                        frame.call(func_8002E0F0, D_80092D10, D_80092DB4, sp2C, sp28);
                        goto block_17;
                    }
                    if (!(load_float(rdram, D_80092CC0) < load_float(rdram, D_8009DD68)) && load_float(rdram, D_80092CC0) < 4.0f) {
                        frame.call(func_8002E0F0, D_80092D10, D_80092DAC, sp2C, sp28);
block_17:;
                        var_v0 = MEM_W(0, D_8007E570);
                    }
                }
            }
            temp_t0 = (var_v0 - S32(D_800ABE40)) / 10288 * 4 + S32(D_800DF450);
            temp_a0 = MEM_W(0, temp_t0);
            if (temp_a0 != 0) {
                sp28 += MEM_W(0xc, var_v0) >> (MEM_W(0, D_8007FE84) + 2);
                temp_t3 = MEM_W(0, D_80092D34) & 3;
                if (temp_a0 == 1 && temp_t3 != 0) {
                    MEM_W(0, D_80092D2C) = S32(D_8007FF60);
                } else {
                    MEM_W(0, D_80092D2C) = S32(D_8007FF40);
                }
                sp18 = temp_t0;
                sp1C = temp_t3;
                frame.call(func_8002E01C, D_80092D10, D_80092DCC, sp2C - MEM_W(0, D_80092D94), sp28);
                if (MEM_W(0, temp_t0) == 2 && temp_t3 != 0) {
                    MEM_W(0, D_80092D2C) = S32(D_8007FF60);
                } else {
                    MEM_W(0, D_80092D2C) = S32(D_8007FF40);
                }
                frame.call(func_8002E01C, D_80092D10, D_80092DD4, sp2C, sp28);
            }
            MEM_W(0, D_80092D2C) = S32(D_8007FF40);
            frame.call(func_8002DD88);
        }
    }
}

extern "C" void func_8004D79C(uint8_t* rdram, recomp_context* ctx) {
    int32_t var_t0 = S32(D_800DF464);
    int32_t var_a3 = S32(D_800DF478);
    int32_t var_a2 = S32(D_800DF470);
    int32_t var_a1 = S32(D_800DF46C);
    int32_t var_a0 = S32(D_800DF468);
    int32_t var_v1 = S32(D_800DF474);
    int32_t var_v0 = 0;
    do {
        MEM_H(0, var_v1) = 0;
        MEM_H(0, var_a0) = 0;
        MEM_H(0, var_a1) = 0;
        MEM_H(0, var_a2) = 0;
        MEM_H(0, var_a3) = 0;
        MEM_H(0, var_t0) = 0;
        if (MEM_W(0, D_80092DF0) == 0) {
            MEM_W(0, S32(D_800DF480) + var_v0 * 4) = 0;
        }
        ++var_v0;
        var_v1 += 2;
        var_a0 += 2;
        var_a1 += 2;
        var_a2 += 2;
        var_a3 += 2;
        var_t0 += 2;
    } while (var_v0 != 2);
    if (MEM_W(0, D_80092DF0) == 0) {
        MEM_B(0, D_80092DE4) = 1;
        MEM_W(0, D_80092DF0) = 1;
    }
}

extern "C" void func_8004D854(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    int32_t var_s0 = 0;
    int32_t var_s2 = 0;
    int32_t var_s3 = arg0;
    do {
        if (MEM_BU(2, var_s3) & 1) {
            if (MEM_W(0, S32(D_800DF480) + var_s2) == 0) {
                const int32_t temp_s1 = S32(D_800DF460) + var_s0;
                if (MEM_BU(0, D_80092DE4) != 0) {
                    MEM_B(0, temp_s1) = 0;
                    if (S32(frame.call(wdc_motor_init, D_800AAAB0, S32(D_800AAC98) + var_s0 * 0x68, var_s0)) == 0) {
                        MEM_B(0, temp_s1) = 1;
                    }
                }
            }
        } else {
            MEM_B(0, S32(D_800DF460) + var_s0) = 0;
        }
        ++var_s0;
        var_s2 += 4;
        var_s3 += 4;
    } while (var_s0 != 2);
}

extern "C" void func_8004D968(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_v1 = S32(D_800DF480);
    int32_t var_a1 = arg0;
    do {
        const int32_t temp_t6 = MEM_BU(2, var_a1);
        var_v1 += 4;
        var_a1 += 4;
        MEM_W(-4, var_v1) = temp_t6 & 1;
    } while (var_v1 != S32(D_800DF488));
}

extern "C" void func_8004D99C(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(0, D_80092DE0) = 1;
}

extern "C" void func_8004D9B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t temp_v0 = int16_t(arg0) * 2;
    if (MEM_W(0, D_800923E8) == 0) {
        const int32_t temp_v1 = temp_v0 + S32(D_800DF464);
        if (MEM_H(0, temp_v1) == 0) {
            MEM_H(0, S32(D_800DF474) + temp_v0) = int16_t(arg1);
            MEM_H(0, S32(D_800DF468) + temp_v0) = int16_t(arg2);
            MEM_H(0, S32(D_800DF46C) + temp_v0) = int16_t(arg3);
            MEM_H(0, S32(D_800DF470) + temp_v0) = int16_t(arg4);
            MEM_H(0, S32(D_800DF478) + temp_v0) = int16_t(arg5);
            MEM_H(0, temp_v1) = 1;
        }
    }
}

extern "C" void func_8004DA58(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_a3 = 0, temp_a3 = 0, temp_f10 = 0, temp_t0 = 0, var_a3_2 = 0, var_t0 = 0, temp_v1 = 0;
    if (int16_t(arg1) != 1) {
        if ((int16_t(arg1) == 2 || int16_t(arg1) == 3) && arg2 > 1.0f) {
            temp_f10 = TRUNC_W_S(arg2 * 0.5f + 0.5f);
            var_a3 = int16_t(temp_f10);
            if (int16_t(temp_f10) >= 8) {
                var_a3 = 7;
            }
            frame.call(func_8004D9B0, int16_t(arg0), 0, 0, var_a3, 9 - var_a3, 0xA);
            return;
        }
        goto block_11;
    }
    if (arg2 >= 128.0f && arg3 > 5.0f) {
        if (MEM_H(0, D_8007E854) != -1) {
            temp_t0 = MEM_BU(0, S32(D_80092DF4) + MEM_H(0, D_8007E854) * 3);
            temp_a3 = (int16_t(TRUNC_W_S(arg2) - 0x80) >> 4) + 1;
            frame.call(func_8004D9B0, int16_t(arg0), 0, 0, int16_t(temp_a3), temp_t0, int16_t(temp_a3) + temp_t0);
        }
    } else {
block_11:;
        if (MEM_H(0, D_8007E854) != -1 && arg3 > 5.0f) {
            temp_v1 = MEM_H(0, D_8007E854) * 3 + S32(D_80092DF4);
            var_a3_2 = MEM_BU(1, temp_v1);
            var_t0 = MEM_BU(2, temp_v1);
            if (arg3 < 30.0f) {
                var_t0 = S32(int16_t(var_t0 + TRUNC_W_S((30.0f - arg3) * 0.25f)));
            }
            if (arg3 > 10.0f) {
                var_a3_2 = S32(int16_t(var_a3_2 + TRUNC_W_S((arg3 - 10.0f) * load_float(rdram, D_8009DD70))));
            }
            if (var_a3_2 != 0 && var_t0 != 0) {
                frame.call(func_8004D9B0, int16_t(arg0), 0, 0, var_a3_2, var_t0, 8);
            }
        }
    }
}

extern "C" void func_8004DCA0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_s1 = S32(D_800AAC98);
    int32_t var_s0 = 0;
    do {
        if (S32(frame.call(wdc_motor_init, D_800AAAB0, var_s1, var_s0)) == 0) {
            MEM_B(0, S32(D_800DF460) + var_s0) = 1;
            frame.call(wdc_motor_stop, var_s1);
        }
        ++var_s0;
        var_s1 += 0x68;
    } while (var_s0 != 2);
}

extern "C" void func_8004DD40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, arg0) = S32(D_800ABF5C);
}

extern "C" void func_8004DD54(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(0, D_80092EBC) = 0;
}

extern "C" void func_8004DD64(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800216D0);
    MEM_W(0, D_80099C60) = 1;
    frame.call(func_80051E18, D_80092EE8);
    frame.call(func_8006F63C, D_8009DD80);
    if (MEM_BU(0, D_80092EC8) != 0) {
        frame.call(func_8006F63C, D_8009DD88);
        frame.call(func_8005240C, D_80092EE8);
        MEM_B(0, D_80092EC8) = 0;
        frame.call(func_80019EC4, D_80092360, D_80092E18, 0xA0);
        MEM_B(0, D_80092EBC) = 0;
    }
    frame.call(func_80051FA8, D_80092EE8);
}

extern "C" void func_8004DE04(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(0, D_80080D90) = 3;
    frame.call(func_800362EC, D_800821B0, 0x927C0);
    int32_t var_s4 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        int32_t var_s0 = S32(D_800BA7F0);
        do {
            MEM_W(0, var_s0) = frame.call(func_8003C9DC, 0xD800);
            frame.call(func_80031640, var_s0, 0, 0, 0);
            frame.call(func_80030AB0, var_s0);
            ++var_s4;
            var_s0 += 0x18A0;
        } while (var_s4 < MEM_W(0, D_80080D90));
        var_s4 = 0;
    }
    frame.call(func_8003604C, D_800821B0, 0xA);
    frame.call(func_800350CC, D_800821B0, 0);
    frame.call(func_8002BB00, 0);
    frame.call(func_80031A14, D_800821B0);
    int32_t var_v0 = MEM_W(0, D_80080D90);
    if (var_v0 > 0) {
        int32_t var_s0_2 = S32(D_800BA7F0);
        do {
            frame.call(func_800301E4, var_s0_2, var_v0 - var_s4 - 1);
            frame.call(func_80030124, var_s0_2);
            var_v0 = MEM_W(0, D_80080D90);
            ++var_s4;
            var_s0_2 += 0x18A0;
        } while (var_s4 < var_v0);
        var_s4 = 0;
    }
    MEM_W(0, D_8008059C) = 0;
    MEM_W(0, D_8007DF70) = 1;
    MEM_W(0, D_8007DF74) = 1;
    MEM_W(0, D_8007DF6C) = 1;
    MEM_W(0, D_8007D808) = 1;
    MEM_W(0, D_8007D7F4) = 1;
    MEM_W(0, D_8007DF78) = 1;
    MEM_W(0, D_8007DF84) = 0;
    frame.call(func_80011870);
    if (MEM_W(4, MEM_W(0, D_8007D764)) < 0x1E0) {
        if (MEM_W(0, D_800923E4) == 0x11) {
            frame.call(func_80019E28, MEM_W(0, D_8007D748) + 0x4B000, 0, 0x12E80);
            frame.call(func_80019E28, MEM_W(0, D_8007D748) + 0x5DE80, 0xFF, 0x25580);
            frame.call(func_80019E28, MEM_W(0, D_8007D748) + 0x83180, 0, 0x12E80);
            frame.call(func_8006F1E0);
            frame.call(func_800011D0, 3);
            frame.call(func_80019EC4, MEM_W(0, D_8007D748), MEM_W(0, D_8007D748) + 0x4B000, 0x4B000);
            frame.call(func_8006F1E0);
        } else {
            frame.call(func_80019E28, MEM_W(0, D_8007D748), 0, 0x96000);
            frame.call(func_8006F1E0);
            frame.call(func_800011D0, 3);
        }
    }
    MEM_W(0, D_8007E5B4) = 0;
    MEM_W(0, D_8007E5B8) = 1;
    frame.call(func_8000FBE0, 3, 1);
    int32_t var_s1 = S32(D_800ABF5C);
    int32_t var_s2 = S32(D_800ABE40);
    int32_t var_s3 = S32(D_800ABE30);
    int32_t var_s0_3 = S32(D_800BA7F0);
    do {
        MEM_W(0, var_s3) = var_s4;
        frame.call(func_8000FAE8, var_s2, var_s0_3);
        frame.call(func_8000F9A4, var_s2, 3);
        frame.call(func_800120A0, var_s1, 1.55f);
        frame.call(func_800121A8, var_s1, 0.0f, 1.8f, 0);
        frame.call(func_800122D4, var_s1, 4.0f);
        frame.call(func_80012324, var_s1, 2.0f);
        ++var_s4;
        var_s0_3 += 0x18A0;
        var_s3 += 4;
        var_s2 += 0x2830;
        var_s1 += 0x2830;
    } while (var_s4 != 2);
    frame.call(func_80012080, D_800ABF5C, D_80094F44);
    frame.call(func_8002ABE4);
    frame.call(func_8002CB0C, 0, 0);
    if (MEM_W(0, D_8007FE14) == 0) {
        do {
            frame.call(func_800025D8);
        } while (MEM_W(0, D_8007FE14) == 0);
    }
    frame.call(func_8001620C, D_800DF490, MEM_W(0x5c, MEM_W(0, D_800821B0)), 0, 0.0f);
}

extern "C" void func_8004E19C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_8007ED78) = 0;
    frame.call(func_8000351C, D_800B7400);
    if (MEM_W(0, D_80099828) != 8) {
        int32_t var_v0 = MEM_W(0, D_800B7400);
        if (var_v0 & 0x2000) {
            frame.call(func_800032B0, D_800B7400, 0x2000);
            frame.call(func_80052CC4, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 0x400) {
            frame.call(func_800032B0, D_800B7400, 0x400);
            frame.call(func_80052B54, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 0x100) {
            frame.call(func_800032B0, D_800B7400, 0x100);
            frame.call(func_80052B24, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 0x800) {
            frame.call(func_800032B0, D_800B7400, 0x800);
            frame.call(func_80052B84, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 0x200) {
            frame.call(func_800032B0, D_800B7400, 0x200);
            frame.call(func_80052BB4, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 4 && !(var_v0 & 0xA)) {
            frame.call(func_800032B0, D_800B7400, 4);
            frame.call(func_80052EF8, D_80092EE8);
            frame.call(func_80052B84, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 1 && !(var_v0 & 0xA)) {
            frame.call(func_800032B0, D_800B7400, 1);
            frame.call(func_80052F7C, D_80092EE8);
            frame.call(func_80052BB4, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 2) {
            frame.call(func_800032B0, D_800B7400, 2);
            frame.call(func_80052D84, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 8) {
            frame.call(func_800032B0, D_800B7400, 8);
            frame.call(func_80052E3C, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 0x4000) {
            frame.call(func_800032B0, D_800B7400, 0x4000);
            frame.call(func_80052BE4, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 0x8000) {
            frame.call(func_800032B0, D_800B7400, 0x8000);
            if (MEM_W(0, D_80099828) == 4 || MEM_W(0, D_80099828) == 0x1D || MEM_W(0, D_80099828) == 0x26 || MEM_W(0, D_80099828) == 0x2A) {
                frame.call(func_800692A0, D_80097D00);
                frame.call(func_800526F4, D_80092EE8);
            } else {
                frame.call(func_80052CA0, D_80092EE8);
            }
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 0x10) {
            frame.call(func_800032B0, D_800B7400, 0x10);
            frame.call(func_800526F4, D_80092EE8);
            var_v0 = MEM_W(0, D_800B7400);
        }
        if (var_v0 & 0x20) {
            frame.call(func_800032B0, D_800B7400, 0x20);
            frame.call(func_80052914, D_80092EE8);
        }
    }
    if (MEM_W(0, D_80099828) == 8 || MEM_W(0, D_80099828) == 2 || MEM_W(0, D_80099828) == 4 || MEM_W(0, D_80099828) == 3) {
        frame.call(func_8000351C, D_800B747C);
        int32_t var_v0_2 = MEM_W(0, D_800B747C);
        if (var_v0_2 & 0x800) {
            frame.call(func_800032B0, D_800B747C, 0x800);
            frame.call(func_80052B84, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 0x2000) {
            frame.call(func_800032B0, D_800B747C, 0x2000);
            frame.call(func_80052CC4, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 0x200) {
            frame.call(func_800032B0, D_800B747C, 0x200);
            frame.call(func_80052BB4, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 0x400) {
            frame.call(func_800032B0, D_800B747C, 0x400);
            frame.call(func_80052B54, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 0x100) {
            frame.call(func_800032B0, D_800B747C, 0x100);
            frame.call(func_80052B24, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 4 && !(var_v0_2 & 0xA)) {
            frame.call(func_800032B0, D_800B747C, 4);
            frame.call(func_80052B84, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 1 && !(var_v0_2 & 0xA)) {
            frame.call(func_800032B0, D_800B747C, 1);
            frame.call(func_80052BB4, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 2) {
            frame.call(func_800032B0, D_800B747C, 2);
            frame.call(func_80052D84, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 8) {
            frame.call(func_800032B0, D_800B747C, 8);
            frame.call(func_80052E3C, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 0x8000) {
            frame.call(func_800032B0, D_800B747C, 0x8000);
            frame.call(func_80052CA0, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 0x10) {
            frame.call(func_800032B0, D_800B747C, 0x10);
            frame.call(func_800526F4, D_80092EE8);
            var_v0_2 = MEM_W(0, D_800B747C);
        }
        if (var_v0_2 & 0x20) {
            frame.call(func_800032B0, D_800B747C, 0x20);
            frame.call(func_80052914, D_80092EE8);
        }
    }
}

extern "C" void func_8004E6E8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_v0 = MEM_W(0, D_80080D90);
    int32_t var_s0 = S32(D_800BA7F0);
    int32_t var_s1 = 0;
    if (var_v0 > 0) {
        do {
            if (MEM_W(0x9fc, var_s0) != 0) {
                frame.call(func_8000D8F8, var_s0);
                var_v0 = MEM_W(0, D_80080D90);
            }
            ++var_s1;
            var_s0 += 0x18A0;
        } while (var_s1 < var_v0);
    }
    frame.call(func_80001F1C);
}

extern "C" void func_8004E758(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_s0 = S32(D_800BA7F0);
    int32_t var_s1 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            frame.call(func_800308A4, var_s0);
            ++var_s1;
            var_s0 += 0x18A0;
        } while (var_s1 < MEM_W(0, D_80080D90));
    }
    int32_t var_s0_2 = S32(D_800ABE30);
    do {
        frame.call(func_800301F0, S32(D_800BA7F0) + MEM_W(0, var_s0_2) * 0x18A0, 0);
        frame.call(func_800302B4, S32(D_800BA7F0) + MEM_W(0, var_s0_2) * 0x18A0, 0);
        var_s0_2 += 4;
    } while (U32(var_s0_2) < U32(S32(D_800ABE38)));
    const int32_t result1 = frame.call(func_80052FFC, D_80092EE8);
    const int32_t result2 = frame.call(func_800598E8, result1);
    frame.call(func_8005BB74, result2);
    int32_t var_s0_3 = S32(D_800BA7F0);
    int32_t var_s1_2 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            frame.call(func_800308CC, var_s0_3);
            frame.call(func_800302E0, var_s0_3);
            frame.call(func_800303C8, var_s0_3);
            frame.call(func_800304A8, var_s0_3);
            frame.call(func_80030528, var_s0_3);
            frame.call(func_800309FC, var_s0_3);
            ++var_s1_2;
            var_s0_3 += 0x18A0;
        } while (var_s1_2 < MEM_W(0, D_80080D90));
    }
    frame.call(func_8000E1F4, D_800ABE40, 0);
}

extern "C" void func_8004E8BC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8003C9A4);
    frame.call(func_80025378, 0x38000, 0x38000, 0x8000);
    frame.call(func_800021B8);
    frame.call(func_8004DE04);
    MEM_W(0, D_8007D790) = 0;
    frame.call(func_8004DD64);
    const int32_t sp18 = frame.call(func_8003C940);
    const int32_t result1 = frame.call(func_8003C940);
    frame.call(func_8006F63C, D_8009DD90, sp18, result1);
    MEM_W(0, D_8007DF40) = 0;
    MEM_W(0, D_80094F90) = 0;
    MEM_W(0, D_8007D848) = S32(0x8004e950);
}

extern "C" void func_8004EEB0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_v1 = 0;
    if (arg0 >= 0xB) {
        var_v1 = 0xFF;
    } else {
        var_v1 = arg0 * 0xFF / 10;
    }
    const int32_t sp2C = var_v1;
    frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
    frame.call(func_80024364, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)), 0, 0, 0, var_v1);
}

extern "C" void func_8004EF44(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_v1 = 0;
    if (S32(frame.call(func_800525E0, D_80092EE8)) >= 0x15) {
        var_v1 = 0xFF;
    } else {
        const int32_t result1 = frame.call(func_800525E0, D_80092EE8);
        var_v1 = (result1 * 0xFF - 0x9F6) / 10;
    }
    const int32_t sp2C = var_v1;
    frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
    frame.call(func_80024364, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)), 0, 0, 0, var_v1);
}

extern "C" void func_8004EFF4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_v1 = 0;
    if (MEM_W(0, D_80092ECC) >= 0x15) {
        var_v1 = 0;
    } else {
        var_v1 = 0xFF - MEM_W(0, D_80092ECC) * 0xFF / 20;
    }
    const int32_t sp2C = var_v1;
    frame.call(func_800245AC, 0, 0x78, MEM_W(0, MEM_W(0, D_8007D75C)), 0xF0);
    frame.call(func_80024364, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)), 0, 0, 0, var_v1);
}

extern "C" void func_8004F09C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_v1 = 0;
    if (MEM_W(0, D_80092ECC) >= 0x15) {
        var_v1 = 0;
    } else {
        var_v1 = 0xFF - MEM_W(0, D_80092ECC) * 0xFF / 20;
    }
    const int32_t sp2C = var_v1;
    frame.call(func_800245AC, 0, 0x78, MEM_W(0, MEM_W(0, D_8007D75C)), 0xF0);
    frame.call(func_80024364, 0, 0x78, MEM_W(0, MEM_W(0, D_8007D75C)), 0xF0, 0xFF, 0xFF, 0xFF, var_v1);
}

extern "C" void func_8004F150(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_v0 = 0, temp_a0 = 0, temp_v1 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, var_t4 = 0;
    uint32_t var_a1 = 0;
    frame.call(func_800216D0);
    do {
        frame.call(func_80024038);
        frame.call(func_80024094);
        frame.call(func_80024D38);
        frame.call(func_800245AC, 0, 0, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)));
        frame.call(func_8002430C, 0, 0, 0);
        frame.call(func_80024FCC);
    } while (MEM_W(0, D_8007EDC0) == 0);
    frame.call(func_800252D0);
    frame.call(func_80019E28, D_803F0400, 0, 0x4000);
    frame.call(func_8002CD34);
    frame.call(func_80001D70, S32(0x800369e0));
    var_a1 = U32(MEM_W(0, D_800923E4));
    MEM_W(0, D_80099C60) = MEM_BU(0, D_80099981) == 0x4C;
    if (var_a1 != 0xA && var_a1 != 0x11) {
        temp_a0 = MEM_W(0, S32(D_80092ED0) + MEM_W(0, D_80092EE4) * 4);
        ++MEM_W(0, D_80092EE4);
        frame.call(func_80044130, temp_a0);
        MEM_W(0, D_80092EE4) = MEM_W(0, D_80092EE4) % 5;
        var_a1 = U32(MEM_W(0, D_800923E4));
    }
    frame.call(func_8006F63C, D_8009DDCC, var_a1);
    switch (U32(MEM_W(0, D_800923E4))) {
    case 7:
        MEM_W(0, D_80099828) = 0;
        break;
    case 10:
        var_t4 = 0x17;
block_20:;
        MEM_W(0, D_80099828) = var_t4;
        break;
    case 0:
        MEM_W(0, D_80099828) = 0x17;
        break;
    case 1:
        MEM_W(0, D_80099828) = 0x17;
        break;
    case 2:
        MEM_W(0, D_80099828) = 0x2B;
        break;
    case 3:
        MEM_W(0, D_80099828) = 0x24;
        break;
    case 4:
        MEM_W(0, D_80099828) = 2;
        break;
    case 5:
        MEM_W(0, D_80099828) = 0x1E;
        break;
    case 8:
        MEM_W(0, D_80099828) = 9;
        break;
    case 9:
        MEM_W(0, D_80099828) = 0x12;
        break;
    case 11:
    case 15:
    case 16:
        MEM_W(0, D_80099828) = 0xC;
        break;
    case 17:
        frame.call(func_80044130, 6);
    case 18:
    case 19:
        var_t4 = 0x2C;
        goto block_20;
    }
    MEM_B(0, D_80092EBC) = 1;
    var_v0 = S32(D_80092360);
    do {
        temp_v1 = MEM_W(8, var_v0);
        if (temp_v1 < 0 || temp_v1 >= 0x23) {
            MEM_W(8, var_v0) = 0;
        }
        temp_v1_2 = MEM_W(0xc, var_v0);
        if (temp_v1_2 < 0 || temp_v1_2 >= 0x23) {
            MEM_W(0xc, var_v0) = 0;
        }
        temp_v1_3 = MEM_W(0x10, var_v0);
        if (temp_v1_3 < 0 || temp_v1_3 >= 0x23) {
            MEM_W(0x10, var_v0) = 0;
        }
        temp_v1_4 = MEM_W(0x14, var_v0);
        if (temp_v1_4 < 0 || temp_v1_4 >= 0x23) {
            MEM_W(0x14, var_v0) = 0;
        }
        var_v0 += 0x10;
    } while (var_v0 != S32(D_80092380));
}

extern "C" void func_8004F400(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_a1 = arg1;
    int32_t var_v1 = MEM_BU(0, var_a1);
    int32_t var_v0 = 0;
    if (var_v1 != 0) {
        do {
            MEM_B(0, arg0 + var_v0) = var_v1;
            var_v1 = MEM_BU(1, var_a1);
            var_v0 = (var_v0 + 1) & 0xFF;
            ++var_a1;
        } while (var_v1 != 0);
    }
    MEM_B(0, arg0 + var_v0) = 0;
}

extern "C" void func_8004F43C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t result1 = frame.call(func_800020B0, 0x9B2890);
    MEM_W(0, D_800DF580) = frame.call(func_8003C9DC, result1);
    const int32_t result2 = frame.call(func_8003C9DC, 0x9B2890 - 0x9B27F0);
    frame.call(func_8006CA34, D_800DF588, result2);
    frame.call(func_80002200, MEM_W(0, D_800DF580), 0x9B2890, 0);
    const int32_t result3 = frame.call(func_8006CA28, D_800DF588);
    frame.call(func_80002060, result3, 0x9B27F0, 0x9B2890, 0);
    frame.call(func_8006C910, D_800DF588, 0x130, 1, 1);
    frame.call(func_8006C9C4, D_800DF588, 0xA, 0x14, 0x38);
}

extern "C" void func_8004F508(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x30);
    int32_t sp24 = 0, var_s1 = 0;
    MEM_W(0, arg0) = 1;
    MEM_W(0x1c, arg0) = arg3;
    MEM_W(0x14, arg0) = arg4;
    MEM_W(0x18, arg0) = arg4;
    MEM_W(0x20, arg0) = arg2;
    if (arg2 != 0) {
        var_s1 = arg0 + 0x24;
        if (arg2 != 2) {
            var_s1 = arg0 + 0x24;
        } else {
            frame.call(func_80050C7C, var_s1, arg1);
            const int32_t temp_a0 = arg0 + 0x12C;
            sp24 = temp_a0;
            frame.call(func_8006CA34, temp_a0, MEM_W(0, D_800DF580));
            frame.call(func_8006C910, temp_a0, 0x10, 0x12, 1);
        }
    } else {
        var_s1 = arg0 + 0x24;
        frame.call(func_80050B40, var_s1, 0x13, arg1);
        const int32_t temp_a0_2 = arg0 + 0x12C;
        sp24 = temp_a0_2;
        frame.call(func_8006CA34, temp_a0_2, MEM_W(0, D_800DF580));
        frame.call(func_8006C910, temp_a0_2, 0x10, 0x12, 1);
    }
    frame.call(func_8004F8B4, arg0);
    const int32_t result1 = frame.call(func_80050F64, var_s1);
    MEM_W(4, arg0) = 0x138 / result1 + 2;
    const int32_t result2 = frame.call(func_80050F64, var_s1);
    MEM_W(0xc, arg0) = -result2;
    MEM_B(0x128, arg0) = 0;
}

extern "C" void func_8004F63C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_B(0x128, arg0) = int8_t(arg1 & 0xFF);
}

extern "C" void func_8004F654(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = MEM_BU(0x128, arg0);
}

extern "C" void func_8004F660(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8004F400, arg0 + arg2 * 0x14 + 0x5C, arg1);
}

extern "C" void func_8004F694(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_s1 = 0;
    MEM_W(0x20, arg0) = arg2;
    if (arg2 != 0) {
        var_s1 = arg0 + 0x24;
        if (arg2 != 2) {
            var_s1 = arg0 + 0x24;
        } else {
            frame.call(func_80050C7C, var_s1, arg1);
        }
    } else {
        var_s1 = arg0 + 0x24;
        frame.call(func_80050B40, var_s1, 0x13, arg1);
    }
    frame.call(func_8004F8B4, arg0);
    const int32_t result1 = frame.call(func_80050F64, var_s1);
    MEM_W(0xc, arg0) = -result1;
    if (S32(frame.call(func_80050F64, var_s1)) != 0) {
        const int32_t result2 = frame.call(func_80050F64, var_s1);
        MEM_W(4, arg0) = 0x138 / result2 + 2;
    } else {
        MEM_W(4, arg0) = 0xA;
    }
    MEM_W(8, arg0) = MEM_W(4, arg0);
}

extern "C" void func_8004F7B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, arg0) = 1;
    MEM_W(0x124, arg0) = arg1;
    MEM_W(0x10, arg0) = 5;
}

extern "C" void func_8004F7D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0xc, arg0) += MEM_W(0, arg0);
    if (MEM_W(0x10, arg0) != 0) {
        frame.call(func_8004FB80, arg0);
    }
    if (MEM_W(0xc, arg0) > 0) {
        const int32_t result1 = frame.call(func_80050F64, arg0 + 0x24);
        MEM_W(0xc, arg0) -= result1;
    }
}

extern "C" void func_8004F894(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x10, arg0) = 3;
}

extern "C" void func_8004F8A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0x10, arg0) = 4;
}

extern "C" void func_8004F8B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_80099AF0) == 1) {
        frame.call(func_8006C9C4, arg0 + 0x12C, 0x4E, 0x6F, 0xB2);
        frame.call(func_80050FC4, arg0 + 0x24, 0x4E, 0x6F, 0xB2);
        frame.call(func_8006C9C4, D_800DF588, 0xA, 0x14, 0x38);
        return;
    }
    frame.call(func_8006C9C4, arg0 + 0x12C, 0xC8, 0x78, 0x5A);
    frame.call(func_80050FC4, arg0 + 0x24, 0xC8, 0x78, 0x5A);
    frame.call(func_8006C9C4, D_800DF588, 5, 5, 5);
}

extern "C" void func_8004F978(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    int32_t var_s4 = 0;
    const int32_t temp_s7 = arg0 + 0x24;
    if (MEM_W(4, arg0) != 0) {
        const int32_t temp_s3 = frame.call(func_80050F64, temp_s7);
        frame.call(func_80050F70, temp_s7);
        if (MEM_W(0x20, arg0) == 2) {
            var_s4 = MEM_W(0x14, arg0);
        } else {
            var_s4 = MEM_W(0x14, arg0) + 0x14;
        }
        if (MEM_W(0x1c, arg0) == 0) {
            int32_t var_v0 = MEM_W(8, arg0);
            int32_t var_s2 = 0;
            int32_t var_v1 = 0;
            if (var_v0 > 0) {
                do {
                    int32_t var_s0 = -temp_s3 - MEM_W(0xc, arg0) + temp_s3 * var_v1;
                    if (MEM_W(0x10, arg0) == 2) {
                        var_s0 += (MEM_W(4, arg0) - var_v0) * temp_s3;
                    }
                    frame.call(func_80051028, temp_s7, var_s0, var_s4);
                    if (MEM_W(0x20, arg0) != 0) {
                        frame.call(func_8006CCD4, arg0 + 0x12C, var_s0 + temp_s3 - 0x1C, var_s4, (MEM_W(0x1c, arg0) == 1) & 0xFF, 0);
                    }
                    var_v0 = MEM_W(8, arg0);
                    var_v1 = (var_s2 + 1) & 0xFF;
                    var_s2 = var_v1;
                } while (var_v1 < var_v0);
            }
        } else {
            int32_t var_v0_2 = MEM_W(8, arg0);
            int32_t var_s2_2 = 0;
            int32_t var_v1_2 = 0;
            if (var_v0_2 > 0) {
                do {
                    int32_t var_s0_2 = MEM_W(0xc, arg0) + temp_s3 * var_v1_2;
                    if (MEM_W(0x10, arg0) == 1) {
                        var_s0_2 += (MEM_W(4, arg0) - var_v0_2) * temp_s3;
                    }
                    frame.call(func_80051028, temp_s7, var_s0_2, var_s4);
                    if (MEM_W(0x20, arg0) != 0) {
                        frame.call(func_8006CCD4, arg0 + 0x12C, var_s0_2 + temp_s3 - 0x1C, var_s4, (MEM_W(0x1c, arg0) == 1) & 0xFF, 0);
                    }
                    var_v0_2 = MEM_W(8, arg0);
                    var_v1_2 = (var_s2_2 + 1) & 0xFF;
                    var_s2_2 = var_v1_2;
                } while (var_v1_2 < var_v0_2);
            }
        }
    }
}

extern "C" void func_8004FB80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v1 = 0;
    temp_v0 = MEM_W(0x10, arg0);
    if (temp_v0 != 0) {
        if (temp_v0 != 3) {
            if (temp_v0 != 4) {
                if (temp_v0 == 5) {
                    temp_v0_2 = MEM_W(0x14, arg0);
                    if (temp_v0_2 < MEM_W(0x18, arg0) + 0x2C) {
                        MEM_W(0x14, arg0) = temp_v0_2 + 7;
                        return;
                    }
                    frame.call(func_8004F694, arg0, arg0 + MEM_W(0x124, arg0) * 0x14 + 0x5C, MEM_W(0x20, arg0));
                    MEM_W(0x10, arg0) = 4;
                    return;
                }
                goto block_13;
            }
            temp_v1 = MEM_W(0x18, arg0);
            temp_v0_3 = MEM_W(0x14, arg0);
            if (temp_v1 < temp_v0_3) {
                MEM_W(0x14, arg0) = temp_v0_3 - 4;
                return;
            }
            MEM_W(0x14, arg0) = temp_v1;
            MEM_W(0x10, arg0) = 0;
            return;
        }
        temp_v0_4 = MEM_W(0x14, arg0);
        if (temp_v0_4 < MEM_W(0x18, arg0) + 0x2C) {
            MEM_W(0x14, arg0) = temp_v0_4 + 4;
            return;
        }
        MEM_W(0x10, arg0) = 0;
        return;
    }
block_13:;
    frame.call(func_8006F63C, D_8009DE30);
}

extern "C" void func_8004FC70(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t result1 = frame.call(func_800020B0, 0x9DA590);
    MEM_W(0, D_800DF5B8) = frame.call(func_8003C9DC, result1);
    const int32_t result2 = frame.call(func_800020B0, 0x9DA590);
    MEM_W(0, D_800DF5BC) = frame.call(func_8003C9DC, result2);
    MEM_W(0, D_800DF5B0) = frame.call(func_8003C9DC, 0x9FA6A0 - 0x9FA4A0);
    MEM_W(0, D_800DF5B4) = frame.call(func_8003C9DC, 0x9F9310 - 0x9F9110);
    const int32_t result3 = frame.call(func_800020B0, 0x9B52E0);
    frame.call(func_8006C928, D_800DF5C0, result3);
}

extern "C" void func_8004FD1C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80002060, MEM_W(0, D_800DF5B0), 0x9F9110, 0x9F9310, 0);
    frame.call(func_80002060, MEM_W(0, D_800DF5B4), 0x9FA4A0, 0x9FA6A0, 0);
    frame.call(func_8006C958, D_800DF5C0, 0x9B52E0);
    frame.call(func_8006C910, D_800DF5C0, 8, 8, 4);
    frame.call(func_8006CA1C, D_800DF5C0, MEM_W(0, D_800DF5B0));
    frame.call(func_8006CA34, arg0, MEM_W(0, D_800DF5B8));
    frame.call(func_8006C910, arg0, 0x130, 0x3C, 4);
    frame.call(func_8006CA1C, arg0, MEM_W(0, D_800DF5B0));
    frame.call(func_8006C9C4, arg0, 0x14, 4, 8);
    frame.call(func_8006CA40, arg0, 1);
    frame.call(func_8006C9C4, arg0, 0x14, 4, 8);
    frame.call(func_8006CA40, D_800DF5C0, 1);
    MEM_W(0x64, arg0) = 0;
    MEM_W(0x68, arg0) = 0xFF;
    MEM_W(0x74, arg0) = arg1;
}

extern "C" void func_8004FE4C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_8006CA34, arg0, MEM_W(0, S32(D_800DF5B8) + MEM_W(0x74, arg0) * 4));
    if (MEM_W(0x74, arg0) != 0) {
        MEM_W(0x58, arg0) = 0xAF;
    } else {
        MEM_W(0x58, arg0) = 5;
    }
    MEM_B(0x5c, arg0) = 0;
    MEM_B(0x5d, arg0) = 0;
    if (arg1 >= 0x39) {
        frame.call(func_8006F63C, D_8009DE60);
    }
    const int32_t temp_v0 = arg1 * 8 + S32(D_80094FA0);
    int32_t sp24 = temp_v0;
    frame.call(func_8006C958, arg0, MEM_W(0, temp_v0));
    if (MEM_BU(4, temp_v0) != 0) {
        frame.call(func_8006CA1C, arg0, MEM_W(0, D_800DF5B0));
    } else {
        frame.call(func_8006CA1C, arg0, MEM_W(0, D_800DF5B4));
    }
    if (arg1 == 0x15) {
        frame.call(func_8006C958, D_800DF5C0, 0x9B52E0);
        frame.call(func_8006CA1C, D_800DF5C0, MEM_W(0, D_800DF5B0));
        const int32_t temp_a0 = arg0 + 0x20;
        sp24 = temp_a0;
        frame.call(func_80050BDC, temp_a0, 0xE, D_8009DE88, 0);
        frame.call(func_80050FC4, temp_a0, 0x8F, 0xB2, 0xCC);
    }
    if (arg1 == 0x14) {
        sp24 = arg0 + 0x20;
        frame.call(func_8006C958, D_800DF5C0, 0x9B5330);
        frame.call(func_8006CA1C, D_800DF5C0, MEM_W(0, D_800DF5B4));
        frame.call(func_80050BDC, sp24, 0xE, D_8009DE8C, 0);
        frame.call(func_80050FC4, sp24, 0xE6, 0x8A, 0x8A);
    }
    if (arg1 == 0x19) {
        frame.call(func_8006C958, D_800DF5C0, 0x9B52E0);
        frame.call(func_8006CA1C, D_800DF5C0, MEM_W(0, D_800DF5B0));
    }
    MEM_W(0x6c, arg0) = arg1;
}
