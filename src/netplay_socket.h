#pragma once
#include "netplay_protocol.h"
#include <memory>

// UDP over IPv4 for Windows, Linux and Android, the text forms of an address, and
// what a STUN server is asked. Host only. A socket belongs to one thread, which
// opens, closes and reads it. While it is open, others may send: a send is one call
// of the system, which takes it beside a wait in any thread.
namespace wdc::netplay {
class Socket {
public:
    Socket() = default;
    ~Socket() { close(); }
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    // Port 0 takes any free one. Says what went wrong, or nothing.
    std::string open(uint16_t port);
    void close();
    bool is_open() const { return handle_ != none; }
    uint16_t port() const { return port_; }
    void send(Address to, std::span<const uint8_t> data);
    bool wait(int milliseconds);        // whether something has arrived
    std::optional<Address> receive(std::vector<uint8_t>& data); // does not wait
private:
    static constexpr intptr_t none = -1;
    intptr_t handle_ = none;
    uint16_t port_ = 0;
};

// The address of this computer in its own network. Sends nothing.
std::optional<uint32_t> local_ip();
// "name", "name:port" or "1.2.3.4:port". May ask a name server, so not on the game's threads.
std::optional<Address> resolve(const std::string& text, uint16_t default_port);

// A code holds a host's addresses: 12 letters and digits for one, 22 for two. None of
// them is easily mistaken for another, and a slip of the pen is noticed.
std::string to_code(std::span<const Address> addresses);
std::vector<Address> from_code(std::string_view text); // empty if it is not one

// A STUN binding request (RFC 8489) asks a server which address it sees.
Packet stun_request(std::span<const uint8_t, 12> transaction);
std::optional<Address> stun_answer(std::span<const uint8_t> data, std::span<const uint8_t, 12> transaction);
}
