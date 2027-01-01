#pragma once
#include <string>

// The game's side of src/game_menu_modern.h and src/race_hub.h.
namespace wdc::menu_modern {
void install();                         // before the game starts
std::string describe_showroom();        // game thread: what the camera, lamps and engine do now
}
