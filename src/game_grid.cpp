#include "game_grid.h"
#include "game_career_object.h"
#include "recomp.h"
#include "guest_globals.h"
#include <mutex>

namespace {
using wdc::career::RaceSetup;

std::mutex grid_mutex;
wdc::grid::Grid custom_grid;
}

bool wdc::grid::set(const Grid& grid) {
    for (const auto& opponent : grid) {
        if ((opponent.car != original && opponent.car >= car_count) ||
            (opponent.color != original && opponent.color >= color_count)) return false;
    }
    std::lock_guard lock(grid_mutex);
    custom_grid = grid;
    return true;
}

// USA race config in word-swapped 8 MiB RDRAM. The game dispatcher calls this
// at race_load after setup/restart and the warp hook, before 80037034/38 reads
// model and palette words for the vehicle builder. All fields are big-endian
// u32 via MEM_W: counts at +0/+4, eight model IDs at +8, palette IDs at +28,
// zero-based start positions at +48, mode at +84. Slot 0 is the sole human in
// modes 2 and 3. The original restart snapshot stays a source of game defaults.
// Invalid counts/positions skip the entire override. No guest state is retained
// in the host. Replace this bridge with the named race setup when recovered.
extern "C" void wdc_apply_custom_grid(uint8_t* rdram) {
    if (!rdram) return;
    const auto mode = MEM_W(RaceSetup::mode, globals::next_race);
    const int count = MEM_W(RaceSetup::cars, globals::next_race);
    if ((mode != wdc::career::Championship && mode != wdc::career::Arcade) || MEM_W(RaceSetup::humans, globals::next_race) != 1 || count < 2 || count > 8) return;

    std::array<int, 8> slot_by_position{};
    unsigned positions_seen = 0;
    for (int slot = 0; slot < count; ++slot) {
        const int position = MEM_W(RaceSetup::slots + slot * 4, globals::next_race);
        if (position < 0 || position >= count || (positions_seen & (1u << position))) return;
        positions_seen |= 1u << position;
        slot_by_position[position] = slot;
    }

    wdc::grid::Grid grid;
    {
        std::lock_guard lock(grid_mutex);
        grid = custom_grid;
    }
    unsigned opponent = 0;
    for (int position = 0; position < count; ++position) {
        const auto slot = slot_by_position[position];
        if (slot == 0) continue;
        const auto [car, color] = grid[opponent++];
        if (car != wdc::grid::original) MEM_W(RaceSetup::models + slot * 4, globals::next_race) = car;
        if (color != wdc::grid::original) MEM_W(RaceSetup::paints + slot * 4, globals::next_race) = color;
    }
}
