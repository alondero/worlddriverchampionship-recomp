#pragma once
#include <algorithm>
#include <cstdint>

// What the player chose to hear: the four volumes and who mixes the sound.
namespace wdc::audio {
enum class Engine { Original, Modern }; // BOSS at 22000 Hz, or src/audio_mixer_modern.h at 48000 Hz
enum class Bus { Music, Engine, Effects };
inline constexpr int buses = 3;

struct Choices {
    Engine engine = Engine::Original;
    int master = 100, music = 100, engines = 100, effects = 100; // percent
    bool operator==(const Choices&) const = default;
};
inline Choices normalize(Choices c) {
    if (c.engine < Engine::Original || c.engine > Engine::Modern) c.engine = Engine::Original;
    for (int* share : {&c.master, &c.music, &c.engines, &c.effects}) *share = std::clamp(*share, 0, 100);
    return c;
}
inline float gain(int percent) { return float(percent) * 0.01f; }

// SDL thread: publishes the choices. Any thread reads them.
void configure(Choices choices);
Choices chosen();

// Sounds of the effects bank (docs/reference/audio.md) that belong to an engine:
// each car's two, its gear changes and its echo.
inline bool engine_sound(int number) { return number >= 0x4D && number <= 0x72; }
// For the ROM's own mixer: a voice volume on its bus. Unchanged at 100 percent.
int16_t scaled(int16_t volume, Bus bus);
}
