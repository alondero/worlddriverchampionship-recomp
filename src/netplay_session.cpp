#include "netplay_session.h"
#include <algorithm>
#include <cmath>

namespace wdc::netplay {
namespace {
constexpr double lobby_interval = 0.25, racing_lobby_interval = 1, join_interval = 0.25, unanswered = 3;
constexpr double input_interval = 1.0 / ticks_per_second, relay_interval = 0.010;
constexpr double lobby_silence = 10, race_silence = 5, loading_patience = 60;
constexpr uint32_t most_in_packet = 24;
constexpr int goodbyes = 3; // one may get lost

uint16_t milliseconds(double now) { return uint16_t(uint64_t(now * 1000.0)); }
}

void Session::host(double, uint32_t build, Driver driver, const Settings& settings) {
    *this = Session(std::move(link_));
    state_ = State::Open;
    hosting_ = true;
    build_ = build;
    lobby_.settings = valid(settings) ? settings : Settings{};
    driver.name = clean_name(driver.name);
    lobby_.seats[0] = {true, false, false, 0, std::move(driver)};
}
void Session::join(double now, uint32_t build, Driver driver, std::vector<Address> hosts, double patience) {
    *this = Session(std::move(link_));
    state_ = State::Joining;
    build_ = build;
    hosts_ = std::move(hosts);
    driver.name = clean_name(driver.name);
    self_.driver = std::move(driver);
    peers_[0].nonce = link_.random();
    join_until_ = now + patience;
}
void Session::leave(double now) {
    (void)now;
    if (state_ == State::Open)
        for (int i = 0; i < max_players; ++i)
            if (const auto& peer = peers_[size_t(i)]; peer.token != 0)
                for (int n = 0; n < goodbyes; ++n) send(peer, encode(peer.token, Bye{hosting_ ? Reason::HostClosed : Reason::Left}));
    *this = Session(std::move(link_));
}
void Session::end(Reason reason) {
    auto events = std::move(events_);
    events.push_back({Event::What::Ended, -1, {}, reason});
    *this = Session(std::move(link_));
    events_ = std::move(events);
}

// Round trips ------------------------------------------------------------------

Times Session::times(double now, const Peer& peer) const {
    Times result;
    result.sent = milliseconds(now);
    if (peer.their_time_at >= 0 && now - peer.their_time_at < 30) {
        result.answers = true;
        result.echo = peer.their_time;
        result.held = uint16_t((now - peer.their_time_at) * 1000.0);
    }
    return result;
}
void Session::note(double now, Peer& peer, const Times& times) {
    peer.their_time = times.sent;
    peer.their_time_at = now;
    if (!times.answers) return;
    const auto trip = uint16_t(milliseconds(now) - times.echo - times.held);
    if (trip > 5000) return; // an old packet, or nonsense
    peer.round_trip = peer.round_trip < 0 ? float(trip) : peer.round_trip + (float(trip) - peer.round_trip) * 0.1f;
}
uint16_t Session::ping() const {
    float worst = 0;
    for (int i = 0; i < max_players; ++i) if (peers_[size_t(i)].token != 0) worst = std::max(worst, peers_[size_t(i)].round_trip);
    return uint16_t(std::min(worst, 9999.0f));
}
uint32_t Session::input_delay() const {
    // One step hides the samples' and the packets' own timing. More of a long way is
    // better repeated than felt in the steering.
    const int trip = ping();
    return trip < 70 ? 1u : trip < 160 ? 2u : 3u;
}

// The lobby --------------------------------------------------------------------

void Session::set_driver(Driver driver) {
    driver.name = clean_name(driver.name);
    Driver& own = hosting_ ? lobby_.seats[0].driver : self_.driver;
    if (own == driver) return;
    own = std::move(driver);
    set_ready(false);
    driver_changed_ = true;
}
void Session::set_ready(bool ready) {
    if (hosting_) lobby_.seats[0].ready = ready;
    else self_.ready = ready;
    driver_changed_ = true;
}
void Session::set_settings(const Settings& settings) {
    if (!hosting_ || lobby_.phase != Phase::Lobby || !valid(settings) || settings == lobby_.settings) return;
    lobby_.settings = settings;
    driver_changed_ = true;
}
Session::Obstacle Session::obstacle() const {
    if (!hosting_ || state_ != State::Open) return Obstacle::NotHost;
    if (lobby_.phase != Phase::Lobby) return Obstacle::Racing;
    int people = 0;
    for (int i = 0; i < max_players; ++i) {
        const auto& seat = lobby_.seats[size_t(i)];
        if (!seat.taken) continue;
        ++people;
        if (!allowed(lobby_.settings.car_class, seat.driver.car)) return Obstacle::WrongCar;
        if (i != 0 && !seat.ready) return Obstacle::NotReady;
    }
    return people < 2 ? Obstacle::Alone : Obstacle::None;
}
bool Session::start(double now) {
    if (obstacle() != Obstacle::None) return false;
    lobby_.phase = Phase::Loading;
    lobby_.seed = uint32_t(link_.random());
    lobby_.roster = 0;
    for (int i = 0; i < max_players; ++i) {
        auto& seat = lobby_.seats[size_t(i)];
        seat.in_race = seat.taken;
        if (seat.taken) lobby_.roster |= uint8_t(1 << i);
    }
    begin_race(now, ++lobby_.race, lobby_.roster);
    driver_changed_ = true;
    return true;
}
void Session::remove(double now, int seat) {
    (void)now;
    if (!hosting_ || seat < 1 || seat >= max_players || peers_[size_t(seat)].token == 0) return;
    for (int n = 0; n < goodbyes; ++n) send(peers_[size_t(seat)], encode(peers_[size_t(seat)].token, Bye{Reason::Removed}));
    empty_seat(seat, Reason::Removed);
}
void Session::empty_seat(int number, Reason reason) {
    auto& seat = lobby_.seats[size_t(number)];
    if (race_.number != 0 && seat.in_race) drop(number, race_.tracks[size_t(number)].known, reason);
    else if (seat.taken) events_.push_back({Event::What::Left, number, seat.driver.name, reason});
    seat = {};
    peers_[size_t(number)] = {};
    driver_changed_ = true;
}

// The race ---------------------------------------------------------------------

void Session::begin_race(double now, uint32_t number, uint8_t roster) {
    race_ = {};
    race_.number = number;
    race_.roster = roster;
    race_.began = now;
    for (size_t i = 0; i < size_t(max_players); ++i) {
        race_.tracks[i].end = roster >> i & 1 ? never : 0;
        if (roster >> i & 1) race_.names[i] = lobby_.seats[i].driver.name;
    }
    for (auto& peer : peers_) {
        peer.have = {};
        peer.tick = 0;
        peer.ahead_at = 0;
    }
    ahead_ = 0;
    pace_wait_ = 0;
    events_.push_back({Event::What::Started});
}
bool Session::append(Track& track, uint32_t tick, Input input) {
    if (tick != track.known || tick >= track.end) return false;
    track.inputs[tick % log] = input;
    ++track.known;
    return true;
}
void Session::drop(int seat, uint32_t tick, Reason reason) {
    auto& track = race_.tracks[size_t(seat)];
    if (track.end <= tick) return;
    track.end = tick;
    track.reason = reason;
    if (hosting_ && seat != 0) lobby_.seats[size_t(seat)].in_race = false;
    if (seat != seat_ && !race_.own_left) events_.push_back({Event::What::Dropped, seat, race_.names[size_t(seat)], reason});
}
void Session::go_alone(Reason reason) {
    race_.alone = true;
    for (int i = 0; i < max_players; ++i) {
        auto& track = race_.tracks[size_t(i)];
        if (i != seat_ && track.end > track.known) track.end = track.known;
    }
    race_.tracks[size_t(seat_)].end = never;
    race_.running = true;
    events_.push_back({Event::What::Alone, -1, {}, reason});
}
void Session::loaded(uint32_t race) {
    self_.loaded = race;
    driver_changed_ = true;
}
void Session::left(double now, uint32_t race) {
    self_.left = race;
    self_.ready = false;
    if (race == race_.number && !race_.own_left) {
        race_.own_left = true;
        race_.left_at = now;
    }
    if (hosting_ && race == race_.number) drop(0, race_.tracks[0].known, Reason::Left);
    driver_changed_ = true;
}
void Session::publish(double now, const Rollback& rollback) {
    auto& track = race_.tracks[size_t(seat_)];
    for (uint32_t tick = track.known; tick < rollback.known(seat_); ++tick) append(track, tick, rollback.own(tick));
    race_.tick = rollback.tick();
    if (race_.alone) return;
    if (hosting_) {
        for (int i = 1; i < max_players; ++i) if (peers_[size_t(i)].known) send_inputs(now, i);
    } else {
        send_inputs(now, 0);
    }
}
void Session::feed(Rollback& rollback) {
    for (int i = 0; i < max_players; ++i) {
        const auto& track = race_.tracks[size_t(i)];
        if (i != seat_)
            for (uint32_t tick = rollback.known(i); tick < track.known && track.known - tick <= log; ++tick) {
                rollback.add(i, tick, track.inputs[tick % log]);
                if (rollback.known(i) == tick) break; // it has no room for more yet
            }
        if (track.end != never) rollback.drop(i, track.end);
    }
}
int Session::pace() {
    if (hosting_ || race_.alone) return 1;
    if (pace_wait_ > 0) { --pace_wait_; return 1; }
    if (std::abs(ahead_) < 0.8f) return 1;
    const int steps = ahead_ > 0 ? 0 : 2;
    pace_wait_ = std::abs(ahead_) > 3 ? 0 : 8; // a small difference is made up where nobody sees it
    ahead_ += float(steps - 1);
    return steps;
}
double Session::silence(double now) const {
    double longest = 0;
    if (race_.alone) return 0;
    if (!hosting_) return now - peers_[0].heard;
    for (int i = 1; i < max_players; ++i)
        if (peers_[size_t(i)].known && race_.tracks[size_t(i)].end == never) longest = std::max(longest, now - peers_[size_t(i)].heard);
    return longest;
}
void Session::check(double, uint32_t tick, uint32_t sum) {
    if (race_.alone || tick % check_interval != 0) return;
    race_.checks[tick][size_t(seat_)] = sum;
    while (race_.checks.size() > 32) race_.checks.erase(race_.checks.begin());
    if (hosting_) compare();
}
void Session::compare() {
    for (const auto& [tick, sums] : race_.checks) {
        // The host's own state counts, or that of the first seat once it has left.
        const auto measure = !race_.own_left ? sums.begin() : std::find_if(sums.begin(), sums.end(), [&](const auto& sum) {
            return sum && race_.tracks[size_t(&sum - sums.data())].end == never;
        });
        if (measure == sums.end() || !*measure) continue;
        for (int i = 1; i < max_players; ++i)
            if (sums[size_t(i)] && *sums[size_t(i)] != **measure && race_.tracks[size_t(i)].end == never)
                drop(i, race_.tracks[size_t(i)].known, Reason::OutOfStep);
    }
}

// A host that left the race goes on counting, for the others to keep up with.
uint32_t Session::tick(double now) const {
    return race_.tick + (hosting_ && race_.own_left ? uint32_t((now - race_.left_at) * ticks_per_second) : 0);
}
void Session::send_inputs(double now, int number) {
    auto& peer = peers_[size_t(number)];
    const auto stream = [&](int seat, uint32_t from) {
        const auto& track = race_.tracks[size_t(seat)];
        Stream result{uint8_t(seat), from, {}};
        for (uint32_t tick = from; tick < track.known && result.inputs.size() < most_in_packet; ++tick) result.inputs.push_back(track.inputs[tick % log]);
        return result;
    };
    peer.inputs_due = now + (race_.running ? input_interval : lobby_interval);
    if (hosting_) {
        FramePacket packet;
        packet.race = race_.running ? race_.number : 0;
        packet.tick = tick(now);
        packet.times = times(now, peer);
        if (race_.running) {
            packet.have = race_.tracks[size_t(number)].known;
            for (int i = 0; i < max_players; ++i) {
                const auto& track = race_.tracks[size_t(i)];
                if (track.end != never && (race_.roster >> i & 1)) packet.drops.push_back({uint8_t(i), track.reason, track.end});
                if (i == number || peer.have[size_t(i)] >= track.known) continue;
                packet.streams.push_back(stream(i, peer.have[size_t(i)]));
            }
        }
        send(peer, encode(peer.token, packet));
        return;
    }
    InputPacket packet;
    packet.race = race_.running ? race_.number : 0;
    packet.tick = tick(now);
    packet.times = times(now, peer);
    if (race_.running) {
        for (int i = 0; i < max_players; ++i) packet.have[size_t(i)] = race_.tracks[size_t(i)].known;
        if (!race_.checks.empty())
            if (const auto& [tick, sums] = *race_.checks.rbegin(); sums[size_t(seat_)]) packet.check = {tick, *sums[size_t(seat_)]};
        if (peer.have[size_t(seat_)] < race_.tracks[size_t(seat_)].known) packet.streams.push_back(stream(seat_, peer.have[size_t(seat_)]));
    }
    send(peer, encode(peer.token, packet));
}

// The host -----------------------------------------------------------------------

void Session::receive(double now, Address from, std::span<const uint8_t> data) {
    const auto found = envelope(data);
    if (!found || state_ == State::Idle) return;
    if (hosting_) host_receive(now, from, *found, data);
    else client_receive(now, from, *found, data);
}
void Session::host_receive(double now, Address from, const Envelope& found, std::span<const uint8_t> data) {
    if (found.header.kind == Kind::Join) {
        // Only a request as long as ours is answered, so this cannot flood somebody else.
        if (data.size() < join_bytes) return;
        Join join;
        const auto refuse = [&](Refusal reason) { link_.send(from, encode(0, Refuse{join.nonce, reason})); };
        if (found.version != protocol_version) {
            for (size_t i = 14; i < 22; ++i) join.nonce = join.nonce << 8 | data[i];
            return refuse(Refusal::Version);
        }
        if (!decode(data, join) || join.nonce == 0) return;
        for (int i = 1; i < max_players; ++i)
            if (const auto& peer = peers_[size_t(i)]; peer.token != 0 && peer.nonce == join.nonce)
                return link_.send(from, encode(0, Accept{join.nonce, peer.token, uint8_t(i)}));
        if (join.build != build_ && join.build != 0 && build_ != 0) return refuse(Refusal::Build);
        if (lobby_.phase != Phase::Lobby) return refuse(Refusal::Racing);
        for (int i = 1; i < max_players; ++i) {
            auto& peer = peers_[size_t(i)];
            if (peer.token != 0) continue;
            peer = {};
            peer.address = from;
            peer.nonce = join.nonce;
            do peer.token = link_.random(); while (peer.token == 0);
            peer.heard = now;
            return link_.send(from, encode(0, Accept{join.nonce, peer.token, uint8_t(i)}));
        }
        return refuse(Refusal::Full);
    }
    if (found.header.token == 0) return;
    const auto owner = std::find_if(peers_.begin(), peers_.end(), [&](const Peer& peer) { return peer.token == found.header.token; });
    if (owner == peers_.end()) return;
    const int number = int(owner - peers_.begin());
    auto& peer = *owner;
    auto& seat = lobby_.seats[size_t(number)];
    switch (found.header.kind) {
    case Kind::Player: {
        Player player;
        if (!decode(data, player)) return;
        peer.address = from; // a router may give it another one
        peer.heard = now;
        if (player.sequence <= peer.sequence) return;
        peer.sequence = player.sequence;
        const bool was_ready = seat.ready;
        const Driver before = seat.driver;
        if (!peer.known) {
            peer.known = true;
            seat = {};
            seat.taken = true;
            seat.driver = player.driver;
            events_.push_back({Event::What::Joined, number, player.driver.name});
            driver_changed_ = true;
        }
        // What a driver brings cannot change once a race is made of it.
        if (lobby_.phase == Phase::Lobby) { seat.ready = player.ready && allowed(lobby_.settings.car_class, player.driver.car); seat.driver = player.driver; }
        peer.loaded = player.loaded;
        peer.left = player.left;
        if (seat.in_race && race_.number != 0 && player.left == race_.number) {
            seat.in_race = false;
            drop(number, race_.tracks[size_t(number)].known, Reason::Left);
            driver_changed_ = true;
        }
        if (seat.ready != was_ready || !(seat.driver == before)) driver_changed_ = true;
        break;
    }
    case Kind::Input: {
        InputPacket packet;
        if (!decode(data, packet) || !peer.known) return;
        peer.address = from;
        peer.heard = now;
        note(now, peer, packet.times);
        if (!race_.running || packet.race != race_.number) return;
        peer.tick = std::max(peer.tick, packet.tick);
        for (size_t i = 0; i < size_t(max_players); ++i) peer.have[i] = std::max(peer.have[i], std::min(packet.have[i], race_.tracks[i].known));
        bool news = false;
        for (const auto& stream : packet.streams) {
            if (stream.seat != number) return; // nobody drives another car
            auto& track = race_.tracks[size_t(number)];
            // Nobody gets further ahead than the race allows, whatever he sends.
            uint32_t least = never;
            for (const auto& other : race_.tracks) if (other.end == never) least = std::min(least, other.known);
            for (size_t i = 0; i < stream.inputs.size(); ++i)
                if (stream.first + uint32_t(i) < least + log / 4) news |= append(track, stream.first + uint32_t(i), stream.inputs[i]);
        }
        if (news) for (int i = 1; i < max_players; ++i) if (i != number) peers_[size_t(i)].inputs_due = std::min(peers_[size_t(i)].inputs_due, now + relay_interval);
        if (packet.check.sum != 0 && packet.check.tick % check_interval == 0 && packet.check.tick < tick(now) + log && race_.tracks[size_t(number)].end == never && packet.check.tick <= packet.tick) {
            const bool worth = race_.checks.contains(packet.check.tick) || race_.checks.size() < 64;
            if (worth) { race_.checks[packet.check.tick][size_t(number)] = packet.check.sum; compare(); }
        }
        break;
    }
    case Kind::Bye: {
        Bye bye;
        if (decode(data, bye)) empty_seat(number, Reason::Left);
        break;
    }
    default: break;
    }
}
void Session::tell_lobby(double now) {
    ++lobby_.sequence;
    for (int i = 1; i < max_players; ++i)
        if (peers_[size_t(i)].token != 0) lobby_.seats[size_t(i)].ping = uint16_t(std::clamp(peers_[size_t(i)].round_trip, 0.0f, 9999.0f));
    for (int i = 1; i < max_players; ++i) {
        auto& peer = peers_[size_t(i)];
        if (!peer.known) continue;
        send(peer, encode(peer.token, lobby_));
        peer.lobby_due = now + (race_.running && lobby_.phase == Phase::Racing ? racing_lobby_interval : lobby_interval);
    }
}
void Session::update_host(double now) {
    for (int i = 1; i < max_players; ++i) {
        auto& peer = peers_[size_t(i)];
        if (peer.token == 0) continue;
        const bool racing = lobby_.phase == Phase::Racing && lobby_.seats[size_t(i)].in_race;
        if (now - peer.heard > (!peer.known ? unanswered : racing ? race_silence : lobby_silence)) {
            if (peer.known) send(peer, encode(peer.token, Bye{Reason::Silent}));
            empty_seat(i, Reason::Silent);
        }
    }
    if (lobby_.phase == Phase::Loading) {
        bool waiting = self_.loaded != race_.number && !race_.own_left;
        for (int i = 1; i < max_players; ++i) {
            auto& seat = lobby_.seats[size_t(i)];
            if (!seat.in_race || peers_[size_t(i)].loaded == race_.number) continue;
            if (now - race_.began > loading_patience) {
                seat.in_race = false;
                drop(i, 0, Reason::NeverLoaded);
            } else waiting = true;
        }
        if (!waiting) {
            lobby_.phase = Phase::Racing;
            race_.running = true;
            driver_changed_ = true;
        }
    }
    if (lobby_.phase != Phase::Lobby) {
        bool over = race_.own_left;
        for (int i = 1; i < max_players; ++i) over = over && !lobby_.seats[size_t(i)].in_race;
        if (over) {
            lobby_.phase = Phase::Lobby;
            for (auto& seat : lobby_.seats) seat.ready = seat.in_race = false;
            driver_changed_ = true;
        }
    }
    lobby_.seats[0].in_race = lobby_.phase != Phase::Lobby && !race_.own_left;
    const bool due = std::any_of(peers_.begin() + 1, peers_.end(), [&](const Peer& peer) { return peer.known && now >= peer.lobby_due; });
    if (std::exchange(driver_changed_, false) || due) tell_lobby(now);
    for (int i = 1; i < max_players; ++i)
        if (peers_[size_t(i)].known && now >= peers_[size_t(i)].inputs_due) send_inputs(now, i);
}

// A client -----------------------------------------------------------------------

void Session::client_receive(double now, Address from, const Envelope& found, std::span<const uint8_t> data) {
    auto& host = peers_[0];
    if (state_ == State::Joining) {
        if (std::find(hosts_.begin(), hosts_.end(), from) == hosts_.end()) return;
        Accept accept;
        Refuse refuse;
        if (found.header.kind == Kind::Accept && decode(data, accept) && accept.nonce == host.nonce && accept.token != 0) {
            state_ = State::Open;
            seat_ = accept.seat;
            host.token = accept.token;
            host.address = from;
            host.known = true;
            host.heard = now;
            driver_changed_ = true;
        } else if (found.header.kind == Kind::Refuse && decode(data, refuse) && refuse.nonce == host.nonce) {
            Event event{Event::What::Refused};
            event.refusal = refuse.reason;
            *this = Session(std::move(link_));
            events_.push_back(std::move(event));
        }
        return;
    }
    if (found.header.token != host.token || from != host.address || host_gone_) return;
    switch (found.header.kind) {
    case Kind::Lobby: {
        Lobby lobby;
        if (!decode(data, lobby)) return;
        host.heard = now;
        if (lobby.sequence <= lobby_.sequence) return;
        // Others come and go. Their names are needed for that.
        for (int i = 0; i < max_players; ++i) {
            const auto &before = lobby_.seats[size_t(i)], &after = lobby.seats[size_t(i)];
            if (i == seat_ || lobby_.sequence == 0) continue;
            if (race_.running && !race_.own_left && (race_.roster >> i & 1)) continue; // the race tells
            if (before.taken && !after.taken) events_.push_back({Event::What::Left, i, before.driver.name, Reason::Left});
            if (!before.taken && after.taken) events_.push_back({Event::What::Joined, i, after.driver.name});
        }
        if (lobby_.sequence != 0 && !(lobby.settings == lobby_.settings)) set_ready(false); // it was for another race
        lobby_ = lobby;
        if (lobby.phase == Phase::Loading && lobby.race != race_.number && lobby.race != self_.left && (lobby.roster >> seat_ & 1)) begin_race(now, lobby.race, lobby.roster);
        if (lobby.phase == Phase::Racing && lobby.race == race_.number && self_.loaded == race_.number) race_.running = true;
        break;
    }
    case Kind::Frame: {
        FramePacket packet;
        if (!decode(data, packet)) return;
        host.heard = now;
        note(now, host, packet.times);
        if (race_.alone || packet.race == 0 || packet.race != race_.number || self_.loaded != race_.number) return;
        race_.running = true;
        host.have[size_t(seat_)] = std::max(host.have[size_t(seat_)], std::min(packet.have, race_.tracks[size_t(seat_)].known));
        for (const auto& drop : packet.drops) {
            if (drop.seat == seat_) {
                if (!race_.own_left) go_alone(drop.reason);
                return;
            }
            if (race_.tracks[drop.seat].known <= drop.tick) this->drop(drop.seat, drop.tick, drop.reason);
        }
        for (const auto& stream : packet.streams) {
            if (stream.seat == seat_) continue;
            auto& track = race_.tracks[stream.seat];
            for (size_t i = 0; i < stream.inputs.size(); ++i)
                if (stream.first + uint32_t(i) < race_.tick + log / 2) append(track, stream.first + uint32_t(i), stream.inputs[i]);
        }
        if (packet.tick >= host.tick) {
            host.tick = packet.tick;
            const float behind = std::max(host.round_trip, 0.0f) * 0.0005f * float(ticks_per_second);
            const float ahead = float(int32_t(race_.tick - packet.tick)) - behind;
            ahead_ = std::abs(ahead - ahead_) > 6 ? ahead : ahead_ + (ahead - ahead_) * 0.1f;
        }
        break;
    }
    case Kind::Bye: {
        Bye bye;
        if (!decode(data, bye)) return;
        if (race_.number != 0 && !race_.own_left && race_.running) {
            host_gone_ = true;
            if (!race_.alone) go_alone(bye.reason);
        } else end(bye.reason);
        break;
    }
    default: break;
    }
}
void Session::update_client(double now) {
    auto& host = peers_[0];
    if (state_ == State::Joining) {
        if (now > join_until_) return end(Reason::Silent);
        if (now < join_due_) return;
        join_due_ = now + join_interval;
        for (const Address address : hosts_) link_.send(address, encode(0, Join{host.nonce, build_, self_.driver.name}));
        return;
    }
    if (host_gone_) {
        if (race_.own_left) end(Reason::None);
        return;
    }
    const bool racing = race_.running && !race_.own_left;
    if (now - host.heard > (racing ? race_silence : lobby_silence)) {
        if (racing) {
            host_gone_ = true;
            if (!race_.alone) go_alone(Reason::Silent);
        } else end(Reason::Silent);
        return;
    }
    if (std::exchange(driver_changed_, false) || now >= host.lobby_due) {
        host.lobby_due = now + lobby_interval;
        ++self_.sequence;
        send(host, encode(host.token, self_));
    }
    if (now >= host.inputs_due) send_inputs(now, 0);
}
void Session::update(double now) {
    if (state_ == State::Idle) return;
    if (hosting_) update_host(now);
    else update_client(now);
}
}
