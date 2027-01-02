#include "vfx_rain.h"
#include <algorithm>
#include <cmath>

namespace wdc::vfx {
using namespace render3d;

void Cover::begin(Vec3 low, Vec3 high) {
    constexpr int most = 2048;
    x_ = low.x;
    y_ = low.y;
    cell_ = std::max({2.0f, (high.x - low.x) / (most - 1), (high.y - low.y) / (most - 1)});
    width_ = std::clamp(int((high.x - low.x) / cell_) + 1, 1, most);
    height_ = std::clamp(int((high.y - low.y) / cell_) + 1, 1, most);
    top_.assign(size_t(width_) * height_, -1e9f);
}
void Cover::add(Vec3 a, Vec3 b, Vec3 c) {
    if (top_.empty()) return;
    const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (std::abs(area) < 0.01f) return; // upright
    const auto column = [&](float x) { return std::clamp(int((x - x_) / cell_), 0, width_ - 1); };
    const auto row = [&](float y) { return std::clamp(int((y - y_) / cell_), 0, height_ - 1); };
    const int x0 = column(std::min({a.x, b.x, c.x})), x1 = column(std::max({a.x, b.x, c.x}));
    const int y0 = row(std::min({a.y, b.y, c.y})), y1 = row(std::max({a.y, b.y, c.y}));
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            const float px = x_ + (float(x) + 0.5f) * cell_, py = y_ + (float(y) + 0.5f) * cell_;
            const float u = ((px - a.x) * (c.y - a.y) - (py - a.y) * (c.x - a.x)) / area, v = ((b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x)) / area;
            if (u < 0 || v < 0 || u + v > 1) continue;
            float& top = top_[size_t(y) * width_ + x];
            top = std::max(top, a.z + (b.z - a.z) * u + (c.z - a.z) * v);
        }
}
bool Cover::dry(Vec3 p) const {
    const int x = int(std::floor((p.x - x_) / cell_)), y = int(std::floor((p.y - y_) / cell_));
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return false;
    return top_[size_t(y) * width_ + x] > p.z + 0.6f;
}

void rain(View& view, const Cover& cover, Vec3 moving) {
    const float amount = std::clamp(view.weather.rain, 0.0f, 1.0f);
    if (amount <= 0) return;
    constexpr int most = 3600;
    constexpr float side = 26, tall = 13;
    constexpr Vec3 falls{0.9f, 0.5f, -9.5f};
    const Vec3 eye = view.camera.position, middle = eye + view.camera.forward * 10.0f;
    const auto wrap = [](float v, float size) { return v - std::floor(v / size) * size; };
    const auto hash = [](uint32_t n) { n = (n ^ 61u) ^ (n >> 16); n *= 9u; n ^= n >> 4; n *= 0x27D4EB2Du; n ^= n >> 15; return float(n >> 8) / 16777216.0f; };
    // What the eye, or a camera's open shutter, sees of a drop in 1/33 s.
    const Vec3 streak = (falls - moving) * 0.03f;
    const float shown = std::min(length(streak), 1.4f);
    const Vec3 along = normalize(streak, {0, 0, -1}) * shown;
    const Vec3 color = Vec3{0.95f, 1.0f, 1.08f} * (view.weather.night ? 0.8f : 1.25f); // it shows the bright sky, turned over
    for (int i = 0; i < int(most * amount); ++i) {
        const uint32_t n = uint32_t(i) * 3;
        const float speed = 0.85f + 0.3f * hash(n + 77777);
        const Vec3 drift = falls * (view.seconds * speed);
        const Vec3 corner{middle.x - side / 2, middle.y - side / 2, middle.z - tall / 2};
        const Vec3 p{corner.x + wrap(hash(n) * side + drift.x - corner.x, side), corner.y + wrap(hash(n + 1) * side + drift.y - corner.y, side),
            corner.z + wrap(hash(n + 2) * tall + drift.z - corner.z, tall)};
        const Vec3 from_eye = p - eye;
        if (dot(from_eye, view.camera.forward) < 0.8f || (view.inside && length(from_eye) < 2.2f) || cover.dry(p)) continue;
        Sprite s;
        s.position = p;
        s.size = 0.003f + 0.0009f * length(from_eye); // never thinner than can be drawn
        s.stretch = along;
        s.softness = 0.02f;
        s.color = {color.x, color.y, color.z, 0.36f / (1 + length(from_eye) * 0.05f)};
        s.picture = 2;
        view.sprites.push_back(s);
    }
}
}
