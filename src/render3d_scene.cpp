#include "render3d_scene.h"
#include "render3d_texture.h"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <map>
#include <tuple>
#include <unordered_map>

namespace wdc::render3d {
namespace {
constexpr float pi = 3.14159265f;
Vec4 plane(Vec3 normal, Vec3 through) { const Vec3 n = normalize(normal); return {n.x, n.y, n.z, -dot(n, through)}; }

// Places closer than half a millimetre are the same.
struct Spot {
    int64_t x, y, z;
    explicit Spot(Vec3 p) : x(std::llround(p.x * 2000)), y(std::llround(p.y * 2000)), z(std::llround(p.z * 2000)) {}
    auto operator<=>(const Spot&) const = default;
};
struct SpotHash {
    size_t operator()(const Spot& s) const { return size_t(s.x * 73856093 ^ s.y * 19349663 ^ s.z * 83492791); }
};
}

uint64_t new_key() {
    static std::atomic<uint64_t> next{1};
    return next++;
}

ImageRef keyed(Image image) {
    image.key = new_key();
    return std::make_shared<const Image>(std::move(image));
}

Matrix4 view_projection(const Camera& c) {
    Matrix4 out;
    const Vec3 right = c.mirrored ? c.left : -c.left;
    const auto row = [&](int i, Vec3 axis, float scale) {
        out.m[i] = {axis.x * scale, axis.y * scale, axis.z * scale, -dot(axis, c.position) * scale};
    };
    row(0, right, 1 / c.half_width);
    row(1, c.up, 1 / c.half_height);
    out.m[2] = {0, 0, 0, c.nearest};
    row(3, c.forward, 1);
    return out;
}
Vec4 project(const Matrix4& matrix, Vec3 p) { return matrix * Vec4{p.x, p.y, p.z, 1}; }

Frustum frustum(const Camera& c) {
    return {{plane(c.forward * c.half_width + c.left, c.position), plane(c.forward * c.half_width - c.left, c.position),
        plane(c.forward * c.half_height + c.up, c.position), plane(c.forward * c.half_height - c.up, c.position), plane(c.forward, c.position)}};
}
bool Frustum::sees(Vec3 middle, float radius) const {
    for (const Vec4& p : planes)
        if (p.x * middle.x + p.y * middle.y + p.z * middle.z + p.w < -radius) return false;
    return true;
}

std::array<Cascade, cascade_count> cascades(const Camera& camera, Vec3 to_sun, float far, uint32_t texels) {
    std::array<Cascade, cascade_count> out;
    const Vec3 up = normalize(to_sun), side = normalize(std::abs(up.z) < 0.99f ? cross({0, 0, 1}, up) : Vec3{1, 0, 0}), top = cross(up, side);
    float from = 0;
    const float corner = camera.half_width * camera.half_width + camera.half_height * camera.half_height;
    for (int i = 0; i < cascade_count; ++i) {
        Cascade& c = out[i];
        const float share = float(i + 1) / cascade_count;
        // Near ones are much smaller than equal parts would be.
        c.end = far * std::pow(share, 2.4f);
        // The smallest ball around this slice of the view, its middle on the axis.
        const float middle = std::min((from + c.end) * 0.5f * (1 + corner), c.end);
        const auto reach = [&](float depth) { return std::sqrt((depth - middle) * (depth - middle) + depth * depth * corner); };
        c.radius = std::ceil(std::max(reach(from), reach(c.end)) * 8) / 8;
        c.texel = 2 * c.radius / float(texels);
        c.middle = camera.position + camera.forward * middle;
        const auto snapped = [&](float v) { return std::floor(v / c.texel) * c.texel; };
        const float x = snapped(dot(c.middle, side)), y = snapped(dot(c.middle, top)), z = dot(c.middle, up);
        // What stands between the sun and the ball casts a shadow into it too.
        constexpr float above = 400;
        const float depth = c.radius * 2 + above, s = 1 / c.radius;
        c.matrix.m[0] = {side.x * s, side.y * s, side.z * s, -x * s};
        c.matrix.m[1] = {top.x * s, top.y * s, top.z * s, -y * s};
        c.matrix.m[2] = {up.x / depth, up.y / depth, up.z / depth, (c.radius - z) / depth};
        c.matrix.m[3] = {0, 0, 0, 1};
        from = c.end;
    }
    return out;
}

Vec3 linear(Vec3 c) { return {srgb_to_linear(c.x), srgb_to_linear(c.y), srgb_to_linear(c.z)}; }

void Builder::triangle(const Corner& a, const Corner& b, const Corner& c, uint32_t material) {
    if (length(cross(b.position - a.position, c.position - a.position)) < 1e-9f) return;
    faces_.push_back({{a, b, c}, material});
}

void Builder::smooth(float crease) {
    struct At { uint32_t face; float angle; };
    std::unordered_map<Spot, std::vector<At>, SpotHash> around;
    std::vector<Vec3> flat(faces_.size());
    for (uint32_t i = 0; i < faces_.size(); ++i) {
        const auto& c = faces_[i].corners;
        flat[i] = normalize(cross(c[1].position - c[0].position, c[2].position - c[0].position));
        for (int k = 0; k < 3; ++k) {
            const Vec3 one = normalize(c[(k + 1) % 3].position - c[k].position), two = normalize(c[(k + 2) % 3].position - c[k].position);
            around[Spot(c[k].position)].push_back({i, std::acos(std::clamp(dot(one, two), -1.0f, 1.0f))});
        }
    }
    const float least = std::cos(crease * pi / 180);
    for (uint32_t i = 0; i < faces_.size(); ++i)
        for (Corner& corner : faces_[i].corners) {
            if (dot(corner.normal, corner.normal) > 0.25f) continue;
            Vec3 sum;
            for (const At& at : around[Spot(corner.position)])
                if (dot(flat[at.face], flat[i]) >= least) sum = sum + flat[at.face] * at.angle;
            corner.normal = normalize(sum, flat[i]);
        }
}

void Builder::round_off(int parts, float crease) {
    if (parts < 2) return;
    smooth(crease);
    // For each edge, a normal at each end that both of its sides agree on.
    struct Edge { Vec3 low, high; int sides = 0; bool sharp = false; };
    std::map<std::pair<Spot, Spot>, Edge> edges;
    const float least = std::cos(crease * pi / 180);
    for (const Face& face : faces_)
        for (int k = 0; k < 3; ++k) {
            const Corner &a = face.corners[k], &b = face.corners[(k + 1) % 3];
            const Spot sa(a.position), sb(b.position);
            const bool ordered = sa < sb;
            Edge& e = edges[ordered ? std::pair{sa, sb} : std::pair{sb, sa}];
            const Vec3 low = ordered ? a.normal : b.normal, high = ordered ? b.normal : a.normal;
            if (e.sides > 0 && (dot(normalize(e.low), low) < least || dot(normalize(e.high), high) < least)) e.sharp = true;
            e.low = e.low + low;
            e.high = e.high + high;
            ++e.sides;
        }
    std::vector<Face> out;
    out.reserve(faces_.size() * size_t(parts) * parts);
    for (const Face& face : faces_) {
        const auto& c = face.corners;
        // The two points of each edge's curve: near its first corner, near its second.
        std::array<std::array<Vec3, 2>, 3> curve;
        Vec3 sum;
        for (int k = 0; k < 3; ++k) {
            const Vec3 a = c[k].position, b = c[(k + 1) % 3].position;
            const Spot sa(a), sb(b);
            const bool ordered = sa < sb;
            const Edge& e = edges[ordered ? std::pair{sa, sb} : std::pair{sb, sa}];
            const bool straight = e.sharp || e.sides != 2;
            const auto bend = [&](Vec3 from, Vec3 to, Vec3 normal) {
                const Vec3 third = from + (to - from) * (1.0f / 3);
                if (straight) return third;
                const Vec3 n = normalize(normal);
                return third - n * (dot(to - from, n) / 3);
            };
            curve[k] = {bend(a, b, ordered ? e.low : e.high), bend(b, a, ordered ? e.high : e.low)};
            sum = sum + curve[k][0] + curve[k][1];
        }
        const Vec3 middle = sum * (1.0f / 6), corners = (c[0].position + c[1].position + c[2].position) * (1.0f / 3);
        const Vec3 inside = middle + (middle - corners) * 0.5f;
        const auto at = [&](int i, int j) {
            const float u = float(i) / parts, v = float(j) / parts, w = 1 - u - v; // of corners 1, 2, 0
            Corner r;
            r.position = c[0].position * (w * w * w) + c[1].position * (u * u * u) + c[2].position * (v * v * v) +
                curve[0][0] * (3 * w * w * u) + curve[0][1] * (3 * w * u * u) + curve[1][0] * (3 * u * u * v) + curve[1][1] * (3 * u * v * v) +
                curve[2][0] * (3 * v * v * w) + curve[2][1] * (3 * v * w * w) + inside * (6 * u * v * w);
            r.nearer = c[0].nearer;
            r.normal = normalize(c[0].normal * w + c[1].normal * u + c[2].normal * v, c[0].normal);
            r.texture = {c[0].texture.x * w + c[1].texture.x * u + c[2].texture.x * v, c[0].texture.y * w + c[1].texture.y * u + c[2].texture.y * v};
            for (int k = 0; k < 4; ++k)
                r.color[k] = uint8_t(std::lround(c[0].color[k] * w + c[1].color[k] * u + c[2].color[k] * v));
            return r;
        };
        for (int i = 0; i < parts; ++i)
            for (int j = 0; i + j < parts; ++j) {
                out.push_back({{at(i, j), at(i + 1, j), at(i, j + 1)}, face.material});
                if (i + j + 2 <= parts) out.push_back({{at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)}, face.material});
            }
    }
    faces_ = std::move(out);
}

std::vector<int> layers_of(std::span<const Flat> faces) {
    constexpr float apart = 0.04f, parallel = 0.995f; // metres, cosine
    constexpr int most = 8;
    struct Place { Vec3 middle, normal; float radius = 0; std::array<Vec3, 5> inner; };
    std::vector<Place> places(faces.size());
    std::vector<size_t> by_order(faces.size());
    for (size_t i = 0; i < faces.size(); ++i) {
        by_order[i] = i;
        const Flat& f = faces[i];
        Place& p = places[i];
        for (int c = 0; c < f.count; ++c) p.middle = p.middle + f.corners[c] * (1.0f / float(f.count));
        p.normal = normalize(cross(f.corners[1] - f.corners[0], f.corners[2] - f.corners[0]), {});
        p.inner.fill(p.middle);
        for (int c = 0; c < f.count; ++c) {
            p.radius = std::max(p.radius, length(f.corners[c] - p.middle));
            p.inner[c] = p.middle + (f.corners[c] - p.middle) * 0.85f; // a shared edge is no overlap
        }
    }
    std::ranges::stable_sort(by_order, {}, [&](size_t i) { return faces[i].order; });
    const auto covers = [&](size_t a, size_t b) { // some of b lies on a
        const Flat& f = faces[a];
        const Place& p = places[a];
        return std::ranges::any_of(places[b].inner, [&](Vec3 at) {
            if (std::abs(dot(at - p.middle, p.normal)) > apart) return false;
            for (int c = 0; c < f.count; ++c) {
                const Vec3 from = f.corners[c], to = f.corners[(c + 1) % f.count];
                if (dot(cross(to - from, at - from), p.normal) < 0) return false;
            }
            return true;
        });
    };
    std::vector<int> layers(faces.size());
    for (size_t i = 0; i < by_order.size(); ++i)
        for (size_t k = 0; k < i; ++k) {
            const size_t upper = by_order[i], under = by_order[k];
            if (layers[under] < layers[upper] || layers[under] >= most) continue;
            const Place &a = places[upper], &b = places[under];
            if (length(a.middle - b.middle) > a.radius + b.radius || dot(a.normal, b.normal) < parallel) continue;
            if (covers(under, upper) || covers(upper, under)) layers[upper] = layers[under] + 1;
        }
    return layers;
}

std::shared_ptr<Model> Builder::finish(float crease, float cell) {
    smooth(crease);
    const auto group = [&](const Face& f) {
        const Vec3 m = (f.corners[0].position + f.corners[1].position + f.corners[2].position) * (1.0f / 3);
        const auto part = [&](float v) { return cell > 0 ? int(std::floor(v / cell)) : 0; };
        return std::tuple(f.material, part(m.x), part(m.y));
    };
    std::stable_sort(faces_.begin(), faces_.end(), [&](const Face& a, const Face& b) { return group(a) < group(b); });

    auto model = std::make_shared<Model>(std::move(model_));
    const auto same = [](const Vertex& a, const Vertex& b) { return std::memcmp(&a, &b, sizeof(Vertex)) == 0; };
    const auto hash = [](const Vertex& v) {
        uint32_t words[sizeof(Vertex) / 4];
        std::memcpy(words, &v, sizeof v);
        uint64_t h = 1469598103934665603u;
        for (uint32_t w : words) h = (h ^ w) * 1099511628211u;
        return size_t(h ^ h >> 29);
    };
    std::unordered_map<Vertex, uint32_t, decltype(hash), decltype(same)> known(faces_.size() * 2, hash, same);
    for (size_t i = 0; i < faces_.size(); ++i) {
        const Face& face = faces_[i];
        if (i == 0 || group(face) != group(faces_[i - 1])) model->ranges.push_back({uint32_t(model->indices.size()), 0, face.material, {}, 0});
        for (const Corner& c : face.corners) {
            const Vertex v{c.position, pack_normal(c.normal, c.nearer), c.texture, c.color};
            const auto [found, added] = known.try_emplace(v, uint32_t(model->vertices.size()));
            if (added) model->vertices.push_back(v);
            model->indices.push_back(found->second);
        }
        model->ranges.back().count += 3;
    }
    for (Range& r : model->ranges) {
        Vec3 low{1e30f, 1e30f, 1e30f}, high{-1e30f, -1e30f, -1e30f};
        for (uint32_t i = r.first; i < r.first + r.count; ++i) {
            const Vec3 p = model->vertices[model->indices[i]].position;
            low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
            high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
        }
        r.middle = (low + high) * 0.5f;
        r.radius = length(high - low) * 0.5f;
    }
    for (const Vertex& v : model->vertices) {
        model->half = {std::max(model->half.x, std::abs(v.position.x)), std::max(model->half.y, std::abs(v.position.y)), std::max(model->half.z, std::abs(v.position.z))};
        model->radius = std::max(model->radius, length(v.position));
    }
    model->key = new_key();
    faces_.clear();
    model_ = {};
    return model;
}

namespace {
// A curve (along the axle, from it) turned around the y axis.
struct Lathe {
    Builder& builder;
    int steps;
    void operator()(std::span<const Vec2> profile, uint32_t material, std::array<uint8_t, 4> color = {255, 255, 255, 255}) const {
        for (size_t i = 0; i + 1 < profile.size(); ++i)
            for (int s = 0; s < steps; ++s) {
                const auto at = [&](size_t k, int step) {
                    const float angle = 2 * pi * float(step % steps) / float(steps);
                    return Corner{{std::cos(angle) * profile[k].y, profile[k].x, std::sin(angle) * profile[k].y}, {}, {float(step) / float(steps), float(k)}, color};
                };
                const Corner a = at(i, s), b = at(i, s + 1), c = at(i + 1, s + 1), d = at(i + 1, s);
                builder.triangle(a, c, b, material);
                builder.triangle(a, d, c, material);
            }
    }
};
// A bar between two places, `across` and `deep` wide, with its edges broken.
void bar(Builder& builder, uint32_t material, Vec3 from, Vec3 to, Vec3 across, float width_from, float width_to, float deep) {
    const Vec3 out{0, 1, 0};
    const auto ring = [&](Vec3 at, float width) {
        const Vec3 side = across * (width * 0.5f), lip = across * (width * 0.5f - deep * 0.25f);
        return std::array<Vec3, 6>{at - side - out * deep, at - side - out * (deep * 0.3f), at - lip, at + lip, at + side - out * (deep * 0.3f), at + side - out * deep};
    };
    const auto a = ring(from, width_from), b = ring(to, width_to);
    for (size_t i = 0; i < 5; ++i) {
        builder.triangle({a[i], {}, {}}, {a[i + 1], {}, {}}, {b[i + 1], {}, {}}, material);
        builder.triangle({a[i], {}, {}}, {b[i + 1], {}, {}}, {b[i], {}, {}}, material);
    }
}
}

std::shared_ptr<Model> make_wheel(const WheelShape& shape) {
    Builder builder;
    Material rubber;
    rubber.base = {0.018f, 0.018f, 0.02f, 1};
    rubber.roughness = 0.82f;
    rubber.surface = Surface::Rubber;
    const uint32_t tire = builder.material(rubber);
    Material alloy;
    alloy.base = {0.55f, 0.56f, 0.58f, 1};
    alloy.metallic = 1;
    alloy.roughness = 0.28f;
    alloy.clearcoat = 0.5f;
    alloy.surface = Surface::Metal;
    alloy.two_sided = true;
    const uint32_t rim = builder.material(alloy);
    Material steel = alloy;
    steel.base = {0.32f, 0.31f, 0.3f, 1};
    steel.roughness = 0.42f;
    steel.clearcoat = 0;
    steel.emission = {9.0f, 1.9f, 0.25f};
    steel.shines = Shines::Heat;
    const uint32_t disc = builder.material(steel);
    Material dark = rubber;
    dark.base = {0.01f, 0.01f, 0.011f, 1};
    const uint32_t barrel = builder.material(dark);

    const float r = shape.radius, w = shape.width * 0.5f, bead = r * 0.7f;
    const Lathe turn{builder, 48};
    // From the inner side over the tread to the outer, so that faces look out.
    const std::array<Vec2, 13> profile{{{-w * 0.72f, bead}, {-w * 0.94f, r * 0.77f}, {-w, r * 0.86f}, {-w * 0.95f, r * 0.94f}, {-w * 0.82f, r * 0.985f}, {-w * 0.5f, r},
        {0, r}, {w * 0.5f, r}, {w * 0.82f, r * 0.985f}, {w * 0.95f, r * 0.94f}, {w, r * 0.86f}, {w * 0.94f, r * 0.77f}, {w * 0.72f, bead}}};
    turn(profile, tire);
    const std::array<Vec2, 5> lip{{{w * 0.72f, bead}, {w * 0.8f, bead * 0.985f}, {w * 0.78f, bead * 0.95f}, {w * 0.6f, bead * 0.93f}, {w * 0.3f, bead * 0.91f}}};
    turn(lip, rim);
    const std::array<Vec2, 2> inside{{{w * 0.3f, bead * 0.91f}, {-w * 0.72f, bead * 0.93f}}};
    turn(inside, barrel);
    const std::array<Vec2, 2> back{{{-w * 0.7f, bead}, {-w * 0.7f, 0.0f}}};
    turn(std::array<Vec2, 2>{{back[1], back[0]}}, barrel); // closes it toward the car
    turn(std::array<Vec2, 2>{{back[0], {back[1].x + 0.001f, back[1].y}}}, barrel);
    const float disc_radius = bead * 0.78f;
    const std::array<Vec2, 4> plate{{{-w * 0.02f, disc_radius}, {w * 0.06f, disc_radius}, {w * 0.06f, disc_radius * 0.5f}, {w * 0.2f, disc_radius * 0.42f}}};
    turn(plate, disc);
    const std::array<Vec2, 5> hub{{{w * 0.2f, bead * 0.3f}, {w * 0.52f, bead * 0.27f}, {w * 0.62f, bead * 0.2f}, {w * 0.64f, bead * 0.1f}, {w * 0.64f, 0.0f}}};
    turn(hub, rim);

    const int spokes = std::clamp(shape.spokes, 3, 24);
    const float deep = w * 0.3f, step = 2 * pi / float(spokes), thick = std::min(bead * 0.11f, bead * step * 0.32f);
    for (int i = 0; i < spokes; ++i) {
        const auto at = [&](float angle, float distance, float out) { return Vec3{std::cos(angle) * distance, out, std::sin(angle) * distance}; };
        const float angle = float(i) * step;
        const auto side = [&](float a) { return Vec3{std::sin(a), 0, -std::cos(a)}; };
        const Vec3 inner = at(angle, bead * 0.2f, w * 0.58f);
        if (shape.split) {
            const Vec3 fork = at(angle, bead * 0.55f, w * 0.66f);
            bar(builder, rim, inner, fork, side(angle), thick * 1.5f, thick * 1.2f, deep);
            for (float turned : {-0.26f, 0.26f})
                bar(builder, rim, fork, at(angle + turned * step, bead * 0.95f, w * 0.7f), side(angle), thick * 0.75f, thick * 0.7f, deep);
        } else {
            bar(builder, rim, inner, at(angle, bead * 0.95f, w * 0.7f), side(angle), thick * 1.3f, thick * 0.85f, deep);
        }
    }
    return builder.finish(38, 0);
}
}
