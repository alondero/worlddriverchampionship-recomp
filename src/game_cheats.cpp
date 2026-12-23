#include "game_cheats.h"
#include "recomp.h"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <iterator>

namespace wdc::cheats {
namespace {
std::array<std::atomic_bool, static_cast<std::size_t>(Cheat::Count)> flags{};
}
bool enabled(Cheat cheat) {
    const auto index = static_cast<std::size_t>(cheat);
    return index < flags.size() && flags[index].load(std::memory_order_relaxed);
}
void set_enabled(Cheat cheat, bool value) {
    const auto index = static_cast<std::size_t>(cheat);
    if (index < flags.size()) flags[index].store(value, std::memory_order_relaxed);
}
bool consume_ending() {
    return flags[static_cast<std::size_t>(Cheat::Ending)].exchange(false, std::memory_order_relaxed);
}
}

namespace {
// One aligned KSEG0 word in the 8 MiB guest RAM. A bad pointer leaves the
// accessor's loaded value alone instead of aborting the menu.
bool guest_word(uint8_t* rdram, uint32_t address, int32_t* value, uint32_t offset = 0) {
    if (!rdram || address < 0x80000000u || address > 0x807FFFFCu - offset || (address & 3u)) return false;
    const gpr base = int32_t(address);
    *value = MEM_W(offset, base);
    return true;
}

// Car record (20 bytes, model id word at +8 equals the slot). GT2 is models
// 0..16 and GT1 is models 17..33. Model 34 is the interceptor.
// Team object (40 bytes, id word at +0). GT2 ids are 0..7 and GT1 ids are
// 7..14. Id 7 is in both ranges. Track records use one flag for every record.
// Big-endian words use MEM_W, on the game thread. The settings UI publishes
// the flags from another thread; only the atomics cross that boundary.
constexpr wdc::cheats::Cheat venue_cheats[] = {
    wdc::cheats::Cheat::Hawaii, wdc::cheats::Cheat::LesGets,
    wdc::cheats::Cheat::LasVegas, wdc::cheats::Cheat::NewZealand,
    wdc::cheats::Cheat::Lisbon, wdc::cheats::Cheat::Rome,
    wdc::cheats::Cheat::Sydney, wdc::cheats::Cheat::Zurich,
    wdc::cheats::Cheat::Kyoto, wdc::cheats::Cheat::BlackForest,
};
bool car_cheat_applies(uint8_t* rdram, gpr car) {
    int32_t model = 0;
    if (!guest_word(rdram, uint32_t(car), &model, 8)) return false;
    const bool gt2 = model >= 0 && model <= 16 && wdc::cheats::enabled(wdc::cheats::Cheat::Gt2Cars);
    const bool gt1 = model >= 17 && model <= 33 && wdc::cheats::enabled(wdc::cheats::Cheat::Gt1Cars);
    return gt1 || gt2 || (model == 16 && wdc::cheats::enabled(wdc::cheats::Cheat::Challenger)) ||
        (model == 34 && wdc::cheats::enabled(wdc::cheats::Cheat::Interceptor));
}
}

namespace wdc::cheats {
// Cars have two flags, written together by func_800565BC: byte 0 is
// availability and byte 1 has no name in the ROM. Menus read both this way.
uint64_t car_available(uint8_t* rdram, uint64_t car, uint64_t stored) {
    return stored == 0 && car_cheat_applies(rdram, car) ? 1 : stored;
}
uint64_t team_available(uint8_t* rdram, uint64_t team, uint64_t stored) {
    if (stored != 0) return stored;
    int32_t id = 0;
    if (!guest_word(rdram, uint32_t(team), &id)) return stored;
    const bool gt2 = id >= 0 && id <= 7 && enabled(Cheat::Gt2Cars);
    const bool gt1 = id >= 7 && id <= 14 && enabled(Cheat::Gt1Cars);
    return gt1 || gt2 || (id == 6 && enabled(Cheat::Challenger)) ||
        (id == 12 && enabled(Cheat::Interceptor)) ? 1 : stored;
}
uint64_t track_available(uint8_t* rdram, uint64_t track, uint64_t stored) {
    if (!rdram || stored != 0) return stored;
    if (enabled(Cheat::Tracks)) return 1;
    // Track record: big-endian u32 layout id at +0, followed by flag bytes.
    // The ten name-password ranges cover ids 0..57; the last has four layouts.
    int32_t id = -1;
    return guest_word(rdram, uint32_t(track), &id) && id >= 0 && id < 58 &&
        enabled(venue_cheats[id / 6]) ? 1 : stored;
}
// Event record: 112 bytes, u32 event id at +0x50, unlocked byte at +0x4C.
uint64_t event_available(uint8_t* rdram, uint64_t event, uint64_t stored) {
    if (stored != 0) return stored;
    int32_t id = -1;
    if (!guest_word(rdram, uint32_t(event), &id, 0x50)) return stored;
    return (id >= 0 && id < 10 && enabled(Cheat::Gt2Events)) ||
        (id >= 10 && id < 20 && enabled(Cheat::Gt1Events)) ? 1 : stored;
}
// Boss team id 12 uses the word at +20 to offer the Interceptor (class 3).
// Race setup, func_80067F94, reads the stored class: that path can advance the
// original career.
uint64_t team_class(uint8_t* rdram, uint64_t team, uint64_t stored) {
    if (!enabled(Cheat::Interceptor)) return stored;
    int32_t id = -1;
    return guest_word(rdram, uint32_t(team), &id) && id == 12 ? 3 : stored;
}
uint64_t restart_count(uint64_t stored) {
    return enabled(Cheat::InfiniteRestarts) ? 9 : stored;
}
// With infinite restarts the real balance stays. The ROM still handles an
// original infinite flag when it stores the result.
int32_t charge_restart(uint64_t stored) {
    return enabled(Cheat::InfiniteRestarts) ? int32_t(stored) : int32_t(uint32_t(stored) - 1);
}
uint64_t race_select(uint64_t stored) { return enabled(Cheat::RaceSelect) ? 1 : stored; }
// One-shot request, consumed only by the event menu's original ending check.
// No write to career+0x10FD; a native ending request remains effective too.
uint64_t ending(uint64_t stored) {
    return consume_ending() ? 1 : stored;
}
bool mirror_championship(bool stored) { return stored || enabled(Cheat::MirrorChampionship); }
bool pink_cars(bool stored) { return stored || enabled(Cheat::PinkCars); }
bool black_cars(bool stored) { return stored || enabled(Cheat::BlackCars); }
bool red_skids(bool stored) { return stored || enabled(Cheat::RedSkidmarks); }
bool clear_scene(bool stored) { return stored || enabled(Cheat::ClearScene); }
}

// Preserve native fade alpha while a transition is active. Only the two
// framebuffer consumers see the overlay's blur; race fade timers stay native.
uint32_t wdc::cheats::blur(uint32_t original) {
    return original == 0 && wdc::cheats::enabled(Cheat::SuperBlur) ? 0xA0 : original;
}
