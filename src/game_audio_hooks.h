#pragma once
#include <cstdint>

// Where the recovered sound code tells the port's own mixer what the game does.
// src/game_audio_modern.cpp sets them before the game starts; they stay null in
// tests of the recovered code. All run on the game thread and write no guest memory.
namespace wdc::audio::hooks {
// The voices are up to date and play on for this many samples at 22000 Hz.
inline void (*step)(uint8_t* rdram, int32_t samples) = nullptr;
// A mixer voice's volume before it enters the ROM's own mix.
inline int16_t (*volume)(uint8_t* rdram, int32_t voice, int16_t value) = nullptr;
// The requests of a picture are sorted; then, once a sample, the voices follow them.
inline void (*requests_ready)(uint8_t* rdram) = nullptr;
inline void (*positions_ready)(uint8_t* rdram) = nullptr;
inline void (*stopped)(uint8_t* rdram) = nullptr; // all sound, or the race's before it starts
inline void (*song_requested)(uint8_t* rdram) = nullptr;
inline void (*song_started)(uint8_t* rdram) = nullptr;

template <typename... Arguments>
void call(void (*hook)(Arguments...), Arguments... arguments) { if (hook) hook(arguments...); }
}
