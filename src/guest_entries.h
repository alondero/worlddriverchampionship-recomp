#pragma once
#include "native_functions.h"
#include <cstdint>

// The USA address of each recovered function, for guest memory that holds
// function pointers: entry::race_run_frame is where the ROM's race_run_frame is.
namespace entry {
#define WDC_ENTRY(address, name) inline constexpr uint32_t name = address;
WDC_NATIVE_FUNCTIONS(WDC_ENTRY)
#undef WDC_ENTRY
// The port registers its versions of these two itself, src/register_overlays.cpp.
inline constexpr uint32_t camera_setup_projection = 0x80011D54, scene_setup_depth_buckets = 0x80010DA0;
}
