#pragma once
#include "mod_manager.h"
#include "settings_page.h"
#include <string>

// The Mods tab: what src/mod_manager.h found, its switches and its order.
// Presentation thread.
namespace wdc::ui {
// What a mod has in it, such as "2 cars, 1 setup". Empty for nothing.
std::string describe_contents(const mods::Mod& mod);
// What the player has to know about it, a line for each: why it is not used, and
// what is used differently.
std::string describe_state(const mods::Mod& mod);
// A mod's cameras and race display become the player's own settings.
void use_view(const mods::Mod& mod);
PageLayout mods_page();
void close_mods();
}
