#pragma once
#include <array>
#include <atomic>
#include <cstdint>

// Who plays at which controller port. Host state only: the SDL thread
// publishes what is connected, and the game thread publishes how many people
// its scene is for. No guest memory and no SDL.
namespace wdc::ports {
inline constexpr int count = 4;

// Bit i: port i has a controller. Port 1 always has one, the keyboard at least.
inline std::atomic<uint32_t> connected{1};
// A scenario's ports, in place of those: set before the runtime starts, see src/game_scenario.cpp.
inline uint32_t scripted = 0;
inline bool has_controller(int port) {
    const uint32_t ports = scripted != 0 ? scripted : connected.load(std::memory_order_acquire);
    return port >= 0 && port < count && (ports >> port & 1);
}

// With one person every device works port 1, so nobody has to find the right
// pad. With more, each port has its own. `change` counts the scenes that must
// not see a button that is already down as a new press.
struct Seats {
    std::atomic<int> people{1};
    std::atomic<uint32_t> change{};
};
inline Seats seats;
inline void seat(int people, bool release_first) {
    if (seats.people.exchange(people, std::memory_order_acq_rel) != people && release_first)
        seats.change.fetch_add(1, std::memory_order_release);
}
inline bool separate() { return seats.people.load(std::memory_order_acquire) > 1; }

enum class Keyboard {
    Auto,        // the first of players 1 and 2 without a gamepad; player 1 if both have one
    Shared,      // always with player 1's gamepad
    FirstPlayer, // player 1 alone: gamepads start at player 2
    SecondPlayer // player 2 alone: the second gamepad is player 3's
};
// A place keeps its gamepad until that is unplugged; the next one that is
// plugged in takes the lowest free place. So a port never changes hands while
// somebody else's pad comes or goes.
inline constexpr int32_t nobody = -1;
struct Places {
    std::array<int32_t, count> pads{nobody, nobody, nobody, nobody}; // SDL instance ids

    int find(int32_t pad) const {
        for (int i = 0; i < count; ++i) if (pad != nobody && pads[i] == pad) return i;
        return -1;
    }
    int plug(int32_t pad) {
        if (const int at = find(pad); at >= 0) return at;
        for (int i = 0; i < count; ++i) if (pads[i] == nobody) { pads[i] = pad; return i; }
        return -1; // a fifth gamepad only works while one person plays
    }
    int unplug(int32_t pad) {
        const int at = find(pad);
        if (at >= 0) pads[at] = nobody;
        return at;
    }
    // The port of a place, or -1 where the keyboard has pushed the last one out.
    static int port_of(int place, Keyboard keyboard, bool swapped) {
        int port = place;
        if (keyboard == Keyboard::FirstPlayer || (keyboard == Keyboard::SecondPlayer && place > 0)) ++port;
        if (port >= count) return -1;
        return swap(port, swapped);
    }
    int keyboard_port(Keyboard keyboard, bool swapped) const {
        int port = keyboard == Keyboard::SecondPlayer ? 1 : 0;
        if (keyboard == Keyboard::Auto && pads[0] != nobody && pads[1] == nobody) port = 1;
        return swap(port, swapped);
    }
    uint32_t occupied(Keyboard keyboard, bool swapped) const {
        uint32_t ports = 1u | 1u << keyboard_port(keyboard, swapped);
        for (int i = 0; i < count; ++i)
            if (const int port = port_of(i, keyboard, swapped); pads[i] != nobody && port >= 0) ports |= 1u << port;
        return ports;
    }
    static int swap(int port, bool swapped) { return swapped && port < 2 ? 1 - port : port; }
};
}
