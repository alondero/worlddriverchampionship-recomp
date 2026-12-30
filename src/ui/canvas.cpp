#include "canvas.h"
#include "RmlUi/Core/Core.h"
#include "RmlUi/Core/FontEngineInterface.h"
#include "RmlUi/Core/Geometry.h"
#include "RmlUi/Core/TextShapingContext.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace wdc::ui {
namespace {
constexpr float pi = 3.14159265f;
Rml::ColourbPremultiplied stored(Color c, float opacity) {
    const float alpha = std::clamp(c.a * opacity, 0.0f, 1.0f);
    const auto byte = [](float value) { return Rml::byte(std::clamp(value, 0.0f, 1.0f) * 255.0f + 0.5f); };
    return {byte(c.r * alpha), byte(c.g * alpha), byte(c.b * alpha), byte(alpha)};
}
Rml::FontFaceHandle face(float pixels, bool bold) {
    return Rml::GetFontEngineInterface()->GetFontFaceHandle("latolatin", Rml::Style::FontStyle::Normal,
        bold ? Rml::Style::FontWeight::Bold : Rml::Style::FontWeight::Normal, std::max(int(std::lround(pixels)), 6));
}
const Rml::TextShapingContext& shaping() {
    static const Rml::String language;
    static const Rml::TextShapingContext context{language};
    return context;
}
int width_of(Rml::FontFaceHandle handle, Rml::StringView text) {
    return Rml::GetFontEngineInterface()->GetStringWidth(handle, text, shaping());
}
bool is_digit(char c) { return c >= '0' && c <= '9'; }
int digit_width(Rml::FontFaceHandle handle) {
    int widest = 0;
    for (char c = '0'; c <= '9'; ++c) widest = std::max(widest, width_of(handle, Rml::StringView(&c, &c + 1)));
    return widest;
}
// Calls run(first, last, x, width) for every digit and every stretch between them.
template <typename Run>
float lay_out(Rml::FontFaceHandle handle, const std::string& text, Run run) {
    const int digit = digit_width(handle);
    float x = 0;
    for (std::size_t at = 0; at < text.size();) {
        std::size_t end = at + 1;
        if (!is_digit(text[at])) while (end < text.size() && !is_digit(text[end])) ++end;
        const float own = float(width_of(handle, Rml::StringView(text.data() + at, text.data() + end)));
        const float cell = is_digit(text[at]) ? float(digit) : own;
        run(at, end, x + (cell - own) * 0.5f);
        x += cell;
        at = end;
    }
    return x;
}
}

Color mix(Color a, Color b, float share) {
    share = std::clamp(share, 0.0f, 1.0f);
    return {a.r + (b.r - a.r) * share, a.g + (b.g - a.g) * share, a.b + (b.b - a.b) * share, a.a + (b.a - a.a) * share};
}

int Canvas::vertex(float x, float y, Color color) {
    mesh_.vertices.push_back({{x * scale_, y * scale_}, stored(color, opacity_), {0, 0}});
    return int(mesh_.vertices.size()) - 1;
}
void Canvas::triangle(int a, int b, int c) {
    mesh_.indices.push_back(a);
    mesh_.indices.push_back(b);
    mesh_.indices.push_back(c);
}
void Canvas::flush() {
    if (!mesh_) return;
    manager_.MakeGeometry(std::move(mesh_)).Render({0, 0});
    mesh_ = {};
}

void Canvas::quad(const float (&corners)[8], const Color (&colors)[4]) {
    int at[4];
    for (int i = 0; i < 4; ++i) at[i] = vertex(corners[i * 2], corners[i * 2 + 1], colors[i]);
    triangle(at[0], at[1], at[2]);
    triangle(at[0], at[2], at[3]);
}
void Canvas::rectangle(float x, float y, float width, float height, Color color, float radius) {
    rectangle(x, y, width, height, color, color, radius);
}
void Canvas::rectangle(float x, float y, float width, float height, Color top, Color bottom, float radius) {
    if (!(width > 0) || !(height > 0)) return;
    radius = std::clamp(radius, 0.0f, std::min(width, height) * 0.5f);
    const auto shade = [&](float at) { return mix(top, bottom, (at - y) / height); };
    if (radius < 0.5f) {
        const float corners[] = {x, y, x + width, y, x + width, y + height, x, y + height};
        const Color colors[] = {top, top, bottom, bottom};
        return quad(corners, colors);
    }
    const int steps = std::clamp(int(radius * scale_ / 2) + 3, 4, 16);
    const int middle = vertex(x + width * 0.5f, y + height * 0.5f, shade(y + height * 0.5f));
    int first = -1, before = -1;
    const float centers[4][3] = {{x + width - radius, y + height - radius, 0}, {x + radius, y + height - radius, pi / 2},
        {x + radius, y + radius, pi}, {x + width - radius, y + radius, pi * 1.5f}};
    for (const auto& center : centers) {
        for (int i = 0; i <= steps; ++i) {
            const float angle = center[2] + pi / 2 * float(i) / float(steps);
            const float py = center[1] + std::sin(angle) * radius;
            const int at = vertex(center[0] + std::cos(angle) * radius, py, shade(py));
            if (before >= 0) triangle(middle, before, at);
            if (first < 0) first = at;
            before = at;
        }
    }
    triangle(middle, before, first);
}
void Canvas::disc(float x, float y, float radius, Color middle, Color rim) {
    const int steps = std::clamp(int(radius * scale_ * 0.7f) + 8, 12, 96), center = vertex(x, y, middle);
    int before = vertex(x + radius, y, rim);
    for (int i = 1; i <= steps; ++i) {
        const float angle = 2 * pi * float(i) / float(steps);
        const int at = vertex(x + std::cos(angle) * radius, y + std::sin(angle) * radius, rim);
        triangle(center, before, at);
        before = at;
    }
}
void Canvas::arc(float x, float y, float inner, float outer, float from, float to, Color start, Color end) {
    if (!(to > from)) return;
    const int steps = std::max(int((to - from) * outer * scale_ / 4), 2);
    int before[2]{};
    for (int i = 0; i <= steps; ++i) {
        const float share = float(i) / float(steps), angle = from + (to - from) * share, c = std::cos(angle), s = std::sin(angle);
        const Color color = mix(start, end, share);
        const int at[2]{vertex(x + c * inner, y + s * inner, color), vertex(x + c * outer, y + s * outer, color)};
        if (i > 0) {
            triangle(before[0], before[1], at[1]);
            triangle(before[0], at[1], at[0]);
        }
        before[0] = at[0];
        before[1] = at[1];
    }
}
void Canvas::line(float x0, float y0, float x1, float y1, float width, Color color) {
    const float points[] = {x0, y0, x1, y1};
    path(points, 2, false, width, color);
}
void Canvas::path(const float* points, std::size_t count, bool closed, float width, Color color) {
    if (count < 2) return;
    const auto at = [&](std::size_t i) { return Rml::Vector2f(points[i % count * 2], points[i % count * 2 + 1]); };
    const auto direction = [&](std::size_t from) {
        const Rml::Vector2f d = at(from + 1) - at(from);
        const float length = std::hypot(d.x, d.y);
        return length > 1e-4f ? Rml::Vector2f(d.x / length, d.y / length) : Rml::Vector2f(1, 0);
    };
    int first[2]{}, before[2]{};
    for (std::size_t i = 0; i < count; ++i) {
        const bool has_in = closed || i > 0, has_out = closed || i + 1 < count;
        const Rml::Vector2f in = has_in ? direction((i + count - 1) % count) : direction(i), out = has_out ? direction(i) : in;
        Rml::Vector2f normal(-(in.y + out.y), in.x + out.x);
        const float length = std::hypot(normal.x, normal.y);
        normal = length > 1e-3f ? Rml::Vector2f(normal.x / length, normal.y / length) : Rml::Vector2f(-out.y, out.x);
        // Wider where it bends, but no spike in a hairpin.
        const float reach = width * 0.5f / std::max(-out.y * normal.x + out.x * normal.y, 0.6f);
        const auto here = at(i);
        const int now[2]{vertex(here.x + normal.x * reach, here.y + normal.y * reach, color),
            vertex(here.x - normal.x * reach, here.y - normal.y * reach, color)};
        if (i > 0) {
            triangle(before[0], before[1], now[1]);
            triangle(before[0], now[1], now[0]);
        } else {
            first[0] = now[0];
            first[1] = now[1];
        }
        before[0] = now[0];
        before[1] = now[1];
    }
    if (!closed) return;
    triangle(before[0], before[1], first[1]);
    triangle(before[0], first[1], first[0]);
}

float Canvas::text_width(const std::string& text, float size, bool bold) const {
    const auto handle = face(size * scale_, bold);
    return handle ? lay_out(handle, text, [](std::size_t, std::size_t, float) {}) / scale_ : 0;
}
void Canvas::text(const std::string& text, float x, float y, float size, Color color, Align align, bool bold) {
    if (text.empty()) return;
    flush();
    const auto handle = face(size * scale_, bold);
    if (!handle) return;
    const float width = lay_out(handle, text, [](std::size_t, std::size_t, float) {});
    float left = x * scale_;
    if (align == Align::Center) left -= width * 0.5f;
    if (align == Align::Right) left -= width;
    const auto ink = stored(color, opacity_);
    lay_out(handle, text, [&](std::size_t from, std::size_t to, float at) {
        Rml::TexturedMeshList meshes;
        const Rml::Vector2f place(std::round(left + at), std::round(y * scale_));
        Rml::GetFontEngineInterface()->GenerateString(manager_, handle, 0, Rml::StringView(text.data() + from, text.data() + to),
            place, ink, float(ink.alpha) / 255.0f, shaping(), meshes);
        for (auto& part : meshes) manager_.MakeGeometry(std::move(part.mesh)).Render({0, 0}, part.texture);
    });
}
}
