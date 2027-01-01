#include "game_menu_modern.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <deque>
#include <mutex>
#include <numbers>

namespace wdc::menu_modern {
namespace {
constexpr float pi = std::numbers::pi_v<float>;
std::atomic<Choices> choices{Choices{}};
std::atomic<bool> revved{false};
// Both end by themselves when the menus no longer say so: a race, a loaded state or
// a warp can take over at any time.
class Lease {
public:
    bool held() const { return now() < until_.load(std::memory_order_acquire); }
    void set(bool on) { until_.store(on ? now() + 1000 : 0, std::memory_order_release); }
private:
    static int64_t now() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    std::atomic<int64_t> until_{0};
};
Lease naming, car_shown;
std::mutex mutex;
std::deque<Press> presses;
Showroom wishes;
constexpr size_t most_presses = 64;
constexpr float update_seconds = 1.0f / 60.0f;

void queue(Press press) {
    std::lock_guard lock(mutex);
    if (naming.held() && presses.size() < most_presses) presses.push_back(press);
}
float toward(float from, float to, float per_second) { return from + (to - from) * (1 - std::exp(-per_second * update_seconds)); }
}

void configure(Choices value) { choices.store(normalize(value), std::memory_order_relaxed); }
Choices chosen() { return choices.load(std::memory_order_relaxed); }

std::optional<char> name_letter(uint32_t character) {
    if (character >= 'A' && character <= 'Z') character += 'a' - 'A';
    if (character == 0 || character > 0x7F || name_letters.find(char(character)) == std::string_view::npos) return std::nullopt;
    return char(character);
}
bool type(std::string& name, Press press) {
    if (press.key == Key::Backspace) {
        if (name.empty()) return false;
        name.pop_back();
        return true;
    }
    const auto letter = press.key == Key::Letter ? name_letter(uint8_t(press.letter)) : std::nullopt;
    if (!letter || name.size() >= size_t(longest_name)) return false;
    name.push_back(*letter);
    return true;
}
void take_names(bool open) {
    std::lock_guard lock(mutex);
    if (naming.held() != open) presses.clear();
    naming.set(open);
}
bool takes_names() { return naming.held(); }
void typed(std::string_view text) {
    // Every byte of a letter outside ASCII has its top bit set, and the font has none of those.
    for (const char byte : text)
        if (const auto letter = name_letter(uint8_t(byte))) queue({Key::Letter, *letter});
}
void pressed(Key key) { queue({key}); }
std::optional<Press> next_press() {
    std::lock_guard lock(mutex);
    if (presses.empty()) return std::nullopt;
    const Press press = presses.front();
    presses.pop_front();
    return press;
}

float wrapped(float angle) {
    if (!std::isfinite(angle)) return 0;
    return std::remainder(angle, 2 * pi);
}
Orbit clamped(Orbit orbit) {
    orbit.yaw = wrapped(orbit.yaw);
    orbit.distance = std::isfinite(orbit.distance) ? std::clamp(orbit.distance, nearest, farthest) : stock_distance;
    const float lowest = std::asin((least_height(orbit.distance) - look_height) / orbit.distance);
    orbit.pitch = std::clamp(std::isfinite(orbit.pitch) ? orbit.pitch : 0.0f, lowest, highest_pitch);
    return orbit;
}
Orbit stock_orbit() {
    const float up = stock_height - look_height;
    return {0, std::atan2(up, stock_distance), std::hypot(up, stock_distance)};
}
Shot shot_of(const Orbit& orbit) {
    return {stock_yaw + orbit.yaw, look_height + orbit.distance * std::sin(orbit.pitch), orbit.distance * std::cos(orbit.pitch)};
}

void Camera::hold() {
    if (!held_ && share_ <= 0) wanted_ = shown_ = stock_orbit();
    held_ = true;
}
void Camera::turn(float yaw, float pitch) {
    if (yaw == 0 && pitch == 0) return;
    hold();
    wanted_ = clamped({wanted_.yaw + yaw, wanted_.pitch + pitch, wanted_.distance});
}
void Camera::zoom(float steps) {
    if (steps == 0) return;
    hold();
    wanted_ = clamped({wanted_.yaw, wanted_.pitch, wanted_.distance * std::pow(0.88f, steps)});
}
void Camera::next_zoom() {
    hold();
    const float usual = stock_orbit().distance;
    wanted_.distance = wanted_.distance < usual - 0.1f ? 7.0f : wanted_.distance > usual + 0.1f ? usual : 3.3f;
    wanted_ = clamped(wanted_);
}
Shot Camera::advance(Shot stock) {
    if (!away()) return stock;
    const Orbit target = held_ ? wanted_ : stock_orbit();
    // The short way round, over the wrap too.
    shown_.yaw = wrapped(shown_.yaw + wrapped(target.yaw - shown_.yaw) * (1 - std::exp(-12 * update_seconds)));
    shown_.distance = toward(shown_.distance, target.distance, 10);
    shown_.pitch = toward(shown_.pitch, target.pitch, 12);
    shown_ = clamped(shown_);
    share_ = held_ ? std::min(share_ + 0.08f, 1.0f) : std::max(share_ - 0.02f, 0.0f);
    if (!held_ && share_ <= 0) {
        forget();
        return stock;
    }
    // The ROM's view rises and sinks; the player's stays where it was put.
    const Shot own = shot_of(shown_);
    const auto mixed = [&](float a, float b) { return a + (b - a) * share_; };
    return {stock.yaw + shown_.yaw, mixed(stock.height, own.height), mixed(stock.distance, own.distance)};
}

void ask(const Showroom& wish) {
    std::lock_guard lock(mutex);
    if (!car_shown.held()) return;
    if (std::isfinite(wish.yaw)) wishes.yaw += wish.yaw;
    if (std::isfinite(wish.pitch)) wishes.pitch += wish.pitch;
    if (std::isfinite(wish.zoom)) wishes.zoom += wish.zoom;
    wishes.next_zoom |= wish.next_zoom;
    wishes.headlights ^= wish.headlights;
    wishes.brakes ^= wish.brakes;
    wishes.lamps |= wish.lamps;
}
void rev(bool held) { revved.store(held, std::memory_order_relaxed); }
Showroom take_wishes() {
    std::lock_guard lock(mutex);
    auto result = wishes;
    wishes = {};
    result.revving = revved.load(std::memory_order_relaxed);
    return result;
}
void show_car(bool shown) {
    std::lock_guard lock(mutex);
    if (car_shown.held() != shown) wishes = {};
    car_shown.set(shown);
}
bool shows_car() { return car_shown.held(); }

void step_lamps(Lamps& lamps) {
    const Lamps before = lamps;
    lamps.head = before.head != before.brake ? before.head : !before.brake;
    lamps.brake = before.head;
}

void Engine::advance(bool held) {
    if (!held && rpm_ <= 0) return;
    rpm_ = std::max(rpm_, idle);
    if (held) {
        // Quick at first, then against the limiter, which cuts in and out.
        rpm_ += (limit * 1.12f - rpm_) * 0.055f;
        if (rpm_ > limit) rpm_ = limit - 420;
        quiet_ = 0;
        return;
    }
    rpm_ += (idle - rpm_) * 0.035f;
    if (rpm_ < idle * 1.15f && ++quiet_ > 50) rpm_ = 0, quiet_ = 0;
}
float Engine::volume() const {
    if (rpm_ <= 0) return 0;
    const float fading = 1 - float(quiet_) / 51;
    return std::clamp(0.35f + 0.65f * (rpm_ - idle) / (limit - idle), 0.0f, 1.0f) * fading;
}
}
