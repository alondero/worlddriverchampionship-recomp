#include <cstdio>
#include "log.h"
#include <cstdlib>
#include "recomp.h"
#include "guest_memory.h"
#include "librecomp/game.hpp"

extern "C" [[noreturn]] void wdc_unimplemented(const char* name) {
    wdc::log(wdc::LogLevel::Error, "[wdc] unsupported guest operation: %s\n", name);
    std::fflush(nullptr);
    std::_Exit(3);
}

// osPiReadIo's a0 is a cartridge byte offset; a1 is a guest u32 destination.
// Runs on the calling guest thread; bounds are checked here, byte swapping is
// performed by the runtime. Invalid requests return -1 without a memory write.
extern "C" void osPiReadIo_recomp(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t offset = static_cast<uint32_t>(ctx->r4) & 0x0FFFFFFFu;
    const uint32_t dest = static_cast<uint32_t>(ctx->r5) & 0x1FFFFFFFu;
    if (recomp::get_rom().size() < 4 || offset > recomp::get_rom().size() - 4 ||
        static_cast<uint32_t>(ctx->r5) < wdc::guest::ram ||
        static_cast<uint32_t>(ctx->r5) >= wdc::guest::ram_end ||
        dest > wdc::guest::ram_bytes - 4 || (offset | dest) & 3) {
        ctx->r2 = -1;
        return;
    }
    recomp::do_rom_pio(rdram, ctx->r5, offset | 0x10000000u);
    ctx->r2 = 0;
}
