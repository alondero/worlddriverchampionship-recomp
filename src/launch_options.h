#pragma once
#include "log.h"
#include <filesystem>
#include <optional>
#include <string>

namespace wdc {

enum class LaunchAction { Run, Help, Version };
enum class LaunchDataSource { Default, CommandLine, Environment, PortableOption, PortableMarker };

struct LaunchOptions {
    std::filesystem::path rom;
    std::filesystem::path data_dir;
    std::filesystem::path controller_pak;
    std::filesystem::path race_ghost;
    std::optional<bool> fullscreen;
    std::optional<LogLevel> log_level;
    LaunchAction action = LaunchAction::Run;
    bool portable = false;
    bool console = false;
    bool play = false;
    bool no_update_check = false;
};

struct LaunchDataDirectory {
    std::filesystem::path path;
    LaunchDataSource source = LaunchDataSource::Default;
};

std::string parse_launch_options(int argc, const char* const* argv, LaunchOptions& options);
LaunchDataDirectory resolve_launch_data_directory(const LaunchOptions& options,
                                                  const std::filesystem::path& executable_dir,
                                                  const std::filesystem::path& environment_data_dir,
                                                  bool portable_marker);
bool portable_launch_marker_present(const std::filesystem::path& executable_dir);
const char* launch_help();

#if defined(WDC_PLAYER) && !defined(__ANDROID__)
void write_launch_record(const std::filesystem::path& executable, const std::filesystem::path& rom,
                         const std::filesystem::path& data_dir, const std::filesystem::path& log,
                         bool shared_location);
#endif

#if defined(_WIN32) && defined(WDC_PLAYER)
void open_launch_console(bool allow_new_window);
std::filesystem::path open_launch_log(const std::filesystem::path& data_dir);
void show_launch_message(const char* message, bool error);
int application_main(int argc, char** argv);
#endif

}
