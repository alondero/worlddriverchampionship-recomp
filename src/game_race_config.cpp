#include "game_race_config.h"
#include <mutex>

namespace wdc::race_config {
namespace {
std::mutex mutex;
Choices current;
std::atomic<bool> restart{};
constexpr int32_t first_scene_without_race = 10; // information, credits, endings and demonstrations
}

void configure(Choices choices) {
    std::lock_guard lock(mutex);
    current = normalize(choices);
}
Choices chosen() {
    std::lock_guard lock(mutex);
    return current;
}
int32_t weather(int32_t authored, int32_t race_kind) {
    const int choice = chosen().weather;
    if (choice == course_weather || race_kind >= first_scene_without_race) return authored;
    constexpr int32_t day = 0, night = 2;
    return choice == rain_by_day ? day : choice == rain_by_night ? night : choice - 1;
}
bool mirrored_quick_race() { return chosen().mirrored; }

void request_restart() { restart.store(true); }
bool take_restart_request() { return restart.exchange(false); }
}
