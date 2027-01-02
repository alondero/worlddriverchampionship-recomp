#pragma once
#include "graphics_config.h"
#include <SDL.h>

namespace wdc::ui {
#ifdef WDC_ENABLE_FRONTEND
// Install before RT64 setup; window and pump/handle_event belong to SDL's main
// thread. Contexts and staged options belong to RT64's presentation callback.
void install();
void set_window(SDL_Window* window);
void toggle_settings();
void open_saves();                          // the settings at the Saves tab
void open_online();                         // the settings at the Online tab
void close_settings();                      // any thread, like the two above
bool captures_input();
bool handle_event(const SDL_Event& event);
void pump();
void shutdown();
void request_settings(graphics::Settings settings, bool reset_window_mode = false);
// The settings with every request so far, applied or not. A change of one
// setting starts from these, so that several in one picture all count.
graphics::Settings requested_settings();
#else
inline void install() {}
inline void set_window(SDL_Window*) {}
inline void toggle_settings() {}
inline bool captures_input() { return false; }
inline bool handle_event(const SDL_Event&) { return false; }
inline void pump() {}
inline void shutdown() {}
#endif
}
