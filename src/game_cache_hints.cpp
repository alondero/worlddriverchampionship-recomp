#include "guest_call.h"

extern "C" {
void cache_patch_function(uint8_t*, recomp_context*); // function: turns its placeholders into cache instructions
}

// The three functions that write a model's polygons into the frame's memory
// (src/game_polygon_draw.cpp and src/game_polygon_clip.cpp) hold placeholders,
// `xori rX, rY, 0xBFD`, where they are about to overwrite whole data cache lines.
// Startup replaces each by the instruction `cache 0x0D` (create dirty exclusive),
// so that the CPU does not first read the line from RAM. It also removes the
// register copy that follows and makes the next stores use the first register.
// The port runs recovered source of these functions and its memory has no cache;
// scripts/rom_transforms.py makes the same changes before translation.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

constexpr uint32_t hinted_functions[] = {0x80025410, 0x8002703C, 0x80026208};
}

// cache_patch_polygon_functions(): puts the cache instructions into those functions. Runs
// once, before the game thread starts.
extern "C" void cache_patch_polygon_functions(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    for (uint32_t function : hinted_functions) frame.call(cache_patch_function, address(function));
}
