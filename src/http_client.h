#pragma once
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

// One HTTP or HTTPS request with what the system has: WinHTTP on Windows, libcurl on
// Linux, which is looked for when it is first needed. Certificates are checked. Nothing
// follows a redirection, and nothing is sent but what the caller gives and the
// port's name. Blocks, so only threads of their own call it.
namespace wdc::http {
struct Request {
    std::string url;                    // http:// or https://
    std::vector<uint8_t> body{};        // sent with POST; empty is GET
    size_t most_bytes = 1 << 20;        // of the answer; a longer one fails
    int connect_ms = 5000, total_ms = 20000;
};
struct Response {
    int status = 0;                     // 0 if there was no answer
    std::string problem{};              // why there was none
    std::vector<uint8_t> body{};
    bool ok() const { return status >= 200 && status < 300; }
};
bool available();
// `cancelled` may turn true at any time. With libcurl the call then ends within a second,
// with WinHTTP when the wait that it is in is over, after total_ms at most.
Response send(const Request& request, const std::atomic<bool>& cancelled);
}
