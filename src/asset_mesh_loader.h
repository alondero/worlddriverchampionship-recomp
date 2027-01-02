#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Models that players add, read from glTF 2.0 (.glb, or .gltf with its buffers and
// pictures beside it or inside it). docs/modding.md tells modders the rest.
//
// The file is not trusted: every offset, count, index and name in it is checked
// against what is there and against `Limits`. Nothing here touches guest memory
// or the graphics device, and any thread may load. glTF has x to the left, y up
// and z to the front; everything in a Model has the axes of the game's cars:
// x forward, y left, z up, in metres. Front faces are counter-clockwise, also
// below a node that mirrors.
namespace wdc::assets {
struct Vertex {
    float position[3];
    float normal[3];        // unit length
    float tangent[4];       // unit length; the bitangent is cross(normal, tangent) * w
    float uv[2];            // v grows downwards
    float color[4];         // linear, multiplies the base color
};
static_assert(sizeof(Vertex) == 64);

// Rows from the top, 8 bits a channel. An image that the file uses both as a
// color and as data is there twice.
struct Image {
    uint32_t width = 0, height = 0;
    bool srgb = false;
    std::vector<uint8_t> rgba;
};
struct Material {
    std::string name;
    float base_color[4] = {1, 1, 1, 1};
    float metallic = 1, roughness = 1;
    float emissive[3] = {0, 0, 0};          // with KHR_materials_emissive_strength
    float normal_scale = 1, occlusion_strength = 1;
    float clearcoat = 0, clearcoat_roughness = 0, transmission = 0;
    int base_color_map = -1, metallic_roughness_map = -1, normal_map = -1, emissive_map = -1, occlusion_map = -1; // into images
    enum class Alpha { Opaque, Mask, Blend } alpha = Alpha::Opaque;
    float alpha_cutoff = 0.5f;
    bool double_sided = false;
};
struct Primitive {
    uint32_t first_index = 0, index_count = 0; // triangles
    int material = -1;                         // into materials, -1 for the default one
};
// Parents come before their children. Vertices are in the node's own axes; nodes
// that use one mesh share them.
struct Node {
    std::string name;
    int parent = -1;
    float world[16];        // row vectors: three rows of axes, then the position, like layout::Matrix
    std::vector<Primitive> primitives;
};
struct Model {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<Material> materials;
    std::vector<Image> images;
    std::vector<Node> nodes;
    float low[3] = {0, 0, 0}, high[3] = {0, 0, 0}; // of all that is drawn, in the model's axes
    std::vector<std::string> notes;         // what the file has that is left out, for its author
    const Node* find(std::string_view name) const;
};

struct Limits {
    size_t file_bytes = size_t(1) << 30;    // of the file with all that it names
    size_t vertices = 4'000'000;            // also of what is drawn when nodes share a mesh, four times
    size_t indices = 24'000'000;
    size_t image_side = 8192;
    size_t images = 256;
    size_t nodes = 8192;
    size_t image_bytes = size_t(2) << 30;   // of all images, unpacked
};

// Nothing if the file cannot be used, and then `problem` is a sentence for the
// player. It is empty otherwise.
std::optional<Model> load_model(const std::filesystem::path& file, std::string& problem, const Limits& limits = {});
// Only an image, for a livery. Opaque black and white files work too.
std::optional<Image> load_image(const std::filesystem::path& file, bool srgb, std::string& problem, const Limits& limits = {});

// What a part of a car is. A node without a name from the list is what the node
// above it is, and at the top it is the body.
enum class CarPart : uint8_t {
    Body,
    WheelFrontLeft, WheelFrontRight, WheelRearLeft, WheelRearRight,         // turn with the wheels; origin at the hub
    CaliperFrontLeft, CaliperFrontRight, CaliperRearLeft, CaliperRearRight, // steer but do not roll
    HeadlightLeft, HeadlightRight, TaillightLeft, TaillightRight,           // the lamps' glass
    Cockpit, SteeringWheel,                                                 // the wheel turns around its own x axis
};
struct Car {
    std::vector<CarPart> parts;             // one for each node
    int wheels[4] = {-1, -1, -1, -1};       // nodes of the hubs: front left, front right, rear left, rear right
    bool complete = false;                  // all four wheels are there
};
Car identify_car(const Model& model);
// Moves the whole model so that the middle of its four hubs is where the game's
// car has it. A modder may then put the ground at height 0. Returns false, and
// does nothing, for a model without four wheels: it has to be in the car's axes.
bool align_to_hubs(Model& model, const Car& car, const float (&hubs)[4][3]);
}
