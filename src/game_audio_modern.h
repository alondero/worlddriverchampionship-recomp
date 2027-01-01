#pragma once

// Plays what the game asks for on the port's own mixer (src/audio_mixer_modern.h)
// instead of BOSS. The ROM's voices still run, so turning it off goes on at once.
namespace wdc::audio::modern {
void install();                         // before the game starts
// SDL thread, before each pump(). Takes up the player's choice of the mixer, and
// plays on from the last known state when the game is late, such as while it
// loads, instead of falling silent.
void update();
}
