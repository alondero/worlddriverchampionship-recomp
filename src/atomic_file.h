#pragma once
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>
#if defined(_WIN32)
#include <io.h>
#include <process.h>
#else
#include <unistd.h>
#endif

// Files that are replaced as a whole: after a crash, a power cut or a full disk
// there is the old one or the new one, never a part. Any thread; each write has a
// temporary file of its own.
namespace wdc::files {
inline bool write_through(const std::filesystem::path& file, std::span<const uint8_t> data) {
#if defined(_WIN32)
    std::FILE* out = _wfopen(file.c_str(), L"wb");
#else
    std::FILE* out = std::fopen(file.c_str(), "wb");
#endif
    if (!out) return false;
    bool good = (data.empty() || std::fwrite(data.data(), 1, data.size(), out) == data.size()) && std::fflush(out) == 0;
    // The data must be on the disk before the new name is.
#if defined(_WIN32)
    good = good && _commit(_fileno(out)) == 0;
#else
    good = good && fsync(fileno(out)) == 0;
#endif
    return std::fclose(out) == 0 && good;
}
inline std::error_code replace(const std::filesystem::path& file, std::span<const uint8_t> data) {
    std::error_code error;
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path(), error);
    if (error) return error;
    static std::atomic<uint32_t> writes{0};
#if defined(_WIN32)
    const auto process = _getpid();
#else
    const auto process = getpid();
#endif
    auto temporary = file;
    temporary += "." + std::to_string(process) + "-" + std::to_string(++writes) + ".tmp";
    if (!write_through(temporary, data)) error = std::make_error_code(std::errc::io_error);
    if (!error) std::filesystem::rename(temporary, file, error);
    if (error) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
    }
    return error;
}
inline std::error_code replace(const std::filesystem::path& file, std::string_view text) {
    return replace(file, std::span(reinterpret_cast<const uint8_t*>(text.data()), text.size()));
}
// Nothing when it cannot be read or is larger than `most`.
inline std::optional<std::vector<uint8_t>> read(const std::filesystem::path& file, size_t most) {
    std::ifstream in(file, std::ios::binary | std::ios::ate);
    if (!in) return std::nullopt;
    const auto size = in.tellg();
    if (size < 0 || size_t(size) > most) return std::nullopt;
    std::vector<uint8_t> data(static_cast<size_t>(size));
    in.seekg(0);
    in.read(reinterpret_cast<char*>(data.data()), size);
    if (!in && size != 0) return std::nullopt;
    return data;
}
}
