#include "render_statistics.h"
#include "log.h"
#include "perf_metrics.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <optional>

namespace wdc::render {
namespace {
using Clock = std::chrono::steady_clock;
std::atomic<unsigned> explicit_frames{}, retrace_frames{};
struct Window {
    Clock::time_point begin;
    unsigned pictures = 0, first_explicit = 0, first_retrace = 0;
    uint32_t first_step = 0;
    unsigned late = 0; // pictures
    double latest = 0; // seconds
};
std::optional<Window> window; // game thread
}

bool diagnostics() {
    static const bool enabled = std::getenv("WDC_DIAGNOSTIC") || std::getenv("WDC_RENDER_STATS");
    return enabled;
}
void observe_screen(uint64_t before, uint64_t after, bool explicit_update) {
    if (before == after) return;
    (explicit_update ? explicit_frames : retrace_frames).fetch_add(1, std::memory_order_relaxed);
    static thread_local std::optional<bool> last_owner;
    if (last_owner == explicit_update) return;
    last_owner = explicit_update;
    wdc::log(wdc::LogLevel::Info, "[wdc:render] RT64 accepted presentation owner=%s\n", explicit_update ? "swap" : "retrace");
}
void record_release(const char* reason) {
    window.reset();
    if (diagnostics()) wdc::log(wdc::LogLevel::Info, "[wdc:render] releasing swap presentation: %s\n", reason);
}
void record_rate(DisplayRate rate) {
    window.reset();
    if (diagnostics())
        wdc::log(wdc::LogLevel::Info, "[wdc:render] 30 Hz race, display target %u/%u Hz\n", rate.numerator, rate.denominator);
}
// The race asks for a picture's swap; more than a millisecond after it was due is late.
void record_due(double seconds_late) {
    if (seconds_late > 0.001) perf::late();
    if (!window) return;
    window->late += seconds_late > 0.001;
    window->latest = std::max(window->latest, seconds_late);
}
// A line every two seconds: pictures drawn, race steps taken and RT64's presents.
void record_picture(uint32_t race_step) {
    if (!diagnostics()) return;
    const auto now = Clock::now();
    const unsigned swaps = explicit_frames.load(), retraces = retrace_frames.load();
    if (window) {
        const double seconds = std::chrono::duration<double>(now - window->begin).count();
        if (seconds < 2.0) {
            ++window->pictures;
            return;
        }
        wdc::log(wdc::LogLevel::Info,
            "[wdc:render] %.3f s: %u pictures, %u race steps, %u pictures late by up to %.1f ms, RT64 presented %u on swaps and %u on retraces\n", seconds,
            window->pictures, race_step - window->first_step, window->late, window->latest * 1000, swaps - window->first_explicit, retraces - window->first_retrace);
    }
    window = Window{now, 1, swaps, retraces, race_step};
}
}
