#pragma once
#include "mod_manager.h"

// Gives the textures and sounds of the mods in use to src/texture_packs.h and
// src/audio_packs.h. The packs that the player chose there win over them.
namespace wdc::mods {
void connect_packs();                       // once, after both were opened
// What is wrong with the textures and sounds of a mod. Any thread.
std::vector<std::string> pack_problems(const Mod& mod);
}
