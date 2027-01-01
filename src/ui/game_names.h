#pragma once
#include "../game_grid.h"
#include <array>

namespace wdc::ui {
// USA ROM model order (tools/rom/warp_catalog.py), with shorter menu labels.
inline constexpr std::array<const char*, wdc::grid::car_count> car_names{
    "Rage 512 Evo C", "Rage 512 Evo B", "Rage 512 Evo A",
    "Reeds R12 Manta C", "Reeds R12 Manta B", "Reeds R12 Manta A",
    "Stallion SR C", "Stallion SR B", "Stallion SR A",
    "Elan Swift TT C", "Elan Swift TT B", "Elan Swift TT A",
    "Furio LS B", "Furio LS A", "Ram Venom GTR B", "Ram Venom GTR A", "EXR Challenger A",
    "Hayai N70 C", "Hayai N70 B", "Hayai N70 A",
    "Lance Scorcher GT C", "Lance Scorcher GT B", "Lance Scorcher GT A",
    "Elan Scorpion C", "Elan Scorpion B", "Elan Scorpion A",
    "McCloud F-Type B", "McCloud F-Type A", "Panzer Batraye GT B", "Panzer Batraye GT A",
    "Rage 996 GTR B", "Rage 996 GTR A", "M-K Phantom R A", "EXR Mystic A", "Falcon Interceptor A",
};
// The places that have races, by the ROM's track number.
inline constexpr std::array<const char*, 10> track_names{
    "Les Gets", "Hawaii", "Las Vegas", "New Zealand", "Lisbon", "Rome", "Sydney", "Zurich", "Kyoto", "Black Forest",
};
}
