#include "drafts.h"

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
    frame.call(sdk_osSiGetAccess);
    MEM_B(0, D_800DFE00) = 2;
    frame.call(sdk_osPackRamReadData, arg1, uint16_t(arg2));
    MEM_W(0, frame.local(0x5C)) = frame.call(sdk_osSiRawStartDma, 1, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, 0, 1);
loop_1:;
    MEM_W(0, frame.local(0x5C)) = frame.call(sdk_osSiRawStartDma, 0, D_800E24E0);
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
        MEM_B(0, frame.local(0x27)) = frame.call(sdk_osContDataCrc, S32(frame.local(0x2C)) + 6);
        if (MEM_BU(0, frame.local(0x27)) != MEM_BU(0, frame.local(0x52))) {
            MEM_W(0, frame.local(0x5C)) = frame.call(wdc_pak_status, arg0, arg1);
            if (MEM_W(0, frame.local(0x5C)) != 0) {
                frame.call(sdk_osSiRelAccess);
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
            frame.call(sdk_osSiRelAccess);
        } else {
            goto loop_1;
        }
    }
    ctx->r2 = MEM_W(0, frame.local(0x5C));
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
    frame.call(sdk_osSiGetAccess);
    MEM_B(0, D_800DFE00) = 3;
    frame.call(sdk_osPackRamWriteData, arg1, uint16_t(arg2), arg3);
    MEM_W(0, frame.local(0x5C)) = frame.call(sdk_osSiRawStartDma, 1, D_800E24E0);
    frame.call(osRecvMesg_recomp, arg0, 0, 1);
loop_5:;
    MEM_W(0, frame.local(0x5C)) = frame.call(sdk_osSiRawStartDma, 0, D_800E24E0);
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
        result1 = frame.call(sdk_osContDataCrc, arg3);
        if (result1 != MEM_BU(0, frame.local(0x52))) {
            MEM_W(0, frame.local(0x5C)) = frame.call(wdc_pak_status, arg0, arg1);
            if (MEM_W(0, frame.local(0x5C)) != 0) {
                frame.call(sdk_osSiRelAccess);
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
            frame.call(sdk_osSiRelAccess);
        } else {
            goto loop_5;
        }
    }
    ctx->r2 = MEM_W(0, frame.local(0x5C));
}
