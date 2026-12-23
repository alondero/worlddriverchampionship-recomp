#include "drafts.h"

extern "C" void func_800142B4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8001A7D8, arg0, arg1);
    const int32_t temp_a0 = arg0 + 0x30;
    const int32_t sp1C = temp_a0;
    frame.call(func_80019F90, temp_a0);
    frame.call(func_80019D10, temp_a0, temp_a0, arg0);
}

extern "C" void func_800142F8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8001431C, arg0, arg1, arg2, D_8007E6F0);
}

extern "C" void func_8001431C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x38);
    store_float(rdram, arg0, 0xc, 0.0f);
    store_float(rdram, arg0, 0x1c, 0.0f);
    store_float(rdram, arg0, 0x20, load_float(rdram, arg1));
    store_float(rdram, arg0, 0x24, load_float(rdram, arg1, 4));
    store_float(rdram, arg0, 0x2c, 0.0f);
    store_float(rdram, arg0, 0x28, load_float(rdram, arg1, 8));
    store_float(rdram, arg0, 0x30, load_float(rdram, arg3));
    store_float(rdram, arg0, 0x34, load_float(rdram, arg3, 4));
    store_float(rdram, arg0, 0x3c, 1.0f);
    store_float(rdram, arg0, 0x38, load_float(rdram, arg3, 8));
    frame.call(func_8001A280, arg0, arg3, arg2);
    const int32_t temp_s1 = arg0 + 0x10;
    const int32_t temp_a1 = arg0 + 0x20;
    const int32_t sp24 = temp_a1;
    frame.call(func_8001A174, temp_s1, temp_a1, arg0);
    float var_f0 = frame.call_float(wdc_length3, temp_s1);
    float var_f2 = var_f0;
    if (var_f0 == 0.0f) {
        MEM_W(0, arg0) = 0;
        MEM_W(4, arg0) = 0;
        MEM_W(8, arg0) = 0;
        if (load_float(rdram, arg0, 0x20) < 0.5f) {
            MEM_W(0, arg0) = 0x3F800000;
        } else if (load_float(rdram, arg0, 0x24) < 0.5f) {
            MEM_W(4, arg0) = 0x3F800000;
        } else {
            MEM_W(8, arg0) = 0x3F800000;
        }
        frame.call(func_8001A174, temp_s1, sp24, arg0);
        var_f0 = frame.call_float(wdc_length3, temp_s1);
        var_f2 = var_f0;
    }
    if (var_f0 != 0.0f) {
        frame.call(func_8001A100, temp_s1, std::bit_cast<int32_t>(var_f2));
    }
    frame.call(func_8001A174, arg0, temp_s1, sp24);
}

extern "C" void func_80014498(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const float arg1 = ctx->f14.fl;
    const Frame frame(rdram, ctx, 0x70);
    int32_t sp54 = 0, var_s0 = 0, var_v0 = 0;
    float temp_f0 = 0, temp_f0_2 = 0, temp_f0_3 = 0, temp_f0_4 = 0, temp_f24 = 0, temp_f26 = 0, var_f20 = 0, var_f20_2 = 0, var_f22 = 0, var_f24 = 0, var_f30 = 0;
    var_f20 = arg0;
    var_f24 = arg1;
    var_f30 = 0.0f;
    var_v0 = 1;
    if (var_f24 < 0.0f) {
        var_f20 = -var_f20;
        var_f24 = -var_f24;
        var_f30 = 0.0f + load_float(rdram, D_8009A668);
    }
    if (var_f20 < 0.0f) {
        temp_f0 = var_f20;
        var_f20 = var_f24;
        var_f24 = -temp_f0;
        var_f30 += load_float(rdram, D_8009A66C);
    }
    if (var_f20 < var_f24) {
        temp_f0_2 = var_f20;
        var_f20 = var_f24;
        var_f24 = temp_f0_2;
        var_v0 = 0;
        var_f30 += load_float(rdram, D_8009A670);
    }
    sp54 = var_v0;
    temp_f0_3 = frame.call_float(func_80070720, var_f24 * var_f24 + var_f20 * var_f20);
    var_s0 = 0;
    if (temp_f0_3 == 0.0f) {
        ctx->f0.fl = 0.0f;
        return;
    }
    temp_f24 = var_f24 / temp_f0_3;
    var_f22 = load_float(rdram, D_8009A674);
    temp_f26 = load_float(rdram, D_8009A678);
    var_f20_2 = var_f22 * 0.5f;
loop_9:;
    temp_f0_4 = frame.call_float(func_8001A620, var_f22);
    ++var_s0;
    if (temp_f0_4 < temp_f24) {
        if (!(temp_f24 - temp_f0_4 < temp_f26)) {
            var_f22 += var_f20_2;
            goto block_15;
        }
    } else if (temp_f24 < temp_f0_4 && !(temp_f0_4 - temp_f24 < temp_f26)) {
        var_f22 -= var_f20_2;
block_15:;
        var_f20_2 *= 0.5f;
        if (var_s0 != 0x10) {
            goto loop_9;
        }
    }
    if (sp54 != 0) {
        ctx->f0.fl = var_f30 + var_f22;
        return;
    }
    ctx->f0.fl = load_float(rdram, D_8009A67C) - var_f22 + var_f30;
}

extern "C" void func_80014648(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x60);
    frame.call(func_8001A0C8, S32(frame.local(0x3C)), arg2, arg1);
    frame.call(func_8001A0C8, S32(frame.local(0x48)), arg0, arg2);
    frame.call(func_8001A174, S32(frame.local(0x18)), S32(frame.local(0x3C)), S32(frame.local(0x48)));
    if (frame.call_float(func_8001A090, S32(frame.local(0x18)), arg4) < 0.0f) {
        return;
    }
    frame.call(func_8001A0C8, S32(frame.local(0x30)), arg3, arg2);
    frame.call(func_8001A174, S32(frame.local(0x18)), S32(frame.local(0x30)), S32(frame.local(0x48)));
    if (frame.call_float(func_8001A090, S32(frame.local(0x18)), arg4) < 0.0f) {
        return;
    }
    frame.call(func_8001A0C8, S32(frame.local(0x24)), arg1, arg3);
    frame.call(func_8001A0C8, S32(frame.local(0x54)), arg0, arg1);
    frame.call(func_8001A174, S32(frame.local(0x18)), S32(frame.local(0x24)), S32(frame.local(0x54)));
    if (frame.call_float(func_8001A090, S32(frame.local(0x18)), arg4) < 0.0f) {
    }
}

extern "C" void func_8001476C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const Frame frame(rdram, ctx, 0x60);
    frame.call(func_8001A0C8, S32(frame.local(0x3C)), arg2, arg1);
    frame.call(func_8001A0C8, S32(frame.local(0x48)), arg0, arg2);
    frame.call(func_8001A174, S32(frame.local(0x18)), S32(frame.local(0x3C)), S32(frame.local(0x48)));
    const float result1 = frame.call_float(func_8001A090, S32(frame.local(0x18)), arg4);
    if (result1 < arg5) {
        return;
    }
    frame.call(func_8001A0C8, S32(frame.local(0x30)), arg3, arg2);
    frame.call(func_8001A174, S32(frame.local(0x18)), S32(frame.local(0x30)), S32(frame.local(0x48)));
    const float result2 = frame.call_float(func_8001A090, S32(frame.local(0x18)), arg4);
    if (result2 < arg5) {
        return;
    }
    frame.call(func_8001A0C8, S32(frame.local(0x24)), arg1, arg3);
    frame.call(func_8001A0C8, S32(frame.local(0x54)), arg0, arg1);
    frame.call(func_8001A174, S32(frame.local(0x18)), S32(frame.local(0x24)), S32(frame.local(0x54)));
    const float result3 = frame.call_float(func_8001A090, S32(frame.local(0x18)), arg4);
    if (result3 < arg5) {
    }
}

extern "C" void func_80014890(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const Frame frame(rdram, ctx, 0x40);
    frame.call(func_8001A3E8, S32(frame.local(0x28)), arg2, arg1);
    frame.call(func_8001A3E8, S32(frame.local(0x30)), arg0, arg2);
    if (frame.call_float(func_8001A4A0, S32(frame.local(0x28)), S32(frame.local(0x30))) < 0.0f) {
        ctx->r2 = 0;
        return;
    }
    frame.call(func_8001A3E8, S32(frame.local(0x20)), arg3, arg2);
    if (frame.call_float(func_8001A4A0, S32(frame.local(0x20)), S32(frame.local(0x30))) < 0.0f) {
        ctx->r2 = 0;
        return;
    }
    frame.call(func_8001A3E8, S32(frame.local(0x18)), arg1, arg3);
    frame.call(func_8001A3E8, S32(frame.local(0x38)), arg0, arg1);
    int32_t var_v0 = 1;
    if (frame.call_float(func_8001A4A0, S32(frame.local(0x18)), S32(frame.local(0x38))) < 0.0f) {
        var_v0 = 0;
    }
    ctx->r2 = var_v0;
}

extern "C" void func_80014984(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const float arg5 = std::bit_cast<float>(S32(MEM_W(0x14, ctx->r29)));
    const Frame frame(rdram, ctx, 0x60);
    frame.call(func_8001A0C8, S32(frame.local(0x3C)), arg2, arg1);
    frame.call(func_8001A0C8, S32(frame.local(0x48)), arg0, arg2);
    frame.call(func_8001A174, S32(frame.local(0x18)), S32(frame.local(0x3C)), S32(frame.local(0x48)));
    const float result1 = frame.call_float(func_8001A090, S32(frame.local(0x18)), arg4);
    if (result1 < arg5) {
        return;
    }
    frame.call(func_8001A0C8, S32(frame.local(0x30)), arg3, arg2);
    frame.call(func_8001A174, S32(frame.local(0x18)), S32(frame.local(0x30)), S32(frame.local(0x48)));
    const float result2 = frame.call_float(func_8001A090, S32(frame.local(0x18)), arg4);
    if (result2 < arg5) {
        return;
    }
    frame.call(func_8001A0C8, S32(frame.local(0x24)), arg1, arg3);
    frame.call(func_8001A0C8, S32(frame.local(0x54)), arg0, arg1);
    frame.call(func_8001A174, S32(frame.local(0x18)), S32(frame.local(0x24)), S32(frame.local(0x54)));
    const float result3 = frame.call_float(func_8001A090, S32(frame.local(0x18)), arg4);
    if (result3 < arg5) {
    }
}

extern "C" void func_80014AA8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    float var_f14 = 0, var_f14_3 = 0, var_f20_2 = 0, var_f20_4 = 0;
    const float temp_f0 = load_float(rdram, arg1);
    const float temp_f2 = load_float(rdram, arg0);
    if (temp_f0 < temp_f2) {
        var_f14 = temp_f2;
    } else {
        var_f14 = temp_f0;
    }
    const float sp24 = load_float(rdram, arg2);
    const float sp20 = load_float(rdram, arg3);
    float var_f20 = sp20;
    if (sp24 < sp20) {
        var_f20 = sp24;
    }
    if (var_f14 < var_f20) {
        ctx->r2 = 0;
        return;
    }
    float var_f14_2 = sp20;
    if (sp20 < sp24) {
        var_f14_2 = sp24;
    }
    if (temp_f2 < temp_f0) {
        var_f20_2 = temp_f2;
    } else {
        var_f20_2 = temp_f0;
    }
    if (var_f14_2 < var_f20_2) {
        ctx->r2 = 0;
        return;
    }
    const float temp_f18 = load_float(rdram, arg1, 4);
    const float temp_f16 = load_float(rdram, arg0, 4);
    if (temp_f18 < temp_f16) {
        var_f14_3 = temp_f16;
    } else {
        var_f14_3 = temp_f18;
    }
    const float temp_f12 = load_float(rdram, arg2, 4);
    const float sp10 = load_float(rdram, arg3, 4);
    float var_f20_3 = sp10;
    if (temp_f12 < sp10) {
        var_f20_3 = temp_f12;
    }
    if (var_f14_3 < var_f20_3) {
        ctx->r2 = 0;
        return;
    }
    float var_f14_4 = sp10;
    if (sp10 < temp_f12) {
        var_f14_4 = temp_f12;
    }
    if (temp_f16 < temp_f18) {
        var_f20_4 = temp_f16;
    } else {
        var_f20_4 = temp_f18;
    }
    const float sp2C = temp_f0;
    const float sp28 = temp_f2;
    if (var_f14_4 < var_f20_4) {
        ctx->r2 = 0;
        return;
    }
    const float temp_f0_2 = temp_f18 - temp_f16;
    float sp1C = temp_f18;
    const float temp_f2_2 = sp2C - sp28;
    const float temp_f8 = (sp24 - sp28) * temp_f0_2 - temp_f2_2 * (temp_f12 - temp_f16);
    const float sp3C = temp_f8;
    const float temp_f4 = (sp20 - sp28) * temp_f0_2 - temp_f2_2 * (sp10 - temp_f16);
    const float sp38 = temp_f4;
    if (temp_f8 != 0.0f) {
        sp1C = temp_f18;
        if (temp_f4 != 0.0f) {
            sp1C = temp_f18;
            if (temp_f8 * temp_f4 > 0.0f) {
                ctx->r2 = 0;
                return;
            }
        }
    }
    const float temp_f0_3 = sp10 - temp_f12;
    const float temp_f2_3 = sp20 - sp24;
    const float temp_f18_2 = (sp28 - sp24) * temp_f0_3 - temp_f2_3 * (temp_f16 - temp_f12);
    const float temp_f4_2 = (sp2C - sp24) * temp_f0_3 - temp_f2_3 * (sp1C - temp_f12);
    const float sp30 = temp_f4_2;
    if (temp_f18_2 != 0.0f && temp_f4_2 != 0.0f && temp_f18_2 * temp_f4_2 > 0.0f) {
        ctx->r2 = 0;
        return;
    }
    int32_t var_v0 = 1;
    if (sp3C == sp38) {
        var_v0 = 2;
    }
    ctx->r2 = var_v0;
}

extern "C" void func_80014D60(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    float var_f12 = 0, var_f12_2 = 0, var_f20 = 0, var_f20_2 = 0;
    const float temp_f0 = load_float(rdram, arg1);
    const float temp_f2 = load_float(rdram, arg0);
    if (temp_f0 < temp_f2) {
        var_f12 = temp_f2;
    } else {
        var_f12 = temp_f0;
    }
    const float temp_f16 = load_float(rdram, arg2);
    const float temp_f18 = load_float(rdram, arg3);
    if (temp_f16 < temp_f18) {
        var_f20 = temp_f16;
    } else {
        var_f20 = temp_f18;
    }
    if (var_f12 < var_f20) {
        ctx->r2 = 0;
        return;
    }
    if (temp_f18 < temp_f16) {
        var_f12_2 = temp_f16;
    } else {
        var_f12_2 = temp_f18;
    }
    if (temp_f2 < temp_f0) {
        var_f20_2 = temp_f2;
    } else {
        var_f20_2 = temp_f0;
    }
    if (var_f12_2 < var_f20_2) {
        ctx->r2 = 0;
        return;
    }
    const float sp20 = load_float(rdram, arg1, 4);
    float var_f12_3 = sp20;
    const float sp1C = load_float(rdram, arg0, 4);
    if (sp20 < sp1C) {
        var_f12_3 = sp1C;
    }
    const float temp_f14 = load_float(rdram, arg2, 4);
    const float sp14 = load_float(rdram, arg3, 4);
    float var_f20_3 = sp14;
    if (temp_f14 < sp14) {
        var_f20_3 = temp_f14;
    }
    if (var_f12_3 < var_f20_3) {
        ctx->r2 = 0;
        return;
    }
    float var_f12_4 = sp14;
    float var_f20_4 = sp20;
    if (sp14 < temp_f14) {
        var_f12_4 = temp_f14;
    }
    if (sp1C < sp20) {
        var_f20_4 = sp1C;
    }
    const float sp30 = temp_f0;
    const float sp2C = temp_f2;
    const float sp28 = temp_f16;
    const float sp24 = temp_f18;
    if (var_f12_4 < var_f20_4) {
        ctx->r2 = 0;
        return;
    }
    const float temp_f0_2 = sp20 - sp1C;
    const float temp_f2_2 = sp30 - sp2C;
    const float temp_f12 = (sp28 - sp2C) * temp_f0_2 - temp_f2_2 * (temp_f14 - sp1C);
    const float temp_f16_2 = (sp24 - sp2C) * temp_f0_2 - temp_f2_2 * (sp14 - sp1C);
    if (temp_f12 != 0.0f && temp_f16_2 != 0.0f && temp_f12 * temp_f16_2 > 0.0f) {
        ctx->r2 = 0;
        return;
    }
    const float temp_f0_3 = sp14 - temp_f14;
    const float temp_f2_3 = sp24 - sp28;
    const float temp_f8 = (sp2C - sp28) * temp_f0_3 - temp_f2_3 * (sp1C - temp_f14);
    const float sp44 = temp_f8;
    const float temp_f10 = (sp30 - sp28) * temp_f0_3 - temp_f2_3 * (sp20 - temp_f14);
    const float sp40 = temp_f10;
    if (temp_f8 != 0.0f && temp_f10 != 0.0f && temp_f8 * temp_f10 > 0.0f) {
        ctx->r2 = 0;
        return;
    }
    const float temp_f2_4 = temp_f12 - temp_f16_2;
    float var_f0 = temp_f2_4;
    if (temp_f12 == temp_f16_2) {
        ctx->r2 = 2;
        return;
    }
    float var_f14 = temp_f12;
    if (temp_f2_4 < 0.0f) {
        var_f0 = -temp_f2_4;
        var_f14 = -temp_f12;
    }
    store_float(rdram, arg4, 0, var_f14 / var_f0);
    ctx->r2 = 1;
}

extern "C" void func_80015108(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    MEM_W(0, D_8007E700) = arg0;
}

extern "C" void func_80015118(uint8_t* rdram, recomp_context* ctx) {
    const int32_t temp_v0 = (MEM_W(0, D_8007E700) * 0x41A7) & 0x07FFFFFF;
    MEM_W(0, D_8007E700) = temp_v0;
    ctx->r2 = temp_v0;
}

extern "C" void func_80015170(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    int32_t arg4 = MEM_W(0x10, ctx->r29);
    int32_t arg5 = MEM_W(0x14, ctx->r29);
    int32_t arg6 = MEM_W(0x18, ctx->r29);
    const int32_t arg7 = MEM_W(0x1c, ctx->r29);
    const Frame frame(rdram, ctx, 0x68);
    float var_f2_2 = 0, var_f2_3 = 0, var_f2_4 = 0;
    int32_t var_s0 = arg2;
    int32_t var_s1 = arg1;
    int32_t var_s2 = arg3;
    float var_f0 = load_float(rdram, var_s0, 4);
    float var_f2 = load_float(rdram, var_s1, 4);
    const int32_t temp_a2 = arg4;
    const int32_t temp_v0 = var_s1;
    if (var_f0 < var_f2) {
        var_s1 = var_s0;
        var_s0 = temp_v0;
        var_f0 = load_float(rdram, var_s0, 4);
        var_f2 = load_float(rdram, var_s1, 4);
        arg4 = arg5;
        arg5 = temp_a2;
    }
    int32_t var_a1 = arg5;
    int32_t var_a2 = arg4;
    const int32_t temp_v0_2 = var_s0;
    if (load_float(rdram, var_s2, 4) < var_f0) {
        var_s0 = var_s2;
        var_s2 = temp_v0_2;
        const int32_t temp_v0_3 = var_a1;
        var_a1 = arg6;
        arg6 = temp_v0_3;
        var_f0 = load_float(rdram, var_s0, 4);
    }
    const int32_t temp_v0_4 = var_s1;
    if (var_f0 < var_f2) {
        var_s1 = var_s0;
        var_s0 = temp_v0_4;
        const int32_t temp_v0_5 = var_a2;
        var_a2 = var_a1;
        var_a1 = temp_v0_5;
        var_f0 = load_float(rdram, var_s0, 4);
    }
    const float temp_f14 = load_float(rdram, arg0, 4);
    if (var_f0 <= temp_f14) {
        const int32_t temp_v0_6 = var_s1;
        if (var_f0 != load_float(rdram, var_s2, 4)) {
            var_s1 = var_s2;
            var_s2 = temp_v0_6;
            const int32_t temp_v0_7 = var_a2;
            var_a2 = arg6;
            arg6 = temp_v0_7;
        }
    }
    const float temp_f2 = load_float(rdram, var_s1, 4);
    const float temp_f12 = var_f0 - temp_f2;
    const float temp_f16 = temp_f14 - temp_f2;
    if (temp_f12 < -0.000009953976f || temp_f12 > 0.000009953976f) {
        var_f2_2 = temp_f16 / temp_f12;
    } else {
        var_f2_2 = 0.0f;
    }
    arg4 = var_a2;
    store_float(rdram, frame.local(0x44), 0, var_f2_2);
    store_float(rdram, frame.local(0x38), 0, temp_f16);
    frame.call(func_8001A1C4, S32(frame.local(0x58)), var_a1, var_a2, var_f2_2);
    const float temp_f0 = load_float(rdram, var_s1);
    const float temp_f12_2 = load_float(rdram, var_s2, 4) - load_float(rdram, var_s1, 4);
    const float temp_f18 = temp_f0 + (load_float(rdram, var_s0) - temp_f0) * load_float(rdram, frame.local(0x44));
    if (temp_f12_2 < -0.000009953976f || temp_f12_2 > 0.000009953976f) {
        var_f2_3 = load_float(rdram, frame.local(0x38)) / temp_f12_2;
    } else {
        var_f2_3 = 0.0f;
    }
    store_float(rdram, frame.local(0x44), 0, var_f2_3);
    store_float(rdram, frame.local(0x40), 0, temp_f18);
    frame.call(func_8001A1C4, S32(frame.local(0x4C)), arg6, arg4, var_f2_3);
    const float temp_f0_2 = load_float(rdram, var_s1);
    const float temp_f14_2 = temp_f0_2 + (load_float(rdram, var_s2) - temp_f0_2) * load_float(rdram, frame.local(0x44)) - load_float(rdram, frame.local(0x40));
    if (temp_f14_2 < -0.000009953976f || temp_f14_2 > 0.000009953976f) {
        var_f2_4 = (load_float(rdram, arg0) - load_float(rdram, frame.local(0x40))) / temp_f14_2;
    } else {
        var_f2_4 = 0.0f;
    }
    frame.call(func_8001A1C4, arg7, S32(frame.local(0x4C)), S32(frame.local(0x58)), var_f2_4);
}

extern "C" void func_800153F4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const int32_t arg7 = MEM_W(0x1c, ctx->r29);
    const Frame frame(rdram, ctx, 0x58);
    store_float(rdram, frame.local(0x34), 0, float(MEM_BU(0, arg4)));
    const int32_t temp_t8 = MEM_BU(1, arg4);
    float var_f16 = float(temp_t8);
    if (temp_t8 < 0) {
        var_f16 += 4294967296.0f;
    }
    store_float(rdram, frame.local(0x38), 0, var_f16);
    const int32_t temp_t9 = MEM_BU(2, arg4);
    float var_f8 = float(temp_t9);
    if (temp_t9 < 0) {
        var_f8 += 4294967296.0f;
    }
    store_float(rdram, frame.local(0x3C), 0, var_f8);
    const int32_t temp_t1 = MEM_BU(0, arg5);
    float var_f18 = float(temp_t1);
    if (temp_t1 < 0) {
        var_f18 += 4294967296.0f;
    }
    store_float(rdram, frame.local(0x40), 0, var_f18);
    const int32_t temp_t2 = MEM_BU(1, arg5);
    float var_f6 = float(temp_t2);
    if (temp_t2 < 0) {
        var_f6 += 4294967296.0f;
    }
    store_float(rdram, frame.local(0x44), 0, var_f6);
    const int32_t temp_t3 = MEM_BU(2, arg5);
    float var_f16_2 = float(temp_t3);
    if (temp_t3 < 0) {
        var_f16_2 += 4294967296.0f;
    }
    store_float(rdram, frame.local(0x48), 0, var_f16_2);
    const int32_t temp_t5 = MEM_BU(0, arg6);
    float var_f8_2 = float(temp_t5);
    if (temp_t5 < 0) {
        var_f8_2 += 4294967296.0f;
    }
    store_float(rdram, frame.local(0x4C), 0, var_f8_2);
    const int32_t temp_t7 = MEM_BU(1, arg6);
    float var_f18_2 = float(temp_t7);
    if (temp_t7 < 0) {
        var_f18_2 += 4294967296.0f;
    }
    store_float(rdram, frame.local(0x50), 0, var_f18_2);
    const int32_t temp_t8_2 = MEM_BU(2, arg6);
    float var_f6_2 = float(temp_t8_2);
    if (temp_t8_2 < 0) {
        var_f6_2 += 4294967296.0f;
    }
    store_float(rdram, frame.local(0x54), 0, var_f6_2);
    frame.call(func_80015170, arg0, arg1, arg2, arg3, S32(frame.local(0x34)), S32(frame.local(0x40)), S32(frame.local(0x4C)), S32(frame.local(0x28)));
    MEM_B(0, arg7) = int8_t(TRUNC_W_S(load_float(rdram, frame.local(0x28))));
    MEM_B(1, arg7) = int8_t(TRUNC_W_S(load_float(rdram, frame.local(0x2C))));
    MEM_B(2, arg7) = int8_t(TRUNC_W_S(load_float(rdram, frame.local(0x30))));
}

extern "C" void func_800155C0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const Frame frame(rdram, ctx, 0xa0);
    int32_t var_a1_2 = 0, var_a1 = 0;
    const int32_t temp_a2 = arg1 + arg2 * 0x18 + 0x28;
    MEM_W(0, frame.local(0x20)) = temp_a2;
    frame.call(func_8001A0C8, S32(frame.local(0x80)), arg0, temp_a2);
    const int32_t temp_a1 = MEM_W(0, frame.local(0x20)) + 0x18;
    if (load_float(rdram, frame.local(0x80)) != 0.0f || load_float(rdram, frame.local(0x84)) != 0.0f || load_float(rdram, frame.local(0x88)) != 0.0f) {
        MEM_W(0, frame.local(0x18)) = temp_a1;
        frame.call(func_8001A0C8, S32(frame.local(0x8C)), temp_a1, MEM_W(0, frame.local(0x20)));
        const float temp_f2 = load_float(rdram, MEM_W(0, frame.local(0x20)), 0xc);
        if (temp_f2 != 0.0f) {
            if (arg2 != 0) {
                var_a1 = MEM_W(0, frame.local(0x20)) - 0x18;
            } else {
                const int32_t temp_v0 = MEM_W(4, arg1);
                var_a1 = temp_v0 + MEM_W(8, temp_v0) * 0x18 + 0x10;
            }
            store_float(rdram, frame.local(0x9C), 0, temp_f2);
            frame.call(func_8001A500, S32(frame.local(0x5C)), var_a1, var_a1 + 0x18);
            frame.call(func_8001A108, S32(frame.local(0x50)), S32(frame.local(0x8C)), load_float(rdram, frame.local(0x9C)));
            if (arg2 < MEM_W(8, arg1) - 1) {
                var_a1_2 = MEM_W(0, frame.local(0x18));
            } else {
                var_a1_2 = MEM_W(0, arg1) + 0x28;
            }
            frame.call(func_8001A500, S32(frame.local(0x44)), var_a1_2, var_a1_2 + 0x18);
            frame.call(func_8001A360, S32(frame.local(0x44)), S32(frame.local(0x50)));
            frame.call(func_8001A520, S32(frame.local(0x44)));
            frame.call(func_8001A360, S32(frame.local(0x5C)), S32(frame.local(0x50)));
            frame.call(func_8001A520, S32(frame.local(0x5C)));
            frame.call(func_8001A3E8, S32(frame.local(0x74)), arg0, MEM_W(0, frame.local(0x18)));
            store_float(rdram, frame.local(0x24), 0, frame.call_float(func_8001A480, S32(frame.local(0x50)), S32(frame.local(0x5C))));
            store_float(rdram, frame.local(0x28), 0, frame.call_float(func_8001A480, S32(frame.local(0x74)), S32(frame.local(0x44))));
            store_float(rdram, frame.local(0x2C), 0, frame.call_float(func_8001A480, S32(frame.local(0x50)), S32(frame.local(0x44))));
            const float result1 = frame.call_float(func_8001A480, S32(frame.local(0x80)), S32(frame.local(0x5C)));
            const float temp_f2_2 = load_float(rdram, frame.local(0x9C)) / (1.0f - load_float(rdram, frame.local(0x28)) * load_float(rdram, frame.local(0x24)) / (result1 * load_float(rdram, frame.local(0x2C))));
            const int32_t temp_cond = temp_f2_2 < 0.0f;
            store_float(rdram, frame.local(0x98), 0, temp_f2_2);
            store_float(rdram, arg5, 0, temp_f2_2);
            if (temp_cond) {
                store_float(rdram, arg3, 0, frame.call_float(wdc_length3, S32(frame.local(0x80))));
                store_float(rdram, arg4, 0, 0.0f);
                frame.call(func_80019F60, arg6, MEM_W(0, frame.local(0x20)));
            } else if (load_float(rdram, frame.local(0x9C)) < temp_f2_2) {
                store_float(rdram, arg3, 0, frame.call_float(wdc_distance3, arg0, MEM_W(0, frame.local(0x18))));
                store_float(rdram, arg4, 0, load_float(rdram, frame.local(0x9C)));
                frame.call(func_80019F60, arg6, MEM_W(0, frame.local(0x18)));
            } else {
                frame.call(func_8001A174, S32(frame.local(0x30)), S32(frame.local(0x8C)), S32(frame.local(0x80)));
                frame.call(func_8001A174, S32(frame.local(0x30)), S32(frame.local(0x30)), S32(frame.local(0x8C)));
                frame.call(func_8001A2AC, S32(frame.local(0x30)));
                store_float(rdram, arg3, 0, frame.call_float(func_8001A090, S32(frame.local(0x30)), S32(frame.local(0x80))));
                store_float(rdram, arg4, 0, load_float(rdram, frame.local(0x98)));
                frame.call(func_8001A04C, arg6, MEM_W(0, frame.local(0x20)), S32(frame.local(0x50)), load_float(rdram, frame.local(0x98)));
            }
        } else {
            store_float(rdram, arg3, 0, frame.call_float(wdc_length3, S32(frame.local(0x80))));
            store_float(rdram, arg4, 0, 0.0f);
            store_float(rdram, arg5, 0, 0.0f);
            frame.call(func_80019F60, arg6, MEM_W(0, frame.local(0x20)));
        }
    } else {
        store_float(rdram, arg3, 0, 0.0f);
        store_float(rdram, arg4, 0, 0.0f);
        store_float(rdram, arg5, 0, 0.0f);
        frame.call(func_80019F60, arg6, MEM_W(0, frame.local(0x20)));
    }
}

extern "C" void func_800158FC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const int32_t arg6 = MEM_W(0x18, ctx->r29);
    const Frame frame(rdram, ctx, 0xb0);
    float var_f20 = 0, var_f22 = 0;
    int32_t temp_s0 = 0, temp_s1 = 0, temp_s1_2 = 0, var_s0 = 0, var_s1 = 0, temp_v0 = 0, var_s2 = 0, var_s3 = 0, var_s4 = 0, var_s5 = 0, var_s6 = 0;
    MEM_W(0, frame.local(0xA0)) = 0;
    MEM_W(0, frame.local(0x98)) = 0;
    MEM_W(0, D_800B12C0) = arg1;
    MEM_W(0, D_800B16C0) = arg2;
    var_s1 = S32(D_800B16C0);
    var_s0 = S32(D_800B12C0);
    var_s2 = MEM_W(0, D_800B12C0);
    var_s4 = MEM_W(0, D_800B16C0);
    var_f20 = 0.0f;
    var_f22 = 0.0f;
    var_s6 = 0;
    var_s3 = 0;
    var_s5 = 0;
loop_1:;
    frame.call(func_800155C0, arg0, var_s2, var_s4, S32(frame.local(0x88)), S32(frame.local(0x90)), S32(frame.local(0x8C)), S32(frame.local(0x7C)));
    if (MEM_W(0, frame.local(0xA0)) == 0 || load_float(rdram, frame.local(0x88)) < var_f20) {
        var_f20 = load_float(rdram, frame.local(0x88));
        var_f22 = load_float(rdram, frame.local(0x90));
        MEM_W(0, frame.local(0xA0)) = MEM_W(0, var_s0);
        MEM_W(0, frame.local(0x98)) = MEM_W(0, var_s1);
        frame.call(func_80019F60, S32(frame.local(0x70)), S32(frame.local(0x7C)));
    }
    if (load_float(rdram, frame.local(0x8C)) < 0.0f) {
        if (var_s6 == 1) {
            var_s3 = 0;
        }
        temp_v0 = var_s3 * 4;
        if (var_s3 == 0) {
            var_s6 = 2;
            if (!(var_s5 & 2)) {
                var_s5 |= 2;
                goto block_10;
            }
        } else {
block_10:;
            temp_s1 = S32(S32(D_800B16C0) + var_s3 * 4);
            if (MEM_W(0, temp_s1) == 0) {
                ++var_s3;
                var_s1 = temp_s1 + 4;
                if (var_s3 != 0x100) {
                    var_s0 = S32(D_800B12C0) + (temp_v0 + 4);
                    var_s2 = MEM_W(4, MEM_W(-4, var_s0));
                    MEM_W(0, var_s0) = var_s2;
                    MEM_W(4, temp_s1) = MEM_W(8, var_s2) - 1;
                    goto block_27;
                }
            } else {
                ++var_s3;
                var_s1 = temp_s1 + 4;
                if (var_s3 != 0x100) {
                    var_s0 = S32(D_800B12C0) + (temp_v0 + 4);
                    var_s2 = MEM_W(-4, var_s0);
                    MEM_W(4, temp_s1) = MEM_W(-4, var_s1) - 1;
                    MEM_W(0, var_s0) = var_s2;
                    goto block_27;
                }
            }
        }
    } else if (load_float(rdram, MEM_W(0, var_s0) + MEM_W(0, var_s1) * 0x18, 0x34) < load_float(rdram, frame.local(0x8C))) {
        if (var_s6 == 2) {
            var_s3 = 0;
        }
        if (var_s3 == 0) {
            var_s6 = 1;
            if (!(var_s5 & 1)) {
                var_s5 |= 1;
                goto block_21;
            }
        } else {
block_21:;
            temp_s0 = S32(S32(D_800B12C0) + var_s3 * 4);
            temp_s1_2 = S32(S32(D_800B16C0) + var_s3 * 4);
            if (MEM_W(0, temp_s1_2) + 1 == MEM_W(8, MEM_W(0, temp_s0))) {
                ++var_s3;
                var_s0 = temp_s0 + 4;
                var_s1 = temp_s1_2 + 4;
                if (var_s3 != 0x100) {
                    MEM_W(4, temp_s1_2) = 0;
                    MEM_W(4, temp_s0) = MEM_W(0, MEM_W(-4, var_s0));
                    goto block_26;
                }
            } else {
                ++var_s3;
                var_s0 = temp_s0 + 4;
                var_s1 = temp_s1_2 + 4;
                if (var_s3 != 0x100) {
                    MEM_W(4, temp_s1_2) = MEM_W(-4, var_s1) + 1;
                    MEM_W(4, temp_s0) = MEM_W(-4, var_s0);
block_26:;
                    var_s2 = MEM_W(0, var_s0);
block_27:;
                    if (var_s2 != MEM_W(0, D_800B12C0) || MEM_W(0, var_s1) != MEM_W(0, D_800B16C0)) {
                        var_s4 = MEM_W(0, var_s1);
                        goto loop_1;
                    }
                }
            }
        }
    }
    MEM_W(0, arg3) = MEM_W(0, frame.local(0xA0));
    MEM_W(0, arg4) = MEM_W(0, frame.local(0x98));
    store_float(rdram, arg5, 0, var_f22);
    frame.call(func_80019F60, arg6, S32(frame.local(0x70)));
}

extern "C" void func_80015C04(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t arg3 = ctx->r7;
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const Frame frame(rdram, ctx, 0x60);
    const int32_t temp_t1 = MEM_W(0, arg0);
    if (temp_t1 != 0) {
        const int32_t temp_a2 = MEM_W(4, arg0);
        const int32_t temp_v0 = MEM_W(8, temp_a2) + MEM_HU(0, temp_t1) * 0x14;
        int32_t var_t0 = MEM_HU(0x10, temp_v0);
        const int32_t temp_t8 = MEM_HU(0x12, temp_v0);
        MEM_W(0, frame.local(0x48)) = temp_t8;
        if (var_t0 == 0xFFFF) {
            const int32_t temp_v0_2 = MEM_W(0x18, temp_a2) + temp_t8 * 4;
            var_t0 = MEM_HU(0, temp_v0_2);
            MEM_W(0, frame.local(0x48)) = MEM_HU(2, temp_v0_2);
        }
        frame.call(func_800158FC, arg0 + 0x78, MEM_W(0, MEM_W(0x4c, MEM_W(0, D_800821B0)) + var_t0 * 4), MEM_W(0, frame.local(0x48)), S32(frame.local(0x34)), S32(frame.local(0x48)), S32(frame.local(0x30)), S32(frame.local(0x38)));
        if (MEM_W(0, frame.local(0x34)) != 0) {
            MEM_W(0, arg1) = MEM_W(0, frame.local(0x34));
            MEM_W(0, arg3) = MEM_W(0, frame.local(0x48));
            store_float(rdram, arg2, 0, load_float(rdram, frame.local(0x30)));
            frame.call(func_80019F60, arg4, S32(frame.local(0x38)));
        }
    }
}

extern "C" void func_80015D0C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const Frame frame(rdram, ctx, 0x40);
    const float temp_f20 = arg2 * arg2;
    const float temp_f22 = temp_f20 * arg2;
    const float temp_f0 = 3.0f * temp_f20;
    const float sp2C = temp_f0;
    frame.call(func_8001A148, arg1, arg0, 2.0f * temp_f22 - temp_f0 + 1.0f);
    frame.call(func_8001A040, arg1, arg0 + 0xC, std::bit_cast<int32_t>(-2.0f * temp_f22 + temp_f0));
    frame.call(func_8001A040, arg1, arg0 + 0x18, std::bit_cast<int32_t>(temp_f22 - 2.0f * temp_f20 + arg2));
    frame.call(func_8001A040, arg1, arg0 + 0x24, std::bit_cast<int32_t>(temp_f22 - temp_f20));
}

extern "C" void func_80015DEC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const Frame frame(rdram, ctx, 0x38);
    if (arg2 < load_float(rdram, D_8009A680)) {
        if (load_float(rdram, D_8009A684) < arg2) {
            frame.call(func_80015D0C, arg0, S32(frame.local(0x2C)), 0.0f);
            frame.call(func_80015D0C, arg0, S32(frame.local(0x20)), 2.0f * arg2);
            goto block_9;
        }
        frame.call(func_80019F60, arg1, arg0 + 0x18);
        return;
    }
    if (load_float(rdram, D_8009A688) < arg2) {
        if (arg2 < load_float(rdram, D_8009A68C)) {
            frame.call(func_80015D0C, arg0, S32(frame.local(0x2C)), 2.0f * arg2 - 1.0f);
            frame.call(func_80015D0C, arg0, S32(frame.local(0x20)), 1.0f);
            goto block_9;
        }
        frame.call(func_80019F60, arg1, arg0 + 0x24);
        return;
    }
    frame.call(func_80015D0C, arg0, S32(frame.local(0x2C)), arg2 - load_float(rdram, D_8009A680));
    frame.call(func_80015D0C, arg0, S32(frame.local(0x20)), arg2 + load_float(rdram, D_8009A690));
block_9:;
    frame.call(func_8001A0C8, arg1, S32(frame.local(0x20)), S32(frame.local(0x2C)));
}

extern "C" void func_80015F5C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x98);
    float result1 = 0;
    int32_t var_s0 = 0;
    int32_t var_a3 = arg5;
    if (var_a3 == -1) {
        var_a3 = MEM_W(0, arg1);
    }
    if (arg2 + 1 < var_a3) {
        var_s0 = arg1 + arg2 * 0x10 + 4;
        const int32_t temp_t1 = var_s0 + 0x10;
        MEM_W(0, frame.local(0x24)) = temp_t1;
        MEM_W(0, frame.local(0x90)) = temp_t1;
    } else {
        var_s0 = arg1 + arg2 * 0x10 + 4;
        MEM_W(0, frame.local(0x24)) = var_s0 + 0x10;
        MEM_W(0, frame.local(0x90)) = var_s0;
    }
    if (arg4 < arg2) {
        MEM_W(0, frame.local(0x8C)) = var_s0 - 0x10;
    } else {
        MEM_W(0, frame.local(0x8C)) = var_s0;
    }
    if (MEM_W(0, frame.local(0x8C)) == var_s0 && (result1 = frame.call_float(func_8001A22C, arg1 + MEM_W(0, arg1) * 0x10 + 4, var_s0), result1 < load_float(rdram, D_8009A694))) {
        MEM_W(0, frame.local(0x8C)) = arg1 + MEM_W(0, arg1) * 0x10 - 0xC;
    }
    if (MEM_W(0, frame.local(0x90)) == var_s0) {
        const int32_t temp_a0 = arg1 + 4;
        MEM_W(0, frame.local(0x28)) = temp_a0;
        const float result2 = frame.call_float(func_8001A22C, temp_a0, MEM_W(0, frame.local(0x24)));
        if (result2 < load_float(rdram, D_8009A698)) {
            MEM_W(0, frame.local(0x90)) = temp_a0;
        }
    }
    frame.call(func_8001A0C8, S32(frame.local(0x74)), MEM_W(0, frame.local(0x8C)) + 0x10, MEM_W(0, frame.local(0x8C)));
    frame.call(func_8001A0C8, S32(frame.local(0x80)), MEM_W(0, frame.local(0x24)), var_s0);
    frame.call(func_8001A0C8, S32(frame.local(0x50)), MEM_W(0, frame.local(0x90)) + 0x10, MEM_W(0, frame.local(0x90)));
    frame.call(func_8001A2AC, S32(frame.local(0x74)));
    frame.call(func_8001A2AC, S32(frame.local(0x80)));
    frame.call(func_8001A2AC, S32(frame.local(0x50)));
    if (MEM_W(0, frame.local(0x8C)) != var_s0) {
        frame.call(func_8001A1C0, S32(frame.local(0x74)), S32(frame.local(0x74)), S32(frame.local(0x80)));
    }
    if (var_s0 != MEM_W(0, frame.local(0x90))) {
        frame.call(func_8001A1C0, S32(frame.local(0x80)), S32(frame.local(0x80)), S32(frame.local(0x50)));
    }
    store_float(rdram, frame.local(0x30), 0, frame.call_float(wdc_length3, S32(frame.local(0x74))));
    const float result3 = frame.call_float(wdc_length3, S32(frame.local(0x74)));
    frame.call(func_8001A140, S32(frame.local(0x74)), std::bit_cast<int32_t>(load_float(rdram, var_s0, 0xc) / (result3 * load_float(rdram, frame.local(0x30)))));
    store_float(rdram, frame.local(0x30), 0, frame.call_float(wdc_length3, S32(frame.local(0x80))));
    const float result4 = frame.call_float(wdc_length3, S32(frame.local(0x80)));
    frame.call(func_8001A140, S32(frame.local(0x80)), std::bit_cast<int32_t>(load_float(rdram, var_s0, 0xc) / (result4 * load_float(rdram, frame.local(0x30)))));
    frame.call(func_80019F60, S32(frame.local(0x5C)), var_s0);
    frame.call(func_80019F60, S32(frame.local(0x68)), MEM_W(0, frame.local(0x24)));
    frame.call(func_80015D0C, S32(frame.local(0x5C)), S32(frame.local(0x44)), arg3);
    frame.call(func_80015DEC, S32(frame.local(0x5C)), S32(frame.local(0x38)), arg3);
    frame.call(func_8001A2AC, S32(frame.local(0x38)));
    frame.call(func_800142F8, arg0, D_8007E6E0, S32(frame.local(0x38)));
    frame.call(func_80019F60, arg0 + 0x30, S32(frame.local(0x44)));
    MEM_W(0x40, arg0) = arg1;
    MEM_W(0x44, arg0) = arg2;
    store_float(rdram, arg0, 0x48, arg3);
}

extern "C" void func_8001620C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const Frame frame(rdram, ctx, 0x90);
    int32_t var_s0 = 0, var_a3 = 0;
    if (arg2 + 1 < MEM_W(8, arg1)) {
        var_s0 = arg1 + arg2 * 0x18 + 0x28;
        const int32_t temp_t1 = var_s0 + 0x18;
        MEM_W(0, frame.local(0x28)) = temp_t1;
        MEM_W(0, frame.local(0x88)) = temp_t1;
    } else {
        var_s0 = arg1 + arg2 * 0x18 + 0x28;
        MEM_W(0, frame.local(0x88)) = MEM_W(0, arg1) + 0x28;
        MEM_W(0, frame.local(0x28)) = var_s0 + 0x18;
    }
    if (arg2 > 0) {
        var_a3 = var_s0 - 0x18;
    } else {
        const int32_t temp_v0 = MEM_W(4, arg1);
        var_a3 = temp_v0 + MEM_W(8, temp_v0) * 0x18 + 0x10;
    }
    MEM_W(0, frame.local(0x84)) = var_a3;
    frame.call(func_8001A0C8, S32(frame.local(0x6C)), var_a3 + 0x18, var_a3);
    frame.call(func_8001A0C8, S32(frame.local(0x78)), MEM_W(0, frame.local(0x28)), var_s0);
    frame.call(func_8001A0C8, S32(frame.local(0x48)), MEM_W(0, frame.local(0x88)) + 0x18, MEM_W(0, frame.local(0x88)));
    if (MEM_W(0, frame.local(0x84)) != var_s0) {
        frame.call(func_8001A1C0, S32(frame.local(0x6C)), S32(frame.local(0x6C)), S32(frame.local(0x78)));
    }
    if (var_s0 != MEM_W(0, frame.local(0x88))) {
        frame.call(func_8001A1C0, S32(frame.local(0x78)), S32(frame.local(0x78)), S32(frame.local(0x48)));
    }
    frame.call(func_8001A2AC, S32(frame.local(0x6C)));
    frame.call(func_8001A2AC, S32(frame.local(0x78)));
    frame.call(func_8001A140, S32(frame.local(0x6C)), MEM_W(0xc, var_s0));
    frame.call(func_8001A140, S32(frame.local(0x78)), MEM_W(0xc, var_s0));
    frame.call(func_80019F60, S32(frame.local(0x54)), var_s0);
    frame.call(func_80019F60, S32(frame.local(0x60)), MEM_W(0, frame.local(0x28)));
    frame.call(func_80015D0C, S32(frame.local(0x54)), S32(frame.local(0x3C)), arg3);
    frame.call(func_80015DEC, S32(frame.local(0x54)), S32(frame.local(0x30)), arg3);
    frame.call(func_8001A2AC, S32(frame.local(0x30)));
    frame.call(func_800142F8, arg0, D_8007E6E0, S32(frame.local(0x30)));
    frame.call(func_80019F60, arg0 + 0x30, S32(frame.local(0x3C)));
    MEM_W(0x40, arg0) = arg1;
    MEM_W(0x44, arg0) = arg2;
    store_float(rdram, arg0, 0x48, arg3);
}

extern "C" void func_800163E8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_a2 = MEM_W(0x44, arg0);
    int32_t var_a1 = MEM_W(0x40, arg0);
    int32_t var_v0 = var_a1 + var_a2 * 0x18;
    float var_f0 = load_float(rdram, var_v0, 0x34);
    float var_f12 = arg1 + var_f0 * load_float(rdram, arg0, 0x48);
    if (var_f12 < 0.0f) {
        do {
            if (var_a2 == 0) {
                var_a1 = MEM_W(4, var_a1);
                var_a2 = MEM_W(8, var_a1);
                var_v0 = var_a1 + var_a2 * 0x18;
            }
            var_f0 = load_float(rdram, var_v0, 0x1c);
            var_a2 -= 1;
            var_v0 -= 0x18;
            var_f12 += var_f0;
        } while (var_f12 < 0.0f);
    }
    if (var_f0 < var_f12) {
        do {
            ++var_a2;
            var_f12 -= var_f0;
            var_v0 += 0x18;
            if (var_a2 == MEM_W(8, var_a1)) {
                var_a1 = MEM_W(0, var_a1);
                var_a2 = 0;
                var_v0 = var_a1;
            }
            var_f0 = load_float(rdram, var_v0, 0x34);
        } while (var_f0 < var_f12);
    }
    frame.call(func_8001620C, arg0, var_a1, var_a2, var_f12 / var_f0);
}

extern "C" void func_800164D4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x38);
    int32_t var_v0 = MEM_W(8, arg0);
    float var_f20 = 0.0f;
    int32_t var_s1 = 0;
    int32_t var_s0 = arg0;
    if (var_v0 > 0) {
        int32_t var_s2 = arg0 + 0x28;
        int32_t var_s3 = arg0 + 0x40;
        do {
            const float temp_f0 = frame.call_float(wdc_distance3, var_s2, var_s3);
            store_float(rdram, var_s0, 0x34, temp_f0);
            store_float(rdram, var_s0, 0x38, var_f20);
            var_v0 = MEM_W(8, arg0);
            ++var_s1;
            var_s0 += 0x18;
            var_s2 += 0x18;
            var_s3 += 0x18;
            var_f20 += temp_f0;
        } while (var_s1 < var_v0);
    }
    store_float(rdram, arg0 + var_v0 * 0x18, 0x34, 0.0f);
    store_float(rdram, arg0 + MEM_W(8, arg0) * 0x18, 0x38, var_f20);
    store_float(rdram, arg0, 0xc, var_f20);
}

extern "C" void func_8001659C(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(func_8002FCF0, arg0, arg1);
    frame.call(func_8002FCF0, arg0 + 4, arg1);
    frame.call(func_8002FCF0, arg0 + 0x24, arg1);
    if (MEM_W(0x1c, arg0) != 0) {
        frame.call(func_8002FD08, arg0 + 0x20, arg1);
    }
    frame.call(func_800164D4, arg0);
}

extern "C" void func_80016608(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002FCF0, arg0, arg1);
    frame.call(func_8002FCF0, arg0 + 4, arg1);
}

extern "C" void func_80016650(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    float var_f12 = 0, var_f12_2 = 0, var_f14 = 0, var_f18 = 0;
    const float temp_f14 = load_float(rdram, arg0, 0x264);
    const float temp_f2 = (load_float(rdram, arg0, 0x3c) + load_float(rdram, arg0, 0x38)) * 0.5f;
    const float temp_f12 = load_float(rdram, arg0 + MEM_W(0x240, arg0) * 4, 0x248);
    const float temp_f16 = temp_f12 * (temp_f2 * temp_f14);
    if (temp_f16 > 0.0f) {
        var_f18 = temp_f16;
    } else {
        var_f18 = -temp_f16;
    }
    if (load_float(rdram, D_8009A6A0) < var_f18) {
        int32_t var_v0 = -1;
        const float temp_f16_2 = load_float(rdram, D_8009A6A4) / (temp_f12 * temp_f14);
        if (temp_f16_2 > 0.0f) {
            var_f12 = temp_f16_2;
        } else {
            var_f12 = -temp_f16_2;
        }
        if (var_f12 > 0.0f) {
            if (temp_f16_2 > 0.0f) {
                var_f14 = temp_f16_2;
            } else {
                var_f14 = -temp_f16_2;
            }
        } else {
            if (temp_f16_2 > 0.0f) {
                var_f12_2 = temp_f16_2;
            } else {
                var_f12_2 = -temp_f16_2;
            }
            var_f14 = -var_f12_2;
        }
        if (temp_f2 > 0.0f) {
            var_v0 = 1;
        }
        const float temp_f0 = float(var_v0) * var_f14;
        store_float(rdram, arg0, 0x3c, temp_f0);
        store_float(rdram, arg0, 0x38, temp_f0);
    }
}

extern "C" void func_80016780(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    int32_t var_v0 = MEM_W(0x240, arg0);
    store_float(rdram, arg0, 0x370, 0.0f);
    if (var_v0 != -1 && (arg1 == 0 || !(MEM_W(0, arg1) & 0x20000) || var_v0 != 0)) {
        if (MEM_BU(0xcf8, arg0) & 1) {
            if (S32(frame.call(func_80003658, arg1, 0x100000)) != 0) {
                const int32_t temp_v0 = MEM_W(0x240, arg0);
                if (float(temp_v0) < load_float(rdram, arg0, 0x23c) - 1.0f) {
                    MEM_W(0x240, arg0) = temp_v0 + 1;
                }
            }
            if (S32(frame.call(func_80003658, arg1, 0x200000)) != 0) {
                const int32_t temp_v0_2 = MEM_W(0x240, arg0);
                if (temp_v0_2 > 0) {
                    MEM_W(0x240, arg0) = temp_v0_2 - 1;
                }
            }
        } else {
            const float temp_f0 = (load_float(rdram, arg0, 0x3c) + load_float(rdram, arg0, 0x38)) * 0.5f;
            if (float(var_v0) < load_float(rdram, arg0, 0x23c) - 1.0f) {
                const int32_t temp_t4 = var_v0 + 1;
                if (load_float(rdram, arg0 + var_v0 * 4, 0x268) * load_float(rdram, D_8009A6A8) < temp_f0) {
                    MEM_W(0x240, arg0) = temp_t4;
                    var_v0 = temp_t4;
                }
            }
            if (var_v0 > 0 && temp_f0 < load_float(rdram, arg0 + var_v0 * 4, 0x264) * load_float(rdram, D_8009A6AC)) {
                MEM_W(0x240, arg0) = var_v0 - 1;
            }
        }
        frame.call(func_80016650, arg0);
    }
}

extern "C" void func_80016910(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    float var_f0 = 0, var_f14 = 0, var_f14_2 = 0, var_f14_3 = 0, var_f14_4 = 0, var_f14_5 = 0, var_f14_6 = 0, var_f16 = 0, var_f16_2 = 0, var_f16_3 = 0, var_f16_4 = 0, var_f16_5 = 0;
    if (arg0 > 0.0f) {
        var_f0 = arg0;
    } else {
        var_f0 = -arg0;
    }
    if (var_f0 < load_float(rdram, D_8009A6B0)) {
        ctx->f0.fl = load_float(rdram, D_8009A6B4);
        return;
    }
    if (arg0 == 1.0f) {
        ctx->f0.fl = 0.0f;
        return;
    }
    if (arg0 == -1.0f) {
        ctx->f0.fl = load_float(rdram, D_8009A6B8);
        return;
    }
    if (arg0 < 0.0f) {
        var_f14 = 1.0f;
        var_f16 = 1.0f - 2.0f * (arg0 * arg0);
    } else {
        var_f14 = 0.0f;
        var_f16 = 2.0f * (arg0 * arg0) - 1.0f;
    }
    if (var_f16 < 0.0f) {
        var_f14_2 = 1.0f;
        var_f16_2 = 1.0f - 2.0f * (var_f16 * var_f16);
    } else {
        var_f14_2 = 0.0f;
        var_f16_2 = 2.0f * (var_f16 * var_f16) - 1.0f;
    }
    float var_f0_2 = var_f16_2;
    int32_t var_v0 = 2;
    float var_f2 = 1.0f / float(4) * var_f14_2 + (1.0f / float(2) * var_f14 + 0.0f);
    do {
        if (var_f16_2 < 0.0f) {
            var_f14_3 = 1.0f;
            var_f16_3 = 1.0f - 2.0f * (var_f0_2 * var_f0_2);
        } else {
            var_f14_3 = 0.0f;
            var_f16_3 = 2.0f * (var_f0_2 * var_f0_2) - 1.0f;
        }
        if (var_f16_3 < 0.0f) {
            var_f14_4 = 1.0f;
            var_f16_4 = 1.0f - 2.0f * (var_f16_3 * var_f16_3);
        } else {
            var_f14_4 = 0.0f;
            var_f16_4 = 2.0f * (var_f16_3 * var_f16_3) - 1.0f;
        }
        if (var_f16_4 < 0.0f) {
            var_f14_5 = 1.0f;
            var_f16_5 = 1.0f - 2.0f * (var_f16_4 * var_f16_4);
        } else {
            var_f14_5 = 0.0f;
            var_f16_5 = 2.0f * (var_f16_4 * var_f16_4) - 1.0f;
        }
        const float temp_f2 = 1.0f / float(2 << (var_v0 + 2)) * var_f14_5 + (1.0f / float(2 << (var_v0 + 1)) * var_f14_4 + (1.0f / float(2 << var_v0) * var_f14_3 + var_f2));
        if (var_f16_5 < 0.0f) {
            var_f14_6 = 1.0f;
            var_f16_2 = 1.0f - 2.0f * (var_f16_5 * var_f16_5);
        } else {
            var_f14_6 = 0.0f;
            var_f16_2 = 2.0f * (var_f16_5 * var_f16_5) - 1.0f;
        }
        const float temp_f4 = 1.0f / float(2 << (var_v0 + 3));
        var_v0 += 4;
        var_f0_2 = var_f16_2;
        var_f2 = temp_f4 * var_f14_6 + temp_f2;
    } while (var_v0 != 0x1A);
    ctx->f0.fl = load_float(rdram, D_8009A6BC) * var_f2;
}

extern "C" void func_80016B90(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const float arg1 = std::bit_cast<float>(S32(ctx->r5));
    const int32_t arg2 = ctx->r6;
    const Frame frame(rdram, ctx, 0x58);
    float var_f0 = 0, var_f14 = 0, var_f2_2 = 0;
    frame.call(func_80019D98, S32(frame.local(0x44)), arg0 + 0x18, arg0 + 0x188);
    frame.call(func_8001A2B0, S32(frame.local(0x38)), S32(frame.local(0x44)));
    float temp_f2 = load_float(rdram, frame.local(0x44)) * load_float(rdram, D_8009A6C0);
    if (temp_f2 < 0.0f) {
        var_f14 = 0.5f;
    } else if (temp_f2 >= 140.0f) {
        var_f14 = load_float(rdram, D_8009A6C4);
    } else {
        const int32_t temp_f6 = TRUNC_W_S(temp_f2 * load_float(rdram, D_8009A6C8));
        const int32_t temp_v1 = temp_f6 * 4 + S32(D_8007E710);
        const float temp_f0 = load_float(rdram, temp_v1);
        var_f14 = (load_float(rdram, temp_v1, 4) - temp_f0) * ((temp_f2 - float(temp_f6) * 10.0f) * load_float(rdram, D_8009A6C8)) + temp_f0;
    }
    float var_f14_2 = var_f14 * load_float(rdram, arg0, 0x348);
    if (arg2 != 0) {
        var_f14_2 *= 1.5f;
    }
    store_float(rdram, frame.local(0x34), 0, var_f14_2);
    const float temp_f0_2 = frame.call_float(func_80016910, load_float(rdram, frame.local(0x38)));
    float var_f2 = temp_f0_2;
    if (load_float(rdram, frame.local(0x48)) < 0.0f) {
        var_f2 = -temp_f0_2;
    }
    if (var_f2 > 0.0f) {
        if (arg1 > 0.0f) {
            var_f2_2 = -var_f14_2;
        } else {
            const float temp_f0_3 = var_f2 * 0.5f;
            if (var_f14_2 < temp_f0_3) {
                var_f2_2 = temp_f0_3;
            } else {
                var_f2_2 = var_f14_2;
            }
            if (!(var_f2_2 < 0.5f)) {
                var_f2_2 = 0.5f;
            }
        }
    } else if (arg1 > 0.0f) {
        const float temp_f12 = -var_f14_2;
        const float temp_f0_4 = var_f2 * 0.5f;
        if (temp_f0_4 < temp_f12) {
            var_f2_2 = temp_f0_4;
        } else {
            var_f2_2 = temp_f12;
        }
        if (!(var_f2_2 > -0.5f)) {
            var_f2_2 = -0.5f;
        }
    } else {
        var_f2_2 = var_f14_2;
    }
    if (arg1 > 0.0f) {
        var_f0 = arg1;
    } else {
        var_f0 = -arg1;
    }
    store_float(rdram, arg0, 0x228, var_f2_2 * var_f0);
}

extern "C" void func_80016DD8(uint8_t* rdram, recomp_context* ctx) {
    int32_t arg0 = ctx->r4;
    arg0 = 0;
    ++MEM_W(0, D_8007E750);
}

extern "C" void func_80017144(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_800194F0, arg0);
}

extern "C" void func_800173A8(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    float var_f0 = 0, var_f2 = 0;
    frame.call(func_80019EC4, arg0 + 0x14, arg0 + 0xD2C, 0x40);
    frame.call(func_80017164, arg0);
    int32_t var_v1 = 0;
    do {
        const int32_t temp_a1 = var_v1 * 2;
        const float temp_f0 = load_float(rdram, arg0 + temp_a1 * 4, 0xbd4);
        int32_t var_a0 = 0;
        if (temp_f0 > 0.0f) {
            var_f2 = temp_f0;
        } else {
            var_f2 = -temp_f0;
        }
        if (var_f2 < 10.0f) {
            var_f0 = 0.0f;
        } else {
            var_f0 = load_float(rdram, arg0 + var_v1 * 4, 0xef8);
        }
        const float temp_f0_2 = var_f0 * 0.5f - load_float(rdram, D_8009A6EC);
        if (temp_f0_2 > 0.0f && MEM_BU(0xcdc, arg0 + temp_a1) != 0 && MEM_BU(0xcdc, arg0 + var_v1 * 4) != 0) {
            var_a0 = TRUNC_W_S(temp_f0_2 * load_float(rdram, D_8009A6E8));
            if (var_a0 >= 0x100) {
                var_a0 = 0xFF;
            }
        }
        ++var_v1;
        const int32_t temp_v0 = arg0 + temp_a1 * 0x84;
        MEM_W(0x104, temp_v0) = var_a0;
        MEM_W(0x188, temp_v0) = var_a0;
    } while (var_v1 != 2);
    const int32_t temp_a0 = arg0 + 0xBA4;
    frame.call(func_8001BB7C, temp_a0, 4, temp_a0, D_8007E754, arg0 + 0x36C, arg0 + 0x35C);
    frame.call(func_80019F60, arg0 + 0x360, arg0 + 0xED4);
    MEM_W(0x2f4, arg0) = MEM_W(0xe40, arg0);
    MEM_W(0x2f8, arg0) = MEM_W(0xe54, arg0);
}

extern "C" void func_80017530(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    float var_f2 = 0;
    if (arg2 == -1) {
        float var_f2_2 = load_float(rdram, arg1, 0xcf4);
        if (var_f2_2 < load_float(rdram, D_8009A704)) {
            var_f2_2 = load_float(rdram, D_8009A704);
        }
        float var_f2_3 = var_f2_2 + (arg3 * (load_float(rdram, arg1, 0x288) * var_f2_2 * var_f2_2 + (load_float(rdram, arg1, 0x280) + load_float(rdram, arg1, 0x284) * var_f2_2)) - 120.0f) / 7.5f;
        if (var_f2_3 < load_float(rdram, D_8009A704)) {
            var_f2_3 = load_float(rdram, D_8009A704);
        }
        if (load_float(rdram, D_8009A708) < var_f2_3) {
            var_f2_3 = load_float(rdram, D_8009A708);
        }
        store_float(rdram, arg1, 0xcf4, var_f2_3);
        ctx->f0.fl = 0.0f;
        return;
    }
    const int32_t temp_v0 = arg1 + arg2 * 4;
    const float temp_f0 = load_float(rdram, temp_v0, 0x248) * (arg0 * load_float(rdram, arg1, 0x264));
    if (temp_f0 > 0.0f) {
        var_f2 = temp_f0;
    } else {
        var_f2 = -temp_f0;
    }
    if (var_f2 < load_float(rdram, D_8009A70C)) {
        float var_f12 = load_float(rdram, D_8009A70C) / load_float(rdram, arg1, 0xcf4) * load_float(rdram, D_8009A710);
        if (load_float(rdram, D_8009A714) < var_f12) {
            var_f12 = 1.0f;
        }
        var_f2 = load_float(rdram, D_8009A70C) / var_f12 * arg3;
        if (load_float(rdram, D_8009A718) < var_f2) {
            var_f2 = load_float(rdram, D_8009A718);
        }
        if (var_f2 < load_float(rdram, D_8009A70C)) {
            var_f2 = load_float(rdram, D_8009A70C);
        }
        store_float(rdram, arg1, 0xcf4, var_f2);
        if (var_f2 < load_float(rdram, D_8009A71C)) {
            var_f2 = load_float(rdram, D_8009A71C);
        }
    } else {
        store_float(rdram, arg1, 0xcf4, var_f2);
    }
    ctx->f0.fl = arg3 * ((load_float(rdram, arg1, 0x288) * var_f2 * var_f2 + (load_float(rdram, arg1, 0x280) + load_float(rdram, arg1, 0x284) * var_f2)) * (load_float(rdram, arg1, 0x264) * load_float(rdram, temp_v0, 0x248)));
}

extern "C" void func_80017720(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    float var_f12 = arg0;
    if (var_f12 < 1.0f) {
        var_f12 = 1.0f;
    }
    if (var_f12 > 1000.0f) {
        var_f12 = 1000.0f;
    }
    ctx->f0.fl = 25.0f * var_f12;
}

extern "C" void func_80017770(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    ctx->f0.fl = arg0 - arg0 * arg0 * arg0 * load_float(rdram, D_8009A78C);
}

extern "C" void func_80017794(uint8_t* rdram, recomp_context* ctx) {
    const float arg0 = ctx->f12.fl;
    const float temp_f2 = arg0 * arg0;
    ctx->f0.fl = 1.0f - temp_f2 * 0.5f + temp_f2 * temp_f2 * load_float(rdram, D_8009A790);
}

extern "C" void func_800177D0(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    int32_t var_a3 = arg0;
    int32_t var_v1 = arg4;
    int32_t var_a2 = arg1;
    int32_t var_v0 = 4;
    float var_f16 = load_float(rdram, var_a3);
    float var_f18 = load_float(rdram, var_a2) * arg3;
    if (4 != 0x10) {
        do {
            var_v0 += 4;
            var_v1 += 0x10;
            var_a2 += 0x10;
            store_float(rdram, var_v1, -0x10, var_f18 + var_f16);
            const float temp_f10 = load_float(rdram, var_a3, 4);
            var_a3 += 0x10;
            store_float(rdram, var_v1, -0xc, load_float(rdram, var_a2, -0xc) * arg3 + temp_f10);
            store_float(rdram, var_v1, -8, load_float(rdram, var_a2, -8) * arg3 + load_float(rdram, var_a3, -8));
            store_float(rdram, var_v1, -4, load_float(rdram, var_a2, -4) * arg3 + load_float(rdram, var_a3, -4));
            var_f16 = load_float(rdram, var_a3);
            var_f18 = load_float(rdram, var_a2) * arg3;
        } while (var_v0 != 0x10);
    }
    const int32_t temp_v1 = var_v1 + 0x10;
    const int32_t temp_a2 = var_a2 + 0x10;
    const int32_t temp_a3 = var_a3 + 0x10;
    store_float(rdram, temp_v1, -0x10, var_f18 + var_f16);
    store_float(rdram, temp_v1, -0xc, load_float(rdram, temp_a2, -0xc) * arg3 + load_float(rdram, temp_a3, -0xc));
    store_float(rdram, temp_v1, -8, load_float(rdram, temp_a2, -8) * arg3 + load_float(rdram, temp_a3, -8));
    store_float(rdram, temp_v1, -4, load_float(rdram, temp_a2, -4) * arg3 + load_float(rdram, temp_a3, -4));
}

extern "C" void func_800178C4(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0xf8);
    int32_t var_v0 = arg1;
    const float temp_f2 = 0.75f * arg3;
    int32_t var_v1 = arg0;
    int32_t var_a2 = S32(frame.local(0x28)) + 4;
    float var_f18 = load_float(rdram, var_v0) * temp_f2;
    float var_f16 = load_float(rdram, var_v1);
    if (U32(var_a2) < U32(S32(frame.local(0x68)))) {
        do {
            var_a2 += 4;
            var_v0 += 4;
            store_float(rdram, var_a2, -8, var_f18 + var_f16);
            var_f16 = load_float(rdram, var_v1, 4);
            var_v1 += 4;
            var_f18 = load_float(rdram, var_v0) * temp_f2;
        } while (U32(var_a2) < U32(S32(frame.local(0x68))));
    }
    store_float(rdram, var_a2, -4, var_f18 + var_f16);
    frame.call(LOOKUP_FUNC(arg5), arg2 + temp_f2, S32(frame.local(0x28)), S32(frame.local(0x68)));
    const float temp_f2_2 = load_float(rdram, D_8009A794);
    const float temp_f0 = load_float(rdram, D_8009A798);
    int32_t var_v0_2 = arg1;
    int32_t var_v1_2 = arg0;
    int32_t var_a1 = arg4;
    int32_t var_a0 = S32(frame.local(0x68)) + 0x10;
    float var_f18_2 = temp_f0 * load_float(rdram, frame.local(0x68));
    float var_f16_2 = temp_f2_2 * load_float(rdram, var_v0_2);
    if (var_a0 != S32(frame.local(0xA8))) {
        do {
            const float temp_f10 = load_float(rdram, var_v1_2);
            var_a0 += 0x10;
            var_v0_2 += 0x10;
            var_v1_2 += 0x10;
            var_a1 += 0x10;
            store_float(rdram, var_a1, -0x10, temp_f10 + (var_f18_2 + var_f16_2) * arg3);
            store_float(rdram, var_a1, -0xc, load_float(rdram, var_v1_2, -0xc) + (temp_f0 * load_float(rdram, var_a0, -0x1c) + temp_f2_2 * load_float(rdram, var_v0_2, -0xc)) * arg3);
            store_float(rdram, var_a1, -8, load_float(rdram, var_v1_2, -8) + (temp_f0 * load_float(rdram, var_a0, -0x18) + temp_f2_2 * load_float(rdram, var_v0_2, -8)) * arg3);
            store_float(rdram, var_a1, -4, load_float(rdram, var_v1_2, -4) + (temp_f0 * load_float(rdram, var_a0, -0x14) + temp_f2_2 * load_float(rdram, var_v0_2, -4)) * arg3);
            var_f18_2 = temp_f0 * load_float(rdram, var_a0, -0x10);
            var_f16_2 = temp_f2_2 * load_float(rdram, var_v0_2);
        } while (var_a0 != S32(frame.local(0xA8)));
    }
    const int32_t temp_v0 = var_v0_2 + 0x10;
    const int32_t temp_v1 = var_v1_2 + 0x10;
    const int32_t temp_a1 = var_a1 + 0x10;
    store_float(rdram, temp_a1, -0x10, load_float(rdram, var_v1_2) + (var_f18_2 + var_f16_2) * arg3);
    store_float(rdram, temp_a1, -0xc, load_float(rdram, temp_v1, -0xc) + (temp_f0 * load_float(rdram, var_a0, -0xc) + temp_f2_2 * load_float(rdram, temp_v0, -0xc)) * arg3);
    store_float(rdram, temp_a1, -8, load_float(rdram, temp_v1, -8) + (temp_f0 * load_float(rdram, var_a0, -8) + temp_f2_2 * load_float(rdram, temp_v0, -8)) * arg3);
    store_float(rdram, temp_a1, -4, load_float(rdram, temp_v1, -4) + (temp_f0 * load_float(rdram, var_a0, -4) + temp_f2_2 * load_float(rdram, temp_v0, -4)) * arg3);
}

extern "C" void func_80017B14(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x100);
    const float temp_f2 = 0.5f * arg3;
    int32_t var_a2 = arg1;
    const float temp_f16 = arg3 * load_float(rdram, D_8009A79C);
    int32_t var_v1 = arg0;
    int32_t var_a3 = S32(frame.local(0x30)) + 4;
    float var_f18 = load_float(rdram, var_a2) * temp_f2;
    float var_f12 = load_float(rdram, var_v1);
    if (U32(var_a3) < U32(S32(frame.local(0x70)))) {
        do {
            var_a3 += 4;
            var_a2 += 4;
            store_float(rdram, var_a3, -8, var_f18 + var_f12);
            var_f12 = load_float(rdram, var_v1, 4);
            var_v1 += 4;
            var_f18 = load_float(rdram, var_a2) * temp_f2;
        } while (U32(var_a3) < U32(S32(frame.local(0x70))));
    }
    store_float(rdram, var_a3, -4, var_f18 + var_f12);
    const float temp_f12 = arg2 + temp_f2;
    store_float(rdram, frame.local(0xF4), 0, temp_f2);
    store_float(rdram, frame.local(0x28), 0, temp_f12);
    store_float(rdram, frame.local(0xF0), 0, temp_f16);
    frame.call(LOOKUP_FUNC(arg5), temp_f12, S32(frame.local(0x30)), S32(frame.local(0x70)));
    const float temp_f0 = load_float(rdram, frame.local(0xF4));
    const float temp_f12_2 = load_float(rdram, frame.local(0x28));
    const float temp_f16_2 = load_float(rdram, frame.local(0xF0));
    int32_t var_a3_2 = S32(frame.local(0x30));
    int32_t var_v1_2 = arg0;
    int32_t var_a0 = S32(frame.local(0x70)) + 4;
    float var_f18_2 = load_float(rdram, frame.local(0x70)) * temp_f0;
    if (U32(var_a0) < U32(S32(frame.local(0xB0)))) {
        do {
            const float temp_f8 = load_float(rdram, var_a0);
            var_a0 += 4;
            const float temp_f10 = var_f18_2 + load_float(rdram, var_v1_2);
            var_f18_2 = temp_f8 * temp_f0;
            var_a3_2 += 4;
            store_float(rdram, var_a3_2, -4, temp_f10);
            var_v1_2 += 4;
        } while (U32(var_a0) < U32(S32(frame.local(0xB0))));
    }
    const int32_t temp_a3 = var_a3_2 + 4;
    store_float(rdram, temp_a3, -4, var_f18_2 + load_float(rdram, var_v1_2));
    store_float(rdram, frame.local(0xF0), 0, temp_f16_2);
    frame.call(LOOKUP_FUNC(arg5), temp_f12_2, S32(frame.local(0x30)), S32(frame.local(0xB0)));
    const float temp_f16_3 = load_float(rdram, frame.local(0xF0));
    int32_t var_a3_3 = S32(frame.local(0x30));
    int32_t var_v1_3 = arg0;
    int32_t var_a0_2 = S32(frame.local(0x70));
    int32_t var_v0 = S32(frame.local(0xB0)) + 4;
    float var_f18_3 = load_float(rdram, var_v0, -4);
    if (U32(var_v0) < U32(S32(frame.local(0xF0)))) {
        do {
            const float temp_f12_3 = var_f18_3 * arg3;
            var_v0 += 4;
            const float temp_f8_2 = var_f18_3 + load_float(rdram, var_a0_2);
            var_f18_3 = load_float(rdram, var_v0, -4);
            var_a3_3 += 4;
            const float temp_f10_2 = temp_f12_3 + load_float(rdram, var_v1_3);
            store_float(rdram, var_v0, -8, temp_f8_2);
            var_v1_3 += 4;
            var_a0_2 += 4;
            store_float(rdram, var_a3_3, -4, temp_f10_2);
        } while (U32(var_v0) < U32(S32(frame.local(0xF0))));
    }
    const int32_t temp_a3_2 = var_a3_3 + 4;
    const float temp_f10_3 = var_f18_3 * arg3 + load_float(rdram, var_v1_3);
    store_float(rdram, var_v0, -4, var_f18_3 + load_float(rdram, var_a0_2));
    store_float(rdram, temp_a3_2, -4, temp_f10_3);
    store_float(rdram, frame.local(0xF0), 0, temp_f16_3);
    frame.call(LOOKUP_FUNC(arg5), arg2 + arg3, S32(frame.local(0x30)), S32(frame.local(0x70)));
    const float temp_f16_4 = load_float(rdram, frame.local(0xF0));
    int32_t var_a2_2 = arg1;
    int32_t var_v1_4 = arg0;
    int32_t var_a0_3 = S32(frame.local(0x70));
    int32_t var_v0_2 = S32(frame.local(0xB0));
    int32_t var_a1 = arg4;
    do {
        const float temp_f18 = 2.0f * load_float(rdram, var_v0_2);
        const float temp_f10_4 = load_float(rdram, var_v1_4);
        var_v0_2 += 0x10;
        const float temp_f12_4 = load_float(rdram, var_a2_2) + load_float(rdram, var_a0_3);
        var_a2_2 += 0x10;
        var_v1_4 += 0x10;
        var_a0_3 += 0x10;
        var_a1 += 0x10;
        store_float(rdram, var_a1, -0x10, (temp_f18 + temp_f12_4) * temp_f16_4 + temp_f10_4);
        store_float(rdram, var_a1, -0xc, (2.0f * load_float(rdram, var_v0_2, -0xc) + (load_float(rdram, var_a2_2, -0xc) + load_float(rdram, var_a0_3, -0xc))) * temp_f16_4 + load_float(rdram, var_v1_4, -0xc));
        store_float(rdram, var_a1, -8, (2.0f * load_float(rdram, var_v0_2, -8) + (load_float(rdram, var_a2_2, -8) + load_float(rdram, var_a0_3, -8))) * temp_f16_4 + load_float(rdram, var_v1_4, -8));
        store_float(rdram, var_a1, -4, (2.0f * load_float(rdram, var_v0_2, -4) + (load_float(rdram, var_a2_2, -4) + load_float(rdram, var_a0_3, -4))) * temp_f16_4 + load_float(rdram, var_v1_4, -4));
    } while (var_v0_2 != S32(frame.local(0xF0)));
}

extern "C" void func_80017DEC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const float arg2 = std::bit_cast<float>(S32(ctx->r6));
    const float arg3 = std::bit_cast<float>(S32(ctx->r7));
    const int32_t arg4 = MEM_W(0x10, ctx->r29);
    const int32_t arg5 = MEM_W(0x14, ctx->r29);
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0, D_8007E76C) == 1) {
        frame.call(func_800177D0, arg0, arg1, std::bit_cast<int32_t>(arg2), arg3, arg4, arg5);
        return;
    }
    if (MEM_W(0, D_8007E76C) != 0) {
        frame.call(func_800178C4, arg0, arg1, arg2, arg3, arg4, arg5);
        return;
    }
    if (load_float(rdram, D_8007E768) < load_float(rdram, D_8009A7A0)) {
        frame.call(func_80017B14, arg0, arg1, arg2, arg3, arg4, arg5);
        return;
    }
    frame.call(func_800178C4, arg0, arg1, arg2, arg3, arg4, arg5);
}

extern "C" void func_80017ECC(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t arg2 = ctx->r6;
    const int32_t temp_v1 = MEM_W(0, D_8007E764) + arg2 * 0xC;
    if (MEM_BU(0x138, MEM_W(0, D_8007E764) + arg2) != 0) {
        const float temp_f0 = -load_float(rdram, MEM_W(0, D_8007E764) + arg2 * 4, 0x88) * (load_float(rdram, D_800B1AC8) + load_float(rdram, arg0, 0x24) * load_float(rdram, temp_v1, 0x9c) - load_float(rdram, arg0, 0x28) * load_float(rdram, temp_v1, 0x98));
        store_float(rdram, arg1, 8, load_float(rdram, arg1, 8) + temp_f0);
        store_float(rdram, arg1, 0xc, load_float(rdram, arg1, 0xc) + load_float(rdram, temp_v1, 0x9c) * temp_f0);
        store_float(rdram, arg1, 0x10, load_float(rdram, arg1, 0x10) + -load_float(rdram, temp_v1, 0x98) * temp_f0);
        ctx->f0.fl = temp_f0;
        return;
    }
    ctx->f0.fl = 0.0f;
}

extern "C" void func_80017F80(uint8_t* rdram, recomp_context* ctx) {
    const int32_t arg0 = ctx->r4;
    const int32_t arg1 = ctx->r5;
    const int32_t temp_v1 = MEM_W(0, D_8007E764) + arg1;
    const int32_t temp_t1 = MEM_W(0, D_8007E764) + arg1 * 4;
    if (MEM_BU(0x138, temp_v1) != 0) {
        float var_f0 = load_float(rdram, temp_t1, 0xf8);
        const int32_t temp_a0 = MEM_W(0, D_8007E764) + arg1 * 0xC;
        const int32_t temp_t0 = arg0 + 0xC;
        if (var_f0 > 0.5f) {
            var_f0 = 0.5f;
        }
        float var_f2 = load_float(rdram, temp_t1, 0x78) * var_f0 + 0.25f * load_float(rdram, MEM_W(0, D_8007E764), 0x13c) * load_float(rdram, D_8009A7A4);
        if (var_f2 < 1.0f) {
            var_f2 = 1.0f;
            MEM_B(0x138, temp_v1) = 0U;
        }
        store_float(rdram, arg0, 8, load_float(rdram, arg0, 8) + var_f2);
        store_float(rdram, arg0, 0xc, load_float(rdram, arg0, 0xc) + load_float(rdram, temp_a0, 0x9c) * var_f2);
        store_float(rdram, temp_t0, 4, load_float(rdram, temp_t0, 4) + -load_float(rdram, temp_a0, 0x98) * var_f2);
        ctx->f0.fl = var_f2;
        return;
    }
    ctx->f0.fl = 1.0f;
}
