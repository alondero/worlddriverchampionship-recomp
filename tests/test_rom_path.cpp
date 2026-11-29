#include "wdc_rom_path.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>

int main() {
    const auto directory = std::filesystem::temp_directory_path() /
        ("wdc-rom-path-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto executable_dir = directory / "exe";
    std::filesystem::create_directories(executable_dir);

    int failures = 0;
    const auto expect = [&](const std::optional<std::filesystem::path>& expected, const char* message) {
        if (wdc::find_default_rom_path(executable_dir, directory) != expected) {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    };
    const auto create = [](const std::filesystem::path& path) {
        std::ofstream(path, std::ios::binary).put('x');
    };

    constexpr const char* alternate = "World Driver Championship (USA).n64";
    const auto primary = directory / wdc::default_rom_filename;
    const auto beside_exe = executable_dir / wdc::default_rom_filename;

    expect(std::nullopt, "missing working and executable ROMs must leave selection to the caller");

    create(executable_dir / alternate);
    expect(executable_dir / alternate, "alternate ROM beside the executable was not found");
    create(beside_exe);
    expect(beside_exe, "primary ROM did not win beside the executable");
    create(directory / alternate);
    expect(directory / alternate, "a working-directory ROM did not win over the executable directory");
    create(primary);
    expect(primary, "primary ROM did not win in the working directory");

    std::filesystem::remove_all(directory);
    return failures == 0 ? 0 : 1;
}
