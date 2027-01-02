#pragma once
#include "netplay_session.h"
#include "netplay_socket.h"
#include <condition_variable>
#include <filesystem>
#include <mutex>
#include <thread>

// Racing online: the one session of this program with its socket, its thread and the
// player's choices for it. Nothing is sent or opened before the player hosts or
// joins. docs/reference/netplay.md says what goes over the network.
namespace wdc::netplay {
inline constexpr uint16_t default_port = 40977;
inline constexpr const char* default_stun = "stun.l.google.com:19302";

// Kept in online.json.
struct Choices {
    std::string name = "Driver";
    uint16_t port = default_port;
    bool internet = false;              // ask `stun` for the public address, for the code
    std::string stun = default_stun;
    std::string last;                   // what the player joined last
    int car = 0, paint = 0;
    bool manual = false;
    Settings race;
};
struct Notice { std::string text; double at = 0; bool bad = false; };
struct View {
    Session::State state = Session::State::Idle;
    bool hosting = false, alone = false, running = false;
    int seat = 0;
    Lobby lobby;
    Session::Obstacle obstacle{};
    std::string code;                   // for friends, once it is known
    std::string address;                // in the own network, or that of the host
    std::string problem;                // why the last attempt ended, in plain words
    bool asking = false;                // the STUN server has not answered yet
    uint16_t ping = 0;
    double silence = 0;                 // see Session::silence; racing only
    std::vector<Notice> notices;        // of the last seconds, the newest last
    uint64_t changes = 0;               // of everything but the numbers that always move
};
std::string describe(Reason reason);    // after "... has left the race: "
std::string describe(Session::Obstacle obstacle);
double now();                           // seconds, steady; a notice's time

class Service {
public:
    ~Service() { close(); }
    void open(const std::filesystem::path& data_dir); // main thread, once
    void close();                       // says goodbye

    // Any thread. None of these waits for the network.
    Choices choices() const;
    void choose(const Choices& choices); // the driver and, for a host, the race change at once
    void host();
    void join(const std::string& text); // a code or an address
    void leave();
    void set_ready(bool ready);
    void start();
    void remove(int seat);
    void let_in(const std::string& code); // opens the host's router for that player
    View view() const;

    // The game's side: one call at a time has the session. Game thread.
    template <typename Use> auto with(Use use) {
        std::lock_guard lock(mutex_);
        return use(session_);
    }
    // What the game adds to a driver: the aids and the setup for this race. Set before open().
    std::vector<uint8_t> (*extras)(int car, const Settings& race) = nullptr;
    // For tests, docs/runtime-verification.md: WDC_NET and WDC_NET_CONDITIONS. False if they are wrong.
    bool configure_from_environment();

private:
    struct Delayed { double at; Address to; Packet data; };
    struct Order { enum What { None, Host, Join } what = None; std::string text; };
    void run();
    void begin(std::unique_lock<std::mutex>& lock, const Order& order);
    void send(Address to, std::span<const uint8_t> data);
    void ask_stun(double now);
    void take_events(double now);
    void tell(std::string text, bool bad);
    void automatic();
    Driver driver() const;
    void write() const;

    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::thread thread_;
    std::filesystem::path file_;
    Choices chosen_;
    bool closing_ = false, unsaved_ = false;
    Order order_;
    Session session_{Link{}};
    Order::What starting_ = Order::None; // what the thread is opening without the lock
    Socket* socket_ = nullptr;          // the thread's own; here while it is open. Under the lock anybody may send by it
    std::string problem_;
    std::vector<Notice> notices_;
    std::optional<Address> local_, public_, stun_;
    std::array<uint8_t, 12> transaction_{};
    double stun_due_ = 0;
    int stun_tries_ = 0;
    std::vector<std::pair<Address, double>> punching_; // until when
    double punch_due_ = 0;
    uint64_t changes_ = 0;
    // Tests only.
    std::vector<Delayed> delayed_;
    double test_delay_ = 0, test_jitter_ = 0, test_loss_ = 0;
    int test_players_ = 0;
    bool test_ready_ = false;
};
Service& service();
}
