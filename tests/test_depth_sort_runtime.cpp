#undef NDEBUG
#include "game_depth_sort.h"
#include "game_visibility.h"
#include "librecomp/mods.hpp"
#include <array>
#include <bit>
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <span>
#include <vector>

void register_overlays();
extern "C" void sdk_osSiDeviceBusy(uint8_t*, recomp_context*) {}
extern "C" void camera_setup_projection(uint8_t*, recomp_context*) { std::abort(); }
// Set by recomp::start() in a player. The harness starts only the mod loader.
extern recomp::Version project_version;

namespace {
constexpr uint32_t section_rom = 0x1000;
constexpr uint32_t section_vram = 0x80000400;
constexpr uint32_t depth_vram = 0x80010DA0;
constexpr uint32_t control_vram = 0x8007B1F0;
constexpr gpr scene = int32_t(0x80200000);
constexpr gpr heads = int32_t(0x80300000);
constexpr gpr primary_top = int32_t(0x80400000);
constexpr gpr trace = int32_t(0x80410000);
constexpr gpr stack = int32_t(0x807FF000);
constexpr gpr callback = int32_t(0x8007D848u);
constexpr gpr head_cursor = int32_t(0x8007ED84u);
constexpr gpr primary_cursor = int32_t(0x8007FE70u);
constexpr gpr published_heads = int32_t(0x8007ED98u);
constexpr gpr published_tails = int32_t(0x8007ED9Cu);
constexpr gpr published_count = int32_t(0x8007EDA0u);

struct DepthResult {
    std::array<uint32_t, 9> memory;
    gpr allocation;
    gpr sp;
    gpr ra;
    bool operator==(const DepthResult&) const = default;
};
}

int test_depth_sort_runtime(const char* rom_path, const char* mods_path,
                            std::span<const uint8_t> initial, const recomp_context& input) {
    namespace overlays = recomp::overlays;
    namespace mods = recomp::mods;

    register_overlays();
    overlays::init_overlays();
    load_overlays(section_rom, int32_t(section_vram), 0x7C2B0);
    const auto indirect = get_function(int32_t(depth_vram));
    assert(indirect == scene_setup_depth_buckets);
    assert(indirect == overlays::get_func_by_section_rom_function_vram(section_rom, depth_vram));
    assert(!overlays::get_func_by_section_rom_function_vram(section_rom, depth_vram + 4));
    assert(!overlays::get_func_by_section_rom_function_vram(section_rom + 4, depth_vram));
    FuncEntry entry{};
    const auto section = overlays::get_vrom_to_section_map().at(section_rom);
    assert(overlays::get_func_entry_by_section_index_function_offset(section, depth_vram - section_vram, entry));
    assert(entry.func == indirect && entry.rom_size == 0);

    std::vector<uint8_t> memory(initial.begin(), initial.end());
    auto* rdram = memory.data();
    auto reset_context = [&](recomp_context& ctx) {
        std::copy(initial.begin(), initial.end(), memory.begin());
        ctx = input;
        ctx.f_odd = &ctx.f0.u32h;
    };
    auto depth_result = [&](recomp_func_t* fn) {
        recomp_context ctx{};
        reset_context(ctx);
        fn(rdram, &ctx);
        const auto count = uint32_t(MEM_W(0, published_count));
        const gpr tails = MEM_W(0, published_tails);
        assert(count == 4096);
        return DepthResult{{count, uint32_t(MEM_W(0, published_heads)), uint32_t(tails),
                            uint32_t(MEM_W(0, head_cursor)), uint32_t(MEM_W(0, primary_cursor)),
                            uint32_t(MEM_W(0, heads)), uint32_t(MEM_W((count - 1) * 4, heads)),
                            uint32_t(MEM_W(0, tails)), uint32_t(MEM_W((count - 1) * 4, tails))},
                           ctx.r2, ctx.r29, ctx.r31};
    };
    const auto expected = depth_result(scene_setup_depth_buckets);
    auto check_depth = [&] {
        const auto current = get_function(int32_t(depth_vram));
        assert(current == indirect);
        assert(depth_result(scene_setup_depth_buckets) == expected);
        assert(depth_result(current) == expected);
    };
    auto control = [&] {
        recomp_context ctx{};
        reset_context(ctx);
        get_function(int32_t(control_vram))(rdram, &ctx);
        return uint32_t(MEM_W(0, trace));
    };
    check_depth();
    assert(control() == 0);

    std::ifstream stream(rom_path, std::ios::binary);
    std::vector<uint8_t> rom{std::istreambuf_iterator<char>(stream), {}};
    assert(rom.size() == 0x1000000);
    recomp::set_rom_contents(std::move(rom));
    project_version = recomp::Version(1, 0, 0);
    const recomp::GameEntry game{.mod_game_id = "wdc-depth-sort-test"};
    mods::ModContext context;
    context.register_game(game.mod_game_id);
    assert(context.scan_mod_folder(mods_path).empty());
    assert(context.num_opened_mods() > 0);
    context.set_mods_config_path(std::filesystem::path(mods_path) / "mods.json");
    context.load_mods_config();
    uint32_t used{};
    const auto errors = context.load_mods(game, "", rdram, int32_t(0x80500000), used);
    for (const auto& error : errors)
        std::cout << mods::error_to_string(error.error) << ' ' << error.error_param << '\n';

    using Error = mods::CodeModLoadError;
    const auto scenario = std::filesystem::path(mods_path).filename().string();
    auto expect_error = [&](Error error) {
        assert(errors.size() == 1);
        assert(errors.front().error == mods::ModLoadError::FailedToLoadCode);
        assert(errors.front().error_param.starts_with(mods::error_to_string(error)));
        assert(control() == 0);
    };
    if (scenario == "entry-hook-depth" || scenario == "return-hook-depth") {
        expect_error(Error::CannotBeHooked);
        assert(errors.front().error_param.ends_with("section: 0x1000 func: 0x80010da0"));
    } else if (scenario.ends_with("-depth")) {
        expect_error(Error::CannotBeReplaced);
        assert(errors.front().error_param.ends_with("section: 0x1000 func: 0x80010da0"));
    } else if (scenario == "duplicate") {
        expect_error(Error::ModConflict);
    } else if (scenario == "offline-conflict") {
        expect_error(Error::OfflineModHooked);
    } else {
        assert(scenario == "replace" || scenario == "force" || scenario == "hook-order");
        assert(errors.empty());
        assert(control() == (scenario == "hook-order" ? 0x123u : 2u));
    }
    check_depth();
    context.unload_mods();
    assert(control() == 0);
    check_depth();
    return 0;
}
