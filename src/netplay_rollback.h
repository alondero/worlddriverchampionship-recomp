#pragma once
#include "netplay_protocol.h"

// Rollback: an online race runs at once with what is known of the other drivers
// and repeats some steps when their inputs turn out otherwise. Host only; one
// thread. It does not know what a race is: Simulation does.
//
// A tick is one simulation step, numbered from 0. Every seat has one input for
// each. A seat's inputs arrive in order and without gaps (src/netplay_session.h).
namespace wdc::netplay {
// How far a race runs ahead of the slowest driver's inputs: half a second. Then it waits.
inline constexpr uint32_t window = 15;
inline constexpr uint32_t never = 0xFFFFFFFF;
inline constexpr uint32_t check_interval = ticks_per_second;

struct Step {
    std::array<Input, max_players> inputs;
    uint8_t people = 0;             // a bit for each seat that a person drives in this tick
    uint8_t leaving = 0;            // those that the computer takes over at this tick
    bool again = false;             // repeats a tick with better inputs: no sounds, no cameras
};
class Simulation {
public:
    virtual ~Simulation() = default;
    // Keeps the state at the start of a tick, and brings it back. `place` counts from 0 to window.
    virtual void save(int place) = 0;
    virtual void load(int place) = 0;
    virtual void step(uint32_t tick, const Step& step) = 0;
    virtual uint32_t checksum() = 0; // of the state now
    // The state at the start of `tick` cannot change any more. `sum` was taken then.
    virtual void settled(uint32_t tick, uint32_t sum) { (void)tick; (void)sum; }
};

// A press counts once, whatever number of ticks a sample runs: two to catch up,
// or none, which keeps it for the next.
class Presses {
public:
    Input take(Input input) {
        input.buttons |= kept_;
        kept_ = input.buttons & once;
        return input;
    }
    void used(Input& input) {       // a tick has run with it
        input.buttons &= uint8_t(~once);
        kept_ = 0;
    }
private:
    static constexpr uint8_t once = Button::ShiftUp | Button::ShiftDown;
    uint8_t kept_ = 0;
};

class Rollback {
public:
    // `roster`: the seats that people drive at the start. A delay of n ticks gives
    // each own input n ticks to reach the others before it counts.
    // `check_every`: how often the state is summed up. Tests do it with every tick.
    void begin(uint8_t roster, int own, uint32_t delay, uint32_t check_every = check_interval);

    // The next input of another seat. One that is not for the next tick is ignored.
    void add(int seat, uint32_t tick, Input input);
    // The computer drives the seat from `tick` on. Every peer gets the same tick.
    void drop(int seat, uint32_t tick);

    struct Result { bool ran = false; uint32_t again = 0; };
    // Takes the own input, repeats what was wrong and runs the next tick. Without
    // `ran` the race waits for somebody, and the input was not used.
    Result advance(Simulation& simulation, Input own_input);
    // Repeats what was wrong, and no more.
    uint32_t correct(Simulation& simulation);

    uint32_t tick() const { return tick_; }         // the next one to run
    uint32_t confirmed() const;                      // every input before this tick is known
    bool must_wait() const { return tick_ - std::min(tick_, confirmed()) >= window; }
    uint32_t known(int seat) const { return seats_[size_t(seat)].known; }
    uint32_t dropped(int seat) const { return seats_[size_t(seat)].end; }
    // The own inputs of ticks that are not over yet, for the network.
    Input own(uint32_t tick) const { return at(own_, tick); }
    int own_seat() const { return own_; }

private:
    static constexpr uint32_t log = 64;
    static_assert(log > 2 * window);
    struct Seat {
        std::array<Input, log> inputs;  // known ones, by tick
        std::array<Input, log> used;    // what each tick ran with
        uint32_t known = 0;             // ticks below this are
        uint32_t end = 0;               // ticks below this are a person's
    };
    Input at(int seat, uint32_t tick) const;         // or a guess
    void mark(uint32_t tick) { wrong_ = std::min(wrong_, tick); }
    void run(Simulation& simulation, uint32_t tick, bool again);
    void settle(Simulation& simulation);

    std::array<Seat, max_players> seats_;
    std::array<uint32_t, window + 1> sums_{};
    int own_ = 0;
    uint32_t tick_ = 0, delay_ = 0, wrong_ = never, settled_ = 0, check_every_ = check_interval;
};
}
