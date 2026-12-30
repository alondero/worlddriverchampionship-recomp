#include "librecomp/sections.h"

extern "C" void sdk_osSiDeviceBusy(uint8_t*, recomp_context*);

// Minimal USA section table with one function that still runs translated, as a mod
// control. __osSiDeviceBusy reads a hardware register, so it stays that way.
// Production register_overlays() adds the recovered native entries itself.
static FuncEntry functions[] = {
    {.func = sdk_osSiDeviceBusy, .offset = 0x7ADF0, .rom_size = 0x30},
};
static SectionTableEntry section_table[] = {
    {.rom_addr = 0x1000, .ram_addr = 0x80000400, .size = 0x7C2B0,
     .funcs = functions, .num_funcs = 1, .index = 0},
};
static int overlay_sections_by_index[] = {0};
static constexpr unsigned num_sections = 1;
