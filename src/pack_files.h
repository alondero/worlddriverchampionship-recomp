#pragma once
#include <algorithm>
#include <filesystem>
#include <string>

// What texture and audio packs have in common: files that others made.
namespace wdc::pack_files {
inline std::string utf8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}
inline std::filesystem::path from_utf8(const std::string& text) { return std::filesystem::path(std::u8string(text.begin(), text.end())); }
inline std::string lower(std::string text) {
    std::ranges::transform(text, text.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? char(c + 32) : c; });
    return text;
}
// Windows reads a backslash and a drive letter where other systems see a name,
// and a pack is made on either.
inline bool stays_inside(std::string path) {
    std::ranges::replace(path, '\\', '/');
    if (path.starts_with('/') || path.find(':') != std::string::npos || path.find('\0') != std::string::npos) return false;
    for (size_t start = 0; start <= path.size();) {
        const size_t end = std::min(path.find('/', start), path.size());
        if (path.substr(start, end - start) == "..") return false;
        start = end + 1;
    }
    return true;
}
}
