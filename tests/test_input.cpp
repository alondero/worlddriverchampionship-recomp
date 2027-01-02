// Exercise the shipped SDL -> recompinput profiles -> WDC snapshot path with
// a virtual gamepad. No ROM, physical controller, window or GPU is required.
#include "ui/input.h"
#include "ui/frontend_settings.h"
#include "game_driving.h"
#include "ports.h"
#include "rumble.h"
#include "haptics_modern.h"
#include "ui/wheel_device.h"
#include "graphics_config.h"
#include "game_menu_modern.h"
#include "recompinput/input_binding.h"
#include "recompinput/profiles.h"
#include "recompui/config.h"
#include "librecomp/game.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <utility>
#include "game_netplay.h"
namespace wdc::netrace { Status status() { return {}; } void leave() {} } // no game here

SDL_Window* window = nullptr;
std::vector<recomp::GameEntry> supported_games;
static bool capture{};
static uint16_t rumble_low{}, rumble_high{};
static int rumble_calls{};
static int failed_rumble_calls{};
static bool fail_next_stop{};
static int failed_stop_calls{};
static int SDLCALL rumble_callback(void*, Uint16 low, Uint16 high) {
    rumble_low = low; rumble_high = high; ++rumble_calls;
    if (low == 0 && high == 0 && fail_next_stop) {
        fail_next_stop = false; ++failed_stop_calls;
        return -1;
    }
    return 0;
}
static int SDLCALL failed_rumble_callback(void*, Uint16, Uint16) {
    ++failed_rumble_calls;
    return -1;
}
namespace wdc::ui { bool captures_input() { return capture; } }
namespace wdc::ui {
void request_settings(graphics::Settings, bool) {}
graphics::Settings requested_settings() { return graphics::snapshot(); }
}
static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
static void drain() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) wdc::input::handle_event(event);
    wdc::input::sample(capture);
}

static void test_startup_mappings(const std::filesystem::path& settings_dir) {
    const auto executable_dir = settings_dir / "player";
    std::filesystem::create_directory(executable_dir);
    std::ofstream executable_db(executable_dir / "gamecontrollerdb.txt");
    std::ofstream settings_db(settings_dir / "gamecontrollerdb.txt");
    auto attach = [&](Uint16 product, int executable_button, int settings_button) {
        SDL_VirtualJoystickDesc desc{};
        desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        desc.type = SDL_JOYSTICK_TYPE_UNKNOWN;
        desc.nbuttons = 6;
        desc.vendor_id = 0x1234;
        desc.product_id = product;
        desc.name = "WDC Startup Test Joystick";
        const int device = SDL_JoystickAttachVirtualEx(&desc);
        require(device >= 0 && !SDL_IsGameController(device), "test joystick must start unmapped");
        char guid[33]{};
        SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(device), guid, sizeof(guid));
        executable_db << guid << ",Startup Pad,a:b" << executable_button << ",platform:" << SDL_GetPlatform() << ",\n";
        if (settings_button >= 0) {
            settings_db << guid << ",Startup Pad,a:b" << settings_button << ",platform:" << SDL_GetPlatform() << ",\n";
        }
        return device;
    };
    const int executable_only = attach(0x5678, 5, -1);
    const int overridden = attach(0x5679, 5, 4);
    executable_db.close();
    settings_db.close();
    require(executable_db && settings_db, "could not write test mapping files");

    SDL_Event added{};
    added.type = SDL_CONTROLLERDEVICEADDED;
    added.cdevice.which = overridden;
    require(SDL_PushEvent(&added) == 1, "could not seed startup add event");
    wdc::input::initialize_controllers(executable_dir, settings_dir);
    require(!SDL_HasEvent(SDL_CONTROLLERDEVICEADDED), "startup add events were not flushed");

    // Detach in reverse index order. Force a second add through the hotplug
    // path and check the single removal releases SDL's last open reference.
    for (const auto [device, expected_button] : {std::pair{overridden, 4}, {executable_only, 5}}) {
        const auto id = SDL_JoystickGetDeviceInstanceID(device);
        auto* controller = recompinput::get_controller_from_joystick_id(id);
        require(controller != nullptr, "startup did not register an imported controller");
        const auto binding = SDL_GameControllerGetBindForButton(controller, SDL_CONTROLLER_BUTTON_A);
        require(binding.bindType == SDL_CONTROLLER_BINDTYPE_BUTTON && binding.value.button == expected_button,
                "startup mapping file or override precedence failed");
        added.cdevice.which = device;
        wdc::input::handle_event(added);
        require(SDL_JoystickDetachVirtual(device) == 0, "startup joystick detach failed");
        drain();
        require(recompinput::get_controller_from_joystick_id(id) == nullptr &&
                SDL_GameControllerFromInstanceID(id) == nullptr, "duplicate add leaked an SDL controller handle");
    }
}

static void test_places() {
    using namespace wdc::ports;
    Places places;
    require(places.plug(10) == 0 && places.plug(11) == 1 && places.plug(12) == 2 && places.plug(11) == 1, "pads take places in order");
    require(places.unplug(11) == 1 && places.find(10) == 0 && places.find(12) == 2, "an unplugged pad frees only its own place");
    require(places.keyboard_port(Keyboard::Auto, false) == 1 && places.plug(13) == 1 && places.keyboard_port(Keyboard::Auto, false) == 0,
        "the keyboard takes the seat without a pad");
    require(places.plug(14) == 3 && places.plug(15) == -1, "only four pads have a port");
    require(places.occupied(Keyboard::Shared, false) == 0b1111, "four ports are not occupied");
    Places one;
    one.plug(5);
    require(one.occupied(Keyboard::Auto, false) == 0b11 && one.occupied(Keyboard::Shared, false) == 1, "one pad and the keyboard");
    require(Places::port_of(0, Keyboard::FirstPlayer, false) == 1 && one.keyboard_port(Keyboard::FirstPlayer, false) == 0 &&
        Places::port_of(3, Keyboard::FirstPlayer, false) == -1, "keyboard as player 1");
    require(Places::port_of(0, Keyboard::SecondPlayer, false) == 0 && Places::port_of(1, Keyboard::SecondPlayer, false) == 2, "keyboard as player 2");
    require(Places::port_of(0, Keyboard::Auto, true) == 1 && one.keyboard_port(Keyboard::Auto, true) == 0 &&
        Places::port_of(2, Keyboard::Auto, true) == 2, "swapped players");
}

// Several virtual gamepads, each with a motor that remembers its strength.
struct VirtualPad {
    int device = -1;
    SDL_Joystick* joystick = nullptr;
    uint16_t low = 0, motor = 0, left = 0, right = 0;
    static int SDLCALL rumble(void* self, Uint16 low, Uint16 high) {
        static_cast<VirtualPad*>(self)->low = low;
        static_cast<VirtualPad*>(self)->motor = high;
        return 0;
    }
    static int SDLCALL rumble_triggers(void* self, Uint16 left, Uint16 right) {
        static_cast<VirtualPad*>(self)->left = left;
        static_cast<VirtualPad*>(self)->right = right;
        return 0;
    }
    bool quiet() const { return low == 0 && motor == 0 && left == 0 && right == 0; }
    void plug() {
        SDL_VirtualJoystickDesc descriptor{};
        descriptor.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        descriptor.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        descriptor.naxes = SDL_CONTROLLER_AXIS_MAX;
        descriptor.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
        descriptor.Rumble = rumble;
        descriptor.RumbleTriggers = rumble_triggers;
        descriptor.userdata = this;
        device = SDL_JoystickAttachVirtualEx(&descriptor);
        require(device >= 0, "virtual gamepad unavailable");
        joystick = SDL_JoystickOpen(device);
        axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
        axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
    }
    void unplug() {
        const auto id = SDL_JoystickInstanceID(joystick);
        SDL_JoystickClose(joystick);
        for (int i = 0; i < SDL_NumJoysticks(); ++i)
            if (SDL_JoystickGetDeviceInstanceID(i) == id) { require(SDL_JoystickDetachVirtual(i) == 0, "detach failed"); return; }
        require(false, "pad to unplug not found");
    }
    void button(SDL_GameControllerButton b, bool down) { require(SDL_JoystickSetVirtualButton(joystick, b, down) == 0, "button injection failed"); }
    void axis(SDL_GameControllerAxis a, int16_t value) { require(SDL_JoystickSetVirtualAxis(joystick, a, value) == 0, "axis injection failed"); }
};
struct Port {
    bool connected = false;
    uint16_t buttons = 0;
    float x = 0, y = 0;
    explicit Port(int port) { connected = wdc::input::read(port, &buttons, &x, &y); }
};

// Two and four people at one computer, without a gamepad's input, pedals or
// vibration reaching another one's port.
static bool full(float value) { return value > 0.999f; } // an axis ends one step before 1
static void test_ports() {
    auto& driving = recompui::config::get_config("driving-controls");
    recompui::config::get_config("general").update_option_value("joystick_deadzone", 5.0);
    auto& rumble = recompui::config::get_config(recompui::config::general::id);
    rumble.update_option_value(recompui::config::general::options::rumble_strength, 100.0);
    for (const char* pedal : {"throttle_mode", "brake_mode"}) driving.update_option_value(pedal, 1u);
    std::array<VirtualPad, 4> pads;
    pads[0].plug(); drain();
    require(Port(0).connected && Port(1).connected && !Port(2).connected, "one pad and the keyboard make two ports");
    pads[1].plug(); drain();
    require(Port(1).connected && !Port(2).connected, "two pads make two ports");

    // One person: any pad is player 1, and the second port stays quiet.
    pads[1].button(SDL_CONTROLLER_BUTTON_START, true); drain();
    require(Port(0).buttons == 0x1000 && Port(1).buttons == 0, "the second pad does not work in a one-player scene");
    // A button that is down when the seats change is not a new press for the other port.
    wdc::ports::seat(2, true); drain();
    require(Port(0).buttons == 0 && Port(1).buttons == 0, "a held button crossed into the other port");
    pads[1].button(SDL_CONTROLLER_BUTTON_START, false); drain();
    pads[1].button(SDL_CONTROLLER_BUTTON_START, true); drain();
    require(Port(0).buttons == 0 && Port(1).buttons == 0x1000, "player 2's press went astray");
    pads[1].button(SDL_CONTROLLER_BUTTON_START, false);

    pads[0].button(SDL_CONTROLLER_BUTTON_B, true);
    pads[0].axis(SDL_CONTROLLER_AXIS_LEFTX, 32767);
    pads[0].axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 32767);
    pads[1].button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER, true);
    pads[1].axis(SDL_CONTROLLER_AXIS_LEFTX, -32768);
    pads[1].axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, 32767);
    drain();
    const auto two_apart = [] {
        const Port first(0), second(1);
        const auto left = wdc::driving::read(0), right = wdc::driving::read(1);
        return first.buttons == 0x4000 && full(first.x) && second.buttons == 0x0020 && second.x == -1 &&
            full(left.throttle) && left.brake == 0 && right.throttle == 0 && full(right.brake);
    };
    require(two_apart(), "two pads are not independent");

    // Vibration reaches the pad of the player it is for.
    wdc::rumble::set_motor(1, true); drain();
    require(pads[1].motor == 65535 && pads[0].motor == 0, "player 2's vibration went to the wrong pad");
    wdc::rumble::set_motor(0, true); wdc::rumble::stop(1); drain();
    require(pads[0].motor == 65535 && pads[1].motor == 0, "player 1's vibration went to the wrong pad");

    // Player 2's pad goes and comes back. Player 1 notices nothing.
    wdc::rumble::set_motor(0, true);
    wdc::rumble::set_motor(1, true); drain();
    pads[1].unplug(); drain();
    const auto first_goes_on = [&] {
        const Port first(0);
        return first.buttons == 0x4000 && full(first.x) && wdc::driving::read(0).throttle > 0.999f;
    };
    require(first_goes_on() && wdc::rumble::active(0) && !wdc::rumble::active(1), "unplugging player 2 interrupted player 1");
    require(Port(1).connected && Port(1).buttons == 0 && wdc::driving::read(1).brake == 0, "player 2's input stayed after unplugging");
    pads[1] = {}; pads[1].plug(); drain();
    require(first_goes_on() && Port(1).buttons == 0 && Port(1).x == 0, "plugging player 2 in interrupted player 1");
    pads[1].button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER, true);
    pads[1].axis(SDL_CONTROLLER_AXIS_LEFTX, -32768);
    pads[1].axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, 32767); drain();
    require(two_apart(), "player 2 did not get the port back");

    // The other way round: player 1's pad goes, and player 2 keeps the port.
    pads[0].unplug(); drain();
    require(Port(0).connected && Port(0).buttons == 0 && Port(1).buttons == 0x0020, "player 2 moved when player 1's pad went");
    pads[0] = {}; pads[0].plug(); drain();

    driving.update_option_value("swap_players", true); drain();
    require(Port(0).buttons == 0x0020 && Port(1).buttons == 0, "swapping the players failed");
    driving.update_option_value("swap_players", false);
    driving.update_option_value("keyboard_seat", 1u); drain();
    require(Port(1).buttons == 0x0020, "sharing the keyboard moved a pad");
    driving.update_option_value("keyboard_seat", 2u); drain();
    require(Port(0).buttons == 0 && Port(2).connected && Port(2).buttons == 0x0020, "the keyboard did not get player 1 to itself");
    driving.update_option_value("keyboard_seat", 0u);

    // Four: every pad its own button, stick and trigger.
    pads[2].plug(); pads[3].plug(); drain();
    pads[1].button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER, false);
    const SDL_GameControllerButton buttons[] = {SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_DPAD_UP};
    const uint16_t bits[] = {0x4000, 0x0020, 0x1000, 0x0800};
    for (int i = 0; i < 4; ++i) {
        pads[i].button(buttons[i], true);
        pads[i].axis(SDL_CONTROLLER_AXIS_LEFTX, int16_t(i % 2 ? -32768 : 32767));
        pads[i].axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, int16_t(-32768 + 65535 * (i + 1) / 4));
    }
    pads[1].axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
    drain();
    for (int i = 0; i < 4; ++i) {
        const Port port(i);
        const float expected = std::clamp((float(i + 1) / 4 - 0.05f) / 0.95f, 0.0f, 1.0f);
        require(port.connected && port.buttons == bits[i] && full(i % 2 ? -port.x : port.x), "four pads are not independent");
        require(std::abs(wdc::driving::read(i).throttle - expected) < 0.001f && wdc::driving::read(i).brake == 0, "four pedals are not independent");
        for (int j = 0; j < 4; ++j) wdc::rumble::stop(j);
        wdc::rumble::set_motor(i, true); drain();
        for (int j = 0; j < 4; ++j) require((pads[j].motor != 0) == (i == j), "vibration reached another pad");
    }
    require(!Port(4).connected && !Port(-1).connected, "a fifth port exists");
    wdc::ports::seat(1, false);
    for (auto& pad : pads) pad.unplug();
    drain();
    require(!Port(1).connected && Port(0).buttons == 0, "ports stayed connected");
}

// The four motors with Enhanced rumble, and everything that must silence them.
// Names typed on the keyboard and the view round a car, in the menus. Needs a window's
// events only, so they are made here.
static void test_menu_events() {
    namespace menu = wdc::menu_modern;
    const auto key = [](SDL_Keycode code, bool repeat = false, uint16_t mod = 0) {
        SDL_Event event{};
        event.type = SDL_KEYDOWN;
        event.key.keysym.sym = code;
        event.key.keysym.mod = mod;
        event.key.repeat = repeat;
        return wdc::input::handle_menu_event(event);
    };
    const auto text = [](const char* value) {
        SDL_Event event{};
        event.type = SDL_TEXTINPUT;
        SDL_strlcpy(event.text.text, value, sizeof(event.text.text));
        return wdc::input::handle_menu_event(event);
    };
    const auto name = [] {
        std::string result;
        while (const auto press = menu::next_press()) {
            if (press->key == menu::Key::Enter) result += '/';
            else menu::type(result, *press);
        }
        return result;
    };
    require(!text("x"), "text was taken without a name to type");
    menu::take_names(true);
    key(SDLK_x, true); text("x"); key(SDLK_RETURN, true);
    require(name().empty(), "the key that opened the page typed");
    key(SDLK_t); require(text("T"), "text was not taken");
    key(SDLK_o); text("o"); key(SDLK_o, true); text("o"); key(SDLK_BACKSPACE); key(SDLK_d, false, KMOD_LCTRL); key(SDLK_RETURN);
    require(name() == "to/", "typing a name failed");
    menu::take_names(false);

    SDL_Event event{};
    event.type = SDL_MOUSEMOTION;
    event.motion.xrel = 100;
    require(!wdc::input::handle_menu_event(event), "the mouse was taken without a car");
    menu::show_car(true);
    require(!wdc::input::handle_menu_event(event), "the mouse turned the car without a button");
    event.motion.state = SDL_BUTTON_LMASK;
    require(wdc::input::handle_menu_event(event) && menu::take_wishes().yaw != 0, "a drag did not turn the car");
    event = {};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.y = 2;
    require(wdc::input::handle_menu_event(event) && menu::take_wishes().zoom == 2, "the wheel did not zoom");
    key(SDLK_v); key(SDLK_b);
    auto wish = menu::take_wishes();
    require(wish.headlights && wish.brakes, "the keys of the lights failed");

    VirtualPad pad;
    pad.plug(); drain(); SDL_Delay(5);
    pad.axis(SDL_CONTROLLER_AXIS_RIGHTX, 32767);
    pad.button(SDL_CONTROLLER_BUTTON_X, true);
    drain(); SDL_Delay(5); drain();
    wish = menu::take_wishes();
    uint16_t buttons; float x, y;
    wdc::input::read(0, &buttons, &x, &y);
    require(wish.yaw > 0 && wish.revving, "the right stick or the engine button failed");
    require((buttons & 0xF) == 0, "the right stick was a C button too");
    menu::show_car(false); drain();
    wdc::input::read(0, &buttons, &x, &y);
    require((buttons & 0xF) == 0, "the stick that turned the car became a button");
    pad.axis(SDL_CONTROLLER_AXIS_RIGHTX, 0); drain();
    pad.axis(SDL_CONTROLLER_AXIS_RIGHTX, 32767); drain();
    wdc::input::read(0, &buttons, &x, &y);
    require((buttons & 0xF) != 0, "the right stick is no C button after the menus");
    pad.button(SDL_CONTROLLER_BUTTON_X, false);
    pad.unplug(); drain();
}

static void test_enhanced_rumble() {
    auto& driving = recompui::config::get_config("driving-controls");
    auto& general = recompui::config::get_config(recompui::config::general::id);
    const auto strength = [&](double value) { general.update_option_value(recompui::config::general::options::rumble_strength, value); };
    strength(100);
    VirtualPad pad;
    pad.plug(); drain();
    namespace haptics = wdc::haptics;
    const haptics::Feedback impact{{1, 0.25f, 0, 0}, {}, true}, slip{{0, 0.5f, 0.75f, 1}, {}, true};
    haptics::publish(0, impact); drain();
    require(pad.quiet(), "Original rumble used the modern motors");
    driving.update_option_value("haptics", 1u);
    wdc::rumble::set_motor(0, true); drain();
    require(pad.low == 65535 && pad.motor == 16384 && pad.left == 0 && pad.right == 0, "an impact reached the wrong motors");
    haptics::publish(0, slip); drain();
    require(pad.low == 0 && pad.motor == 32768 && pad.left == 49151 && pad.right == 65535, "a slide reached the wrong motors");
    strength(50); drain();
    require(pad.left == 24576 && pad.right == 32768, "rumble strength does not count for the triggers");
    const auto silent = [&](const char* message) { require(pad.quiet(), message); };
    haptics::silence(0); drain(); silent("a pause left a motor running");
    haptics::publish(0, slip); drain();
    strength(0); drain(); silent("zero strength left a motor running");
    strength(100); drain();
    require(pad.right == 65535, "the motors did not come back");
    capture = true; drain(); silent("the settings left a motor running");
    capture = false; drain();
    haptics::publish(0, slip); drain();
    SDL_Event focus{};
    focus.type = SDL_WINDOWEVENT; focus.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    wdc::input::handle_event(focus); silent("losing focus left a motor running");
    haptics::publish(0, slip); drain(); silent("a motor runs without focus");
    focus.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
    wdc::input::handle_event(focus); drain();
    haptics::publish(0, slip); drain();
    require(pad.right == 65535, "the motors did not come back with focus");
    SDL_Delay(haptics::lease_ms + 30); drain(); silent("a stopped game left a motor running");
    driving.update_option_value("haptics", 0u);
    wdc::rumble::stop(0);
    pad.unplug(); drain();
}

// A wheel and a box of pedals that SDL has no gamepad layout for.
struct RawDevice {
    SDL_Joystick* joystick = nullptr;
    RawDevice(SDL_JoystickType type, int axes, int buttons, Uint16 product) {
        SDL_VirtualJoystickDesc descriptor{};
        descriptor.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        descriptor.type = Uint16(type);
        descriptor.naxes = Uint16(axes);
        descriptor.nbuttons = Uint16(buttons);
        descriptor.nhats = 1;
        descriptor.vendor_id = 0x1234;
        descriptor.product_id = product;
        const int device = SDL_JoystickAttachVirtualEx(&descriptor);
        require(device >= 0 && !SDL_IsGameController(device), "virtual wheel unavailable");
        joystick = SDL_JoystickOpen(device);
    }
    void axis(int index, int16_t value) { require(SDL_JoystickSetVirtualAxis(joystick, index, value) == 0, "axis injection failed"); }
    void button(int index, bool down) { require(SDL_JoystickSetVirtualButton(joystick, index, down) == 0, "button injection failed"); }
    void unplug() {
        const auto id = SDL_JoystickInstanceID(joystick);
        SDL_JoystickClose(joystick);
        for (int i = 0; i < SDL_NumJoysticks(); ++i)
            if (SDL_JoystickGetDeviceInstanceID(i) == id) SDL_JoystickDetachVirtual(i);
        drain();
    }
};
static void test_wheel() {
    namespace device = wdc::wheel_device;
    auto& driving = recompui::config::get_config("driving-controls");
    const wdc::haptics::Feedback racing{{}, {0.5f, 0, 0.1f}, true};
    wdc::haptics::Force sent;
    device::force_sink = [&](const wdc::haptics::Force& force) { sent = force; };
    const auto near = [](float a, float b) { return std::abs(a - b) < 0.01f; };
    // Inputs that are held when a device arrives count once they were let go.
    const auto settle = [] { drain(); drain(); };

    RawDevice wheel(SDL_JOYSTICK_TYPE_WHEEL, 3, 10, 0x0101);
    settle();
    require(Port(0).connected && wdc::driving::read(0).throttle == 0 && wdc::driving::read(0).brake == 0, "pedals that never moved are pressed");
    wheel.axis(1, 32767); wheel.axis(2, 32767); settle();
    wdc::haptics::publish(0, racing); drain();
    wheel.axis(0, 9830); // 135 of 450 degrees to the right, and 270 is full lock
    wheel.axis(1, -32768); wheel.axis(2, 0); drain();
    require(near(Port(0).x, 0.5f) && near(wdc::driving::read(0).throttle, 1) && near(wdc::driving::read(0).brake, 0.5f), "the wheel's usual layout failed");
    driving.update_option_value("wheel_rotation", 900.0); drain();
    require(near(Port(0).x, 0.3f), "rotation does not count");
    driving.update_option_value("wheel_rotation", 540.0);
    wdc::haptics::silence(0); drain();
    require(Port(0).x == 0, "the wheel moves in menus");
    wheel.button(0, true); drain();
    require(Port(0).buttons == 0x8000, "a button of the wheel failed");
    wheel.button(0, false);

    // Its motor: smoothed, with gain, and still when it must be.
    for (int i = 0; i < 40; ++i) { wdc::haptics::publish(0, racing); drain(); SDL_Delay(5); }
    require(near(sent.torque, 0.35f) && near(sent.damper, 0.07f), "the wheel's force is wrong");
    wdc::haptics::silence(0); drain();
    require(sent.torque == 0 && sent.damper == 0, "a pause left a force on the wheel");
    wdc::haptics::publish(0, racing); drain(); SDL_Delay(5); drain();
    require(sent.torque > 0, "the force did not come back");
    capture = true; drain();
    require(sent.torque == 0 && sent.damper == 0, "the settings left a force on the wheel");
    capture = false; drain();

    // Pedals of their own, learned by pressing them: one rests at the top, one at the bottom.
    RawDevice pedals(SDL_JOYSTICK_TYPE_UNKNOWN, 2, 0, 0x0102);
    wheel.axis(1, 32767); wheel.axis(2, 32767); wheel.axis(0, 0);
    pedals.axis(0, 32767); pedals.axis(1, -32768); settle();
    const auto learn = [&](int role, RawDevice& from, int axis, int16_t rest, int16_t pressed) {
        device::learn(role); drain(); drain();
        require(device::is_learning(), "learning did not start");
        from.axis(axis, int16_t(rest / 2 + pressed / 2)); drain();
        from.axis(axis, pressed); drain();
        require(!device::is_learning(), "the moved axis was not taken");
        from.axis(axis, rest); settle();
    };
    learn(device::throttle_role, pedals, 0, 32767, -32768);
    learn(device::brake_role, pedals, 1, -32768, 32767);
    device::status(); drain();
    require(device::status().bound[device::throttle_role] == "Axis 1" && device::status().bound[device::brake_role] == "Axis 2", "the page shows another layout");
    pedals.axis(0, -32768); drain();
    require(near(wdc::driving::read(0).throttle, 1) && wdc::driving::read(0).brake == 0, "the learned throttle failed");
    pedals.axis(0, 32767); pedals.axis(1, 32767); drain();
    require(wdc::driving::read(0).throttle == 0 && near(wdc::driving::read(0).brake, 1), "the learned brake failed");
    wdc::wheel::Bindings kept;
    require(wdc::wheel::load(recomp::get_config_path() / "wheel.json", kept) && kept.brake.index == 1 && !kept.brake.device.empty(), "the layout was not saved");
    pedals.unplug();
    require(wdc::driving::read(0).brake == 0, "pedals that are gone still brake");
    wheel.unplug();
    require(device::active() < 0 && sent.torque == 0, "a wheel that is gone still steers");
    device::reset_bindings(); drain();
    device::force_sink = {};
}

int main() {
    using namespace recompinput;
    using G = GameInput;
    using F = InputField;
    const auto dir = std::filesystem::temp_directory_path() /
        ("wdc-input-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(dir);
    try {
        SDL_SetMainReady();
        SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        require(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) == 0, "SDL init failed");
        recomp::register_config_path(dir);
        wdc::input::configure();
        wdc::ui::create_driving_settings();
        recompui::config::create_general_tab({.has_rumble_strength = true});
        recompui::config::create_controls_tab();
        recompui::config::finalize();
        const int kb = profiles::get_sp_keyboard_profile_index();
        const int pad = profiles::get_sp_controller_profile_index();
        require(profiles::get_input_binding(kb, G::A, 0) == F::keyboard(SDL_SCANCODE_X) &&
            profiles::get_input_binding(kb, G::X_AXIS_POS, 0) == F::keyboard(SDL_SCANCODE_RIGHT) &&
            profiles::get_input_binding(kb, G::X_AXIS_POS, 1) == F::keyboard(SDL_SCANCODE_D), "keyboard defaults changed");
        test_places();
        test_startup_mappings(dir);
        SDL_VirtualJoystickDesc descriptor{};
        descriptor.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        descriptor.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        descriptor.naxes = SDL_CONTROLLER_AXIS_MAX;
        descriptor.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
        descriptor.Rumble = rumble_callback;
        const int device = SDL_JoystickAttachVirtualEx(&descriptor);
        require(device >= 0 && SDL_IsGameController(device), "virtual gamepad unavailable");
        auto* joystick = SDL_JoystickOpen(device);
        const auto id = SDL_JoystickInstanceID(joystick);
        SDL_Event failed_open{};
        failed_open.type = SDL_CONTROLLERDEVICEADDED; failed_open.cdevice.which = -1;
        wdc::input::handle_event(failed_open); // Failed opens must not dereference an SDL handle.
        drain();
        require(get_controller_from_joystick_id(id) != nullptr, "hotplug not registered");
        uint16_t buttons{}; float x{}, y{};
        auto read = [&] { require(wdc::input::read(0, &buttons, &x, &y), "port 1 missing"); };
        auto button = [&](SDL_GameControllerButton b, bool down) {
            require(SDL_JoystickSetVirtualButton(joystick, b, down) == 0, "button injection failed");
        };
        auto axis = [&](SDL_GameControllerAxis a, int16_t value) {
            require(SDL_JoystickSetVirtualAxis(joystick, a, value) == 0, "axis injection failed");
        };
        // SDL virtual joystick trigger endpoints are signed; SDL maps these
        // to game-controller [0,32767]. Start both pedals at rest.
        axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
        axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
        drain();
        auto& rumble_config = recompui::config::get_config(recompui::config::general::id);
        auto strength = [&](double value) {
            rumble_config.update_option_value(recompui::config::general::options::rumble_strength, value);
        };
        strength(100);
        wdc::rumble::set_motor(0, true); drain();
        require(rumble_calls > 0 && rumble_low == 0 && rumble_high == 65535,
            "motor command did not reach virtual gamepad");
        strength(25); drain();
        require(rumble_high == 16383, "live rumble strength not applied");
        fail_next_stop = true;
        wdc::rumble::stop(0); drain(); drain();
        require(failed_stop_calls == 1, "transient stop failure was not exercised exactly once");
        // SDL may cache the previous amplitude after a failed stop. Change the
        // next effect's strength so this assertion observes a real driver write.
        strength(50);
        wdc::rumble::set_motor(0, true); drain();
        require(rumble_high == 32767, "transient stop failure blacklisted a working controller");
        strength(25); drain();
        strength(0); drain();
        require(rumble_high == 0 && !wdc::rumble::active(0), "zero strength did not stop rumble");
        strength(100); drain();
        require(rumble_high == 0, "unmuting replayed stale rumble");
        wdc::rumble::set_motor(0, true); drain();
        capture = true; drain();
        require(rumble_high == 0 && !wdc::rumble::active(0), "overlay did not stop rumble");
        capture = false; drain();
        require(rumble_high == 0, "closing overlay replayed stale rumble");
        wdc::rumble::set_motor(0, true); drain();
        SDL_Event focus{};
        focus.type = SDL_WINDOWEVENT; focus.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
        wdc::input::handle_event(focus); drain();
        require(rumble_high == 0 && !wdc::rumble::active(0), "focus loss left rumble running");
        focus.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
        wdc::input::handle_event(focus); drain();
        require(rumble_high == 0, "focus regain replayed stale rumble");
        wdc::rumble::set_motor(0, true); drain();
        wdc::input::stop_rumble();
        require(rumble_high == 0, "shutdown did not stop rumble");
        button(SDL_CONTROLLER_BUTTON_A, true);
        axis(SDL_CONTROLLER_AXIS_LEFTX, 16384);
        axis(SDL_CONTROLLER_AXIS_LEFTY, -32768);
        drain(); read();
        require((buttons & 0x8000) && std::abs(x - 0.473684f) < 0.001f && y == 1.0f,
            "accelerate/analog steering/deadzone/Y inversion failed");
        button(SDL_CONTROLLER_BUTTON_B, true);
        button(SDL_CONTROLLER_BUTTON_DPAD_LEFT, true);
        axis(SDL_CONTROLLER_AXIS_RIGHTX, 32767);
        drain(); read();
        require((buttons & 0xC203) == 0xC201, "brake/D-pad/C-right mapping failed");
        capture = true;
        read(); require(buttons == 0 && x == 0 && y == 0, "pending overlay leaked input before sampling");
        drain();
        capture = false;
        drain(); read(); require(buttons == 0 && x == 0 && y == 0, "menu close leaked held gameplay input");
        button(SDL_CONTROLLER_BUTTON_A, false); button(SDL_CONTROLLER_BUTTON_B, false);
        button(SDL_CONTROLLER_BUTTON_DPAD_LEFT, false);
        axis(SDL_CONTROLLER_AXIS_LEFTX, 0); axis(SDL_CONTROLLER_AXIS_LEFTY, 0); axis(SDL_CONTROLLER_AXIS_RIGHTX, 0);
        drain();
        button(SDL_CONTROLLER_BUTTON_A, true);
        drain(); read(); require(buttons == 0x8000, "input did not resume after release");
        require(wdc::input::read(1, &buttons, &x, &y) && buttons == 0 && x == 0 && y == 0,
            "the keyboard's port received player 1 input");
        require(!wdc::input::read(2, &buttons, &x, &y) && buttons == 0, "unconnected port received player 1 input");
        require(!wdc::input::read(-1, &buttons, &x, &y), "invalid port accepted");

        // Opposing bindings can cancel in the final stick value while their
        // physical input is still held. They must not re-arm gameplay.
        button(SDL_CONTROLLER_BUTTON_A, false);
        profiles::set_input_binding(pad, G::X_AXIS_NEG, 0, F::controller_analog(SDL_CONTROLLER_AXIS_LEFTX));
        axis(SDL_CONTROLLER_AXIS_LEFTX, 16384);
        capture = true; drain(); capture = false; drain();
        profiles::reset_input_binding(pad, InputDevice::Controller, G::X_AXIS_NEG);
        drain(); read(); require(x == 0.0f, "cancelled stick bindings bypassed release gate");
        axis(SDL_CONTROLLER_AXIS_LEFTX, 0); drain();
        axis(SDL_CONTROLLER_AXIS_LEFTX, 16384); drain(); read();
        require(x > 0.4f, "stick did not resume after physical release");
        axis(SDL_CONTROLLER_AXIS_LEFTX, 0); drain();

        // Binding uses the same event entry point as gameplay, including
        // cancelling with the controller's own Toggle Menu binding.
        binding::start_scanning(0, G::A, 0, InputDevice::Controller);
        SDL_Event event{};
        event.type = SDL_CONTROLLERBUTTONDOWN; event.cbutton.which = id;
        event.cbutton.button = SDL_CONTROLLER_BUTTON_BACK;
        wdc::input::handle_event(event);
        require(!binding::is_binding() && profiles::get_input_binding(pad, G::A, 0) == F::controller_digital(SDL_CONTROLLER_BUTTON_A),
            "controller binding cancellation used the wrong profile");
        binding::stop_skipping_events();
        binding::start_scanning(0, G::A, 0, InputDevice::Controller);
        event.cbutton.button = SDL_CONTROLLER_BUTTON_X;
        wdc::input::handle_event(event);
        require(!binding::is_binding() && profiles::get_input_binding(pad, G::A, 0) == F::controller_digital(SDL_CONTROLLER_BUTTON_X),
            "native remapping failed");
        button(SDL_CONTROLLER_BUTTON_X, true);
        drain(); read(); require(buttons & 0x8000, "remapped gamepad did not reach guest");
        binding::start_scanning(0, G::B, 1, InputDevice::Keyboard);
        event = {}; event.type = SDL_KEYDOWN;
        event.key.keysym.scancode = SDL_SCANCODE_C; event.key.keysym.sym = SDLK_c;
        wdc::input::handle_event(event);
        require(!binding::is_binding() && profiles::get_input_binding(kb, G::B, 1) == F::keyboard(SDL_SCANCODE_C),
            "native keyboard remapping failed");
        const auto path = dir / "controls.json";
        require(profiles::save_controls_config(path), "controls save failed");
        profiles::reset_profile_bindings(pad, InputDevice::Controller);
        require(profiles::load_controls_config(path) &&
            profiles::get_input_binding(profiles::get_sp_controller_profile_index(), G::A, 0) == F::controller_digital(SDL_CONTROLLER_BUTTON_X) &&
            profiles::get_input_binding(profiles::get_sp_keyboard_profile_index(), G::B, 1) == F::keyboard(SDL_SCANCODE_C),
            "controls did not survive reload");
        auto& general = recompui::config::get_config("general");
        general.update_option_value("joystick_deadzone", 100.0);
        apply_joystick_deadzone(-1.0f, 1.0f, &x, &y);
        require(std::isfinite(x) && std::isfinite(y) && x == 0.0f && y == 0.0f,
            "100 percent native deadzone divided by zero");
        axis(SDL_CONTROLLER_AXIS_LEFTX, -32768);
        axis(SDL_CONTROLLER_AXIS_LEFTY, -32768);
        drain(); read(); require(std::isfinite(x) && std::isfinite(y) && x == 0.0f && y == 0.0f,
            "100 percent deadzone produced invalid axes");

        // Pedals are opt-in and independent of the steering deadzone. Remove
        // trigger N64 bindings to exercise sub-digital-threshold release gating.
        profiles::set_input_binding(profiles::get_sp_controller_profile_index(), G::Z, 0, {});
        profiles::set_input_binding(profiles::get_sp_controller_profile_index(), G::R, 0, {});
        axis(SDL_CONTROLLER_AXIS_LEFTX, 0); axis(SDL_CONTROLLER_AXIS_LEFTY, 0);
        button(SDL_CONTROLLER_BUTTON_X, false);
        auto& driving = recompui::config::get_config("driving-controls");
        axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 0); drain();
        require(wdc::driving::read(0).throttle == 0, "digital default enabled analog throttle");
        driving.update_option_value("throttle_mode", 1u);
        driving.update_option_value("brake_mode", 1u);
        drain(); read();
        require(std::abs(wdc::driving::read(0).throttle - 0.473684f) < 0.001f && buttons == 0,
            "half throttle or menu isolation failed");
        axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, 32767); drain();
        require(wdc::driving::read(0).brake > 0.999f, "full analog brake failed");
        capture = true;
        require(wdc::driving::read(0).throttle == 0 && wdc::driving::read(0).brake == 0,
            "pending overlay leaked pedals before sampling");
        drain(); capture = false; drain();
        require(wdc::driving::read(0).throttle == 0 && wdc::driving::read(0).brake == 0,
            "held pedals bypassed overlay release gate");
        axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768); drain();
        require(wdc::driving::read(0).throttle == 0, "releasing brake rearmed held throttle");
        axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768); drain();
        axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32000); drain();
        require(wdc::driving::read(0).throttle == 0, "pedal deadzone failed");
        axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 0); drain();
        require(wdc::driving::read(0).throttle > 0.47f, "pedals did not resume after release");
        driving.update_option_value("throttle_saturation", 0.5); drain();
        require(wdc::driving::read(0).throttle > 0.999f, "pedal saturation failed");
        driving.update_option_value("throttle_axis", 2u);
        driving.update_option_value("throttle_negative", true);
        axis(SDL_CONTROLLER_AXIS_LEFTY, -16384); drain();
        require(wdc::driving::read(0).throttle == 1, "negative stick half-axis failed");
        axis(SDL_CONTROLLER_AXIS_LEFTY, 16384); drain();
        require(wdc::driving::read(0).throttle == 0, "opposite stick half activated pedal");
        driving.update_option_value("throttle_deadzone", 0.95);
        driving.update_option_value("throttle_saturation", 0.05);
        axis(SDL_CONTROLLER_AXIS_LEFTY, -32768); drain();
        require(wdc::driving::read(0).throttle == 1, "reversed pedal range divided by zero");
        driving.update_option_value("throttle_axis", 0u); drain();
        require(wdc::driving::read(0).throttle == 0, "None axis activated pedal");
        driving.update_option_value("throttle_axis", 6u);
        driving.update_option_value("throttle_negative", false);
        driving.update_option_value("throttle_deadzone", 0.05);
        driving.update_option_value("throttle_saturation", 1.0);
        axis(SDL_CONTROLLER_AXIS_LEFTY, 0);
        axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT, 32767); drain();
        require(wdc::driving::read(0).throttle > 0 && wdc::driving::read(0).brake > 0,
            "simultaneous pedals failed");
        require(wdc::driving::read(1).throttle == 0 && wdc::driving::read(-1).brake == 0,
            "unconnected port received pedals");
        wdc::rumble::set_motor(0, true); drain();
        require(rumble_high != 0, "rumble did not resume before detach");
        SDL_JoystickClose(joystick);
        require(SDL_JoystickDetachVirtual(device) == 0, "virtual detach failed");
        drain(); read();
        require(get_controller_from_joystick_id(id) == nullptr && buttons == 0 && x == 0 && y == 0,
            "unplug left stale gamepad input");
        require(wdc::driving::read(0).throttle == 0 && wdc::driving::read(0).brake == 0,
            "unplug left stale pedal input");
        require(!wdc::rumble::active(0), "unplug left stale rumble request");
        wdc::rumble::set_motor(0, true);
        descriptor.Rumble = failed_rumble_callback;
        const int unsupported = SDL_JoystickAttachVirtualEx(&descriptor);
        require(unsupported >= 0, "second virtual gamepad unavailable");
        drain();
        require(!wdc::rumble::active(0), "new controller inherited pending rumble");
        wdc::rumble::set_motor(0, true); drain();
        const int failures_before = failed_rumble_calls;
        drain();
        require(failed_rumble_calls == failures_before,
            "unsupported controller was retried after its initial failure");
        require(failed_rumble_calls == 1, "unsupported controller was never probed");
        require(SDL_JoystickDetachVirtual(unsupported) == 0, "second virtual detach failed");
        drain();
        profiles::reset_profile_bindings(profiles::get_sp_controller_profile_index(), InputDevice::Controller);
        profiles::set_input_binding(profiles::get_sp_controller_profile_index(), G::Z, 0, {});
        profiles::set_input_binding(profiles::get_sp_controller_profile_index(), G::R, 0, {});
        test_menu_events();
        test_ports();
        test_enhanced_rumble();
        test_wheel();
        wdc::wheel_device::close();
        SDL_Quit();
        std::filesystem::remove_all(dir);
        std::cout << "native gamepad input tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << " (SDL: " << SDL_GetError() << ")\n";
        SDL_Quit();
        std::filesystem::remove_all(dir);
        return 1;
    }
}
