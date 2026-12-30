#pragma once
#include <string>
#include <type_traits>
#include "RmlUi/Core/Types.h"
#include "RmlUi/Core/Mesh.h"
#include "RmlUi/Core/RenderManager.h"

namespace wdc::ui {
struct Color {
    float r = 1, g = 1, b = 1, a = 1; // straight alpha, 0 to 1
    Color faded(float by) const { return {r, g, b, a * by}; }
};
constexpr Color rgb(uint32_t hex, float alpha = 1) {
    return {float(hex >> 16 & 255) / 255, float(hex >> 8 & 255) / 255, float(hex & 255) / 255, alpha};
}
Color mix(Color a, Color b, float share);
enum class Align { Left, Center, Right };

// Draws shapes and text for one picture, at the output's own resolution, in the
// units of a 1080-line screen. Edges are smoothed by the presentation's
// multisampling. Later calls cover earlier ones.
// Presentation thread, inside an element's OnRender.
class Canvas {
public:
    Canvas(Rml::RenderManager& manager, float pixels_per_unit) : manager_(manager), scale_(pixels_per_unit) {}
    ~Canvas() { flush(); }
    void fade(float opacity) { opacity_ = opacity; } // of everything after it

    void quad(const float (&corners)[8], const Color (&colors)[4]); // x, y in order around it
    void rectangle(float x, float y, float width, float height, Color color, float radius = 0);
    void rectangle(float x, float y, float width, float height, Color top, Color bottom, float radius);
    void disc(float x, float y, float radius, Color middle, Color rim);
    void disc(float x, float y, float radius, Color color) { disc(x, y, radius, color, color); }
    // Between two radii; angles in radians, clockwise from the right.
    void arc(float x, float y, float inner, float outer, float from, float to, Color start, Color end);
    void line(float x0, float y0, float x1, float y1, float width, Color color);
    // A joined line of `count` points, x and y in turn.
    void path(const float* points, std::size_t count, bool closed, float width, Color color);
    // `y` is the baseline. Digits have one width, so that numbers do not dance.
    void text(const std::string& text, float x, float y, float size, Color color, Align align = Align::Left, bool bold = true);
    float text_width(const std::string& text, float size, bool bold = true) const;

private:
    int vertex(float x, float y, Color color);
    void triangle(int a, int b, int c);
    void flush();
    Rml::RenderManager& manager_;
    Rml::Mesh mesh_;
    float scale_, opacity_ = 1;
};
}
