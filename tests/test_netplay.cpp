#include "netplay_session.h"
#include "netplay_socket.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>

// The online race without a game, sockets or a clock: several sessions on one
// simulated network that delays, loses, repeats and reorders packets.
using namespace wdc::netplay;
#define CHECK(condition) do { if (!(condition)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); std::exit(1); } } while (0)

namespace {
struct Conditions { double delay = 0, jitter = 0, loss = 0, twice = 0; }; // seconds one way, and shares

class Network {
public:
    Network(Conditions conditions, unsigned seed) : conditions(conditions), random(seed) {}
    void send(double now, Address from, Address to, std::span<const uint8_t> data) {
        CHECK(data.size() <= max_packet);
        bytes += data.size();
        ++packets;
        const auto part = [&] { return std::uniform_real_distribution<double>(0, 1)(random); };
        for (int copies = part() < conditions.twice ? 2 : 1; copies > 0; --copies) {
            if (part() < conditions.loss) continue;
            const double late = conditions.delay + (part() * 2 - 1) * conditions.jitter;
            waiting.push_back({now + std::max(late, 0.0005), from, to, {data.begin(), data.end()}});
        }
    }
    template <typename Deliver> void deliver(double now, Deliver deliver) {
        // Those of one moment arrive in any order.
        for (size_t i = 0; i < waiting.size();) {
            if (waiting[i].at > now) { ++i; continue; }
            auto packet = std::move(waiting[i]);
            waiting[i] = std::move(waiting.back());
            waiting.pop_back();
            deliver(packet.from, packet.to, packet.data);
        }
    }
    Conditions conditions;
    size_t bytes = 0, packets = 0;
private:
    struct Waiting { double at; Address from, to; Packet data; };
    std::mt19937 random;
    std::vector<Waiting> waiting;
};

// Something that any wrong, missing or late input changes for good.
class Toy final : public Simulation {
public:
    struct State { uint32_t place[max_players]{}, speed[max_players]{}, random = 1; };
    void save(int place) override { CHECK(place >= 0 && place <= int(window)); kept[place] = state; }
    void load(int place) override { state = kept[place]; }
    void step(uint32_t tick, const Step& step) override {
        CHECK(tick == (step.again ? tick : steps));
        if (!step.again) ++steps; else ++repeated;
        for (int i = 0; i < max_players; ++i) {
            const auto& input = step.inputs[size_t(i)];
            state.random = state.random * 1103515245u + 12345u;
            if (step.people >> i & 1) state.speed[i] += input.throttle * 7u - input.brake * 3u + uint32_t(input.steering) + input.buttons * 1000u;
            else state.speed[i] += state.random >> 24;
            if (step.leaving >> i & 1) state.speed[i] ^= tick * 2654435761u;
            state.place[i] += state.speed[i] + state.place[(i + 1) % max_players] / 2;
        }
    }
    uint32_t checksum() override {
        uint32_t sum = 2166136261u;
        for (const uint32_t word : state.place) sum = (sum ^ word) * 16777619u;
        for (const uint32_t word : state.speed) sum = (sum ^ word) * 16777619u;
        return (sum ^ state.random) * 16777619u;
    }
    void settled(uint32_t tick, uint32_t sum) override {
        CHECK(tick == sums.size());
        sums.push_back(sum);
        if (session && tick == corrupt_at) session->check(0, tick, sum ^ 0x55);
        else if (session) session->check(0, tick, sum);
    }
    State state, kept[window + 1];
    Session* session = nullptr;
    uint32_t steps = 0, repeated = 0, corrupt_at = never;
    std::vector<uint32_t> sums;
};

struct Peer {
    Address address;
    std::unique_ptr<Session> session;
    Rollback rollback;
    Toy toy;
    std::mt19937 hands;
    Input input;
    double next = 0, period = 1.0 / ticks_per_second;
    bool started = false, gone = false;
    uint32_t race = 0, waits = 0;
    std::vector<Event> events;
    int seen(Event::What what) const { return int(std::count_if(events.begin(), events.end(), [&](const Event& e) { return e.what == what; })); }

    void sample(double now) {
        auto& s = *session;
        for (auto& event : s.take_events()) events.push_back(event);
        if (s.state() != Session::State::Open) return;
        if (s.lobby().phase == Phase::Loading && s.race() != race && s.race() != 0) {
            race = s.race();
            started = false;
            s.loaded(race);
        }
        if (race == 0 || !s.running() || s.race() != race) return;
        if (!started) {
            started = true;
            toy = {};
            toy.session = &s;
            rollback.begin(s.lobby().roster, s.seat(), s.input_delay(), 1);
        }
        if (hands() % 6 == 0) {
            input.steering = int8_t(hands());
            input.throttle = uint8_t(hands());
            input.brake = hands() % 4 ? 0 : uint8_t(hands());
            input.buttons = uint8_t(hands() & known_buttons);
        }
        for (int steps = s.pace(); steps > 0; --steps) {
            s.feed(rollback);
            if (!rollback.advance(toy, input).ran) ++waits;
            s.publish(now, rollback);
        }
    }
};

struct Group {
    Network network;
    std::vector<std::unique_ptr<Peer>> peers;
    double now = 1000;
    uint64_t tokens = 99;
    Group(int count, Conditions conditions, unsigned seed) : network(conditions, seed) {
        for (int i = 0; i < count; ++i) add(seed);
    }
    Peer& add(unsigned seed) {
        auto peer = std::make_unique<Peer>();
        const auto i = unsigned(peers.size());
        peer->address = {0x0A000001 + i, uint16_t(4000 + i)};
        peer->hands.seed(seed * 31 + i);
        peer->next = now + 0.004 * i;
        peer->period *= 1.0 + 0.0004 * (i % 3) - 0.0003; // no two clocks are the same
        Link link;
        link.send = [this, from = peer->address](Address to, std::span<const uint8_t> data) { network.send(now, from, to, data); };
        link.random = [this] { return tokens = tokens * 6364136223846793005ull + 1442695040888963407ull; };
        peer->session = std::make_unique<Session>(link);
        Driver driver{"Driver " + std::to_string(i), uint8_t(i), 0, false, {}};
        if (i == 0) peer->session->host(now, 7, driver, {});
        else peer->session->join(now, 7, driver, {{1, 1}, peers[0]->address});
        peers.push_back(std::move(peer));
        return *peers.back();
    }
    void run(double seconds) {
        for (const double until = now + seconds; now < until; now += 0.002) {
            network.deliver(now, [&](Address from, Address to, const Packet& data) {
                for (auto& peer : peers) if (peer->address == to && !peer->gone) peer->session->receive(now, from, data);
            });
            for (auto& peer : peers) {
                if (peer->gone) continue;
                peer->session->update(now);
                if (now < peer->next) continue;
                peer->next += peer->period;
                peer->sample(now);
            }
        }
    }
    template <typename Condition> bool run_until(Condition condition, double patience) {
        for (const double until = now + patience; now < until;) { run(0.05); if (condition()) return true; }
        return false;
    }
    Session& host() { return *peers[0]->session; }
    void start() {
        CHECK(run_until([&] {
            for (size_t i = 1; i < peers.size(); ++i) {
                auto& s = *peers[i]->session;
                if (s.state() == Session::State::Open && s.lobby().sequence != 0 && !s.lobby().seats[size_t(s.seat())].ready) s.set_ready(true);
            }
            return host().obstacle() == Session::Obstacle::None && std::count_if(host().lobby().seats.begin(), host().lobby().seats.end(),
                [](const Seat& seat) { return seat.taken; }) == std::ptrdiff_t(peers.size());
        }, 30));
        CHECK(host().start(now));
    }
    // Every state that all of them have settled is the same.
    void compare(size_t least) {
        for (size_t i = 1; i < peers.size(); ++i) {
            if (peers[i]->gone || peers[i]->session->alone()) continue;
            const auto &one = peers[0]->toy.sums, &other = peers[i]->toy.sums;
            CHECK(std::min(one.size(), other.size()) >= least);
            CHECK(std::equal(one.begin(), one.begin() + std::ptrdiff_t(std::min(one.size(), other.size())), other.begin()));
        }
    }
};

// The matrix of the issue: 600 steps, each of them settled and equal everywhere.
void races() {
    for (const int count : {2, 4, 8}) for (const double delay : {0.0, 0.05, 0.15}) for (const double loss : {0.0, 0.05, 0.15}) {
        Group group(count, {delay, delay > 0 ? 0.02 : 0, loss, 0.02}, unsigned(count * 100 + delay * 1000 + loss * 50));
        group.start();
        const double began = group.now;
        const bool finished = group.run_until([&] { return std::all_of(group.peers.begin(), group.peers.end(), [](const auto& p) { return p->toy.sums.size() > 600; }); }, 60);
        uint32_t repeated = 0, waits = 0;
        for (const auto& peer : group.peers) { repeated = std::max(repeated, peer->toy.repeated); waits = std::max(waits, peer->waits); }
        std::printf("%d players, %3.0f ms one way, %2.0f%% lost: %.1f s for 600 steps, %.1f steps repeated in one, %u waits, %.0f kB/s in all\n", count, delay * 1000, loss * 100,
            group.now - began, double(repeated) / 600, waits, double(group.network.bytes) / (group.now - 1000) / 1000);
        CHECK(finished);
        group.compare(600);
        for (const auto& peer : group.peers) CHECK(peer->seen(Event::What::Dropped) == 0 && peer->seen(Event::What::Alone) == 0);
        // A tenth slower than real time at most, loading and the loss of the first packets included.
        CHECK(group.now - began < 22 + (delay > 0.1 ? 3 : 0) + loss * 20);
    }
}

// Somebody leaves in each of the ways that there are.
void departures() {
    for (const bool says_so : {true, false}) {
        Group group(4, {0.05, 0.02, 0.05, 0.02}, 5);
        group.start();
        group.run(6);
        if (says_so) group.peers[2]->session->leave(group.now);
        group.peers[2]->gone = true;
        group.run(12);
        group.compare(300);
        for (const int i : {0, 1, 3}) {
            const auto& peer = *group.peers[size_t(i)];
            CHECK(peer.seen(Event::What::Dropped) == 1);
            const auto dropped = std::find_if(peer.events.begin(), peer.events.end(), [](const Event& e) { return e.what == Event::What::Dropped; });
            CHECK(dropped->seat == group.peers[0]->events[1].seat || dropped->name.starts_with("Driver "));
            CHECK(dropped->reason == (says_so ? Reason::Left : Reason::Silent));
        }
        // The same tick everywhere.
        int seat = -1;
        for (int i = 1; i < max_players; ++i) if ((group.host().lobby().roster >> i & 1) && group.peers[0]->rollback.dropped(i) != never) seat = i;
        CHECK(seat > 0);
        for (const int i : {1, 3}) CHECK(group.peers[size_t(i)]->rollback.dropped(seat) == group.peers[0]->rollback.dropped(seat));
    }
    { // The host goes: the others race on by themselves.
        Group group(3, {0.03, 0.01, 0, 0}, 6);
        group.start();
        group.run(5);
        group.host().leave(group.now);
        group.peers[0]->gone = true;
        group.run(4);
        for (const int i : {1, 2}) {
            auto& peer = *group.peers[size_t(i)];
            CHECK(peer.seen(Event::What::Alone) == 1 && peer.session->alone());
            const auto before = peer.toy.steps;
            group.run(2);
            CHECK(peer.toy.steps > before + 50);
            peer.session->left(group.now, peer.race);
            group.run(0.1);
            CHECK(peer.session->state() == Session::State::Idle);
        }
    }
    { // The host only leaves the race, and passes the others' inputs on.
        Group group(3, {0.03, 0.01, 0.02, 0}, 7);
        group.start();
        group.run(5);
        group.host().left(group.now, group.peers[0]->race);
        group.peers[0]->race = 0;
        group.run(8);
        const auto &one = group.peers[1]->toy.sums, &other = group.peers[2]->toy.sums;
        CHECK(one.size() > 320 && std::equal(one.begin(), one.begin() + 320, other.begin()));
        CHECK(group.host().lobby().phase == Phase::Racing);
        for (const int i : {1, 2}) group.peers[size_t(i)]->session->left(group.now, group.peers[size_t(i)]->race);
        group.run(1);
        CHECK(group.host().lobby().phase == Phase::Lobby && group.peers[1]->session->lobby().phase == Phase::Lobby);
        // And once more.
        group.start();
        group.run(5);
        group.compare(60);
        CHECK(group.peers[2]->race == 2);
    }
    { // A player whose race went another way is told, and the others stay together.
        Group group(3, {0.03, 0.01, 0.02, 0}, 8);
        group.peers[1]->toy.corrupt_at = never;
        group.start();
        group.run(4);
        group.peers[1]->toy.corrupt_at = 180;
        group.run(8);
        CHECK(group.peers[1]->seen(Event::What::Alone) == 1 && group.peers[2]->seen(Event::What::Alone) == 0);
        CHECK(group.peers[1]->events.back().reason == Reason::OutOfStep);
        group.compare(300);
    }
    { // A player that never loads does not hold the others up for good.
        Group group(3, {0.01, 0, 0, 0}, 9);
        group.start();
        group.peers[2]->race = 1; // believes that it has
        group.run(70);
        CHECK(group.peers[0]->toy.steps > 100 && group.peers[1]->toy.steps > 100);
        CHECK(group.peers[0]->seen(Event::What::Dropped) == 1);
    }
}

void lobby() {
    Group group(3, {0.02, 0, 0, 0}, 3);
    group.run(1);
    auto &host = group.host(), &one = *group.peers[1]->session;
    CHECK(one.state() == Session::State::Open && one.seat() != 0 && one.lobby().seats[0].driver.name == "Driver 0");
    CHECK(one.lobby().seats[size_t(one.seat())].ping >= 38 && one.lobby().seats[size_t(one.seat())].ping <= 48);
    CHECK(host.obstacle() == Session::Obstacle::NotReady);
    one.set_ready(true);
    group.peers[2]->session->set_ready(true);
    group.run(0.5);
    CHECK(host.obstacle() == Session::Obstacle::None);
    // Another race is to be agreed to again.
    Settings settings;
    settings.track = 20;
    settings.laps = 99;
    host.set_settings(settings);
    CHECK(host.lobby().settings == Settings{});
    settings.laps = 5;
    settings.car_class = Class::Gt1;
    host.set_settings(settings);
    group.run(0.5);
    CHECK(one.lobby().settings == settings && host.obstacle() == Session::Obstacle::WrongCar);
    for (auto& peer : group.peers) peer->session->set_driver({"A <b>name</b>\n that is much too long", 20, 1, true, {1, 2, 3}});
    group.run(0.5);
    CHECK(host.obstacle() == Session::Obstacle::NotReady);
    const auto& driver = one.lobby().seats[size_t(group.peers[2]->session->seat())].driver;
    CHECK(driver.name == "A bname/b that is mu" && driver.car == 20 && driver.manual && driver.extras == std::vector<uint8_t>({1, 2, 3}));
    host.remove(group.now, one.seat());
    group.run(0.5);
    CHECK(one.state() == Session::State::Idle && group.peers[1]->events.back().reason == Reason::Removed);

    // Who cannot come in hears why.
    const auto refused = [&](Refusal refusal, uint32_t build) {
        Link link;
        const Address from{77, 77};
        link.send = [&](Address to, std::span<const uint8_t> data) { group.network.send(group.now, from, to, data); };
        link.random = [] { return uint64_t(4242); };
        Session session(link);
        session.join(group.now, build, {"Late", 0, 0, false, {}}, {group.peers[0]->address});
        for (int i = 0; i < 1000 && session.state() == Session::State::Joining; ++i) {
            session.update(group.now);
            group.network.deliver(group.now, [&](Address source, Address to, const Packet& data) {
                if (to == from) session.receive(group.now, source, data);
                else for (auto& peer : group.peers) if (peer->address == to) peer->session->receive(group.now, source, data);
            });
            group.now += 0.005;
        }
        const auto events = session.take_events();
        CHECK(events.size() == 1 && events[0].what == Event::What::Refused && events[0].refusal == refusal);
    };
    refused(Refusal::Build, 8);
    while (group.peers.size() < 9) group.add(3);
    group.run(1);
    CHECK(group.peers.size() == 9);
    refused(Refusal::Full, 7);
    // Names that only look like ones.
    CHECK(clean_name("  \x01\x7F ") == "Driver" && clean_name("J\xC3\xBCrgen") == "J\xC3\xBCrgen" && clean_name("a\xC3") == "a" && clean_name("\xE2\x80\xAEgnp") == "gnp");
}

// A session takes anything: noise, real packets with changed bytes, and those of others.
void fuzz() {
    std::mt19937 random(11);
    std::vector<Packet> real;
    Group group(3, {0.01, 0, 0, 0}, 4);
    group.start();
    const uint64_t token = 0; // what an outsider knows
    Lobby lobby;
    lobby.seats[3] = {true, true, true, 20, {"Somebody", 3, 1, true, std::vector<uint8_t>(max_extras, 9)}};
    InputPacket input;
    input.race = 1;
    input.streams = {{1, 5, std::vector<Input>(20, {1, 2, 3, 4})}};
    FramePacket frame;
    frame.race = 1;
    frame.drops = {{2, Reason::Left, 3}};
    for (uint8_t i = 0; i < 7; ++i) {
        frame.streams.push_back({i, 50, {}});
        for (int n = 0; n < 24; ++n) frame.streams.back().inputs.push_back({int8_t(n), 1, 2, 3});
    }
    for (auto& seat : lobby.seats) seat = lobby.seats[3];
    const Driver driver = lobby.seats[3].driver;
    real = {encode(token, Join{5, 7, "X"}), encode(token, Accept{5, 6, 1}), encode(token, Refuse{5, Refusal::Full}), encode(token, Player{1, true, 1, 0, driver}),
        encode(token, lobby), encode(token, input), encode(token, frame), encode(token, Bye{Reason::Left}), encode_punch()};
    // The largest ones still fit, and come out as they went in.
    for (const auto& packet : real) CHECK(packet.size() <= max_packet);
    Lobby lobby_back;
    FramePacket frame_back;
    CHECK(decode(real[4], lobby_back) && lobby_back.seats[7].driver == driver && decode(real[6], frame_back) && frame_back.streams[6].inputs == frame.streams[6].inputs);
    for (const auto& packet : real) for (size_t size = 0; size < packet.size(); ++size) {
        const std::span<const uint8_t> part(packet.data(), size);
        Join a; Accept b; Refuse c; Player d; Lobby e; InputPacket f; FramePacket g; Bye h;
        CHECK(!decode(part, a) && !decode(part, b) && !decode(part, c) && !decode(part, d) && !decode(part, e) && !decode(part, f) && !decode(part, g) && !decode(part, h));
    }
    // With a player's own token as well: the packets of `peer 2`, spoiled on their way.
    std::vector<Packet> overheard;
    for (int round = 0; round < 200000; ++round) {
        Packet packet;
        if (round % 5 == 0) {
            packet.resize(random() % 300);
            for (auto& byte : packet) byte = uint8_t(random());
        } else {
            packet = real[random() % real.size()];
        }
        for (unsigned n = random() % 5; n > 0 && !packet.empty(); --n) packet[random() % packet.size()] = uint8_t(random());
        if (random() % 9 == 0) packet.resize(random() % 1400);
        const Address from = random() % 2 ? group.peers[random() % 3]->address : Address{uint32_t(random()), uint16_t(random())};
        group.peers[random() % 3]->session->receive(group.now, from, packet);
        if (round % 500 == 0) group.run(0.03);
    }
    group.run(5);
    group.compare(60);
    for (const auto& peer : group.peers) CHECK(peer->seen(Event::What::Dropped) == 0 && peer->seen(Event::What::Alone) == 0);

    // A player that sends nonsense harms only itself.
    Group hostile(3, {0.01, 0, 0, 0}, 14);
    uint64_t stolen = 0;
    auto& bad = *hostile.peers[2];
    Link link;
    link.send = [&](Address to, std::span<const uint8_t> data) {
        Packet packet(data.begin(), data.end());
        if (const auto found = envelope(data)) stolen = found->header.token;
        hostile.network.send(hostile.now, bad.address, to, packet);
        for (int n = 0; n < 3 && stolen != 0; ++n) {
            InputPacket lie;
            lie.race = 1;
            lie.tick = random();
            for (auto& have : lie.have) have = random();
            lie.streams = {{uint8_t(n == 0 ? 2 : random() % 8), uint32_t(n == 0 ? random() % 400 : random()), std::vector<Input>(random() % 64, {int8_t(random()), 9, 9, 1})}};
            hostile.network.send(hostile.now, bad.address, to, encode(stolen, lie));
            auto spoiled = packet;
            if (spoiled.size() > 14) spoiled[14 + random() % (spoiled.size() - 14)] = uint8_t(random());
            hostile.network.send(hostile.now, bad.address, to, spoiled);
        }
    };
    link.random = [] { return uint64_t(31337); };
    bad.session = std::make_unique<Session>(link);
    bad.session->join(hostile.now, 7, {"Bad", 0, 0, false, {}}, {hostile.peers[0]->address});
    for (int i = 0; i < 200 && hostile.host().lobby().phase == Phase::Lobby; ++i) {
        hostile.run(0.1);
        hostile.peers[1]->session->set_ready(true);
        bad.session->set_ready(true);
        hostile.run(0.05);
        hostile.host().start(hostile.now);
    }
    hostile.run(20);
    const auto &one = hostile.peers[0]->toy.sums, &other = hostile.peers[1]->toy.sums;
    const size_t both = std::min(one.size(), other.size());
    CHECK(both > 100 && std::equal(one.begin(), one.begin() + std::ptrdiff_t(both), other.begin()));
    CHECK(hostile.peers[1]->seen(Event::What::Alone) == 0);
}

// Codes, what a STUN server says, and packets between two real sockets of this computer.
// A press shifts once: in the first of two ticks, or in the next sample's when none ran.
void presses() {
    Presses presses;
    const uint8_t up = Button::ShiftUp, back = Button::Reverse;
    Input input = presses.take({1, 2, 3, uint8_t(up | back)});
    CHECK(input.buttons == (up | back));
    presses.used(input);
    CHECK(input.buttons == back && input.steering == 1 && input.throttle == 2);
    CHECK(presses.take({}).buttons == 0);
    presses.take({0, 0, 0, up});            // no tick ran
    input = presses.take({0, 0, 0, Button::ShiftDown});
    CHECK(input.buttons == (up | Button::ShiftDown));
    presses.used(input);
    CHECK(input.buttons == 0 && presses.take({}).buttons == 0);
    // No more than the other side reads.
    FramePacket large, got;
    large.drops.resize(max_players + 3);
    large.streams.resize(max_players + 3);
    CHECK(decode(encode(1, large), got) && got.drops.size() == max_players && got.streams.size() == max_players);
}

void addresses() {
    std::mt19937 random(3);
    int wrong = 0;
    for (int i = 0; i < 2000; ++i) {
        std::vector<Address> some(1 + random() % 2);
        for (auto& address : some) address = {uint32_t(random()) | 1, uint16_t(random() % 65535 + 1)};
        const std::string code = to_code(some);
        CHECK(from_code(code) == some);
        std::string sloppy;                // as people type it
        for (const char c : code) sloppy += c == '-' ? ' ' : char(std::tolower(c));
        CHECK(from_code(sloppy) == some);
        std::string slip = code;
        size_t at = random() % slip.size();
        if (slip[at] == '-') ++at;
        slip[at] = slip[at] == '7' ? '8' : '7';
        if (const auto read = from_code(slip); !read.empty() && read != some) ++wrong;
    }
    CHECK(wrong < 20);                      // one letter that is wrong leads to a wrong address very rarely
    for (const char* text : {"", "-", "hello", "192.168.1.20", "3G00-081A", "3G00-081A-15WE-3G00", "................"}) CHECK(from_code(text).empty());
    CHECK(to_text({0xC0000201, 40977}) == "192.0.2.1:40977");

    // The IPv4 answer of RFC 5769, 2.2, with its software name and without its integrity.
    const std::array<uint8_t, 12> transaction{0xb7, 0xe7, 0xa7, 0x01, 0xbc, 0x34, 0xd6, 0x86, 0xfa, 0x87, 0xdf, 0xae};
    Packet answer{0x01, 0x01, 0x00, 0x1c, 0x21, 0x12, 0xa4, 0x42};
    answer.insert(answer.end(), transaction.begin(), transaction.end());
    for (const uint8_t byte : {0x80, 0x22, 0x00, 0x0b, 0x74, 0x65, 0x73, 0x74, 0x20, 0x76, 0x65, 0x63, 0x74, 0x6f, 0x72, 0x20,
             0x00, 0x20, 0x00, 0x08, 0x00, 0x01, 0xa1, 0x47, 0xe1, 0x12, 0xa6, 0x43}) answer.push_back(byte);
    CHECK(stun_answer(answer, transaction) == (Address{0xC0000201, 32853}));
    for (size_t size = 0; size < answer.size(); ++size) CHECK(!stun_answer({answer.data(), size}, transaction));
    auto other = transaction;
    ++other[5];
    CHECK(!stun_answer(answer, other));
    for (int i = 0; i < 20000; ++i) {
        Packet broken = answer;
        for (int n = 1 + int(random() % 4); n > 0; --n) broken[random() % broken.size()] = uint8_t(random());
        (void)stun_answer(broken, transaction); // only must not read beyond it
    }
    const auto request = stun_request(transaction);
    CHECK(request.size() == 20 && request[1] == 1 && std::equal(transaction.begin(), transaction.end(), request.begin() + 8));

    Socket one, two;
    CHECK(one.open(0).empty() && two.open(0).empty() && one.port() != 0 && two.port() != one.port());
    std::vector<uint8_t> data;
    CHECK(!two.receive(data));
    const Packet sent(max_packet, 0x5A);
    one.send({0x7F000001, two.port()}, sent);
    CHECK(two.wait(2000));
    const auto from = two.receive(data);
    CHECK(from && from->ip == 0x7F000001 && from->port == one.port() && data == sent);
    Socket same;
    CHECK(!same.open(one.port()).empty()); // taken, in plain words
    CHECK(resolve("127.0.0.1:5000", 1) == (Address{0x7F000001, 5000}) && resolve("127.0.0.1", 77) == (Address{0x7F000001, 77}) && !resolve("127.0.0.1:99999", 1));
}
}

int main(int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which.empty() || which == "addresses") addresses();
    if (which.empty() || which == "lobby") lobby();
    if (which.empty() || which == "departures") departures();
    if (which.empty() || which == "fuzz") fuzz();
    if (which.empty() || which == "presses") presses();
    if (which.empty() || which == "races") races();
    std::printf("ok\n");
}
