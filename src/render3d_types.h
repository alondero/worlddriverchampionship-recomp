#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// What the native 3D renderer draws, without the game and without a GPU.
// src/render3d_extract.cpp makes it out of guest memory on the game thread;
// src/render3d_gpu.cpp draws it on RT64's queue thread. Nothing here points into
// guest memory, and what is shared between threads never changes after it was made.
// Metres, z up, right handed. Colors are linear unless a name says sRGB.
namespace wdc::render3d {

struct Vec2 { float x = 0, y = 0; };
struct Vec3 { float x = 0, y = 0, z = 0; };
struct Vec4 { float x = 0, y = 0, z = 0, w = 0; };
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline Vec3 operator*(Vec3 a, Vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(Vec3 a) { return std::sqrt(dot(a, a)); }
// `otherwise` for a vector without a direction.
inline Vec3 normalize(Vec3 a, Vec3 otherwise = {0, 0, 1}) {
    const float l = length(a);
    return l > 1e-12f && std::isfinite(l) ? a * (1.0f / l) : otherwise;
}

// Rows of a row-vector transform: where the axes go, then the origin.
struct Pose {
    Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, origin;
    Vec3 point(Vec3 p) const { return x * p.x + y * p.y + z * p.z + origin; }
    Vec3 direction(Vec3 d) const { return x * d.x + y * d.y + z * d.z; }
};
inline Pose operator*(const Pose& inner, const Pose& outer) { // inner first
    return {outer.direction(inner.x), outer.direction(inner.y), outer.direction(inner.z), outer.point(inner.origin)};
}

// Column-vector matrix, rows first: clip = m * (p, 1).
struct Matrix4 {
    std::array<std::array<float, 4>, 4> m{};
    Vec4 operator*(Vec4 v) const {
        const auto row = [&](int i) { return m[i][0] * v.x + m[i][1] * v.y + m[i][2] * v.z + m[i][3] * v.w; };
        return {row(0), row(1), row(2), row(3)};
    }
};

struct Vertex {
    Vec3 position;
    std::array<int16_t, 4> normal{0, 0, 32767, 0};  // the last: its depth is this share of 32767 nearer, see layers_of
    Vec2 texture;
    std::array<uint8_t, 4> color{255, 255, 255, 255}; // what the artists baked, sRGB; alpha
};
static_assert(sizeof(Vertex) == 32);
inline std::array<int16_t, 4> pack_normal(Vec3 n, float nearer = 0) {
    const auto part = [](float v) { return int16_t(std::lround(std::fmin(std::fmax(v, -1.0f), 1.0f) * 32767)); };
    return {part(n.x), part(n.y), part(n.z), part(nearer)};
}
inline Vec3 unpack_normal(const std::array<int16_t, 4>& n) { return normalize({float(n[0]), float(n[1]), float(n[2])}); }

// RGBA bytes, sRGB color and linear alpha, the largest level alone.
struct Image {
    uint32_t width = 0, height = 0;
    std::vector<uint8_t> pixels;
    bool wrap_x = true, wrap_y = true;
    bool linear = false; // no color: normals or roughness
    bool cut_out = false; // its alpha decides what is there, see mip_levels
    uint64_t key = 0;    // a new one for each content, never 0
};
using ImageRef = std::shared_ptr<const Image>;

// How light leaves a surface. The numbers are those of src/shaders/render3d.hlsli.
enum class Surface : uint32_t {
    Plain = 0,     // concrete, walls, signs
    Asphalt = 1,   // the road: grain, and wet when it rains
    Grass = 2,     // and other soft ground
    Paint = 3,     // a car's body: metal flakes under clear coat
    Glass = 4,     // a car's windows
    Lamp = 5,      // shines by `emission`
    Rubber = 6,
    Metal = 7,
    Lit = 8,       // shows its own color: a window or a sign at night
    Foliage = 9,   // cut out of its picture, light passes through
};
enum class Blend : uint32_t { Opaque, CutOut, Translucent };
// What a Draw's numbers make of `emission`.
enum class Shines : uint32_t { Always, Headlamps, Brakes, Heat };

struct Material {
    // Images of the same Model. A normal's second axis points down the picture. Of
    // metal_rough red is how open a place is, green the roughness, blue the metal.
    int32_t color = -1, normal = -1, metal_rough = -1, glow = -1;
    Vec4 base{1, 1, 1, 1};
    Vec3 emission;
    float metallic = 0, roughness = 0.8f, clearcoat = 0, coat_roughness = 0.045f;
    Surface surface = Surface::Plain;
    Blend blend = Blend::Opaque;
    Shines shines = Shines::Always;
    bool two_sided = false;
    bool baked_light = false; // the vertex colors hold light, not paint
    bool painted = false;     // the vertex colors are multiplied with the base
};
struct Range { uint32_t first = 0, count = 0, material = 0; Vec3 middle; float radius = 0; };

// Triangles on the GPU for as long as something owns this. Counterclockwise
// faces are fronts.
struct Model {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<Range> ranges;
    std::vector<Material> materials;
    std::vector<ImageRef> images;
    Vec3 half;          // the largest distance of a corner from the origin, each way
    float radius = 0;
    uint64_t key = 0; // a new one for each content, 0 for what is made for one picture only
};
using ModelRef = std::shared_ptr<const Model>;

// One model somewhere in the world. `tint` is multiplied with the base colors of Paint.
struct Draw {
    ModelRef model;
    Pose pose;
    Vec3 tint{1, 1, 1};
    float opacity = 1;
    float brake = 0, lamps = 0, heat = 0; // how strongly lamps and discs shine, 0 to 1
    Vec3 ambient{1, 1, 1};                // the track's baked light where it stands, sRGB
    bool casts_shadow = true, visible = true;
    bool world = false;                   // the course itself and what stands on it
    std::vector<std::pair<uint32_t, ImageRef>> changed; // pictures in place of the model's: water, screens
};

// A lamp's cone. Nothing beyond `range`.
struct Light {
    Vec3 position;
    float range = 50;
    Vec3 direction{1, 0, 0};
    float inner = 0.97f, outer = 0.9f; // cosines
    Vec3 color;
};

// A square that faces the viewer, or a streak along `stretch`.
struct Sprite {
    Vec3 position;
    float size = 1;
    Vec3 stretch;
    float softness = 1;  // 0 for a spark, 1 for smoke
    Vec4 color;          // linear, alpha multiplied in
    float shine = 0;     // how much is light of its own rather than lit smoke
    float picture = 0;   // 0 smoke, 1 spark or lamp, 2 drop
    Vec2 unused;
};
static_assert(sizeof(Sprite) == 64);

struct Camera {
    Vec3 position, forward{1, 0, 0}, left{0, 1, 0}, up{0, 0, 1};
    float half_width = 1, half_height = 1; // of the picture at depth 1
    float nearest = 0.1f;
    bool mirrored = false;                 // left and right change places on screen
};

struct Weather {
    Vec3 to_sun{0.3f, 0.2f, 0.9f};
    Vec3 sun{3, 2.9f, 2.6f};       // its light, 0 at night
    Vec3 sky{0.5f, 0.6f, 0.8f};    // light from above
    Vec3 ground{0.2f, 0.18f, 0.15f};
    Vec3 fog{0.5f, 0.6f, 0.7f};
    float fog_density = 0;         // per metre
    float fog_height = 1e6f;       // metres above `fog_base` in which it thins to 1/e
    float fog_base = 0;
    float exposure = 1;
    float wetness = 0, rain = 0;   // 0 to 1
    bool night = false;
};

// Everything of one picture, or of a part of it.
struct View {
    uint32_t slot = 0;    // which of the screen's parts: what lasts from picture to picture is kept for each
    Camera camera;
    Weather weather;
    ModelRef sky;         // drawn around the viewer
    std::vector<Draw> draws;
    std::vector<Light> lights;
    std::vector<Sprite> sprites;
    Vec3 reflection_at;   // where the surroundings are seen from
    bool backdrop = true; // false: only the models, over what is already in the picture
    bool cut = false;     // the camera jumped
    bool inside = false;  // of a car: no rain close to the eye
    float seconds = 0;    // of the race, for what moves by itself
    std::array<float, 3> background{};
};
using ViewRef = std::shared_ptr<const View>;
}
