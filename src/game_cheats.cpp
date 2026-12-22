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

// USA menu accessors (src/game_career.cpp). Each query receives the byte the
// record holds and the caller's MIPS return address, on the game thread. The
// generator publishes the JAL link at every direct call to these accessors,
// including save/progression calls; N64Recomp omits that write by default.
//
// The same accessors also feed the Controller Pak snapshot. Those callers
// are absent from the lists below, so a cheat cannot be copied into the note:
//   tracks  0x800648D0 and 0x8006491C pack byte 5 into the save image
//   cars    0x80064B44 and 0x80064B88 pack byte 0; 0x80064840 and 0x80064888
//           pack byte 1
//   teams   func_80056B18 writes byte 16 when byte 1 reads as unlocked
//   earned  0x80056A88 stores a new car only when byte 0 still reads locked
// Any other caller keeps the loaded byte. An unknown menu stays locked
// rather than leaking into the save. An allowlisted caller may store v0
// into its own menu object. Those stores are not the measured Pak packers.
// docs/cheats.md records which of those copies were not fully traced.
//
// Car record (20 bytes, model id word at +8 equals the slot). GT2 is models
// 0..16 and GT1 is models 17..33. Model 34 is the interceptor.
// Team object (40 bytes, id word at +0). GT2 ids are 0..7 and GT1 ids are
// 7..14. Id 7 is in both ranges. Track records use one flag for every record.
// Big-endian words use MEM_W. The settings UI publishes the flags from another
// thread; only the atomics cross that boundary. Replace these lists with
// named menu checks once the menus are decompiled.
template <std::size_t Count>
bool returns_to(uint32_t caller, const uint32_t (&returns)[Count]) {
    return std::ranges::find(returns, caller) != std::end(returns);
}
constexpr uint32_t car_menu[] = {
    0x80058148, 0x8005A728, 0x8005AED4, 0x8006B9D4,
};
constexpr uint32_t car_seen_menu[] = {
    0x80058030, 0x800580BC, 0x80059E60, 0x80059FB8, 0x8005A034, 0x8005A0C8, 0x8005A128,
};
constexpr uint32_t team_menu[] = {0x800596CC, 0x80059728, 0x80066584};
constexpr uint32_t track_menu[] = {
    0x80059374, 0x80059404, 0x8005EFBC, 0x8005EFFC,
    0x8005F078, 0x8005F0D4, 0x8005F1DC, 0x8005F23C,
};
constexpr uint32_t event_menu[] = {0x8005B298, 0x80066520};
constexpr uint32_t team_class_menu[] = {0x80058464, 0x8005AE80, 0x8005E788};
constexpr uint32_t restart_menu[] = {0x80045AD4, 0x80045AE8, 0x80046788};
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
uint64_t car_available(uint8_t* rdram, uint64_t car, uint64_t stored, uint32_t caller) {
    return stored == 0 && returns_to(caller, car_menu) && car_cheat_applies(rdram, car) ? 1 : stored;
}
// Byte 1 is the companion flag written with byte 0 by func_800565BC. The ROM
// has no name for it. Menu code reads it through func_800565EC.
uint64_t car_companion(uint8_t* rdram, uint64_t car, uint64_t stored, uint32_t caller) {
    return stored == 0 && returns_to(caller, car_seen_menu) && car_cheat_applies(rdram, car) ? 1 : stored;
}
uint64_t team_available(uint8_t* rdram, uint64_t team, uint64_t stored, uint32_t caller) {
    if (stored != 0 || !returns_to(caller, team_menu)) return stored;
    int32_t id = 0;
    if (!guest_word(rdram, uint32_t(team), &id)) return stored;
    const bool gt2 = id >= 0 && id <= 7 && enabled(Cheat::Gt2Cars);
    const bool gt1 = id >= 7 && id <= 14 && enabled(Cheat::Gt1Cars);
    return gt1 || gt2 || (id == 6 && enabled(Cheat::Challenger)) ||
        (id == 12 && enabled(Cheat::Interceptor)) ? 1 : stored;
}
uint64_t track_available(uint8_t* rdram, uint64_t track, uint64_t stored, uint32_t caller) {
    if (!rdram || stored != 0 || !returns_to(caller, track_menu)) return stored;
    if (enabled(Cheat::Tracks)) return 1;
    // Track record: big-endian u32 layout id at +0, followed by flag bytes.
    // The ten name-password ranges cover ids 0..57; the last has four layouts.
    int32_t id = -1;
    return guest_word(rdram, uint32_t(track), &id) && id >= 0 && id < 58 &&
        enabled(venue_cheats[id / 6]) ? 1 : stored;
}
// Event record: 112 bytes, u32 event id at +0x50, unlocked byte at +0x4C.
// Only the two menu checks above can see a session unlock. The loaded byte
// and id belong to the career; neither the record nor the Pak image is changed.
uint64_t event_available(uint8_t* rdram, uint64_t event, uint64_t stored, uint32_t caller) {
    if (stored != 0 || !returns_to(caller, event_menu)) return stored;
    int32_t id = -1;
    if (!guest_word(rdram, uint32_t(event), &id, 0x50)) return stored;
    return (id >= 0 && id < 10 && enabled(Cheat::Gt2Events)) ||
        (id >= 10 && id < 20 && enabled(Cheat::Gt1Events)) ? 1 : stored;
}
// Boss team id 12 uses the word at +20 to offer the Interceptor (class 3).
// Its race-setup reader, func_80067F94, is deliberately excluded: that path
// can advance the original career. These three callers build/select menu cars.
uint64_t team_class(uint8_t* rdram, uint64_t team, uint64_t stored, uint32_t caller) {
    if (!returns_to(caller, team_class_menu) || !enabled(Cheat::Interceptor)) return stored;
    int32_t id = -1;
    return guest_word(rdram, uint32_t(team), &id) && id == 12 ? 3 : stored;
}
uint64_t restart_count(uint64_t stored, uint32_t caller) {
    return returns_to(caller, restart_menu) && enabled(Cheat::InfiniteRestarts) ? 9 : stored;
}
// When a restart is charged, keep the real balance instead of storing the
// menu's synthetic 9-1. The ROM still handles an original infinite flag.
uint64_t charged_restarts(uint64_t requested, uint64_t stored, uint32_t caller) {
    return caller == 0x80045AFC && enabled(Cheat::InfiniteRestarts) ? stored : requested;
}
uint64_t race_select(uint64_t stored) { return enabled(Cheat::RaceSelect) ? 1 : stored; }
// One-shot request, consumed only by the event menu's original ending check.
// No write to career+0x10FD; a native ending request remains effective too.
uint64_t ending(uint64_t stored, uint32_t caller) {
    return caller == 0x800592D4 && consume_ending() ? 1 : stored;
}
bool mirror_championship(bool stored) { return stored || enabled(Cheat::MirrorChampionship); }
bool pink_cars(bool stored) { return stored || enabled(Cheat::PinkCars); }
bool black_cars(bool stored) { return stored || enabled(Cheat::BlackCars); }
bool red_skids(bool stored) { return stored || enabled(Cheat::RedSkidmarks); }
bool clear_scene(bool stored) { return stored || enabled(Cheat::ClearScene); }
}

// Register-only hooks after the documented ROM loads/comparisons. Each
// original value is a guest u32 flag (or signed strcmp result for EVILROB).
// They run on the consuming game thread, retain no pointers, and never
// change native flags or saved passwords. Disabled means original behavior.
#define CHEAT_READ(name, cheat, value) \
    extern "C" uint64_t name(uint64_t original) { \
        return wdc::cheats::enabled(wdc::cheats::Cheat::cheat) ? uint64_t(value) : original; \
    }
CHEAT_READ(wdc_cheat_small, SmallCars, 1)
CHEAT_READ(wdc_cheat_visible, InvisibleCars, 0)
CHEAT_READ(wdc_cheat_retro, RetroGraphics, 0)
CHEAT_READ(wdc_cheat_evilrob, EvilRob, 0)
#undef CHEAT_READ

// Preserve native fade alpha while a transition is active. Only the two
// framebuffer consumers see the overlay's blur; race fade timers stay native.
extern "C" uint64_t wdc_cheat_blur(uint64_t original) {
    return original == 0 && wdc::cheats::enabled(wdc::cheats::Cheat::SuperBlur) ? 0xA0 : original;
}
