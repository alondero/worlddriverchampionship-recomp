#pragma once
#include <SDL.h>

// Keys, mouse and gamepads for photo mode (src/photo_mode.h) and the replay
// director (src/replay_director.h). SDL main thread.
namespace wdc::ui {
// Before anything else sees an event, while no settings are open. Whether it is used up.
bool handle_camera_event(const SDL_Event& event);
// Once for each sample of the inputs: what is held. `blocked` by settings or a lost focus.
void sample_camera(SDL_GameController* const* pads, int count, bool blocked);
// Whether the director or the pause uses this key or gamepad button for itself now.
bool camera_takes(SDL_Scancode key);
bool camera_takes(SDL_GameControllerButton button);
}
