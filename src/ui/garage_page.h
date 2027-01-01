#pragma once
#include "settings_page.h"

// The Garage tab: a setup for each car (src/game_tuning.h). Presentation thread.
namespace wdc::ui {
void create_garage_settings();
PageLayout garage_page();
void close_garage();  // writes what changed
void reset_garage();  // the car and track shown go back to the car's own setup
}
