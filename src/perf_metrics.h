#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

// How well the game runs, for the performance overlay and scenario reports.
// The recorders only store into atomics: no lock, allocation or log.
namespace wdc::perf {
inline constexpr std::size_t history = 256;

// The newest `history` values of one writer; any thread may copy them. A copy
// taken during a write may hold the value that is being replaced.
class Ring {
public:
    void add(float value);
    std::size_t copy(std::array<float, history>& out) const; // oldest first
    void clear() { count_.store(0, std::memory_order_release); }
private:
    std::array<std::atomic<float>, history> values_{};
    std::atomic<uint64_t> count_{};
};

struct Summary {
    float fps = 0, low_fps = 0;     // low: over the slowest hundredth of the pictures
    float mean_ms = 0, worst_ms = 0;
};
Summary summarize(const float* milliseconds, std::size_t count);

struct Snapshot {
    Summary pictures;
    std::array<float, history> graph{}; // milliseconds between presents, oldest first
    std::size_t graph_count = 0;
    float gpu_ms = 0;               // of the newest picture, smoothed
    float steps_per_second = 0;     // of the race simulation, 0 outside a race
    unsigned late = 0;              // pictures shown over a millisecond after they were due, since the race started or went on
    float resolution = 0;           // multiplier in use, 0 when it follows the window
    bool dynamic = false;
    float target_ms = 0;            // a picture's time at the chosen rate, 0 for none
    uint32_t arena_free = 0, second_arena_free = 0; // least free bytes of the newest pictures
    uint64_t presents = 0;
};

// Presentation thread, after a present reached the screen. Seconds, steady clock.
void present(double now);
// RT64's workload thread: the GPU time of one task; `present` sums them up.
void gpu_time(double milliseconds);
// The GPU time of the tasks since the last call. Presentation thread.
float take_gpu_time();
void step(double now);                                      // game thread, a race step
void late();                                                // game thread
void arenas(uint32_t first_free, uint32_t second_free);     // game thread
void resolution(float multiplier, bool dynamic, float target_ms); // graphics thread
Snapshot snapshot(double now);
}
