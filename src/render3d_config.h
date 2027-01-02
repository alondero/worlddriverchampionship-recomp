#pragma once

// The player's choices for the modern renderer of src/render3d.h.
namespace wdc::render3d {
enum class Shadows { Off, Low, Medium, High };
struct Choices {
    int samples = 4;      // for each pixel, against jagged edges: 1, 2, 4, 8
    Shadows shadows = Shadows::High;
    bool occlusion = true;   // soft shade in corners and under things
    bool reflections = true; // of the surroundings, in cars and wet roads
    bool operator==(const Choices&) const = default;
};
}
