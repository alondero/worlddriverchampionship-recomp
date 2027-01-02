#pragma once
#include "netplay_protocol.h"
#include "netplay_rollback.h"
#include <functional>
#include <map>
#include <utility>

// One player's part in a group that races online: who is there, what will be
// raced, and the inputs of the race. Host only. It has no clock and no socket:
// every call says what time it is, in seconds, and `Link` sends. Not thread-safe;
// src/netplay.cpp guards it.
//
// Everybody talks to the host alone, seat 0, which passes the inputs on and
// decides who has dropped out and at which tick.
namespace wdc::netplay {
struct Link {
    std::function<void(Address, std::span<const uint8_t>)> send;
    std::function<uint64_t()> random;   // for tokens: nobody may guess it
};
struct Event {
    enum class What { Joined, Left, Started, Dropped, Alone, Refused, Ended };
    What what{};
    int seat = -1;                      // Joined, Left, Dropped
    std::string name{};
    Reason reason{};                    // Left, Dropped, Alone, Ended
    Refusal refusal{};                  // Refused
};

class Session {
public:
    enum class State { Idle, Joining, Open };

    explicit Session(Link link) : link_(std::move(link)) {}
    void host(double now, uint32_t build, Driver driver, const Settings& settings);
    // Tries every address until one answers: a code may hold a public one and a local one.
    void join(double now, uint32_t build, Driver driver, std::vector<Address> hosts, double patience = 10);
    void leave(double now);             // says goodbye
    void receive(double now, Address from, std::span<const uint8_t> data);
    void update(double now);            // timeouts and everything that is due to be sent

    State state() const { return state_; }
    bool hosting() const { return hosting_; }
    int seat() const { return seat_; }
    const Lobby& lobby() const { return lobby_; }
    std::vector<Event> take_events() { return std::exchange(events_, {}); }

    // The lobby.
    void set_driver(Driver driver);     // a change takes the own readiness back
    void set_ready(bool ready);
    void set_settings(const Settings& settings); // the host; only between races
    void remove(double now, int seat);  // the host
    enum class Obstacle { None, NotHost, Racing, Alone, NotReady, WrongCar };
    Obstacle obstacle() const;          // what keeps the host from starting
    bool start(double now);             // the host

    // The race. A race is announced with Phase::Loading; its number says which.
    void loaded(uint32_t race);
    bool running() const { return race_.running; }
    uint32_t race() const { return race_.number; }
    void left(double now, uint32_t race); // out of it again, finished or not

    // After every simulation step: the own inputs up to the one for `rollback`'s
    // newest tick are on their way, and its checks are compared.
    void publish(double now, const Rollback& rollback);
    void check(double now, uint32_t tick, uint32_t sum);
    // Hands everything over that has arrived since.
    void feed(Rollback& rollback);
    // How many steps the next sample should run: 1, or 0 or 2 to keep up with the host's clock.
    int pace();
    uint32_t input_delay() const;       // for a new race, from the round trip
    // Seconds without news of the one the race waits for; 0 while it does not wait.
    double silence(double now) const;
    uint16_t ping() const;              // ms, the own one to the host; the host's is the worst
    bool alone() const { return race_.alone; } // out of the group's race: the computer has the other cars
    const std::string& racer(int seat) const { return race_.names[size_t(seat)]; } // of this race, also after it left

private:
    static constexpr uint32_t log = 256;
    struct Track {
        std::array<Input, log> inputs;
        uint32_t known = 0, end = 0;
        Reason reason{};
    };
    struct Race {
        uint32_t number = 0;
        uint8_t roster = 0;
        bool running = false, alone = false, own_left = false;
        std::array<Track, max_players> tracks;
        std::array<std::string, max_players> names;
        uint32_t tick = 0;
        double began = 0, left_at = 0;
        std::map<uint32_t, std::array<std::optional<uint32_t>, max_players>> checks;
    };
    struct Peer {                       // the host's view of a client, or a client's of the host
        Address address;
        uint64_t token = 0, nonce = 0;
        bool known = false;             // it has answered with its token
        double heard = 0, lobby_due = 0, inputs_due = 0;
        uint32_t sequence = 0, loaded = 0, left = 0;
        std::array<uint32_t, max_players> have{};
        uint16_t their_time = 0;
        double their_time_at = -1;
        float round_trip = -1;          // ms
        double ahead_at = 0;
        uint32_t tick = 0;
    };

    void send(const Peer& peer, const Packet& packet) { link_.send(peer.address, packet); }
    Times times(double now, const Peer& peer) const;
    void note(double now, Peer& peer, const Times& times);
    uint32_t tick(double now) const;
    bool append(Track& track, uint32_t tick, Input input);
    void drop(int seat, uint32_t tick, Reason reason);
    void empty_seat(int seat, Reason reason);
    void begin_race(double now, uint32_t number, uint8_t roster);
    void go_alone(Reason reason);
    void end(Reason reason);
    void compare();
    void send_inputs(double now, int seat);
    void host_receive(double now, Address from, const Envelope& envelope, std::span<const uint8_t> data);
    void client_receive(double now, Address from, const Envelope& envelope, std::span<const uint8_t> data);
    void update_host(double now);
    void update_client(double now);
    void tell_lobby(double now);

    Link link_;
    State state_ = State::Idle;
    bool hosting_ = false, host_gone_ = false;
    int seat_ = 0;
    uint32_t build_ = 0;
    Lobby lobby_;
    Race race_;
    std::array<Peer, max_players> peers_; // by seat; a client has only 0, the host
    std::vector<Event> events_;
    // A client's own side.
    Player self_;
    std::vector<Address> hosts_;
    double join_until_ = 0, join_due_ = 0;
    bool driver_changed_ = false;
    float ahead_ = 0;
    int pace_wait_ = 0;
};
}
