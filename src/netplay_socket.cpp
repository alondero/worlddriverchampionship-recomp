#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#include "netplay_socket.h"
#include <algorithm>
#include <cstring>

namespace wdc::netplay {
namespace {
#ifdef _WIN32
struct Startup {
    Startup() { WSADATA data; ready = WSAStartup(MAKEWORD(2, 2), &data) == 0; }
    bool ready = false;
};
bool ready() { static const Startup startup; return startup.ready; } // until the program ends
using Handle = SOCKET;
void close_handle(Handle handle) { ::closesocket(handle); }
bool in_use() { return WSAGetLastError() == WSAEADDRINUSE || WSAGetLastError() == WSAEACCES; }
int poll_one(Handle handle, int milliseconds) { WSAPOLLFD item{handle, POLLRDNORM, 0}; return WSAPoll(&item, 1, milliseconds); }
#else
bool ready() { return true; }
using Handle = int;
void close_handle(Handle handle) { ::close(handle); }
bool in_use() { return errno == EADDRINUSE || errno == EACCES; }
int poll_one(Handle handle, int milliseconds) { pollfd item{handle, POLLIN, 0}; return ::poll(&item, 1, milliseconds); }
#endif
sockaddr_in native(Address address) {
    sockaddr_in result{};
    result.sin_family = AF_INET;
    result.sin_addr.s_addr = htonl(address.ip);
    result.sin_port = htons(address.port);
    return result;
}
// Crockford's base 32.
constexpr std::string_view letters = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
uint8_t sum_of(std::span<const uint8_t> bytes) { // CRC-8
    uint8_t sum = 0x5A;
    for (const uint8_t byte : bytes) {
        sum ^= byte;
        for (int bit = 0; bit < 8; ++bit) sum = uint8_t(sum & 0x80 ? sum << 1 ^ 0x07 : sum << 1);
    }
    return sum;
}
constexpr uint32_t stun_cookie = 0x2112A442;
}

std::string Socket::open(uint16_t port) {
    close();
    if (!ready()) return "this system has no network";
    const Handle handle = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (handle == Handle(-1)) return "this system has no network";
    const auto fail = [&](std::string why) { close_handle(handle); return why; };
#ifdef _WIN32
    u_long on = 1;
    if (ioctlsocket(handle, FIONBIO, &on) != 0) return fail("the network cannot be used");
    // Otherwise a player who has gone makes the next receive fail.
    BOOL report = FALSE;
    DWORD bytes = 0;
    constexpr DWORD udp_connreset = _WSAIOW(IOC_VENDOR, 12);
    WSAIoctl(handle, udp_connreset, &report, sizeof report, nullptr, 0, &bytes, nullptr, nullptr);
#else
    if (fcntl(handle, F_SETFL, fcntl(handle, F_GETFL) | O_NONBLOCK) != 0 || fcntl(handle, F_SETFD, FD_CLOEXEC) != 0) return fail("the network cannot be used");
#endif
    sockaddr_in name = native({0, port});
    if (::bind(handle, reinterpret_cast<sockaddr*>(&name), sizeof name) != 0)
        return fail(in_use() ? "port " + std::to_string(port) + " is already in use" : "port " + std::to_string(port) + " cannot be opened");
    socklen_t size = sizeof name;
    if (::getsockname(handle, reinterpret_cast<sockaddr*>(&name), &size) != 0) return fail("the network cannot be used");
    port_ = ntohs(name.sin_port);
    handle_ = intptr_t(handle);
    return {};
}
void Socket::close() {
    if (handle_ != none) close_handle(Handle(handle_));
    handle_ = none;
    port_ = 0;
}
void Socket::send(Address to, std::span<const uint8_t> data) {
    if (handle_ == none || to.port == 0) return;
    const sockaddr_in name = native(to);
    // A packet that does not go out is as good as one that got lost.
    (void)::sendto(Handle(handle_), reinterpret_cast<const char*>(data.data()), int(data.size()), 0, reinterpret_cast<const sockaddr*>(&name), sizeof name);
}
bool Socket::wait(int milliseconds) { return handle_ != none && poll_one(Handle(handle_), milliseconds) > 0; }
std::optional<Address> Socket::receive(std::vector<uint8_t>& data) {
    data.resize(2048);
    sockaddr_in name{};
    // Errors of one packet, such as an unreachable player, do not end the others.
    for (int tries = 0; handle_ != none && tries < 16; ++tries) {
        socklen_t size = sizeof name;
        const auto got = ::recvfrom(Handle(handle_), reinterpret_cast<char*>(data.data()), int(data.size()), 0, reinterpret_cast<sockaddr*>(&name), &size);
        if (got >= 0) {
            data.resize(size_t(got));
            return Address{ntohl(name.sin_addr.s_addr), ntohs(name.sin_port)};
        }
#ifdef _WIN32
        if (WSAGetLastError() == WSAEWOULDBLOCK) break;
#else
        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
#endif
    }
    return std::nullopt;
}

std::optional<uint32_t> local_ip() {
    if (!ready()) return std::nullopt;
    const Handle handle = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (handle == Handle(-1)) return std::nullopt;
    // Connecting a UDP socket sends nothing. It only picks the way out, and with it the own address.
    sockaddr_in name = native({0xC6336401, 9}); // 198.51.100.1, which is nobody's
    socklen_t size = sizeof name;
    std::optional<uint32_t> found;
    if (::connect(handle, reinterpret_cast<sockaddr*>(&name), sizeof name) == 0 && ::getsockname(handle, reinterpret_cast<sockaddr*>(&name), &size) == 0)
        found = ntohl(name.sin_addr.s_addr);
    close_handle(handle);
    return found && *found != 0 ? found : std::nullopt;
}
std::optional<Address> resolve(const std::string& text, uint16_t default_port) {
    std::string name = text;
    uint16_t port = default_port;
    if (const auto colon = name.rfind(':'); colon != std::string::npos) {
        int value = 0;
        if (colon + 1 == name.size() || name.size() - colon > 6) return std::nullopt;
        for (size_t i = colon + 1; i < name.size(); ++i) {
            if (name[i] < '0' || name[i] > '9') return std::nullopt;
            value = value * 10 + name[i] - '0';
        }
        if (value < 1 || value > 65535) return std::nullopt;
        port = uint16_t(value);
        name.resize(colon);
    }
    const bool plain = !name.empty() && name.size() < 254 && std::ranges::all_of(name, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_'; });
    if (!plain || !ready()) return std::nullopt;
    addrinfo wanted{}, *found = nullptr;
    wanted.ai_family = AF_INET;
    wanted.ai_socktype = SOCK_DGRAM;
    if (::getaddrinfo(name.c_str(), nullptr, &wanted, &found) != 0 || !found) return std::nullopt;
    sockaddr_in result{};
    std::memcpy(&result, found->ai_addr, sizeof result);
    ::freeaddrinfo(found);
    return Address{ntohl(result.sin_addr.s_addr), port};
}

std::string to_code(std::span<const Address> addresses) {
    const size_t count = std::min<size_t>(addresses.size(), 2);
    if (count == 0) return {};
    std::vector<uint8_t> bytes{uint8_t(count)};
    for (size_t i = 0; i < count; ++i)
        for (const uint32_t part : {addresses[i].ip >> 24, addresses[i].ip >> 16, addresses[i].ip >> 8, addresses[i].ip, uint32_t(addresses[i].port >> 8), uint32_t(addresses[i].port)})
            bytes.push_back(uint8_t(part));
    bytes.push_back(sum_of(bytes));
    std::string code;
    // Without the first byte's empty upper half.
    uint32_t held = bytes[0] & 15, bits = 4;
    size_t written = 0;
    const auto put = [&](uint32_t value) {
        if (written != 0 && written % 4 == 0) code += '-';
        code += letters[value & 31];
        ++written;
    };
    for (size_t i = 1; i < bytes.size(); ++i) {
        held = held << 8 | bytes[i];
        for (bits += 8; bits >= 5; bits -= 5) put(held >> (bits - 5));
    }
    if (bits != 0) put(held << (5 - bits));
    return code;
}
std::vector<Address> from_code(std::string_view text) {
    std::vector<uint8_t> values;
    for (char c : text) {
        if (c == '-' || c == ' ' || c == '\t' || c == '\r' || c == '\n') continue;
        if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
        if (c == 'O') c = '0';
        if (c == 'I' || c == 'L') c = '1';
        const auto at = letters.find(c);
        if (at == std::string_view::npos || values.size() > 22) return {};
        values.push_back(uint8_t(at));
    }
    if (values.size() != 12 && values.size() != 22) return {};
    std::vector<uint8_t> bytes{uint8_t(values[0] >> 1)};
    uint32_t held = values[0] & 1, bits = 1;
    for (size_t i = 1; i < values.size(); ++i) {
        held = held << 5 | values[i];
        bits += 5;
        if (bits >= 8) bytes.push_back(uint8_t(held >> (bits -= 8)));
    }
    const size_t count = bytes[0];
    if (count != (values.size() == 12 ? 1u : 2u) || bytes.size() != 2 + count * 6) return {};
    if (sum_of({bytes.data(), bytes.size() - 1}) != bytes.back()) return {};
    std::vector<Address> addresses;
    for (size_t i = 0; i < count; ++i) {
        const uint8_t* at = &bytes[1 + i * 6];
        addresses.push_back({uint32_t(at[0]) << 24 | uint32_t(at[1]) << 16 | uint32_t(at[2]) << 8 | at[3], uint16_t(at[4] << 8 | at[5])});
        if (addresses.back().port == 0 || addresses.back().ip == 0) return {};
    }
    return addresses;
}

Packet stun_request(std::span<const uint8_t, 12> transaction) {
    Packet request{0, 1, 0, 0, uint8_t(stun_cookie >> 24), uint8_t(stun_cookie >> 16 & 255), uint8_t(stun_cookie >> 8 & 255), uint8_t(stun_cookie & 255)};
    request.insert(request.end(), transaction.begin(), transaction.end());
    return request;
}
std::optional<Address> stun_answer(std::span<const uint8_t> data, std::span<const uint8_t, 12> transaction) {
    const auto half = [&](size_t at) { return uint32_t(data[at]) << 8 | data[at + 1]; };
    const auto word = [&](size_t at) { return half(at) << 16 | half(at + 2); };
    if (data.size() < 20 || half(0) != 0x0101 || word(4) != stun_cookie || !std::equal(transaction.begin(), transaction.end(), data.begin() + 8)) return std::nullopt;
    const size_t end = 20 + half(2);
    if (end > data.size()) return std::nullopt;
    std::optional<Address> plain;
    for (size_t at = 20; at + 4 <= end;) {
        const uint32_t kind = half(at), size = half(at + 2);
        if (at + 4 + size > end) return std::nullopt;
        if ((kind == 0x0020 || kind == 0x0001) && size >= 8 && data[at + 5] == 1) {
            const Address address{word(at + 8), uint16_t(half(at + 6))};
            if (kind == 0x0020) return Address{address.ip ^ stun_cookie, uint16_t(address.port ^ (stun_cookie >> 16))};
            plain = address;
        }
        at += 4 + ((size + 3) & ~3u);
    }
    return plain;
}
}
