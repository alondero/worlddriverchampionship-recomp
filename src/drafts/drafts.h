#pragma once
// Drafts: verified control flow without recovered meaning.
//
// Each function in this directory replaces one ROM function and agreed with it
// in the automatic oracle (tests/oracle); verification.txt records how far.
// They were structured from the machine code by m2c and rewritten mechanically
// to this port's guest-memory conventions, so names such as D_8007D728 and
// temp_v0 carry no knowledge. No player links them. Recovering one means
// giving it names, types and an owner in src/, a scenario in
// tests/test_recovered_rom.cpp and an entry in decompilation.toml, and
// removing it here. See docs/decompilation.md.
#include "guest_call.h"
#include "guest_memory.h"

#include <cmath>

using namespace wdc::guest;

extern "C" {
void __osDisableInt_recomp(uint8_t*, recomp_context*);
void __osInitialize_common_recomp(uint8_t*, recomp_context*);
void __osRestoreInt_recomp(uint8_t*, recomp_context*);
void __ull_to_f_recomp(uint8_t*, recomp_context*);
void func_8006F0F4(uint8_t*, recomp_context*);
void func_8006FAE0(uint8_t*, recomp_context*);
void func_8006FBB0(uint8_t*, recomp_context*);
void func_80071640(uint8_t*, recomp_context*);
void func_800719A8(uint8_t*, recomp_context*);
void func_80071AA8(uint8_t*, recomp_context*);
void func_80073A70(uint8_t*, recomp_context*);
void func_800741D0(uint8_t*, recomp_context*);
void func_80074A90(uint8_t*, recomp_context*);
void func_80074B60(uint8_t*, recomp_context*);
void func_80074EF0(uint8_t*, recomp_context*);
void func_8007555C(uint8_t*, recomp_context*);
void func_8007565C(uint8_t*, recomp_context*);
void func_800756A4(uint8_t*, recomp_context*);
void func_800756B4(uint8_t*, recomp_context*);
void func_80075840(uint8_t*, recomp_context*);
void func_80075980(uint8_t*, recomp_context*);
void func_800759D0(uint8_t*, recomp_context*);
void func_80075A14(uint8_t*, recomp_context*);
void func_80075A40(uint8_t*, recomp_context*);
void func_80075DB0(uint8_t*, recomp_context*);
void func_80075DE0(uint8_t*, recomp_context*);
void func_80076058(uint8_t*, recomp_context*);
void func_80076770(uint8_t*, recomp_context*);
void func_800767C0(uint8_t*, recomp_context*);
void func_80076804(uint8_t*, recomp_context*);
void func_80076FD0(uint8_t*, recomp_context*);
void func_80076FE0(uint8_t*, recomp_context*);
void func_80076FF0(uint8_t*, recomp_context*);
void func_80077000(uint8_t*, recomp_context*);
void func_80077050(uint8_t*, recomp_context*);
void func_800770A0(uint8_t*, recomp_context*);
void func_80077100(uint8_t*, recomp_context*);
void func_80077160(uint8_t*, recomp_context*);
void func_800778A0(uint8_t*, recomp_context*);
void func_800778E0(uint8_t*, recomp_context*);
void func_80077970(uint8_t*, recomp_context*);
void func_80077A84(uint8_t*, recomp_context*);
void func_80077B44(uint8_t*, recomp_context*);
void func_80078B5C(uint8_t*, recomp_context*);
void func_80079904(uint8_t*, recomp_context*);
void func_80079B10(uint8_t*, recomp_context*);
void func_8007A8A0(uint8_t*, recomp_context*);
void func_8007B1F0(uint8_t*, recomp_context*);
void func_8007B220(uint8_t*, recomp_context*);
void func_8007B660(uint8_t*, recomp_context*);
void osContGetQuery_recomp(uint8_t*, recomp_context*);
void osContGetReadData_recomp(uint8_t*, recomp_context*);
void osContInit_recomp(uint8_t*, recomp_context*);
void osContStartQuery_recomp(uint8_t*, recomp_context*);
void osContStartReadData_recomp(uint8_t*, recomp_context*);
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*);
void osCreatePiManager_recomp(uint8_t*, recomp_context*);
void osCreateThread_recomp(uint8_t*, recomp_context*);
void osCreateViManager_recomp(uint8_t*, recomp_context*);
void osGetThreadPri_recomp(uint8_t*, recomp_context*);
void osGetTime_recomp(uint8_t*, recomp_context*);
void osInvalDCache_recomp(uint8_t*, recomp_context*);
void osJamMesg_recomp(uint8_t*, recomp_context*);
void osPiReadIo_recomp(uint8_t*, recomp_context*);
void osPiStartDma_recomp(uint8_t*, recomp_context*);
void osRecvMesg_recomp(uint8_t*, recomp_context*);
void osSendMesg_recomp(uint8_t*, recomp_context*);
void osSetThreadPri_recomp(uint8_t*, recomp_context*);
void osSetTime_recomp(uint8_t*, recomp_context*);
void osSetTimer_recomp(uint8_t*, recomp_context*);
void osSpTaskLoad_recomp(uint8_t*, recomp_context*);
void osStartThread_recomp(uint8_t*, recomp_context*);
void osViBlack_recomp(uint8_t*, recomp_context*);
void osViSetEvent_recomp(uint8_t*, recomp_context*);
void osViSetMode_recomp(uint8_t*, recomp_context*);
void osViSetSpecialFeatures_recomp(uint8_t*, recomp_context*);
void osVirtualToPhysical_recomp(uint8_t*, recomp_context*);
void osWritebackDCache_recomp(uint8_t*, recomp_context*);
void wdc_ai_set_buffer(uint8_t*, recomp_context*);
void wdc_get_count(uint8_t*, recomp_context*);
void wdc_invalidate_cache(uint8_t*, recomp_context*);
void wdc_motor_init(uint8_t*, recomp_context*);
void wdc_motor_stop(uint8_t*, recomp_context*);
void wdc_pak_read(uint8_t*, recomp_context*);
void wdc_pak_status(uint8_t*, recomp_context*);
void wdc_pak_write(uint8_t*, recomp_context*);
void wdc_pfs_is_plug(uint8_t*, recomp_context*);
void wdc_set_event(uint8_t*, recomp_context*);
void wdc_sp_set_status(uint8_t*, recomp_context*);
void wdc_sp_start_task(uint8_t*, recomp_context*);
void wdc_sp_yield(uint8_t*, recomp_context*);
}

constexpr gpr D_80000000 = address(0x80000000);
constexpr gpr D_80000004 = address(0x80000004);
constexpr gpr D_80000008 = address(0x80000008);
constexpr gpr D_8000000C = address(0x8000000C);
constexpr gpr D_80000300 = address(0x80000300);
constexpr gpr D_8000030C = address(0x8000030C);
constexpr gpr D_8000031C = address(0x8000031C);
constexpr gpr D_80074F30 = address(0x80074F30);
constexpr gpr D_80075830 = address(0x80075830);
constexpr gpr D_80099DB0 = address(0x80099DB0);
constexpr gpr D_80099DC0 = address(0x80099DC0);
constexpr gpr D_80099DC4 = address(0x80099DC4);
constexpr gpr D_80099DC8 = address(0x80099DC8);
constexpr gpr D_80099DCC = address(0x80099DCC);
constexpr gpr D_80099DD0 = address(0x80099DD0);
constexpr gpr D_80099DD4 = address(0x80099DD4);
constexpr gpr D_80099DD8 = address(0x80099DD8);
constexpr gpr D_80099DE0 = address(0x80099DE0);
constexpr gpr D_80099DE4 = address(0x80099DE4);
constexpr gpr D_80099DE8 = address(0x80099DE8);
constexpr gpr D_80099DEC = address(0x80099DEC);
constexpr gpr D_80099DF0 = address(0x80099DF0);
constexpr gpr D_80099DF4 = address(0x80099DF4);
constexpr gpr D_80099DF8 = address(0x80099DF8);
constexpr gpr D_80099E10 = address(0x80099E10);
constexpr gpr D_80099E14 = address(0x80099E14);
constexpr gpr D_80099E18 = address(0x80099E18);
constexpr gpr D_80099E30 = address(0x80099E30);
constexpr gpr D_80099E40 = address(0x80099E40);
constexpr gpr D_80099E50 = address(0x80099E50);
constexpr gpr D_80099E58 = address(0x80099E58);
constexpr gpr D_80099E5C = address(0x80099E5C);
constexpr gpr D_80099E60 = address(0x80099E60);
constexpr gpr D_80099EF0 = address(0x80099EF0);
constexpr gpr D_80099EF4 = address(0x80099EF4);
constexpr gpr D_80099F10 = address(0x80099F10);
constexpr gpr D_80099F20 = address(0x80099F20);
constexpr gpr D_800DFD40 = address(0x800DFD40);
constexpr gpr D_800DFDC0 = address(0x800DFDC0);
constexpr gpr D_800DFE00 = address(0x800DFE00);
constexpr gpr D_800DFE01 = address(0x800DFE01);
constexpr gpr D_800DFE28 = address(0x800DFE28);
constexpr gpr D_800DFE40 = address(0x800DFE40);
constexpr gpr D_800DFE50 = address(0x800DFE50);
constexpr gpr D_800E0000 = address(0x800E0000);
constexpr gpr D_800E1000 = address(0x800E1000);
constexpr gpr D_800E1018 = address(0x800E1018);
constexpr gpr D_800E1030 = address(0x800E1030);
constexpr gpr D_800E1032 = address(0x800E1032);
constexpr gpr D_800E1034 = address(0x800E1034);
constexpr gpr D_800E1048 = address(0x800E1048);
constexpr gpr D_800E104A = address(0x800E104A);
constexpr gpr D_800E104C = address(0x800E104C);
constexpr gpr D_800E1070 = address(0x800E1070);
constexpr gpr D_800E1220 = address(0x800E1220);
constexpr gpr D_800E2220 = address(0x800E2220);
constexpr gpr D_800E2238 = address(0x800E2238);
constexpr gpr D_800E2240 = address(0x800E2240);
constexpr gpr D_800E22A0 = address(0x800E22A0);
constexpr gpr D_800E23A0 = address(0x800E23A0);
constexpr gpr D_800E24A0 = address(0x800E24A0);
constexpr gpr D_800E24C0 = address(0x800E24C0);
constexpr gpr D_800E24E0 = address(0x800E24E0);
constexpr gpr D_800E2560 = address(0x800E2560);
constexpr gpr D_800E2564 = address(0x800E2564);
constexpr gpr D_800E2568 = address(0x800E2568);
constexpr gpr D_800E2570 = address(0x800E2570);
constexpr gpr D_800E2688 = address(0x800E2688);
