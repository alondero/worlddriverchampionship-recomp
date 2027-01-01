#include "wheel_device.h"
#include "log.h"
#include <algorithm>
#include <cmath>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

namespace wdc::wheel_device {
namespace {
struct Device {
    SDL_Joystick* handle = nullptr;
    std::string guid;
    bool is_wheel = false;
    std::vector<int> first;     // each axis when the device was opened
    std::vector<char> moved;    // SDL reports 0 until an axis moves, which is half a pedal
};
std::unordered_map<SDL_JoystickID, Device> devices;
std::filesystem::path file;
wheel::Bindings bindings;
bool own_bindings = false, changed = true;

struct Motor {
    SDL_JoystickID id = -1;
    SDL_Haptic* handle = nullptr;
    unsigned features = 0;
    int constant = -1, spring = -1, damper = -1;
    haptics::Force sent;
} motor;

int wanted = -1; // a role that is being learned
struct Baseline { std::vector<int> axes; std::vector<char> buttons; };
std::unordered_map<SDL_JoystickID, Baseline> baselines;

// Between this thread and the settings page.
std::mutex status_mutex;
Status shown;
bool status_wanted = false;
std::optional<int> request;
constexpr int reset_request = -2;

std::string guid_of(SDL_Joystick* joystick) {
    char text[33]{};
    SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(joystick), text, sizeof(text));
    return text;
}
const Device* find(const std::string& guid) {
    for (const auto& [id, device] : devices)
        if (device.guid == guid) return &device;
    return nullptr;
}
Device* wheel_device(SDL_JoystickID id) {
    const auto found = devices.find(id);
    return found == devices.end() ? nullptr : &found->second;
}
wheel::Bindings layout() {
    const auto* device = wheel_device(active());
    return own_bindings || !device ? bindings : wheel::usual_bindings(SDL_JoystickNumAxes(device->handle));
}
// The raw value, or false while nobody knows where the axis is.
bool value_of(const wheel::Axis& axis, int& value) {
    const auto* device = axis.device.empty() ? wheel_device(active()) : find(axis.device);
    if (!device || axis.index < 0 || axis.index >= int(device->first.size()) || !device->moved[size_t(axis.index)]) return false;
    value = SDL_JoystickGetAxis(device->handle, axis.index);
    return true;
}

void close_motor() {
    if (motor.handle) SDL_HapticClose(motor.handle);
    motor = {};
}
int add_condition(uint16_t type) {
    if (!(motor.features & type)) return -1;
    SDL_HapticEffect effect{};
    effect.condition.type = type;
    effect.condition.length = SDL_HAPTIC_INFINITY;
    effect.condition.direction.type = SDL_HAPTIC_STEERING_AXIS;
    effect.condition.right_sat[0] = effect.condition.left_sat[0] = 0xFFFF;
    return SDL_HapticNewEffect(motor.handle, &effect);
}
void set_condition(int effect_id, uint16_t type, float strength) {
    if (effect_id < 0) return;
    SDL_HapticEffect effect{};
    effect.condition.type = type;
    effect.condition.length = SDL_HAPTIC_INFINITY;
    effect.condition.direction.type = SDL_HAPTIC_STEERING_AXIS;
    effect.condition.right_sat[0] = effect.condition.left_sat[0] = 0xFFFF;
    effect.condition.right_coeff[0] = effect.condition.left_coeff[0] = int16_t(std::lround(std::clamp(strength, 0.0f, 1.0f) * 32767.0f));
    SDL_HapticUpdateEffect(motor.handle, effect_id, &effect);
}
SDL_HapticEffect constant_effect(float torque) {
    SDL_HapticEffect effect{};
    effect.constant.type = SDL_HAPTIC_CONSTANT;
    effect.constant.direction.type = SDL_HAPTIC_STEERING_AXIS;
    // The wheel lets go by itself should the game stop sending.
    effect.constant.length = uint32_t(haptics::lease_ms);
    effect.constant.level = int16_t(std::lround(std::clamp(torque, -1.0f, 1.0f) * 32767.0f));
    return effect;
}
void open_motor(SDL_JoystickID id) {
    if (motor.id == id) return;
    close_motor();
    motor.id = id;
    auto* device = wheel_device(id);
    if (!device || !SDL_WasInit(SDL_INIT_HAPTIC) || SDL_JoystickIsHaptic(device->handle) != 1) return;
    motor.handle = SDL_HapticOpenFromJoystick(device->handle);
    if (!motor.handle) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] the wheel's motor cannot be used: %s\n", SDL_GetError());
        return;
    }
    motor.features = SDL_HapticQuery(motor.handle);
    if (motor.features & SDL_HAPTIC_AUTOCENTER) SDL_HapticSetAutocenter(motor.handle, 0);
    if (motor.features & SDL_HAPTIC_GAIN) SDL_HapticSetGain(motor.handle, 100);
    if (motor.features & SDL_HAPTIC_CONSTANT) {
        auto effect = constant_effect(0);
        motor.constant = SDL_HapticNewEffect(motor.handle, &effect);
    }
    motor.spring = add_condition(SDL_HAPTIC_SPRING);
    motor.damper = add_condition(SDL_HAPTIC_DAMPER);
}

std::string describe(const wheel::Bindings& used, int role) {
    if (role >= first_button_role) {
        const int bound = used.buttons[size_t(role - first_button_role)];
        return bound < 0 ? "None" : "Button " + std::to_string(bound + 1);
    }
    const auto& axis = role == steering_role ? used.steering : role == throttle_role ? used.throttle : used.brake;
    return axis.index < 0 ? "None" : "Axis " + std::to_string(axis.index + 1);
}
void begin_learning(int role) {
    wanted = role;
    baselines.clear();
    changed = true; // which device steers may be another one now
}
void answer_page() {
    std::lock_guard lock(status_mutex);
    if (request && *request == reset_request) {
        own_bindings = false;
        bindings = {};
        std::error_code error;
        if (!file.empty()) std::filesystem::remove(file, error);
        begin_learning(-1);
    } else if (request) {
        begin_learning(*request);
    }
    request.reset();
    if (!status_wanted) return;
    status_wanted = false;
    const auto* device = wheel_device(active());
    const char* text = device ? SDL_JoystickName(device->handle) : nullptr;
    shown.wheel = text ? text : device ? "Steering wheel" : "";
    shown.force = has_force();
    shown.learning = wanted;
    const auto used = layout();
    for (int role = 0; role < roles; ++role) shown.bound[size_t(role)] = describe(used, role);
}
void note_axes() {
    for (auto& [id, device] : devices)
        for (size_t i = 0; i < device.first.size(); ++i) {
            const int now = SDL_JoystickGetAxis(device.handle, int(i));
            if (device.moved[i] || now == device.first[i]) continue;
            // A first report that lands on an end is where a pedal rests.
            device.moved[i] = 1;
        }
}
void look_for_input() {
    if (wanted < 0) return;
    for (auto& [id, device] : devices) {
        auto& base = baselines[id];
        const bool begun = base.axes.size() == device.first.size();
        if (!begun) {
            for (size_t i = 0; i < device.first.size(); ++i) base.axes.push_back(SDL_JoystickGetAxis(device.handle, int(i)));
            for (int i = 0; i < SDL_JoystickNumButtons(device.handle); ++i) base.buttons.push_back(char(SDL_JoystickGetButton(device.handle, i)));
            continue;
        }
        const auto finish = [&](wheel::Bindings changed_to) {
            bindings = std::move(changed_to);
            own_bindings = true;
            if (!file.empty() && !wheel::save(file, bindings)) wdc::log(wdc::LogLevel::Warn, "[wdc] could not save the wheel's layout\n");
            begin_learning(-1);
        };
        if (wanted >= first_button_role) {
            for (size_t i = 0; i < base.buttons.size(); ++i) {
                const bool down = SDL_JoystickGetButton(device.handle, int(i)) != 0;
                if (down && !base.buttons[i]) {
                    auto next = layout();
                    next.buttons[size_t(wanted - first_button_role)] = int(i);
                    return finish(next);
                }
                base.buttons[i] = char(down);
            }
            continue;
        }
        for (size_t i = 0; i < base.axes.size(); ++i) {
            const int now = SDL_JoystickGetAxis(device.handle, int(i));
            // An axis that SDL did not know until now jumps to where it rests.
            if (!device.moved[i]) { base.axes[i] = now; continue; }
            if (base.axes[i] == 0 && device.first[i] == 0 && std::abs(now) > 32000 && wanted != steering_role) { base.axes[i] = now; device.first[i] = now; continue; }
            auto next = layout();
            auto& axis = wanted == steering_role ? next.steering : wanted == throttle_role ? next.throttle : next.brake;
            wheel::Axis found;
            if (!wheel::found_axis(base.axes[i], now, found, wanted == steering_role)) continue;
            found.index = int(i);
            found.device = device.guid;
            axis = found;
            return finish(next);
        }
    }
}
}

void open(const std::filesystem::path& path) {
    file = path;
    own_bindings = wheel::load(file, bindings);
    changed = true;
}
void close() {
    close_motor();
    for (auto& [id, device] : devices) SDL_JoystickClose(device.handle);
    devices.clear();
    baselines.clear();
    changed = true;
}
void devices_changed() { changed = true; }
void rescan() {
    answer_page();
    if (changed) {
        changed = false;
        std::erase_if(devices, [](auto& entry) {
            if (SDL_JoystickGetAttached(entry.second.handle)) return false;
            if (motor.id == entry.first) close_motor();
            SDL_JoystickClose(entry.second.handle);
            baselines.erase(entry.first);
            return true;
        });
        for (int i = 0; i < SDL_NumJoysticks(); ++i) {
            const auto id = SDL_JoystickGetDeviceInstanceID(i);
            if (SDL_IsGameController(i) || id < 0 || devices.contains(id)) continue;
            auto* handle = SDL_JoystickOpen(i);
            if (!handle) continue;
            Device device{handle, guid_of(handle), SDL_JoystickGetType(handle) == SDL_JOYSTICK_TYPE_WHEEL, {}, {}};
            for (int axis = 0; axis < SDL_JoystickNumAxes(handle); ++axis) {
                int16_t at = 0;
                const bool known = SDL_JoystickGetAxisInitialState(handle, axis, &at) == SDL_TRUE && at != 0; // 0 may only mean that nothing came yet
                device.first.push_back(at);
                device.moved.push_back(char(known));
            }
            wdc::log(wdc::LogLevel::Info, "[wdc] %s: %s, %d axes\n", device.is_wheel ? "steering wheel" : "joystick", SDL_JoystickName(handle), int(device.first.size()));
            devices.emplace(id, std::move(device));
        }
        if (active() >= 0 && !SDL_WasInit(SDL_INIT_HAPTIC)) SDL_InitSubSystem(SDL_INIT_HAPTIC);
        open_motor(active());
    }
    note_axes();
    look_for_input();
}

// The device that someone chose to steer with, or else what SDL knows as a wheel.
SDL_JoystickID active() {
    SDL_JoystickID found = -1;
    for (const auto& [id, device] : devices) {
        if (own_bindings && !bindings.steering.device.empty() ? device.guid != bindings.steering.device : !device.is_wheel) continue;
        if (found < 0 || id < found) found = id;
    }
    return found;
}
bool has_force() { return motor.handle && motor.constant >= 0; }

Controls read(float range, float rotation) {
    Controls found;
    const auto* device = wheel_device(active());
    if (!device) return found;
    const auto used = layout();
    int value = 0;
    if (value_of(used.steering, value)) found.steering = wheel::steer(used.steering, value, range, rotation);
    if (value_of(used.throttle, value)) found.throttle = wheel::pedal(used.throttle, value);
    if (value_of(used.brake, value)) found.brake = wheel::pedal(used.brake, value);
    for (size_t i = 0; i < used.buttons.size(); ++i)
        if (used.buttons[i] >= 0 && used.buttons[i] < SDL_JoystickNumButtons(device->handle) && SDL_JoystickGetButton(device->handle, used.buttons[i]))
            found.buttons |= wheel::button_bits[i];
    if (SDL_JoystickNumHats(device->handle) > 0) {
        const auto hat = SDL_JoystickGetHat(device->handle, 0);
        constexpr std::pair<uint8_t, uint16_t> pad[] = {{SDL_HAT_UP, 0x0800}, {SDL_HAT_DOWN, 0x0400}, {SDL_HAT_LEFT, 0x0200}, {SDL_HAT_RIGHT, 0x0100}};
        for (const auto [direction, bit] : pad)
            if (hat & direction) found.buttons |= bit;
    }
    return found;
}

void drive(const haptics::Force& force) {
    if (force_sink) force_sink(force);
    if (!motor.handle) return;
    const bool still = force.torque == 0 && force.spring == 0 && force.damper == 0;
    if (still) {
        if (motor.sent.torque != 0 || motor.sent.spring != 0 || motor.sent.damper != 0) SDL_HapticStopAll(motor.handle);
        motor.sent = {};
        return;
    }
    if (motor.constant >= 0) {
        auto effect = constant_effect(force.torque);
        if (SDL_HapticUpdateEffect(motor.handle, motor.constant, &effect) == 0) SDL_HapticRunEffect(motor.handle, motor.constant, 1);
    }
    // `sent` stays what the wheel has, so that many small changes add up.
    const auto condition = [&](int effect, uint16_t type, float now, float& before) {
        if (effect < 0 || now == before || (now != 0 && std::fabs(now - before) < 0.01f)) return;
        set_condition(effect, type, now);
        if (before == 0) SDL_HapticRunEffect(motor.handle, effect, 1);
        before = now;
    };
    condition(motor.spring, SDL_HAPTIC_SPRING, force.spring, motor.sent.spring);
    condition(motor.damper, SDL_HAPTIC_DAMPER, force.damper, motor.sent.damper);
    motor.sent.torque = force.torque;
}

Status status() {
    std::lock_guard lock(status_mutex);
    status_wanted = true;
    return shown;
}
void learn(int role) {
    std::lock_guard lock(status_mutex);
    request = role < roles ? std::max(role, -1) : -1;
}
void reset_bindings() {
    std::lock_guard lock(status_mutex);
    request = reset_request;
}
bool is_learning() { return wanted >= 0; }
}
