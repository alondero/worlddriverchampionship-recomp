#undef NDEBUG
// Models that players add, and the mods they come in. No graphics device or ROM.
#include "asset_mesh_loader.h"
#include "glb_fixture.h"
#include "log.h"
#include "mod_packs.h"
#include "pack_files.h"
#include "audio_packs.h"
#include "texture_packs.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <thread>

using namespace wdc;
using glb_fixture::Builder, glb_fixture::json;
namespace fs = std::filesystem;

namespace {
fs::path root;

bool near(float a, float b, float by = 1e-4f) { return std::fabs(a - b) <= by; }
bool near3(const float* a, std::array<float, 3> b) { return near(a[0], b[0]) && near(a[1], b[1]) && near(a[2], b[2]); }
std::array<float, 3> placed(const assets::Node& node, const assets::Vertex& v) {
    std::array<float, 3> out{};
    for (size_t axis = 0; axis < 3; ++axis) out[axis] = v.position[0] * node.world[axis] + v.position[1] * node.world[4 + axis] + v.position[2] * node.world[8 + axis] + node.world[12 + axis];
    return out;
}
assets::Model good(const fs::path& file, const assets::Limits& limits = {}) {
    std::string problem;
    auto model = assets::load_model(file, problem, limits);
    if (!model) std::cerr << file << ": " << problem << '\n';
    assert(model && problem.empty());
    for (const uint32_t index : model->indices) assert(index < model->vertices.size());
    for (const auto& v : model->vertices) {
        assert(near(std::hypot(v.normal[0], v.normal[1], v.normal[2]), 1, 1e-3f) && near(std::hypot(v.tangent[0], v.tangent[1], v.tangent[2]), 1, 1e-3f));
        assert(std::fabs(v.tangent[3]) == 1);
    }
    for (size_t i = 0; i < model->nodes.size(); ++i) assert(model->nodes[i].parent < int(i));
    return *model;
}
assets::Model good(const Builder& builder, const assets::Limits& limits = {}) {
    glb_fixture::write(root / "model.glb", builder.glb());
    return good(root / "model.glb", limits);
}
std::string bad(const fs::path& file, const assets::Limits& limits = {}) {
    std::string problem;
    assert(!assets::load_model(file, problem, limits) && !problem.empty());
    return problem;
}
std::string bad(const Builder& builder, const assets::Limits& limits = {}) {
    glb_fixture::write(root / "model.glb", builder.glb());
    return bad(root / "model.glb", limits);
}
bool has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }

void reads_a_car() {
    const auto model = good(glb_fixture::car());
    assert(model.nodes.size() == 5 && model.vertices.size() == 4 && model.indices.size() == 6); // the wheels share the body's mesh
    assert(model.materials.size() == 1 && model.materials[0].name == "paint" && near(model.materials[0].base_color[0], 0.8f) && near(model.materials[0].roughness, 0.4f));
    // glTF's z is forward, x left and y up.
    const auto* wheel = model.find("wheel_rr");
    assert(wheel && near3(wheel->world + 12, {-1.3f, -0.8f, 0.3f}) && near(wheel->world[0], 0.3f));
    assert(near3(model.vertices[0].normal, {1, 0, 0}) && near3(model.vertices[0].position, {0, -1, -1}));
    assert(near3(model.low, {-1.3f, -1.1f, -0.4f}) && near3(model.high, {1.3f, 1.1f, 1.6f}));
    // Counter-clockwise from the front, and the bitangent goes up in the picture.
    const auto& v = model.vertices;
    const auto& i = model.indices;
    const float e1[3] = {v[i[1]].position[0] - v[i[0]].position[0], v[i[1]].position[1] - v[i[0]].position[1], v[i[1]].position[2] - v[i[0]].position[2]};
    const float e2[3] = {v[i[2]].position[0] - v[i[0]].position[0], v[i[2]].position[1] - v[i[0]].position[1], v[i[2]].position[2] - v[i[0]].position[2]};
    assert(e1[1] * e2[2] - e1[2] * e2[1] > 0);
    assert(near3(v[0].tangent, {0, 1, 0}) && v[0].tangent[3] == 1); // left; cross(forward, left) is up

    const auto car = assets::identify_car(model);
    assert(car.complete && car.wheels[0] == 1 && car.wheels[3] == 4 && car.parts[0] == assets::CarPart::Body && car.parts[2] == assets::CarPart::WheelFrontRight);
    auto moved = model;
    const float hubs[4][3] = {{1.2f, 0.7f, 0.1f}, {1.2f, -0.7f, 0.1f}, {-1.0f, 0.7f, 0.1f}, {-1.0f, -0.7f, 0.1f}};
    assert(assets::align_to_hubs(moved, car, hubs));
    assert(near3(moved.nodes[0].world + 12, {0.1f, 0, 0.4f}) && near(moved.low[2], -0.6f));
}
void works_without_optional_nodes() {
    Builder body;
    body.node({{"name", "Chassis"}, {"mesh", body.square()}});
    auto model = good(body);
    assert(model.materials.empty() && model.nodes[0].primitives[0].material == -1);
    const auto car = assets::identify_car(model);
    const float hubs[4][3] = {};
    assert(!car.complete && car.parts == std::vector{assets::CarPart::Body} && !assets::align_to_hubs(model, car, hubs));

    // What hangs from a wheel turns with it, and names may be in capitals.
    Builder tree;
    const int square = tree.square(), tire = tree.node({{"name", "tire"}, {"mesh", square}}, false), rim = tree.node({{"name", "rim"}, {"children", {tire}}}, false);
    tree.node({{"name", "Wheel_FL"}, {"children", {rim}}, {"translation", {1, 0, 2}}});
    model = good(tree);
    assert(model.nodes.size() == 3 && model.nodes[2].parent == 1 && near3(model.nodes[2].world + 12, {2, 1, 0}));
    assert((assets::identify_car(model).parts == std::vector(3, assets::CarPart::WheelFrontLeft)));
}
void mirrors() {
    Builder builder;
    const int square = builder.square();
    builder.node({{"name", "left"}, {"mesh", square}, {"scale", {-1, 1, 1}}});
    builder.node({{"name", "right"}, {"mesh", square}});
    const auto model = good(builder);
    assert(model.vertices.size() == 8); // not shared: the corners turn the other way
    for (const auto& node : model.nodes) {
        std::array<std::array<float, 3>, 3> p;
        for (size_t i = 0; i < 3; ++i) p[i] = placed(node, model.vertices[model.indices[node.primitives[0].first_index + i]]);
        const float facing = (p[1][1] - p[0][1]) * (p[2][2] - p[0][2]) - (p[1][2] - p[0][2]) * (p[2][1] - p[0][1]);
        assert(facing > 0);
        // The bitangent, worked out after the node's matrix, still goes up.
        const auto& v = model.vertices[model.indices[node.primitives[0].first_index]];
        assert(near(v.tangent[1] * node.world[5] * v.tangent[3], 1));
    }
}
void generates_what_is_missing() {
    Builder flat; // two triangles at a right angle share an edge: flat shading splits it
    const int positions = flat.floats({0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1}, "VEC3", 3);
    flat.node({{"mesh", flat.mesh({{"attributes", {{"POSITION", positions}}}, {"indices", flat.accessor(flat.view(std::vector<uint8_t>{0, 1, 2, 0, 2, 3}), glb_fixture::UnsignedByte, "SCALAR", 6)}})}});
    auto model = good(flat);
    assert(model.vertices.size() == 6 && near3(model.vertices[0].normal, {1, 0, 0}) && near3(model.vertices[3].normal, {0, 1, 0}));

    Builder mirrored; // the picture goes out from the middle edge to both sides
    const int middle = mirrored.floats({0, 0, 0, 0, 1, 0, 1, 0, 0, -1, 0, 0}, "VEC3", 3), normals = mirrored.floats({0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1}, "VEC3", 3), places = mirrored.floats({0, 0, 0, 1, 1, 0, 1, 0}, "VEC2", 2);
    mirrored.node({{"mesh", mirrored.mesh({{"attributes", {{"POSITION", middle}, {"NORMAL", normals}, {"TEXCOORD_0", places}}},
        {"indices", mirrored.accessor(mirrored.view(std::vector<uint32_t>{0, 2, 1, 0, 1, 3}), glb_fixture::UnsignedInt, "SCALAR", 6)}})}});
    model = good(mirrored);
    assert(model.vertices.size() == 6);
    const auto &a = model.vertices[model.indices[0]], &b = model.vertices[model.indices[3]];
    assert(near3(a.tangent, {0, 1, 0}) && near3(b.tangent, {0, -1, 0}) && a.tangent[3] == -b.tangent[3]);

    for (const auto& [mode, corners] : {std::pair{5, std::vector<uint32_t>{0, 1, 2, 0, 1, 3}}, std::pair{6, std::vector<uint32_t>{0, 1, 2, 0, 2, 3}}}) {
        Builder strip;
        const int p = strip.floats(mode == 5 ? std::vector<float>{0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0} : std::vector<float>{0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0}, "VEC3", 3);
        strip.node({{"mesh", strip.mesh({{"attributes", {{"POSITION", p}}}, {"mode", mode}})}});
        model = good(strip);
        assert(model.indices.size() == 6);
        for (const auto& v : model.vertices) assert(near3(v.normal, {1, 0, 0}));
    }
}
void reads_all_kinds_of_numbers() {
    Builder builder;
    builder.root["extensionsUsed"] = builder.root["extensionsRequired"] = {"KHR_mesh_quantization", "KHR_texture_transform"};
    struct Mixed { int16_t position[3]; int8_t normal[3]; uint8_t gray[3]; uint16_t place[2]; };
    static_assert(sizeof(Mixed) == 16);
    const int view = builder.view(std::vector<Mixed>{{{0, 0, 0}, {0, 0, 127}, {255, 0, 51}, {0, 0}}, {{32767, 0, 0}, {0, 0, 127}, {255, 0, 51}, {65535, 0}}, {{0, 32767, 0}, {0, 0, 127}, {255, 0, 51}, {0, 65535}}}, sizeof(Mixed));
    const json attributes{{"POSITION", builder.accessor(view, glb_fixture::Short, "VEC3", 3, offsetof(Mixed, position), true)}, {"NORMAL", builder.accessor(view, glb_fixture::Byte, "VEC3", 3, offsetof(Mixed, normal), true)},
        {"COLOR_0", builder.accessor(view, glb_fixture::UnsignedByte, "VEC3", 3, offsetof(Mixed, gray), true)}, {"TEXCOORD_1", builder.accessor(view, glb_fixture::UnsignedShort, "VEC2", 3, offsetof(Mixed, place), true)}};
    builder.root["images"] = {{{"bufferView", builder.view(glb_fixture::png(2, 1, {10, 20, 30, 40}))}, {"mimeType", "image/png"}}};
    builder.root["textures"] = {{{"source", 0}}};
    const json transform{{"KHR_texture_transform", {{"offset", {0.5, 0}}, {"scale", {2, 3}}, {"texCoord", 1}}}};
    builder.root["materials"] = {{{"pbrMetallicRoughness", {{"baseColorTexture", {{"index", 0}, {"extensions", transform}}}, {"metallicRoughnessTexture", {{"index", 0}, {"extensions", transform}}}}},
        {"occlusionTexture", {{"index", 0}}}}};
    builder.node({{"mesh", builder.mesh({{"attributes", attributes}, {"material", 0}})}, {"scale", {2, 2, 2}}});
    const auto model = good(builder);
    assert(near3(model.high, {0, 2, 2}) && near(model.vertices[0].color[2], 0.2f) && model.vertices[0].color[3] == 1);
    assert(near(model.vertices[1].uv[0], 2.5f) && near(model.vertices[2].uv[1], 3));
    assert(model.images.size() == 2 && model.images[0].srgb && !model.images[1].srgb && model.images[0].width == 2);
    assert((model.images[0].rgba == std::vector<uint8_t>{10, 20, 30, 40, 10, 20, 30, 40}));
    assert(model.materials[0].occlusion_map == -1 && model.notes.size() == 1 && has(model.notes[0], "occlusionTexture"));
}
void reads_sparse_values() {
    Builder builder;
    const int base = builder.floats({0, 0, 0, 1, 0, 0, 0, 1, 0}, "VEC3", 3);
    builder.root["accessors"][size_t(base)]["sparse"] = {{"count", 2}, {"indices", {{"bufferView", builder.view(std::vector<uint16_t>{0, 2})}, {"componentType", glb_fixture::UnsignedShort}}},
        {"values", {{"bufferView", builder.view(std::vector<float>{0, 0, 5, 0, 2, 5})}}}};
    builder.node({{"mesh", builder.mesh({{"attributes", {{"POSITION", base}}}})}});
    const auto model = good(builder);
    assert(near3(model.vertices[0].position, {5, 0, 0}) && near3(model.vertices[1].position, {0, 1, 0}) && near3(model.vertices[2].position, {5, 0, 2}));
    auto& sparse = builder.root["accessors"][size_t(base)]["sparse"];
    for (const auto& [key, value] : {std::pair<const char*, json>{"count", 4}, {"count", 3}, {"count", -1}, {"indices", 3}}) {
        const auto before = sparse[key];
        sparse[key] = value;
        bad(builder);
        sparse[key] = before;
    }
    builder.root["bufferViews"][size_t(sparse["indices"]["bufferView"])]["byteOffset"] = 0; // 0, 0: not rising
    bad(builder);
}
void reads_materials() {
    auto car = glb_fixture::car();
    car.root["extensionsUsed"] = {"KHR_materials_clearcoat"};
    car.root["materials"][0] = {{"name", "glass"}, {"alphaMode", "MASK"}, {"alphaCutoff", 0.25}, {"doubleSided", true}, {"emissiveFactor", {1, 0.5, 0}},
        {"extensions", {{"KHR_materials_clearcoat", {{"clearcoatFactor", 0.9}, {"clearcoatRoughnessFactor", 0.1}}}, {"KHR_materials_emissive_strength", {{"emissiveStrength", 8}}}, {"KHR_materials_transmission", {{"transmissionFactor", 0.7}}}, {"KHR_materials_ior", {{"ior", 1.4}}}}}};
    const auto model = good(car);
    const auto& m = model.materials[0];
    assert(m.alpha == assets::Material::Alpha::Mask && m.alpha_cutoff == 0.25f && m.double_sided && near(m.emissive[0], 8) && near(m.emissive[1], 4));
    assert(near(m.clearcoat, 0.9f) && near(m.clearcoat_roughness, 0.1f) && near(m.transmission, 0.7f) && m.metallic == 1 && m.roughness == 1);
    assert(model.notes.size() == 1 && has(model.notes[0], "KHR_materials_ior"));
}
void reads_files_beside_it() {
    const auto folder = root / "loose";
    auto car = glb_fixture::car();
    car.root["images"] = {{{"uri", "maps/my%20paint.png"}}};
    car.root["textures"] = {{{"source", 0}}};
    car.root["materials"][0]["pbrMetallicRoughness"]["baseColorTexture"] = {{"index", 0}};
    car.root["buffers"] = {{{"byteLength", car.data.size()}, {"uri", "car.bin"}}};
    glb_fixture::write(folder / "car.gltf", car.root.dump());
    assert(has(bad(folder / "car.gltf"), "car.bin"));
    glb_fixture::write(folder / "car.bin", car.data);
    assert(has(bad(folder / "car.gltf"), "my paint.png is missing"));
    glb_fixture::write(folder / "maps/my paint.png", glb_fixture::png(4, 4, {1, 2, 3, 255}));
    assert(good(folder / "car.gltf").images.size() == 1);
    assert(has(bad(folder / "car.gltf", {.image_side = 3}), "larger than 3"));
    assert(has(bad(folder / "car.gltf", {.file_bytes = 100}), "too large"));
    assert(has(bad(folder / "car.gltf", {.image_bytes = 60}), "memory"));
    std::string problem;
    const auto livery = assets::load_image(folder / "maps/my paint.png", true, problem);
    assert(livery && livery->srgb && livery->width == 4 && !assets::load_image(folder / "car.bin", true, problem) && !problem.empty());

    car.root["buffers"][0]["uri"] = "data:application/octet-stream;base64," + glb_fixture::base64(car.data);
    car.root["images"][0]["uri"] = "data:image/png;base64," + glb_fixture::base64(glb_fixture::png(1, 1, {1, 2, 3, 255}));
    glb_fixture::write(folder / "inside.gltf", car.root.dump());
    assert(good(folder / "inside.gltf").images[0].rgba == (std::vector<uint8_t>{1, 2, 3, 255}));
    for (const char* uri : {"../car.bin", "/etc/passwd", "C:/car.bin", "maps/../../car.bin", "..%2Fcar.bin", "https://example.com/a.bin", "file:///car.bin", "..\\car.bin", "", "data:;base64,A", "data:;base64,A*==", "data:text/plain,abcd"}) {
        car.root["buffers"][0]["uri"] = uri;
        glb_fixture::write(folder / "inside.gltf", car.root.dump());
        bad(folder / "inside.gltf");
    }
    std::error_code error;
    fs::create_symlink(folder / "car.bin", folder / "link.bin", error); // needs a right on Windows
    if (!error) {
        car.root["buffers"][0]["uri"] = "link.bin";
        glb_fixture::write(folder / "inside.gltf", car.root.dump());
        assert(has(bad(folder / "inside.gltf"), "link"));
    }
}
void refuses_what_it_cannot_use() {
    bad(root / "no-such-file.glb");
    assert(has(bad(glb_fixture::car(), {.vertices = 3}), "too many vertices"));
    assert(has(bad(glb_fixture::car(), {.indices = 5}), "too many triangles"));
    assert(has(bad(glb_fixture::car(), {.nodes = 4}), "too many nodes"));
    for (const auto& [name, word] : {std::pair{"KHR_draco_mesh_compression", "Draco"}, {"EXT_meshopt_compression", "meshopt"}, {"KHR_texture_basisu", "PNG"}, {"VENDOR_other", "VENDOR_other"}}) {
        auto car = glb_fixture::car();
        car.root["extensionsRequired"] = {name};
        assert(has(bad(car), word));
    }
    const auto with = [](const char* pointer, json value) {
        auto car = glb_fixture::car();
        car.root[json::json_pointer(pointer)] = std::move(value);
        return bad(car);
    };
    assert(has(with("/asset/version", "1.0"), "2.0"));
    assert(has(with("/accessors/0/count", 5), "past the end"));
    for (const json& count : {json(-1), json(1.5), json("4"), json(1ull << 62), json(nullptr)}) with("/accessors/0/count", count);
    for (const json& offset : {json(4), json(0xFFFFFFFFFFFFFFFFull), json(-4)}) with("/accessors/0/byteOffset", offset);
    with("/bufferViews/0/byteOffset", 1u << 30);
    with("/bufferViews/0/byteLength", 1u << 30);
    with("/bufferViews/0/byteStride", 4);
    with("/bufferViews/0/buffer", 1);
    with("/accessors/0/componentType", 1);
    with("/accessors/0/type", "MAT4");
    with("/accessors/3/componentType", glb_fixture::Float);
    with("/meshes/0/primitives/0/indices", 99);
    with("/meshes/0/primitives/0/material", 99);
    with("/meshes/0/primitives/0/attributes/NORMAL", 3);
    with("/nodes/0/mesh", 7);
    with("/nodes/0/children", {0});         // a ring
    with("/nodes/0/children", {1});         // a node in two places
    with("/nodes/0/children", {55});
    with("/nodes/0/rotation", {0, 0, 0, 0});
    with("/nodes/0/translation", {1e30, 0, 0});
    with("/scene", 9);
    with("/scenes/0/nodes", json::array()); // nothing to draw
    auto car = glb_fixture::car();
    car.data[0] = car.data[1] = 0xFF; // the first position
    car.data[2] = 0xC0, car.data[3] = 0x7F; // NaN
    assert(has(bad(car), "nowhere"));
    car = glb_fixture::car();
    car.root["textures"] = {{{"source", 3}}};
    car.root["materials"][0]["pbrMetallicRoughness"]["baseColorTexture"] = {{"index", 0}};
    assert(has(bad(car), "images"));
    car.root["materials"][0]["pbrMetallicRoughness"]["baseColorTexture"] = {{"index", 5}};
    assert(has(bad(car), "textures"));
}
// Any damage gives a model that can be drawn or a reason, and never reads outside
// the file: run with the address and undefined behaviour sanitizers to see it.
void survives_damage() {
    auto car = glb_fixture::car();
    car.root["images"] = {{{"bufferView", car.view(glb_fixture::png(3, 3, {9, 9, 9, 255}))}}};
    car.root["textures"] = {{{"source", 0}}};
    car.root["materials"][0]["normalTexture"] = {{"index", 0}};
    const auto whole = car.glb();
    const auto file = root / "damaged.glb";
    const auto try_it = [&](const std::vector<uint8_t>& bytes) {
        glb_fixture::write(file, bytes);
        std::string problem;
        const auto model = assets::load_model(file, problem);
        assert(model ? problem.empty() : !problem.empty());
        if (model) for (const uint32_t index : model->indices) assert(index < model->vertices.size());
        return bool(model);
    };
    assert(try_it(whole));
    for (size_t size = 0; size < whole.size(); size += size < 64 ? 1 : 29) assert(!try_it({whole.begin(), whole.begin() + std::ptrdiff_t(size)}));
    std::mt19937 random(7);
    int drawn = 0;
    for (int i = 0; i < 3000; ++i) {
        auto bytes = whole;
        for (int changes = 1 + int(random() % 4); changes > 0; --changes) {
            auto& byte = bytes[random() % bytes.size()];
            byte = random() % 2 ? uint8_t(random()) : uint8_t('0' + random() % 10); // digits keep the text whole
        }
        drawn += try_it(bytes);
    }
    assert(drawn > 100 && drawn < 2900); // both ways were taken
}

// Mods.
json description(const std::string& id, json more = json::object()) {
    json all{{"schema", 1}, {"id", id}, {"name", "The " + id}, {"version", "1.0.0"}};
    all.update(more);
    return all;
}
void write_mod(const fs::path& directory, const std::string& folder, const json& text) { glb_fixture::write(directory / folder / "mod.json", text.dump()); }
mods::Mod read_text(const json& text) {
    write_mod(root / "one", "mod", text);
    return *mods::read(root / "one/mod");
}
std::vector<std::string> folders(const std::vector<mods::Mod>& all) {
    std::vector<std::string> names;
    for (const auto& mod : all) names.push_back(mod.folder);
    return names;
}
using Names = std::vector<std::string>;

void reads_versions() {
    using mods::parse_version, mods::parse_range;
    assert((*parse_version("1.2.3") == mods::Version{{1, 2, 3}}) && (*parse_version("2") == mods::Version{{2, 0, 0}}) && *parse_version("1.0.0-beta.2+5") == *parse_version("1"));
    for (const char* wrong : {"", "a", "1.", ".1", "1.2.3.4", "-1", "1.2x", "99999999999"}) assert(!parse_version(wrong));
    const auto holds = [](const char* range, const char* version) { return parse_range(range)->contains(*parse_version(version)); };
    assert(holds(">=1.2 <2", "1.2.0") && holds(">=1.2 <2", "1.99") && !holds(">=1.2 <2", "2.0.0") && !holds(">=1.2 <2", "1.1.9"));
    assert(holds("*", "0.0.1") && holds("1.5", "1.5.0") && !holds("=1.5", "1.5.1") && holds(">1 <=3", "3") && !holds(">1", "1"));
    for (const char* wrong : {"", " ", ">", ">=x", "1 || 2", "~1"}) assert(!parse_range(wrong));
}
void reads_descriptions() {
    const auto folder = root / "one/mod";
    glb_fixture::write(folder / "cars/car.glb", glb_fixture::car().glb());
    glb_fixture::write(folder / "hd/rt64.json", "{}");
    glb_fixture::write(folder / "sound/pack.json", "{}");
    glb_fixture::write(folder / "blue.png", glb_fixture::png(1, 1, {0, 0, 255, 255}));
    const json provides{{"cars", {{"16", "cars/car.glb"}}},
        {"props", {{"1", {{"12.3", "cars/car.glb"}, {"object-2", {{"model", "cars/car.glb"}, {"turn", 90}}}, {"shape-00c0ffee", {{"model", "cars\\car.glb"}, {"turn", "vary"}, {"scale", 2}}}}}}},
        {"textures", {"hd"}}, {"audio", {"sound"}}, {"liveries", {{{"car", 16}, {"paint", 1}, {"image", "blue.png"}}}},
        {"tunings", {{{"name", "Wet"}, {"car", 3}, {"setup", {{"front_downforce", 20}, {"gear_1", -5}}}}}},
        {"camera", {{"chase_distance", 120}, {"mirror", true}, {"sunglasses", 1}}}, {"hud", {{"hud_style", 1}}}, {"weather", 3}};
    const json text = description("all", {{"author", "Me\tand you"}, {"description", "Two\nlines"}, {"game", ">=1.0"}, {"provides", provides}, {"colour", 1}});
    const auto mod = read_text(text);
    assert(mod.damage.empty() && mod.name == "The all" && mod.author == "Meand you" && mod.description == "Two\nlines");
    assert(mod.provides.cars.at(16) == folder / "cars/car.glb" && mod.provides.textures.size() == 1 && mod.provides.audio.size() == 1);
    assert(mod.provides.props.at({1, mods::prop_id(12, 3)}).turn == 0 && mod.provides.props.at({1, mods::object_id(2)}).turn == 90);
    assert(mod.provides.shapes.at({1, 0xC0FFEE}).vary && mod.provides.shapes.at({1, 0xC0FFEE}).scale == 2);
    assert(mod.provides.tunings[0].setup.front_downforce == 20 && mod.provides.tunings[0].setup.gear[0] == -5 && mod.provides.tunings[0].car == 3);
    assert((mod.provides.camera == mods::Theme{{"chase_distance", 120}, {"mirror", 1}}) && mod.provides.hud.size() == 1 && mod.provides.liveries[0].paint == 1);
    assert(mod.notes.size() == 3); // colour, sunglasses and weather do nothing, and it says so

    const auto refuses = [&](const char* pointer, json value, const char* word = "") {
        auto changed = text;
        changed[json::json_pointer(pointer)] = std::move(value);
        const auto wrong = read_text(changed);
        if (wrong.damage.empty() || !has(wrong.damage, word)) std::cerr << pointer << ": " << wrong.damage << '\n';
        assert(!wrong.damage.empty() && has(wrong.damage, word) && wrong.provides == mods::Provides{});
    };
    refuses("/schema", 2, "newer version");
    refuses("/schema", "1");
    refuses("/id", "Has Capitals", "id");
    refuses("/id", "");
    refuses("/name", 3, "name");
    refuses("/version", "one", "version");
    refuses("/game", "soon", "game");
    refuses("/dependencies", {{"other", 3}}, "other");
    refuses("/conflicts", json::array({"other"}), "conflicts");
    refuses("/provides", 3);
    refuses("/provides/cars", {{"35", "cars/car.glb"}}, "35");
    refuses("/provides/cars", {{"x", "cars/car.glb"}});
    refuses("/provides/cars", {{"1", "blue.png"}}, "glb");
    refuses("/provides/cars", {{"1", "missing.glb"}}, "missing.glb");
    refuses("/provides/props", {{"13", json::object()}}, "13");
    for (const char* prop : {"12", "12.", ".3", "1.256", "object-", "object-x", "shape-123", "shape-0000000G", "-1.2"}) refuses("/provides/props", {{"1", {{prop, "cars/car.glb"}}}}, "prop");
    refuses("/provides/liveries/0/image", "cars/car.glb", "PNG");
    refuses("/provides/tunings/0/setup", {{"wings", 1}}, "wings");
    refuses("/provides/tunings/0/setup", {{"gear_1", 50}}, "gear_1");
    refuses("/provides/camera", {{"chase_distance", 100000}}, "chase_distance");
    refuses("/provides/textures", {"blue.png"}, "folder");
    for (const char* escape : {"../mod/cars/car.glb", "cars/../../car.glb", "/etc/car.glb", "C:\\car.glb", "\\\\server\\car.glb", "cars\\..\\..\\car.glb", ".."}) {
        refuses("/provides/cars", {{"1", escape}}, "outside");
        refuses("/provides/textures", {escape}, "outside");
        refuses("/provides/liveries/0/image", escape, "outside");
    }
    assert(pack_files::really_inside(folder, folder / "cars/car.glb") && pack_files::really_inside(folder, folder / "missing"));
    assert(!pack_files::really_inside(folder, root) && !pack_files::really_inside(folder / "missing", folder / "missing/car.glb"));
    std::error_code error;
    fs::create_directory_symlink(root, folder / "out", error);
    if (!error) {
        assert(!pack_files::really_inside(folder, folder / "out" / "model.glb")); // as a junction leads out, which is no link
        refuses("/provides/textures", {"out"}, "link");
        refuses("/provides/cars", {{"1", "out/model.glb"}}, "link");
        fs::remove(folder / "out");
    }
    glb_fixture::write(folder / "mod.json", std::string("{"));
    assert(has(mods::read(folder)->damage, "damaged") && mods::read(folder)->name == "mod");
    glb_fixture::write(folder / "mod.json", std::string(R"({"game_id":"wdc","id":"a_code_mod"})"));
    assert(!mods::read(folder) && !mods::read(root)); // the runtime's own, and no mod at all
}
void resolves() {
    const auto directory = root / "resolve";
    write_mod(directory, "a-base", description("base", {{"version", "1.4.0"}}));
    write_mod(directory, "b-wants", description("wants", {{"dependencies", {{"base", ">=1.2 <2"}}}}));
    write_mod(directory, "c-chain", description("chain", {{"dependencies", {{"wants", "*"}}}}));
    write_mod(directory, "d-newer", description("newer", {{"dependencies", {{"base", ">=2"}}}}));
    write_mod(directory, "e-lonely", description("lonely", {{"dependencies", {{"nobody", "*"}}}}));
    write_mod(directory, "f-foe", description("foe", {{"conflicts", {{"base", "<1.5"}}}}));
    write_mod(directory, "g-twice", description("base"));
    write_mod(directory, "h-future", description("future", {{"game", ">=3"}}));
    write_mod(directory, "i-ring", description("ring", {{"dependencies", {{"ring-too", "*"}}}}));
    write_mod(directory, "j-ring", description("ring-too", {{"dependencies", {{"ring", "*"}}}}));
    glb_fixture::write(directory / "code.nrm", std::string("PK"));
    glb_fixture::write(directory / "notes/readme.txt", std::string("x"));
    auto all = mods::scan(directory);
    assert(all.size() == 10);
    const mods::Version game{{1, 0, 0}};
    const auto used = [&] {
        Names names;
        for (const size_t at : mods::resolve(all, game)) names.push_back(all[at].id);
        return names;
    };
    // Each is over what it depends on, and otherwise in the player's order.
    assert((used() == Names{"chain", "wants", "base", "ring", "ring-too"}));
    assert(has(all[3].problem, ">=2") && has(all[4].problem, "nobody") && has(all[5].problem, "The base") && has(all[6].problem, "a-base") && has(all[7].problem, ">=3"));
    std::swap(all[0], all[5]); // the other one of the two wins now, and takes those that need it along
    assert((used() == Names{"foe", "ring", "ring-too"}));
    assert(has(all[1].problem, "cannot be used") && has(all[2].problem, "cannot be used"));
    all[0].enabled = false;
    assert((used() == Names{"chain", "wants", "base", "ring", "ring-too"})); // a mod that is off stands in nobody's way
    all[5].enabled = false;
    used();
    assert(has(all[1].problem, "twice") == false && has(all[1].problem, "needs")); // the twin is version 1.0.0

    std::reverse(all.begin(), all.end());
    assert(mods::save(directory, all));
    const auto again = mods::scan(directory);
    assert(folders(again) == folders(all));
    for (size_t i = 0; i < all.size(); ++i) assert(again[i].enabled == all[i].enabled);
    glb_fixture::write(directory / "mods.json", std::string("[1,"));
    assert(mods::scan(directory).size() == 10 && mods::scan(directory)[0].folder == "a-base");
}
void keeps_the_players_choice() {
    const auto data = root / "data", directory = data / "mods";
    const auto glb = glb_fixture::car().glb();
    for (const char* name : {"one", "two"}) {
        glb_fixture::write(directory / name / "car.glb", glb);
        glb_fixture::write(directory / name / "skin.png", glb_fixture::png(1, 1, {1, 1, 1, 255}));
        fs::create_directories(directory / name / "hd");
    }
    write_mod(directory, "one", description("one", {{"provides", {{"cars", {{"5", "car.glb"}}}, {"textures", {"hd"}}, {"props", {{"1", {{"4.0", "car.glb"}}}}}, {"liveries", {{{"car", 5}, {"image", "skin.png"}}}}}}}));
    write_mod(directory, "two", description("two", {{"provides", {{"cars", {{"5", "car.glb"}, {"6", "car.glb"}}}, {"textures", {"hd"}}, {"props", {{"1", {{"4.0", "car.glb"}, {"shape-00000001", "car.glb"}}}}},
        {"liveries", {{{"car", 5}, {"paint", 2}, {"image", "skin.png"}}}}, {"tunings", {{{"name", "Any"}, {"setup", json::object()}}, {{"name", "Six"}, {"car", 6}, {"setup", json::object()}}}}}}}));
    std::vector<std::string> told;
    int calls = 0;
    mods::set_consumer([&](const mods::Used& used) {
        ++calls;
        told.clear();
        for (const auto& pack : used.textures) told.push_back(pack.mod);
    });
    mods::open(data, "1.0.0");
    assert(calls == 2 && (told == Names{"one", "two"}) && mods::directory() == directory);
    const auto car = [](int number) { return mods::car_model(number); };
    assert(car(5) == directory / "one/car.glb" && car(6) == directory / "two/car.glb" && !car(7));
    assert(mods::list()[1].notes.size() == 2 && has(mods::list()[1].notes[0], "Car 5 comes from The one"));
    assert(mods::prop_model(1, mods::prop_id(4, 0)) == directory / "one/car.glb" && !mods::prop_model(2, mods::prop_id(4, 0)));
    assert(mods::prop(1, 99, 1)->model == directory / "two/car.glb" && !mods::prop(1, 99, 2) && mods::has_props(1) && !mods::has_props(0) && !mods::has_props(2));
    assert(mods::car_livery(5, 2) == directory / "one/skin.png" && !mods::car_livery(6, 2));
    assert(mods::tunings(6).size() == 2 && mods::tunings(1).size() == 1);

    auto revision = mods::revision();
    mods::rescan();
    mods::set_enabled("one", true);
    mods::move("one", -3);
    assert(mods::revision() == revision && calls == 2); // nothing changed
    mods::move("two", -1);
    assert(mods::revision() > revision && car(5) == directory / "two/car.glb" && (told == Names{"two", "one"}));
    assert(mods::car_livery(5, 2) == directory / "two/skin.png" && mods::car_livery(5, 1) == directory / "one/skin.png");

    // A model that the renderer cannot load gives way to the next, then to the game's.
    revision = mods::revision();
    mods::report_problem(directory / "two/car.glb", "It is cut off.");
    assert(mods::revision() > revision && car(5) == directory / "one/car.glb" && !car(6));
    assert(has(mods::list()[0].notes[0], "Car 5 is not used. It is cut off."));
    mods::report_problem(directory / "one/car.glb", "It is cut off");
    assert(!car(5) && !mods::prop_model(1, mods::prop_id(4, 0)) && !mods::has_props(1));
    revision = mods::revision();
    mods::report_problem(directory / "one/car.glb", "It is cut off");
    assert(mods::revision() == revision);
    mods::set_enabled("two", false);
    mods::set_enabled("two", true); // tries again
    assert(car(5) == directory / "two/car.glb");
    mods::set_enabled("two", false);
    fs::last_write_time(directory / "one/car.glb", fs::last_write_time(directory / "one/car.glb") + std::chrono::seconds(5));
    mods::rescan();                 // a mended file is used again
    assert(car(5) == directory / "one/car.glb" && !car(6));

    mods::open(data, "1.0.0");      // the next start
    assert((folders(mods::list()) == Names{"two", "one"}) && !mods::list()[0].enabled && mods::list()[1].enabled);
    fs::remove_all(directory / "one");
    mods::rescan();
    assert(!car(5) && mods::list().size() == 1);
    mods::set_consumer({});
}
// Textures and sounds of mods go to the systems that the game has for them.
void hands_packs_over() {
    const auto data = root / "packs";
    for (const char* name : {"a", "b"}) {
        write_mod(data / "mods", name, description(name, {{"provides", {{"textures", {"hd"}}, {"audio", {"sound"}}}}}));
        glb_fixture::write(data / "mods" / name / "hd/rt64.json", std::string("{}"));
        glb_fixture::write(data / "mods" / name / "sound/music/3.wav", std::string("x"));
    }
    glb_fixture::write(data / "mods/a/sound/music/4.wav", std::string("x"));
    glb_fixture::write(data / "texture-packs/mine/rt64.json", std::string("{}"));
    glb_fixture::write(data / "audio-packs/mine/music/5.wav", std::string("x"));
    texture_packs::open(data);
    audio_packs::open(data);
    mods::connect_packs();
    mods::open(data, "1.0.0");
    const auto order = [] {
        Names names;
        for (const auto& pack : texture_packs::load_order()) names.push_back(pack.name);
        return names;
    };
    assert((order() == Names{"b/hd", "a/hd", "mine"})); // the last one wins
    assert(audio_packs::replaces(3) && audio_packs::replaces(4) && !audio_packs::replaces(5));
    audio_packs::select("mine");
    assert(audio_packs::replaces(3) && audio_packs::replaces(5));
    const auto revision = texture_packs::revision();
    mods::set_enabled("a", false);
    assert((order() == Names{"b/hd", "mine"}) && texture_packs::revision() > revision && audio_packs::replaces(3) && !audio_packs::replaces(4));

    glb_fixture::write(data / "mods/b/hd/rt64.json", std::string("{"));
    glb_fixture::write(data / "mods/b/sound/pack.json", std::string("{"));
    mods::rescan();
    assert((order() == Names{"mine"}) && !audio_packs::replaces(3) && mods::pack_problems(mods::list()[1]).size() == 2);
    mods::set_enabled("b", false);
    assert(mods::pack_problems(mods::list()[1]).empty());
    mods::set_consumer({});
}
void is_safe_from_threads() {
    const auto data = root / "threads";
    for (const char* name : {"a", "b"}) {
        glb_fixture::write(data / "mods" / name / "car.glb", std::string("x"));
        write_mod(data / "mods", name, description(name, {{"provides", {{"cars", {{"0", "car.glb"}}}}}}));
    }
    mods::open(data, "1.0.0");
    std::thread reader([] { for (int i = 0; i < 20000; ++i) if (const auto file = mods::car_model(0)) assert(file->filename() == "car.glb"); });
    for (int i = 0; i < 100; ++i) {
        mods::move("a", i % 2 ? 1 : -1);
        mods::set_enabled("b", i % 3 != 0);
    }
    reader.join();
}
void knows_shapes() {
    uint32_t shape = 0;
    for (const char c : std::string("123456789")) shape = mods::shape_add(shape, uint8_t(c));
    assert(shape == 0xCBF43926); // the check value of CRC-32, which tools/mod_sdk.py takes from zlib
}
}

int main(int count, char** arguments) {
    if (count == 2) {               // for tests/test_mod_sdk.py: what the game makes of a model
        std::string problem;
        const auto model = assets::load_model(arguments[1], problem);
        if (!model) return std::cout << problem << '\n', 1;
        const auto car = assets::identify_car(*model);
        std::cout << json{{"vertices", model->vertices.size()}, {"triangles", model->indices.size() / 3}, {"nodes", model->nodes.size()}, {"images", model->images.size()},
            {"materials", model->materials.size()}, {"complete", car.complete}, {"notes", model->notes}, {"low", model->low}, {"high", model->high}} << '\n';
        return 0;
    }
    log_level = LogLevel::Error;    // it refuses a lot
    root = fs::temp_directory_path() / ("wdc-asset-mods-" + std::to_string(std::random_device{}()));
    fs::create_directories(root);
    reads_a_car();
    works_without_optional_nodes();
    mirrors();
    generates_what_is_missing();
    reads_all_kinds_of_numbers();
    reads_sparse_values();
    reads_materials();
    reads_files_beside_it();
    refuses_what_it_cannot_use();
    survives_damage();
    reads_versions();
    reads_descriptions();
    resolves();
    keeps_the_players_choice();
    hands_packs_over();
    is_safe_from_threads();
    knows_shapes();
    fs::remove_all(root);
    std::cout << "asset mod tests passed\n";
}
