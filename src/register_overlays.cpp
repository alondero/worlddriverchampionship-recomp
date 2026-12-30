#include "guest_entries.h"
#include "recomp_overlays.inl"
#include "librecomp/overlays.hpp"
#include "game_projection.h"
#include "game_depth_sort.h"
#include "native_functions.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <unordered_set>
#include <vector>

namespace {
void register_native_entry(uint32_t vram, recomp_func_t* function, const char* name) {
    constexpr uint32_t rom = 0x1000;
    auto* section = std::ranges::find(section_table, rom, &SectionTableEntry::rom_addr);
    if (section == std::end(section_table) || vram < section->ram_addr ||
        vram - section->ram_addr >= section->size) {
        std::fprintf(stderr, "[wdc] Missing original section for %s entry\n", name);
        std::abort();
    }
    const auto offset = vram - section->ram_addr;

    // Keep exact lookup in the original section. Zero ROM size prevents
    // runtime hooks from translating the stock ROM over these native bodies.
    static std::vector<FuncEntry> functions;
    static std::unordered_set<uint32_t> offsets;
    if (functions.empty()) {
        functions.assign(section->funcs, section->funcs + section->num_funcs);
        for (const FuncEntry& entry : functions) offsets.insert(entry.offset);
    }
    if (!offsets.insert(offset).second) {
        std::fprintf(stderr, "[wdc] Duplicate function at %s entry\n", name);
        std::abort();
    }
    functions.push_back({.func = function, .offset = offset, .rom_size = 0});
    section->funcs = functions.data();
    section->num_funcs = functions.size();
    recomp::overlays::protect_function_from_replacement(function);
}
}

void register_overlays() {
    register_native_entry(entry::camera_setup_projection, camera_setup_projection, "projection");
    register_native_entry(entry::scene_setup_depth_buckets, scene_setup_depth_buckets, "depth-sort");
#define WDC_REGISTER_NATIVE(vram, name) register_native_entry(vram, name, #name);
    WDC_NATIVE_FUNCTIONS(WDC_REGISTER_NATIVE)
#undef WDC_REGISTER_NATIVE
    recomp::overlays::register_overlays(
        {.code_sections = section_table,
         .num_code_sections = sizeof(section_table) / sizeof(section_table[0]),
         .total_num_sections = num_sections},
        {.table = overlay_sections_by_index,
         .len = sizeof(overlay_sections_by_index) / sizeof(overlay_sections_by_index[0])});
}
