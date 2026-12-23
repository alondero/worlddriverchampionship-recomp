#undef NDEBUG
#include "game_cheats.h"
#include "recomp.h"
#include <cassert>
#include <cstdint>
#include <vector>

namespace {
constexpr int32_t car = int32_t(0x8009884C);  // save+2892, model word at +8
constexpr int32_t team = int32_t(0x80097D2C); // save+44, id word at +0
constexpr int32_t track = int32_t(0x80098B08); // save+3592, lock byte at +5

int64_t result(uint64_t (*view)(uint8_t*, uint64_t, uint64_t), uint8_t* rdram,
               int32_t record, int64_t loaded) {
    return int64_t(view(rdram, uint64_t(int64_t(record)), uint64_t(loaded)));
}
}

int main() {
    using wdc::cheats::Cheat;
    std::vector<uint8_t> memory(8 * 1024 * 1024);
    auto* rdram = memory.data();
    for (const auto& entry : wdc::cheats::catalog) assert(!wdc::cheats::enabled(entry.cheat));
    wdc::cheats::set_enabled(static_cast<Cheat>(99), true);
    assert(!wdc::cheats::enabled(static_cast<Cheat>(99)));

    MEM_W(8, car) = 3;
    MEM_B(0, car) = 0;
    MEM_W(0, team) = 7;
    MEM_B(16, team) = 0;
    MEM_B(5, track) = 0;

    // Off: the loaded lock byte is returned and guest RAM is untouched.
    assert(result(wdc::cheats::car_available, rdram, car, 0) == 0);
    assert(result(wdc::cheats::team_available, rdram, team, 0) == 0);
    assert(result(wdc::cheats::track_available, rdram, track, 0) == 0);
    assert(MEM_B(0, car) == 0 && MEM_B(16, team) == 0 && MEM_B(5, track) == 0);

    // An earned unlock stays as the accessor loaded it, even with the cheat on.
    wdc::cheats::set_enabled(Cheat::Gt2Cars, true);
    wdc::cheats::set_enabled(Cheat::Tracks, true);
    assert(result(wdc::cheats::car_available, rdram, car, 1) == 1);
    assert(result(wdc::cheats::track_available, rdram, track, 2) == 2);

    // GT2 models 0..16 and GT1 models 17..33. The interceptor (34) is neither.
    for (int model = 0; model <= 34; ++model) {
        MEM_W(8, car) = model;
        const bool gt2 = model <= 16;
        const bool gt1 = model >= 17 && model <= 33;
        wdc::cheats::set_enabled(Cheat::Gt2Cars, true);
        wdc::cheats::set_enabled(Cheat::Gt1Cars, false);
        assert(result(wdc::cheats::car_available, rdram, car, 0) == (gt2 ? 1 : 0));
        wdc::cheats::set_enabled(Cheat::Gt2Cars, false);
        wdc::cheats::set_enabled(Cheat::Gt1Cars, true);
        assert(result(wdc::cheats::car_available, rdram, car, 0) == (gt1 ? 1 : 0));
    }
    assert(MEM_B(0, car) == 0);

    // Team id 7 belongs to both button-code ranges. Ids outside 0..14 do not.
    for (int id = -1; id <= 15; ++id) {
        MEM_W(0, team) = id;
        wdc::cheats::set_enabled(Cheat::Gt2Cars, true);
        wdc::cheats::set_enabled(Cheat::Gt1Cars, false);
        const bool gt2 = id >= 0 && id <= 7;
        assert(result(wdc::cheats::team_available, rdram, team, 0) == (gt2 ? 1 : 0));
        wdc::cheats::set_enabled(Cheat::Gt2Cars, false);
        wdc::cheats::set_enabled(Cheat::Gt1Cars, true);
        const bool gt1 = id >= 7 && id <= 14;
        assert(result(wdc::cheats::team_available, rdram, team, 0) == (gt1 ? 1 : 0));
    }
    assert(MEM_B(16, team) == 0);

    wdc::cheats::set_enabled(Cheat::Tracks, true);
    assert(result(wdc::cheats::track_available, rdram, track, 0) == 1);
    wdc::cheats::set_enabled(Cheat::Tracks, false);
    assert(result(wdc::cheats::track_available, rdram, track, 0) == 0);
    assert(MEM_B(5, track) == 0);

    // A bad pointer does not invent an unlock.
    wdc::cheats::set_enabled(Cheat::Gt1Cars, true);
    wdc::cheats::set_enabled(Cheat::Gt2Cars, true);
    wdc::cheats::set_enabled(Cheat::Tracks, true);
    assert(result(wdc::cheats::car_available, rdram, 0, 0) == 0);
    assert(result(wdc::cheats::car_available, rdram, int32_t(0x80000002), 0) == 0);
    assert(result(wdc::cheats::team_available, nullptr, team, 0) == 0);
    assert(result(wdc::cheats::track_available, nullptr, track, 0) == 0);

    for (const auto& entry : wdc::cheats::catalog) wdc::cheats::set_enabled(entry.cheat, false);

    // Distinct name-password venue ranges, including Black Forest's four
    // layouts. These overrides must not affect any other venue.
    constexpr Cheat venues[] = {Cheat::Hawaii, Cheat::LesGets, Cheat::LasVegas,
        Cheat::NewZealand, Cheat::Lisbon, Cheat::Rome, Cheat::Sydney,
        Cheat::Zurich, Cheat::Kyoto, Cheat::BlackForest};
    for (int venue = 0; venue < 10; ++venue) {
        wdc::cheats::set_enabled(venues[venue], true);
        for (int id = -1; id <= 58; ++id) {
            MEM_W(0, track) = id;
            const bool available = id >= 0 && id < 58 && id / 6 == venue;
            assert(result(wdc::cheats::track_available, rdram, track, 0) == available);
        }
        wdc::cheats::set_enabled(venues[venue], false);
    }

    for (Cheat special : {Cheat::Challenger, Cheat::Interceptor}) {
        wdc::cheats::set_enabled(special, true);
        for (int model = 0; model <= 35; ++model) {
            MEM_W(8, car) = model;
            const bool available = model == (special == Cheat::Challenger ? 16 : 34);
            assert(result(wdc::cheats::car_available, rdram, car, 0) == available);
        }
        wdc::cheats::set_enabled(special, false);
    }
    wdc::cheats::set_enabled(Cheat::Interceptor, true);
    MEM_W(0, team) = 12;
    assert(result(wdc::cheats::team_available, rdram, team, 0) == 1);
    assert(result(wdc::cheats::team_class, rdram, team, 0) == 3);
    MEM_W(0, team) = 11;
    assert(result(wdc::cheats::team_class, rdram, team, 2) == 2);
    wdc::cheats::set_enabled(Cheat::Interceptor, false);

    constexpr int32_t event = int32_t(0x80097F88);
    for (Cheat category : {Cheat::Gt1Events, Cheat::Gt2Events}) {
        wdc::cheats::set_enabled(category, true);
        for (int id = -1; id <= 20; ++id) {
            MEM_W(0x50, event) = id;
            const bool available = category == Cheat::Gt2Events ? id >= 0 && id < 10 : id >= 10 && id < 20;
            assert(result(wdc::cheats::event_available, rdram, event, 0) == available);
        }
        wdc::cheats::set_enabled(category, false);
    }

    // Register-only effects preserve native cheats and negative strcmp
    // results when off, and return the original immediately after disabling.
    struct Effect { Cheat cheat; uint64_t (*read)(uint64_t); uint64_t on; };
    const Effect effects[] = {
        {Cheat::RaceSelect, wdc::cheats::race_select, 1},
    };
    struct Switch { Cheat cheat; bool (*read)(bool); };
    const Switch switches[] = {
        {Cheat::PinkCars, wdc::cheats::pink_cars}, {Cheat::BlackCars, wdc::cheats::black_cars},
        {Cheat::RedSkidmarks, wdc::cheats::red_skids}, {Cheat::ClearScene, wdc::cheats::clear_scene},
        {Cheat::MirrorChampionship, wdc::cheats::mirror_championship},
    };
    const auto snapshot = memory;
    for (const auto& effect : effects) {
        for (uint64_t original : {uint64_t(0), uint64_t(1), ~uint64_t(0)}) {
            assert(effect.read(original) == original);
            wdc::cheats::set_enabled(effect.cheat, true);
            assert(effect.read(original) == effect.on);
            wdc::cheats::set_enabled(effect.cheat, false);
            assert(effect.read(original) == original);
        }
    }
    for (const auto& effect : switches) {
        assert(!effect.read(false) && effect.read(true));
        wdc::cheats::set_enabled(effect.cheat, true);
        assert(effect.read(false) && effect.read(true));
        wdc::cheats::set_enabled(effect.cheat, false);
        assert(!effect.read(false));
    }
    wdc::cheats::set_enabled(Cheat::SuperBlur, true);
    assert(wdc::cheats::blur(0) == 0xA0);
    assert(wdc::cheats::blur(0xC0) == 0xC0);
    wdc::cheats::set_enabled(Cheat::SuperBlur, false);
    assert(wdc::cheats::blur(0) == 0);

    wdc::cheats::set_enabled(Cheat::Ending, true);
    assert(wdc::cheats::ending(0) == 1);
    assert(wdc::cheats::ending(0) == 0);
    assert(!wdc::cheats::enabled(Cheat::Ending));
    assert(memory == snapshot);

    wdc::cheats::set_enabled(Cheat::InfiniteRestarts, true);
    assert(wdc::cheats::restart_count(2) == 9 && wdc::cheats::charge_restart(2) == 2);
    wdc::cheats::set_enabled(Cheat::InfiniteRestarts, false);
    assert(wdc::cheats::restart_count(2) == 2 && wdc::cheats::charge_restart(2) == 1);
    for (const auto& entry : wdc::cheats::catalog) wdc::cheats::set_enabled(entry.cheat, false);
}
