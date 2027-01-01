#include "input.h"
#include "../log.h"
#include "frontend.h"
#include "game_driving.h"
#include "ports.h"
#include "rumble.h"
#include "rumble_output.h"
#include "recompinput/recompinput.h"
#include "recompinput/input_events.h"
#include "recompinput/profiles.h"
#include "recompui/config.h"
#include <atomic>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <vector>

namespace wdc::input {
namespace {
std::recursive_mutex input_mutex;
using ports::Keyboard;
// One coherent, host-owned snapshot for each port. Signed axes use 16-bit fixed point in
// [-32767,32767]; no guest RAM or SDL object crosses the runtime callback.
std::array<std::atomic<uint64_t>, ports::count> snapshots{};
// SDL thread only.
struct PortState {
    bool wait_for_release = false;
    uint16_t held = 0, ignored = 0; // buttons, and those to let go before they count again
};
std::array<PortState, ports::count> port_states;
ports::Places places;
uint32_t seats_seen{}; // of ports::Seats::change
bool focused = true;
std::unordered_map<SDL_JoystickID, RumbleOutput> rumble_outputs;

void load_controller_database(const std::filesystem::path& file) {
    std::error_code error;
    if (!std::filesystem::is_regular_file(file, error)) return;

    const auto path = file.u8string();
    const auto* utf8 = reinterpret_cast<const char*>(path.c_str());
    if (SDL_GameControllerAddMappingsFromFile(utf8) < 0) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] Could not load controller mappings from %s: %s\n",
                     utf8, SDL_GetError());
    }
}

// What works one port at this moment. The pads are the frontend's open handles,
// borrowed for one sample: there is no second device manager.
struct Source {
    bool keyboard = false;
    std::vector<SDL_GameController*> pads;
};
SDL_GameController* attached(SDL_JoystickID id) {
    auto* controller = recompinput::get_controller_from_joystick_id(id);
    return controller && SDL_GameControllerGetAttached(controller) ? controller : nullptr;
}
Keyboard keyboard_seat() {
    return Keyboard(std::get<uint32_t>(recompui::config::get_config("driving-controls").get_option_value("keyboard_seat")));
}
bool seats_swapped() { return std::get<bool>(recompui::config::get_config("driving-controls").get_option_value("swap_players")); }
std::array<Source, ports::count> find_sources() {
    std::array<Source, ports::count> found;
    if (!ports::separate()) {
        found[0].keyboard = true;
        for (int i = 0; i < SDL_NumJoysticks(); ++i)
            if (auto* pad = attached(SDL_JoystickGetDeviceInstanceID(i))) found[0].pads.push_back(pad);
        return found;
    }
    const auto keyboard = keyboard_seat();
    const bool swapped = seats_swapped();
    found[places.keyboard_port(keyboard, swapped)].keyboard = true;
    for (int i = 0; i < ports::count; ++i) {
        const int port = ports::Places::port_of(i, keyboard, swapped);
        if (port < 0 || places.pads[i] == ports::nobody) continue;
        if (auto* pad = attached(places.pads[i])) found[port].pads.push_back(pad);
    }
    return found;
}

// How far a binding is pressed, [0,1]. The gamepad part follows the frontend's own
// evaluator, which only knows all pads together or its own player assignment.
float pressed(const Source& source, const recompinput::InputField& field) {
    using recompinput::InputType;
    if (field.input_type == InputType::Keyboard)
        return source.keyboard ? recompinput::get_input_analog(0, field) : 0.0f;
    float most = 0;
    if (field.input_type == InputType::ControllerDigital && field.input_id >= 0 && field.input_id < SDL_CONTROLLER_BUTTON_MAX) {
        for (auto* pad : source.pads)
            if (SDL_GameControllerGetButton(pad, SDL_GameControllerButton(field.input_id))) most = 1;
    } else if (field.input_type == InputType::ControllerAnalog && field.input_id != 0 && std::abs(field.input_id) <= SDL_CONTROLLER_AXIS_MAX) {
        const auto axis = SDL_GameControllerAxis(std::abs(field.input_id) - 1);
        for (auto* pad : source.pads) {
            const float value = SDL_GameControllerGetAxis(pad, axis) * (field.input_id < 0 ? -1.0f : 1.0f) / 32768.0f;
            most = std::max(most, std::clamp(value, 0.0f, 1.0f));
        }
    }
    return most;
}
using Input = recompinput::GameInput;
// The same bindings serve every gamepad.
const std::array<int, 2> bindings() {
    using namespace recompinput;
    return {profiles::get_input_profile_for_player(0, InputDevice::Controller),
            profiles::get_input_profile_for_player(0, InputDevice::Keyboard)};
}
struct Controls {
    uint16_t buttons{};
    float x{}, y{};
    driving::Pedals pedals{};
};
Controls read_controls(const Source& source) {
    using namespace recompinput;
    static constexpr std::pair<Input, uint16_t> buttons[] = {
#define DEFINE_INPUT(name, value, readable) {Input::name, value},
        DEFINE_N64_BUTTON_INPUTS()
#undef DEFINE_INPUT
    };
    Controls found;
    if (game_input_disabled()) return found;
    const auto profiles_used = bindings();
    for (size_t device = 0; device < profiles_used.size(); ++device) {
        const int profile = profiles_used[device];
        if (profile < 0) continue;
        const auto total = [&](Input input) {
            float sum = 0;
            for (size_t i = 0; i < num_bindings_per_input; ++i) sum += pressed(source, profiles::get_input_binding(profile, input, i));
            return std::clamp(sum, 0.0f, 1.0f);
        };
        for (const auto [input, bit] : buttons)
            for (size_t i = 0; i < num_bindings_per_input; ++i)
                if (pressed(source, profiles::get_input_binding(profile, input, i)) >= axis_digital_threshold) found.buttons |= bit;
        found.x += total(Input::X_AXIS_POS) - total(Input::X_AXIS_NEG);
        found.y += total(Input::Y_AXIS_POS) - total(Input::Y_AXIS_NEG);
        if (device == 0) apply_joystick_deadzone(found.x, found.y, &found.x, &found.y); // gamepads only
    }
    found.x = std::clamp(found.x, -1.0f, 1.0f);
    found.y = std::clamp(found.y, -1.0f, 1.0f);
    return found;
}

// This is WDC's only SDL rumble sender. Do not call recompinput::update_rumble
// alongside it: its smoothing and long duration conflict with the ROM pulses
// and the bounded lease. General supplies amplitude and persistence; see the input reference.
void apply_rumble(SDL_GameController* controller, uint16_t strength) {
    // Match the shared frontend's high-frequency motor routing. Short
    // leases also stop the device if the host pump stalls or exits abruptly.
    const auto id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller));
    rumble_outputs[id].apply(strength, [&](uint16_t value) {
        return SDL_GameControllerRumble(controller, 0, value, value ? 150 : 0);
    });
}
void silence_all() {
    for (int i = 0; i < SDL_NumJoysticks(); ++i)
        if (auto* pad = attached(SDL_JoystickGetDeviceInstanceID(i))) apply_rumble(pad, 0);
}
float pedal_value(const Source& source, const std::string& pedal) {
    using namespace recompinput;
    const auto& config = recompui::config::get_config("driving-controls");
    if (std::get<uint32_t>(config.get_option_value(pedal + "_mode")) != 1) return 0;
    const auto axis = std::get<uint32_t>(config.get_option_value(pedal + "_axis"));
    if (axis == 0 || axis > SDL_CONTROLLER_AXIS_MAX) return 0;
    const bool negative = std::get<bool>(config.get_option_value(pedal + "_negative"));
    const float value = pressed(source, InputField::controller_analog(SDL_GameControllerAxis(axis - 1), !negative));
    auto number = [&](const char* suffix, double low, double high, double fallback) {
        const double v = std::get<double>(config.get_option_value(pedal + suffix));
        return float(std::isfinite(v) ? std::clamp(v, low, high) : fallback);
    };
    const float deadzone = number("_deadzone", 0, 0.95, 0.05);
    const float saturation = std::max(deadzone + 0.01f, number("_saturation", 0.05, 1, 1));
    return std::clamp((value - deadzone) / (saturation - deadzone), 0.0f, 1.0f);
}
bool gameplay_held(const Source& source, driving::Pedals pedals) {
    using namespace recompinput;
    if (pedals.throttle > 0 || pedals.brake > 0) return true;
    const float deadzone = float(recompui::config::general::get_joystick_deadzone() / 100.0);
    const auto profiles_used = bindings();
    for (size_t device = 0; device < profiles_used.size(); ++device) {
        if (profiles_used[device] < 0) continue;
        for (int i = 0; i < int(Input::COUNT); ++i) {
            const auto input = Input(i);
            if (get_game_input_is_menu(input)) continue;
            const bool stick = input == Input::X_AXIS_POS || input == Input::X_AXIS_NEG ||
                input == Input::Y_AXIS_POS || input == Input::Y_AXIS_NEG;
            for (size_t binding = 0; binding < num_bindings_per_input; ++binding) {
                const float value = pressed(source, profiles::get_input_binding(profiles_used[device], input, binding));
                if (stick ? value > (device == 1 ? 0.0f : deadzone) : value >= axis_digital_threshold)
                    return true;
            }
        }
    }
    return false;
}
void publish_connected() {
    ports::connected.store(places.occupied(keyboard_seat(), seats_swapped()), std::memory_order_release);
}
}
std::recursive_mutex& mutex() { return input_mutex; }

void configure() {
    using namespace recompinput;
    using G = GameInput;
    using F = InputField;
    players::set_single_player_mode(true);
    // Preserve the port's existing keyboard layout. Move C buttons away from
    // arrow-key steering; every N64 input remains visible and rebindable.
    for (auto [input, key] : {
        std::pair{G::A, SDL_SCANCODE_X}, {G::B, SDL_SCANCODE_Z},
        {G::Z, SDL_SCANCODE_SPACE}, {G::R, SDL_SCANCODE_RSHIFT},
        {G::L, SDL_SCANCODE_LSHIFT}, {G::START, SDL_SCANCODE_RETURN},
        {G::C_UP, SDL_SCANCODE_I}, {G::C_DOWN, SDL_SCANCODE_K},
        {G::C_LEFT, SDL_SCANCODE_J}, {G::C_RIGHT, SDL_SCANCODE_L},
        {G::DPAD_UP, SDL_SCANCODE_T}, {G::DPAD_DOWN, SDL_SCANCODE_G},
        {G::DPAD_LEFT, SDL_SCANCODE_F}, {G::DPAD_RIGHT, SDL_SCANCODE_H}}) {
        set_default_mapping_for_keyboard(input, {F::keyboard(key)});
    }
    set_default_mapping_for_keyboard(G::X_AXIS_NEG, {F::keyboard(SDL_SCANCODE_LEFT), F::keyboard(SDL_SCANCODE_A)});
    set_default_mapping_for_keyboard(G::X_AXIS_POS, {F::keyboard(SDL_SCANCODE_RIGHT), F::keyboard(SDL_SCANCODE_D)});
    set_default_mapping_for_keyboard(G::Y_AXIS_POS, {F::keyboard(SDL_SCANCODE_UP), F::keyboard(SDL_SCANCODE_W)});
    set_default_mapping_for_keyboard(G::Y_AXIS_NEG, {F::keyboard(SDL_SCANCODE_DOWN), F::keyboard(SDL_SCANCODE_S)});
    // Adjacent face buttons for accelerate/brake. Keep the right stick for C.
    set_default_mapping_for_controller(G::B, {F::controller_digital(SDL_CONTROLLER_BUTTON_B)});
    set_default_mapping_for_controller(G::BACK_MENU, {F::controller_digital(SDL_CONTROLLER_BUTTON_B)});
    set_default_mapping_for_controller(G::C_RIGHT, {F::controller_analog(SDL_CONTROLLER_AXIS_RIGHTX)});
    set_game_input_name(G::A, "A / Accelerate / Select");
    set_game_input_name(G::B, "B / Brake / Back");
    set_game_input_name(G::START, "Start / Pause");
    set_game_input_description(G::TOGGLE_MENU,
        "Open or close settings. Pause the race with Start first; settings do not pause the game. Escape or F1 also opens settings.");
}

void initialize_controllers(const std::filesystem::path& executable_dir,
                            const std::filesystem::path& settings_dir) {
    constexpr auto database = "gamecontrollerdb.txt";
    const auto settings_file = settings_dir / database;
    std::error_code error;
    if (!executable_dir.empty()) {
        const auto executable_file = executable_dir / database;
        if (settings_dir.empty() || !std::filesystem::equivalent(executable_file, settings_file, error)) {
            load_controller_database(executable_file);
        }
    }
    if (!settings_dir.empty()) load_controller_database(settings_file);

    std::lock_guard lock(input_mutex);
    SDL_PumpEvents();
    // SDL2 can leave an already-connected joystick unannounced after mapping
    // import. Replace pending adds with the current list and consume each
    // device index under the native SDL2 joystick lock.
    SDL_LockJoysticks();
    SDL_FlushEvent(SDL_CONTROLLERDEVICEADDED);
    const int devices = SDL_NumJoysticks();
    for (int index = 0; index < devices; ++index) {
        if (!SDL_IsGameController(index)) continue;
        SDL_Event event{};
        event.type = SDL_CONTROLLERDEVICEADDED;
        event.cdevice.which = index;
        handle_event(event);
    }
    SDL_UnlockJoysticks();
    publish_connected();
}

void stop_rumble() {
    std::lock_guard lock(input_mutex);
    for (int port = 0; port < ports::count; ++port) rumble::stop(port);
    silence_all();
}

void handle_event(SDL_Event& event) {
    std::lock_guard lock(input_mutex);
    if (event.type == SDL_WINDOWEVENT) {
        if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) { focused = false; stop_rumble(); }
        if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) focused = true;
    }
    // Clear a port's pending effect before its handle is closed or reassigned.
    // The other ports go on.
    const auto silence = [](int place) {
        const int port = place < 0 ? 0 : ports::Places::port_of(place, keyboard_seat(), seats_swapped());
        rumble::stop(ports::separate() ? std::max(port, 0) : 0);
    };
    if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
        if (auto* pad = attached(event.cdevice.which)) apply_rumble(pad, 0);
        rumble_outputs.erase(event.cdevice.which);
        silence(places.unplug(event.cdevice.which));
    }
    const SDL_JoystickID added = event.type == SDL_CONTROLLERDEVICEADDED ? SDL_JoystickGetDeviceInstanceID(event.cdevice.which) : ports::nobody;
    recompinput::process_event(event);
    if (added != ports::nobody && recompinput::get_controller_from_joystick_id(added)) {
        const bool known = places.find(added) >= 0;
        const int place = places.plug(added);
        if (!known) silence(place);
    }
}

void sample(bool captured) {
    std::lock_guard lock(input_mutex);
    recompinput::finish_events();
    recompinput::poll_inputs();
    publish_connected();
    // Native reads are neutral while the UI captures input. Once it closes,
    // keep blocking until the mapped buttons and deadzoned stick are neutral.
    captured |= ui::captures_input();
    const double configured_strength = recompui::config::general::get_rumble_strength();
    const double strength = std::isfinite(configured_strength) ? std::clamp(configured_strength, 0.0, 100.0) : 0;
    const uint32_t change = ports::seats.change.load(std::memory_order_acquire);
    const bool reseated = change != seats_seen;
    seats_seen = change;

    const auto sources = find_sources();
    for (int port = 0; port < ports::count; ++port) {
        const auto& source = sources[port];
        auto& state = port_states[port];
        auto controls = read_controls(source);
        controls.pedals = {pedal_value(source, "throttle"), pedal_value(source, "brake")};
        if (captured) state.wait_for_release = true;
        else if (state.wait_for_release && !gameplay_held(source, controls.pedals)) state.wait_for_release = false;
        // A button that came with a device from another port is not a new press here.
        if (reseated) state.ignored = controls.buttons & ~state.held;
        state.held = controls.buttons;
        state.ignored &= controls.buttons;
        controls.buttons &= ~state.ignored;
        if (captured || state.wait_for_release) controls = {};

        const bool muted = captured || state.wait_for_release || !focused || strength == 0;
        if (muted) rumble::stop(port);
        // A concurrent guest Start must not override the SDL thread's capture gate.
        const auto motor = !muted && rumble::active(port) ? uint16_t(strength * 65535.0 / 100.0) : uint16_t(0);
        for (auto* pad : source.pads) apply_rumble(pad, motor);
        driving::publish(port, controls.pedals);
        const auto sx = static_cast<int16_t>(std::lround(controls.x * 32767.0f));
        const auto sy = static_cast<int16_t>(std::lround(controls.y * 32767.0f));
        snapshots[port].store(uint64_t(controls.buttons) | (uint64_t(std::bit_cast<uint16_t>(sx)) << 16) |
            (uint64_t(std::bit_cast<uint16_t>(sy)) << 32), std::memory_order_release);
    }
}

bool read(int port, uint16_t* buttons, float* x, float* y) {
    *buttons = 0; *x = *y = 0;
    if (!ports::has_controller(port)) return false;
    if (ui::captures_input()) return true;
    const uint64_t value = snapshots[port].load(std::memory_order_acquire);
    *buttons = uint16_t(value);
    *x = std::bit_cast<int16_t>(uint16_t(value >> 16)) / 32767.0f;
    *y = std::bit_cast<int16_t>(uint16_t(value >> 32)) / 32767.0f;
    return true;
}
}
