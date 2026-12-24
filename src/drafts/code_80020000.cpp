#include "drafts.h"

extern "C" void func_80020120(uint8_t* rdram, recomp_context* ctx) {
    int32_t var_v0 = 0, var_v1 = 0;
    var_v0 = S32(D_800B20D0);
    var_v1 = 0;
loop_1:;
    if (MEM_H(4, var_v0) == -1) {
        ctx->r2 = int16_t(var_v1);
        return;
    }
    if (MEM_H(0x10, var_v0) == -1) {
        ctx->r2 = int16_t(var_v1 + 1);
        return;
    }
    if (MEM_H(0x1c, var_v0) == -1) {
        ctx->r2 = int16_t(var_v1 + 2);
        return;
    }
    if (MEM_H(0x28, var_v0) == -1) {
        ctx->r2 = int16_t(var_v1 + 3);
        return;
    }
    var_v1 += 4;
    var_v0 += 0x30;
    if (var_v1 == 0x10) {
        ctx->r2 = -1;
        return;
    }
    goto loop_1;
}

extern "C" void func_800201BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    float sp8 = 0, sp4 = 0, temp_f12 = 0, temp_f2 = 0, var_f0 = 0, var_f0_2 = 0, var_f12 = 0, var_f14 = 0, var_f2 = 0, var_f2_2 = 0;
    int32_t var_v0 = 0, temp_t4 = 0, temp_v1_2 = 0, var_t1 = 0, var_t3 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_v0 = 0, temp_v1 = 0, temp_v1_3 = 0;
    var_v0 = -1;
    if (MEM_BU(0, D_8007E838) < 4) {
        temp_v1 = MEM_W(0xb7c, arg0);
        if (temp_v1 != 0) {
            temp_v0 = MEM_BU(0xb, temp_v1);
            switch (temp_v0) {
            case 13:
                var_v0 = 0x4D;
block_12:;
                temp_f12 = load_float(rdram, arg0, 0x3a4);
                if (temp_f12 > 2.0f) {
                    var_f0 = (temp_f12 - 2.0f) * 245.0f;
                    temp_v1_2 = MEM_W(0x74, MEM_W(0, D_8007E570));
                    temp_f2 = (load_float(rdram, arg0, 0xa08) - 800.0f) * load_float(rdram, D_8009A9DC);
                    if (temp_v1_2 == 0 || temp_v1_2 == 1) {
                        var_f2 = temp_f2 + 90112.0f;
                        var_f0 *= load_float(rdram, D_8009A9E0);
                    } else {
                        var_f2 = temp_f2 + 98304.0f;
                    }
                    temp_a1 = MEM_HU(0xa12, arg0);
                    var_f12 = float(temp_a1);
                    if (temp_a1 < 0) {
                        var_f12 += 4294967296.0f;
                    }
                    if (var_f0 <= var_f12) {
                        var_f14 = var_f12 - var_f0;
                    } else {
                        var_f14 = -(var_f12 - var_f0);
                    }
                    if (var_f14 > 3072.0f) {
                        if (var_f12 < var_f0) {
                            var_f0 = float(temp_a1 + 0xC00);
                        } else {
                            var_f0 = float(temp_a1 - 0xC00);
                        }
                    }
                    MEM_H(0xa10, arg0) = var_v0;
                    var_t1 = S32(wdc::guest::to_unsigned(var_f0));
                    MEM_H(0xa12, arg0) = uint16_t(var_t1);
                    var_t3 = S32(wdc::guest::to_unsigned(var_f2));
                    MEM_W(0xa14, arg0) = var_t3;
                    sp4 = var_f2;
                    sp8 = var_f0;
                } else {
                    var_v0 = -1;
                    if (MEM_H(0xa10, arg0) == -1) {
                    } else {
                        goto block_40;
                    }
                }
                goto block_48;
            case 19:
                var_v0 = 0x4E;
                goto block_12;
            case 22:
                var_v0 = 0x4F;
                goto block_12;
            case 2:
                if (MEM_H(0xa10, arg0) != -1) {
                    goto block_40;
                }
                break;
            }
        } else {
            if (MEM_H(0xa10, arg0) != -1) {
block_40:;
                temp_a1_2 = MEM_HU(0xa12, arg0);
                var_v0 = MEM_H(0xa10, arg0);
                var_f0_2 = float(temp_a1_2);
                if (temp_a1_2 < 0) {
                    var_f0_2 += 4294967296.0f;
                }
                temp_t4 = MEM_W(0xa14, arg0);
                var_f2_2 = float(temp_t4);
                if (temp_t4 < 0) {
                    var_f2_2 += 4294967296.0f;
                }
                if (var_f0_2 > 3072.0f) {
                    MEM_H(0xa12, arg0) = uint16_t(temp_a1_2 - 0xC00);
                    sp4 = var_f2_2;
                } else {
                    MEM_H(0xa10, arg0) = -1;
                    MEM_H(0xa12, arg0) = 0U;
                    sp4 = var_f2_2;
                }
                sp8 = var_f0_2;
            }
block_48:;
            if (var_v0 != -1) {
                temp_v1_3 = MEM_BU(0, D_8007E838) * 0xC + S32(D_800B2190);
                MEM_H(4, temp_v1_3) = var_v0;
                MEM_W(0, temp_v1_3) = 0;
                MEM_H(6, temp_v1_3) = int16_t(TRUNC_W_S(sp8));
                MEM_W(8, temp_v1_3) = TRUNC_W_S(sp4);
                MEM_W(0, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = temp_v1_3;
                MEM_H(8, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = 6;
                MEM_W(4, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = MEM_W(0, D_8007E570);
                ++MEM_B(0, D_8007E834);
                ++MEM_B(0, D_8007E838);
            }
        }
    }
}

extern "C" void func_800205F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    float temp_f0 = 0, var_f12 = 0, var_f2 = 0;
    int32_t var_v1 = 0, temp_a0 = 0;
    if (MEM_BU(0, D_8007E838) < 4) {
        temp_f0 = load_float(rdram, arg0, 0x3a4);
        if (!(temp_f0 < 2.0f)) {
            var_v1 = -1;
            var_f12 = 131072.0f;
            var_f2 = (temp_f0 - 2.0f) * 163.0f;
            if (var_f2 > 8192.0f) {
                var_f2 = 8192.0f;
            }
            switch (MEM_H(0, D_8007E854)) {
            case 0:
                var_v1 = 0x74;
                break;
            case 1:
                var_v1 = 0x75;
                break;
            case 2:
                var_v1 = 0x73;
                break;
            case 3:
                var_f2 *= 1.75f;
                var_v1 = 0x76;
                var_f12 = 131072.0f + 32768.0f;
                break;
            case 4:
                var_v1 = 0x77;
                break;
            case 5:
                var_v1 = 0x78;
                var_f2 *= 1.75f;
                break;
            }
            if (var_v1 != -1) {
                temp_a0 = MEM_BU(0, D_8007E838) * 0xC + S32(D_800B2190);
                MEM_H(4, temp_a0) = var_v1;
                MEM_W(0, temp_a0) = 0;
                MEM_H(6, temp_a0) = int16_t(TRUNC_W_S(var_f2));
                MEM_W(8, temp_a0) = TRUNC_W_S(var_f12);
                MEM_W(0, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = temp_a0;
                MEM_H(8, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = 6;
                MEM_W(4, MEM_W(0, D_8007E85C) + MEM_BU(0, D_8007E834) * 0x14) = MEM_W(0, D_8007E570);
                ++MEM_B(0, D_8007E834);
                ++MEM_B(0, D_8007E838);
            }
        }
    }
}

extern "C" void func_800207AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x38);
    int16_t sp32 = 0;
    int32_t sp20 = 0, temp_t2 = 0, temp_v0 = 0, temp_v0_2 = 0, var_a1 = 0, var_a1_2 = 0, var_a1_3 = 0, var_a1_4 = 0, var_a1_5 = 0, var_a2 = 0, var_a2_2 = 0, var_a3 = 0, var_at = 0, temp_t1 = 0;
    float temp_f12 = 0, temp_f2 = 0, temp_f2_2 = 0, temp_f2_3 = 0, var_f0 = 0, var_f0_2 = 0, var_f0_3 = 0, var_f0_4 = 0, var_f0_5 = 0;
    temp_t1 = arg1 + int16_t(arg0) * 2;
    if (MEM_BU(0, D_8007E834) < 0x20 && ((sp20 = temp_t1, temp_t2 = MEM_H(0xa04, temp_t1), sp32 = temp_t2, temp_t2 != -1) || (temp_v0 = frame.call(func_80020120), sp32 = temp_v0, temp_v0 != -1))) {
        switch (uint16_t(arg2)) {
        case 0:
            frame.call(func_80020D0C, arg1);
            temp_f2 = load_float(rdram, arg1, 0xa08);
            temp_f12 = 8192.0f * temp_f2 / load_float(rdram, D_8009AA20) + 8192.0f;
            var_f0 = temp_f12;
            if (temp_f2 < load_float(rdram, D_8009AA1C)) {
                var_f0 = temp_f12 + (load_float(rdram, D_8009AA1C) - temp_f2) * load_float(rdram, D_8009AA24);
            }
            if (temp_f2 < 900.0f) {
                var_f0 = (temp_f2 - load_float(rdram, D_8009AA28)) * var_f0 / 110.0f;
            }
            if (var_f0 > 16384.0f) {
                var_a2 = 0x4000;
            } else {
                var_a2 = TRUNC_W_S(var_f0) & 0xFFFF;
            }
            if (int16_t(arg3) != 0) {
                var_a1 = MEM_H(0x7e, MEM_W(4, arg1));
            } else {
                var_a1 = int16_t(MEM_W(0x7c, MEM_W(4, arg1)) + 1);
            }
            frame.call(func_8001F878, sp32, var_a1, var_a2, TRUNC_W_S(131072.0f * temp_f2 / 4000.0f), arg1, 0);
            MEM_H(0xa04, sp20) = sp32;
            return;
        case 1:
            temp_v0_2 = MEM_H(0xa0e, arg1);
            var_a1_2 = 0x41;
            var_at = 0x1E800;
            if (int16_t(arg3) != 0) {
                var_at = 0x1D800;
            }
            switch (MEM_H(0, D_8007E854)) {
            case -1:
                return;
            case 0:
                var_a1_2 = 0x42;
            default:
            case 2:
            case 3:
            case 5:
block_23:;
                frame.call(func_8001F878, sp32, var_a1_2, ((temp_v0_2 * temp_v0_2) >> 2) & 0xFFFF, temp_v0_2 * 0x30 + var_at, arg1, 0);
                MEM_H(0xa04, sp20) = sp32;
                return;
            case 1:
                var_a1_2 = 0x43;
                goto block_23;
            case 4:
                var_a1_2 = 0x44;
                goto block_23;
            }
            break;
        case 2:
            temp_f2_2 = load_float(rdram, arg1, 0xf10);
            if (temp_f2_2 >= 0.0f) {
                var_f0_2 = temp_f2_2;
            } else {
                var_f0_2 = -temp_f2_2;
            }
            if (var_f0_2 < 4.0f) {
                var_a1_3 = 0x48;
                var_f0_3 = var_f0_2 * 4096.0f + 4096.0f;
            } else if (var_f0_2 < 8.0f) {
                var_a1_3 = 0x47;
                var_f0_3 = var_f0_2 * 1536.0f + 8192.0f;
            } else if (var_f0_2 < 12.0f) {
                var_a1_3 = 0x46;
                var_f0_3 = var_f0_2 * load_float(rdram, D_8009AA48) + 12288.0f;
            } else {
                var_a1_3 = 0x45;
                var_f0_3 = 20480.0f;
            }
            if (var_f0_3 > 20480.0f) {
                var_f0_3 = 20480.0f;
            }
            frame.call(func_8001F878, sp32, var_a1_3, TRUNC_W_S(16384.0f + var_f0_3) & 0xFFFF, 0x20000, arg1, 1);
            MEM_H(0xa04, sp20) = sp32;
            return;
        case 3:
            temp_f2_3 = load_float(rdram, arg1, 0xf14);
            if (temp_f2_3 >= 0.0f) {
                var_f0_4 = temp_f2_3;
            } else {
                var_f0_4 = -temp_f2_3;
            }
            if (var_f0_4 < load_float(rdram, D_8009AA4C)) {
                var_a1_4 = 0x4C;
                var_f0_5 = var_f0_4 * load_float(rdram, D_8009AA50) + 4096.0f;
            } else if (var_f0_4 < 1.5f) {
                var_a1_4 = 0x4B;
                var_f0_5 = var_f0_4 * 8192.0f + 8192.0f;
            } else if (var_f0_4 < 4.0f) {
                var_a1_4 = 0x4A;
                var_f0_5 = var_f0_4 * 2048.0f + 12288.0f;
            } else {
                var_a1_4 = 0x49;
                var_f0_5 = 20480.0f;
            }
            if (var_f0_5 > 20480.0f) {
                var_f0_5 = 20480.0f;
            }
            frame.call(func_8001F878, sp32, var_a1_4, TRUNC_W_S(16384.0f + var_f0_5) & 0xFFFF, 0x20000, arg1, 1);
            MEM_H(0xa04, sp20) = sp32;
            return;
        case 4:
            var_a1_5 = 0x50;
block_53:;
            if (int16_t(arg3) != 0) {
                var_a2_2 = 0x2800;
                var_a3 = 0x17000;
            } else {
                var_a2_2 = 0x3000;
                var_a3 = 0x1A000;
            }
            frame.call(func_8001F878, sp32, var_a1_5, var_a2_2, var_a3, arg1, 1);
            MEM_H(0xa04, sp20) = sp32;
            break;
        case 5:
            var_a1_5 = 0x51;
            goto block_53;
        case 6:
            var_a1_5 = 0x52;
            goto block_53;
        }
    }
}

extern "C" void func_80020D0C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    float var_f0 = load_float(rdram, arg0, 0x1898) * load_float(rdram, D_8009AA54);
    if (!(var_f0 > 0.0f)) {
        var_f0 = -var_f0;
    }
    if (var_f0 < 800.0f) {
        var_f0 = 800.0f;
    }
    if (load_float(rdram, D_8009AA58) < var_f0) {
        var_f0 = load_float(rdram, D_8009AA58);
    }
    store_float(rdram, arg0, 0xa08, var_f0);
}

extern "C" void func_80020D78(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    float var_f2 = 0;
    int32_t var_v0 = 0;
    var_f2 = 0.0f;
    var_v0 = MEM_W(0, D_8007E864);
    if (MEM_BU(0, D_8007E844) == MEM_BU(0, D_8007E848) || var_v0 == 0) {
        ctx->f0.fl = 1.0f;
        return;
    }
    if (var_v0 != 0) {
loop_5:;
        var_f2 += load_float(rdram, D_8009AA5C);
        if (MEM_W(0, arg0) == MEM_W(0, var_v0)) {
            ctx->f0.fl = 1.0f - var_f2;
            return;
        }
        var_v0 = MEM_W(0x10, var_v0);
        if (var_v0 == 0) {
            ctx->f0.fl = 1.0f;
            return;
        }
        goto loop_5;
    }
    ctx->f0.fl = 1.0f;
}

extern "C" void func_80020DF8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    float result1 = 0, result2 = 0, sp24 = 0, temp_f0 = 0;
    int32_t temp_a0 = 0, temp_t0 = 0, temp_t4 = 0, temp_a0_2 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_t6 = 0, temp_t1 = 0, temp_t5 = 0;
    temp_f0 = frame.call_float(func_80020D78, arg0);
    temp_t6 = MEM_HU(8, arg0);
    switch (temp_t6) {
    case 6:
        MEM_W(0, MEM_W(0, arg0)) = MEM_W(0x2e0, MEM_W(4, arg0));
        temp_t1 = MEM_W(4, arg0);
        temp_t0 = MEM_W(0, arg0);
        store_float(rdram, arg0, 0xc, 32000.0f);
        if (frame.call_float(wdc_distance3, MEM_W(0, temp_t0) + 0x44, MEM_W(0x2dc, temp_t1) + 0x30) > 100.0f) {
            MEM_H(8, arg0) = 7U;
            return;
        }
        return;
    case 5:
        store_float(rdram, arg0, 0xc, 0.0f);
        return;
    case 0:
        temp_a0 = MEM_W(0, arg0);
        temp_a1 = MEM_W(0x2dc, MEM_W(4, arg0));
        sp24 = temp_f0;
        result1 = frame.call_float(wdc_distance3, temp_a0 + 8, temp_a1 + 0x30);
        store_float(rdram, arg0, 0xc, result1 * temp_f0);
        return;
    case 2:
    case 4:
        temp_t4 = MEM_W(0, arg0);
        temp_t5 = MEM_W(4, arg0);
        store_float(rdram, arg0, 0xc, -100.0f);
        if (frame.call_float(wdc_distance3, MEM_W(0, temp_t4) + 0x44, MEM_W(0x2dc, temp_t5) + 0x30) > 100.0f) {
            MEM_H(8, arg0) = 7U;
            return;
        }
        break;
    default:
        temp_a0_2 = MEM_W(0, MEM_W(0, arg0));
        temp_a1_2 = MEM_W(0x2dc, MEM_W(4, arg0));
        sp24 = temp_f0;
        result2 = frame.call_float(wdc_distance3, temp_a0_2 + 0x44, temp_a1_2 + 0x30);
        store_float(rdram, arg0, 0xc, result2 * temp_f0);
        break;
    }
}

extern "C" void func_80020F58(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    float temp_f0 = 0;
    int32_t var_s1 = 0, temp_lo = 0, temp_a1 = 0, temp_t9 = 0, var_v0 = 0, var_v1 = 0;
    MEM_W(0, D_8007E860) = 0;
    var_s1 = 0;
    if (MEM_BU(0, D_8007E834) > 0) {
        do {
            temp_lo = var_s1 * 0x14;
            frame.call(func_80020DF8, temp_lo + MEM_W(0, D_8007E85C));
            temp_a1 = MEM_W(0, D_8007E85C) + temp_lo;
            if (MEM_H(8, temp_a1) != 7) {
                temp_t9 = temp_lo + MEM_W(0, D_8007E85C);
                if (MEM_W(0, D_8007E860) == 0) {
                    MEM_W(0, D_8007E860) = temp_t9;
                    MEM_W(0x10, temp_t9) = 0;
                } else {
                    temp_f0 = load_float(rdram, temp_a1, 0xc);
                    var_v0 = MEM_W(0, D_8007E860);
                    if (temp_f0 < load_float(rdram, MEM_W(0, D_8007E860), 0xc)) {
                        MEM_W(0x10, temp_a1) = MEM_W(0, D_8007E860);
                        MEM_W(0, D_8007E860) = temp_lo + MEM_W(0, D_8007E85C);
                    } else {
                        var_v1 = 0;
                        if (MEM_W(0, D_8007E860) != 0) {
loop_8:;
                            if (!(temp_f0 < load_float(rdram, var_v0, 0xc))) {
                                var_v1 = var_v0;
                                var_v0 = MEM_W(0x10, var_v0);
                                if (var_v0 != 0) {
                                    goto loop_8;
                                }
                            }
                        }
                        MEM_W(0x10, temp_a1) = MEM_W(0x10, var_v1);
                        MEM_W(0x10, var_v1) = temp_lo + MEM_W(0, D_8007E85C);
                    }
                }
            }
            var_s1 = int16_t(var_s1 + 1);
        } while (var_s1 < MEM_BU(0, D_8007E834));
    }
}

extern "C" void func_800210A8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t var_v0 = MEM_BU(0, D_8007E850);
    int32_t var_s0 = S32(D_800B2280);
    int32_t var_s1 = 0;
    if (var_v0 > 0) {
        do {
            if (!(MEM_HU(2, var_s0) & 2)) {
                frame.call(func_8001ED94, var_s0);
                var_v0 = MEM_BU(0, D_8007E850);
            }
            ++var_s1;
            var_s0 += 0x38;
        } while (var_s1 < var_v0);
    }
}

extern "C" void func_80021114(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_v1 = MEM_BU(0, D_8007E850);
    int32_t var_s0 = S32(D_800B2280);
    int32_t var_s1 = 0;
    if (var_v1 > 0) {
        do {
            const int32_t temp_v0 = MEM_HU(2, var_s0);
            if (temp_v0 & 0x4000) {
                MEM_H(2, var_s0) = uint16_t(temp_v0 & ~0x4000);
            } else if (MEM_BU(0, var_s0) != 6 && !(temp_v0 & 2)) {
                frame.call(func_8001ED94, var_s0);
                var_v1 = MEM_BU(0, D_8007E850);
            }
            ++var_s1;
            var_s0 += 0x38;
        } while (var_s1 < var_v1);
    }
}

extern "C" void func_800211B8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_a0 = 0, var_s0 = 0;
    const int32_t temp_v0 = MEM_W(4, arg0);
    const int32_t temp_v1 = MEM_W(0, MEM_W(0, arg0));
    if (temp_v1 == MEM_W(0x2e0, temp_v0) && ((temp_a0 = MEM_W(0x74, temp_v0), temp_a0 == 0) || temp_a0 == 1)) {
        var_s0 = arg1 * 0x38 + S32(D_800B2280);
        frame.call(func_8001E744, var_s0, MEM_W(0x2dc, temp_v0) + 0x30);
        frame.call(func_8001E7A8, var_s0, MEM_W(0x2dc, MEM_W(4, arg0)) + 0x40);
    } else {
        var_s0 = arg1 * 0x38 + S32(D_800B2280);
        frame.call(func_8001E744, var_s0, temp_v1 + 0x44);
        frame.call(func_8001E7A8, var_s0, MEM_W(0, MEM_W(0, arg0)) + 0x84);
    }
    MEM_H(0xa, var_s0) = MEM_HU(6, MEM_W(0, arg0));
    MEM_H(2, var_s0) |= 0x4000;
    MEM_W(0xc, var_s0) = MEM_W(8, MEM_W(0, arg0));
}

extern "C" void func_800212A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    float sp18 = 0, temp_f2 = 0, var_f0 = 0;
    int32_t temp_t0 = 0, var_a2 = 0, var_v0 = 0, var_v1 = 0, var_a1 = 0, temp_t2 = 0, temp_t3 = 0, temp_t1 = 0, temp_t4 = 0;
    temp_t0 = MEM_H(8, arg0);
    var_v0 = -1;
    var_v1 = -1;
    switch (temp_t0) {
    case 6:
        var_a1 = 5;
        break;
    case 5:
        var_a1 = 1;
        break;
    case 0:
        var_a1 = 4;
        break;
    case 2:
    case 4:
        var_a1 = 2;
        break;
    default:
        var_a1 = 3;
        break;
    }
    var_a2 = 0;
    var_f0 = sp18;
    if (MEM_BU(0, D_8007E850) > 0) {
loop_9:;
        temp_t1 = S32(D_800B2280) + var_a2 * 0x38;
        temp_t2 = MEM_BU(0, temp_t1);
        if (temp_t2 == 6) {
            var_v0 = int16_t(var_a2);
            goto block_32;
        }
        if (!(MEM_HU(2, temp_t1) & 2)) {
            temp_t4 = MEM_W(0, arg0);
            if (var_a1 < temp_t2) {
                temp_f2 = load_float(rdram, arg0, 0xc);
                if (var_v1 != -1) {
                    temp_t3 = MEM_BU(0, S32(D_800B2280) + var_v1 * 0x38);
                    if (temp_t3 < temp_t2) {
                        var_v1 = int16_t(var_a2);
                        goto block_20;
                    }
                    if (var_f0 < temp_f2 && temp_t2 == temp_t3) {
                        var_v1 = int16_t(var_a2);
                        goto block_20;
                    }
                } else {
                    var_v1 = int16_t(var_a2);
block_20:;
                    var_f0 = temp_f2;
                }
            }
            if (temp_t4 == MEM_W(0x34, temp_t1) && MEM_W(4, arg0) == MEM_W(0x30, temp_t1) && temp_t0 != 5) {
                if (temp_t0 == 6) {
                    MEM_H(0, arg1) = var_a2;
                    return;
                }
                if (temp_t0 == 0) {
                    MEM_H(0, arg1) = var_a2;
                    return;
                }
                if (MEM_H(4, temp_t4) == MEM_HU(4, temp_t1)) {
                    MEM_H(0, arg1) = var_a2;
                    return;
                }
                if (var_v1 == -1) {
                    var_v1 = int16_t(var_a2);
                }
                goto block_32;
            }
            goto block_32;
        }
block_32:;
        var_a2 = int16_t(var_a2 + 1);
        if (var_a2 >= MEM_BU(0, D_8007E850)) {
            sp18 = var_f0;
            goto block_34;
        }
        goto loop_9;
    }
block_34:;
    MEM_H(0, arg1) = -1;
    MEM_H(0, arg2) = var_v0;
    MEM_H(0, arg3) = var_v1;
}

extern "C" void func_800216D0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    MEM_H(0, D_8007E858) = 0;
    MEM_W(0, D_800927A0) = 0;
    int32_t var_s1 = S32(D_800B2280);
    int32_t var_s0 = 0;
    if (MEM_BU(0, D_8007E850) > 0) {
        do {
            frame.call(func_8001ED94, var_s1);
            ++var_s0;
            var_s1 += 0x38;
        } while (var_s0 < MEM_BU(0, D_8007E850));
        var_s0 = 0;
    }
    do {
        const int32_t temp_s1 = var_s0 & 0xFFFF;
        frame.call(func_80042A8C, temp_s1 & 0xFFFF, 0, 0);
        frame.call(func_80042A44, temp_s1 & 0xFFFF, 0);
        ++var_s0;
    } while (var_s0 != 0xA);
    frame.call(func_8004D99C);
}

extern "C" void func_80021784(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_H(0, D_8007E858) = 1;
    if (MEM_W(0, D_800927A4) != 0) {
        frame.call(func_80021850);
        return;
    }
    frame.call(func_800217CC);
}

extern "C" void func_800217CC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    MEM_B(0, D_8007E850) = 8;
    int32_t var_s1 = S32(D_800B2280);
    do {
        frame.call(func_8001ED94, var_s1);
        var_s1 += 0x38;
    } while (U32(var_s1) < U32(S32(D_800B2440)));
    MEM_W(0, D_800927A0) = 0;
    int32_t var_s0 = 0;
    do {
        frame.call(func_80042A8C, var_s0 & 0xFFFF, 0, 0);
        ++var_s0;
    } while (var_s0 != 0xA);
}

extern "C" void func_80021850(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    MEM_B(0, D_8007E850) = 4;
    int32_t var_s0 = S32(D_800B2360);
    do {
        frame.call(func_8001EDDC, var_s0);
        var_s0 += 0x38;
    } while (var_s0 != S32(D_800B2440));
    if (S32(frame.call(func_80001D4C, S32(0x8000c560))) != 0) {
        frame.call(func_80044130, -1);
        MEM_W(0, D_800927A0) = 1;
    }
}

extern "C" void func_800218CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_H(0, D_8007E868) = arg0 & 0xFF;
}

extern "C" void func_80022660(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0xe0);
    int32_t spDC = 0, spD4 = 0, spD0 = 0, spC0 = 0, spA0 = 0, sp58 = 0, sp54 = 0, temp_a2 = 0, var_v0_2 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a1 = 0, temp_a2_2 = 0, temp_s5 = 0, temp_t1 = 0, temp_t3 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, var_a0 = 0, var_a1 = 0, var_a2 = 0, var_a3 = 0, var_a3_2 = 0, var_s4 = 0, var_s4_2 = 0, var_s7 = 0, var_t0 = 0, var_t1 = 0, var_t2 = 0, var_v0 = 0, temp_v0_4 = 0, temp_t0 = 0, temp_v1 = 0, temp_v1_10 = 0, temp_v1_11 = 0, temp_v1_12 = 0, temp_v1_13 = 0, temp_v1_14 = 0, temp_v1_15 = 0, temp_v1_16 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_5 = 0, temp_v1_6 = 0, temp_v1_7 = 0, temp_v1_8 = 0, temp_v1_9 = 0;
    spDC = S32(D_800B2440);
    MEM_W(4, arg0) = frame.call(func_8002D670, MEM_W(4, MEM_W(0, MEM_W(0, arg0))));
    frame.call(func_8001AA70, D_800B2980);
    frame.call(func_8001A0C0, D_800B29B0, MEM_W(0, D_8007ED6C) + 0x30);
    temp_v0 = frame.call(func_8002CF30, D_800B2980);
    spC0 = temp_v0;
    temp_v1 = MEM_W(0, D_8007ED40);
    MEM_W(0, D_8007ED40) = temp_v1 + 8;
    MEM_W(4, temp_v1) = temp_v0 & 0xFFFFFF;
    MEM_W(0, temp_v1) = 0x0403F830;
    var_s7 = 0;
    spA0 = 0;
loop_1:;
    spD4 = frame.call(func_8002CFB4, MEM_W(0x34, arg1));
    var_a3 = MEM_W(0x34, arg1);
    if (var_a3 > 0) {
        sp54 = arg1 + 0xC;
        sp58 = arg1 + 0x18;
        var_s4 = 0;
        do {
            frame.call(func_80013E04, D_800B2980, load_float(rdram, arg1, 0x24) * 0.03125f, sp58, sp54, arg1, load_float(rdram, MEM_W(0x30, arg1) + var_s4, 4));
            temp_s5 = (var_s7 << 6) + spD4;
            frame.call(func_8001A6E4, D_800B2980, temp_s5);
            temp_v1_2 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1_2 + 8;
            temp_a0 = temp_s5 & 0xFFFFFF;
            MEM_W(4, temp_v1_2) = temp_a0;
            MEM_W(0, temp_v1_2) = 0x0403F8B0;
            temp_v1_3 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1_3 + 8;
            MEM_W(0, temp_v1_3) = 0x0A0008B0;
            MEM_W(4, temp_v1_3) = 0x083008B0;
            temp_v1_4 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1_4 + 8;
            MEM_W(4, temp_v1_4) = temp_a0;
            MEM_W(0, temp_v1_4) = 0x0483F8B0;
            ++var_s7;
            var_s4 += 8;
            var_a3 = MEM_W(0x34, arg1);
        } while (var_s7 < var_a3);
    }
    if (MEM_W(0x2c, arg1) != 0) {
        frame.call(func_80013CC4, D_800B2980, load_float(rdram, arg1, 0x24), arg1 + 0x18, arg1 + 0xC, arg1);
        temp_v0_2 = frame.call(func_8002CF30, D_800B2980);
        spD0 = temp_v0_2;
        temp_v1_5 = MEM_W(0, D_8007ED40);
        MEM_W(0, D_8007ED40) = temp_v1_5 + 8;
        temp_a0_2 = temp_v0_2 & 0xFFFFFF;
        MEM_W(4, temp_v1_5) = temp_a0_2;
        MEM_W(0, temp_v1_5) = 0x0403F8B0;
        temp_v1_6 = MEM_W(0, D_8007ED40);
        MEM_W(0, D_8007ED40) = temp_v1_6 + 8;
        MEM_W(0, temp_v1_6) = 0x0A0008B0;
        MEM_W(4, temp_v1_6) = 0x083008B0;
        temp_v1_7 = MEM_W(0, D_8007ED40);
        MEM_W(0, D_8007ED40) = temp_v1_7 + 8;
        MEM_W(4, temp_v1_7) = temp_a0_2;
        MEM_W(0, temp_v1_7) = 0x0483F8B0;
        var_a3 = MEM_W(0x34, arg1);
    }
    var_s7 = 0;
    if (var_a3 > 0) {
        var_s4_2 = 0;
        do {
            temp_v1_8 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1_8 + 8;
            MEM_W(0, temp_v1_8) = 0x0403F830;
            MEM_W(4, temp_v1_8) = ((spA0 << 6) + spD4) & 0xFFFFFF;
            temp_v1_9 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1_9 + 8;
            MEM_W(0, temp_v1_9) = 0x0A000830;
            MEM_W(4, temp_v1_9) = 0x087008B0;
            var_a2 = 0;
            temp_t0 = MEM_W(0x30, arg1) + var_s4_2;
            temp_v0_4 = MEM_HU(0, temp_t0);
            temp_t1 = temp_v0_4 & 3;
            temp_t3 = MEM_HU(2, temp_t0) + temp_t1;
            var_t0 = temp_t3;
            var_a3_2 = MEM_W(4, arg0) + temp_v0_4 * 0x10;
            var_t2 = MEM_W(0, MEM_W(0, MEM_W(0, arg0))) + temp_v0_4 * 6 - temp_t1 * 6;
            if (temp_t3 > 0) {
                do {
                    var_v0 = var_t0;
                    if (var_t0 >= 0x69) {
                        var_v0 = 0x68;
                    }
                    temp_v1_10 = MEM_W(0, D_8007ED40);
                    var_t0 -= 0x68;
                    MEM_W(0, D_8007ED40) = temp_v1_10 + 8;
                    MEM_W(0, temp_v1_10) = (((((var_v0 * 6 + 7) & ~7) - 1) & 0x7FF) << 0xC) | 0x04000000 | 0x440;
                    MEM_W(4, temp_v1_10) = var_t2 & 0xFFFFFF;
                    temp_v1_11 = MEM_W(0, D_8007ED40);
                    MEM_W(0, D_8007ED40) = temp_v1_11 + 8;
                    MEM_W(4, temp_v1_11) = ((var_v0 - 1) << 0x18) | 0x440000 | 0x30;
                    MEM_W(0, temp_v1_11) = 0x0C0008B0;
                    if (var_a2 != 0) {
                        temp_v1_12 = MEM_W(0, D_8007ED40);
                        MEM_W(0, D_8007ED40) = temp_v1_12 + 8;
                        MEM_W(0, temp_v1_12) = (((var_v0 * 0x10 - 1) & 0x7FF) << 0xC) | 0x04000000 | 0x30 | 0x800000;
                        MEM_W(4, temp_v1_12) = (var_a2 * 0x10 + var_a3_2) & 0xFFFFFF;
                    } else {
                        temp_v1_13 = MEM_W(0, D_8007ED40);
                        MEM_W(0, D_8007ED40) = temp_v1_13 + 8;
                        MEM_W(0, temp_v1_13) = ((((var_v0 - temp_t1) * 0x10 - 1) & 0x7FF) << 0xC) | 0x04000000 | ((temp_t1 * 0x10 + 0x30) & 0xFFF) | 0x800000;
                        MEM_W(4, temp_v1_13) = var_a3_2 & 0xFFFFFF;
                        var_a3_2 -= temp_t1 * 0x10;
                    }
                    var_a2 += 0x68;
                    var_t2 += 0x270;
                } while (var_a2 < temp_t3);
            }
            var_s4_2 += 8;
            temp_v0_3 = spA0 + 1;
            spA0 = temp_v0_3;
        } while (temp_v0_3 < MEM_W(0x34, arg1));
    }
    var_a1 = 0;
    var_v0_2 = spDC;
    var_a0 = arg1;
    if (MEM_W(0x2c, arg1) != 0) {
        var_s7 = 0;
        spA0 = 0;
        var_t1 = spD0 & 0xFFFFFF;
block_19:;
        MEM_W(0, spDC) = var_a0;
        MEM_W(0xc, spDC) = var_a1;
        temp_a2 = spDC + 0x10;
        MEM_W(-0xc, temp_a2) = spD4;
        MEM_W(-8, temp_a2) = spD0;
        temp_v1_14 = MEM_W(0, D_8007ED40);
        MEM_W(0, D_8007ED40) = temp_v1_14 + 8;
        MEM_W(4, temp_v1_14) = var_t1;
        MEM_W(0, temp_v1_14) = 0x0403F830;
        spDC = temp_a2;
        arg1 = MEM_W(0, MEM_W(0x28, var_a0) + var_a1 * 4);
        goto loop_1;
    }
    if (var_v0_2 != S32(D_800B2440)) {
loop_21:;
        var_a0 = MEM_W(-0x10, var_v0_2);
        temp_a1 = MEM_W(-4, var_v0_2);
        var_v0_2 -= 0x10;
        var_a1 = temp_a1 + 1;
        temp_a2_2 = MEM_W(8, var_v0_2);
        if (var_a1 < MEM_W(0x2c, var_a0)) {
            spA0 = 0;
            if (var_v0_2 != S32(D_800B2440)) {
                temp_v1_15 = MEM_W(0, D_8007ED40);
                MEM_W(0, D_8007ED40) = temp_v1_15 + 8;
                MEM_W(0, temp_v1_15) = 0x0403F830;
                MEM_W(4, temp_v1_15) = MEM_W(-8, var_v0_2) & 0xFFFFFF;
            } else {
                temp_v1_16 = MEM_W(0, D_8007ED40);
                MEM_W(0, D_8007ED40) = temp_v1_16 + 8;
                MEM_W(0, temp_v1_16) = 0x0403F830;
                MEM_W(4, temp_v1_16) = spC0 & 0xFFFFFF;
            }
            var_t1 = temp_a2_2 & 0xFFFFFF;
            spDC = var_v0_2;
            arg1 = var_a0;
            spD0 = temp_a2_2;
            spD4 = MEM_W(4, var_v0_2);
            goto block_19;
        }
        if (var_v0_2 != S32(D_800B2440)) {
            goto loop_21;
        }
    }
    frame.call(wdc_invalidate_cache, MEM_W(4, arg0), MEM_W(4, MEM_W(0, MEM_W(0, arg0))) * 0x10);
}

extern "C" void func_80022C90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0, D_8007DF6C) != 0) {
        const int32_t temp_v0 = frame.call(func_8002D4F4, 0x102);
        const int32_t sp1C = temp_v0;
        frame.call(func_8000F8D8, MEM_W(0, D_8007E570), temp_v0);
        const int32_t temp_v0_2 = MEM_W(0, D_8007ED40);
        MEM_W(0, D_8007ED40) = temp_v0_2 + 8;
        MEM_W(4, temp_v0_2) = S32(D_8007E8E0) & 0xFFFFFF;
        MEM_W(0, temp_v0_2) = 0x0403F830;
        const int32_t temp_v0_3 = MEM_W(0, D_8007ED40);
        MEM_W(0, D_8007ED40) = temp_v0_3 + 8;
        MEM_W(0, temp_v0_3) = 0x0403F870;
        MEM_W(4, temp_v0_3) = MEM_W(0, D_8007ED68) & 0xFFFFFF;
        const int32_t temp_v0_4 = MEM_W(0, D_8007ED40);
        MEM_W(0, D_8007ED40) = temp_v0_4 + 8;
        MEM_W(4, temp_v0_4) = 0x087008B0;
        MEM_W(0, temp_v0_4) = 0x0A000830;
        const int32_t temp_v0_5 = frame.call(func_8002D2B0, MEM_W(0, arg0) + 0xC);
        const int32_t temp_a0 = temp_v0_5;
        MEM_W(8, sp1C) = temp_v0_5;
        frame.call(func_80023BC0, temp_a0);
        frame.call(func_80023F2C);
    }
}

extern "C" void func_80022D84(uint8_t* rdram, recomp_context* ctx) {
    store_float(rdram, S32(D_800B2840), 0, load_float(rdram, S32(D_800B2A40)) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 4, load_float(rdram, S32(D_800B2A40), 4) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 8, load_float(rdram, S32(D_800B2A40), 8) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 0xc, load_float(rdram, S32(D_800B2A40), 0xc) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 0x10, load_float(rdram, S32(D_800B2A40), 0x10) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 0x14, load_float(rdram, S32(D_800B2A40), 0x14) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 0x18, load_float(rdram, S32(D_800B2A40), 0x18) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 0x1c, load_float(rdram, S32(D_800B2A40), 0x1c) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 0x20, load_float(rdram, S32(D_800B2A40), 0x20) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 0x24, load_float(rdram, S32(D_800B2A40), 0x24) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 0x28, load_float(rdram, S32(D_800B2A40), 0x28) * 0.03125f);
    store_float(rdram, S32(D_800B2840), 0x2c, load_float(rdram, S32(D_800B2A40), 0x2c) * 0.03125f);
}

extern "C" void func_80022E34(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    float temp_f0 = 0, temp_f0_2 = 0, temp_f12 = 0, temp_f12_2 = 0, temp_f12_3 = 0, temp_f14 = 0, temp_f16 = 0, temp_f2 = 0, temp_f2_2 = 0, var_f12 = 0;
    int32_t temp_f10 = 0, temp_f4 = 0, var_a0 = 0, var_v1 = 0;
    uint32_t temp_a3 = 0;
    var_a0 = arg0;
    temp_f0 = load_float(rdram, arg1) - load_float(rdram, MEM_W(0, D_8007ED6C), 0x30);
    temp_f2 = load_float(rdram, arg1, 4) - load_float(rdram, MEM_W(0, D_8007ED6C), 0x34);
    temp_f12 = load_float(rdram, arg1, 8) - load_float(rdram, MEM_W(0, D_8007ED6C), 0x38);
    temp_a3 = arg2 * 6 + var_a0;
    store_float(rdram, S32(D_800B2840), 0x30, load_float(rdram, S32(D_800B2A40), 0x30) + (temp_f0 * load_float(rdram, S32(D_800B2A40)) + temp_f2 * load_float(rdram, S32(D_800B2A40), 0x10) + temp_f12 * load_float(rdram, S32(D_800B2A40), 0x20)));
    store_float(rdram, S32(D_800B2840), 0x34, load_float(rdram, S32(D_800B2A40), 0x34) + (temp_f0 * load_float(rdram, S32(D_800B2A40), 4) + temp_f2 * load_float(rdram, S32(D_800B2A40), 0x14) + temp_f12 * load_float(rdram, S32(D_800B2A40), 0x24)));
    store_float(rdram, S32(D_800B2840), 0x38, load_float(rdram, S32(D_800B2A40), 0x38) + (temp_f0 * load_float(rdram, S32(D_800B2A40), 8) + temp_f2 * load_float(rdram, S32(D_800B2A40), 0x18) + temp_f12 * load_float(rdram, S32(D_800B2A40), 0x28)));
    store_float(rdram, S32(D_800B2840), 0x3c, load_float(rdram, S32(D_800B2A40), 0x3c) + (temp_f0 * load_float(rdram, S32(D_800B2A40), 0xc) + temp_f2 * load_float(rdram, S32(D_800B2A40), 0x1c) + temp_f12 * load_float(rdram, S32(D_800B2A40), 0x2c)));
    var_v1 = 0x37;
    if (U32(var_a0) < temp_a3) {
loop_2:;
        temp_f10 = MEM_H(2, var_a0);
        temp_f0_2 = float(MEM_H(0, var_a0));
        temp_f4 = MEM_H(4, var_a0);
        var_a0 += 6;
        temp_f2_2 = float(temp_f10);
        temp_f12_2 = float(temp_f4);
        temp_f14 = load_float(rdram, D_800B2870) + (temp_f0_2 * load_float(rdram, S32(D_800B2840)) + temp_f2_2 * load_float(rdram, D_800B2850) + temp_f12_2 * load_float(rdram, D_800B2860));
        temp_f16 = load_float(rdram, D_800B2874) + (temp_f0_2 * load_float(rdram, D_800B2844) + temp_f2_2 * load_float(rdram, D_800B2854) + temp_f12_2 * load_float(rdram, D_800B2864));
        var_f12 = load_float(rdram, D_800B287C) + (temp_f0_2 * load_float(rdram, D_800B284C) + temp_f2_2 * load_float(rdram, D_800B285C) + temp_f12_2 * load_float(rdram, D_800B286C));
        if (var_f12 < load_float(rdram, D_8009AAA0)) {
            if (var_f12 < 0.0f) {
                var_f12 = -var_f12;
            }
        } else {
            var_v1 &= 0x33;
        }
        if (temp_f14 < var_f12) {
            var_v1 &= 0x36;
        }
        temp_f12_3 = -var_f12;
        if (temp_f16 < var_f12) {
            var_v1 &= 0x17;
        }
        if (temp_f12_3 < temp_f16) {
            var_v1 &= 0x35;
        }
        if (temp_f12_3 < temp_f14) {
            var_v1 &= 0x27;
        }
        if (var_v1 == 0) {
            ctx->r2 = 0;
            return;
        }
        if (U32(var_a0) >= temp_a3) {
            ctx->r2 = 1;
            return;
        }
        goto loop_2;
    }
    ctx->r2 = 1;
}

extern "C" void func_80023934(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x80);
    if (U32(MEM_W(0x490, arg0)) < 0x800U) {
        frame.call(func_8001A9BC, S32(frame.local(0x40)), MEM_W(0, D_8007E924), arg0 + 4);
        if (MEM_H(0, frame.local(0x58)) * MEM_H(0, frame.local(0x58)) + MEM_H(0, frame.local(0x5A)) * MEM_H(0, frame.local(0x5A)) + MEM_H(0, frame.local(0x5C)) * MEM_H(0, frame.local(0x5C)) < 0x4001) {
            const int32_t temp_v0 = frame.call(func_8002D4F4, 0x304);
            const int32_t temp_s0 = temp_v0;
            frame.call(func_8000F8D8, MEM_W(0, D_8007E570), temp_v0);
            const int32_t temp_v0_2 = frame.call(func_8002CEC8);
            MEM_W(0, frame.local(0x30)) = temp_v0_2;
            frame.call(func_80019EC4, temp_v0_2, S32(frame.local(0x40)), 0x40);
            const int32_t temp_v1 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1 + 8;
            MEM_W(0, temp_v1) = 0x0403F870;
            MEM_W(4, temp_v1) = MEM_W(0, D_8007ED68) & 0xFFFFFF;
            const int32_t temp_v1_2 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1_2 + 8;
            MEM_W(0, temp_v1_2) = 0x0403F830;
            MEM_W(4, temp_v1_2) = MEM_W(0, frame.local(0x30)) & 0xFFFFFF;
            const int32_t temp_v1_3 = MEM_W(0, D_8007ED40);
            MEM_W(0, D_8007ED40) = temp_v1_3 + 8;
            MEM_W(4, temp_v1_3) = 0x087008B0;
            MEM_W(0, temp_v1_3) = 0x0A000830;
            const int32_t temp_v0_3 = frame.call(func_8002D2B0, arg0);
            MEM_W(8, temp_s0) = temp_v0_3;
            MEM_W(0xc, temp_s0) = S32(D_8007ED18);
            MEM_W(0x14, temp_s0) = 0;
            MEM_W(0x18, temp_s0) = S32(0x1F - (U32(MEM_W(0x490, arg0)) >> 6));
            frame.call(func_80023BC0, temp_v0_3);
            frame.call(func_80023F2C);
        }
    }
}

extern "C" void func_80023ABC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(0x7c, MEM_W(0, D_8007E570)) == 0 && MEM_W(0, D_8007E574) == 2 && MEM_W(0, D_8007DF84) != 0 && MEM_W(0, D_8007DF70) != 0) {
        int32_t var_s1 = 0;
        if (MEM_W(0, D_8007E570) == S32(D_800ABE40)) {
            int32_t var_s0 = arg0;
            do {
                const int32_t temp_v0 = MEM_W(0x690, var_s0);
                var_s1 += 0x1260;
                if (temp_v0 != 0) {
                    MEM_W(0x690, var_s0) = temp_v0 + 1;
                }
                const int32_t temp_v0_2 = MEM_W(0xb28, var_s0);
                if (temp_v0_2 != 0) {
                    MEM_W(0xb28, var_s0) = temp_v0_2 + 1;
                }
                const int32_t temp_v0_3 = MEM_W(0xfc0, var_s0);
                if (temp_v0_3 != 0) {
                    MEM_W(0xfc0, var_s0) = temp_v0_3 + 1;
                }
                const int32_t temp_v0_4 = MEM_W(0x1458, var_s0);
                if (temp_v0_4 != 0) {
                    MEM_W(0x1458, var_s0) = temp_v0_4 + 1;
                }
                var_s0 += 0x1260;
            } while (var_s1 != 0xDC80);
        }
        int32_t var_s1_2 = 0;
        int32_t var_s0_2 = arg0;
        do {
            if (MEM_W(0x21c, var_s0_2) != 0) {
                frame.call(func_80023934, var_s0_2 + 0x200);
            }
            var_s1_2 += 0x498;
            var_s0_2 += 0x498;
        } while (var_s1_2 != 0xDC80);
    }
}

extern "C" void func_80023BC0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = 0, temp_a1 = 0, temp_v0 = 0, var_a1 = 0, var_a2 = 0, var_a3 = 0, var_t0 = 0, var_v1 = 0, var_a0 = 0;
    temp_a1 = MEM_W(4, MEM_W(0, MEM_W(0, arg0)));
    if (temp_a1 != 0) {
        sp1C = temp_a1;
        temp_v0 = frame.call(func_8002D670, temp_a1);
        var_a1 = temp_a1;
        var_a0 = MEM_W(0, D_8007ED40);
        var_a2 = temp_v0;
        var_v1 = 0x68;
        var_a3 = MEM_W(0, MEM_W(0, MEM_W(0, arg0)));
        MEM_W(4, arg0) = temp_v0;
        var_t0 = 0x270;
loop_2:;
        if (U32(var_a1) < 0x68U) {
            var_v1 = var_a1;
            var_t0 = (var_a1 * 6 + 7) & 0xFFF8;
        }
        MEM_W(0, var_a0) = (((var_t0 - 1) & 0x7FF) << 0xC) | 0x04000000 | 0x440;
        MEM_W(4, var_a0) = var_a3 & 0xFFFFFF;
        MEM_W(8, var_a0) = 0x0C0008B0;
        MEM_W(0xc, var_a0) = ((var_v1 - 1) << 0x18) | 0x440000 | 0x30;
        MEM_W(0x10, var_a0) = (((var_v1 * 0x10 - 1) & 0x7FF) << 0xC) | 0x04000000 | 0x30 | 0x800000;
        MEM_W(0x14, var_a0) = var_a2 & 0xFFFFFF;
        var_a0 += 0x18;
        if (var_a1 != var_v1) {
            var_a1 -= var_v1;
            var_a2 += var_v1 * 0x10;
            var_a3 += var_v1 * 6;
            goto loop_2;
        }
        MEM_W(0, D_8007ED40) = var_a0;
    }
}

extern "C" void func_80023CFC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = 0, temp_a1 = 0, temp_v0 = 0, var_a1 = 0, var_a2 = 0, var_a3 = 0, var_t0 = 0, var_v1 = 0, var_a0 = 0;
    temp_a1 = MEM_W(0x24, MEM_W(0, MEM_W(0, arg0)));
    if (temp_a1 != 0) {
        sp1C = temp_a1;
        temp_v0 = frame.call(func_8002D6CC, temp_a1);
        var_a1 = temp_a1;
        var_a0 = MEM_W(0, D_8007ED40);
        var_a2 = temp_v0;
        var_v1 = 0x80;
        var_a3 = MEM_W(0x20, MEM_W(0, MEM_W(0, arg0)));
        MEM_W(8, arg0) = temp_v0;
        var_t0 = 0x180;
loop_2:;
        if (U32(var_a1) < 0x80U) {
            var_v1 = var_a1;
            var_t0 = (var_a1 * 3 + 7) & 0xFFF8;
        }
        MEM_W(0, var_a0) = (((var_t0 - 1) & 0x7FF) << 0xC) | 0x04000000 | 0x30;
        MEM_W(4, var_a0) = var_a3 & 0xFFFFFF;
        MEM_W(8, var_a0) = 0x14020030;
        MEM_W(0xc, var_a0) = ((var_v1 - 1) << 0x18) | 0x230000 | 0x430;
        MEM_W(0x10, var_a0) = (((((var_v1 * 4 + 7) & 0xFFF8) - 1) & 0x7FF) << 0xC) | 0x04000000 | 0x430 | 0x800000;
        MEM_W(0x14, var_a0) = var_a2 & 0xFFFFFF;
        var_a0 += 0x18;
        if (var_a1 != var_v1) {
            var_a1 -= var_v1;
            var_a2 += var_v1 * 4;
            var_a3 += var_v1 * 3;
            goto loop_2;
        }
        MEM_W(0, D_8007ED40) = var_a0;
    }
}

extern "C" void func_80023E40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = frame.call(func_8002D0DC);
    int32_t var_a2 = arg2;
    MEM_W(0, D_8007ED60) = temp_v0;
    MEM_H(0, temp_v0) = int16_t(var_a2 * 2);
    if (var_a2 < 0) {
        var_a2 = -var_a2;
    }
    MEM_H(2, temp_v0) = int16_t(arg3 * -2);
    MEM_H(4, temp_v0) = 0x1FF;
    MEM_H(6, temp_v0) = 0x55;
    MEM_H(8, temp_v0) = int16_t((arg0 * 2 + var_a2) * 2);
    MEM_H(0xc, temp_v0) = 0x1FF;
    MEM_H(0xe, temp_v0) = 0;
    MEM_H(0xa, temp_v0) = int16_t((arg1 * 2 + arg3) * 2);
    const int32_t temp_a0 = MEM_W(0, D_8007ED40);
    MEM_W(0, D_8007ED40) = temp_a0 + 8;
    MEM_W(4, temp_a0) = temp_v0 & 0xFFFFFF;
    MEM_W(0, temp_a0) = 0x0400F000;
    MEM_W(0, D_8007ED58) = MEM_H(4, temp_v0);
    MEM_W(0, D_8007ED5C) = MEM_H(0xc, temp_v0);
}

extern "C" void func_80023F1C(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007ED74) = 0;
}

extern "C" void func_80023F2C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_t7 = MEM_W(0, D_8007ED74) + 1;
    const int32_t temp_at = temp_t7 < 0x200;
    MEM_W(0, D_8007ED74) = temp_t7;
    if (temp_at == 0) {
        frame.call(func_8006F63C, D_8009AAB0);
    }
    const int32_t temp_v1 = MEM_W(0, D_8007ED40);
    MEM_W(0, D_8007ED40) = temp_v1 + 8;
    MEM_W(4, temp_v1) = 0;
    MEM_W(0, temp_v1) = 0x12000000;
}

extern "C" void func_80023F88(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    if (S32(frame.call(osRecvMesg_recomp, D_800B2B40, 0, 0)) != 0) {
        const int32_t sp24 = frame.call(func_8002AD30, 2);
        frame.call(func_8002AC60, 2, 0, 0, 0, D_8009AAD4);
        frame.call(osRecvMesg_recomp, D_800B2B40, 0, 1);
        frame.call(func_8002AD88, 2, sp24);
    }
    MEM_W(0, D_8007ED74) -= 1;
}
