#pragma once
#include <filesystem>
#include <fstream>
#include <optional>
#include <span>
#include <string_view>
#include <system_error>
#include <vector>

// Files that are replaced as a whole: after a crash or a full disk there is the
// old one or the new one, never a part.
namespace wdc::files {
inline std::error_code replace(const std::filesystem::path& file, std::span<const uint8_t> data) {
    std::error_code error;
    if (file.has_parent_path()) std::filesystem::create_directories(file.parent_path(), error);
    if (error) return error;
    auto temporary = file;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
        out.close();
        if (!out) error = std::make_error_code(std::errc::io_error);
    }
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
