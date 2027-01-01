#include "launch_options.h"

#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <string_view>
#include <vector>

namespace {
using wdc::LaunchAction;
using wdc::LaunchOptions;
using wdc::LogLevel;

void require(bool condition, std::string_view message) {
    if (condition) return;
    std::cerr << message << '\n';
    std::exit(1);
}

using Arguments = std::initializer_list<const char*>;

std::string parse(Arguments args, LaunchOptions& options) {
    std::vector<const char*> argv{"worlddriverchampionship_modern"};
    argv.insert(argv.end(), args.begin(), args.end());
    return wdc::parse_launch_options(static_cast<int>(argv.size()), argv.data(), options);
}

LaunchOptions accepted(Arguments args) {
    LaunchOptions options;
    const auto error = parse(args, options);
    require(error.empty(), error);
    return options;
}

void rejected(Arguments args, std::string_view expected) {
    LaunchOptions options;
    const auto error = parse(args, options);
    if (error != expected) {
        std::cerr << "Expected '" << expected << "', got '" << error << "'\n";
        std::exit(1);
    }
}

std::filesystem::path launch_data_test_root() {
    const auto root = std::filesystem::temp_directory_path() / "wdc-launch-options-test";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    return root;
}
}

int main() {
    auto options = accepted({"--console", "--rom", "USA ROM.z64", "--fullscreen",
                             "--data-dir=Race Profile", "--controller-pak", "Player Save.mpk",
                             "--log-level", "trace"});
    require(options.action == LaunchAction::Run && options.console && !options.portable,
        "named options changed the startup action");
    require(options.rom == "USA ROM.z64" && options.data_dir == "Race Profile" &&
        options.controller_pak == "Player Save.mpk", "paths with spaces were not kept intact");
    require(options.fullscreen == true && options.log_level == LogLevel::Trace,
        "fullscreen or separated log level was ignored");

    options = accepted({"--windowed", "USA ROM.z64", "--controller-pak=-backup.mpk", "--portable", "--verbose", "--race-ghost=a friend.wdcghost"});
    require(options.rom == "USA ROM.z64" && options.controller_pak == "-backup.mpk" && options.race_ghost == "a friend.wdcghost" &&
        options.portable && options.data_dir.empty(), "positional ROM or portable mode was ignored");
    require(options.fullscreen == false && options.log_level == LogLevel::Debug,
        "windowed or verbose mode was ignored");

    options = accepted({"--rom=Test \xE6\x97\xA5.z64", "--data-dir", "Profile"});
    require(options.rom == std::filesystem::path(u8"Test \u65E5.z64") && options.data_dir == "Profile",
        "equals ROM path lost its UTF-8 name or separated data directory");
    options = accepted({"--game", "Launcher Game.z64", "--data", "Launcher Data", "--play",
                         "--no-update-check"});
    require(options.rom == "Launcher Game.z64" && options.data_dir == "Launcher Data" &&
        options.play && options.no_update_check,
        "launcher aliases, direct play, or update-check suppression were ignored");
    options = accepted({"--game=Launcher Game.z64", "--data=Launcher Data"});
    require(options.rom == "Launcher Game.z64" && options.data_dir == "Launcher Data",
        "launcher aliases did not accept equals values");
    options = accepted({"--console", "--", "--help"});
    require(options.rom == "--help" && options.action == LaunchAction::Run && options.console,
        "option-shaped ROM after -- was treated as a flag");

    options = accepted({"--fullscreen", "--windowed", "--verbose", "--log-level=warn"});
    require(options.fullscreen == false && options.log_level == LogLevel::Warn, "last options did not win");
    options = accepted({"--windowed", "--fullscreen", "--log-level", "error", "--verbose"});
    require(options.fullscreen == true && options.log_level == LogLevel::Debug, "reverse option order did not win");
    require(accepted({"--log-level=error"}).log_level == LogLevel::Error, "error level was ignored");
    require(accepted({"--log-level=warning"}).log_level == LogLevel::Warn, "warning alias was ignored");
    require(accepted({"--log-level=info"}).log_level == LogLevel::Info, "info level was ignored");
    require(accepted({"--log-level=debug"}).log_level == LogLevel::Debug, "debug level was ignored");
    require(accepted({"-h"}).action == LaunchAction::Help, "-h did not request help");
    require(accepted({"--help"}).action == LaunchAction::Help, "--help did not request help");
    require(accepted({"--version"}).action == LaunchAction::Version, "--version did not request version");

    require(parse({}, options).empty() && options.action == LaunchAction::Run &&
        options.rom.empty() && options.data_dir.empty() && options.controller_pak.empty() &&
        !options.fullscreen && !options.log_level && !options.portable && !options.console &&
        !options.play && !options.no_update_check,
        "parsing an empty command line did not restore the defaults");

    rejected({""}, "empty command-line argument");
    rejected({"--invalid"}, "unknown option '--invalid'");
    rejected({"--console=true"}, "unknown option '--console=true'");
    rejected({"first.z64", "second.z64"}, "specify only one ROM path");
    rejected({"first.z64", "--rom=second.z64"}, "specify only one ROM path");
    rejected({"--rom=first.z64", "second.z64"}, "specify only one ROM path");
    rejected({"--rom", "first.z64", "--rom", "second.z64"}, "specify only one ROM path");
    rejected({"--game", "first.z64", "--rom", "second.z64"}, "specify only one ROM path");
    rejected({"--rom"}, "--rom requires a path");
    rejected({"--rom="}, "--rom requires a path");
    rejected({"--game"}, "--game requires a path");
    rejected({"--game="}, "--game requires a path");
    rejected({"--data-dir", "--console"}, "--data-dir requires a path");
    rejected({"--data"}, "--data requires a path");
    rejected({"--controller-pak", ""}, "--controller-pak requires a path");
    rejected({"--log-level"}, "--log-level requires a level");
    rejected({"--log-level="}, "--log-level requires a level");
    rejected({"--log-level=loud"}, "--log-level must be error, warn, info, debug, or trace");
    rejected({"--portable", "--data-dir=Profile"}, "--portable cannot be used with --data or --data-dir");
    rejected({"--data-dir", "Profile", "--portable"}, "--portable cannot be used with --data or --data-dir");
    rejected({"--portable", "--data=Profile"}, "--portable cannot be used with --data or --data-dir");
    rejected({"--data-dir", "Profile", "--data", "Other"}, "specify only one data directory");
    rejected({"--data", "Profile", "--data", "Other"}, "specify only one data directory");
    rejected({"--data-dir", "Profile", "--data-dir", "Other"}, "specify only one data directory");
    rejected({"--play=true"}, "unknown option '--play=true'");
    {
        const auto root = launch_data_test_root();
        const auto executable = root / "bin";
        const auto command_line = root / "command-line";
        const auto environment = root / "environment";
        const std::filesystem::path empty_environment;
        wdc::LaunchOptions data_options{};

        auto resolved = wdc::resolve_launch_data_directory(data_options, executable, empty_environment, false);
        require(resolved.path == std::filesystem::path("build/user-data") &&
            resolved.source == wdc::LaunchDataSource::Default, "default data directory resolution changed");

        data_options.data_dir = command_line;
        data_options.portable = true;
        resolved = wdc::resolve_launch_data_directory(data_options, executable, environment, true);
        require(resolved.path == command_line && resolved.source == wdc::LaunchDataSource::CommandLine,
            "command-line data path did not win over portable and launcher sources");

        data_options = {};
        data_options.portable = true;
        resolved = wdc::resolve_launch_data_directory(data_options, executable, environment, false);
        require(resolved.path == executable / "recompdata" && resolved.source == wdc::LaunchDataSource::PortableOption,
            "explicit portable mode did not use recompdata or did not win over the environment");

        data_options = {};
        resolved = wdc::resolve_launch_data_directory(data_options, executable, environment, true);
        require(resolved.path == environment && resolved.source == wdc::LaunchDataSource::Environment,
            "launcher data environment did not win over portable.txt");

        resolved = wdc::resolve_launch_data_directory(data_options, executable, empty_environment, true);
        require(resolved.path == executable / "recompdata" && resolved.source == wdc::LaunchDataSource::PortableMarker,
            "portable.txt did not select recompdata beside the executable");

        std::filesystem::create_directories(executable);
        std::ofstream(executable / "portable.txt").close();
        require(wdc::portable_launch_marker_present(executable), "portable.txt was not detected");
        require(!wdc::portable_launch_marker_present(root), "missing portable.txt was detected");
        std::filesystem::remove_all(root);
    }
}
