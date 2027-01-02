#undef NDEBUG
// The online service's thread beside its callers. Only this computer's own network; no ROM.
#include "netplay.h"
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <thread>

using namespace wdc::netplay;
using State = Session::State;
using Clock = std::chrono::steady_clock;

namespace {
void pause(int milliseconds) { std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds)); }
void set(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}
// Follows an attempt that cannot succeed. It is shown as one until it says why it ended.
void attempt(Service& service, const char* host) {
    service.join(host);
    const auto until = Clock::now() + std::chrono::seconds(40);
    for (;;) {
        const View view = service.view();
        if (view.state == State::Idle) {
            assert(!view.problem.empty());
            return;
        }
        assert(view.state == State::Joining && !view.hosting && Clock::now() < until);
    }
}
}

int main() {
    const auto folder = std::filesystem::temp_directory_path() / ("wdc-netplay-service-" + std::to_string(Clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(folder);
    {
        Service service;
        service.open(folder);
        set("WDC_NET_CONDITIONS", "delay=1,jitter=1,loss=0");
        assert(service.configure_from_environment()); // its thread runs already
        Choices choices = service.choices();
        choices.internet = false;
        service.choose(choices);
        attempt(service, "no such host.invalid");

        // Whoever leaves while a name is looked up does not find himself in a group later.
        for (int i = 0; i < 20; ++i) {
            service.join("127.0.0.1:9");
            if (i % 2) std::this_thread::yield(); else pause(i / 4);
            service.leave();
            assert(service.view().state == State::Idle);
            pause(5);
            assert(service.view().state == State::Idle);
        }
        // A group opens, and never looks closed on the way.
        service.host();
        for (State state = State::Joining; state != State::Open;) {
            const View view = service.view();
            state = view.state;
            assert(state != State::Idle && view.hosting);
        }
        // Calls from two threads while the thread waits at its socket.
        std::thread other([&] { for (int i = 0; i < 300; ++i) { service.set_ready(i % 2); (void)service.view(); } });
        for (int i = 0; i < 30; ++i) { service.leave(); service.host(); pause(1); }
        other.join();
        service.leave();
        assert(service.view().state == State::Idle);
        service.close();
    }
    std::filesystem::remove_all(folder);
}
