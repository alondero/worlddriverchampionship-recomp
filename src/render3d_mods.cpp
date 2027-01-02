#include "render3d_mods.h"
#include "log.h"
#include "mod_manager.h"
#include "render3d_scene.h"
#include "render3d_texture.h"
#include <algorithm>
#include <chrono>
#include <future>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#define XXH_INLINE_ALL
#include "xxHash/xxh3.h"

namespace wdc::render3d {
namespace {
using assets::CarPart;
constexpr uint32_t largest_side = 4096; // of a picture on the graphics card
constexpr float lowest_lamp = 1.01f;    // light of a lamp whose maker gave no strength

Vec3 vec(const float (&v)[3]) { return {v[0], v[1], v[2]}; }
Pose pose_of(const assets::Node& n) {
    const float* m = n.world;
    return {{m[0], m[1], m[2]}, {m[4], m[5], m[6]}, {m[8], m[9], m[10]}, {m[12], m[13], m[14]}};
}
// Turns normals as the inverse transpose of `p` does.
struct Turn {
    Vec3 x, y, z;
    explicit Turn(const Pose& p) : x(cross(p.y, p.z)), y(cross(p.z, p.x)), z(cross(p.x, p.y)) {
        if (dot(p.x, x) < 0) { x = -x; y = -y; z = -z; }
    }
    Vec3 operator()(Vec3 n) const { return normalize(x * n.x + y * n.y + z * n.z); }
};

// Half of each side, a mean of four.
void halve(Image& image) {
    Image out = image;
    out.width = std::max(image.width / 2, 1u);
    out.height = std::max(image.height / 2, 1u);
    out.pixels.resize(size_t(out.width) * out.height * 4);
    for (uint32_t y = 0; y < out.height; ++y)
        for (uint32_t x = 0; x < out.width; ++x)
            for (uint32_t c = 0; c < 4; ++c) {
                const auto at = [&](uint32_t dx, uint32_t dy) {
                    return uint32_t(image.pixels[(size_t(std::min(y * 2 + dy, image.height - 1)) * image.width + std::min(x * 2 + dx, image.width - 1)) * 4 + c]);
                };
                out.pixels[(size_t(y) * out.width + x) * 4 + c] = uint8_t((at(0, 0) + at(1, 0) + at(0, 1) + at(1, 1) + 2) / 4);
            }
    image = std::move(out);
}
ImageRef finished(Image image) {
    while (std::max(image.width, image.height) > largest_side) halve(image);
    // Equal pictures are one on the graphics card: a file may be there for many cars.
    image.key = XXH3_64bits_withSeed(image.pixels.data(), image.pixels.size(), uint64_t(image.width) << 32 ^ image.height ^ uint64_t(image.linear) << 62 ^ uint64_t(image.cut_out) << 63) | 1;
    return std::make_shared<const Image>(std::move(image));
}
uint8_t byte(float v) { return uint8_t(std::lround(std::clamp(v, 0.0f, 1.0f) * 255)); }

// The pictures and materials of a file, in the way of src/shaders/render3d_mesh.hlsl.
class Materials {
public:
    Materials(const assets::Model& model, bool car) : model_(model), car_(car) {}
    int32_t livery = -1;
    std::vector<ImageRef> images;
    std::vector<Material> materials;

    // A material is another one for a lamp than elsewhere.
    uint32_t get(int number, Shines shines) {
        const auto [found, added] = made_.try_emplace({number, shines}, uint32_t(materials.size()));
        if (added) materials.push_back(make(number < 0 ? assets::Material{} : model_.materials[number], shines));
        return found->second;
    }

private:
    const assets::Model& model_;
    bool car_;
    std::map<std::pair<int, Shines>, uint32_t> made_;
    std::map<std::tuple<int, int, float, int>, int32_t> pictures_; // image, second image, number, use

    template <typename Change> int32_t picture(int image, int second, float number, int use, bool linear, Change change) {
        const auto [found, added] = pictures_.try_emplace({image, second, number, use}, int32_t(images.size()));
        if (added) {
            Image out;
            const assets::Image& from = model_.images[image >= 0 ? image : second];
            out.width = from.width;
            out.height = from.height;
            out.linear = linear;
            out.pixels = from.rgba;
            change(out);
            images.push_back(finished(std::move(out)));
        }
        return found->second;
    }

    Material make(const assets::Material& from, Shines shines) {
        using Alpha = assets::Material::Alpha;
        Material m;
        m.base = {from.base_color[0], from.base_color[1], from.base_color[2], from.base_color[3]};
        m.metallic = from.metallic;
        m.roughness = from.roughness;
        m.clearcoat = from.clearcoat;
        m.coat_roughness = std::max(from.clearcoat_roughness, 0.02f);
        m.two_sided = from.double_sided;
        m.painted = true;
        m.surface = Surface::Rubber; // just what its numbers say
        if (car_ && from.clearcoat >= 0.5f) m.surface = Surface::Paint;
        m.blend = from.alpha == Alpha::Mask ? Blend::CutOut : from.alpha == Alpha::Blend ? Blend::Translucent : Blend::Opaque;
        if (from.transmission > 0.05f) {
            m.surface = Surface::Glass;
            m.blend = Blend::Translucent;
            m.base.w *= 1 - 0.85f * std::min(from.transmission, 1.0f);
        }
        const bool cut = from.alpha == Alpha::Mask;
        if (!car_ && cut && from.double_sided) m.surface = Surface::Foliage;

        if (from.base_color_map >= 0) {
            // The shader cuts at a half.
            const float scale = cut ? from.base_color[3] * 0.5f / std::max(from.alpha_cutoff, 0.01f) : 1;
            m.color = picture(from.base_color_map, -1, scale, 0, false, [&](Image& image) {
                image.cut_out = cut;
                if (scale != 1)
                    for (size_t i = 3; i < image.pixels.size(); i += 4) image.pixels[i] = byte(float(image.pixels[i]) / 255 * scale);
            });
            if (cut) m.base.w = 1;
        }
        if (from.name == "livery") {
            if (m.color < 0) { // something for a livery to replace
                Image white;
                white.width = white.height = 1;
                white.pixels = {255, 255, 255, 255};
                m.color = int32_t(images.size());
                images.push_back(keyed(std::move(white)));
            }
            livery = m.color;
        }
        if (from.normal_map >= 0)
            m.normal = picture(from.normal_map, -1, from.normal_scale, 1, true, [&](Image& image) {
                // glTF's second axis points up the picture, the shader's down.
                for (size_t i = 0; i < image.pixels.size(); i += 4) {
                    image.pixels[i] = byte((float(image.pixels[i]) / 127.5f - 1) * from.normal_scale * 0.5f + 0.5f);
                    image.pixels[i + 1] = byte((1 - float(image.pixels[i + 1]) / 127.5f) * from.normal_scale * 0.5f + 0.5f);
                }
            });
        if (from.metallic_roughness_map >= 0 || from.occlusion_map >= 0)
            m.metal_rough = picture(from.metallic_roughness_map, from.occlusion_map, from.occlusion_strength, 2, true, [&](Image& image) {
                const assets::Image* shade = from.occlusion_map >= 0 ? &model_.images[from.occlusion_map] : nullptr;
                for (uint32_t y = 0; y < image.height; ++y)
                    for (uint32_t x = 0; x < image.width; ++x) {
                        uint8_t* p = &image.pixels[(size_t(y) * image.width + x) * 4];
                        float open = 1;
                        if (shade) {
                            const size_t sx = size_t(x) * shade->width / image.width, sy = size_t(y) * shade->height / image.height;
                            open = 1 - from.occlusion_strength * (1 - float(shade->rgba[(sy * shade->width + sx) * 4]) / 255);
                        }
                        p[0] = byte(open);
                        if (from.metallic_roughness_map < 0) p[1] = p[2] = 255;
                    }
            });
        m.emission = vec(from.emissive);
        if (from.emissive_map >= 0) m.glow = picture(from.emissive_map, -1, 1, 3, false, [](Image&) {});
        m.shines = shines;
        if (shines != Shines::Always) {
            const float most = std::max({m.emission.x, m.emission.y, m.emission.z});
            if (most <= 0) m.emission = shines == Shines::Headlamps ? Vec3{9, 8.6f, 7.8f} : Vec3{7, 0.9f, 0.55f};
            else if (most < lowest_lamp) m.emission = m.emission * (8 / most);
        }
        return m;
    }
};

// Triangles for one part of a model. Pieces of one material become one range.
class Part {
public:
    void add(const assets::Model& from, const assets::Node& node, const Pose& place, Materials& materials, Shines shines) {
        const Turn turn(place);
        std::map<uint32_t, uint32_t> moved;
        for (const assets::Primitive& p : node.primitives) {
            auto& indices = by_material_[materials.get(p.material, shines)];
            for (uint32_t i = 0; i < p.index_count; ++i) {
                const uint32_t number = from.indices[p.first_index + i];
                const auto [found, added] = moved.try_emplace(number, uint32_t(vertices_.size()));
                if (added) {
                    const assets::Vertex& v = from.vertices[number];
                    Vertex out;
                    out.position = place.point(vec(v.position));
                    out.normal = pack_normal(turn(vec(v.normal)));
                    out.texture = {v.uv[0], v.uv[1]};
                    for (int c = 0; c < 3; ++c) out.color[c] = byte(linear_to_srgb(v.color[c]));
                    out.color[3] = byte(v.color[3]);
                    vertices_.push_back(out);
                }
                indices.push_back(found->second);
            }
        }
    }
    ModelRef finish(const Materials& materials) {
        if (vertices_.empty()) return nullptr;
        auto out = std::make_shared<Model>();
        out->vertices = std::move(vertices_);
        out->materials = materials.materials;
        out->images = materials.images;
        for (const auto& [material, indices] : by_material_) {
            Range r;
            r.first = uint32_t(out->indices.size());
            r.count = uint32_t(indices.size());
            r.material = material;
            Vec3 low{1e9f, 1e9f, 1e9f}, high = -low;
            for (uint32_t i : indices) {
                const Vec3 p = out->vertices[i].position;
                low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
                high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
            }
            r.middle = (low + high) * 0.5f;
            for (uint32_t i : indices) r.radius = std::max(r.radius, length(out->vertices[i].position - r.middle));
            out->indices.insert(out->indices.end(), indices.begin(), indices.end());
            out->ranges.push_back(r);
        }
        for (const Vertex& v : out->vertices) {
            out->half = {std::max(out->half.x, std::abs(v.position.x)), std::max(out->half.y, std::abs(v.position.y)), std::max(out->half.z, std::abs(v.position.z))};
            out->radius = std::max(out->radius, length(v.position));
        }
        out->key = new_key();
        return out;
    }

private:
    std::vector<Vertex> vertices_;
    std::map<uint32_t, std::vector<uint32_t>> by_material_;
};
int wheel_of(CarPart part, CarPart first) {
    const int n = int(part) - int(first);
    return n >= 0 && n < 4 ? n : -1;
}
}

ImageRef make_mod_picture(const assets::Image& from) {
    Image out;
    out.width = from.width;
    out.height = from.height;
    out.linear = !from.srgb;
    out.pixels = from.rgba;
    return finished(std::move(out));
}

ModelRef make_mod_prop(const assets::Model& model) {
    Materials materials(model, false);
    Part all;
    for (const assets::Node& n : model.nodes) all.add(model, n, pose_of(n), materials, Shines::Always);
    return all.finish(materials);
}

std::shared_ptr<const ModCar> make_mod_car(assets::Model model, const float (&hubs)[4][3]) {
    const assets::Car car = assets::identify_car(model);
    assets::align_to_hubs(model, car, hubs);
    Materials materials(model, true);
    Part body, steering_wheel;
    std::array<Part, 4> wheels, calipers;
    auto out = std::make_shared<ModCar>();

    // The steering wheel's own node is the topmost of its part.
    for (size_t i = 0; i < model.nodes.size(); ++i) {
        const int above = model.nodes[i].parent;
        if (car.parts[i] != CarPart::SteeringWheel || (above >= 0 && car.parts[above] == CarPart::SteeringWheel)) continue;
        const Pose p = pose_of(model.nodes[i]);
        const Vec3 axis = normalize(p.x, {1, 0, 0});
        out->steering.origin = p.origin;
        out->steering.x = axis.x < 0 ? -axis : axis;
        out->steering.y = normalize(cross(Vec3{0, 0, 1}, out->steering.x), {0, 1, 0});
        out->steering.z = cross(out->steering.x, out->steering.y);
        out->eye = p.origin + Vec3{-0.5f, 0, 0.26f};
        break;
    }
    for (size_t i = 0; i < model.nodes.size(); ++i) {
        const assets::Node& node = model.nodes[i];
        if (node.primitives.empty()) continue;
        Pose place = pose_of(node);
        const CarPart part = car.parts[i];
        const int wheel = wheel_of(part, CarPart::WheelFrontLeft), caliper = wheel_of(part, CarPart::CaliperFrontLeft);
        const int corner = std::max(wheel, caliper);
        if (corner >= 0 && car.complete) {
            const Vec3 hub = pose_of(model.nodes[car.wheels[corner]]).origin;
            place.origin = place.origin - hub;
            if (corner & 1) place = place * Pose{{-1, 0, 0}, {0, -1, 0}, {0, 0, 1}, {}};
            (wheel >= 0 ? wheels : calipers)[corner].add(model, node, place, materials, Shines::Always);
            continue;
        }
        if (part == CarPart::SteeringWheel) {
            place.origin = place.origin - out->steering.origin;
            const Pose& s = out->steering;
            place = place * Pose{{s.x.x, s.y.x, s.z.x}, {s.x.y, s.y.y, s.z.y}, {s.x.z, s.y.z, s.z.z}, {}};
            steering_wheel.add(model, node, place, materials, Shines::Always);
            continue;
        }
        if (part == CarPart::Cockpit) out->cockpit = true;
        const bool front = part == CarPart::HeadlightLeft || part == CarPart::HeadlightRight, rear = part == CarPart::TaillightLeft || part == CarPart::TaillightRight;
        body.add(model, node, place, materials, front ? Shines::Headlamps : rear ? Shines::Brakes : Shines::Always);
    }
    // All parts are ready before one is finished: they share the materials.
    out->body = body.finish(materials);
    out->steering_wheel = steering_wheel.finish(materials);
    for (int i = 0; i < 4; ++i) {
        out->wheels[i] = wheels[i].finish(materials);
        out->calipers[i] = calipers[i].finish(materials);
    }
    if (!out->body) return nullptr;
    out->cockpit = out->cockpit && out->steering_wheel;
    out->livery = materials.livery;
    float low = 1e9f, high = -1e9f;
    for (const Vertex& v : out->body->vertices) { low = std::min(low, v.position.z); high = std::max(high, v.position.z); }
    out->pipe = {0, out->body->half.y * 0.34f, low + (high - low) * 0.17f};
    for (const Vertex& v : out->body->vertices)
        if (v.position.z < low + (high - low) * 0.4f) out->pipe.x = std::min(out->pipe.x, v.position.x);
    const auto count = [&](const ModelRef& m) { if (m) { out->vertices += m->vertices.size(); out->triangles += m->indices.size() / 3; } };
    count(out->body);
    count(out->steering_wheel);
    for (int i = 0; i < 4; ++i) { count(out->wheels[i]); count(out->calipers[i]); }
    return out;
}

Pose caliper_pose(const Pose& wheel, const Pose& body) {
    Pose out;
    out.y = normalize(wheel.y, body.y);
    out.x = normalize(cross(out.y, body.z), body.x);
    out.z = cross(out.x, out.y);
    out.origin = wheel.origin;
    return out;
}
float steer_angle(const Pose& wheel, const Pose& body) { return std::atan2(-dot(wheel.y, body.x), dot(wheel.y, body.y)); }
Pose steering_wheel_pose(const ModCar& car, float steer, const Pose& body) {
    constexpr float quicker = 7; // than the front wheels
    // Seen from behind it turns to the left for a left corner; its axis points ahead.
    const float a = -steer * quicker, c = std::cos(a), s = std::sin(a);
    return Pose{{1, 0, 0}, {0, c, s}, {0, -s, c}, {}} * car.steering * body;
}

struct ModFiles::Parts {
    template <typename T> using Future = std::future<std::pair<std::shared_ptr<const T>, std::string>>;
    template <typename T> struct Loading {
        Future<T> future;
        std::shared_ptr<const T> ready;
        std::filesystem::file_time_type changed;
        bool failed = false;
    };
    using Key = std::pair<std::filesystem::path, int>;
    std::map<Key, Loading<ModCar>> cars;
    std::map<Key, Loading<Image>> liveries;
    std::map<Key, Loading<Model>> props;
    std::array<std::optional<std::optional<std::filesystem::path>>, mods::car_models> chosen;
    std::map<std::pair<int, int>, std::optional<std::filesystem::path>> painted;
    std::optional<uint64_t> revision;

    static std::filesystem::file_time_type time_of(const std::filesystem::path& file) {
        std::error_code error;
        return std::filesystem::last_write_time(file, error);
    }
    // Files that changed while they were read. A future waits for its thread when it
    // goes, so it is kept until that is over; the game does not stand still for it.
    std::tuple<std::vector<Future<ModCar>>, std::vector<Future<Image>>, std::vector<Future<Model>>> dropped;
    template <typename T> void drop_changed(std::map<Key, Loading<T>>& all) {
        auto& late = std::get<std::vector<Future<T>>>(dropped);
        std::erase_if(late, [](const auto& future) { return future.wait_for(std::chrono::seconds(0)) == std::future_status::ready; });
        std::erase_if(all, [&](auto& entry) {
            if (!entry.second.failed && entry.second.changed == time_of(entry.first.first)) return false;
            if (entry.second.future.valid()) late.push_back(std::move(entry.second.future));
            return true;
        });
    }
    template <typename T, typename Load> std::shared_ptr<const T> get(std::map<Key, Loading<T>>& all, const Key& key, bool wait, Load load) {
        auto [found, added] = all.try_emplace(key);
        Loading<T>& entry = found->second;
        if (added) {
            entry.changed = time_of(key.first);
            entry.future = std::async(std::launch::async, [file = key.first, load]() -> std::pair<std::shared_ptr<const T>, std::string> {
                std::string problem;
                try {
                    auto made = load(file, problem);
                    if (!made && problem.empty()) problem = "There is nothing to draw in it";
                    return {made, problem};
                } catch (const std::exception& e) {
                    return {nullptr, e.what()}; // such as no memory
                }
            });
        }
        if (entry.future.valid() && (wait || entry.future.wait_for(std::chrono::seconds(0)) == std::future_status::ready)) {
            auto [made, problem] = entry.future.get();
            entry.ready = std::move(made);
            entry.failed = !entry.ready;
            if (entry.failed) mods::report_problem(key.first, problem);
        }
        return entry.ready;
    }
};

ModFiles::ModFiles() : parts_(std::make_unique<Parts>()) {}
ModFiles::~ModFiles() = default;
void ModFiles::forget() { parts_ = std::make_unique<Parts>(); }

void ModFiles::refresh() {
    Parts& p = *parts_;
    const uint64_t now = mods::revision();
    if (p.revision == now) return;
    p.revision = now;
    p.chosen = {};
    p.painted.clear();
    p.drop_changed(p.cars);
    p.drop_changed(p.liveries);
    p.drop_changed(p.props);
}

std::shared_ptr<const ModCar> ModFiles::car(int id, const float (&hubs)[4][3]) {
    if (id < 0 || id >= mods::car_models) return nullptr;
    auto& file = parts_->chosen[id];
    if (!file) file = mods::car_model(id);
    if (!*file) return nullptr;
    std::array<std::array<float, 3>, 4> copy;
    for (int i = 0; i < 4; ++i) std::copy(std::begin(hubs[i]), std::end(hubs[i]), copy[i].begin());
    return parts_->get<ModCar>(parts_->cars, {**file, id}, false, [copy, id](const std::filesystem::path& from, std::string& problem) -> std::shared_ptr<const ModCar> {
        auto model = assets::load_model(from, problem);
        if (!model) return nullptr;
        float places[4][3];
        for (int i = 0; i < 4; ++i) std::copy(copy[i].begin(), copy[i].end(), places[i]);
        auto made = make_mod_car(std::move(*model), places);
        if (made) log(LogLevel::Info, "[wdc:render3d] car %d is a mod's: %zu vertices, %zu triangles\n", id, made->vertices, made->triangles);
        return made;
    });
}

ImageRef ModFiles::livery(int id, int paint) {
    const auto [file, added] = parts_->painted.try_emplace({id, paint});
    if (added) file->second = mods::car_livery(id, paint);
    if (!file->second) return nullptr;
    return parts_->get<Image>(parts_->liveries, {*file->second, 0}, false, [](const std::filesystem::path& from, std::string& problem) -> ImageRef {
        const auto image = assets::load_image(from, true, problem);
        return image ? make_mod_picture(*image) : nullptr;
    });
}

ModelRef ModFiles::prop(const std::filesystem::path& file) {
    return parts_->get<Model>(parts_->props, {file, 0}, true, [](const std::filesystem::path& from, std::string& problem) -> ModelRef {
        const auto model = assets::load_model(from, problem);
        return model ? make_mod_prop(*model) : nullptr;
    });
}
}
