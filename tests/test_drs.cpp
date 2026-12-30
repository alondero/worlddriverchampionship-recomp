#undef NDEBUG
#include "dynamic_resolution.h"
#include <cassert>
#include <iostream>
#include <limits>

using namespace wdc::dynamic_resolution;

namespace {
constexpr double picture = 1.0 / 60;
// A GPU whose time grows with the pixels, `cost` milliseconds at 1x.
struct Run {
    Controller controller;
    double now = 0;
    void seconds(double count, float cost) {
        for (const double end = now + count; now < end; now += picture)
            controller.picture(cost * controller.scale() * controller.scale(), now);
    }
};

void starts_at_most_and_stays() {
    Run run;
    run.controller.configure({1, 4, 14});
    assert(run.controller.scale() == 4);
    run.seconds(20, 0.5f);
    assert(run.controller.scale() == 4 && run.controller.changes() == 0);
}

void falls_and_rises() {
    Run run;
    run.controller.configure({1, 4, 14});
    run.seconds(2, 3);              // 48 ms at 4x; 2x costs 12
    const float low = run.controller.scale();
    assert(low >= 1 && low <= 2);
    run.seconds(30, 0.5f);          // easy again
    assert(run.controller.scale() == 4);
}

void one_slow_picture_changes_nothing() {
    Run run;
    run.controller.configure({1, 4, 14});
    run.seconds(1, 0.5f);
    run.controller.picture(200, run.now);
    run.seconds(1, 0.5f);
    assert(run.controller.scale() == 4 && run.controller.changes() == 0);
}

void does_not_swing() {
    Run run;
    run.controller.configure({1, 4, 14});
    run.seconds(60, 2);             // fits 2.5x
    assert(run.controller.scale() >= 2 && run.controller.scale() <= 2.5f);
    assert(run.controller.changes() <= 8);
}

void stays_within_limits() {
    Run run;
    run.controller.configure({2, 3, 14});
    run.seconds(10, 100);
    assert(run.controller.scale() == 2);
    run.controller.configure({3, 6, 1000});
    assert(run.controller.scale() == 3);
    run.controller.configure({5, 1, 14});  // a wrong order still gives one size
    assert(run.controller.scale() == 5);
    const float before = run.controller.scale();
    run.controller.picture(std::numeric_limits<float>::quiet_NaN(), run.now);
    run.controller.picture(-1, run.now);
    assert(run.controller.scale() == before);
}
}

int main() {
    starts_at_most_and_stays();
    falls_and_rises();
    one_slow_picture_changes_nothing();
    does_not_swing();
    stays_within_limits();
    std::cout << "dynamic resolution tests passed\n";
}
