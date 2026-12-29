#include "game_framerate.h"
#include <atomic>

namespace {
std::atomic<bool> faster_menus_wanted{};
// Game thread only.
bool faster_menus = false, counts = true;
double samples_shown = 1;
int32_t menu_samples = 0; // since the last menu picture that counted
}

void wdc::framerate::configure(bool faster_menus) { faster_menus_wanted.store(faster_menus, std::memory_order_relaxed); }

void wdc::framerate::start_worker(uint32_t callback, int32_t divider) {
    faster_menus = callback == 0 && divider == 0 && faster_menus_wanted.load(std::memory_order_relaxed);
    menu_samples = 0;
    set_picture(true, 1);
}

// The ROM's menu takes two samples for each picture. At one a picture, every
// second one counts; a slow picture that takes two or more always does.
void wdc::framerate::begin_menu_picture(int32_t samples) {
    if (!faster_menus) return;
    menu_samples += samples;
    const bool whole = menu_samples >= 2;
    if (whole) menu_samples = 0;
    set_picture(whole, samples * 0.5);
}

bool wdc::framerate::counts_picture() { return counts; }
double wdc::framerate::picture_samples() { return samples_shown; }
void wdc::framerate::set_picture(bool counts_now, double samples) {
    counts = counts_now;
    samples_shown = samples;
}

// USA func_800013DC (src/game_swap.cpp), game thread. When true, a message is
// posted to the retrace queue before the first of its two waits. That wait is
// what holds the menus at 30 pictures a second; the swap still happens on the
// next retrace.
extern "C" uint32_t wdc_framerate_preswap() { return faster_menus; }
