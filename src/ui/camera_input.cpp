#include "camera_input.h"
#include "photo_mode.h"
#include "race_telemetry.h"
#include "replay_bar.h"
#include "replay_director.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace wdc::ui {
namespace {
bool dragging_line = false;

bool paused() {
    const auto race = telemetry::latest();
    return race.racing && race.held;
}
bool directs() { return director::status().available && !photo::active(); }
// A place of the window in the units of a 1080-line screen.
struct Place { float width, x, y; };
Place place_of(Uint32 window, int x, int y) {
    int width = 0, height = 0;
    SDL_GetWindowSize(SDL_GetWindowFromID(window), &width, &height);
    const float scale = 1080.0f / float(std::max(height, 1));
    return {float(width) * scale, float(x) * scale, float(y) * scale};
}
bool photo_event(const SDL_Event& event) {
    switch (event.type) {
    case SDL_MOUSEMOTION: {
        if (!(event.motion.state & (SDL_BUTTON_LMASK | SDL_BUTTON_RMASK))) return true;
        int width = 0;
        SDL_GetWindowSize(SDL_GetWindowFromID(event.motion.windowID), &width, nullptr);
        const float turn = 3.2f / float(std::max(width, 320));
        // As if the picture itself were pulled along.
        photo::turn(float(event.motion.xrel) * turn, float(event.motion.yrel) * turn);
        return true;
    }
    case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: return true;
    case SDL_MOUSEWHEEL: photo::zoom(float(event.wheel.y)); return true;
    case SDL_KEYDOWN: {
        const auto key = event.key.keysym.sym;
        if (key == SDLK_LEFT) photo::change_control(-1);
        else if (key == SDLK_RIGHT) photo::change_control(1);
        else if (event.key.repeat) return true;
        else switch (key) {
        case SDLK_ESCAPE: photo::leave(); break;
        case SDLK_RETURN: case SDLK_KP_ENTER: photo::export_picture(); break;
        case SDLK_TAB: photo::next_mode(); break;
        case SDLK_c: photo::next_car(1); break;
        case SDLK_h: photo::toggle_hud(); break;
        case SDLK_p: photo::toggle_panel(); break;
        case SDLK_UP: photo::select_control(-1); break;
        case SDLK_DOWN: photo::select_control(1); break;
        default: return !(key >= SDLK_F1 && key <= SDLK_F12);
        }
        return true;
    }
    case SDL_CONTROLLERBUTTONDOWN:
        switch (event.cbutton.button) {
        case SDL_CONTROLLER_BUTTON_A: photo::export_picture(); break;
        case SDL_CONTROLLER_BUTTON_B: photo::leave(); break;
        case SDL_CONTROLLER_BUTTON_X: photo::next_car(1); break;
        case SDL_CONTROLLER_BUTTON_Y: photo::next_mode(); break;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: photo::toggle_hud(); break;
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: photo::toggle_panel(); break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: photo::select_control(-1); break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: photo::select_control(1); break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: photo::change_control(-1); break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: photo::change_control(1); break;
        default: return false;
        }
        return true;
    }
    return false;
}
bool director_event(const SDL_Event& event) {
    using director::Wish;
    switch (event.type) {
    case SDL_MOUSEMOTION: {
        show_bar();
        if (!dragging_line) return false;
        const auto at = place_of(event.motion.windowID, event.motion.x, event.motion.y);
        const auto line = bar_parts(at.width, 1080).front();
        press({line, std::clamp((at.x - line.x) / line.width, 0.0f, 1.0f)});
        return true;
    }
    case SDL_MOUSEBUTTONDOWN: {
        if (event.button.button != SDL_BUTTON_LEFT) return false;
        const auto at = place_of(event.button.windowID, event.button.x, event.button.y);
        const auto hit = bar_hit(at.width, 1080, at.x, at.y);
        show_bar();
        if (!hit) return false;
        dragging_line = hit->part.kind == BarPart::Timeline;
        press(*hit);
        return true;
    }
    case SDL_MOUSEBUTTONUP: return std::exchange(dragging_line, false);
    case SDL_MOUSEWHEEL: director::ask(event.wheel.y > 0 ? Wish::Faster : Wish::Slower); return true;
    case SDL_KEYDOWN:
        if (event.key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) return false;
        switch (event.key.keysym.scancode) {
        case SDL_SCANCODE_COMMA: director::ask(Wish::StepBack); return true;
        case SDL_SCANCODE_PERIOD: director::ask(Wish::StepOn); return true;
        case SDL_SCANCODE_PAGEUP: director::skip(-skip_samples); return true;
        case SDL_SCANCODE_PAGEDOWN: director::skip(skip_samples); return true;
        default: break;
        }
        if (event.key.repeat) return false;
        switch (event.key.keysym.scancode) {
        case SDL_SCANCODE_SPACE: director::ask(Wish::PlayOrPause); return true;
        case SDL_SCANCODE_LEFTBRACKET: director::ask(Wish::Slower); return true;
        case SDL_SCANCODE_RIGHTBRACKET: director::ask(Wish::Faster); return true;
        case SDL_SCANCODE_HOME: director::seek(0); return true;
        case SDL_SCANCODE_C: director::ask(Wish::NextCar); return true;
        default: return false;
        }
    case SDL_CONTROLLERBUTTONDOWN:
        switch (event.cbutton.button) {
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: director::skip(-skip_samples); return true;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: director::skip(skip_samples); return true;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: director::ask(Wish::NextCar); return true;
        default: return false;
        }
    }
    return false;
}
}

bool handle_camera_event(const SDL_Event& event) {
    const bool key = event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_p;
    if (key && (event.key.keysym.mod & KMOD_CTRL)) {
        photo::toggle();
        return true;
    }
    if (photo::active()) return photo_event(event);
    const bool open = key || (event.type == SDL_CONTROLLERBUTTONDOWN && event.cbutton.button == SDL_CONTROLLER_BUTTON_Y);
    if (open && (paused() || directs())) {
        photo::toggle();
        return true;
    }
    return directs() && director_event(event);
}

bool camera_takes(SDL_Scancode key) { return (key == SDL_SCANCODE_SPACE || key == SDL_SCANCODE_C || key == SDL_SCANCODE_P) && directs(); }
bool camera_takes(SDL_GameControllerButton button) {
    if (button == SDL_CONTROLLER_BUTTON_Y) return paused() || directs();
    return (button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER || button == SDL_CONTROLLER_BUTTON_LEFTSTICK) && directs();
}

void sample_camera(SDL_GameController* const* pads, int count, bool blocked) {
    static uint64_t last = 0;
    const uint64_t now = SDL_GetPerformanceCounter();
    const float seconds = std::min(float(double(now - last) / double(SDL_GetPerformanceFrequency())), 0.05f);
    last = now;
    if (!photo::active()) return;
    photo::Motion m;
    if (blocked) return photo::move(m);
    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    const auto both = [&](SDL_Scancode more, SDL_Scancode less) { return float(keys[more]) - float(keys[less]); };
    m.right = both(SDL_SCANCODE_D, SDL_SCANCODE_A);
    m.ahead = both(SDL_SCANCODE_W, SDL_SCANCODE_S);
    m.rise = both(SDL_SCANCODE_R, SDL_SCANCODE_F);
    m.roll = both(SDL_SCANCODE_E, SDL_SCANCODE_Q);
    m.fast = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
    // Past a dead zone, and finer near it.
    const auto stick = [](SDL_GameController* pad, SDL_GameControllerAxis x, SDL_GameControllerAxis y, float& right, float& down) {
        constexpr float dead = 0.18f;
        right = SDL_GameControllerGetAxis(pad, x) / 32768.0f;
        down = SDL_GameControllerGetAxis(pad, y) / 32768.0f;
        const float pushed = std::min(std::hypot(right, down), 1.0f);
        const float part = pushed > dead ? (pushed - dead) / (1 - dead) : 0, share = pushed > dead ? part * part / pushed : 0;
        right *= share;
        down *= share;
    };
    for (int i = 0; i < count; ++i) {
        float x, y;
        stick(pads[i], SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY, x, y);
        m.right += x;
        m.ahead -= y;
        stick(pads[i], SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY, x, y);
        m.yaw -= x * 2.4f * seconds;
        m.pitch -= y * 1.6f * seconds;
        m.widen += (SDL_GameControllerGetAxis(pads[i], SDL_CONTROLLER_AXIS_TRIGGERLEFT) - SDL_GameControllerGetAxis(pads[i], SDL_CONTROLLER_AXIS_TRIGGERRIGHT)) / 32768.0f;
        m.roll += float(SDL_GameControllerGetButton(pads[i], SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) - float(SDL_GameControllerGetButton(pads[i], SDL_CONTROLLER_BUTTON_LEFTSHOULDER));
    }
    photo::move(m);
}
}
