#include "drafts.h"

extern "C" void func_80074090(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t temp_s0 = 0, var_s1 = 0;
    temp_s0 = frame.call(__osDisableInt_recomp);
    if (arg0 == 0) {
        var_s1 = 4;
    } else {
        var_s1 = MEM_HU(0x10, arg0);
    }
    switch (var_s1) {
    case 4:
        MEM_H(0x10, MEM_W(0, D_80099E60)) = 1;
        frame.call(func_8007555C, 0);
        break;
    case 2:
    case 8:
        MEM_H(0x10, arg0) = 1U;
        frame.call(func_80074EF0, MEM_W(8, arg0), arg0);
        break;
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
}

extern "C" void func_80074250(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80019EC4, arg0, arg1, arg2);
}

extern "C" void func_800742D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x160);
    int32_t temp_at = 0, temp_at_2 = 0, temp_t3 = 0, temp_t9 = 0, temp_v0 = 0;
    MEM_H(0, frame.local(0x32)) = 0;
    if (uint16_t(arg1) == 0 || arg2 == 0) {
        ctx->r2 = 5;
        return;
    }
    if (!(MEM_W(0, arg0) & 1)) {
        ctx->r2 = 5;
        return;
    }
    if (S32(frame.call(func_800784B0, arg0)) == 2) {
        ctx->r2 = 2;
        return;
    }
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x154)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x154)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x154));
            return;
        }
    }
    MEM_W(0, frame.local(0x154)) = frame.call(wdc_pfs_find_file, arg0, uint16_t(arg1), arg2, arg3, arg4, S32(frame.local(0x15C)));
    if (MEM_W(0, frame.local(0x154)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x154));
        return;
    }
    if (MEM_W(0, frame.local(0x15C)) == -1) {
        ctx->r2 = 5;
        return;
    }
    MEM_W(0, frame.local(0x154)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + MEM_W(0, frame.local(0x15C)), S32(frame.local(0x34)));
    if (MEM_W(0, frame.local(0x154)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x154));
        return;
    }
    MEM_B(0, frame.local(0x2F)) = MEM_BU(0, frame.local(0x3B));
    MEM_B(0, frame.local(0x2E)) = MEM_BU(0, frame.local(0x3A));
    if (MEM_BU(0, frame.local(0x3A)) < MEM_BU(0x64, arg0)) {
loop_17:;
        MEM_W(0, frame.local(0x154)) = frame.call(func_800785AC, arg0, S32(frame.local(0x54)), 0, MEM_BU(0, frame.local(0x2E)));
        if (MEM_W(0, frame.local(0x154)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x154));
            return;
        }
        MEM_W(0, frame.local(0x154)) = frame.call(func_800745B0, arg0, S32(frame.local(0x54)), MEM_BU(0, frame.local(0x2F)), S32(frame.local(0x32)), MEM_BU(0, frame.local(0x2E)), S32(frame.local(0x30)), 1);
        if (MEM_W(0, frame.local(0x154)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x154));
            return;
        }
        MEM_W(0, frame.local(0x154)) = frame.call(func_800785AC, arg0, S32(frame.local(0x54)), 1, MEM_BU(0, frame.local(0x2E)));
        if (MEM_W(0, frame.local(0x154)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x154));
            return;
        }
        if (MEM_HU(0, frame.local(0x30)) == 1 || ((MEM_B(0, frame.local(0x2E)) = MEM_BU(0, frame.local(0x30)), MEM_BU(0, frame.local(0x2E))), (MEM_B(0, frame.local(0x2F)) = MEM_BU(0, frame.local(0x31)), MEM_BU(0, frame.local(0x2F))), MEM_BU(0, frame.local(0x2E)) < MEM_BU(0x64, arg0) == 0)) {
            goto block_25;
        }
        goto loop_17;
    }
block_25:;
    if (MEM_BU(0, frame.local(0x2E)) >= MEM_BU(0x64, arg0)) {
        ctx->r2 = 3;
        return;
    }
    MEM_W(0, frame.local(0x34)) = 0;
    MEM_H(0, frame.local(0x38)) = 0;
    MEM_B(0, frame.local(0x3A)) = 0;
    MEM_H(0, frame.local(0x3E)) = 0;
    MEM_W(0, frame.local(0x158)) = 0;
    do {
        MEM_B(0x44, frame.local(0) + MEM_W(0, frame.local(0x158))) = 0;
        temp_t3 = MEM_W(0, frame.local(0x158)) + 1;
        temp_at = temp_t3 < 0x10;
        MEM_W(0, frame.local(0x158)) = temp_t3;
    } while (temp_at != 0);
    MEM_W(0, frame.local(0x158)) = 0;
    do {
        MEM_B(0x40, frame.local(0) + MEM_W(0, frame.local(0x158))) = 0;
        temp_t9 = MEM_W(0, frame.local(0x158)) + 1;
        temp_at_2 = temp_t9 < 4;
        MEM_W(0, frame.local(0x158)) = temp_t9;
    } while (temp_at_2 != 0);
    MEM_B(0, frame.local(0x3C)) = 0;
    temp_v0 = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_W(0x5c, arg0) + MEM_W(0, frame.local(0x15C)), S32(frame.local(0x34)), 0);
    MEM_W(0, frame.local(0x154)) = temp_v0;
    ctx->r2 = temp_v0;
}

extern "C" void func_800745B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const Frame frame(rdram, ctx, 0x28);
    int32_t temp_t5 = 0;
    MEM_W(0, frame.local(0x1C)) = 0;
    MEM_H(0, frame.local(0x24)) = MEM_HU(0, arg1 + uint8_t(arg2) * 2);
    if (MEM_HU(0, frame.local(0x24)) != 1) {
        if (MEM_BU(0, frame.local(0x24)) > 0) {
            MEM_W(0, frame.local(0x18)) = 1;
        } else {
            MEM_W(0, frame.local(0x18)) = MEM_W(0x60, arg0);
        }
    } else if (uint8_t(arg4) > 0) {
        MEM_W(0, frame.local(0x18)) = 1;
    } else {
        MEM_W(0, frame.local(0x18)) = MEM_W(0x60, arg0);
    }
    if (MEM_BU(0, frame.local(0x25)) < MEM_W(0, frame.local(0x18)) && MEM_HU(0, frame.local(0x24)) != 1) {
        ctx->r2 = 3;
        return;
    }
    MEM_H(0, arg5) = MEM_HU(0, frame.local(0x24));
    if (arg6 == 1) {
        MEM_H(0, arg1 + uint8_t(arg2) * 2) = 3;
    }
    MEM_W(0, frame.local(0x1C)) = frame.call(func_800747F8, arg0, uint8_t(arg2), arg3, uint8_t(arg4));
    if (MEM_W(0, frame.local(0x1C)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x1C));
        return;
    }
    if (MEM_HU(0, frame.local(0x24)) == 1) {
        ctx->r2 = 0;
        return;
    }
    if (MEM_HU(0, frame.local(0x24)) >= MEM_W(0x60, arg0)) {
loop_17:;
        temp_t5 = MEM_BU(0, frame.local(0x25)) * 2;
        MEM_H(0, frame.local(0x20)) = MEM_HU(0, frame.local(0x24));
        MEM_H(0, frame.local(0x24)) = MEM_HU(0, arg1 + temp_t5);
        MEM_H(0, arg1 + MEM_BU(0, frame.local(0x21)) * 2) = 3;
        MEM_W(0, frame.local(0x1C)) = frame.call(func_800747F8, arg0, MEM_BU(0, frame.local(0x21)), arg3, uint8_t(arg4));
        if (MEM_W(0, frame.local(0x1C)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x1C));
            return;
        }
        if (MEM_BU(0, frame.local(0x24)) != uint8_t(arg4) || MEM_HU(0, frame.local(0x24)) < MEM_W(0x60, arg0)) {
            goto block_21;
        }
        goto loop_17;
    }
block_21:;
    if (MEM_HU(0, frame.local(0x24)) >= MEM_W(0x60, arg0) && MEM_BU(0, frame.local(0x24)) == uint8_t(arg4)) {
        MEM_H(0, arg1 + MEM_BU(0, frame.local(0x25)) * 2) = 3;
    }
    MEM_H(0, arg5) = MEM_HU(0, frame.local(0x24));
    ctx->r2 = 0;
}

extern "C" void func_800747F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x40);
    int32_t result1 = 0, temp_at = 0, temp_t9 = 0;
    MEM_W(0, frame.local(0x38)) = 0;
    MEM_B(0x65, arg0) = uint8_t(arg3);
    MEM_W(0, frame.local(0x38)) = frame.call(func_800788CC, arg0);
    if (MEM_W(0, frame.local(0x38)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x38));
        return;
    }
    MEM_W(0, frame.local(0x3C)) = 0;
loop_3:;
    MEM_W(0, frame.local(0x38)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), uint8_t(arg1) * 8 + MEM_W(0, frame.local(0x3C)), S32(frame.local(0x18)));
    if (MEM_W(0, frame.local(0x38)) != 0) {
        MEM_B(0x65, arg0) = 0U;
        frame.call(func_800788CC, arg0);
    } else {
        result1 = frame.call(func_80077BE0, S32(frame.local(0x18)), 0x20);
        MEM_H(0, arg2) = uint16_t(result1 + MEM_HU(0, arg2));
        temp_t9 = MEM_W(0, frame.local(0x3C)) + 1;
        temp_at = temp_t9 < 8;
        MEM_W(0, frame.local(0x3C)) = temp_t9;
        if (temp_at == 0) {
            MEM_B(0x65, arg0) = 0U;
            MEM_W(0, frame.local(0x38)) = frame.call(func_800788CC, arg0);
        } else {
            goto loop_3;
        }
    }
    ctx->r2 = MEM_W(0, frame.local(0x38));
}

extern "C" void wdc_pfs_is_plug(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x40);
    int32_t temp_t4 = 0, temp_t5 = 0, temp_t5_2 = 0;
    MEM_W(0, frame.local(0x3C)) = 0;
    MEM_B(0, frame.local(0x1F)) = 0;
    MEM_W(0, frame.local(0x18)) = 3;
    frame.call(func_800759D0);
    do {
        frame.call(func_80074A90, 0);
        MEM_W(0, frame.local(0x3C)) = frame.call(func_80075A40, 1, D_800E24E0);
        frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x38)), 1);
        MEM_W(0, frame.local(0x3C)) = frame.call(func_80075A40, 0, D_800E24E0);
        frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x38)), 1);
        frame.call(func_80074B60, S32(frame.local(0x37)), S32(frame.local(0x24)));
        MEM_W(0, frame.local(0x20)) = 0;
        if (MEM_BU(0, D_800DFE01) > 0) {
loop_2:;
            if (!(MEM_BU(0x26, frame.local(0) + MEM_W(0, frame.local(0x20)) * 4) & 4)) {
                MEM_W(0, frame.local(0x18)) -= 1;
            } else {
                temp_t5 = MEM_W(0, frame.local(0x20)) + 1;
                MEM_W(0, frame.local(0x20)) = temp_t5;
                if (temp_t5 < MEM_BU(0, D_800DFE01)) {
                    goto loop_2;
                }
            }
        }
        if (MEM_BU(0, D_800DFE01) == MEM_W(0, frame.local(0x20))) {
            MEM_W(0, frame.local(0x18)) = 0;
        }
    } while (MEM_W(0, frame.local(0x18)) > 0);
    MEM_W(0, frame.local(0x20)) = 0;
    if (MEM_BU(0, D_800DFE01) > 0) {
        do {
            temp_t4 = S32(S32(frame.local(0x24)) + MEM_W(0, frame.local(0x20)) * 4);
            if (MEM_BU(3, temp_t4) == 0 && MEM_BU(2, temp_t4) & 1) {
                MEM_B(0, frame.local(0x1F)) |= 1 << MEM_W(0, frame.local(0x20));
            }
            temp_t5_2 = MEM_W(0, frame.local(0x20)) + 1;
            MEM_W(0, frame.local(0x20)) = temp_t5_2;
        } while (temp_t5_2 < MEM_BU(0, D_800DFE01));
    }
    frame.call(func_80075A14);
    MEM_B(0, arg1) = MEM_BU(0, frame.local(0x1F));
}

extern "C" void func_80074A90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x10);
    int32_t temp_at = 0;
    const int32_t temp_a0 = arg0 & 0xFF;
    MEM_B(0, D_800DFE00) = temp_a0;
    MEM_W(0, frame.local(0xC)) = S32(D_800E24E0);
    MEM_W(0, D_800E251C) = 1;
    MEM_B(0, frame.local(0x4)) = 0xFF;
    MEM_B(0, frame.local(0x5)) = 1;
    MEM_B(0, frame.local(0x6)) = 3;
    MEM_B(0, frame.local(0x7)) = temp_a0;
    MEM_B(0, frame.local(0x8)) = 0xFF;
    MEM_B(0, frame.local(0x9)) = 0xFF;
    MEM_B(0, frame.local(0xA)) = 0xFF;
    MEM_B(0, frame.local(0xB)) = 0xFF;
    MEM_W(0, frame.local(0x0)) = 0;
    if (MEM_BU(0, D_800DFE01) > 0) {
        do {
            store_unaligned(rdram, MEM_W(0, frame.local(0xC)), 0, MEM_W(0, S32(frame.local(0x4))));
            store_unaligned(rdram, MEM_W(0, frame.local(0xC)), 4, MEM_W(4, S32(frame.local(0x4))));
            const int32_t temp_t3 = MEM_W(0, frame.local(0x0)) + 1;
            temp_at = temp_t3 < MEM_BU(0, D_800DFE01);
            MEM_W(0, frame.local(0x0)) = temp_t3;
            MEM_W(0, frame.local(0xC)) += 8;
        } while (temp_at != 0);
    }
    MEM_B(0, MEM_W(0, frame.local(0xC))) = 0xFE;
}

extern "C" void func_80074B60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    int32_t temp_at = 0;
    int32_t var_a1 = arg1;
    const int32_t temp_t7 = MEM_BU(0, D_800DFE01);
    MEM_B(0, frame.local(0x7)) = 0;
    MEM_W(0, frame.local(0x14)) = S32(D_800E24E0);
    MEM_W(0, frame.local(0x8)) = 0;
    if (temp_t7 > 0) {
        do {
            const int32_t temp_t9 = MEM_W(0, frame.local(0x14));
            MEM_W(0, S32(frame.local(0xC))) = S32(load_unaligned(rdram, temp_t9, 0));
            MEM_W(4, S32(frame.local(0xC))) = S32(load_unaligned(rdram, temp_t9, 4));
            MEM_B(3, var_a1) = uint8_t((MEM_BU(0, frame.local(0xE)) & 0xC0) >> 4);
            if (MEM_BU(3, var_a1) == 0) {
                MEM_H(0, var_a1) = int16_t((MEM_BU(0, frame.local(0x11)) << 8) | MEM_BU(0, frame.local(0x10)));
                MEM_B(2, var_a1) = MEM_BU(0, frame.local(0x12));
                MEM_B(0, frame.local(0x7)) |= 1 << MEM_W(0, frame.local(0x8));
            }
            const int32_t temp_t7_2 = MEM_W(0, frame.local(0x8)) + 1;
            temp_at = temp_t7_2 < MEM_BU(0, D_800DFE01);
            MEM_W(0, frame.local(0x14)) += 8;
            MEM_W(0, frame.local(0x8)) = temp_t7_2;
            var_a1 += 4;
        } while (temp_at != 0);
    }
    MEM_B(0, arg0) = MEM_BU(0, frame.local(0x7));
}

extern "C" void func_80074C30(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = S32(MEM_W(0, D_80099E64));
}

extern "C" void osPiReadIo_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_800767C0);
    const int32_t temp_s0 = frame.call(func_80077100, arg0, arg1);
    frame.call(func_80076804);
}

extern "C" void wdc_ai_set_buffer(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = arg0;
    if (MEM_BU(0, D_80099E40) != 0) {
        sp1C = arg0 - 0x2000;
    }
    if (!((arg0 + arg1) & 0x1FFF)) {
        MEM_B(0, D_80099E40) = 1;
    } else {
        MEM_B(0, D_80099E40) = 0;
    }
    if (S32(frame.call(func_8007A8A0, arg0, arg1)) != 0) {
        ctx->r2 = -1;
        return;
    }
    MEM_W(0, S32(0xA4500000)) = frame.call(osVirtualToPhysical_recomp, sp1C);
    MEM_W(0, S32(0xA4500004)) = arg1;
    ctx->r2 = 0;
}

extern "C" void func_80074EF0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_a2 = 0, var_a3 = 0;
    var_a2 = arg0;
    var_a3 = MEM_W(0, var_a2);
    if (var_a3 != 0) {
loop_1:;
        if (var_a3 == arg1) {
            MEM_W(0, var_a2) = MEM_W(0, arg1);
            return;
        }
        var_a2 = var_a3;
        var_a3 = MEM_W(0, var_a2);
        if (var_a3 == 0) {
        } else {
            goto loop_1;
        }
    }
}

extern "C" void func_8007565C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_t8 = MEM_W(0, arg0);
    const int32_t temp_t7 = MEM_W(4, arg1);
    int32_t var_t9 = arg0;
    if (MEM_W(4, var_t8) >= temp_t7) {
        do {
            var_t9 = var_t8;
            var_t8 = MEM_W(0, var_t8);
        } while (MEM_W(4, var_t8) >= temp_t7);
    }
    MEM_W(0, arg1) = MEM_W(0, var_t9);
    MEM_W(0, var_t9) = arg1;
    MEM_W(8, arg1) = arg0;
}

extern "C" void func_800756A4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_v0 = MEM_W(0, arg0);
    MEM_W(0, arg0) = MEM_W(0, temp_v0);
    ctx->r2 = temp_v0;
}

extern "C" void func_80075980(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_80099F00) = 1;
    frame.call(osCreateMesgQueue_recomp, D_800E2528, D_800E2520, 1);
    frame.call(osSendMesg_recomp, D_800E2528, 0, 0);
}

extern "C" void func_800759D0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0, D_80099F00) == 0) {
        frame.call(func_80075980);
    }
    frame.call(osRecvMesg_recomp, D_800E2528, S32(frame.local(0x1C)), 1);
}

extern "C" void func_80075A14(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osSendMesg_recomp, D_800E2528, 0, 0);
}

extern "C" void func_80075A40(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (S32(frame.call(func_8007B1F0)) != 0) {
        ctx->r2 = -1;
        return;
    }
    if (arg0 == 1) {
        frame.call(osWritebackDCache_recomp, arg1, 0x40);
    }
    MEM_W(0, S32(0xA4800000)) = frame.call(osVirtualToPhysical_recomp, arg1);
    if (arg0 == 0) {
        MEM_W(0, S32(0xA4800004)) = 0x1FC007C0;
    } else {
        MEM_W(0, S32(0xA4800010)) = 0x1FC007C0;
    }
    if (arg0 == 0) {
        frame.call(osInvalDCache_recomp, arg1, 0x40);
    }
    ctx->r2 = 0;
}

extern "C" void osGetTime_recomp(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    const int32_t temp_s0 = frame.call(__osDisableInt_recomp);
    const int32_t sp34 = frame.call(wdc_get_count);
    const int32_t sp30 = sp34 - MEM_W(0, D_800E2568);
    const uint32_t sp2C = U32(MEM_W(0, D_800E2564));
    const int32_t sp28 = MEM_W(0, D_800E2560);
    frame.call(__osRestoreInt_recomp, temp_s0);
    ctx->r3 = S32(sp30 + sp2C);
    ctx->r2 = S32((sp30 + sp2C < sp2C) + sp28);
}

extern "C" void osSetTimer_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const int32_t arg7 = MEM_W(0x1c, ctx->r29);
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0, arg0) = 0;
    MEM_W(4, arg0) = 0;
    MEM_W(0xc, arg0) = arg5;
    MEM_W(8, arg0) = arg4;
    if (arg2 != 0 || arg3 != 0) {
        MEM_W(0x10, arg0) = arg2;
        MEM_W(0x14, arg0) = arg3;
    } else {
        MEM_W(0x10, arg0) = arg4;
        MEM_W(0x14, arg0) = arg5;
    }
    MEM_W(0x18, arg0) = arg6;
    MEM_W(0x1c, arg0) = arg7;
    const int32_t temp_ret = frame.call(func_80076058, arg0);
    const uint32_t temp_v1 = U32(ctx->r3);
    const int32_t sp18 = temp_ret;
    const uint32_t sp1C = temp_v1;
    if (MEM_W(0, MEM_W(0, D_80099F10)) == arg0) {
        frame.call(osSetTime_recomp, sp18, S32(sp1C));
    }
}

extern "C" void osJamMesg_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x28);
    int32_t result1 = 0, temp_s0 = 0, temp_t7 = 0;
    temp_s0 = frame.call(__osDisableInt_recomp);
    if (MEM_W(8, arg0) >= MEM_W(0x10, arg0)) {
loop_1:;
        if (arg2 == 1) {
            MEM_H(0x10, MEM_W(0, D_80099E60)) = 8;
            frame.call(func_8007555C, arg0 + 4);
            if (MEM_W(8, arg0) < MEM_W(0x10, arg0)) {
                goto block_5;
            }
            goto loop_1;
        }
        frame.call(__osRestoreInt_recomp, temp_s0);
        ctx->r2 = -1;
        return;
    }
block_5:;
    temp_t7 = MEM_W(0x10, arg0);
    MEM_W(0xc, arg0) = (MEM_W(0xc, arg0) + temp_t7 - 1) % temp_t7;
    MEM_W(0, MEM_W(0x14, arg0) + MEM_W(0xc, arg0) * 4) = arg1;
    ++MEM_W(8, arg0);
    if (MEM_W(0, MEM_W(0, arg0)) != 0) {
        result1 = frame.call(func_800756A4, arg0);
        frame.call(osStartThread_recomp, result1);
    }
    frame.call(__osRestoreInt_recomp, temp_s0);
    ctx->r2 = 0;
}

extern "C" void func_80075DB0(uint8_t* rdram, recomp_context* ctx) {
    if (MEM_W(0, D_80099DE0) == 0) {
        ctx->r2 = 0;
        return;
    }
    ctx->r2 = S32(MEM_W(0, D_80099DE8));
}

extern "C" void func_80075DE0(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_800E2560) = 0;
    MEM_W(0, D_800E2564) = 0;
    const int32_t temp_t8 = MEM_W(0, D_80099F10);
    MEM_W(0, D_800E2568) = 0;
    MEM_W(0, D_800E256C) = 0;
    MEM_W(4, temp_t8) = temp_t8;
    MEM_W(0, MEM_W(0, D_80099F10)) = MEM_W(4, MEM_W(0, D_80099F10));
    const int32_t temp_t1 = MEM_W(0, D_80099F10);
    MEM_W(0x10, temp_t1) = 0;
    MEM_W(0x14, temp_t1) = 0;
    const int32_t temp_t4 = MEM_W(0, D_80099F10);
    const int32_t temp_t7 = MEM_W(0x14, temp_t4);
    MEM_W(8, temp_t4) = MEM_W(0x10, temp_t4);
    MEM_W(0xc, temp_t4) = temp_t7;
    MEM_W(0x18, MEM_W(0, D_80099F10)) = 0;
    MEM_W(0x1c, MEM_W(0, D_80099F10)) = 0;
}

extern "C" void func_80075E6C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    int32_t sp24 = 0, sp20 = 0, sp18 = 0, temp_t6_2 = 0, temp_t9 = 0;
    uint32_t sp1C = 0, temp_t0 = 0, temp_t3 = 0, temp_t6 = 0, temp_t8 = 0, temp_t9_2 = 0;
    if (MEM_W(0, MEM_W(0, D_80099F10)) != MEM_W(0, D_80099F10)) {
loop_1:;
        temp_t9 = MEM_W(0, MEM_W(0, D_80099F10));
        sp24 = temp_t9;
        if (temp_t9 == MEM_W(0, D_80099F10)) {
            frame.call(func_8007B220, 0);
            MEM_W(0, D_800E2570) = 0;
            return;
        }
        sp20 = frame.call(wdc_get_count);
        sp1C = sp20 - MEM_W(0, D_800E2570);
        MEM_W(0, D_800E2570) = sp20;
        temp_t6 = U32(MEM_W(0x10, sp24));
        if (temp_t6 >= 0U && (temp_t6 > 0U || sp1C < U32(MEM_W(0x14, sp24)))) {
            sp18 = sp24 + 0x10;
            temp_t3 = U32(MEM_W(0x14, sp24));
            temp_t0 = U32(MEM_W(0x10, sp24)) - 0 - (temp_t3 < sp1C);
            MEM_W(0x14, sp24) = temp_t3 - sp1C;
            MEM_W(0x10, sp24) = temp_t0;
            frame.call(osSetTime_recomp, S32(U32(MEM_W(0x10, sp24))), S32(U32(MEM_W(0x14, sp24))));
            return;
        }
        MEM_W(0, MEM_W(4, sp24)) = MEM_W(0, sp24);
        MEM_W(4, MEM_W(0, sp24)) = MEM_W(4, sp24);
        MEM_W(0, sp24) = 0;
        MEM_W(4, sp24) = 0;
        temp_t6_2 = MEM_W(0x18, sp24);
        if (temp_t6_2 != 0) {
            frame.call(osSendMesg_recomp, temp_t6_2, MEM_W(0x1c, sp24), 0);
        }
        temp_t8 = U32(MEM_W(8, sp24));
        temp_t9_2 = U32(MEM_W(0xc, sp24));
        if (temp_t8 != 0 || temp_t9_2 != 0) {
            MEM_W(0x10, sp24) = temp_t8;
            MEM_W(0x14, sp24) = temp_t9_2;
            frame.call(func_80076058, sp24);
        }
        goto loop_1;
    }
}

extern "C" void osSetTime_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t sp1C = frame.call(__osDisableInt_recomp);
    MEM_W(0, D_800E2570) = frame.call(wdc_get_count);
    const uint32_t temp_t3 = MEM_W(0, D_800E2570) + arg1;
    const int32_t sp20 = (temp_t3 < U32(arg1)) + arg0;
    const uint32_t sp24 = temp_t3;
    frame.call(func_8007B220, S32(temp_t3));
    frame.call(__osRestoreInt_recomp, sp1C);
}

extern "C" void func_80076058(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t temp_t0_3 = 0, temp_v0 = 0, temp_t6 = 0, temp_t8_2 = 0, temp_t2_2 = 0, temp_t3 = 0, temp_t7 = 0, temp_t8 = 0;
    uint32_t temp_t0 = 0, temp_t0_2 = 0, temp_t1 = 0, temp_t1_2 = 0, temp_t2 = 0, temp_t5 = 0, temp_t5_2 = 0, temp_t6_2 = 0, temp_t7_2 = 0;
    temp_v0 = frame.call(__osDisableInt_recomp);
    temp_t6 = MEM_W(0, D_80099F10);
    MEM_W(0, frame.local(0x24)) = temp_v0;
    temp_t7 = MEM_W(0, temp_t6);
    MEM_W(0, frame.local(0x34)) = temp_t7;
    temp_t1 = U32(MEM_W(0x14, arg0));
    temp_t0 = U32(MEM_W(0x10, arg0));
    MEM_W(0, frame.local(0x2C)) = temp_t1;
    MEM_W(0, frame.local(0x28)) = temp_t0;
    if (temp_t7 != temp_t6) {
        temp_t2 = U32(MEM_W(0x10, temp_t7));
        if (temp_t0 >= temp_t2 && (temp_t2 < temp_t0 || U32(MEM_W(0x14, temp_t7)) < temp_t1)) {
loop_4:;
            temp_t8 = MEM_W(0, frame.local(0x34));
            MEM_W(0, frame.local(0x20)) = S32(frame.local(0x28));
            temp_t5 = U32(MEM_W(4, S32(frame.local(0x28))));
            temp_t7_2 = U32(MEM_W(0x14, temp_t8));
            temp_t0_2 = U32(MEM_W(0, S32(frame.local(0x28)))) - MEM_W(0x10, temp_t8) - (temp_t5 < temp_t7_2);
            MEM_W(4, S32(frame.local(0x28))) = temp_t5 - temp_t7_2;
            MEM_W(0, S32(frame.local(0x28))) = temp_t0_2;
            temp_t8_2 = MEM_W(0, D_80099F10);
            temp_t3 = MEM_W(0, MEM_W(0, frame.local(0x34)));
            MEM_W(0, frame.local(0x34)) = temp_t3;
            if (temp_t3 != temp_t8_2) {
                temp_t6_2 = U32(MEM_W(0x10, temp_t3));
                if (temp_t6_2 < U32(MEM_W(0, frame.local(0x28))) || U32(MEM_W(0, frame.local(0x28))) >= temp_t6_2 && U32(MEM_W(0x14, temp_t3)) < U32(MEM_W(0, frame.local(0x2C)))) {
                    goto loop_4;
                }
            }
        }
    }
    temp_t1_2 = U32(MEM_W(0, frame.local(0x2C)));
    MEM_W(0x10, arg0) = U32(MEM_W(0, frame.local(0x28)));
    MEM_W(0x14, arg0) = temp_t1_2;
    temp_t2_2 = MEM_W(0, frame.local(0x34));
    if (temp_t2_2 != MEM_W(0, D_80099F10)) {
        MEM_W(0, frame.local(0x1C)) = temp_t2_2 + 0x10;
        temp_t5_2 = U32(MEM_W(0x14, temp_t2_2));
        temp_t0_3 = MEM_W(0x10, temp_t2_2) - U32(MEM_W(0, frame.local(0x28))) - (temp_t5_2 < U32(MEM_W(0, frame.local(0x2C))));
        MEM_W(0x14, temp_t2_2) = temp_t5_2 - U32(MEM_W(0, frame.local(0x2C)));
        MEM_W(0x10, temp_t2_2) = temp_t0_3;
    }
    MEM_W(0, arg0) = MEM_W(0, frame.local(0x34));
    MEM_W(4, arg0) = MEM_W(4, MEM_W(0, frame.local(0x34)));
    MEM_W(0, MEM_W(4, MEM_W(0, frame.local(0x34)))) = arg0;
    MEM_W(4, MEM_W(0, frame.local(0x34))) = arg0;
    frame.call(__osRestoreInt_recomp, MEM_W(0, frame.local(0x24)));
    ctx->r2 = MEM_W(0, frame.local(0x28));
    ctx->r3 = MEM_W(0, frame.local(0x2C));
}

extern "C" void osGetThreadPri_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_a0 = arg0;
    if (var_a0 == 0) {
        var_a0 = MEM_W(0, D_80099E60);
    }
    ctx->r2 = MEM_W(4, var_a0);
}

extern "C" void func_80076200(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = S32(MEM_W(0, D_80099EF0));
}

extern "C" void func_80076770(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_80099F20) = 1;
    frame.call(osCreateMesgQueue_recomp, D_800E2688, D_800E2680, 1);
    frame.call(osSendMesg_recomp, D_800E2688, 0, 0);
}

extern "C" void func_800767C0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0, D_80099F20) == 0) {
        frame.call(func_80076770);
    }
    frame.call(osRecvMesg_recomp, D_800E2688, S32(frame.local(0x1C)), 1);
}

extern "C" void func_80076804(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osSendMesg_recomp, D_800E2688, 0, 0);
}

extern "C" void func_80076FF0(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void func_80077000(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (S32(frame.call(func_8007B1F0)) != 0) {
        ctx->r2 = -1;
        return;
    }
    MEM_W(0, arg1) = MEM_W(0, arg0 | 0xA0000000);
    ctx->r2 = 0;
}

extern "C" void func_80077050(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    if (S32(frame.call(func_8007B1F0)) != 0) {
        ctx->r2 = -1;
        return;
    }
    MEM_W(0, arg0 | 0xA0000000) = arg1;
    ctx->r2 = 0;
}

extern "C" void func_80077200(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    const float temp_f2 = load_float(rdram, arg0);
    const float temp_f14 = load_float(rdram, arg1);
    const float temp_f0 = load_float(rdram, arg2);
    const float result1 = frame.call_float(func_80070720, temp_f0 * temp_f0 + (temp_f2 * temp_f2 + temp_f14 * temp_f14));
    const float temp_f2_2 = 1.0f / result1;
    store_float(rdram, arg0, 0, load_float(rdram, arg0) * temp_f2_2);
    store_float(rdram, arg1, 0, load_float(rdram, arg1) * temp_f2_2);
    store_float(rdram, arg2, 0, load_float(rdram, arg2) * temp_f2_2);
}

extern "C" void func_80077290(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t var_v0 = arg1;
    int32_t var_v1 = arg1 + 0x20;
    int32_t var_a2 = 0;
    int32_t var_a3 = arg0;
    do {
        int32_t var_t0 = var_a3;
        int32_t var_a0 = 1;
        float var_f18 = load_float(rdram, var_t0);
        float var_f16 = load_float(rdram, var_t0, 4) * 65536.0f;
        if (1 != 2) {
            do {
                ++var_a0;
                var_v0 += 4;
                var_v1 += 4;
                var_t0 += 8;
                const int32_t temp_f12 = TRUNC_W_S(var_f16);
                const int32_t temp_f14 = TRUNC_W_S(var_f18 * 65536.0f);
                MEM_W(-4, var_v0) = (temp_f14 & 0xFFFF0000) | ((temp_f12 >> 0x10) & 0xFFFF);
                MEM_W(-4, var_v1) = ((temp_f14 << 0x10) & 0xFFFF0000) | (temp_f12 & 0xFFFF);
                var_f18 = load_float(rdram, var_t0);
                var_f16 = load_float(rdram, var_t0, 4) * 65536.0f;
            } while (var_a0 != 2);
        }
        var_v0 += 4;
        var_v1 += 4;
        const int32_t temp_f12_2 = TRUNC_W_S(var_f16);
        const int32_t temp_f14_2 = TRUNC_W_S(var_f18 * 65536.0f);
        MEM_W(-4, var_v0) = (temp_f14_2 & 0xFFFF0000) | ((temp_f12_2 >> 0x10) & 0xFFFF);
        MEM_W(-4, var_v1) = ((temp_f14_2 << 0x10) & 0xFFFF0000) | (temp_f12_2 & 0xFFFF);
        ++var_a2;
        var_a3 += 0x10;
    } while (var_a2 != 4);
}

extern "C" void func_80077390(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t var_v1 = arg0;
    int32_t var_v0 = 0;
    do {
        if (var_v0 == 0) {
            store_float(rdram, var_v1, 0, 1.0f);
        } else {
            store_float(rdram, var_v1, 0, 0.0f);
        }
        if (var_v0 == 1) {
            store_float(rdram, var_v1, 4, 1.0f);
        } else {
            store_float(rdram, var_v1, 4, 0.0f);
        }
        if (var_v0 == 2) {
            store_float(rdram, var_v1, 8, 1.0f);
        } else {
            store_float(rdram, var_v1, 8, 0.0f);
        }
        if (var_v0 == 3) {
            store_float(rdram, var_v1, 0xc, 1.0f);
        } else {
            store_float(rdram, var_v1, 0xc, 0.0f);
        }
        ++var_v0;
        var_v1 += 0x10;
    } while (var_v0 != 4);
}

extern "C" void func_80077418(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x58);
    frame.call(func_80077390, S32(frame.local(0x18)));
    frame.call(func_80077290, S32(frame.local(0x18)), arg0);
}

extern "C" void func_80077510(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t temp_v0_11 = 0, temp_v0_3 = 0, temp_v1 = 0, temp_v1_5 = 0, temp_a3 = 0, temp_t0 = 0, temp_t0_2 = 0, temp_t0_3 = 0, temp_t0_4 = 0, temp_t1 = 0, temp_t1_2 = 0, temp_t1_3 = 0, temp_t1_4 = 0, temp_t2 = 0, temp_t2_2 = 0, temp_t3 = 0, temp_t3_2 = 0, temp_t4 = 0, temp_t4_2 = 0, temp_t5 = 0, temp_t5_2 = 0, temp_v0 = 0, temp_v0_13 = 0, temp_v0_14 = 0, temp_v0_15 = 0, temp_v0_5 = 0, temp_v0_6 = 0, temp_v0_7 = 0, temp_v0_9 = 0, temp_v1_2 = 0, temp_v1_3 = 0, temp_v1_4 = 0, temp_v1_6 = 0, temp_v1_7 = 0, temp_v1_8 = 0, var_a0 = 0, var_a0_2 = 0, var_a1 = 0, var_a1_2 = 0, var_a2 = 0, var_a0_3 = 0, temp_v0_10 = 0, temp_v0_12 = 0, temp_v0_16 = 0, temp_v0_2 = 0, temp_v0_4 = 0, temp_v0_8 = 0, var_a1_3 = 0;
    var_a0 = arg0;
    var_a1 = arg1;
    var_a2 = arg2;
    temp_a3 = var_a1;
    if (var_a2 != 0 && var_a0 != var_a1) {
        if (var_a1 >= var_a0 && var_a1 < var_a0 + var_a2) {
            var_a0_2 = var_a0 + var_a2;
            var_a1_2 = var_a1 + var_a2;
            if (var_a2 >= 0x10) {
                temp_v0 = var_a0_2 & 3;
                if (temp_v0 == (var_a1_2 & 3)) {
                    switch (temp_v0) {
                    case 0:
                        break;
                    default:
                        temp_v0_2 = MEM_B(-1, var_a0_2);
                        var_a0_2 -= 1;
                        var_a1_2 -= 1;
                        var_a2 -= 1;
                        MEM_B(0, var_a1_2) = temp_v0_2;
                        break;
                    case 2:
                        temp_v0_3 = MEM_H(-2, var_a0_2);
                        var_a0_2 -= 2;
                        var_a1_2 -= 2;
                        var_a2 -= 2;
                        MEM_H(0, var_a1_2) = temp_v0_3;
                        break;
                    case 3:
                        temp_v0_4 = MEM_B(-1, var_a0_2);
                        temp_v1 = MEM_H(-3, var_a0_2);
                        var_a0_2 -= 3;
                        var_a1_2 -= 3;
                        var_a2 -= 3;
                        MEM_B(2, var_a1_2) = temp_v0_4;
                        MEM_H(0, var_a1_2) = temp_v1;
                        break;
                    }
loop_35:;
                    if (var_a2 >= 0x20) {
                        temp_v0_5 = MEM_W(-4, var_a0_2);
                        temp_v1_2 = MEM_W(-8, var_a0_2);
                        temp_t0 = MEM_W(-0xc, var_a0_2);
                        temp_t1 = MEM_W(-0x10, var_a0_2);
                        temp_t2 = MEM_W(-0x14, var_a0_2);
                        temp_t3 = MEM_W(-0x18, var_a0_2);
                        temp_t4 = MEM_W(-0x1c, var_a0_2);
                        temp_t5 = MEM_W(-0x20, var_a0_2);
                        var_a0_2 -= 0x20;
                        var_a1_2 -= 0x20;
                        var_a2 -= 0x20;
                        MEM_W(0x1c, var_a1_2) = temp_v0_5;
                        MEM_W(0x18, var_a1_2) = temp_v1_2;
                        MEM_W(0x14, var_a1_2) = temp_t0;
                        MEM_W(0x10, var_a1_2) = temp_t1;
                        MEM_W(0xc, var_a1_2) = temp_t2;
                        MEM_W(8, var_a1_2) = temp_t3;
                        MEM_W(4, var_a1_2) = temp_t4;
                        MEM_W(0, var_a1_2) = temp_t5;
                        goto loop_35;
                    }
loop_37:;
                    if (var_a2 >= 0x10) {
                        temp_v0_6 = MEM_W(-4, var_a0_2);
                        temp_v1_3 = MEM_W(-8, var_a0_2);
                        temp_t0_2 = MEM_W(-0xc, var_a0_2);
                        temp_t1_2 = MEM_W(-0x10, var_a0_2);
                        var_a0_2 -= 0x10;
                        var_a1_2 -= 0x10;
                        var_a2 -= 0x10;
                        MEM_W(0xc, var_a1_2) = temp_v0_6;
                        MEM_W(8, var_a1_2) = temp_v1_3;
                        MEM_W(4, var_a1_2) = temp_t0_2;
                        MEM_W(0, var_a1_2) = temp_t1_2;
                        goto loop_37;
                    }
loop_39:;
                    if (var_a2 >= 4) {
                        temp_v0_7 = MEM_W(-4, var_a0_2);
                        var_a0_2 -= 4;
                        var_a1_2 -= 4;
                        var_a2 -= 4;
                        MEM_W(0, var_a1_2) = temp_v0_7;
                        goto loop_39;
                    }
                }
            }
            if (var_a2 != 0) {
                var_a0_3 = var_a0_2 - 1;
                var_a1_3 = var_a1_2 - 1;
                temp_v1_4 = var_a0_3 - var_a2;
                do {
                    temp_v0_8 = MEM_B(0, var_a0_3);
                    var_a0_3 -= 1;
                    var_a1_3 -= 1;
                    MEM_B(1, var_a1_3) = temp_v0_8;
                } while (var_a0_3 != temp_v1_4);
            }
        } else {
            if (var_a2 >= 0x10) {
                temp_v0_9 = var_a0 & 3;
                if (temp_v0_9 == (var_a1 & 3)) {
                    switch (temp_v0_9) {
                    case 0:
                        break;
                    default:
                        temp_v0_10 = MEM_B(0, var_a0);
                        ++var_a0;
                        ++var_a1;
                        var_a2 -= 1;
                        MEM_B(-1, var_a1) = temp_v0_10;
                        break;
                    case 2:
                        temp_v0_11 = int16_t(MEM_HU(0, var_a0));
                        var_a0 += 2;
                        var_a1 += 2;
                        var_a2 -= 2;
                        MEM_H(-2, var_a1) = temp_v0_11;
                        break;
                    case 1:
                        temp_v0_12 = MEM_B(0, var_a0);
                        temp_v1_5 = MEM_H(1, var_a0);
                        var_a0 += 3;
                        var_a1 += 3;
                        var_a2 -= 3;
                        MEM_B(-3, var_a1) = temp_v0_12;
                        MEM_H(-2, var_a1) = temp_v1_5;
                        break;
                    }
loop_17:;
                    if (var_a2 >= 0x20) {
                        temp_v0_13 = MEM_W(0, var_a0);
                        temp_v1_6 = MEM_W(4, var_a0);
                        temp_t0_3 = MEM_W(8, var_a0);
                        temp_t1_3 = MEM_W(0xc, var_a0);
                        temp_t2_2 = MEM_W(0x10, var_a0);
                        temp_t3_2 = MEM_W(0x14, var_a0);
                        temp_t4_2 = MEM_W(0x18, var_a0);
                        temp_t5_2 = MEM_W(0x1c, var_a0);
                        var_a0 += 0x20;
                        var_a1 += 0x20;
                        var_a2 -= 0x20;
                        MEM_W(-0x20, var_a1) = temp_v0_13;
                        MEM_W(-0x1c, var_a1) = temp_v1_6;
                        MEM_W(-0x18, var_a1) = temp_t0_3;
                        MEM_W(-0x14, var_a1) = temp_t1_3;
                        MEM_W(-0x10, var_a1) = temp_t2_2;
                        MEM_W(-0xc, var_a1) = temp_t3_2;
                        MEM_W(-8, var_a1) = temp_t4_2;
                        MEM_W(-4, var_a1) = temp_t5_2;
                        goto loop_17;
                    }
loop_19:;
                    if (var_a2 >= 0x10) {
                        temp_v0_14 = MEM_W(0, var_a0);
                        temp_v1_7 = MEM_W(4, var_a0);
                        temp_t0_4 = MEM_W(8, var_a0);
                        temp_t1_4 = MEM_W(0xc, var_a0);
                        var_a0 += 0x10;
                        var_a1 += 0x10;
                        var_a2 -= 0x10;
                        MEM_W(-0x10, var_a1) = temp_v0_14;
                        MEM_W(-0xc, var_a1) = temp_v1_7;
                        MEM_W(-8, var_a1) = temp_t0_4;
                        MEM_W(-4, var_a1) = temp_t1_4;
                        goto loop_19;
                    }
loop_21:;
                    if (var_a2 >= 4) {
                        temp_v0_15 = MEM_W(0, var_a0);
                        var_a0 += 4;
                        var_a1 += 4;
                        var_a2 -= 4;
                        MEM_W(-4, var_a1) = temp_v0_15;
                        goto loop_21;
                    }
                }
            }
            if (var_a2 != 0) {
                temp_v1_8 = var_a0 + var_a2;
                do {
                    temp_v0_16 = MEM_B(0, var_a0);
                    ++var_a0;
                    ++var_a1;
                    MEM_B(-1, var_a1) = temp_v0_16;
                } while (var_a0 != temp_v1_8);
            }
        }
    }
}

extern "C" void osVirtualToPhysical_recomp(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (U32(arg0) >= 0x80000000U && U32(arg0) < 0xA0000000U) {
        ctx->r2 = arg0 & 0x1FFFFFFF;
        return;
    }
    if (U32(arg0) >= 0xA0000000U && U32(arg0) < 0xC0000000U) {
        ctx->r2 = arg0 & 0x1FFFFFFF;
        return;
    }
    ctx->r2 = frame.call(func_8007B660, arg0);
}

extern "C" void func_800778E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x18);
    if (S32(frame.call(func_80077970)) != 0) {
        ctx->r2 = -1;
        return;
    }
    MEM_W(0, S32(0xA4040000)) = arg1;
    MEM_W(0, S32(0xA4040004)) = frame.call(osVirtualToPhysical_recomp, arg2);
    if (arg0 == 0) {
        MEM_W(0, S32(0xA404000C)) = arg3 - 1;
    } else {
        MEM_W(0, S32(0xA4040008)) = arg3 - 1;
    }
    ctx->r2 = 0;
}

extern "C" void wdc_pak_status(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x28);
    MEM_W(0, frame.local(0x24)) = 0;
    frame.call(func_80077A84, arg1);
    MEM_W(0, frame.local(0x24)) = frame.call(func_80075A40, 1, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x20)), 1);
    MEM_W(0, frame.local(0x24)) = frame.call(func_80075A40, 0, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, S32(frame.local(0x20)), 1);
    frame.call(func_80077B44, arg1, S32(frame.local(0x1C)));
    if (MEM_BU(0, frame.local(0x1E)) & 1 && MEM_BU(0, frame.local(0x1E)) & 2) {
        ctx->r2 = 2;
        return;
    }
    if (MEM_BU(0, frame.local(0x1F)) != 0 || !(MEM_BU(0, frame.local(0x1E)) & 1)) {
        ctx->r2 = 1;
        return;
    }
    if (MEM_BU(0, frame.local(0x1E)) & 4) {
        ctx->r2 = 4;
        return;
    }
    ctx->r2 = MEM_W(0, frame.local(0x24));
}

extern "C" void func_80077A84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x10);
    int32_t temp_at = 0;
    MEM_B(0, D_800DFE00) = 0;
    MEM_W(0, D_800E251C) = 1;
    MEM_W(0, frame.local(0xC)) = S32(D_800E24E0);
    MEM_B(0, frame.local(0x4)) = 1;
    MEM_B(0, frame.local(0x5)) = 3;
    MEM_B(0, frame.local(0x6)) = 0;
    MEM_B(0, frame.local(0x7)) = 0xFF;
    MEM_B(0, frame.local(0x8)) = 0xFF;
    MEM_B(0, frame.local(0x9)) = 0xFF;
    MEM_W(0, frame.local(0x0)) = 0;
    if (arg0 > 0) {
        do {
            MEM_B(0, MEM_W(0, frame.local(0xC))) = 0;
            const int32_t temp_t7 = MEM_W(0, frame.local(0x0)) + 1;
            temp_at = temp_t7 < arg0;
            MEM_W(0, frame.local(0x0)) = temp_t7;
            ++MEM_W(0, frame.local(0xC));
        } while (temp_at != 0);
    }
    store_unaligned(rdram, MEM_W(0, frame.local(0xC)), 0, MEM_W(0, S32(frame.local(0x4))));
    MEM_B(4, MEM_W(0, frame.local(0xC))) = MEM_BU(4, S32(frame.local(0x4)));
    MEM_B(5, MEM_W(0, frame.local(0xC))) = MEM_BU(5, S32(frame.local(0x4)));
    const int32_t temp_t3 = MEM_W(0, frame.local(0xC)) + 6;
    MEM_W(0, frame.local(0xC)) = temp_t3;
    MEM_B(0, temp_t3) = 0xFE;
}

extern "C" void func_80077B44(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x10);
    int32_t temp_at = 0;
    MEM_W(0, frame.local(0xC)) = S32(D_800E24E0);
    MEM_W(0, frame.local(0x0)) = 0;
    if (arg0 > 0) {
        do {
            const int32_t temp_t0 = MEM_W(0, frame.local(0x0)) + 1;
            temp_at = temp_t0 < arg0;
            const int32_t temp_t8 = MEM_W(0, frame.local(0xC)) + 1;
            MEM_W(0, frame.local(0x0)) = temp_t0;
            MEM_W(0, frame.local(0xC)) = temp_t8;
        } while (temp_at != 0);
    }
    const int32_t temp_t2 = MEM_W(0, frame.local(0xC));
    MEM_W(0, S32(frame.local(0x4))) = S32(load_unaligned(rdram, temp_t2, 0));
    MEM_B(4, S32(frame.local(0x4))) = MEM_BU(4, temp_t2);
    MEM_B(5, S32(frame.local(0x4))) = MEM_BU(5, temp_t2);
    MEM_B(3, arg1) = uint8_t((MEM_BU(0, frame.local(0x5)) & 0xC0) >> 4);
    if (MEM_BU(3, arg1) == 0) {
        MEM_H(0, arg1) = int16_t((MEM_BU(0, frame.local(0x8)) << 8) | MEM_BU(0, frame.local(0x7)));
        MEM_B(2, arg1) = MEM_BU(0, frame.local(0x9));
    }
}

extern "C" void func_80077BE0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x10);
    int32_t temp_at = 0;
    MEM_W(0, frame.local(0x8)) = 0;
    MEM_W(0, frame.local(0x4)) = arg0;
    MEM_W(0, frame.local(0xC)) = 0;
    if (arg1 > 0) {
        do {
            const int32_t temp_t4 = MEM_W(0, frame.local(0xC)) + 1;
            MEM_W(0, frame.local(0x8)) += MEM_BU(0, MEM_W(0, frame.local(0x4)));
            temp_at = temp_t4 < arg1;
            MEM_W(0, frame.local(0xC)) = temp_t4;
            ++MEM_W(0, frame.local(0x4));
            MEM_W(0, frame.local(0x8)) &= 0xFFFF;
        } while (temp_at != 0);
    }
    ctx->r2 = MEM_HU(0, frame.local(0xA));
}

extern "C" void func_80077C3C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t temp_at = 0;
    uint16_t sp6 = 0;
    MEM_H(0, arg2) = 0U;
    MEM_H(0, arg1) = MEM_HU(0, arg2);
    uint32_t sp0 = 0;
    do {
        const int32_t temp_t9 = MEM_HU(0, S32(arg0 + sp0));
        sp6 = temp_t9;
        MEM_H(0, arg1) += temp_t9;
        MEM_H(0, arg2) += ~sp6;
        const uint32_t temp_t7 = sp0 + 2;
        temp_at = temp_t7 < 0x1CU;
        sp0 = temp_t7;
    } while (temp_at != 0);
}

extern "C" void func_80077CA4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x78);
    int32_t temp_at = 0, temp_at_2 = 0, temp_at_3 = 0, temp_at_4 = 0, temp_t3 = 0, temp_t4 = 0, temp_t5 = 0, temp_t5_2 = 0, temp_t0 = 0;
    MEM_W(0, frame.local(0x74)) = 0;
    MEM_B(0, frame.local(0x33)) = 0;
    if (MEM_BU(0x65, arg0) != 0) {
        MEM_B(0x65, arg0) = 0U;
        MEM_W(0, frame.local(0x74)) = frame.call(func_800788CC, arg0);
        if (MEM_W(0, frame.local(0x74)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x74));
            return;
        }
    }
    MEM_W(0, arg2) = -1;
    MEM_W(4, arg2) = frame.call(wdc_get_count);
    MEM_W(8, arg2) = MEM_W(8, arg1);
    MEM_W(0xc, arg2) = MEM_W(0xc, arg1);
    MEM_W(0x10, arg2) = MEM_W(0x10, arg1);
    MEM_W(0x14, arg2) = MEM_W(0x14, arg1);
    MEM_W(0, frame.local(0x28)) = 0;
loop_4:;
    MEM_B(0x65, arg0) = uint8_t(MEM_W(0, frame.local(0x28)));
    MEM_W(0, frame.local(0x74)) = frame.call(func_800788CC, arg0);
    if (MEM_W(0, frame.local(0x74)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x74));
        return;
    }
    MEM_W(0, frame.local(0x74)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 0, S32(frame.local(0x54)));
    if (MEM_W(0, frame.local(0x74)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x74));
        return;
    }
    MEM_B(0, frame.local(0x54)) = MEM_W(0, frame.local(0x28)) | 0x80;
    MEM_W(0, frame.local(0x2C)) = 1;
    do {
        temp_t0 = S32(S32(frame.local(0x54)) + MEM_W(0, frame.local(0x2C)) * 1);
        MEM_B(0, temp_t0) = ~MEM_BU(0, temp_t0);
        temp_t5 = MEM_W(0, frame.local(0x2C)) + 1;
        temp_at = temp_t5 < 0x20;
        MEM_W(0, frame.local(0x2C)) = temp_t5;
    } while (temp_at != 0);
    MEM_W(0, frame.local(0x74)) = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), 0, S32(frame.local(0x54)), 0);
    if (MEM_W(0, frame.local(0x74)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x74));
        return;
    }
    MEM_W(0, frame.local(0x74)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 0, S32(frame.local(0x34)));
    if (MEM_W(0, frame.local(0x74)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x74));
        return;
    }
    MEM_W(0, frame.local(0x2C)) = 0;
loop_15:;
    if (MEM_BU(0x54, frame.local(0) + MEM_W(0, frame.local(0x2C))) == MEM_BU(0x34, frame.local(0) + MEM_W(0, frame.local(0x2C)))) {
        temp_t4 = MEM_W(0, frame.local(0x2C)) + 1;
        temp_at_2 = temp_t4 < 0x20;
        MEM_W(0, frame.local(0x2C)) = temp_t4;
        if (temp_at_2 != 0) {
            goto loop_15;
        }
    }
    if (MEM_W(0, frame.local(0x2C)) == 0x20) {
        if (MEM_W(0, frame.local(0x28)) > 0) {
            MEM_B(0x65, arg0) = 0U;
            MEM_W(0, frame.local(0x74)) = frame.call(func_800788CC, arg0);
            if (MEM_W(0, frame.local(0x74)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x74));
                return;
            }
            MEM_W(0, frame.local(0x74)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 0, S32(frame.local(0x54)));
            if (MEM_W(0, frame.local(0x74)) != 0) {
                ctx->r2 = MEM_W(0, frame.local(0x74));
                return;
            }
            if (MEM_BU(0, frame.local(0x54)) == 0x80) {
                goto block_24;
            }
            goto block_25;
        }
block_24:;
        ++MEM_W(0, frame.local(0x28));
        if (MEM_W(0, frame.local(0x28)) >= 0x3E) {
            goto block_25;
        }
        goto loop_4;
    }
block_25:;
    MEM_B(0x65, arg0) = 0U;
    MEM_W(0, frame.local(0x74)) = frame.call(func_800788CC, arg0);
    if (MEM_W(0, frame.local(0x74)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x74));
        return;
    }
    if (MEM_W(0, frame.local(0x28)) > 0) {
        MEM_B(0, frame.local(0x33)) = 1;
    } else {
        MEM_B(0, frame.local(0x33)) = 0;
    }
    MEM_H(0x18, arg2) = int16_t((MEM_HU(0x18, arg1) & 0xFFFE) | MEM_BU(0, frame.local(0x33)));
    MEM_B(0x1a, arg2) = int8_t(MEM_W(0, frame.local(0x28)));
    MEM_B(0x1b, arg2) = MEM_BU(0x1b, arg1);
    frame.call(func_80077C3C, arg2, arg2 + 0x1C, arg2 + 0x1E);
    MEM_H(0, S32(frame.local(0x20))) = 1;
    MEM_H(2, S32(frame.local(0x20))) = 3;
    MEM_H(4, S32(frame.local(0x20))) = 4;
    MEM_H(6, S32(frame.local(0x20))) = 6;
    MEM_W(0, frame.local(0x2C)) = 0;
loop_31:;
    MEM_W(0, frame.local(0x74)) = frame.call(wdc_pak_write, MEM_W(4, arg0), MEM_W(8, arg0), MEM_HU(0x20, frame.local(0) + MEM_W(0, frame.local(0x2C)) * 2), arg2, 1);
    if (MEM_W(0, frame.local(0x74)) != 0) {
        ctx->r2 = MEM_W(0, frame.local(0x74));
        return;
    }
    temp_t3 = MEM_W(0, frame.local(0x2C)) + 1;
    temp_at_3 = temp_t3 < 4;
    MEM_W(0, frame.local(0x2C)) = temp_t3;
    if (temp_at_3 == 0) {
        MEM_W(0, frame.local(0x74)) = frame.call(wdc_pak_read, MEM_W(4, arg0), MEM_W(8, arg0), 1, S32(frame.local(0x54)));
        if (MEM_W(0, frame.local(0x74)) != 0) {
            ctx->r2 = MEM_W(0, frame.local(0x74));
            return;
        }
        MEM_W(0, frame.local(0x2C)) = 0;
loop_37:;
        if (MEM_BU(0, arg2 + MEM_W(0, frame.local(0x2C))) != MEM_BU(0x54, frame.local(0) + MEM_W(0, frame.local(0x2C)))) {
            ctx->r2 = 0xA;
            return;
        }
        temp_t5_2 = MEM_W(0, frame.local(0x2C)) + 1;
        temp_at_4 = temp_t5_2 < 0x20;
        MEM_W(0, frame.local(0x2C)) = temp_t5_2;
        if (temp_at_4 == 0) {
            ctx->r2 = 0;
            return;
        }
        goto loop_37;
    }
    goto loop_31;
}
