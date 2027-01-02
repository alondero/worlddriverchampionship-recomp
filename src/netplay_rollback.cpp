#include "netplay_rollback.h"
#include <algorithm>
#include <utility>

namespace wdc::netplay {
void Rollback::begin(uint8_t roster, int own, uint32_t delay, uint32_t check_every) {
    *this = {};
    own_ = own;
    delay_ = std::min(delay, window - 1);
    check_every_ = std::max(check_every, 1u);
    for (int i = 0; i < max_players; ++i) seats_[size_t(i)].end = roster >> i & 1 ? never : 0;
    seats_[size_t(own)].known = delay_;
}
uint32_t Rollback::confirmed() const {
    uint32_t least = never;
    for (const auto& seat : seats_) if (seat.known < seat.end) least = std::min(least, seat.known);
    return least;
}
Input Rollback::at(int number, uint32_t tick) const {
    const auto& seat = seats_[size_t(number)];
    if (tick < seat.known) return seat.inputs[tick % log];
    if (seat.known == 0) return {};
    return seat.inputs[(seat.known - 1) % log]; // hands stay where they were
}
void Rollback::add(int number, uint32_t tick, Input input) {
    auto& seat = seats_[size_t(number)];
    if (number == own_ || tick != seat.known || tick >= seat.end || tick >= tick_ + log / 2) return;
    // The guess for later ticks follows this input, so they are compared as well.
    seat.inputs[tick % log] = input;
    ++seat.known;
    for (uint32_t later = tick; later < tick_; ++later)
        if (!(at(number, later) == seat.used[later % log])) { mark(later); break; }
}
void Rollback::drop(int number, uint32_t tick) {
    auto& seat = seats_[size_t(number)];
    if (seat.end <= tick) return;
    seat.end = tick;
    if (tick < tick_) mark(tick);
}
void Rollback::run(Simulation& simulation, uint32_t tick, bool again) {
    simulation.save(int(tick % (window + 1)));
    if (tick % check_every_ == 0) sums_[tick % (window + 1)] = std::max(simulation.checksum(), 1u); // 0 means none
    Step step;
    step.again = again;
    for (int i = 0; i < max_players; ++i) {
        auto& seat = seats_[size_t(i)];
        if (tick < seat.end) {
            step.people |= uint8_t(1 << i);
            step.inputs[size_t(i)] = seat.used[tick % log] = at(i, tick);
        } else if (tick == seat.end) {
            step.leaving |= uint8_t(1 << i);
        }
    }
    simulation.step(tick, step);
}
uint32_t Rollback::correct(Simulation& simulation) {
    const uint32_t from = std::exchange(wrong_, never);
    if (from >= tick_) return 0;
    simulation.load(int(from % (window + 1)));
    for (uint32_t tick = from; tick < tick_; ++tick) run(simulation, tick, true);
    return tick_ - from;
}
void Rollback::settle(Simulation& simulation) {
    for (const uint32_t end = std::min(confirmed() == never ? never : confirmed() + 1, tick_); settled_ < end; ++settled_)
        if (settled_ % check_every_ == 0) simulation.settled(settled_, sums_[settled_ % (window + 1)]);
}
Rollback::Result Rollback::advance(Simulation& simulation, Input own_input) {
    Result result;
    result.again = correct(simulation);
    settle(simulation);
    if (must_wait()) return result;
    auto& seat = seats_[size_t(own_)];
    if (seat.known < seat.end && seat.known == tick_ + delay_) seat.inputs[seat.known++ % log] = own_input;
    run(simulation, tick_++, false);
    settle(simulation);
    result.ran = true;
    return result;
}
}
