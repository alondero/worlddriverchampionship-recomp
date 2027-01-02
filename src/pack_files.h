#pragma once
#include <algorithm>
#include <filesystem>
#include <string>
#include <system_error>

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
// The same for what is on the disk, whatever the steps of `path` are: a junction on
// Windows is not a symbolic link for the standard library. False when in doubt.
inline bool really_inside(const std::filesystem::path& folder, const std::filesystem::path& path) {
    std::error_code folder_error, path_error;
    const auto real_folder = std::filesystem::canonical(folder.empty() ? std::filesystem::path(".") : folder, folder_error);
    const auto whole_path = std::filesystem::absolute(path, path_error);
    if (folder_error || path_error || real_folder.empty()) return false;
    const auto real_path = std::filesystem::weakly_canonical(whole_path, path_error);
    if (path_error) return false;
    return std::mismatch(real_folder.begin(), real_folder.end(), real_path.begin(), real_path.end()).first == real_folder.end();
}
}
