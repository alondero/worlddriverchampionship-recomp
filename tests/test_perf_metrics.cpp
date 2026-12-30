#undef NDEBUG
#include "perf_metrics.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <thread>
#include <vector>

using namespace wdc;

namespace {
bool near(float a, float b, float by) { return std::fabs(a - b) <= by; }

void summaries() {
    assert(perf::summarize(nullptr, 0).fps == 0);
    std::vector<float> steady(200, 10.0f);
    assert(near(perf::summarize(steady.data(), 200).fps, 100, 0.01f) && near(perf::summarize(steady.data(), 200).low_fps, 100, 0.01f));
    steady[7] = steady[90] = 50;                                // the slowest hundredth of 200 is 2
    steady[3] = std::numeric_limits<float>::quiet_NaN();        // left out
    const auto s = perf::summarize(steady.data(), 200);
    assert(s.worst_ms == 50 && s.low_fps < s.fps);
}

void rings() {
    perf::Ring ring;
    std::array<float, perf::history> out;
    assert(ring.copy(out) == 0);
    for (int i = 0; i < 3; ++i) ring.add(float(i));
    assert(ring.copy(out) == 3 && out[0] == 0 && out[2] == 2);
    for (int i = 3; i < int(perf::history) + 10; ++i) ring.add(float(i));
    assert(ring.copy(out) == perf::history && out[0] == 10 && out[perf::history - 1] == float(perf::history + 9));
}

void recorders() {
    double now = 100;
    for (int i = 0; i < 120; ++i) {
        perf::present(now);
        perf::gpu_time(2);
        perf::gpu_time(3);
        assert(perf::take_gpu_time() == 5 && perf::take_gpu_time() == 0);
        if (i % 2 == 0) perf::step(now);
        now += 1.0 / 60;
    }
    perf::present(now + 30);                                    // a loading screen is no slow picture
    perf::gpu_time(std::numeric_limits<double>::infinity());
    assert(perf::take_gpu_time() == 0);
    perf::late();
    perf::arenas(1000, 2000);
    perf::resolution(2.5f, true, 16.7f);
    const auto s = perf::snapshot(now);
    assert(near(s.pictures.fps, 60, 0.1f) && s.pictures.worst_ms < 17 && s.presents == 121);
    assert(near(s.gpu_ms, 5, 0.01f) && near(s.steps_per_second, 30, 0.6f) && s.late == 1);
    assert(s.arena_free == 1000 && s.second_arena_free == 2000 && s.resolution == 2.5f && s.dynamic && s.target_ms == 16.7f);
    assert(perf::snapshot(now + 5).steps_per_second == 0);      // no race any more
}

void threads() {
    perf::Ring ring;
    std::thread writer([&] { for (int i = 0; i < 200000; ++i) ring.add(1); });
    std::array<float, perf::history> out;
    for (int i = 0; i < 2000; ++i)
        for (std::size_t n = ring.copy(out), at = 0; at < n; ++at) assert(out[at] == 1);
    writer.join();
}
}

int main() {
    summaries();
    rings();
    recorders();
    threads();
    std::cout << "performance metrics tests passed\n";
}
