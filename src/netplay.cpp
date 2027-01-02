#include "netplay.h"
#include "atomic_file.h"
#include "game_race_config.h"
#include "log.h"
#include "json/json.hpp"
#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <random>

#ifndef WDC_VERSION
#define WDC_VERSION "0"
#endif

namespace wdc::netplay {
namespace {
constexpr double notice_stays = 6, punch_for = 60, punch_interval = 0.5, stun_interval = 0.7;
constexpr int most_stun_tries = 6;
constexpr size_t most_choices_bytes = 64 * 1024;

uint64_t random_number() {
    static std::random_device device; // only under the service's lock
    return uint64_t(device()) << 32 | device();
}
// Two players need the same release. FNV-1a.
uint32_t build_number() {
    uint32_t sum = 2166136261u;
    for (const char c : std::string_view(WDC_VERSION)) sum = (sum ^ uint8_t(c)) * 16777619u;
    return sum | 1;
}
Choices normalize(Choices c) {
    c.name = clean_name(c.name);
    if (c.port < 1024) c.port = default_port;
    if (c.stun.size() > 200) c.stun = default_stun;
    if (c.last.size() > 200) c.last.clear();
    c.car = std::clamp(c.car, 0, car_count - 1);
    c.paint = std::clamp(c.paint, 0, 5);
    if (!valid(c.race)) c.race = {};
    return c;
}
std::string describe(Refusal refusal) {
    switch (refusal) {
    case Refusal::Full: return "That group is full.";
    case Refusal::Racing: return "They are racing at the moment. Try again when the race is over.";
    default: return "The host has another version of the game. Both of you need the same release.";
    }
}
}

namespace { std::atomic<double> clock_rate = 1; } // tests run the whole game faster, WDC_TEST_SPEED
double now() { return clock_rate * std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
std::string describe(Reason reason) {
    switch (reason) {
    case Reason::Silent: return "the connection was lost";
    case Reason::Removed: return "the host removed them";
    case Reason::OutOfStep: return "their race no longer matched";
    case Reason::HostClosed: return "the host closed the group";
    case Reason::NeverLoaded: return "their race did not load in time";
    default: return "they left";
    }
}
std::string describe(Session::Obstacle obstacle) {
    switch (obstacle) {
    case Session::Obstacle::None: return "Everybody is ready.";
    case Session::Obstacle::NotHost: return "The host starts the race.";
    case Session::Obstacle::Racing: return "Some are still racing.";
    case Session::Obstacle::Alone: return "Waiting for somebody to join.";
    case Session::Obstacle::NotReady: return "Waiting until everybody is ready.";
    case Session::Obstacle::WrongCar: return "Somebody's car is not in the class of this race.";
    }
    return {};
}

void Service::open(const std::filesystem::path& data_dir) {
    std::lock_guard lock(mutex_);
    if (thread_.joinable()) return;
    file_ = data_dir / "online.json";
    if (const auto data = files::read(file_, most_choices_bytes)) {
        try {
            const auto j = nlohmann::json::parse(data->begin(), data->end());
            Choices c;
            c.name = j.value("name", c.name);
            c.port = j.value("port", c.port);
            c.internet = j.value("internet", c.internet);
            c.stun = j.value("stun", c.stun);
            c.last = j.value("last", c.last);
            c.car = j.value("car", c.car);
            c.paint = j.value("paint", c.paint);
            c.manual = j.value("manual", c.manual);
            if (const auto r = j.value("race", nlohmann::json::object()); r.is_object()) {
                c.race.track = r.value("track", c.race.track);
                c.race.laps = r.value("laps", c.race.laps);
                c.race.weather = r.value("weather", c.race.weather);
                c.race.pace = r.value("pace", c.race.pace);
                c.race.car_class = Class(r.value("class", 0));
                c.race.mirrored = r.value("mirrored", c.race.mirrored);
                c.race.contact = r.value("contact", c.race.contact);
                c.race.computers = r.value("computers", c.race.computers);
                c.race.setups = r.value("setups", c.race.setups);
            }
            chosen_ = normalize(c);
        } catch (const nlohmann::json::exception&) {
            log(LogLevel::Warn, "[wdc:net] online.json cannot be read and is not used\n");
        }
    }
    Link link;
    link.send = [this](Address to, std::span<const uint8_t> data) { send(to, data); };
    link.random = random_number;
    session_ = Session(std::move(link));
    thread_ = std::thread([this] { run(); });
}
void Service::close() {
    {
        std::lock_guard lock(mutex_);
        closing_ = true;
    }
    wake_.notify_all();
    if (thread_.joinable()) thread_.join();
}
void Service::write() const {
    const auto& c = chosen_;
    const auto& r = c.race;
    const std::string text = nlohmann::json{{"name", c.name}, {"port", c.port}, {"internet", c.internet}, {"stun", c.stun}, {"last", c.last}, {"car", c.car}, {"paint", c.paint}, {"manual", c.manual},
        {"race", {{"track", r.track}, {"laps", r.laps}, {"weather", r.weather}, {"pace", r.pace}, {"class", int(r.car_class)}, {"mirrored", r.mirrored},
            {"contact", r.contact}, {"computers", r.computers}, {"setups", r.setups}}}}.dump(2);
    if (files::replace(file_, {reinterpret_cast<const uint8_t*>(text.data()), text.size()})) log(LogLevel::Warn, "[wdc:net] online.json cannot be saved\n");
}

Driver Service::driver() const {
    const Settings& race = session_.state() == Session::State::Open ? session_.lobby().settings : chosen_.race;
    return {chosen_.name, uint8_t(chosen_.car), uint8_t(chosen_.paint), chosen_.manual, extras ? extras(chosen_.car, race) : std::vector<uint8_t>{}};
}
Choices Service::choices() const {
    std::lock_guard lock(mutex_);
    return chosen_;
}
void Service::choose(const Choices& choices) {
    std::lock_guard lock(mutex_);
    chosen_ = normalize(choices);
    unsaved_ = true;
    if (session_.state() != Session::State::Idle) {
        session_.set_settings(chosen_.race);
        session_.set_driver(driver());
    }
    ++changes_;
}
void Service::host() {
    std::lock_guard lock(mutex_);
    order_ = {Order::Host, {}};
    wake_.notify_all();
}
void Service::join(const std::string& text) {
    std::lock_guard lock(mutex_);
    order_ = {Order::Join, text};
    chosen_.last = text.substr(0, 200);
    unsaved_ = true;
    wake_.notify_all();
}
void Service::leave() {
    std::lock_guard lock(mutex_);
    order_ = {};
    starting_ = Order::None; // begin() sees that it is no longer wanted
    session_.leave(now());
    problem_.clear();
    ++changes_;
}
void Service::set_ready(bool ready) {
    std::lock_guard lock(mutex_);
    session_.set_ready(ready);
    ++changes_;
}
void Service::start() {
    std::lock_guard lock(mutex_);
    session_.set_driver(driver());
    session_.start(now());
    ++changes_;
}
void Service::remove(int seat) {
    std::lock_guard lock(mutex_);
    session_.remove(now(), seat);
    ++changes_;
}
void Service::let_in(const std::string& code) {
    std::lock_guard lock(mutex_);
    const auto addresses = from_code(code);
    if (addresses.empty()) return tell("That is not a code. A code has 12 or 22 letters and digits.", true);
    for (const auto address : addresses) punching_.emplace_back(address, now() + punch_for);
    tell("The way is open for a minute. Let your friend join now.", false);
}
View Service::view() const {
    std::lock_guard lock(mutex_);
    View view;
    const auto opening = order_.what != Order::None ? order_.what : starting_;
    view.state = opening != Order::None ? Session::State::Joining : session_.state();
    view.hosting = opening != Order::None ? opening == Order::Host : session_.hosting();
    view.alone = session_.alone();
    view.running = session_.running();
    view.seat = session_.seat();
    view.lobby = session_.lobby();
    view.obstacle = session_.obstacle();
    view.problem = problem_;
    view.ping = session_.ping();
    view.silence = view.running ? session_.silence(now()) : 0;
    view.asking = socket_ && chosen_.internet && !public_ && stun_tries_ < most_stun_tries;
    if (socket_) {
        std::vector<Address> own;
        if (public_) own.push_back(*public_);
        if (local_ && !(public_ && *public_ == *local_)) own.push_back(*local_);
        if (!view.asking) view.code = to_code(own);
        if (local_) view.address = to_text(*local_);
    }
    for (const auto& notice : notices_) if (now() - notice.at < notice_stays) view.notices.push_back(notice);
    view.changes = changes_ + view.lobby.sequence;
    return view;
}

void Service::tell(std::string text, bool bad) {
    log(bad ? LogLevel::Warn : LogLevel::Info, "[wdc:net] %s\n", text.c_str());
    notices_.push_back({std::move(text), now(), bad});
    if (notices_.size() > 8) notices_.erase(notices_.begin());
    ++changes_;
}
void Service::take_events(double) {
    using What = Event::What;
    for (const auto& event : session_.take_events()) {
        ++changes_;
        switch (event.what) {
        case What::Joined: tell(event.name + " has joined.", false); break;
        case What::Left: tell(event.name + (event.reason == Reason::Left ? " has left." : " has left: " + describe(event.reason) + "."), false); break;
        case What::Dropped: tell(event.name + " is out of the race: " + describe(event.reason) + ". The computer drives on.", true); break;
        case What::Alone:
            tell(event.reason == Reason::HostClosed ? "The host has left. You race on against the computer." :
                event.reason == Reason::OutOfStep ? "Your race no longer matched the others'. You race on against the computer." :
                event.reason == Reason::Removed ? "The host has removed you. You race on against the computer." :
                event.reason == Reason::NeverLoaded ? "The others could not wait any longer. You race against the computer." :
                "The connection to the host was lost. You race on against the computer.", true);
            break;
        case What::Started: break;
        case What::Refused: problem_ = describe(event.refusal); tell(problem_, true); break;
        case What::Ended:
            problem_ = event.reason == Reason::HostClosed ? "The host has closed the group." : event.reason == Reason::Removed ? "The host has removed you from the group." :
                event.reason == Reason::None ? "The group is no longer there." :
                session_.hosting() ? "" : "There is no answer from the host. Check the code or the address, and that the host's group is open.";
            tell(problem_, true);
            break;
        }
    }
}

void Service::send(Address to, std::span<const uint8_t> data) {
    if (!socket_) return;
    if (test_delay_ == 0 && test_jitter_ == 0 && test_loss_ == 0) return socket_->send(to, data);
    const auto part = [] { return double(random_number() >> 11) * 0x1p-53; };
    if (part() < test_loss_) return;
    delayed_.push_back({now() + std::max(0.0, test_delay_ + (part() * 2 - 1) * test_jitter_), to, {data.begin(), data.end()}});
}
void Service::ask_stun(double time) {
    if (!stun_ || public_ || stun_tries_ >= most_stun_tries || time < stun_due_) return;
    socket_->send(*stun_, stun_request(transaction_));
    stun_due_ = time + stun_interval;
    if (++stun_tries_ == most_stun_tries) tell("Your public address could not be found. The code works only in your own network.", true);
}
void Service::automatic() {
    if (session_.state() != Session::State::Open || session_.lobby().phase != Phase::Lobby) return;
    const auto& seats = session_.lobby().seats;
    if (session_.hosting()) {
        if (test_players_ != 0 && session_.race() == 0 && std::ranges::count_if(seats, &Seat::taken) == test_players_ && session_.obstacle() == Session::Obstacle::None) session_.start(now());
    } else if (test_ready_ && session_.lobby().sequence != 0 && !seats[size_t(session_.seat())].ready) {
        session_.set_ready(true);
    }
}
// The thread. Opening a socket and asking for a name happen without the lock.
void Service::begin(std::unique_lock<std::mutex>& lock, const Order& order) {
    const Choices chosen = chosen_;
    Socket& socket = *socket_;
    session_.leave(now());
    socket_ = nullptr;
    problem_.clear();
    punching_.clear();
    delayed_.clear();
    local_ = public_ = stun_ = std::nullopt;
    stun_tries_ = 0;
    lock.unlock();

    std::string problem;
    std::vector<Address> hosts;
    if (order.what == Order::Join) {
        hosts = from_code(order.text);
        std::string text = order.text;
        std::erase_if(text, [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; });
        if (hosts.empty()) {
            if (const auto address = resolve(text, default_port)) hosts = {*address};
            else problem = "That is neither a code nor an address that can be found.";
        }
    }
    socket.close();
    if (problem.empty())
        if (const auto why = socket.open(order.what == Order::Host ? chosen.port : 0); !why.empty()) problem = "This game cannot go online: " + why + ".";
    std::optional<Address> local, stun;
    if (problem.empty()) {
        if (const auto ip = local_ip()) local = Address{*ip, socket.port()};
        if (chosen.internet) stun = resolve(chosen.stun, 3478);
    }

    lock.lock();
    ++changes_;
    const bool dropped = std::exchange(starting_, Order::None) != order.what;
    // The player may have changed his mind in the meantime.
    if (dropped || order_.what != Order::None || closing_) { socket.close(); return; }
    if (!problem.empty()) {
        problem_ = problem;
        tell(problem, true);
        socket.close();
        return;
    }
    socket_ = &socket;
    local_ = local;
    stun_ = stun;
    stun_due_ = 0;
    if (chosen.internet && !stun) { stun_tries_ = most_stun_tries; tell("The address of the STUN server cannot be found.", true); }
    for (auto& byte : transaction_) byte = uint8_t(random_number());
    if (order.what == Order::Host) {
        session_.host(now(), build_number(), driver(), chosen_.race);
        log(LogLevel::Info, "[wdc:net] hosting at port %u\n", unsigned(socket.port()));
    } else {
        session_.join(now(), build_number(), driver(), hosts, chosen.internet ? punch_for : 10.0);
    }
}
void Service::run() {
    Socket socket;
    std::vector<uint8_t> data;
    std::unique_lock lock(mutex_);
    while (!closing_) {
        if (std::exchange(unsaved_, false)) write();
        if (order_.what != Order::None) {
            const Order order = order_;
            // view() goes on showing the attempt while names are looked up.
            socket_ = &socket;
            order_ = {};
            starting_ = order.what;
            begin(lock, order);
            continue;
        }
        if (session_.state() == Session::State::Idle) {
            take_events(now());
            if (socket.is_open() && delayed_.empty()) {
                socket_ = nullptr;
                socket.close();
            }
            if (!socket.is_open()) {
                wake_.wait(lock, [&] { return closing_ || unsaved_ || order_.what != Order::None; });
                continue;
            }
        }
        lock.unlock();
        socket.wait(clock_rate > 1 ? 1 : 4);
        lock.lock();
        const double time = now();
        for (int packets = 0; packets < 256; ++packets) {
            const auto from = socket.receive(data);
            if (!from) break;
            if (stun_ && *from == *stun_) {
                if (const auto found = stun_answer(data, transaction_)) { public_ = found; ++changes_; }
                continue;
            }
            session_.receive(time, *from, data);
        }
        ask_stun(time);
        if (!punching_.empty() && time >= punch_due_) {
            punch_due_ = time + punch_interval;
            std::erase_if(punching_, [&](const auto& way) { return time > way.second; });
            for (const auto& [address, until] : punching_) socket.send(address, encode_punch());
        }
        session_.update(time);
        automatic();
        take_events(time);
        for (size_t i = 0; i < delayed_.size();) {
            if (delayed_[i].at > time) { ++i; continue; }
            socket.send(delayed_[i].to, delayed_[i].data);
            delayed_[i] = std::move(delayed_.back());
            delayed_.pop_back();
        }
    }
    session_.leave(now());
    for (const auto& packet : delayed_) socket.send(packet.to, packet.data);
    if (unsaved_) write();
    socket_ = nullptr;
}

bool Service::configure_from_environment() {
    const auto whole = [](std::string_view text, int least, int most, int& value) {
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        return error == std::errc{} && end == text.data() + text.size() && value >= least && value <= most;
    };
    const auto each = [](std::string_view text, auto use) {
        while (!text.empty()) {
            const auto comma = text.find(',');
            const auto item = text.substr(0, comma);
            text = comma == std::string_view::npos ? std::string_view{} : text.substr(comma + 1);
            const auto equals = item.find('=');
            if (!use(item.substr(0, equals), equals == std::string_view::npos ? std::string_view{} : item.substr(equals + 1))) return false;
        }
        return true;
    };
    if (const char* speed = std::getenv("WDC_TEST_SPEED")) clock_rate = std::clamp(std::atoi(speed), 1, 32);
    // The thread runs already, so what it uses is written under the lock.
    if (const char* text = std::getenv("WDC_NET_CONDITIONS")) {
        std::lock_guard lock(mutex_);
        const bool good = each(text, [&](std::string_view key, std::string_view value) {
            int number = 0;
            if (!whole(value, 0, 1000, number)) return false;
            if (key == "delay") test_delay_ = number * 0.001;
            else if (key == "jitter") test_jitter_ = number * 0.001;
            else if (key == "loss") test_loss_ = std::min(number, 90) * 0.01;
            else return false;
            return true;
        });
        if (!good) { log(LogLevel::Error, "[wdc:net] invalid WDC_NET_CONDITIONS; expected delay=MS,jitter=MS,loss=PERCENT\n"); return false; }
    }
    const char* text = std::getenv("WDC_NET");
    if (!text) return true;
    Choices c = choices();
    bool hosts = false, alone = false;
    int players = 0;
    std::string joins;
    const bool good = each(text, [&](std::string_view key, std::string_view value) {
        int number = 0;
        const auto byte = [&](uint8_t& field, int least, int most) { return whole(value, least, most, number) && (field = uint8_t(number), true); };
        const auto flag = [&](bool& field) { return whole(value, 0, 1, number) && (field = number != 0, true); };
        if (key == "host") return hosts = true;
        if (key == "alone") return alone = true;
        if (key == "join") { joins = value; return !joins.empty(); }
        if (key == "name") { c.name = value; return true; }
        if (key == "port") return whole(value, 1024, 65535, number) && (c.port = uint16_t(number), true);
        if (key == "players") return whole(value, 2, max_players, players);
        if (key == "car") return whole(value, 0, car_count - 1, c.car);
        if (key == "manual") return flag(c.manual);
        if (key == "track") return byte(c.race.track, 1, 58);
        if (key == "laps") return byte(c.race.laps, 1, 20);
        if (key == "weather") return byte(c.race.weather, 0, race_config::rain_by_night);
        if (key == "contact") return flag(c.race.contact);
        if (key == "computers") return flag(c.race.computers);
        return false;
    });
    if (!good || int(hosts) + int(alone) + int(!joins.empty()) != 1) {
        log(LogLevel::Error, "[wdc:net] invalid WDC_NET; expected host, join=ADDRESS:PORT or alone, and name, port, players, car, manual, track, laps, weather, contact, computers\n");
        return false;
    }
    c.internet = false;
    choose(c);
    {
        std::lock_guard lock(mutex_);
        test_players_ = players;
        test_ready_ = !hosts;
    }
    if (hosts) host();
    else if (!alone) join(joins);
    return true;
}

Service& service() {
    static Service instance;
    return instance;
}
}
