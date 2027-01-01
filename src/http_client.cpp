#include "http_client.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#include <chrono>
#elif defined(__linux__) && !defined(__ANDROID__)
#include <dlfcn.h>
#include <type_traits>
#include <utility>
#endif

namespace wdc::http {
#if defined(_WIN32)
namespace {
std::wstring wide(const std::string& text) {
    std::wstring result(size_t(MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0)), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), result.data(), int(result.size()));
    return result;
}
struct Handle {
    HINTERNET value;
    ~Handle() { if (value) WinHttpCloseHandle(value); }
    operator HINTERNET() const { return value; }
};
const char* describe(DWORD error) {
    switch (error) {
    case ERROR_WINHTTP_TIMEOUT: return "it took too long";
    case ERROR_WINHTTP_NAME_NOT_RESOLVED: return "the server was not found";
    case ERROR_WINHTTP_CANNOT_CONNECT: return "the server does not answer";
    case ERROR_WINHTTP_SECURE_FAILURE: return "its certificate is not valid";
    default: return "the connection failed";
    }
}
}
bool available() { return true; }
// Synchronous, so `cancelled` only counts between two waits.
Response send(const Request& request, const std::atomic<bool>& cancelled) {
    const auto began = std::chrono::steady_clock::now();
    const auto failed = [] { return Response{0, describe(GetLastError())}; };
    const auto url = wide(request.url);
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof parts;
    parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = DWORD(-1);
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts) || !parts.lpszHostName || parts.dwHostNameLength == 0 ||
        (parts.nScheme != INTERNET_SCHEME_HTTP && parts.nScheme != INTERNET_SCHEME_HTTPS)) return {0, "the address is not valid"};
    const auto part = [](const wchar_t* text, DWORD length) { return text ? std::wstring(text, length) : std::wstring{}; };
    const auto host = part(parts.lpszHostName, parts.dwHostNameLength), path = part(parts.lpszUrlPath, parts.dwUrlPathLength) + part(parts.lpszExtraInfo, parts.dwExtraInfoLength);
    const Handle session{WinHttpOpen(L"wdc-recompiled", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)};
    if (!session) return failed();
    if (!WinHttpSetTimeouts(session, request.connect_ms, request.connect_ms, request.total_ms, request.total_ms)) return failed();
    const Handle connection{WinHttpConnect(session, host.c_str(), parts.nPort, 0)};
    if (!connection) return failed();
    const bool post = !request.body.empty();
    const Handle call{WinHttpOpenRequest(connection, post ? L"POST" : L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
        parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0)};
    if (!call) return failed();
    DWORD none = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
    if (!WinHttpSetOption(call, WINHTTP_OPTION_DISABLE_FEATURE, &none, sizeof none)) return failed();
    // WinHTTP limits each wait, not the whole: each may take what is left.
    const auto may_wait = [&] {
        const auto left = request.total_ms - std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - began).count();
        DWORD wait = DWORD(left > 0 ? left : 0);
        return wait > 0 && WinHttpSetOption(call, WINHTTP_OPTION_RECEIVE_TIMEOUT, &wait, sizeof wait);
    };
    if (cancelled) return {0, "cancelled"};
    if (!WinHttpSendRequest(call, post ? L"Content-Type: application/octet-stream" : WINHTTP_NO_ADDITIONAL_HEADERS, DWORD(-1),
            post ? const_cast<uint8_t*>(request.body.data()) : WINHTTP_NO_REQUEST_DATA, DWORD(request.body.size()), DWORD(request.body.size()), 0)) return failed();
    if (cancelled) return {0, "cancelled"};
    if (!may_wait()) return {0, "it took too long"};
    if (!WinHttpReceiveResponse(call, nullptr)) return failed();
    DWORD status = 0, size = sizeof status;
    if (!WinHttpQueryHeaders(call, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX))
        return failed();
    Response response{int(status)};
    for (;;) {
        if (cancelled) return {0, "cancelled"};
        if (!may_wait()) return {0, "it took too long"};
        uint8_t block[16384];
        DWORD got = 0;
        if (!WinHttpReadData(call, block, sizeof block, &got)) return failed();
        if (got == 0) return response;
        if (response.body.size() + got > request.most_bytes) return {0, "its answer is too long"};
        response.body.insert(response.body.end(), block, block + got);
    }
}
#elif defined(__linux__) && !defined(__ANDROID__)
namespace {
// The few parts of libcurl's stable interface that this needs, by their numbers there.
struct Curl {
    enum Option : int { WriteData = 10001, Url = 10002, PostFields = 10015, UserAgent = 10018, HttpHeader = 10023, NoProgress = 43, PostFieldSize = 60,
        NoSignal = 99, TotalMs = 155, ConnectMs = 156, Protocols = 181, ProgressData = 10057, WriteFunction = 20011, ProgressFunction = 20219 };
    enum Code : int { Ok = 0, NoHost = 6, NoConnection = 7, WriteFailed = 23, TookTooLong = 28, Aborted = 42, NoTls = 35, BadCertificate = 60 };
    static constexpr int status_code = 0x200002;
    static constexpr long http_and_https = 3, everything = 3;
    int (*global_init)(long) = nullptr;
    void* (*init)() = nullptr;
    int (*setopt)(void*, int, ...) = nullptr;
    int (*perform)(void*) = nullptr;
    int (*getinfo)(void*, int, ...) = nullptr;
    void (*cleanup)(void*) = nullptr;
    void* (*append)(void*, const char*) = nullptr;
    void (*free_all)(void*) = nullptr;
    bool loaded = false;
    Curl() {
        void* library = nullptr;
        for (const char* name : {"libcurl.so.4", "libcurl-gnutls.so.4", "libcurl.so"})
            if (!library) library = dlopen(name, RTLD_NOW | RTLD_LOCAL);
        if (!library) return;
        const auto get = [&](auto& function, const char* name) {
            function = reinterpret_cast<std::remove_reference_t<decltype(function)>>(dlsym(library, name));
            return function != nullptr;
        };
        loaded = get(global_init, "curl_global_init") && get(init, "curl_easy_init") && get(setopt, "curl_easy_setopt") && get(perform, "curl_easy_perform") &&
            get(getinfo, "curl_easy_getinfo") && get(cleanup, "curl_easy_cleanup") && get(append, "curl_slist_append") && get(free_all, "curl_slist_free_all") &&
            global_init(everything) == Ok;
    }
};
const Curl& curl() {
    static const Curl library;
    return library;
}
struct Transfer {
    Response response;
    size_t most;
    bool too_long = false;
    const std::atomic<bool>* cancelled;
};
size_t take(char* data, size_t size, size_t count, void* user) {
    auto& transfer = *static_cast<Transfer*>(user);
    const size_t bytes = size * count;
    if (transfer.response.body.size() + bytes > transfer.most) {
        transfer.too_long = true;
        return 0;
    }
    transfer.response.body.insert(transfer.response.body.end(), data, data + bytes);
    return bytes;
}
int progress(void* user, int64_t, int64_t, int64_t, int64_t) { return static_cast<Transfer*>(user)->cancelled->load(); }
}
bool available() { return curl().loaded; }
Response send(const Request& request, const std::atomic<bool>& cancelled) {
    const auto& c = curl();
    if (!c.loaded) return {0, "libcurl is not installed"};
    void* handle = c.init();
    if (!handle) return {0, "the connection failed"};
    Transfer transfer{{}, request.most_bytes, false, &cancelled};
    void* headers = nullptr;
    c.setopt(handle, Curl::Url, request.url.c_str());
    c.setopt(handle, Curl::Protocols, Curl::http_and_https);
    c.setopt(handle, Curl::NoSignal, 1L);
    c.setopt(handle, Curl::UserAgent, "wdc-recompiled");
    c.setopt(handle, Curl::ConnectMs, long(request.connect_ms));
    c.setopt(handle, Curl::TotalMs, long(request.total_ms));
    c.setopt(handle, Curl::WriteFunction, take);
    c.setopt(handle, Curl::WriteData, &transfer);
    c.setopt(handle, Curl::ProgressFunction, progress);
    c.setopt(handle, Curl::ProgressData, &transfer);
    c.setopt(handle, Curl::NoProgress, 0L);
    if (!request.body.empty()) {
        headers = c.append(c.append(nullptr, "Content-Type: application/octet-stream"), "Expect:");
        c.setopt(handle, Curl::PostFieldSize, long(request.body.size()));
        c.setopt(handle, Curl::PostFields, request.body.data());
        c.setopt(handle, Curl::HttpHeader, headers);
    }
    const int code = c.perform(handle);
    long status = 0;
    if (code == Curl::Ok) c.getinfo(handle, Curl::status_code, &status);
    c.cleanup(handle);
    if (headers) c.free_all(headers);
    switch (code) {
    case Curl::Ok: transfer.response.status = int(status); return std::move(transfer.response);
    case Curl::Aborted: return {0, "cancelled"};
    case Curl::WriteFailed: return {0, transfer.too_long ? "its answer is too long" : "the connection failed"};
    case Curl::TookTooLong: return {0, "it took too long"};
    case Curl::NoHost: return {0, "the server was not found"};
    case Curl::NoConnection: return {0, "the server does not answer"};
    case Curl::BadCertificate: case Curl::NoTls: return {0, "its certificate is not valid"};
    default: return {0, "the connection failed"};
    }
}
#else
bool available() { return false; }
Response send(const Request&, const std::atomic<bool>&) { return {0, "this system is not supported yet"}; }
#endif
}
