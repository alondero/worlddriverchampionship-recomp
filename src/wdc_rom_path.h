#pragma once

#include <array>
#include <filesystem>
#include <optional>

namespace wdc {

inline constexpr char default_rom_filename[] = "World Driver Championship (USA).z64";
inline constexpr char alternate_rom_filename[] = "World Driver Championship (USA).n64";

inline std::optional<std::filesystem::path> find_rom_in(const std::filesystem::path& directory) {
    constexpr std::array names{default_rom_filename, alternate_rom_filename};
    for (const char* name : names) {
        const auto candidate = directory / name;
        std::error_code error;
        if (std::filesystem::is_regular_file(candidate, error) && !error) return candidate;
    }
    return std::nullopt;
}

inline std::optional<std::filesystem::path> find_default_rom_path(
    const std::optional<std::filesystem::path>& executable_dir,
    const std::filesystem::path& working_dir = {}) {
    if (const auto rom = find_rom_in(working_dir)) return *rom;
    if (executable_dir) {
        if (const auto rom = find_rom_in(*executable_dir)) return *rom;
    }
    return std::nullopt;
}

}
