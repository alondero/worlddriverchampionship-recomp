#pragma once
#include "render3d_types.h"
#include <functional>
#include <optional>
#include <span>

// The renderer's arithmetic: what the camera sees, where shadows are drawn from,
// and how meshes are put together. No game and no GPU, so tests can check it.
namespace wdc::render3d {

// Depth is reversed: 1 at Camera::nearest, toward 0 far away, without a far plane.
Matrix4 view_projection(const Camera& camera);
Vec4 project(const Matrix4& matrix, Vec3 point);

// The six sides of what a camera sees, inward. The last has no limit.
struct Frustum {
    std::array<Vec4, 5> planes;
    bool sees(Vec3 middle, float radius) const;
};
Frustum frustum(const Camera& camera);

// A square of the world that a directional light draws its shadows in.
struct Cascade {
    Matrix4 matrix;           // world to clip: x and y -1 to 1, depth 1 nearest to the light and 0 farthest
    float end = 0;            // how far from the viewer it is used
    float texel = 0;          // metres
    Vec3 middle;
    float radius = 0;
};
inline constexpr int cascade_count = 3;
// Each holds a ball around a part of the view, and moves in whole texels, so
// that the edges of shadows do not crawl when the camera does.
std::array<Cascade, cascade_count> cascades(const Camera& camera, Vec3 to_sun, float far, uint32_t texels);

// Linear light of a whole model at a place is the same for both renderers:
// a car's tint is what its track baked there.
Vec3 linear(Vec3 srgb);

// One corner of a triangle that is being added.
struct Corner {
    Vec3 position;
    Vec3 normal;              // {0,0,0} asks for a smooth one
    Vec2 texture;
    std::array<uint8_t, 4> color{255, 255, 255, 255};
    float nearer = 0;         // share of its distance that the depth test takes it for nearer
};

// The console has no depth buffer: road markings and posters lie exactly on what is
// under them, and a face with a larger `order` is drawn later. Counts for each face how
// many lie under it that way, one on the other.
struct Flat { std::array<Vec3, 4> corners; int count = 3; int order = 0; };
std::vector<int> layers_of(std::span<const Flat> faces);
constexpr float nearer_by_layer = 0.003f;

// Collects triangles and makes a model of them: equal corners become one
// vertex, and those of one material in one part of the world one range.
class Builder {
public:
    uint32_t material(Material material) { model_.materials.push_back(material); return uint32_t(model_.materials.size() - 1); }
    int32_t image(ImageRef image) { model_.images.push_back(std::move(image)); return int32_t(model_.images.size() - 1); }
    Material& material_at(uint32_t index) { return model_.materials[index]; }
    void triangle(const Corner& a, const Corner& b, const Corner& c, uint32_t material);
    size_t triangles() const { return faces_.size(); }
    // Rounds off a model of few triangles: each becomes `parts` by `parts`
    // curved ones (PN triangles). Edges where the two sides' normals differ by
    // more than `crease` degrees stay where they are. Never opens a gap.
    void round_off(int parts, float crease);
    // `crease`: degrees between two faces from which on the edge looks sharp.
    // `cell`: metres of the cubes that ranges are split by, 0 for none.
    std::shared_ptr<Model> finish(float crease, float cell);

private:
    struct Face { std::array<Corner, 3> corners; uint32_t material; };
    void smooth(float crease);
    std::vector<Face> faces_;
    Model model_;
};
uint64_t new_key();
ImageRef keyed(Image image);

// Parts that the ROM has only as pictures.
struct WheelShape {
    float radius = 0.32f, width = 0.22f;
    int spokes = 10;          // 5 to 20
    bool split = false;       // each spoke forks
};
// A tire, a rim with spokes, and behind it a brake disc. Axle along y, its
// outside toward +y, middle at the origin. The disc's material glows by Draw::heat.
std::shared_ptr<Model> make_wheel(const WheelShape& shape);
}
