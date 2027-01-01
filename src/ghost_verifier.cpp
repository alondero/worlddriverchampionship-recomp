#include "ghost_verifier.h"
#include "game_career_object.h"
#include "game_cheats.h"
#include "game_native_saves.h"
#include "ghost_format.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "launch_options.h"
#include "log.h"
#include "race_globals.h"
#include "ultramodern/ultramodern.hpp"
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <random>
#include <string_view>
#include <thread>

namespace wdc::verifier {
namespace {
enum Code : int { True = 0, False = 1, Refused = 2, Failed = 3 };
constexpr const char* usage =
    "Usage: wdc_verify_ghost [--rom ROM] FILE\n\n"
    "Drives the race of a .wdcghost or .wdcreplay file again and compares its times.\n"
    "Exit code: 0 the times are true, 1 they are not, 2 the file is refused, 3 it could not run.\n";
constexpr int clock_speed = 32;
constexpr auto most_time = std::chrono::minutes(15);

bool active = false;
ghosts::Recording recording;
std::filesystem::path folder;

// The game thread and the timeout may both come here. The first one's answer counts.
[[noreturn]] void finish(int code) {
    static std::atomic_flag ends;
    if (ends.test_and_set()) for (;;) std::this_thread::sleep_for(std::chrono::hours(1));
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    std::fflush(nullptr);
    std::_Exit(code);
}
int refuse(const std::string& why) {
    std::printf("refused: %s\n", why.c_str());
    return Refused;
}
int32_t milliseconds(const uint8_t* rdram, uint32_t at) {
    const float seconds = std::bit_cast<float>(render::race::word(rdram, at));
    return std::isfinite(seconds) && seconds > 0 && seconds < 36000 ? int32_t(std::lround(seconds * 1000.0f)) : 0;
}
void compare(const uint8_t* rdram) {
    using career::Result;
    bool same = true;
    const auto check = [&](const std::string& name, int32_t claimed, int32_t driven) {
        if (claimed == driven) return;
        same = false;
        std::printf("%s: the file says %s, the race takes %s\n", name.c_str(), ghosts::time_text(claimed).c_str(), ghosts::time_text(driven).c_str());
    };
    // The same clock as in the file: the results cut the total to hundredths later.
    const uint32_t results = globals::race_results.address;
    const int32_t total = milliseconds(rdram, globals::cars.address + layout::Car::race_time), best = milliseconds(rdram, results + Result::best_lap);
    check("total", recording.total_ms, total);
    check("best lap", recording.best_lap_ms, best);
    const auto laps = size_t(ghosts::race_of(recording.setup).laps);
    if (recording.lap_ms.size() != laps) {
        same = false;
        std::printf("the file has %zu lap times for %zu laps\n", recording.lap_ms.size(), laps);
    } else {
        for (size_t lap = 0; lap < laps; ++lap) check("lap " + std::to_string(lap + 1), recording.lap_ms[lap], milliseconds(rdram, results + uint32_t(lap) * 4));
    }
    if (!same) std::printf("rejected: %s\n", ghosts::describe_track(ghosts::race_of(recording.setup)).c_str());
    else std::printf("verified: total %s, best lap %s, %s, %s\n", ghosts::time_text(total).c_str(), ghosts::time_text(best).c_str(),
        ghosts::describe_track(ghosts::race_of(recording.setup)).c_str(), recording.authentic() ? "authentic" : "own rules");
    finish(same ? True : False);
}
}

bool wanted(int argc, const char* const* argv) { return argc > 0 && std::filesystem::path(argv[0]).stem() == "wdc_verify_ghost"; }

int begin(int argc, const char* const* argv, LaunchOptions& launch) {
    std::filesystem::path file;
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        if (argument == "-h" || argument == "--help") {
            std::fputs(usage, stdout);
            return True;
        }
        if (argument == "--rom" && i + 1 < argc) launch.rom = argv[++i];
        else if (argument.starts_with('-') || !file.empty()) {
            std::fputs(usage, stderr);
            return Failed;
        } else file = argv[i];
    }
    if (file.empty()) {
        std::fputs(usage, stderr);
        return Failed;
    }
    std::ifstream in(file, std::ios::binary);
    if (!in) return refuse("it cannot be read");
    std::vector<uint8_t> bytes(ghosts::most_file_bytes + 1);
    in.read(reinterpret_cast<char*>(bytes.data()), std::streamsize(bytes.size()));
    bytes.resize(size_t(in.gcount()));
    if (const auto problem = ghosts::decode(bytes, recording); !problem.empty()) return refuse(problem);
    for (const auto& cheat : recording.cheats) {
        if (cheat != "evilrob") return refuse("it used the unknown cheat " + cheat);
        cheats::set_enabled(cheats::Cheat::EvilRob, true);
    }
    std::error_code error;
    const auto base = std::filesystem::temp_directory_path(error);
    std::random_device random;
    folder = base / ("wdc-verify-" + std::to_string(random()) + std::to_string(random()));
    if (error || !std::filesystem::create_directory(folder, error)) {
        std::fprintf(stderr, "cannot make a temporary folder\n");
        return Failed;
    }
    launch.data_dir = folder;
    launch.log_level = LogLevel::Error;
    active = true;
    return -1;
}
bool running() { return active; }

void start() {
    if (!active) return;
    ultramodern::set_speed_multiplier(clock_speed);
    if (const auto problem = saves::game::play(recording, true); !problem.empty()) finish(refuse(problem));
    std::thread([] {
        std::this_thread::sleep_for(most_time);
        std::fprintf(stderr, "the race did not end in time\n");
        finish(Failed);
    }).detach();
}
void frame(const uint8_t* rdram) {
    if (!active || !rdram) return;
    // The start of the race, and then as long as the file says and some more.
    constexpr int64_t rate = 30, spare = 30;
    if (steps > (recording.total_ms / 1000 + spare) * rate) {
        std::printf("rejected: the race does not end in the time that the file says\n");
        finish(False);
    }
    if (steps != 0 && render::race::active(rdram) && render::race::word(rdram, globals::results_page.address) != 0) compare(rdram);
}
}
