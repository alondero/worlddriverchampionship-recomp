#include "drafts.h"

extern "C" void func_800780BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x38);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t6 = 0, temp_t8 = 0;
    MEM_W(0, frame.local(0x2C)) = 0;
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x2C)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x2C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x2C));
            return;
        }
    }
    MEM_H(0, S32(frame.local(0x30))) = 1;
    MEM_H(2, S32(frame.local(0x30))) = 3;
    MEM_H(4, S32(frame.local(0x30))) = 4;
    MEM_H(6, S32(frame.local(0x30))) = 6;
    MEM_W(0, frame.local(0x24)) = 1;
loop_4:;
    MEM_W(0, frame.local(0x2C)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_HU(0x30, frame.local(0) + MEM_W(0, frame.local(0x24)) * 2), arg1);
    if (MEM_W(0, frame.local(0x2C)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x2C));
        return;
    }
    frame.call(func_80077C3C, arg1, S32(frame.local(0x2A)), S32(frame.local(0x28)));
    if ((MEM_HU(0x1c, arg1) == MEM_HU(0, frame.local(0x2A)) && MEM_HU(0x1e, arg1) == MEM_HU(0, frame.local(0x28))) || (temp_t8 = MEM_W(0, frame.local(0x24)) + 1, temp_at = temp_t8 < 4, (MEM_W(0, frame.local(0x24)) = temp_t8, MEM_W(0, frame.local(0x24))), temp_at == 0)) {
        if (MEM_W(0, frame.local(0x24)) == 4) {
            ctx->r2 = 0xA;
            return;
        }
        MEM_W(0, frame.local(0x20)) = 0;
loop_12:;
        if (MEM_W(0, frame.local(0x20)) != MEM_W(0, frame.local(0x24))) {
            MEM_W(0, frame.local(0x2C)) = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_HU(0x30, frame.local(0) + MEM_W(0, frame.local(0x20)) * 2), arg1, 1);
            if (MEM_W(0, frame.local(0x2C)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x2C));
                return;
            }
        }
        temp_t6 = MEM_W(0, frame.local(0x20)) + 1;
        temp_at_2 = temp_t6 < 4;
        MEM_W(0, frame.local(0x20)) = temp_t6;
        if (temp_at_2 == 0) {
            ctx->r2 = 0;
            return;
        }
        goto loop_12;
    }
    goto loop_4;
}

extern "C" void func_80078254(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x68);
    int32_t temp_at = 0, temp_t4 = 0;
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x1C)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x1C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x1C));
            return;
        }
    }
    MEM_W(0, frame.local(0x1C)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 1, S32(frame.local(0x40)));
    if (MEM_W(0, frame.local(0x1C)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x1C));
        return;
    }
    frame.call(func_80077C3C, S32(frame.local(0x40)), S32(frame.local(0x62)), S32(frame.local(0x60)));
    MEM_W(0, frame.local(0x18)) = S32(frame.local(0x40));
    if (MEM_HU(0x1c, S32(frame.local(0x40))) != MEM_HU(0, frame.local(0x62)) || MEM_HU(0x1e, S32(frame.local(0x40))) != MEM_HU(0, frame.local(0x60))) {
        MEM_W(0, frame.local(0x1C)) = frame.call(func_800780BC, arg0, MEM_W(0, frame.local(0x18)));
        if (MEM_W(0, frame.local(0x1C)) == 0xA) {
            MEM_W(0, frame.local(0x1C)) = frame.call(func_80077CA4, arg0, MEM_W(0, frame.local(0x18)), S32(frame.local(0x20)));
            if (MEM_W(0, frame.local(0x1C)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x1C));
                return;
            }
            MEM_W(0, frame.local(0x18)) = S32(frame.local(0x20));
            goto block_13;
        }
        if (MEM_W(0, frame.local(0x1C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x1C));
            return;
        }
        goto block_13;
    }
block_13:;
    if (!(MEM_HU(0x18, MEM_W(0, frame.local(0x18))) & 1)) {
        MEM_W(0, frame.local(0x1C)) = frame.call(func_80077CA4, arg0, MEM_W(0, frame.local(0x18)), S32(frame.local(0x20)));
        if (MEM_W(0, frame.local(0x1C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x1C));
            return;
        }
        MEM_W(0, frame.local(0x18)) = S32(frame.local(0x20));
        if (!(MEM_HU(0x18, S32(frame.local(0x20))) & 1)) {
            ctx->r2 = 0xB;
            return;
        }
        goto block_18;
    }
block_18:;
    MEM_W(0, frame.local(0x64)) = 0;
    do {
        MEM_B(0xc, arg0 + MEM_W(0, frame.local(0x64))) = MEM_BU(0, MEM_W(0, frame.local(0x18)) + MEM_W(0, frame.local(0x64)));
        temp_t4 = MEM_W(0, frame.local(0x64)) + 1;
        temp_at = temp_t4 < 0x20;
        MEM_W(0, frame.local(0x64)) = temp_t4;
    } while (temp_at != 0);
    MEM_W(0x4c, arg0) = MEM_BU(0x1b, MEM_W(0, frame.local(0x18)));
    MEM_B(0x64, arg0) = MEM_BU(0x1a, MEM_W(0, frame.local(0x18)));
    MEM_W(0x60, arg0) = MEM_BU(0x64, arg0) * 2 + 3;
    MEM_W(0x50, arg0) = 0x10;
    MEM_W(0x54, arg0) = 8;
    MEM_W(0x58, arg0) = MEM_BU(0x64, arg0) * 8 + 8;
    MEM_W(0x5c, arg0) = MEM_W(0x58, arg0) + MEM_BU(0x64, arg0) * 8;
    MEM_W(0, frame.local(0x1C)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 7, arg0 + 0x2C);
    if (MEM_W(0, frame.local(0x1C)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x1C));
        return;
    }
    ctx->r2 = 0;
}

extern "C" void func_800784B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x40);
    int32_t temp_at = 0, temp_t9 = 0;
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x18)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x18)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x18));
            return;
        }
    }
    MEM_W(0, frame.local(0x18)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 1, S32(frame.local(0x1C)));
    switch (MEM_W(0, frame.local(0x18))) {
    case 2:
        MEM_W(0, frame.local(0x18)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 1, S32(frame.local(0x1C)));
        if (MEM_W(0, frame.local(0x18)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x18));
            return;
        }
    case 0:
        MEM_W(0, frame.local(0x3C)) = 0;
loop_9:;
        if (MEM_BU(0x1c, frame.local(0) + MEM_W(0, frame.local(0x3C))) != MEM_BU(0xc, arg0 + MEM_W(0, frame.local(0x3C)))) {
            ctx->r2 = 2;
            return;
        }
        temp_t9 = MEM_W(0, frame.local(0x3C)) + 1;
        temp_at = temp_t9 < 0x20;
        MEM_W(0, frame.local(0x3C)) = temp_t9;
        if (temp_at == 0) {
            ctx->r2 = 0;
            return;
        }
        goto loop_9;
    default:
        ctx->r2 = MEM_W(0, frame.local(0x18));
        return;
    }
}

extern "C" void func_800785AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x38);
    uint8_t sp37 = 0;
    int32_t sp30 = 0, sp2C = 0, sp28 = 0, sp24 = 0, temp_at = 0, temp_at_2 = 0, temp_at_3 = 0, temp_at_4 = 0, temp_t0 = 0, temp_t1 = 0, temp_t2 = 0, temp_t3 = 0, temp_t4 = 0, temp_t5 = 0, temp_t5_2 = 0, temp_t6 = 0, var_v0 = 0;
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        sp2C = frame.call(func_800788CC, arg0);
        if (sp2C != 0) {
            ctx->r2 = sp2C;
            return;
        }
    }
    if (uint8_t(arg3) > 0) {
        sp28 = 1;
    } else {
        sp28 = MEM_W(0x60, arg0);
    }
    if (uint8_t(arg2) == 1) {
        MEM_B(1, arg1) = frame.call(func_80077BE0, arg1 + sp28 * 2, sp28 * -2 + 0x100);
    }
    sp30 = 0;
loop_9:;
    temp_t2 = arg1 + (sp30 << 5);
    sp24 = temp_t2;
    if (uint8_t(arg2) == 1) {
        sp2C = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x54, arg0) + uint8_t(arg3) * 8 + sp30, temp_t2, 0);
        var_v0 = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x58, arg0) + uint8_t(arg3) * 8 + sp30, sp24, 0);
    } else {
        var_v0 = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x54, arg0) + uint8_t(arg3) * 8 + sp30, sp24);
    }
    sp2C = var_v0;
    if (sp2C != 0) {
        ctx->r2 = sp2C;
        return;
    }
    temp_t5 = sp30 + 1;
    temp_at = temp_t5 < 8;
    sp30 = temp_t5;
    if (temp_at == 0) {
        if (uint8_t(arg2) == 0) {
            sp37 = frame.call(func_80077BE0, arg1 + sp28 * 2, sp28 * -2 + 0x100);
            if (MEM_BU(1, arg1) != sp37) {
                sp30 = 0;
                do {
                    temp_t6 = arg1 + (sp30 << 5);
                    sp24 = temp_t6;
                    sp2C = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x58, arg0) + uint8_t(arg3) * 8 + sp30, temp_t6);
                    temp_t4 = sp30 + 1;
                    temp_at_2 = temp_t4 < 8;
                    sp30 = temp_t4;
                } while (temp_at_2 != 0);
                if (MEM_BU(1, arg1) != sp37) {
                    ctx->r2 = 3;
                    return;
                }
                sp30 = 0;
                do {
                    temp_t5_2 = arg1 + (sp30 << 5);
                    sp24 = temp_t5_2;
                    sp2C = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x54, arg0) + uint8_t(arg3) * 8 + sp30, temp_t5_2, 0);
                    temp_t0 = sp30 + 1;
                    temp_at_3 = temp_t0 < 8;
                    sp30 = temp_t0;
                } while (temp_at_3 != 0);
                goto block_26;
            }
            sp30 = 0;
            do {
                temp_t1 = arg1 + (sp30 << 5);
                sp24 = temp_t1;
                sp2C = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x58, arg0) + uint8_t(arg3) * 8 + sp30, temp_t1, 0);
                temp_t3 = sp30 + 1;
                temp_at_4 = temp_t3 < 8;
                sp30 = temp_t3;
            } while (temp_at_4 != 0);
            goto block_26;
        }
block_26:;
        ctx->r2 = 0;
        return;
    }
    goto loop_9;
}

extern "C" void func_800788CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0;
    MEM_W(0, frame.local(0x20)) = 0;
    MEM_W(0, frame.local(0x24)) = 0;
    do {
        MEM_B(0x28, frame.local(0) + MEM_W(0, frame.local(0x24))) = MEM_BU(0x65, arg0);
        const int32_t temp_t1 = MEM_W(0, frame.local(0x24)) + 1;
        temp_at = temp_t1 < 0x20;
        MEM_W(0, frame.local(0x24)) = temp_t1;
    } while (temp_at != 0);
    const int32_t temp_v0 = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), 0x400, S32(frame.local(0x28)), 0);
    MEM_W(0, frame.local(0x20)) = temp_v0;
    ctx->r2 = temp_v0;
}

extern "C" void wdc_pak_read(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x60);
    int32_t var_t6 = 0, var_t7 = 0, temp_at = 0, temp_at_2 = 0, temp_at_3 = 0, temp_s0 = 0, temp_t2 = 0, temp_t3 = 0, temp_t4 = 0, temp_t9 = 0;
    MEM_W(0, frame.local(0x5C)) = 0;
    MEM_W(0, frame.local(0x54)) = S32(D_800E24E0);
    MEM_W(0, frame.local(0x28)) = 2;
    frame.call(func_800759D0);
    MEM_B(0, D_800DFE00) = 2;
    frame.call(func_80078B5C, arg1, uint16_t(arg2));
    MEM_W(0, frame.local(0x5C)) = frame.call(func_80075A40, 1, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, 0, 1);
loop_1:;
    MEM_W(0, frame.local(0x5C)) = frame.call(func_80075A40, 0, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, 0, 1);
    MEM_W(0, frame.local(0x54)) = S32(D_800E24E0);
    if (arg1 != 0) {
        MEM_W(0, frame.local(0x58)) = 0;
        if (arg1 > 0) {
            do {
                temp_t4 = MEM_W(0, frame.local(0x58)) + 1;
                temp_at = temp_t4 < arg1;
                MEM_W(0, frame.local(0x58)) = temp_t4;
                ++MEM_W(0, frame.local(0x54));
            } while (temp_at != 0);
        }
    }
    var_t7 = MEM_W(0, frame.local(0x54));
    var_t6 = S32(frame.local(0x2C));
    temp_t9 = var_t7 + 0x24;
    do {
        temp_at_2 = S32(load_unaligned(rdram, var_t7, 0));
        var_t7 += 0xC;
        var_t6 += 0xC;
        MEM_W(-0xc, var_t6) = temp_at_2;
        MEM_W(-8, var_t6) = S32(load_unaligned(rdram, var_t7, -8));
        MEM_W(-4, var_t6) = S32(load_unaligned(rdram, var_t7, -4));
    } while (var_t7 != temp_t9);
    MEM_W(0, var_t6) = S32(load_unaligned(rdram, var_t7, 0));
    temp_t2 = (MEM_BU(0, frame.local(0x2E)) & 0xC0) >> 4;
    MEM_W(0, frame.local(0x5C)) = temp_t2;
    if (temp_t2 == 0) {
        MEM_B(0, frame.local(0x27)) = frame.call(func_80079B10, S32(frame.local(0x2C)) + 6);
        if (MEM_BU(0, frame.local(0x27)) != MEM_BU(0, frame.local(0x52))) {
            MEM_W(0, frame.local(0x5C)) = frame.call(wdc_pak_status, arg0, arg1);
            if (MEM_W(0, frame.local(0x5C)) != 0) {
                frame.call(func_80075A14);
            } else {
                MEM_W(0, frame.local(0x5C)) = 4;
                goto block_15;
            }
        } else {
            MEM_W(0, frame.local(0x58)) = 0;
            do {
                MEM_B(0, arg3) = MEM_BU(0x32, frame.local(0) + MEM_W(0, frame.local(0x58)));
                temp_t3 = MEM_W(0, frame.local(0x58)) + 1;
                temp_at_3 = temp_t3 < 0x20;
                MEM_W(0, frame.local(0x58)) = temp_t3;
                ++arg3;
            } while (temp_at_3 != 0);
            goto block_15;
        }
    } else {
        MEM_W(0, frame.local(0x5C)) = 1;
block_15:;
        if (MEM_W(0, frame.local(0x5C)) != 4 || (temp_s0 = MEM_W(0, frame.local(0x28)) >= 0, (MEM_W(0, frame.local(0x28)) -= 1, MEM_W(0, frame.local(0x28))), temp_s0 == 0)) {
            frame.call(func_80075A14);
        } else {
            goto loop_1;
        }
    }
    ctx->r2 = MEM_W(0, frame.local(0x5C));
}

extern "C" void func_80078B5C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0, temp_at_2 = 0;
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    MEM_W(0, D_800E251C) = 1;
    MEM_B(0, frame.local(0x1C)) = 0xFF;
    MEM_B(0, frame.local(0x1D)) = 3;
    MEM_B(0, frame.local(0x1E)) = 0x21;
    MEM_B(0, frame.local(0x1F)) = 2;
    const int32_t temp_v0 = frame.call(func_80079A60, uint16_t(arg1));
    MEM_B(0, frame.local(0x42)) = 0xFF;
    MEM_H(0, frame.local(0x20)) = temp_v0 | (uint16_t(arg1) << 5);
    MEM_W(0, frame.local(0x18)) = 0;
    do {
        MEM_B(0x22, frame.local(0) + MEM_W(0, frame.local(0x18))) = 0xFF;
        const int32_t temp_t0 = MEM_W(0, frame.local(0x18)) + 1;
        temp_at = temp_t0 < 0x20;
        MEM_W(0, frame.local(0x18)) = temp_t0;
    } while (temp_at != 0);
    if (arg0 != 0) {
        MEM_W(0, frame.local(0x18)) = 0;
        if (arg0 > 0) {
            do {
                MEM_B(0, MEM_W(0, frame.local(0x44))) = 0;
                const int32_t temp_t6 = MEM_W(0, frame.local(0x18)) + 1;
                temp_at_2 = temp_t6 < arg0;
                MEM_W(0, frame.local(0x18)) = temp_t6;
                ++MEM_W(0, frame.local(0x44));
            } while (temp_at_2 != 0);
        }
    }
    int32_t var_t9 = S32(frame.local(0x1C));
    const int32_t temp_t1 = var_t9 + 0x24;
    int32_t var_t8 = MEM_W(0, frame.local(0x44));
    do {
        const int32_t temp_at_3 = MEM_W(0, var_t9);
        var_t9 += 0xC;
        var_t8 += 0xC;
        store_unaligned(rdram, var_t8, -0xc, temp_at_3);
        store_unaligned(rdram, var_t8, -8, MEM_W(-8, var_t9));
        store_unaligned(rdram, var_t8, -4, MEM_W(-4, var_t9));
    } while (var_t9 != temp_t1);
    store_unaligned(rdram, var_t8, 0, MEM_W(0, var_t9));
    const int32_t temp_t3 = MEM_W(0, frame.local(0x44)) + 0x28;
    MEM_W(0, frame.local(0x44)) = temp_t3;
    MEM_B(0, temp_t3) = 0xFE;
}

extern "C" void func_80078CA0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x488);
    int32_t result1 = 0, temp_at = 0, temp_at_2 = 0, temp_t0 = 0, temp_t0_2 = 0, temp_t4 = 0, temp_t5 = 0, temp_t6 = 0, temp_t8 = 0, temp_t7 = 0, temp_t9 = 0, temp_t1 = 0, temp_t9_2 = 0;
    MEM_W(0, frame.local(0x34)) = 0;
    MEM_W(0, frame.local(0x480)) = frame.call(func_800784B0, arg0);
    if (MEM_W(0, frame.local(0x480)) == 2) {
        MEM_W(0, frame.local(0x480)) = frame.call(func_80078254, arg0);
    }
    if (MEM_W(0, frame.local(0x480)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x480));
        return;
    }
    MEM_W(0, frame.local(0x480)) = frame.call(func_80079364, arg0, S32(frame.local(0x38)));
    if (MEM_W(0, frame.local(0x480)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x480));
        return;
    }
    MEM_W(0, frame.local(0x484)) = 0;
    if (MEM_W(0x50, arg0) > 0) {
loop_7:;
        MEM_W(0, frame.local(0x480)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + MEM_W(0, frame.local(0x484)), S32(frame.local(0x25C)));
        if (MEM_W(0, frame.local(0x480)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x480));
            return;
        }
        if (MEM_HU(0, frame.local(0x260)) != 0 && MEM_W(0, frame.local(0x25C)) != 0) {
            MEM_H(0, frame.local(0x47C)) = MEM_HU(0, frame.local(0x262));
            MEM_W(0, frame.local(0x2C)) = 0;
            MEM_W(0, frame.local(0x28)) = 0;
            MEM_B(0, frame.local(0x33)) = 0xFF;
            if (MEM_HU(0, frame.local(0x47C)) >= MEM_W(0x60, arg0) && MEM_BU(0, frame.local(0x47C)) < MEM_BU(0x64, arg0) && MEM_BU(0, frame.local(0x47D)) > 0 && MEM_BU(0, frame.local(0x47D)) < 0x80) {
loop_15:;
                if (MEM_BU(0, frame.local(0x33)) != MEM_BU(0, frame.local(0x47C))) {
                    MEM_B(0, frame.local(0x33)) = MEM_BU(0, frame.local(0x47C));
                    MEM_W(0, frame.local(0x480)) = frame.call(func_800785AC, arg0, S32(frame.local(0x27C)), 0, MEM_BU(0, frame.local(0x47C)));
                    if (MEM_W(0, frame.local(0x480)) != 0 && MEM_W(0, frame.local(0x480)) != 3) {
                        ctx->r2 = MEM_W(0, frame.local(0x480));
                        return;
                    }
                }
                MEM_H(4, frame.local(0)) = MEM_HU(0, frame.local(0x47C));
                result1 = frame.call(func_80079518, arg0, MEM_W(4, frame.local(0)), S32(frame.local(0x38)));
                MEM_W(0, frame.local(0x2C)) = result1 - MEM_W(0, frame.local(0x28));
                if (MEM_W(0, frame.local(0x2C)) != 0 || ((MEM_W(0, frame.local(0x28)) = 1, MEM_W(0, frame.local(0x28))), (MEM_H(0, frame.local(0x47C)) = MEM_HU(0, S32(frame.local(0x27C)) + MEM_BU(0, frame.local(0x47D)) * 2), MEM_HU(0, frame.local(0x47C))), MEM_HU(0, frame.local(0x47C)) < MEM_W(0x60, arg0) != 0) || MEM_BU(0, frame.local(0x47C)) >= MEM_BU(0x64, arg0) || MEM_BU(0, frame.local(0x47D)) <= 0 || MEM_BU(0, frame.local(0x47D)) >= 0x80) {
                    goto block_24;
                }
                goto loop_15;
            }
block_24:;
            if (MEM_W(0, frame.local(0x2C)) != 0 || MEM_HU(0, frame.local(0x47C)) != 1) {
                MEM_H(0, frame.local(0x260)) = 0;
                MEM_W(0, frame.local(0x25C)) = 0;
                MEM_H(0, frame.local(0x262)) = 0;
                MEM_B(0, frame.local(0x264)) = 0;
                MEM_H(0, frame.local(0x266)) = 0;
                if (MEM_BU(0x65, arg0) != 0) {
                    MEM_B(0x65, arg0) = 0U;
                    MEM_W(0, frame.local(0x480)) = frame.call(func_800788CC, arg0);
                    if (MEM_W(0, frame.local(0x480)) != 0) {
                        ctx->r2 = MEM_W(0, frame.local(0x480));
                        return;
                    }
                }
                MEM_W(0, frame.local(0x480)) = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + MEM_W(0, frame.local(0x484)), S32(frame.local(0x25C)), 0);
                if (MEM_W(0, frame.local(0x480)) != 0) {
                    ctx->r2 = MEM_W(0, frame.local(0x480));
                    return;
                }
                ++MEM_W(0, frame.local(0x34));
                goto block_40;
            }
            goto block_40;
        }
        if (MEM_HU(0, frame.local(0x260)) != 0 || MEM_W(0, frame.local(0x25C)) != 0) {
            MEM_H(0, frame.local(0x260)) = 0;
            MEM_W(0, frame.local(0x25C)) = 0;
            MEM_H(0, frame.local(0x262)) = 0;
            MEM_B(0, frame.local(0x264)) = 0;
            MEM_H(0, frame.local(0x266)) = 0;
            if (MEM_BU(0x65, arg0) != 0) {
                MEM_B(0x65, arg0) = 0U;
                MEM_W(0, frame.local(0x480)) = frame.call(func_800788CC, arg0);
                if (MEM_W(0, frame.local(0x480)) != 0) {
                    ctx->r2 = MEM_W(0, frame.local(0x480));
                    return;
                }
            }
            MEM_W(0, frame.local(0x480)) = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + MEM_W(0, frame.local(0x484)), S32(frame.local(0x25C)), 0);
            if (MEM_W(0, frame.local(0x480)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x480));
                return;
            }
            ++MEM_W(0, frame.local(0x34));
            goto block_40;
        }
block_40:;
        temp_t0 = MEM_W(0, frame.local(0x484)) + 1;
        MEM_W(0, frame.local(0x484)) = temp_t0;
        if (temp_t0 >= MEM_W(0x50, arg0)) {
            goto block_41;
        }
        goto loop_7;
    }
block_41:;
    MEM_W(0, frame.local(0x484)) = 0;
    if (MEM_W(0x50, arg0) > 0) {
loop_42:;
        MEM_W(0, frame.local(0x480)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + MEM_W(0, frame.local(0x484)), S32(frame.local(0x25C)));
        if (MEM_W(0, frame.local(0x480)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x480));
            return;
        }
        if (MEM_HU(0, frame.local(0x260)) != 0 && MEM_W(0, frame.local(0x25C)) != 0 && MEM_HU(0, frame.local(0x262)) >= MEM_HU(0x62, arg0)) {
            MEM_H(0x23c, frame.local(0) + MEM_W(0, frame.local(0x484)) * 2) = MEM_HU(0, frame.local(0x262));
        } else {
            MEM_H(0x23c, frame.local(0) + MEM_W(0, frame.local(0x484)) * 2) = 0;
        }
        temp_t4 = MEM_W(0, frame.local(0x484)) + 1;
        MEM_W(0, frame.local(0x484)) = temp_t4;
        if (temp_t4 >= MEM_W(0x50, arg0)) {
            goto block_50;
        }
        goto loop_42;
    }
block_50:;
    MEM_B(0, frame.local(0x33)) = 0;
    if (MEM_BU(0x64, arg0) > 0) {
loop_51:;
        MEM_W(0, frame.local(0x480)) = frame.call(func_800785AC, arg0, S32(frame.local(0x27C)), 0, MEM_BU(0, frame.local(0x33)));
        if (MEM_W(0, frame.local(0x480)) != 0 && MEM_W(0, frame.local(0x480)) != 3) {
            ctx->r2 = MEM_W(0, frame.local(0x480));
            return;
        }
        if (MEM_BU(0, frame.local(0x33)) > 0) {
            MEM_W(0, frame.local(0x24)) = 1;
        } else {
            MEM_W(0, frame.local(0x24)) = MEM_W(0x60, arg0);
        }
        MEM_W(0, frame.local(0x484)) = 0;
        if (MEM_W(0, frame.local(0x24)) > 0) {
            do {
                temp_t5 = MEM_W(0, frame.local(0x484)) * 2;
                MEM_H(0x37c, frame.local(0) + temp_t5) = MEM_HU(0x27c, frame.local(0) + temp_t5);
                temp_t8 = MEM_W(0, frame.local(0x484)) + 1;
                temp_at = temp_t8 < MEM_W(0, frame.local(0x24));
                MEM_W(0, frame.local(0x484)) = temp_t8;
            } while (temp_at != 0);
        }
        if (MEM_W(0, frame.local(0x484)) < 0x80) {
            do {
                MEM_H(0x37c, frame.local(0) + MEM_W(0, frame.local(0x484)) * 2) = 3;
                temp_t6 = MEM_W(0, frame.local(0x484)) + 1;
                temp_at_2 = temp_t6 < 0x80;
                MEM_W(0, frame.local(0x484)) = temp_t6;
            } while (temp_at_2 != 0);
        }
        MEM_W(0, frame.local(0x484)) = 0;
        if (MEM_W(0x50, arg0) > 0) {
            do {
                temp_t7 = S32(S32(frame.local(0x23C)) + MEM_W(0, frame.local(0x484)) * 2);
                if (MEM_BU(0, temp_t7) == MEM_BU(0, frame.local(0x33)) && MEM_HU(0, temp_t7) >= MEM_HU(0x62, arg0)) {
loop_64:;
                    temp_t1 = MEM_BU(0x23d, frame.local(0) + MEM_W(0, frame.local(0x484)) * 2);
                    MEM_B(0, frame.local(0x23)) = temp_t1;
                    MEM_H(0, frame.local(0x20)) = MEM_HU(0, S32(frame.local(0x27C)) + temp_t1 * 2);
                    MEM_H(0, S32(frame.local(0x37C)) + MEM_BU(0, frame.local(0x23)) * 2) = MEM_HU(0, frame.local(0x20));
                    MEM_H(0, S32(frame.local(0x23C)) + MEM_W(0, frame.local(0x484)) * 2) = MEM_HU(0, frame.local(0x20));
                    temp_t9 = S32(S32(frame.local(0x23C)) + MEM_W(0, frame.local(0x484)) * 2);
                    if (MEM_BU(0, temp_t9) == MEM_BU(0, frame.local(0x33))) {
                        if (MEM_HU(0, temp_t9) >= MEM_HU(0x62, arg0)) {
                            goto loop_64;
                        }
                    }
                }
                temp_t0_2 = MEM_W(0, frame.local(0x484)) + 1;
                MEM_W(0, frame.local(0x484)) = temp_t0_2;
            } while (temp_t0_2 < MEM_W(0x50, arg0));
        }
        MEM_W(0, frame.local(0x480)) = frame.call(func_800785AC, arg0, S32(frame.local(0x37C)), 1, MEM_BU(0, frame.local(0x33)));
        if (MEM_W(0, frame.local(0x480)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x480));
            return;
        }
        temp_t9_2 = MEM_BU(0, frame.local(0x33)) + 1;
        MEM_B(0, frame.local(0x33)) = temp_t9_2;
        if ((temp_t9_2 & 0xFF) >= MEM_BU(0x64, arg0)) {
            goto block_70;
        }
        goto loop_51;
    }
block_70:;
    if (MEM_W(0, frame.local(0x34)) != 0) {
        MEM_W(0, arg0) |= 2;
    } else {
        MEM_W(0, arg0) &= ~2;
    }
    ctx->r2 = 0;
}

extern "C" void func_80079364(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x130);
    int32_t temp_at = 0, temp_at_2 = 0, temp_at_3 = 0, temp_t0 = 0, temp_t7 = 0, temp_t9 = 0, temp_t3 = 0, temp_t3_2 = 0, temp_t8 = 0;
    MEM_W(0, frame.local(0x12C)) = 0;
    do {
        MEM_B(0x101, arg1 + MEM_W(0, frame.local(0x12C))) = 0;
        temp_t0 = MEM_W(0, frame.local(0x12C)) + 1;
        temp_at = temp_t0 < 0x100;
        MEM_W(0, frame.local(0x12C)) = temp_t0;
    } while (temp_at != 0);
    MEM_B(0x100, arg1) = 0xFF;
    MEM_B(0, frame.local(0x123)) = 0;
    if (MEM_BU(0x64, arg0) > 0) {
loop_3:;
        if (MEM_BU(0, frame.local(0x123)) > 0) {
            MEM_W(0, frame.local(0x124)) = 1;
        } else {
            MEM_W(0, frame.local(0x124)) = MEM_W(0x60, arg0);
        }
        MEM_W(0, frame.local(0x1C)) = frame.call(func_800785AC, arg0, S32(frame.local(0x20)), 0, MEM_BU(0, frame.local(0x123)));
        if (MEM_W(0, frame.local(0x1C)) != 0 && MEM_W(0, frame.local(0x1C)) != 3) {
            ctx->r2 = MEM_W(0, frame.local(0x1C));
            return;
        }
        temp_at_2 = MEM_W(0, frame.local(0x124)) < 0x80;
        MEM_W(0, frame.local(0x12C)) = MEM_W(0, frame.local(0x124));
        if (temp_at_2 != 0) {
            do {
                MEM_H(0, frame.local(0x120)) = MEM_HU(0, S32(frame.local(0x20)) + MEM_W(0, frame.local(0x12C)) * 2);
                if (MEM_HU(0, frame.local(0x120)) >= MEM_W(0x60, arg0)) {
                    temp_t3 = MEM_BU(0, frame.local(0x123));
                    if (MEM_BU(0, frame.local(0x120)) != temp_t3) {
                        temp_t7 = MEM_BU(0, frame.local(0x121)) / 4 + ((MEM_BU(0, frame.local(0x120)) % 8) << 5);
                        MEM_W(0, frame.local(0x128)) = temp_t7;
                        temp_t8 = arg1 + temp_t7;
                        MEM_B(0x101, temp_t8) |= 1 << (temp_t3 % 8);
                    }
                }
                temp_t9 = MEM_W(0, frame.local(0x12C)) + 1;
                temp_at_3 = temp_t9 < 0x80;
                MEM_W(0, frame.local(0x12C)) = temp_t9;
            } while (temp_at_3 != 0);
        }
        temp_t3_2 = MEM_BU(0, frame.local(0x123)) + 1;
        MEM_B(0, frame.local(0x123)) = temp_t3_2;
        if ((temp_t3_2 & 0xFF) >= MEM_BU(0x64, arg0)) {
            goto block_15;
        }
        goto loop_3;
    }
block_15:;
    ctx->r2 = 0;
}

extern "C" void func_80079518(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x30);
    int32_t sp2C = 0, sp28 = 0, sp24 = 0, sp1C = 0, sp18 = 0, temp_at = 0, temp_at_2 = 0, temp_t4 = 0, temp_t4_2 = 0, temp_t0 = 0;
    uint8_t sp23 = 0;
    sp24 = 0;
    sp18 = 0;
    sp28 = uint8_t(arg1 >> 16) / 4 + ((uint8_t(arg1 >> 24) % 8) << 5);
    sp23 = 0;
    if (MEM_BU(0x64, arg0) > 0) {
loop_1:;
        if (sp23 > 0) {
            sp1C = 1;
        } else {
            sp1C = MEM_W(0x60, arg0);
        }
        if (sp23 == uint8_t(arg1 >> 24) || MEM_BU(0x101, arg2 + sp28) & (1 << (sp23 % 8))) {
            if (sp23 != MEM_BU(0x100, arg2)) {
                sp18 = frame.call(func_800785AC, arg0, arg2, 0, sp23);
                if (sp18 != 0 && sp18 != 3) {
                    ctx->r2 = sp18;
                    return;
                }
                MEM_B(0x100, arg2) = sp23;
                goto block_11;
            }
block_11:;
            temp_t4 = sp1C;
            temp_at = sp24 < 2;
            sp2C = temp_t4;
            if (temp_at != 0 && temp_t4 < 0x80) {
loop_13:;
                if (MEM_HU(0, arg2 + sp2C * 2) == uint16_t(U32(arg1) >> 16)) {
                    ++sp24;
                }
                temp_t4_2 = sp2C + 1;
                temp_at_2 = sp24 < 2;
                sp2C = temp_t4_2;
                if (temp_at_2 != 0 && temp_t4_2 < 0x80) {
                    goto loop_13;
                }
            }
            if (sp24 >= 2) {
                ctx->r2 = 2;
                return;
            }
            goto block_19;
        }
block_19:;
        temp_t0 = sp23 + 1;
        sp23 = temp_t0;
        if ((temp_t0 & 0xFF) >= MEM_BU(0x64, arg0)) {
            goto block_20;
        }
        goto loop_1;
    }
block_20:;
    ctx->r2 = sp24;
}

extern "C" void wdc_pak_write(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x60);
    int32_t result1 = 0, var_t8 = 0, var_t9 = 0, temp_at = 0, temp_at_2 = 0, temp_s0 = 0, temp_t4 = 0, temp_t6 = 0, temp_t1 = 0;
    MEM_W(0, frame.local(0x5C)) = 0;
    MEM_W(0, frame.local(0x54)) = S32(D_800E24E0);
    MEM_W(0, frame.local(0x28)) = 2;
    if (arg4 != 1 && uint16_t(arg2) < 7 && uint16_t(arg2) != 0) {
        ctx->r2 = 0;
        return;
    }
    frame.call(func_800759D0);
    MEM_B(0, D_800DFE00) = 3;
    frame.call(func_80079904, arg1, uint16_t(arg2), arg3);
    MEM_W(0, frame.local(0x5C)) = frame.call(func_80075A40, 1, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, 0, 1);
loop_5:;
    MEM_W(0, frame.local(0x5C)) = frame.call(func_80075A40, 0, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, 0, 1);
    MEM_W(0, frame.local(0x54)) = S32(D_800E24E0);
    if (arg1 != 0) {
        MEM_W(0, frame.local(0x58)) = 0;
        if (arg1 > 0) {
            do {
                temp_t6 = MEM_W(0, frame.local(0x58)) + 1;
                temp_at = temp_t6 < arg1;
                MEM_W(0, frame.local(0x58)) = temp_t6;
                ++MEM_W(0, frame.local(0x54));
            } while (temp_at != 0);
        }
    }
    var_t9 = MEM_W(0, frame.local(0x54));
    var_t8 = S32(frame.local(0x2C));
    temp_t1 = var_t9 + 0x24;
    do {
        temp_at_2 = S32(load_unaligned(rdram, var_t9, 0));
        var_t9 += 0xC;
        var_t8 += 0xC;
        MEM_W(-0xc, var_t8) = temp_at_2;
        MEM_W(-8, var_t8) = S32(load_unaligned(rdram, var_t9, -8));
        MEM_W(-4, var_t8) = S32(load_unaligned(rdram, var_t9, -4));
    } while (var_t9 != temp_t1);
    MEM_W(0, var_t8) = S32(load_unaligned(rdram, var_t9, 0));
    temp_t4 = (MEM_BU(0, frame.local(0x2E)) & 0xC0) >> 4;
    MEM_W(0, frame.local(0x5C)) = temp_t4;
    if (temp_t4 == 0) {
        result1 = frame.call(func_80079B10, arg3);
        if (result1 != MEM_BU(0, frame.local(0x52))) {
            MEM_W(0, frame.local(0x5C)) = frame.call(wdc_pak_status, arg0, arg1);
            if (MEM_W(0, frame.local(0x5C)) != 0) {
                frame.call(func_80075A14);
            } else {
                MEM_W(0, frame.local(0x5C)) = 4;
                goto block_16;
            }
        } else {
            goto block_16;
        }
    } else {
        MEM_W(0, frame.local(0x5C)) = 1;
block_16:;
        if (MEM_W(0, frame.local(0x5C)) != 4 || (temp_s0 = MEM_W(0, frame.local(0x28)) >= 0, (MEM_W(0, frame.local(0x28)) -= 1, MEM_W(0, frame.local(0x28))), temp_s0 == 0)) {
            frame.call(func_80075A14);
        } else {
            goto loop_5;
        }
    }
    ctx->r2 = MEM_W(0, frame.local(0x5C));
}

extern "C" void func_80079904(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x48);
    int32_t temp_at = 0, temp_at_2 = 0;
    MEM_W(0, frame.local(0x44)) = S32(D_800E24E0);
    MEM_W(0, D_800E251C) = 1;
    MEM_B(0, frame.local(0x1C)) = 0xFF;
    MEM_B(0, frame.local(0x1D)) = 0x23;
    MEM_B(0, frame.local(0x1E)) = 1;
    MEM_B(0, frame.local(0x1F)) = 3;
    const int32_t temp_v0 = frame.call(func_80079A60, uint16_t(arg1));
    MEM_B(0, frame.local(0x42)) = 0xFF;
    MEM_H(0, frame.local(0x20)) = temp_v0 | (uint16_t(arg1) << 5);
    MEM_W(0, frame.local(0x18)) = 0;
    do {
        MEM_B(0x22, frame.local(0) + MEM_W(0, frame.local(0x18))) = MEM_BU(0, arg2);
        const int32_t temp_t3 = MEM_W(0, frame.local(0x18)) + 1;
        temp_at = temp_t3 < 0x20;
        MEM_W(0, frame.local(0x18)) = temp_t3;
        ++arg2;
    } while (temp_at != 0);
    if (arg0 != 0) {
        MEM_W(0, frame.local(0x18)) = 0;
        if (arg0 > 0) {
            do {
                MEM_B(0, MEM_W(0, frame.local(0x44))) = 0;
                const int32_t temp_t9 = MEM_W(0, frame.local(0x18)) + 1;
                temp_at_2 = temp_t9 < arg0;
                ++MEM_W(0, frame.local(0x44));
                MEM_W(0, frame.local(0x18)) = temp_t9;
            } while (temp_at_2 != 0);
        }
    }
    int32_t var_t2 = S32(frame.local(0x1C));
    const int32_t temp_t4 = var_t2 + 0x24;
    int32_t var_t1 = MEM_W(0, frame.local(0x44));
    do {
        const int32_t temp_at_3 = MEM_W(0, var_t2);
        var_t2 += 0xC;
        var_t1 += 0xC;
        store_unaligned(rdram, var_t1, -0xc, temp_at_3);
        store_unaligned(rdram, var_t1, -8, MEM_W(-8, var_t2));
        store_unaligned(rdram, var_t1, -4, MEM_W(-4, var_t2));
    } while (var_t2 != temp_t4);
    store_unaligned(rdram, var_t1, 0, MEM_W(0, var_t2));
    const int32_t temp_t6 = MEM_W(0, frame.local(0x44)) + 0x28;
    MEM_W(0, frame.local(0x44)) = temp_t6;
    MEM_B(0, temp_t6) = 0xFE;
}

extern "C" void func_80079A60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    uint8_t spE = 0;
    int32_t temp_at = 0, var_a1 = 0;
    int32_t var_a0 = arg0 & 0xFFFF;
    uint8_t spF = 0;
    int32_t sp8 = 0;
    do {
        if (spF & 0x10) {
            spE = 0x15;
        } else {
            spE = 0;
        }
        spF *= 2;
        if (var_a0 & 0x400) {
            var_a1 = 1;
        } else {
            var_a1 = 0;
        }
        const int32_t temp_t4 = spF | (var_a1 & 0xFF);
        const int32_t temp_t8 = temp_t4 & 0xFF;
        const int32_t temp_t1 = sp8 + 1;
        temp_at = temp_t1 < 0x10;
        spF = temp_t4;
        sp8 = temp_t1;
        var_a0 = (var_a0 * 2) & 0xFFFF;
        spF = temp_t8 ^ spE;
    } while (temp_at != 0);
    ctx->r2 = spF & 0x1F & 0xFF;
}

extern "C" void func_80079B10(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    uint8_t spF = 0, spE = 0;
    int32_t sp8 = 0, sp4 = 0, temp_at = 0, temp_t5 = 0, temp_t7 = 0, var_a0 = 0, var_a1 = 0, temp_t1 = 0;
    var_a0 = arg0;
    spF = 0;
    sp8 = 0;
    do {
        sp4 = 7;
loop_2:;
        if (spF & 0x80) {
            spE = 0x85;
        } else {
            spE = 0;
        }
        temp_t1 = spF * 2;
        spF = temp_t1;
        if (sp8 == 0x20) {
            spF = temp_t1 & 0xFF;
        } else {
            if (MEM_BU(0, var_a0) & (1 << sp4)) {
                var_a1 = 1;
            } else {
                var_a1 = 0;
            }
            spF |= var_a1;
        }
        temp_t5 = sp4 - 1;
        sp4 = temp_t5;
        spF ^= spE;
        if (temp_t5 >= 0) {
            goto loop_2;
        }
        ++var_a0;
        temp_t7 = sp8 + 1;
        temp_at = temp_t7 < 0x21;
        sp8 = temp_t7;
    } while (temp_at != 0);
    ctx->r2 = spF;
}

extern "C" void func_80079BE0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_a0 = 0, temp_a2 = 0, temp_t6 = 0, temp_t6_10 = 0, temp_t6_3 = 0, temp_t6_4 = 0, temp_t7_2 = 0, temp_t7_3 = 0, temp_t7_6 = 0, temp_t8 = 0, temp_v0_2 = 0, temp_v0_7 = 0, temp_v0_9 = 0, temp_v1 = 0, var_t8 = 0, var_t9 = 0, temp_v0 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v0_8 = 0, temp_t6_11 = 0, temp_t6_2 = 0, temp_t6_5 = 0, temp_t6_6 = 0, temp_t6_7 = 0, temp_t6_8 = 0, temp_t6_9 = 0, temp_t7 = 0, temp_t7_4 = 0, temp_t7_5 = 0, temp_t7_7 = 0, temp_t8_2 = 0, temp_t8_3 = 0, temp_t9 = 0, temp_t9_2 = 0, temp_t9_3 = 0, temp_t9_4 = 0, temp_t9_5 = 0, temp_v0_5 = 0, temp_v0_6 = 0, var_a0 = 0, var_a0_2 = 0, var_v0 = 0, var_v0_2 = 0;
    temp_a2 = arg2;
    arg2 = arg1;
    temp_t6 = arg1 & 0xFF;
    MEM_W(0xc, S32(ctx->r16)) = 0;
    MEM_W(0x10, S32(ctx->r16)) = 0;
    MEM_W(0x14, S32(ctx->r16)) = 0;
    MEM_W(0x18, S32(ctx->r16)) = 0;
    MEM_W(0x1c, S32(ctx->r16)) = 0;
    MEM_W(0x20, S32(ctx->r16)) = 0;
    switch (temp_t6) {
    case 0x63:
        temp_t7 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
        MEM_W(0, temp_a2) = temp_t7;
        MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = int8_t(MEM_W(-4, temp_t7));
        ++MEM_W(0xc, S32(ctx->r16));
        return;
    case 0x64:
    case 0x69:
        temp_v0 = MEM_BU(0x34, S32(ctx->r16));
        if (temp_v0 == 0x6C) {
            temp_t6_2 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
            MEM_W(0, temp_a2) = temp_t6_2;
            temp_t7_2 = MEM_W(-4, temp_t6_2);
            MEM_W(0, S32(ctx->r16)) = temp_t7_2 >> 0x1F;
            MEM_W(4, S32(ctx->r16)) = temp_t7_2;
        } else if (temp_v0 == 0x4C) {
            temp_t9 = ((MEM_W(0, temp_a2) + 7) & ~7) + 8;
            MEM_W(0, temp_a2) = temp_t9;
            MEM_W(0, S32(ctx->r16)) = MEM_W(-8, temp_t9);
            MEM_W(4, S32(ctx->r16)) = MEM_W(-4, temp_t9);
        } else {
            temp_t9_2 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
            MEM_W(0, temp_a2) = temp_t9_2;
            temp_t6_3 = MEM_W(-4, temp_t9_2);
            MEM_W(0, S32(ctx->r16)) = temp_t6_3 >> 0x1F;
            MEM_W(4, S32(ctx->r16)) = temp_t6_3;
        }
        if (MEM_BU(0x34, S32(ctx->r16)) == 0x68) {
            temp_t7_3 = MEM_W(4, S32(ctx->r16));
            MEM_W(0, S32(ctx->r16)) = int16_t(temp_t7_3) >> 0x1F;
            MEM_W(4, S32(ctx->r16)) = int16_t(temp_t7_3);
        }
        temp_t6_4 = MEM_W(0, S32(ctx->r16));
        if (temp_t6_4 <= 0) {
            if (temp_t6_4 >= 0) {
                goto block_17;
            }
            MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = 0x2D;
            ++MEM_W(0xc, S32(ctx->r16));
        } else {
block_17:;
            temp_v0_2 = MEM_W(0x30, S32(ctx->r16));
            if (temp_v0_2 & 2) {
                MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = 0x2B;
                ++MEM_W(0xc, S32(ctx->r16));
            } else if (temp_v0_2 & 1) {
                MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = 0x20;
                ++MEM_W(0xc, S32(ctx->r16));
            }
        }
        MEM_W(8, S32(ctx->r16)) = MEM_W(0xc, S32(ctx->r16)) + arg3;
        frame.call(func_8007B7C0, S32(ctx->r16), temp_t6);
        return;
    case 0x58:
    case 0x6F:
    case 0x75:
    case 0x78:
        temp_v0_3 = MEM_BU(0x34, S32(ctx->r16));
        if (temp_v0_3 == 0x6C) {
            temp_t7_4 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
            MEM_W(0, temp_a2) = temp_t7_4;
            temp_t8 = MEM_W(-4, temp_t7_4);
            MEM_W(0, S32(ctx->r16)) = temp_t8 >> 0x1F;
            MEM_W(4, S32(ctx->r16)) = temp_t8;
        } else if (temp_v0_3 == 0x4C) {
            temp_t7_5 = ((MEM_W(0, temp_a2) + 7) & ~7) + 8;
            MEM_W(0, temp_a2) = temp_t7_5;
            MEM_W(4, S32(ctx->r16)) = MEM_W(-4, temp_t7_5);
            MEM_W(0, S32(ctx->r16)) = MEM_W(-8, temp_t7_5);
        } else {
            temp_t9_3 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
            MEM_W(0, temp_a2) = temp_t9_3;
            temp_t7_6 = MEM_W(-4, temp_t9_3);
            MEM_W(0, S32(ctx->r16)) = temp_t7_6 >> 0x1F;
            MEM_W(4, S32(ctx->r16)) = temp_t7_6;
        }
        temp_v0_4 = MEM_BU(0x34, S32(ctx->r16));
        if (temp_v0_4 == 0x68) {
            MEM_W(0, S32(ctx->r16)) = 0;
            var_t9 = MEM_W(4, S32(ctx->r16)) & 0xFFFF;
            goto block_31;
        }
        if (temp_v0_4 == 0) {
            var_t9 = MEM_W(4, S32(ctx->r16));
            MEM_W(0, S32(ctx->r16)) = 0;
block_31:;
            MEM_W(4, S32(ctx->r16)) = var_t9;
        }
        if (MEM_W(0x30, S32(ctx->r16)) & 8 && (((MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = 0x30, MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16)))), (++MEM_W(0xc, S32(ctx->r16)), MEM_W(0xc, S32(ctx->r16))), temp_t6 == 0x78) || temp_t6 == 0x58)) {
            MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = int8_t(temp_t6);
            ++MEM_W(0xc, S32(ctx->r16));
        }
        MEM_W(8, S32(ctx->r16)) = MEM_W(0xc, S32(ctx->r16)) + arg3;
        frame.call(func_8007B7C0, S32(ctx->r16), temp_t6);
        return;
    case 0x45:
    case 0x47:
    case 0x65:
    case 0x66:
    case 0x67:
        if (MEM_BU(0x34, S32(ctx->r16)) == 0x4C) {
            temp_v0_5 = MEM_W(0, temp_a2);
            if (temp_v0_5 & 1) {
                temp_t8_2 = temp_v0_5 + 7;
                MEM_W(0, temp_a2) = temp_t8_2;
                var_v0 = temp_t8_2 - 0x16;
            } else {
                if (temp_v0_5 & 2) {
                    temp_t6_5 = temp_v0_5 + 0xA;
                    MEM_W(0, temp_a2) = temp_t6_5;
                    var_a0 = temp_t6_5 - 0x28;
                } else {
                    var_a0 = ((temp_v0_5 + 7) & ~7) + 8;
                    MEM_W(0, temp_a2) = var_a0;
                }
                var_v0 = var_a0;
            }
            store_double(rdram, S32(ctx->r16), 0, load_double(rdram, var_v0, -8));
        } else {
            temp_v0_6 = MEM_W(0, temp_a2);
            if (temp_v0_6 & 1) {
                temp_t9_4 = temp_v0_6 + 7;
                MEM_W(0, temp_a2) = temp_t9_4;
                var_v0_2 = temp_t9_4 - 0x16;
            } else {
                if (temp_v0_6 & 2) {
                    temp_t7_7 = temp_v0_6 + 0xA;
                    MEM_W(0, temp_a2) = temp_t7_7;
                    var_a0_2 = temp_t7_7 - 0x28;
                } else {
                    var_a0_2 = ((temp_v0_6 + 7) & ~7) + 8;
                    MEM_W(0, temp_a2) = var_a0_2;
                }
                var_v0_2 = var_a0_2;
            }
            store_double(rdram, S32(ctx->r16), 0, load_double(rdram, var_v0_2, -8));
        }
        if (MEM_HU(0, S32(ctx->r16)) & 0x8000) {
            MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = 0x2D;
            ++MEM_W(0xc, S32(ctx->r16));
        } else {
            temp_v0_7 = MEM_W(0x30, S32(ctx->r16));
            if (temp_v0_7 & 2) {
                MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = 0x2B;
                ++MEM_W(0xc, S32(ctx->r16));
            } else if (temp_v0_7 & 1) {
                MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = 0x20;
                ++MEM_W(0xc, S32(ctx->r16));
            }
        }
        MEM_W(8, S32(ctx->r16)) = MEM_W(0xc, S32(ctx->r16)) + arg3;
        frame.call(func_8007BFD0, S32(ctx->r16), temp_t6);
        return;
    case 0x6E:
        temp_v0_8 = MEM_BU(0x34, S32(ctx->r16));
        if (temp_v0_8 == 0x68) {
            temp_t6_6 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
            MEM_W(0, temp_a2) = temp_t6_6;
            MEM_H(0, MEM_W(-4, temp_t6_6)) = int16_t(MEM_W(0x2c, S32(ctx->r16)));
            return;
        }
        if (temp_v0_8 == 0x6C) {
            temp_t9_5 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
            MEM_W(0, temp_a2) = temp_t9_5;
            MEM_W(0, MEM_W(-4, temp_t9_5)) = MEM_W(0x2c, S32(ctx->r16));
            return;
        }
        if (temp_v0_8 == 0x4C) {
            temp_t6_7 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
            MEM_W(0, temp_a2) = temp_t6_7;
            temp_t6_8 = MEM_W(-4, temp_t6_7);
            MEM_W(0, temp_t6_8) = 0;
            MEM_W(4, temp_t6_8) = MEM_W(0x2c, S32(ctx->r16));
            return;
        }
        temp_t6_9 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
        MEM_W(0, temp_a2) = temp_t6_9;
        MEM_W(0, MEM_W(-4, temp_t6_9)) = MEM_W(0x2c, S32(ctx->r16));
        return;
    case 0x70:
        temp_t8_3 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
        MEM_W(0, temp_a2) = temp_t8_3;
        temp_t6_10 = MEM_W(-4, temp_t8_3);
        MEM_W(4, S32(ctx->r16)) = temp_t6_10;
        MEM_W(0, S32(ctx->r16)) = temp_t6_10 >> 0x1F;
        MEM_W(8, S32(ctx->r16)) = MEM_W(0xc, S32(ctx->r16)) + arg3;
        frame.call(func_8007B7C0, S32(ctx->r16), 0x78);
        return;
    case 0x73:
        temp_t6_11 = ((MEM_W(0, temp_a2) + 3) & ~3) + 4;
        MEM_W(0, temp_a2) = temp_t6_11;
        temp_a0 = MEM_W(-4, temp_t6_11);
        MEM_W(8, S32(ctx->r16)) = temp_a0;
        temp_v0_9 = frame.call(func_8007B74C, temp_a0);
        temp_v1 = MEM_W(0x24, S32(ctx->r16));
        MEM_W(0x14, S32(ctx->r16)) = temp_v0_9;
        if (temp_v1 >= 0 && temp_v1 < temp_v0_9) {
            MEM_W(0x14, S32(ctx->r16)) = temp_v1;
            return;
        }
        return;
    case 0x25:
        MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = 0x25;
        var_t8 = MEM_W(0xc, S32(ctx->r16)) + 1;
block_72:;
        MEM_W(0xc, S32(ctx->r16)) = var_t8;
        break;
    default:
        MEM_B(0, arg3 + MEM_W(0xc, S32(ctx->r16))) = int8_t(temp_t6);
        var_t8 = MEM_W(0xc, S32(ctx->r16)) + 1;
        goto block_72;
    }
}

extern "C" void func_8007A250(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(0xc, ctx->r29) = ctx->r7;
    const Frame frame(rdram, ctx, 0xd8);
    int32_t temp_t6 = 0, temp_t6_2 = 0, temp_t6_3 = 0, temp_t7_2 = 0, temp_t8 = 0, temp_t8_2 = 0, temp_t8_3 = 0, temp_t9 = 0, temp_t9_3 = 0, temp_v0_10 = 0, temp_v0_11 = 0, temp_v0_12 = 0, temp_v0_13 = 0, temp_v0_14 = 0, temp_v0_3 = 0, temp_v0_4 = 0, temp_v0_5 = 0, temp_v0_6 = 0, temp_v0_7 = 0, temp_v0_8 = 0, temp_v0_9 = 0, var_a3 = 0, var_s0_2 = 0, var_s0_3 = 0, var_s0_4 = 0, var_s0_5 = 0, var_s0_6 = 0, var_s0_7 = 0, var_s1 = 0, var_s1_2 = 0, var_s1_3 = 0, var_s1_4 = 0, var_s1_5 = 0, var_s2 = 0, var_s3 = 0, var_s2_2 = 0, temp_t7 = 0, temp_t9_2 = 0, temp_v0 = 0, temp_v0_2 = 0, var_a1 = 0, var_a1_2 = 0, var_s0 = 0;
    var_a3 = arg2;
    var_s3 = arg1;
    MEM_W(0, frame.local(0xCC)) = 0;
loop_1:;
    temp_v0 = MEM_BU(0, var_a3);
    var_s2 = var_a3;
    var_s0 = temp_v0;
    if (temp_v0 != 0 && temp_v0 != 0x25) {
loop_3:;
        temp_v0_2 = MEM_BU(1, var_s2);
        ++var_s2;
        var_s0 = temp_v0_2;
        if (temp_v0_2 != 0) {
            if (temp_v0_2 != 0x25) {
                goto loop_3;
            }
        }
    }
    temp_v0_3 = var_s2 - var_a3;
    if (temp_v0_3 > 0) {
        temp_v0_4 = frame.call(LOOKUP_FUNC(arg0), var_s3, var_a3, temp_v0_3, var_a3);
        var_s3 = temp_v0_4;
        if (temp_v0_4 != 0) {
            MEM_W(0, frame.local(0xCC)) += temp_v0_3;
            goto block_9;
        }
        ctx->r2 = MEM_W(0, frame.local(0xCC));
        return;
    }
block_9:;
    var_s2_2 = var_s2 + 1;
    if (var_s0 == 0) {
        ctx->r2 = MEM_W(0, frame.local(0xCC));
        return;
    }
    MEM_W(0, frame.local(0xD0)) = 0;
    temp_v0_5 = frame.call(func_8007B774, D_800A1AD4, MEM_BU(1, var_s2));
    var_s0_2 = temp_v0_5;
    if (temp_v0_5 != 0) {
        do {
            var_s2_2 += 1;
            MEM_W(0, frame.local(0xD0)) |= MEM_W(0, S32(D_800A1ADC) + S32((var_s0_2 - S32(D_800A1AD4)) * 4));
            temp_v0_6 = frame.call(func_8007B774, D_800A1AD4, MEM_BU(0, var_s2_2));
            var_s0_2 = temp_v0_6;
        } while (temp_v0_6 != 0);
    }
    if (MEM_BU(0, var_s2_2) == 0x2A) {
        temp_t9 = (MEM_W(0, frame.local(0xe4)) + 3) & ~3;
        MEM_W(0, frame.local(0xe4)) = temp_t9 + 4;
        temp_t8 = MEM_W(0, temp_t9);
        var_s2_2 += 1;
        MEM_W(0, frame.local(0xC8)) = temp_t8;
        if (temp_t8 < 0) {
            MEM_W(0, frame.local(0xC8)) = -temp_t8;
            MEM_W(0, frame.local(0xD0)) |= 4;
        }
        var_a1 = MEM_BU(0, var_s2_2);
    } else {
        MEM_W(0, frame.local(0xC8)) = 0;
        var_a1 = MEM_BU(0, var_s2_2);
        if (var_a1 >= 0x30 && var_a1 < 0x3A) {
loop_19:;
            if (MEM_W(0, frame.local(0xC8)) < 0x3E7) {
                MEM_W(0, frame.local(0xC8)) = var_a1 + MEM_W(0, frame.local(0xC8)) * 0xA - 0x30;
            }
            var_a1 = MEM_BU(1, var_s2_2);
            var_s2_2 += 1;
            if (var_a1 >= 0x30 && var_a1 < 0x3A) {
                goto loop_19;
            }
        }
    }
    if (var_a1 != 0x2E) {
        MEM_W(0, frame.local(0xC4)) = -1;
        var_a1_2 = MEM_BU(0, var_s2_2);
    } else {
        temp_t7 = MEM_BU(1, var_s2_2);
        var_s2_2 += 1;
        if (temp_t7 == 0x2A) {
            temp_t8_2 = (MEM_W(0, frame.local(0xe4)) + 3) & ~3;
            MEM_W(0, frame.local(0xe4)) = temp_t8_2 + 4;
            var_s2_2 += 1;
            MEM_W(0, frame.local(0xC4)) = MEM_W(0, temp_t8_2);
            var_a1_2 = MEM_BU(0, var_s2_2);
        } else {
            MEM_W(0, frame.local(0xC4)) = 0;
            var_a1_2 = MEM_BU(0, var_s2_2);
            if (var_a1_2 >= 0x30 && var_a1_2 < 0x3A) {
loop_29:;
                if (MEM_W(0, frame.local(0xC4)) < 0x3E7) {
                    MEM_W(0, frame.local(0xC4)) = var_a1_2 + MEM_W(0, frame.local(0xC4)) * 0xA - 0x30;
                }
                var_a1_2 = MEM_BU(1, var_s2_2);
                var_s2_2 += 1;
                if (var_a1_2 >= 0x30 && var_a1_2 < 0x3A) {
                    goto loop_29;
                }
            }
        }
    }
    if (S32(frame.call(func_8007B774, D_800A1AD0, var_a1_2)) != 0) {
        temp_t9_2 = MEM_BU(0, var_s2_2);
        var_s2_2 += 1;
        MEM_B(0, frame.local(0xD4)) = temp_t9_2;
    } else {
        MEM_B(0, frame.local(0xD4)) = 0;
    }
    if (MEM_BU(0, frame.local(0xD4)) == 0x6C && MEM_BU(0, var_s2_2) == 0x6C) {
        MEM_B(0, frame.local(0xD4)) = 0x4C;
        var_s2_2 += 1;
    }
    const gpr saved = ctx->r16;
    ctx->r16 = S32(frame.local(0xA0)); // the conversion state is a register argument
    frame.call(func_80079BE0, 0, MEM_BU(0, var_s2_2), S32(frame.local(0xe4)), S32(frame.local(0x74)));
    ctx->r16 = saved;
    temp_t9_3 = MEM_W(0, frame.local(0xC8)) - MEM_W(0, frame.local(0xAC)) - MEM_W(0, frame.local(0xB0)) - MEM_W(0, frame.local(0xB4)) - MEM_W(0, frame.local(0xB8)) - MEM_W(0, frame.local(0xBC)) - MEM_W(0, frame.local(0xC0));
    MEM_W(0, frame.local(0xC8)) = temp_t9_3;
    temp_t6 = temp_t9_3 > 0;
    if (!(MEM_W(0, frame.local(0xD0)) & 4) && temp_t6 != 0) {
        var_s1 = temp_t9_3;
        if (temp_t6 != 0) {
loop_42:;
            var_s0_3 = var_s1;
            if (U32(var_s1) >= 0x21U) {
                var_s0_3 = 0x20;
            }
            if (var_s0_3 > 0) {
                temp_v0_7 = frame.call(LOOKUP_FUNC(arg0), var_s3, S32(D_80099F30), var_s0_3);
                var_s3 = temp_v0_7;
                if (temp_v0_7 != 0) {
                    MEM_W(0, frame.local(0xCC)) += var_s0_3;
                    goto block_48;
                }
                ctx->r2 = MEM_W(0, frame.local(0xCC));
                return;
            }
block_48:;
            var_s1 -= var_s0_3;
            if (var_s1 <= 0) {
                goto block_49;
            }
            goto loop_42;
        }
    }
block_49:;
    if (MEM_W(0, frame.local(0xAC)) > 0) {
        temp_v0_8 = frame.call(LOOKUP_FUNC(arg0), var_s3, S32(frame.local(0x74)), MEM_W(0, frame.local(0xAC)));
        var_s3 = temp_v0_8;
        if (temp_v0_8 != 0) {
            MEM_W(0, frame.local(0xCC)) += MEM_W(0, frame.local(0xAC));
            goto block_53;
        }
        ctx->r2 = MEM_W(0, frame.local(0xCC));
        return;
    }
block_53:;
    temp_t6_2 = MEM_W(0, frame.local(0xB0)) > 0;
    if (temp_t6_2 != 0) {
        var_s1_2 = MEM_W(0, frame.local(0xB0));
        if (temp_t6_2 != 0) {
loop_55:;
            var_s0_4 = var_s1_2;
            if (U32(var_s1_2) >= 0x21U) {
                var_s0_4 = 0x20;
            }
            if (var_s0_4 > 0) {
                temp_v0_9 = frame.call(LOOKUP_FUNC(arg0), var_s3, S32(D_80099F54), var_s0_4);
                var_s3 = temp_v0_9;
                if (temp_v0_9 != 0) {
                    MEM_W(0, frame.local(0xCC)) += var_s0_4;
                    goto block_61;
                }
                ctx->r2 = MEM_W(0, frame.local(0xCC));
                return;
            }
block_61:;
            var_s1_2 -= var_s0_4;
            if (var_s1_2 <= 0) {
                goto block_62;
            }
            goto loop_55;
        }
    }
block_62:;
    if (MEM_W(0, frame.local(0xB4)) > 0) {
        temp_v0_10 = frame.call(LOOKUP_FUNC(arg0), var_s3, MEM_W(0, frame.local(0xA8)), MEM_W(0, frame.local(0xB4)));
        var_s3 = temp_v0_10;
        if (temp_v0_10 != 0) {
            MEM_W(0, frame.local(0xCC)) += MEM_W(0, frame.local(0xB4));
            goto block_66;
        }
        ctx->r2 = MEM_W(0, frame.local(0xCC));
        return;
    }
block_66:;
    temp_t6_3 = MEM_W(0, frame.local(0xB8)) > 0;
    if (temp_t6_3 != 0) {
        var_s1_3 = MEM_W(0, frame.local(0xB8));
        if (temp_t6_3 != 0) {
loop_68:;
            var_s0_5 = var_s1_3;
            if (U32(var_s1_3) >= 0x21U) {
                var_s0_5 = 0x20;
            }
            if (var_s0_5 > 0) {
                temp_v0_11 = frame.call(LOOKUP_FUNC(arg0), var_s3, S32(D_80099F54), var_s0_5);
                var_s3 = temp_v0_11;
                if (temp_v0_11 != 0) {
                    MEM_W(0, frame.local(0xCC)) += var_s0_5;
                    goto block_74;
                }
                ctx->r2 = MEM_W(0, frame.local(0xCC));
                return;
            }
block_74:;
            var_s1_3 -= var_s0_5;
            if (var_s1_3 <= 0) {
                goto block_75;
            }
            goto loop_68;
        }
    }
block_75:;
    if (MEM_W(0, frame.local(0xBC)) > 0) {
        temp_v0_12 = frame.call(LOOKUP_FUNC(arg0), var_s3, MEM_W(0, frame.local(0xA8)) + MEM_W(0, frame.local(0xB4)), MEM_W(0, frame.local(0xBC)));
        var_s3 = temp_v0_12;
        if (temp_v0_12 != 0) {
            MEM_W(0, frame.local(0xCC)) += MEM_W(0, frame.local(0xBC));
            goto block_79;
        }
        ctx->r2 = MEM_W(0, frame.local(0xCC));
        return;
    }
block_79:;
    temp_t8_3 = MEM_W(0, frame.local(0xC0)) > 0;
    if (temp_t8_3 != 0) {
        var_s1_4 = MEM_W(0, frame.local(0xC0));
        if (temp_t8_3 != 0) {
loop_81:;
            var_s0_6 = var_s1_4;
            if (U32(var_s1_4) >= 0x21U) {
                var_s0_6 = 0x20;
            }
            if (var_s0_6 > 0) {
                temp_v0_13 = frame.call(LOOKUP_FUNC(arg0), var_s3, S32(D_80099F54), var_s0_6);
                var_s3 = temp_v0_13;
                if (temp_v0_13 != 0) {
                    MEM_W(0, frame.local(0xCC)) += var_s0_6;
                    goto block_87;
                }
                ctx->r2 = MEM_W(0, frame.local(0xCC));
                return;
            }
block_87:;
            var_s1_4 -= var_s0_6;
            if (var_s1_4 <= 0) {
                goto block_88;
            }
            goto loop_81;
        }
    }
block_88:;
    temp_t7_2 = MEM_W(0, frame.local(0xC8)) > 0;
    if (MEM_W(0, frame.local(0xD0)) & 4 && temp_t7_2 != 0) {
        var_s1_5 = MEM_W(0, frame.local(0xC8));
        if (temp_t7_2 != 0) {
loop_91:;
            var_s0_7 = var_s1_5;
            if (U32(var_s1_5) >= 0x21U) {
                var_s0_7 = 0x20;
            }
            if (var_s0_7 > 0) {
                temp_v0_14 = frame.call(LOOKUP_FUNC(arg0), var_s3, S32(D_80099F30), var_s0_7);
                var_s3 = temp_v0_14;
                if (temp_v0_14 != 0) {
                    MEM_W(0, frame.local(0xCC)) += var_s0_7;
                    goto block_97;
                }
                ctx->r2 = MEM_W(0, frame.local(0xCC));
                return;
            }
block_97:;
            var_s1_5 -= var_s0_7;
            if (var_s1_5 <= 0) {
                goto block_98;
            }
            goto loop_91;
        }
    }
block_98:;
    var_a3 = var_s2_2 + 1;
    goto loop_1;
}

extern "C" void func_8007B05C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const int32_t sp2C = S32(D_800DFD40) + 0x40;
    const int32_t sp28 = MEM_W(0x40, S32(D_800DFD40));
    if (MEM_W(0x40, S32(D_800DFD40)) != 0 && MEM_W(8, MEM_W(0x40, S32(D_800DFD40))) < MEM_W(0x10, MEM_W(0x40, S32(D_800DFD40)))) {
        const int32_t temp_hi = (MEM_W(0xc, sp28) + MEM_W(8, sp28)) % MEM_W(0x10, sp28);
        const int32_t sp24 = temp_hi;
        MEM_W(0, MEM_W(0x14, sp28) + temp_hi * 4) = MEM_W(4, sp2C);
        ++MEM_W(8, sp28);
        if (MEM_W(0, MEM_W(0, sp28)) != 0) {
            const int32_t result1 = frame.call(func_800756A4, sp28);
            frame.call(func_8007565C, D_80099E58, result1);
        }
    }
}

extern "C" void func_8007B230(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    MEM_W(0, D_80099E20) &= ~(arg0 & ~0x401);
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void func_8007B5C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    MEM_W(0, D_80099E20) |= arg0;
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void func_8007B610(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    MEM_H(0x10, MEM_W(0, D_80099E60)) = 2;
    frame.call(func_8007555C, D_80099E58);
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void func_8007B74C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t temp_t7 = 0;
    int32_t var_v1 = arg0;
    if (MEM_BU(0, arg0) != 0) {
        do {
            temp_t7 = MEM_BU(1, var_v1);
            ++var_v1;
        } while (temp_t7 != 0);
    }
    ctx->r2 = var_v1 - arg0;
}

extern "C" void func_8007B774(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_a0 = 0, var_v1 = 0;
    var_a0 = arg0;
    var_v1 = MEM_BU(0, var_a0);
    if ((arg1 & 0xFF) != var_v1) {
loop_1:;
        if (var_v1 == 0) {
            ctx->r2 = 0;
            return;
        }
        var_v1 = MEM_BU(1, var_a0);
        ++var_a0;
        if ((arg1 & 0xFF) == var_v1) {
            ctx->r2 = var_a0;
            return;
        }
        goto loop_1;
    }
    ctx->r2 = var_a0;
}

extern "C" void func_8007B7C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x90);
    int32_t var_s3 = 0, temp_a0 = 0, temp_a0_2 = 0, temp_a0_3 = 0, temp_a0_4 = 0, temp_a1 = 0, temp_a1_2 = 0, temp_a1_3 = 0, temp_a2 = 0, temp_ret = 0, temp_s0 = 0, temp_t2 = 0, temp_t3 = 0, temp_t8 = 0, temp_t8_2 = 0, temp_t8_3 = 0, temp_t9 = 0, temp_t9_2 = 0, temp_t9_3 = 0, temp_v0 = 0, temp_v0_2 = 0, temp_v0_3 = 0, var_s0 = 0, var_t0 = 0, var_t1 = 0, temp_t7 = 0;
    uint32_t temp_v1 = 0;
    temp_v0 = arg1 & 0xFF;
    if (temp_v0 == 0x58) {
        var_s3 = S32(D_80099FE4);
    } else {
        var_s3 = S32(D_80099FD0);
    }
    var_s0 = 0x18;
    if (temp_v0 == 0x6F) {
        var_t1 = 8;
    } else {
        var_t0 = 0x10;
        if (temp_v0 != 0x78 && temp_v0 != 0x58) {
            var_t0 = 0xA;
        }
        var_t1 = var_t0;
    }
    temp_t8 = MEM_W(0, arg0);
    temp_t9 = MEM_W(4, arg0);
    MEM_W(0, frame.local(0x60)) = temp_t8;
    MEM_W(0, frame.local(0x40)) = temp_t8;
    MEM_W(0, frame.local(0x44)) = temp_t9;
    MEM_W(0, frame.local(0x64)) = temp_t9;
    if ((temp_v0 == 0x64 || temp_v0 == 0x69) && MEM_W(0, frame.local(0x40)) <= 0) {
        if (MEM_W(0, frame.local(0x40)) >= 0) {
        } else {
            temp_t8_2 = ~MEM_W(0, frame.local(0x60)) + (MEM_W(0, frame.local(0x64)) == 0);
            MEM_W(0, frame.local(0x64)) = -MEM_W(0, frame.local(0x64));
            MEM_W(0, frame.local(0x60)) = temp_t8_2;
        }
    }
    temp_a0 = MEM_W(0, frame.local(0x60));
    if (MEM_W(0, frame.local(0x60)) != 0 || MEM_W(0, frame.local(0x64)) != 0 || MEM_W(0x24, arg0) != 0) {
        var_s0 = 0x17;
        temp_a1 = MEM_W(0, frame.local(0x64));
        MEM_W(0, frame.local(0x4C)) = 0x17;
        MEM_W(0, frame.local(0x70)) = var_t1;
        frame.call(func_8007196C, temp_a0, temp_a1, var_t1 >> 0x1F, var_t1);
        MEM_B(0x17, S32(frame.local(0x78))) = MEM_BU(0, ctx->r3 + var_s3);
    }
    temp_a0_2 = MEM_W(0, frame.local(0x60));
    temp_a1_2 = MEM_W(0, frame.local(0x64));
    MEM_W(0, frame.local(0x70)) = var_t1;
    temp_ret = frame.call(func_800719A8, temp_a0_2, temp_a1_2, var_t1 >> 0x1F, var_t1);
    temp_v0_2 = temp_ret;
    temp_v1 = U32(ctx->r3);
    MEM_W(4, arg0) = S32(temp_v1);
    MEM_W(0, arg0) = temp_v0_2;
    if (temp_v0_2 >= 0 && (temp_v0_2 > 0 || temp_v1 != 0) && var_s0 > 0) {
        temp_t2 = MEM_W(0, arg0);
        temp_t3 = MEM_W(4, arg0);
        MEM_W(0, frame.local(0x3C)) = var_t1;
        MEM_W(0, frame.local(0x38)) = var_t1 >> 0x1F;
        MEM_W(0, frame.local(0x40)) = temp_t2;
        MEM_W(0, frame.local(0x44)) = temp_t3;
loop_24:;
        frame.call(func_8007C520, S32(frame.local(0x50)), 0, MEM_W(0, frame.local(0x40)), MEM_W(0, frame.local(0x44)), MEM_W(0, frame.local(0x38)), MEM_W(0, frame.local(0x3C)));
        temp_t9_2 = MEM_W(0, frame.local(0x54));
        temp_a0_3 = var_s0 - 1;
        MEM_W(0, arg0) = MEM_W(0, frame.local(0x50));
        MEM_W(4, arg0) = temp_t9_2;
        temp_t7 = S32(frame.local(0x78)) + temp_a0_3;
        var_s0 = temp_a0_3;
        MEM_B(0, temp_t7) = MEM_BU(0, MEM_W(0, frame.local(0x5C)) + var_s3);
        temp_t8_3 = MEM_W(0, arg0);
        temp_t9_3 = MEM_W(4, arg0);
        MEM_W(0, frame.local(0x40)) = temp_t8_3;
        MEM_W(0, frame.local(0x44)) = temp_t9_3;
        if (temp_t8_3 >= 0 && (temp_t8_3 > 0 || temp_t9_3 != 0)) {
            if (var_s0 > 0) {
                goto loop_24;
            }
        }
    }
    temp_a2 = 0x18 - var_s0;
    MEM_W(0x14, arg0) = temp_a2;
    frame.call(func_80019EC4, MEM_W(8, arg0), S32(frame.local(0x78)) + var_s0, temp_a2);
    temp_a1_3 = MEM_W(0x14, arg0);
    temp_a0_4 = MEM_W(0x24, arg0);
    if (temp_a1_3 < temp_a0_4) {
        MEM_W(0x10, arg0) = temp_a0_4 - temp_a1_3;
    }
    if (temp_a0_4 < 0 && (MEM_W(0x30, arg0) & 0x14) == 0x10) {
        temp_v0_3 = MEM_W(0x10, arg0);
        temp_s0 = MEM_W(0x28, arg0) - MEM_W(0xc, arg0) - temp_v0_3 - temp_a1_3;
        if (temp_s0 > 0) {
            MEM_W(0x10, arg0) = temp_v0_3 + temp_s0;
        }
    }
}

extern "C" void func_8007BA60(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_s1_2 = 0;
    // A static helper of func_8007BFD0: it spills into its caller's frame.
    MEM_W(0, frame.local(0x28)) = S32(ctx->r18);
    MEM_W(0, frame.local(0x24)) = S32(ctx->r19);
    MEM_W(0, frame.local(0x1C)) = S32(ctx->r20);
    int32_t var_s1 = S32(ctx->r17);
    int32_t var_s2 = int16_t(S32(ctx->r18));
    int32_t var_s3 = int16_t(S32(ctx->r19));
    int32_t var_s4 = S32(ctx->r20) & 0xFF;
    if (var_s3 <= 0) {
        var_s1 = S32(D_800A1CA0);
        var_s3 = 1;
    }
    const int32_t temp_v1 = var_s4;
    if (var_s4 == 0x66 || (temp_v1 == 0x67 || temp_v1 == 0x47) && var_s2 >= -4 && var_s2 < MEM_W(0x24, S32(ctx->r16))) {
        int32_t var_s2_2 = int16_t(var_s2 + 1);
        if (temp_v1 != 0x66) {
            int32_t var_v0 = MEM_W(0x24, S32(ctx->r16));
            if (!(MEM_W(0x30, S32(ctx->r16)) & 8) && var_s3 < var_v0) {
                MEM_W(0x24, S32(ctx->r16)) = var_s3;
                var_v0 = var_s3;
            }
            const int32_t temp_t8 = var_v0 - var_s2_2;
            MEM_W(0x24, S32(ctx->r16)) = temp_t8;
            if (temp_t8 < 0) {
                MEM_W(0x24, S32(ctx->r16)) = 0;
            }
        }
        if (var_s2_2 <= 0) {
            int32_t var_v1 = -var_s2_2;
            MEM_B(0, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16))) = 0x30;
            int32_t var_v0_2 = MEM_W(0x24, S32(ctx->r16));
            ++MEM_W(0x14, S32(ctx->r16));
            if (var_v0_2 > 0 || MEM_W(0x30, S32(ctx->r16)) & 8) {
                MEM_B(0, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16))) = 0x2E;
                var_v0_2 = MEM_W(0x24, S32(ctx->r16));
                ++MEM_W(0x14, S32(ctx->r16));
            }
            if (var_v0_2 < var_v1) {
                var_s2_2 = int16_t(var_v0_2 * -1);
                var_v1 = -var_s2_2;
            }
            const int32_t temp_t8_2 = var_v0_2 + var_s2_2;
            MEM_W(0x18, S32(ctx->r16)) = var_v1;
            MEM_W(0x24, S32(ctx->r16)) = temp_t8_2;
            if (temp_t8_2 < var_s3) {
                var_s3 = int16_t(temp_t8_2);
            }
            MEM_W(0x1c, S32(ctx->r16)) = var_s3;
            frame.call(func_80019EC4, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16)), var_s1, var_s3);
            MEM_W(0x20, S32(ctx->r16)) = MEM_W(0x24, S32(ctx->r16)) - var_s3;
        } else if (var_s3 < var_s2_2) {
            frame.call(func_80019EC4, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16)), var_s1, var_s3);
            int32_t var_v0_3 = MEM_W(0x24, S32(ctx->r16));
            MEM_W(0x14, S32(ctx->r16)) += var_s3;
            MEM_W(0x18, S32(ctx->r16)) = var_s2_2 - var_s3;
            if (var_v0_3 > 0 || MEM_W(0x30, S32(ctx->r16)) & 8) {
                MEM_B(0, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16))) = 0x2E;
                var_v0_3 = MEM_W(0x24, S32(ctx->r16));
                ++MEM_W(0x1c, S32(ctx->r16));
            }
            MEM_W(0x20, S32(ctx->r16)) = var_v0_3;
        } else {
            frame.call(func_80019EC4, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16)), var_s1, var_s2_2);
            int32_t var_v0_4 = MEM_W(0x24, S32(ctx->r16));
            MEM_W(0x14, S32(ctx->r16)) += var_s2_2;
            int32_t var_s3_2 = int16_t(var_s3 - var_s2_2);
            if (var_v0_4 > 0 || MEM_W(0x30, S32(ctx->r16)) & 8) {
                MEM_B(0, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16))) = 0x2E;
                var_v0_4 = MEM_W(0x24, S32(ctx->r16));
                ++MEM_W(0x14, S32(ctx->r16));
            }
            if (var_v0_4 < var_s3_2) {
                var_s3_2 = int16_t(var_v0_4);
            }
            frame.call(func_80019EC4, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16)), S32(var_s1 + var_s2_2 * 1), var_s3_2);
            MEM_W(0x14, S32(ctx->r16)) += var_s3_2;
            MEM_W(0x18, S32(ctx->r16)) = MEM_W(0x24, S32(ctx->r16)) - var_s3_2;
        }
    } else {
        if (temp_v1 == 0x67 || temp_v1 == 0x47) {
            int32_t var_v0_5 = MEM_W(0x24, S32(ctx->r16));
            var_s4 = 0x45;
            if (var_s3 < var_v0_5) {
                MEM_W(0x24, S32(ctx->r16)) = var_s3;
                var_v0_5 = var_s3;
            }
            const int32_t temp_t7 = var_v0_5 - 1;
            MEM_W(0x24, S32(ctx->r16)) = temp_t7;
            if (temp_t7 < 0) {
                MEM_W(0x24, S32(ctx->r16)) = 0;
            }
            if (temp_v1 == 0x67) {
                var_s4 = 0x65;
            }
        }
        MEM_B(0, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16))) = MEM_BU(0, var_s1);
        int32_t var_v0_6 = MEM_W(0x24, S32(ctx->r16));
        ++MEM_W(0x14, S32(ctx->r16));
        if (var_v0_6 > 0 || MEM_W(0x30, S32(ctx->r16)) & 8) {
            MEM_B(0, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16))) = 0x2E;
            var_v0_6 = MEM_W(0x24, S32(ctx->r16));
            ++MEM_W(0x14, S32(ctx->r16));
        }
        if (var_v0_6 > 0) {
            int32_t var_s3_3 = int16_t(var_s3 - 1);
            if (var_v0_6 < var_s3_3) {
                var_s3_3 = int16_t(var_v0_6);
            }
            frame.call(func_80019EC4, MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16)), var_s1 + 1, var_s3_3);
            MEM_W(0x14, S32(ctx->r16)) += var_s3_3;
            MEM_W(0x18, S32(ctx->r16)) = MEM_W(0x24, S32(ctx->r16)) - var_s3_3;
        }
        const int32_t temp_s1 = MEM_W(8, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16));
        const int32_t temp_s1_2 = temp_s1 + 1;
        MEM_B(-1, temp_s1_2) = var_s4;
        if (var_s2 >= 0) {
            MEM_B(1, temp_s1) = 0x2B;
            var_s1_2 = temp_s1_2 + 1;
        } else {
            MEM_B(1, temp_s1) = 0x2D;
            var_s1_2 = temp_s1_2 + 1;
            var_s2 = int16_t(var_s2 * -1);
        }
        if (var_s2 >= 0x64) {
            if (var_s2 >= 0x3E8) {
                const int32_t temp_t8_3 = var_s2 / 1000 + 0x30;
                var_s2 = int16_t(var_s2 % 1000);
                MEM_B(0, var_s1_2) = temp_t8_3;
                var_s1_2 += 1;
            }
            const int32_t temp_t8_4 = var_s2 / 100 + 0x30;
            var_s2 = int16_t(var_s2 % 100);
            MEM_B(0, var_s1_2) = temp_t8_4;
            var_s1_2 += 1;
        }
        MEM_B(0, var_s1_2) = var_s2 / 10 + 0x30;
        MEM_B(1, var_s1_2) = int8_t(int16_t(var_s2 % 10) + 0x30);
        MEM_W(0x1c, S32(ctx->r16)) = var_s1_2 + 2 - MEM_W(8, S32(ctx->r16)) - MEM_W(0x14, S32(ctx->r16));
    }
    if ((MEM_W(0x30, S32(ctx->r16)) & 0x14) == 0x10) {
        const int32_t temp_v1_2 = MEM_W(0x28, S32(ctx->r16));
        const int32_t temp_v0 = MEM_W(0xc, S32(ctx->r16)) + MEM_W(0x14, S32(ctx->r16)) + MEM_W(0x18, S32(ctx->r16)) + MEM_W(0x1c, S32(ctx->r16)) + MEM_W(0x20, S32(ctx->r16));
        if (temp_v0 < temp_v1_2) {
            MEM_W(0x10, S32(ctx->r16)) = temp_v1_2 - temp_v0;
        }
    }
}
