#pragma once
#include <algorithm>
#include <cmath>

// Lowers the internal resolution while the GPU needs too much of a picture's
// time and raises it again when there is room. Falls fast, rises slowly, and a
// single slow picture changes nothing, because each change makes RT64 allocate
// its render targets again.
namespace wdc::dynamic_resolution {
struct Limits {
    float least = 1, most = 4;      // multipliers of the N64 picture
    float budget_ms = 14;           // GPU time that a picture may take
    bool operator==(const Limits&) const = default;
};

class Controller {
public:
    static constexpr float step = 0.5f;
    static constexpr int slow_pictures = 8;         // in a row, before it falls
    static constexpr float down_wait = 0.25f, up_wait = 1.5f, most_up_wait = 12.0f; // seconds

    void configure(Limits limits) {
        limits.least = std::clamp(limits.least, step, 16.0f);
        limits.most = std::clamp(limits.most, limits.least, 16.0f);
        limits.budget_ms = std::max(limits.budget_ms, 0.01f);
        const bool first = scale_ == 0;
        if (!first && limits == limits_) return;
        limits_ = limits;
        scale_ = first ? limits.most : std::clamp(scale_, limits.least, limits.most);
        settle();
    }
    // A finished picture's GPU time, at a time in seconds that never falls.
    float picture(float gpu_ms, double now) {
        if (!(gpu_ms >= 0) || !std::isfinite(gpu_ms) || scale_ == 0) return scale_;
        average_ = seen_ == 0 ? gpu_ms : average_ + (gpu_ms - average_) * 0.15f;
        ++seen_;
        slow_ = gpu_ms > limits_.budget_ms ? slow_ + 1 : 0;
        const double since = now - changed_;
        if (slow_ >= slow_pictures && average_ > limits_.budget_ms) {
            roomy_since_ = -1;
            if (since < down_wait || scale_ <= limits_.least) return scale_;
            // It soon ran out of time after rising: wait longer next time.
            if (rose_ && since < 6.0) wait_ = std::min(wait_ * 2, most_up_wait);
            const float wanted = scale_ * std::sqrt(limits_.budget_ms / average_);
            change(std::min(std::floor(wanted / step) * step, scale_ - step), now, false);
            return scale_;
        }
        // The cost of a picture grows with its pixels.
        const float next = std::min(scale_ + step, limits_.most), growth = next / scale_;
        const bool room = next > scale_ && average_ * growth * growth < limits_.budget_ms * 0.9f;
        if (!room) {
            roomy_since_ = -1;
        } else if (roomy_since_ < 0) {
            roomy_since_ = now;
        } else if (now - roomy_since_ >= wait_ && since >= wait_) {
            if (rose_ && since > 20.0) wait_ = up_wait;
            change(next, now, true);
        }
        return scale_;
    }
    float scale() const { return scale_; }
    float average() const { return average_; }
    unsigned changes() const { return changes_; }

private:
    void settle() { average_ = 0; seen_ = slow_ = 0; roomy_since_ = -1; }
    void change(float to, double now, bool up) {
        scale_ = std::clamp(to, limits_.least, limits_.most);
        changed_ = now;
        rose_ = up;
        ++changes_;
        settle();
    }
    Limits limits_;
    float scale_ = 0, average_ = 0, wait_ = up_wait;
    int seen_ = 0, slow_ = 0;
    unsigned changes_ = 0;
    double changed_ = -1e9, roomy_since_ = -1;
    bool rose_ = false;
};
}
