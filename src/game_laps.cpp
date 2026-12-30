#include "game_laps.h"
#include "game_warp.h"
#include "guest_memory.h"
#include "recomp.h"
#include "guest_globals.h"
#include <atomic>

namespace {
std::atomic<int> chosen{};

int arcade_profile_column(int32_t laps) {
    switch (laps) {
    case 1: case 2: return 2;
    case 3: return 3;
    case 4: return 4;
    case 5: case 6: case 7: case 8: case 9: case 10: case 15: case 20: return 5;
    default: return 0;
    }
}
}

void wdc::laps::configure(int quick_race_laps) {
    chosen.store(supported(quick_race_laps) ? quick_race_laps : 0, std::memory_order_relaxed);
}

// career_setup_quick_race (src/game_race_setup.cpp), game thread. course_laps is the
// count just returned by career_track_laps. Mode is the u32 at next_race_kind (config
// +0x84), which the Quick Race menu or a warp wrote before this constructor.
// A saved count of 1..10, 15, or 20 replaces the course count for Arcade and
// Time Attack. Practice (stored as 0 later) and every other mode keep it, as
// does a saved count of 0. Championship uses a different constructor. No guest
// writes and no retained pointer. An explicit warp count wins over this one.
int32_t wdc::laps::quick_race(uint8_t* rdram, int32_t course_laps) {
    const int laps = chosen.load(std::memory_order_relaxed);
    if (!laps || !rdram) return course_laps;
    wdc_require_guest_range(globals::next_race_kind.address, 4, 4);
    const int mode = globals::next_race_kind(rdram);
    const bool applies = mode == int(wdc::warp::Mode::Arcade) || mode == int(wdc::warp::Mode::TimeAttack);
    return applies ? laps : course_laps;
}

// Arcade only: the opponent-profile column the game already uses for that
// length, as in career_setup_versus_race. 1 and 2 use the 2-lap column, 3 and 4 their
// own, and 5..10, 15, and 20 the 5-lap one. Any other count, including 0,
// 11..14, and 16..19, is returned as is and takes the ROM's empty profile
// path. The configuration keeps the chosen count, so the race limit and the
// reward handler still see it.
int32_t wdc::laps::profile_column(int32_t laps) {
    const int column = arcade_profile_column(laps);
    return column ? column : laps;
}
