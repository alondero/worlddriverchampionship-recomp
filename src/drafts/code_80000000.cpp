#include "drafts.h"

extern "C" void func_80000470(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_W(0, D_8007D728) == 0x20) {
        frame.call(osRecvMesg_recomp, D_800A90E8, 0, 1);
    } else {
        ++MEM_W(0, D_8007D728);
    }
    ++MEM_W(0, D_8007D72C);
    MEM_W(0, D_8007D724) = (MEM_W(0, D_8007D724) + 1) % 32;
    ctx->r2 = S32(MEM_W(0, D_8007D724) * 0x18 + S32(D_800AA618));
}

extern "C" void func_8000053C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_8007D728) != 0) {
        do {
            frame.call(osRecvMesg_recomp, D_800A90E8, 0, 1);
            MEM_W(0, D_8007D728) -= 1;
        } while (MEM_W(0, D_8007D728) != 0);
    }
}

extern "C" void func_800005A4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, D_800AA918, D_8007D734, 1);
    frame.call(wdc_set_event, 4, D_800AA918, D_800AAAC8);
}

extern "C" void func_800005F4(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osRecvMesg_recomp, D_800AA918, 0, 1);
}

extern "C" void func_80000628(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, D_800AA988, D_8007D738, 1);
    frame.call(wdc_set_event, 9, D_800AA988, D_800AAAC8);
}

extern "C" void func_80000678(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osRecvMesg_recomp, D_800AA988, 0, 1);
}

extern "C" void func_800006AC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(arg0 * 0x74 + S32(D_800AAE38));
}

extern "C" void func_800006E0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_80000300) == 2) {
        frame.call(func_80019EC4, S32(D_800AAE38) + 0x24, D_80099D10, 0x50);
    } else {
        frame.call(func_80019EC4, S32(D_800AAE38) + 0x24, D_80099C70, 0x50);
    }
    MEM_W(0, S32(D_800AAE38)) = 0x140;
    MEM_W(0x10, S32(D_800AAE38)) = 0x140;
    MEM_W(4, S32(D_800AAE38)) = 0xF0;
    MEM_W(8, S32(D_800AAE38)) = 0x140;
    MEM_W(0xc, S32(D_800AAE38)) = 0xF0;
    store_float(rdram, S32(D_800AAE38), 0x14, 1.0f);
    store_float(rdram, S32(D_800AAE38), 0x18, load_float(rdram, D_8009A0BC));
    MEM_W(0x20, S32(D_800AAE38)) = 0;
    MEM_W(0x1c, S32(D_800AAE38)) = 0;
    MEM_W(0x20, S32(D_800AAE38)) = 0;
    if (MEM_W(0, D_80000300) == 2) {
        frame.call(func_80019EC4, S32(D_800AAE38) + 0x98, D_80099D10, 0x50);
    } else {
        frame.call(func_80019EC4, S32(D_800AAE38) + 0x98, D_80099C70, 0x50);
    }
    MEM_W(0xdc, S32(D_800AAE38)) = MEM_W(0xc8, S32(D_800AAE38)) + 0x20000;
    MEM_W(0x74, S32(D_800AAE38)) = 0x140;
    MEM_W(0x84, S32(D_800AAE38)) = 0x140;
    MEM_W(0x78, S32(D_800AAE38)) = 0xF0;
    MEM_W(0x7c, S32(D_800AAE38)) = 0x140;
    MEM_W(0x80, S32(D_800AAE38)) = 0xF0;
    store_float(rdram, S32(D_800AAE38), 0x88, 1.0f);
    store_float(rdram, S32(D_800AAE38), 0x8c, load_float(rdram, D_8009A0C0));
    MEM_W(0x90, S32(D_800AAE38)) = 0;
    MEM_W(0x94, S32(D_800AAE38)) = 0;
    if (MEM_W(0, D_80000300) == 2) {
        frame.call(func_80019EC4, S32(D_800AAE38) + 0x268, D_80099D60, 0x50);
    } else {
        frame.call(func_80019EC4, S32(D_800AAE38) + 0x268, D_80099CC0, 0x50);
    }
    MEM_W(0x244, S32(D_800AAE38)) = 0x280;
    MEM_W(0x254, S32(D_800AAE38)) = 0x280;
    MEM_W(0x248, S32(D_800AAE38)) = 0x1E0;
    MEM_W(0x24c, S32(D_800AAE38)) = 0x280;
    MEM_W(0x250, S32(D_800AAE38)) = 0x1E0;
    store_float(rdram, S32(D_800AAE38), 0x258, 1.0f);
    store_float(rdram, S32(D_800AAE38), 0x25c, load_float(rdram, D_8009A0C4));
    MEM_W(0x260, S32(D_800AAE38)) = 0;
    MEM_W(0x264, S32(D_800AAE38)) = 2;
    frame.call(func_80019EC4, S32(D_800AAE38) + 0x1F4, S32(D_800AAE38) + 0x98, 0x50);
    MEM_W(0x1fc, S32(D_800AAE38)) = 0x280;
    MEM_W(0x214, S32(D_800AAE38)) = 0x400;
    MEM_W(0x21c, S32(D_800AAE38)) = 0x500;
    MEM_W(0x230, S32(D_800AAE38)) = 0x500;
    MEM_W(0x1d0, S32(D_800AAE38)) = 0x280;
    MEM_W(0x1e0, S32(D_800AAE38)) = 0x280;
    MEM_W(0x1d4, S32(D_800AAE38)) = 0xF0;
    MEM_W(0x1d8, S32(D_800AAE38)) = 0x280;
    MEM_W(0x1dc, S32(D_800AAE38)) = 0xF0;
    store_float(rdram, S32(D_800AAE38), 0x1e4, 0.5f);
    store_float(rdram, S32(D_800AAE38), 0x1e8, load_float(rdram, D_8009A0C8));
    MEM_W(0x1ec, S32(D_800AAE38)) = 6;
    MEM_W(0x1f0, S32(D_800AAE38)) = 1;
    frame.call(func_80019EC4, S32(D_800AAE38) + 0x180, S32(D_800AAE38) + 0x268, 0x50);
    MEM_W(0x188, S32(D_800AAE38)) = 0x140;
    MEM_W(0x1a0, S32(D_800AAE38)) = 0x200;
    MEM_W(0x1a8, S32(D_800AAE38)) = 0x280;
    MEM_W(0x1bc, S32(D_800AAE38)) = 0x500;
    MEM_W(0x15c, S32(D_800AAE38)) = 0x140;
    MEM_W(0x16c, S32(D_800AAE38)) = 0x140;
    MEM_W(0x160, S32(D_800AAE38)) = 0x1E0;
    MEM_W(0x164, S32(D_800AAE38)) = 0x140;
    MEM_W(0x168, S32(D_800AAE38)) = 0x1E0;
    store_float(rdram, S32(D_800AAE38), 0x170, 2.0f);
    store_float(rdram, S32(D_800AAE38), 0x174, load_float(rdram, D_8009A0CC));
    MEM_W(0x178, S32(D_800AAE38)) = 5;
    MEM_W(0x17c, S32(D_800AAE38)) = 1;
    frame.call(func_80019EC4, S32(D_800AAE38) + 0x10C, S32(D_800AAE38) + 0x268, 0x50);
    MEM_W(0x114, S32(D_800AAE38)) = 0x100;
    MEM_W(0x12c, S32(D_800AAE38)) = 0x199;
    MEM_W(0x134, S32(D_800AAE38)) = 0x200;
    MEM_W(0x148, S32(D_800AAE38)) = 0x400;
    MEM_W(0x138, S32(D_800AAE38)) = 0x666;
    MEM_W(0x14c, S32(D_800AAE38)) = 0x666;
    MEM_W(0xe8, S32(D_800AAE38)) = 0x100;
    MEM_W(0xf8, S32(D_800AAE38)) = 0x100;
    MEM_W(0xec, S32(D_800AAE38)) = 0x180;
    MEM_W(0xf0, S32(D_800AAE38)) = 0x100;
    MEM_W(0xf4, S32(D_800AAE38)) = 0x180;
    store_float(rdram, S32(D_800AAE38), 0xfc, 1.0f);
    store_float(rdram, S32(D_800AAE38), 0x100, load_float(rdram, D_8009A0D0));
    MEM_W(0x104, S32(D_800AAE38)) = 5;
    MEM_W(0x108, S32(D_800AAE38)) = 1;
    frame.call(func_80019EC4, S32(D_800AAE38) + 0x2DC, S32(D_800AAE38) + 0x180, 0x50);
    MEM_W(0x30c, S32(D_800AAE38)) += 0x770000;
    MEM_W(0x320, S32(D_800AAE38)) += 0x770000;
    MEM_W(0x30c, S32(D_800AAE38)) -= 0x75;
    MEM_W(0x320, S32(D_800AAE38)) -= 0x75;
    MEM_W(0x2b8, S32(D_800AAE38)) = 0x140;
    MEM_W(0x2c8, S32(D_800AAE38)) = 0x140;
    MEM_W(0x2bc, S32(D_800AAE38)) = 0xF0;
    MEM_W(0x2c0, S32(D_800AAE38)) = 0x140;
    MEM_W(0x2c4, S32(D_800AAE38)) = 0x1E0;
    store_float(rdram, S32(D_800AAE38), 0x2cc, 2.0f);
    store_float(rdram, S32(D_800AAE38), 0x2d0, load_float(rdram, D_8009A0D4));
    MEM_W(0x2d4, S32(D_800AAE38)) = 5;
    MEM_W(0x2d8, S32(D_800AAE38)) = 1;
    frame.call(func_80019EC4, S32(D_800AAE38) + 0x3C4, S32(D_800AAE38) + 0x268, 0x50);
    MEM_W(0x3f4, S32(D_800AAE38)) += 0x770000;
    MEM_W(0x408, S32(D_800AAE38)) += 0x770000;
    MEM_W(0x3f4, S32(D_800AAE38)) -= 0x75;
    MEM_W(0x408, S32(D_800AAE38)) -= 0x75;
    MEM_W(0x2fc, S32(D_800AAE38)) += 0x08000000;
    MEM_W(0x3a0, S32(D_800AAE38)) = 0x280;
    MEM_W(0x3b0, S32(D_800AAE38)) = 0x280;
    MEM_W(0x3a4, S32(D_800AAE38)) = 0xF0;
    MEM_W(0x3a8, S32(D_800AAE38)) = 0x280;
    MEM_W(0x3ac, S32(D_800AAE38)) = 0x1E0;
    store_float(rdram, S32(D_800AAE38), 0x3b4, 1.0f);
    store_float(rdram, S32(D_800AAE38), 0x3b8, load_float(rdram, D_8009A0D8));
    MEM_W(0x3bc, S32(D_800AAE38)) = 4;
    MEM_W(0x3c0, S32(D_800AAE38)) = 2;
    frame.call(func_80019EC4, S32(D_800AAE38) + 0x350, S32(D_800AAE38) + 0x1F4, 0x50);
    MEM_W(0x380, S32(D_800AAE38)) += 0x760000;
    MEM_W(0x394, S32(D_800AAE38)) += 0x770000;
    MEM_W(0x380, S32(D_800AAE38)) -= 0x7A;
    MEM_W(0x394, S32(D_800AAE38)) -= 0x78;
    MEM_W(0x32c, S32(D_800AAE38)) = 0x280;
    MEM_W(0x33c, S32(D_800AAE38)) = 0x280;
    MEM_W(0x330, S32(D_800AAE38)) = 0x78;
    MEM_W(0x334, S32(D_800AAE38)) = 0x280;
    MEM_W(0x338, S32(D_800AAE38)) = 0xF0;
    store_float(rdram, S32(D_800AAE38), 0x340, 0.5f);
    store_float(rdram, S32(D_800AAE38), 0x344, load_float(rdram, D_8009A0DC));
    MEM_W(0x348, S32(D_800AAE38)) = 6;
    MEM_W(0x34c, S32(D_800AAE38)) = 1;
    MEM_W(0, D_8007D75C) = S32(D_800AAE38);
    MEM_W(0, D_8007D760) = S32(D_800AAE38);
    MEM_W(0, D_8007D764) = S32(D_800AAE38);
    frame.call(func_8003C9A4);
    MEM_W(0, D_8007D748) = frame.call(func_8003C95C, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)), 2, 2);
    MEM_W(0, D_8007D754) = MEM_W(0, D_8007D748);
    MEM_W(0, D_8007D750) = MEM_W(0x10, MEM_W(0, D_8007D760)) * MEM_W(4, MEM_W(0, D_8007D760)) * 2 + MEM_W(0, D_8007D748);
    MEM_W(0, D_8007D74C) = MEM_W(0, D_8007D748);
}

extern "C" void func_800010A0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_8007D75C) != arg0) {
        MEM_W(0, D_8007D75C) = arg0;
        frame.call(func_8003C95C, MEM_W(0, MEM_W(0, D_8007D75C)), MEM_W(4, MEM_W(0, D_8007D75C)), 2, 2);
        MEM_W(0, D_8007EDBC) = 2;
    }
}

extern "C" void func_8000110C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800010A0, arg0 * 0x74 + S32(D_800AAE38));
}

extern "C" void func_80001158(uint8_t* rdram, recomp_context* ctx) {
}

extern "C" void func_8000117C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80001158, arg0 * 0x74 + S32(D_800AAE38));
}

extern "C" void func_800011D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8000110C, arg0);
    MEM_W(0, D_8007D760) = MEM_W(0, D_8007D75C);
    if (MEM_W(0, D_8007D764) != MEM_W(0, D_8007D760)) {
        do {
            frame.call(func_80024038);
            frame.call(func_80024094);
            frame.call(func_80024D38);
            frame.call(func_80024FCC);
        } while (MEM_W(0, D_8007D764) != MEM_W(0, D_8007D760));
    }
}

extern "C" void func_8000125C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    if (arg0 * 0x74 + S32(D_800AAE38) != MEM_W(0, D_8007D758)) {
        MEM_W(0, D_8007D758) = arg0 * 0x74 + S32(D_800AAE38);
        MEM_W(0, D_8007EDBC) = 2;
    }
}

extern "C" void func_800012D0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osViBlack_recomp, 1);
    MEM_W(0, D_8007D84C) = 1;
}

extern "C" void func_80001304(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osViBlack_recomp, 0);
    MEM_W(0, D_8007D84C) = 0;
}

extern "C" void func_80001334(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_8007D850) == 0) {
        MEM_W(0, D_8007D850) = 1;
        frame.call(func_80001CA4);
        frame.call(osContStartReadData_recomp, D_800AAAB0);
    }
}

extern "C" void func_80001384(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80001334);
    frame.call(osRecvMesg_recomp, D_800AAAB0, 0, 1);
    frame.call(osContGetReadData_recomp, D_800AAAE0);
    frame.call(func_80001CC8);
    MEM_W(0, D_8007D850) = 0;
}

extern "C" void func_800016E8(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    arg0 = 0;
    frame.call(osCreateMesgQueue_recomp, D_800AAA40, D_800AAA70, 0x10);
    frame.call(osViSetEvent_recomp, D_800AAA40, D_800AAAC8, 1);
loop_1:;
    frame.call(osRecvMesg_recomp, D_800AAA40, 0, 1);
    ++MEM_W(0, D_8007D854);
    frame.call(osSendMesg_recomp, D_800AAA28, D_800AAAC8, 0);
    if (MEM_W(0, D_8007FE10) != 0) {
        frame.call(osSendMesg_recomp, D_800B7600, 0, 0);
    }
    if (MEM_W(0, D_8007D72C) == MEM_W(0, D_8007D730)) {
        frame.call(func_8002AC60, 0, 0, 0, 0, D_8009A038);
    }
    goto loop_1;
}

extern "C" void func_800017E0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    arg0 = 0;
    frame.call(osCreateMesgQueue_recomp, D_800AA930, D_800AA948, 0x10);
    frame.call(wdc_set_event, 4, D_800AA930, D_800AAAC8);
loop_1:;
    frame.call(osRecvMesg_recomp, D_800AA930, 0, 1);
    frame.call(func_8002AC60, 3, 0, 0, 0, D_8009A040);
    frame.call(osSendMesg_recomp, D_800AA918, D_800AAAC8, 1);
    goto loop_1;
}

extern "C" void func_80001888(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    arg0 = 0;
    frame.call(osCreateMesgQueue_recomp, D_800AA9B8, D_800AA9D0, 0x10);
    frame.call(wdc_set_event, 9, D_800AA9B8, D_800AAAC8);
loop_1:;
    frame.call(osRecvMesg_recomp, D_800AA9B8, 0, 1);
    frame.call(func_8002AC60, 4, 0, 0, 0, D_8009A048);
    frame.call(osSendMesg_recomp, D_800AA988, D_800AAAC8, 1);
    goto loop_1;
}

extern "C" void func_80001930(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_s0 = 0;
    arg0 = 0;
    frame.call(osCreateMesgQueue_recomp, D_800AA580, D_800AA598, 0x20);
loop_1:;
    frame.call(osRecvMesg_recomp, D_800AA580, 0, 1);
    temp_s0 = MEM_W(0, D_8007D730) + 1;
    MEM_W(0, D_8007D730) = temp_s0;
    if (temp_s0 == MEM_W(0, D_8007D72C)) {
        frame.call(func_8002AC60, 0, 0, 0, 0, D_8009A050);
    }
    frame.call(osSendMesg_recomp, D_800A90E8, D_800AAAC8, 1);
    goto loop_1;
}

extern "C" void func_800019EC(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(osCreateMesgQueue_recomp, D_800AAA10, D_8007D73C, 1);
    frame.call(wdc_set_event, 0xE, D_800AAA10, D_800AAAC8);
loop_1:;
    frame.call(osRecvMesg_recomp, D_800AAA10, 0, 1);
    MEM_W(0, D_8009297C) = 0;
    MEM_W(0, D_800927A4) = 0;
    frame.call(func_800216D0);
    frame.call(func_80019E28, D_803F0400, 0, 0x4000);
    MEM_W(0, D_8007D76C) = 1;
    frame.call(func_800012D0);
    goto loop_1;
}

extern "C" void func_80001A9C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    frame.call(osCreateMesgQueue_recomp, D_800A90E8, D_800AA500, 0x20);
    frame.call(func_800005A4);
    frame.call(func_80000628);
    frame.call(osCreateMesgQueue_recomp, D_800AAA28, D_8007D740, 1);
    frame.call(func_80024178);
    frame.call(osCreateThread_recomp, D_800A5F40, 0xA, S32(0x800017e0), 0, S32(D_800A60F0) + 0x800, 0x3C);
    frame.call(osStartThread_recomp, D_800A5F40);
    frame.call(osCreateThread_recomp, D_800A68F0, 0xB, S32(0x80001888), 0, S32(D_800A6AA0) + 0x800, 0x3C);
    frame.call(osStartThread_recomp, D_800A68F0);
    frame.call(osCreateThread_recomp, D_800A72A0, 0xC, S32(0x80001930), 0, S32(D_800A7450) + 0x800, 0x3C);
    frame.call(osStartThread_recomp, D_800A72A0);
    frame.call(osCreateThread_recomp, D_800A8600, 0xE, S32(0x800019ec), 0, S32(D_800A87B0) + 0x800, 0x78);
    frame.call(osStartThread_recomp, D_800A8600);
    frame.call(osCreateThread_recomp, D_800A7C50, 0xD, S32(0x800016e8), 0, S32(D_800A7E00) + 0x800, 0x7F);
    frame.call(osStartThread_recomp, D_800A7C50);
    frame.call(osCreateMesgQueue_recomp, S32(frame.local(0x28)), S32(frame.local(0x24)), 1);
    frame.call(wdc_set_event, 5, S32(frame.local(0x28)), 1);
    frame.call(osContInit_recomp, S32(frame.local(0x28)), S32(frame.local(0x23)), D_800AAAD0);
    frame.call(osCreateMesgQueue_recomp, D_800AAAB0, D_8007D744, 1);
    frame.call(wdc_set_event, 5, D_800AAAB0, 0);
}

extern "C" void func_80001CA4(uint8_t* rdram, recomp_context* ctx) {
    ++MEM_W(0, D_8007D858);
}

extern "C" void func_80001CC8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, D_8007D858) != 0) {
        MEM_W(0, D_8007D858) -= 1;
    } else {
        frame.call(func_8003C8A8, D_8009A058);
    }
}

extern "C" void func_80001D34(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, D_8007D844) = arg0;
}

extern "C" void func_80001D4C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    ctx->r2 = S32(arg0 == MEM_W(0, D_8007D848));
}

extern "C" void func_80001D70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, D_8007D848) = arg0;
}

extern "C" void func_80001DC0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x38);
    if (arg3 == 0) {
        arg3 = arg2 - arg1;
        if (arg3 == 0) {
            return;
        }
    }
    if (arg4 == 0) {
        frame.call(osInvalDCache_recomp, arg0, arg3);
    }
    frame.call(func_8002AC60, 0, 0xFF, 0xFF, 0, D_8009A080);
    if (arg3 >= 0x1001) {
        do {
            const int32_t result1 = frame.call(func_80000470);
            frame.call(osPiStartDma_recomp, result1, 0, 0, arg1, arg0, 0x1000, D_800AA580);
            arg3 -= 0x1000;
            arg1 += 0x1000;
            arg0 += 0x1000;
        } while (arg3 >= 0x1001);
    }
    const int32_t result2 = frame.call(func_80000470);
    frame.call(osPiStartDma_recomp, result2, 0, 0, arg1, arg0, arg3, D_800AA580);
}

extern "C" void func_80001F1C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    int32_t temp_t9 = 0;
    int32_t var_s0 = S32(D_800A9100);
    int32_t sp2C = 0;
    if (MEM_W(0, D_8007D85C) > 0) {
        do {
            frame.call(func_80001DC0, MEM_W(0, var_s0), MEM_W(4, var_s0), MEM_W(8, var_s0), MEM_W(0xc, var_s0), MEM_W(0x10, var_s0));
            temp_t9 = sp2C + 1;
            sp2C = temp_t9;
            var_s0 += 0x14;
        } while (temp_t9 < MEM_W(0, D_8007D85C));
    }
    MEM_W(0, D_8007D85C) = 0;
}

extern "C" void func_80001FA4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t temp_t0 = MEM_W(0, D_8007D85C) * 0x14 + S32(D_800A9100);
    MEM_W(0, temp_t0) = arg0;
    MEM_W(4, temp_t0) = arg1;
    MEM_W(8, temp_t0) = arg2;
    MEM_W(0xc, temp_t0) = arg3;
    MEM_W(0x10, temp_t0) = 0;
    ++MEM_W(0, D_8007D85C);
}

extern "C" void func_80002000(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t temp_t0 = MEM_W(0, D_8007D85C) * 0x14 + S32(D_800A9100);
    MEM_W(0, temp_t0) = arg0;
    MEM_W(4, temp_t0) = arg1;
    MEM_W(8, temp_t0) = arg2;
    MEM_W(0xc, temp_t0) = arg3;
    MEM_W(0x10, temp_t0) = 1;
    ++MEM_W(0, D_8007D85C);
}

extern "C" void func_80002060(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_80001DC0, arg0, arg1, arg2, arg3, 0);
    frame.call(func_8000053C);
}

extern "C" void func_800020B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80002060, S32(D_800AA9A0) + 8, arg0, arg0 + 8, 8);
    ctx->r2 = S32(MEM_W(0, D_800AA9AC));
}

extern "C" void func_80002100(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80002060, S32(D_800AAA58) + 8, arg0, arg0 + 8, 8);
}

extern "C" void func_80002150(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(4, arg0) = 0;
    MEM_W(8, arg0) = arg1;
}

extern "C" void func_80002168(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0, D_800C81D0) = arg0;
    MEM_W(0, D_800C81D4) = MEM_W(0, D_800C81D0) + arg1;
}

extern "C" void func_80002194(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_a0 = arg0 - 0x7D00;
    MEM_W(0, D_8007D860) = temp_a0;
    ctx->r2 = temp_a0;
}

extern "C" void func_800021B8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, D_8007D864) = frame.call(func_8003C9DC, 0x7D00);
}

extern "C" void func_800021E8(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, D_8007D864) = 0;
}

extern "C" void func_80002200(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x58);
    int32_t result1 = 0;
    if (MEM_W(0, D_8007D860) == 0) {
        frame.call(func_8003C8A8, D_8009A084);
    }
    if (arg2 != 0 && MEM_W(4, arg2) != 0) {
        arg1 = MEM_W(0, arg2);
        arg0 = MEM_W(4, arg2);
        MEM_W(0, frame.local(0x4C)) = U32(MEM_W(0x18, arg2));
        MEM_W(0, frame.local(0x54)) = U32(MEM_W(0x10, arg2));
        MEM_W(0, frame.local(0x50)) = MEM_W(0x14, arg2);
        MEM_W(0, frame.local(0x38)) = MEM_W(8, arg2);
        MEM_W(0, frame.local(0x3C)) = MEM_W(0xc, arg2);
        MEM_W(0, D_800AB258) = U32(MEM_W(0x1c, arg2));
        MEM_W(0, frame.local(0x40)) = 0;
    } else {
        frame.call(func_80002060, S32(D_800AB250) + 8, arg1, arg1 + 8, 8);
        arg1 += 8;
        MEM_W(0, frame.local(0x54)) = U32(MEM_W(0, D_800AB258));
        MEM_W(0, frame.local(0x4C)) = U32(MEM_W(0, frame.local(0x54)));
        MEM_W(0, frame.local(0x50)) = MEM_W(0, D_800AB25C);
        MEM_W(0, frame.local(0x4C)) -= 8;
        if (arg2 != 0) {
            MEM_W(0, frame.local(0x38)) = MEM_W(0, D_8007D864);
        } else {
            MEM_W(0, frame.local(0x38)) = MEM_W(0, D_8007D860);
        }
        MEM_W(0, frame.local(0x3C)) = 0;
        MEM_W(0, frame.local(0x40)) = 1;
        MEM_W(0, D_800AB258) = 0;
    }
loop_9:;
    MEM_W(0, frame.local(0x44)) = U32(MEM_W(0, D_800AB258));
    if (((U32(MEM_W(0, frame.local(0x44))) + 5) & ~1) < U32(MEM_W(0, frame.local(0x4C)))) {
        if (arg1 & 1) {
            ++arg1;
        }
        frame.call(func_80002060, S32(D_800AB250) + 8, arg1, arg1 + 4, 4);
        arg1 += 4;
        frame.call(osInvalDCache_recomp, MEM_W(0, frame.local(0x38)) + MEM_W(0, frame.local(0x3C)), 0x3E80);
        result1 = frame.call(func_80000470);
        frame.call(osPiStartDma_recomp, result1, 0, 0, arg1, MEM_W(0, frame.local(0x38)) + MEM_W(0, frame.local(0x3C)), (U32(MEM_W(0, D_800AB258)) + 1) & ~1, D_800AA580);
        arg1 += (U32(MEM_W(0, D_800AB258)) + 1) & ~1;
    } else {
        frame.call(func_8000053C);
    }
    MEM_W(0, frame.local(0x3C)) ^= 0x3E80;
    if (MEM_W(0, frame.local(0x40)) != 0) {
        MEM_W(0, frame.local(0x40)) = 0;
        goto block_22;
    }
    MEM_W(0, frame.local(0x48)) = 0x3E80;
    if (arg2 != 0) {
        MEM_W(0, D_800C81D0) = MEM_W(0, D_8007ED50);
        MEM_W(0, D_800C81D4) = MEM_W(0, D_800C81D0) + 0x20000;
    }
    frame.call(func_800405C0, arg0, S32(frame.local(0x48)), MEM_W(0, frame.local(0x38)) + MEM_W(0, frame.local(0x3C)), S32(U32(MEM_W(0, frame.local(0x44)))));
    if (arg2 != 0) {
        MEM_W(0, D_800C81D4) = 0;
        MEM_W(0, D_800C81D0) = 0;
    }
    arg0 += MEM_W(0, frame.local(0x48));
    MEM_W(0, frame.local(0x4C)) -= (U32(MEM_W(0, frame.local(0x44))) + 5) & ~1;
    if (U32(MEM_W(0, frame.local(0x4C))) == 0) {
    } else {
block_22:;
        if (arg2 != 0) {
        } else {
            goto loop_9;
        }
    }
    if (arg2 != 0) {
        MEM_W(0, arg2) = arg1;
        MEM_W(4, arg2) = arg0;
        MEM_W(0x18, arg2) = U32(MEM_W(0, frame.local(0x4C)));
        MEM_W(0x10, arg2) = U32(MEM_W(0, frame.local(0x54)));
        MEM_W(0x14, arg2) = MEM_W(0, frame.local(0x50));
        MEM_W(0xc, arg2) = MEM_W(0, frame.local(0x3C));
        MEM_W(8, arg2) = MEM_W(0, frame.local(0x38));
        MEM_W(0x1c, arg2) = U32(MEM_W(0, D_800AB258));
    }
}

extern "C" void func_800025D8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osRecvMesg_recomp, D_800AAA28, 0, 1);
}

extern "C" void func_8000260C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    int32_t temp_at = 0, temp_at_2 = 0;
    frame.call(func_8003CA10);
    MEM_W(0, D_8007DF90) = 0;
    int32_t sp1C = 0;
    do {
        MEM_W(0, S32(D_800ABCE0) + sp1C * 4) = 0;
        const int32_t temp_t9 = sp1C + 1;
        temp_at = temp_t9 < 0x29;
        sp1C = temp_t9;
    } while (temp_at != 0);
    frame.call(func_8002C494, D_800B7400);
    frame.call(func_80031A00);
    sp1C = 0;
    do {
        frame.call(func_8002FF40, sp1C * 0x18A0 + S32(D_800BA7F0));
        const int32_t temp_t4 = sp1C + 1;
        temp_at_2 = temp_t4 < 8;
        sp1C = temp_t4;
    } while (temp_at_2 != 0);
    frame.call(func_80012D20);
    frame.call(func_80004240);
    frame.call(func_800444BC);
}

extern "C" void func_800026E0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    int32_t spC = 0, sp8 = 0, var_a0 = 0, temp_t4 = 0;
    spC = 0;
    var_a0 = arg0 + 1;
    sp8 = MEM_BU(0, arg0);
    if (sp8 != 0) {
loop_1:;
        if (sp8 < 0x30 || sp8 >= 0x3A) {
        } else {
            spC *= 0xA;
            spC = spC + sp8 - 0x30;
            temp_t4 = MEM_BU(0, var_a0);
            var_a0 += 1;
            sp8 = temp_t4;
            if (sp8 != 0) {
                goto loop_1;
            }
        }
    }
}

extern "C" void func_8000277C(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80001A9C);
    frame.call(func_8000260C);
    frame.call(func_8003BC50);
    frame.call(func_80001D70, S32(0x8004e8bc));
    frame.call(func_80001D88);
}

extern "C" void func_800027CC(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    arg0 = 0;
    frame.call(func_8003CA10);
    frame.call(func_800006E0);
    frame.call(func_80019E20, MEM_W(0, D_8007D748), MEM_W(0, MEM_W(0, D_8007D75C)) * MEM_W(4, MEM_W(0, D_8007D75C)) * 2 * 2);
    frame.call(osCreateViManager_recomp, 0xFE);
    frame.call(osViSetMode_recomp, MEM_W(0, D_8007D75C) + 0x24);
    frame.call(osViBlack_recomp, 1);
    MEM_W(0, D_8007D84C) = 1;
    frame.call(osCreatePiManager_recomp, 0x96, D_800A8FB0, D_800A8FC8, 0x40);
    frame.call(func_800380A4);
    frame.call(func_8003C8E0);
    frame.call(osCreateThread_recomp, D_800A3D90, 3, S32(0x8000277c), 0, S32(D_800A3F40) + 0x2000, 0xA);
    frame.call(osStartThread_recomp, D_800A3D90);
    frame.call(osSetThreadPri_recomp, 0, 0);
loop_1:;
    goto loop_1;
}

extern "C" void wdc_boot(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(__osInitialize_common_recomp);
    frame.call(osUnmapTLBAll_recomp);
    frame.call(osCreateThread_recomp, D_800A33E0, 1, S32(0x800027cc), 0, S32(D_800A3590) + 0x400, 0xA);
    frame.call(osStartThread_recomp, D_800A33E0);
}

extern "C" void func_80002950(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_800692B0, D_80097D00);
}

extern "C" void func_80002978(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80069344, D_80097D00);
}

extern "C" void func_800029A0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_800693D8, D_80097D00);
}

extern "C" void func_800029C8(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80069434, D_80097D00);
}

extern "C" void func_800029F0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80069490, D_80097D00);
}

extern "C" void func_80002A18(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80069590, D_80097D00);
}

extern "C" void func_80002A40(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80069610, D_80097D00);
}

extern "C" void func_80002A68(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80069644, D_80097D00);
}

extern "C" void func_80002A90(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_800694F0, D_80097D00);
}

extern "C" void func_80002AB8(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80069540, D_80097D00);
}

extern "C" void func_80002AE0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_800695DC, D_80097D00);
}

extern "C" void func_80002B08(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    frame.call(func_80069674);
}

extern "C" void func_80002B30(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    MEM_W(0, D_8007D7FC) = MEM_W(0, D_8007D7FC) == 0;
}

extern "C" void func_80002B50(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x58);
    arg0 = 0;
    int32_t var_s0 = S32(D_800ABF5C);
    int32_t var_s1 = 0;
    if (MEM_W(0, D_8007E574) > 0) {
        do {
            frame.call(func_800122D4, var_s0, 13.0f);
            frame.call(func_80012324, var_s0, 11.0f);
            MEM_W(0, S32(frame.local(0x48))) = MEM_W(0, S32(D_8007DAD4));
            MEM_W(4, S32(frame.local(0x48))) = MEM_W(4, S32(D_8007DAD4));
            MEM_W(8, S32(frame.local(0x48))) = MEM_W(8, S32(D_8007DAD4));
            frame.call(func_80012178, var_s0, S32(frame.local(0x48)));
            var_s1 += 2;
            var_s0 += 0x2830;
        } while (var_s1 < MEM_W(0, D_8007E574));
    }
}

extern "C" void func_80002C2C(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    arg0 = 0;
    if (S32(frame.call(func_80001D4C, S32(0x8000c560))) != 0) {
        int32_t var_v0 = S32(D_800ABE40);
        if (MEM_W(0, D_8007E574) > 0) {
            do {
                var_v0 += 0x2830;
                MEM_W(-0x1430, var_v0) = 2;
            } while (U32(var_v0) < U32(MEM_W(0, D_8007E574) * 0x1418 + S32(D_800ABE40)));
        }
    }
}

extern "C" void func_80002CA0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    MEM_W(0, D_8007D824) = MEM_W(0, D_8007D824) == 0;
}

extern "C" void func_80002CC0(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    arg0 = 0;
    int32_t var_s1 = S32(D_800BA7F0);
    MEM_W(0, D_8007DF7C) = MEM_W(0, D_8007DF7C) == 0;
    int32_t var_s0 = 0;
    if (MEM_W(0, D_80080D90) > 0) {
        do {
            frame.call(func_80031674, var_s1);
            ++var_s0;
            var_s1 += 0x18A0;
        } while (var_s0 < MEM_W(0, D_80080D90));
    }
}

extern "C" void func_80002D44(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    MEM_W(0, D_8007D808) = MEM_W(0, D_8007D808) == 0;
}

extern "C" void func_80002D64(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    if (MEM_W(0, D_8007E930) != 0) {
        MEM_W(0, D_8007E930) = 0;
        return;
    }
    MEM_W(0, D_8007E930) = 8;
}

extern "C" void func_80002D94(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    MEM_W(0, D_8007E8D0) = MEM_W(0, D_8007E8D0) == 0;
}

extern "C" void func_80002DB4(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    MEM_W(0, D_8007E0AC) ^= 0xA0;
}

extern "C" void func_80002DD4(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    int32_t temp_t2 = 0, temp_t5 = 0, temp_t6 = 0, temp_t6_2 = 0, var_a1 = 0, var_v0 = 0, var_v1 = 0, temp_a2 = 0;
    arg0 = 0;
    temp_t6 = MEM_W(0, D_8007DC20) == 0;
    MEM_W(0, D_8007DC20) = temp_t6;
    if (temp_t6 != 0) {
        var_v0 = 0;
        do {
            var_v1 = 0;
            var_a1 = 0;
loop_3:;
            temp_a2 = (var_v0 << 6) + S32(D_800821B0) + var_a1;
            temp_t6_2 = (var_v1 + 1) * 0x10;
            MEM_W(0x10, temp_a2) = (var_v1 * 0x10) | 0x8000001F;
            temp_t2 = ((var_v1 + 2) * 0x10) | 0x8000001F;
            temp_t5 = ((var_v1 + 3) * 0x10) | 0x8000001F;
            var_v1 += 4;
            MEM_W(0x14, temp_a2) = temp_t6_2 | 0x8000001F;
            MEM_W(0x1c, temp_a2) = temp_t5;
            MEM_W(0x18, temp_a2) = temp_t2;
            var_a1 += 0x10;
            if (var_v1 != 0x10) {
                goto loop_3;
            }
            ++var_v0;
        } while (var_v0 != 8);
    }
}

extern "C" void func_80002E7C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s1 = 0, temp_a1 = 0, temp_t0 = 0, temp_v1 = 0, var_v1 = 0, var_a2 = 0, var_v0 = 0, temp_v0 = 0, var_a0 = 0;
    temp_v1 = MEM_W(0x6c, arg0);
    temp_v0 = MEM_HU(2, arg0);
    temp_t0 = (temp_v1 - 1) & 0x1F;
    if (temp_v0 != MEM_HU(0x2c, arg0 + temp_v1 * 2)) {
        MEM_W(0x6c, arg0) = temp_t0;
        MEM_H(0x2c, arg0 + temp_t0 * 2) = temp_v0;
        var_a2 = MEM_W(0, D_8007DC4C);
        var_s1 = S32(D_8007DC48);
        if (var_a2 != 0) {
            do {
                var_v1 = MEM_W(0x6c, arg0);
                temp_a1 = arg0 + 0x2C;
                var_v0 = var_a2;
                if (MEM_HU(0, var_a2) != 0xFFFF) {
                    var_a0 = MEM_HU(0, var_a2);
loop_4:;
                    var_v0 += 2;
                    if (var_a0 == MEM_HU(0, temp_a1 + var_v1 * 2)) {
                        var_a0 = MEM_HU(0, var_v0);
                        var_v1 = (var_v1 + 1) & 0x1F;
                        if (var_a0 == 0xFFFF) {
                            goto block_6;
                        }
                        goto loop_4;
                    }
                } else {
block_6:;
                    frame.call(LOOKUP_FUNC(MEM_W(0, var_s1)), arg0, temp_a1, var_a2);
                }
                var_a2 = MEM_W(0xc, var_s1);
                var_s1 += 8;
            } while (var_a2 != 0);
        }
    }
}

extern "C" void func_800031BC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg1 = ctx->r5;
    float temp_f0 = 0, var_f12 = 0, var_f2 = 0;
    var_f12 = 1.0f;
    temp_f0 = float(int8_t(arg1)) * load_float(rdram, D_8009A0E0);
    var_f2 = temp_f0;
    if (temp_f0 > 1.0f) {
        goto block_3;
    }
    var_f12 = -1.0f;
    if (temp_f0 < -1.0f) {
block_3:;
        var_f2 = var_f12;
    }
    ctx->f0.fl = var_f2;
}

extern "C" void func_8000322C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    store_float(rdram, arg0, 0x18, frame.call_float(func_800031BC, arg0, MEM_B(0x24, arg0)));
    store_float(rdram, arg0, 0x1c, frame.call_float(func_800031BC, arg0, MEM_B(0x25, arg0)));
    store_float(rdram, arg0, 0x20, frame.call_float(func_800031BC, arg0, MEM_B(0x26, arg0)));
}

extern "C" void func_80003280(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x28, arg0) = MEM_W(0x28, arg1);
    MEM_W(0, arg0) = MEM_W(0, arg1);
    MEM_B(0x24, arg0) = MEM_B(0x24, arg1);
    MEM_B(0x25, arg0) = MEM_B(0x25, arg1);
    MEM_B(0x26, arg0) = MEM_B(0x26, arg1);
}

extern "C" void func_800032B0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_v0 = MEM_W(0, arg0);
    MEM_W(4, arg0) |= temp_v0 & arg1;
    MEM_W(0, arg0) = temp_v0 & ~arg1;
}

extern "C" void func_800032D8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_v1 = MEM_W(0, arg0);
    const int32_t temp_a1 = MEM_W(4, arg0);
    MEM_W(0, arg0) = temp_v1 ^ (temp_v1 & temp_a1);
    MEM_W(4, arg0) = temp_a1 & temp_v1;
}

extern "C" void func_800032FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const float temp_f0 = load_float(rdram, arg1);
    if (temp_f0 != 0.0f) {
        if (load_float(rdram, arg2) < load_float(rdram, D_8009A0E4)) {
            store_float(rdram, arg1, 0, 0.0f);
            return;
        }
        if (temp_f0 > 0.0f) {
            store_float(rdram, arg1, 0, temp_f0 - load_float(rdram, MEM_W(0x78, arg0), 0x1f0));
            if (load_float(rdram, arg1) <= 0.0f) {
                MEM_W(0, arg0) |= arg3;
                store_float(rdram, arg1, 0, load_float(rdram, D_8009A0E8));
            }
        } else {
            store_float(rdram, arg1, 0, temp_f0 + load_float(rdram, MEM_W(0x78, arg0), 0x1f0));
            if (load_float(rdram, arg1) >= 0.0f) {
                MEM_W(0, arg0) |= arg3;
                store_float(rdram, arg1, 0, load_float(rdram, D_8009A0EC));
            }
        }
    } else if (load_float(rdram, D_8009A0F0) < load_float(rdram, arg2)) {
        MEM_W(0, arg0) |= arg3;
        store_float(rdram, arg1, 0, 0.5f);
    }
}

extern "C" void func_8000340C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const float temp_f0 = load_float(rdram, arg1);
    if (temp_f0 != 0.0f) {
        if (load_float(rdram, D_8009A0F4) < load_float(rdram, arg2)) {
            store_float(rdram, arg1, 0, 0.0f);
            return;
        }
        if (temp_f0 > 0.0f) {
            store_float(rdram, arg1, 0, temp_f0 - load_float(rdram, MEM_W(0x78, arg0), 0x1f0));
            if (load_float(rdram, arg1) <= 0.0f) {
                MEM_W(0, arg0) |= arg3;
                store_float(rdram, arg1, 0, load_float(rdram, D_8009A0F8));
            }
        } else {
            store_float(rdram, arg1, 0, temp_f0 + load_float(rdram, MEM_W(0x78, arg0), 0x1f0));
            if (load_float(rdram, arg1) >= 0.0f) {
                MEM_W(0, arg0) |= arg3;
                store_float(rdram, arg1, 0, load_float(rdram, D_8009A0FC));
            }
        }
    } else if (load_float(rdram, arg2) < load_float(rdram, D_8009A100)) {
        MEM_W(0, arg0) |= arg3;
        store_float(rdram, arg1, 0, 0.5f);
    }
}

extern "C" void func_8000351C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const int32_t temp_a2 = arg0 + 0x1C;
    int32_t sp24 = temp_a2;
    frame.call(func_800032FC, arg0, arg0 + 8, temp_a2, 8);
    frame.call(func_8000340C, arg0, arg0 + 0xC, temp_a2, 2);
    const int32_t temp_a2_2 = arg0 + 0x18;
    sp24 = temp_a2_2;
    frame.call(func_8000340C, arg0, arg0 + 0x10, temp_a2_2, 4);
    frame.call(func_800032FC, arg0, arg0 + 0x14, temp_a2_2, 1);
}

extern "C" void func_80003598(uint8_t* rdram, recomp_context* ctx) {
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    float var_f12 = 0;
    if (load_float(rdram, D_8009A104) < arg1) {
        const float temp_f12 = (arg1 - load_float(rdram, D_8009A104)) * load_float(rdram, D_8009A108);
        var_f12 = temp_f12 * temp_f12;
    } else if (arg1 < load_float(rdram, D_8009A10C)) {
        const float temp_f12_2 = (arg1 + load_float(rdram, D_8009A104)) * load_float(rdram, D_8009A110);
        var_f12 = temp_f12_2 * -temp_f12_2;
    } else {
        var_f12 = 0.0f;
    }
    ctx->f0.fl = var_f12;
}

extern "C" void func_80003620(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    store_float(rdram, arg0, 0x18, frame.call_float(func_80003598, arg0, load_float(rdram, arg0, 0x18)));
    store_float(rdram, arg0, 0x1c, frame.call_float(func_80003598, arg0, load_float(rdram, arg0, 0x1c)));
}

extern "C" void func_80003658(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t temp_v1 = MEM_W(0, arg0) & arg1;
    if (temp_v1 != 0) {
        const int32_t sp1C = temp_v1;
        frame.call(func_800032B0, arg0, arg1);
    }
    ctx->r2 = temp_v1;
}

extern "C" void func_80003690(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t temp_v1 = MEM_W(0, arg0) & arg1;
    if (arg1 == temp_v1) {
        const int32_t sp1C = temp_v1;
        frame.call(func_800032B0, arg0, arg1);
    }
}

extern "C" void func_800036CC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x74, arg0) = arg1 * 6 + S32(D_800AAAE0);
}

extern "C" void func_800036F0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    int32_t sp1C = 0, temp_a1 = 0, temp_a1_2 = 0, temp_at = 0, temp_t1 = 0, temp_t2 = 0, temp_t2_2 = 0, temp_v0 = 0, var_a3 = 0, temp_v0_3 = 0, temp_v1 = 0, var_v1 = 0, temp_a0 = 0, temp_t0 = 0, temp_t5 = 0, temp_v0_2 = 0;
    temp_v0 = MEM_W(0xc, arg0);
    if (temp_v0 < 3) {
        MEM_B(0x10, arg0 + temp_v0) = int8_t(arg1);
        temp_t2 = MEM_W(0xc, arg0) + 1;
        temp_at = temp_t2 < 3;
        MEM_W(0xc, arg0) = temp_t2;
        if (temp_at != 0) {
            ctx->r2 = 1;
            return;
        }
        goto block_4;
    }
    temp_t5 = MEM_B(0x12, arg0);
    MEM_B(0x12, arg0) = int8_t(arg1);
    MEM_B(0x10, arg0) = MEM_B(0x11, arg0);
    MEM_B(0x11, arg0) = temp_t5;
block_4:;
    temp_t0 = MEM_B(0x10, arg0);
    temp_a0 = MEM_B(0x11, arg0);
    temp_v0_2 = MEM_W(0x14, arg0);
    var_a3 = temp_t0 == temp_a0;
    var_v1 = MEM_W(4, temp_v0_2);
    temp_t1 = MEM_W(0xc, temp_v0_2);
    if (var_a3 != 0) {
        var_a3 = temp_a0 == MEM_B(0x12, arg0);
    }
    temp_v0_3 = MEM_W(0, arg0);
    if (temp_v0_3 == 0) {
        goto block_7;
    }
    temp_a1 = MEM_W(8, arg0);
    if (temp_a1 >= 0) {
        temp_t2_2 = temp_a1 + 1;
        if (temp_t0 == MEM_B(0, MEM_W(4, arg0))) {
            MEM_W(8, arg0) = temp_t2_2;
            if (temp_t2_2 == 0x7F) {
                MEM_B(0, MEM_W(0, arg0)) = int8_t(temp_t2_2);
                goto block_24;
            }
            goto block_25;
        }
        MEM_B(0, temp_v0_3) = int8_t(temp_a1);
        goto block_7;
    }
    if (var_v1 == temp_t1) {
        MEM_B(0, temp_v0_3) = int8_t(temp_a1);
        goto block_26;
    }
    if (var_a3 != 0) {
        MEM_B(0, temp_v0_3) = int8_t(temp_a1);
block_7:;
        if (var_v1 != temp_t1) {
            if (var_a3 != 0) {
                MEM_W(8, arg0) = 0;
            } else {
                MEM_W(8, arg0) = -1;
            }
            MEM_W(0, arg0) = var_v1;
            temp_v1 = var_v1 + 1;
            if (temp_v1 != temp_t1) {
                MEM_B(1, var_v1) = temp_t0;
                MEM_W(4, arg0) = temp_v1;
                var_v1 = temp_v1 + 1;
                goto block_25;
            }
            goto block_26;
        }
block_26:;
        MEM_W(0, arg0) = 0;
        ctx->r2 = 0;
        return;
    }
    MEM_W(8, arg0) = temp_a1 - 1;
    MEM_B(0, var_v1) = temp_t0;
    temp_a1_2 = MEM_W(8, arg0);
    MEM_W(4, arg0) = var_v1;
    var_v1 += 1;
    if (temp_a1_2 == -0x80) {
        sp1C = var_v1;
        frame.call(func_8006F63C, D_8009A120, temp_a1_2, arg0, var_a3);
        MEM_B(0, MEM_W(0, arg0)) = int8_t(MEM_W(8, arg0));
block_24:;
        MEM_W(0, arg0) = 0;
    }
block_25:;
    MEM_W(4, MEM_W(0x14, arg0)) = var_v1;
    ctx->r2 = 1;
}

extern "C" void func_80003894(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    int32_t temp_a2 = 0, temp_t9 = 0, temp_v0_2 = 0, var_v1 = 0, temp_t7 = 0, var_a1 = 0, temp_v0 = 0;
    temp_v0 = MEM_W(0x14, arg0);
    var_v1 = MEM_W(4, temp_v0);
    temp_a2 = MEM_W(8, temp_v0);
    if (MEM_W(0, arg0) == 0) {
        if (var_v1 != temp_a2) {
            MEM_W(0, arg0) = var_v1;
            temp_t7 = MEM_B(0, var_v1);
            var_v1 += 1;
            MEM_W(8, arg0) = temp_t7;
            if (temp_t7 >= 0) {
                if (var_v1 != temp_a2) {
                    MEM_W(4, arg0) = var_v1;
                    var_v1 += 1;
                    goto block_5;
                }
                MEM_W(0, arg0) = 0;
                ctx->r2 = 0;
                return;
            }
            goto block_5;
        }
        MEM_W(0, arg0) = 0;
        ctx->r2 = 0;
        return;
    }
block_5:;
    temp_v0_2 = MEM_W(8, arg0);
    temp_t9 = temp_v0_2 + 1;
    if (temp_v0_2 < 0) {
        MEM_W(8, arg0) = temp_t9;
        if (temp_t9 == 0) {
            MEM_W(0, arg0) = 0;
        }
        var_a1 = MEM_B(0, var_v1);
        var_v1 += 1;
    } else {
        var_a1 = MEM_B(0, MEM_W(4, arg0));
        if (temp_v0_2 != 0) {
            MEM_W(8, arg0) = temp_v0_2 - 1;
        } else {
            MEM_W(0, arg0) = 0;
        }
    }
    MEM_W(4, MEM_W(0x14, arg0)) = var_v1;
    MEM_B(0, arg1) = var_a1;
    ctx->r2 = 1;
}

extern "C" void func_8000393C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_v0 = MEM_W(0, arg0);
    if (temp_v0 != 0) {
        MEM_B(0, temp_v0) = int8_t(MEM_W(8, arg0));
    }
}

extern "C" void func_80003958(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8000393C, arg0 + 0x18);
    frame.call(func_8000393C, arg0);
}

extern "C" void func_80003988(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    int32_t var_s0 = 0, var_s0_2 = 0, var_s3 = 0;
    var_s3 = 0;
    do {
        var_s0 = 0;
loop_2:;
        if (MEM_W(0x74, arg0) & (1 << var_s0)) {
            frame.call(func_80003C38, arg0 + var_s0 * 0x30, 0);
        }
        ++var_s0;
        if (var_s0 < 2) {
            goto loop_2;
        }
        ++var_s3;
    } while (var_s3 < 2);
    var_s0_2 = 0;
    do {
        if (MEM_W(0x74, arg0) & (1 << var_s0_2)) {
            frame.call(func_80003958, arg0 + var_s0_2 * 0x30);
        }
        ++var_s0_2;
    } while (var_s0_2 != 2);
}

extern "C" void func_80003A5C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    MEM_W(0x14, arg0) = arg1;
}

extern "C" void func_80003A68(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80003A5C, arg0, arg1);
    frame.call(func_80003A5C, arg0 + 0x18, arg1);
}

extern "C" void func_80003AA4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    MEM_W(0, arg0) = arg1;
    MEM_W(0xc, arg0) = arg1 + arg2;
    MEM_W(8, arg0) = arg1;
}

extern "C" void func_80003ABC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x30);
    const int32_t temp_s4 = arg0 + 0x60;
    frame.call(func_80003AA4, temp_s4, arg1, arg2);
    int32_t var_s0 = 0;
    do {
        if (MEM_W(0x74, arg0) & (1 << var_s0)) {
            frame.call(func_80003A68, arg0 + var_s0 * 0x30, temp_s4);
        }
        ++var_s0;
    } while (var_s0 != 2);
    MEM_W(0x7c, arg0) = arg3;
}

extern "C" void func_80003B5C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(4, arg0) = 0;
    MEM_W(0, arg0) = 0;
    MEM_W(0xc, arg0) = 0;
}

extern "C" void func_80003B70(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80003B5C, arg0);
    frame.call(func_80003B5C, arg0 + 0x18);
}

extern "C" void func_80003BA0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(4, arg0) = MEM_W(0, arg0);
}

extern "C" void func_80003BB0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80003BA0, arg0 + 0x60);
    int32_t var_s0 = 0;
    do {
        if (MEM_W(0x74, arg0) & (1 << var_s0)) {
            frame.call(func_80003B70, arg0 + var_s0 * 0x30);
        }
        ++var_s0;
    } while (var_s0 != 2);
    MEM_W(0x70, arg0) = 0;
}

extern "C" void func_80003C38(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_v0 = 0;
    if (arg1 != 0) {
        const int32_t result1 = frame.call(func_800036F0, arg0 + 0x18, int8_t(U32(MEM_W(0, arg1)) >> 0x10));
        const int32_t temp_t9 = result1 != 0;
        var_v0 = temp_t9;
        if (temp_t9 != 0) {
            const int32_t result2 = frame.call(func_800036F0, arg0, MEM_B(0x26, arg1));
            ctx->r2 = result2 != 0;
            return;
        }
        ctx->r2 = var_v0;
        return;
    }
    const int32_t result3 = frame.call(func_800036F0, arg0 + 0x18, 0);
    const int32_t temp_t1 = result3 != 0;
    var_v0 = temp_t1;
    if (temp_t1 != 0) {
        const int32_t result4 = frame.call(func_800036F0, arg0, 0);
        var_v0 = result4 != 0;
    }
    ctx->r2 = var_v0;
}

extern "C" void func_80003CD4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    MEM_W(0, frame.local(0x28)) = frame.call(func_80003894, arg0 + 0x18, S32(frame.local(0x2F)));
    const int32_t result1 = frame.call(func_80003894, arg0, S32(frame.local(0x2E)));
    const int32_t temp_v1 = MEM_W(0, frame.local(0x28)) & result1;
    if (temp_v1 != 0) {
        MEM_W(0, arg1) = (MEM_W(0, arg1) & 0xFF00FFFF) | (MEM_BU(0, frame.local(0x2F)) << 0x10);
        MEM_B(0x26, arg1) = MEM_B(0, frame.local(0x2E));
    } else {
        MEM_B(0x26, arg1) = 0;
        MEM_W(0, arg1) &= 0xFF00FFFF;
    }
    MEM_W(0, frame.local(0x28)) = temp_v1;
    store_float(rdram, arg1, 0x20, frame.call_float(func_800031BC, arg1, MEM_B(0x26, arg1)));
    ctx->r2 = MEM_W(0, frame.local(0x28));
}

extern "C" void func_80003D84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_v0 = arg0 - 0x6F60;
    MEM_W(0, D_8007DD00) = temp_v0;
    MEM_W(0, D_8007DD04) = temp_v0 + 0x37B0;
    ctx->r2 = temp_v0;
}

extern "C" void func_80003DA4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    int32_t var_s0 = 0;
    do {
        const int32_t temp_v0 = 1 << var_s0;
        if (MEM_W(0x74, arg0) & temp_v0) {
            const int32_t temp_a0 = arg0 + var_s0 * 0x30;
            if (MEM_W(0x78, arg0) & temp_v0) {
                frame.call(func_80003C38, temp_a0, arg1 + var_s0 * 0x7C);
            } else {
                frame.call(func_80003C38, temp_a0, 0);
            }
        }
        ++var_s0;
    } while (var_s0 != 2);
    ++MEM_W(0x70, arg0);
}

extern "C" void func_80003E74(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x48);
    int32_t var_s1 = 0;
    do {
        const int32_t temp_s2 = 1 << var_s1;
        if (MEM_W(0x74, arg0) & temp_s2) {
            const int32_t temp_s0 = arg1 + var_s1 * 0x7C;
            frame.call(func_80003CD4, arg0 + var_s1 * 0x30, temp_s0);
            if (!(MEM_W(0x78, arg0) & temp_s2)) {
                MEM_B(0x26, temp_s0) = 0;
                store_float(rdram, temp_s0, 0x20, 0.0f);
                MEM_W(0, temp_s0) &= 0xFF00FFFF;
            }
        }
        ++var_s1;
    } while (var_s1 != 2);
    ++MEM_W(0x70, arg0);
}

extern "C" void func_80003F84(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(4, arg0) = MEM_W(0, arg0) + 4;
}

extern "C" void func_80003F98(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    const int32_t temp_v0 = MEM_W(0, arg0);
    MEM_W(0, temp_v0) = MEM_W(4, arg0) - temp_v0;
    frame.call(func_8006F63C, D_8009A140, MEM_W(4, arg0) - MEM_W(0, arg0), arg0);
}

extern "C" void func_80003FDC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t temp_v0 = MEM_W(0, arg0);
    MEM_W(4, arg0) = temp_v0 + 4;
    MEM_W(8, arg0) = MEM_W(0, temp_v0) + temp_v0;
}

extern "C" void func_80003FFC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80003BB0, arg0);
    frame.call(func_80003F84, arg0 + 0x60);
    MEM_W(0, D_8007DF94) = 1;
}
