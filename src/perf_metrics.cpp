#include "perf_metrics.h"
#include <algorithm>
#include <cmath>
#include <functional>

namespace wdc::perf {
namespace {
constexpr auto relaxed = std::memory_order_relaxed;
Ring presents;
std::atomic<double> last_present{}, first_step{}, last_step{};
std::atomic<uint64_t> present_count{};
std::atomic<double> gpu_sum{};
std::atomic<float> gpu_smooth{}, step_rate{}, used_resolution{}, used_target{};
std::atomic<bool> used_dynamic{};
std::atomic<unsigned> late_pictures{};
std::atomic<uint32_t> first_arena{}, second_arena{};
unsigned steps_in_window = 0; // game thread
constexpr double gap = 1.0;   // seconds without one: loading, not a slow picture
}

void Ring::add(float value) {
    const uint64_t at = count_.load(relaxed);
    values_[at % history].store(value, relaxed);
    count_.store(at + 1, std::memory_order_release);
}
std::size_t Ring::copy(std::array<float, history>& out) const {
    const uint64_t count = count_.load(std::memory_order_acquire), held = std::min<uint64_t>(count, history);
    for (uint64_t i = 0; i < held; ++i) out[i] = values_[(count - held + i) % history].load(relaxed);
    return std::size_t(held);
}

Summary summarize(const float* milliseconds, std::size_t count) {
    std::array<float, history> sorted;
    std::size_t kept = 0;
    double sum = 0;
    for (std::size_t i = 0; i < count && kept < history; ++i) {
        const float value = milliseconds[i];
        if (!std::isfinite(value) || !(value > 0)) continue;
        sorted[kept++] = value;
        sum += value;
    }
    if (kept == 0) return {};
    std::sort(sorted.begin(), sorted.begin() + kept, std::greater<>());
    const std::size_t slow = std::max<std::size_t>(kept / 100, 1);
    double slow_sum = 0;
    for (std::size_t i = 0; i < slow; ++i) slow_sum += sorted[i];
    return {float(1000.0 * double(kept) / sum), float(1000.0 * double(slow) / slow_sum), float(sum / double(kept)), sorted[0]};
}

void present(double now) {
    const double before = last_present.exchange(now, relaxed);
    present_count.fetch_add(1, relaxed);
    if (before > 0 && now > before && now - before < gap) presents.add(float((now - before) * 1000.0));
}
void gpu_time(double milliseconds) {
    if (std::isfinite(milliseconds) && milliseconds > 0 && milliseconds < 10000) gpu_sum.fetch_add(milliseconds, relaxed);
}
float take_gpu_time() {
    const float taken = float(gpu_sum.exchange(0, relaxed));
    const float before = gpu_smooth.load(relaxed);
    if (taken > 0) gpu_smooth.store(before > 0 ? before + (taken - before) * 0.1f : taken, relaxed);
    return taken;
}
void step(double now) {
    const double before = last_step.exchange(now, relaxed);
    if (!(now - before < gap)) {
        first_step.store(now, relaxed);
        steps_in_window = 0;
        late_pictures.store(0, relaxed); // a new race, or the end of a pause
        return;
    }
    ++steps_in_window;
    const double window = now - first_step.load(relaxed);
    if (window < 1.0) return;
    step_rate.store(float(double(steps_in_window) / window), relaxed);
    first_step.store(now, relaxed);
    steps_in_window = 0;
}
void late() { late_pictures.fetch_add(1, relaxed); }
void arenas(uint32_t first_free, uint32_t second_free) {
    first_arena.store(first_free, relaxed);
    second_arena.store(second_free, relaxed);
}
void resolution(float multiplier, bool dynamic, float target_ms) {
    used_resolution.store(multiplier, relaxed);
    used_dynamic.store(dynamic, relaxed);
    used_target.store(target_ms, relaxed);
}
Snapshot snapshot(double now) {
    Snapshot s;
    s.graph_count = presents.copy(s.graph);
    s.pictures = summarize(s.graph.data(), s.graph_count);
    s.gpu_ms = gpu_smooth.load(relaxed);
    s.steps_per_second = now - last_step.load(relaxed) < gap ? step_rate.load(relaxed) : 0;
    s.late = late_pictures.load(relaxed);
    s.resolution = used_resolution.load(relaxed);
    s.dynamic = used_dynamic.load(relaxed);
    s.target_ms = used_target.load(relaxed);
    s.arena_free = first_arena.load(relaxed);
    s.second_arena_free = second_arena.load(relaxed);
    s.presents = present_count.load(relaxed);
    return s;
}
}
