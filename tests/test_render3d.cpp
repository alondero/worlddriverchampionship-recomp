// The arithmetic of the modern renderer: depth, what is in view, shadow
// cascades, meshes and the pictures of materials. No game, ROM or GPU.
#include "render3d_scene.h"
#include "render3d_dds.h"
#include "render3d_texture.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <random>
#include <set>
#include <string>
#include <tuple>

using namespace wdc::render3d;

namespace {
bool fail(const char* what, double value) {
    std::fprintf(stderr, "%s (%g)\n", what, value);
    return false;
}
Camera camera_toward(Vec3 position, Vec3 forward) {
    Camera c;
    c.position = position;
    c.forward = normalize(forward);
    c.left = normalize(cross({0, 0, 1}, c.forward));
    c.up = cross(c.forward, c.left);
    c.half_width = 0.9f;
    c.half_height = 0.5f;
    c.nearest = 0.1f;
    return c;
}

// Depth falls with every step away, also between 0.2 m and 20 km, in 32-bit floats.
bool depth() {
    const Camera c = camera_toward({100, -50, 3}, {1, 2, -0.1f});
    const Matrix4 m = view_projection(c);
    float before = 2;
    for (double distance = 0.2; distance <= 20000; distance *= 1.001) {
        const Vec4 p = project(m, c.position + c.forward * float(distance));
        const float z = p.z / p.w;
        if (!(z > 0 && z <= 1)) return fail("depth outside of 0 to 1 at metres", distance);
        if (!(z < before)) return fail("depth does not fall at metres", distance);
        before = z;
        if (std::fabs(c.nearest / z - distance) > distance * 0.002 + 0.001) return fail("depth does not give the distance back at metres", distance);
    }
    // At 2 km, half a metre still makes a difference.
    const auto device = [&](float d) { const Vec4 p = project(m, c.position + c.forward * d); return p.z / p.w; };
    if (!(device(2000) > device(2000.5f))) return fail("no difference between 2000 and 2000.5 m", 0);
    return true;
}

// The camera's own axes end up where the screen has them, mirrored or not.
bool screen() {
    Camera c = camera_toward({0, 0, 1}, {1, 0, 0});
    const auto at = [&](Vec3 p) { const Vec4 v = project(view_projection(c), p); return Vec2{v.x / v.w, v.y / v.w}; };
    const Vec3 left = c.position + c.forward * 10.0f + c.left * (9.0f), top = c.position + c.forward * 10.0f + c.up * 5.0f;
    if (std::fabs(at(left).x + 1) > 1e-4f || std::fabs(at(left).y) > 1e-4f) return fail("the left edge is not at -1", at(left).x);
    if (std::fabs(at(top).y - 1) > 1e-4f) return fail("the upper edge is not at 1", at(top).y);
    c.mirrored = true;
    if (std::fabs(at(left).x - 1) > 1e-4f) return fail("a mirrored view does not change sides", at(left).x);
    return true;
}

// A ball with any visible point is seen. One far outside of the view is not.
bool culling() {
    std::mt19937 random(7);
    std::uniform_real_distribution<float> place(-60, 60), size(0.1f, 12);
    const Camera c = camera_toward({0, 0, 0}, {1, 0.3f, 0.1f});
    const Matrix4 m = view_projection(c);
    const Frustum f = frustum(c);
    int seen = 0, culled = 0;
    for (int i = 0; i < 20000; ++i) {
        const Vec3 middle{place(random), place(random), place(random)};
        const float radius = size(random);
        bool visible = false;
        for (int k = 0; k < 40 && !visible; ++k) {
            const Vec3 p = middle + normalize({place(random), place(random), place(random)}) * (radius * float(k) / 40);
            const Vec4 v = project(m, p);
            visible = v.w > c.nearest && std::fabs(v.x) <= v.w && std::fabs(v.y) <= v.w;
        }
        const bool sees = f.sees(middle, radius);
        if (visible && !sees) return fail("something visible is culled, number", i);
        seen += sees;
        culled += !sees;
    }
    return (seen > 1000 && culled > 10000) || fail("culling keeps or drops nearly everything", seen);
}

// Together the cascades cover the view up to their end, and a step of the
// camera that is smaller than a texel leaves their texels where they were.
bool shadows() {
    const Vec3 sun = normalize({-0.8f, -0.6f, 0.2f});
    const Camera c = camera_toward({1000, -300, 5}, {0.3f, 1, -0.05f});
    constexpr float far = 220;
    constexpr uint32_t texels = 2048;
    const auto parts = cascades(c, sun, far, texels);
    if (std::fabs(parts.back().end - far) > 0.5f) return fail("the last cascade ends elsewhere", parts.back().end);
    float from = c.nearest;
    for (const Cascade& part : parts) {
        if (!(part.end > from)) return fail("a cascade ends before it starts", part.end);
        for (float d : {from, (from + part.end) / 2, part.end})
            for (float x : {-1.0f, 0.0f, 1.0f})
                for (float y : {-1.0f, 0.0f, 1.0f}) {
                    const Vec3 p = c.position + (c.forward + c.left * (x * c.half_width) + c.up * (y * c.half_height)) * d;
                    const Vec4 v = project(part.matrix, p);
                    if (std::fabs(v.x) > 1 || std::fabs(v.y) > 1 || v.z < 0 || v.z > 1) return fail("a visible place is outside of its cascade, metres away", d);
                }
        const Vec4 near = project(part.matrix, part.middle + sun * 5.0f), behind = project(part.matrix, part.middle - sun * 5.0f);
        if (!(near.z > behind.z)) return fail("depth does not rise toward the sun", near.z - behind.z);
        from = part.end;
    }
    Camera moved = c;
    moved.position = c.position + Vec3{0.37f, 0.21f, 0.05f};
    const auto after = cascades(moved, sun, far, texels);
    for (int i = 0; i < cascade_count; ++i) {
        const Vec3 p{1010, -250, 2};
        const Vec4 a = project(parts[i].matrix, p), b = project(after[i].matrix, p);
        for (float step : {(a.x - b.x) * texels / 2, (a.y - b.y) * texels / 2})
            if (std::fabs(step - std::round(step)) > 0.05f) return fail("a cascade moves by a part of a texel", step);
    }
    return true;
}

bool valid(const Model& model) {
    if (model.indices.empty() || model.indices.size() % 3) return fail("indices", double(model.indices.size()));
    for (uint32_t i : model.indices)
        if (i >= model.vertices.size()) return fail("an index has no vertex", i);
    for (const Vertex& v : model.vertices) {
        if (!std::isfinite(dot(v.position, {1, 1, 1})) || !std::isfinite(v.texture.x + v.texture.y)) return fail("a vertex is not a number", 0);
        const float l = std::sqrt(float(v.normal[0] * v.normal[0] + v.normal[1] * v.normal[1] + v.normal[2] * v.normal[2])) / 32767;
        if (std::fabs(l - 1) > 0.02f) return fail("a normal has another length than 1", l);
    }
    uint32_t next = 0;
    for (const Range& r : model.ranges) {
        if (r.first != next || r.count % 3 || r.material >= model.materials.size()) return fail("ranges", r.first);
        for (uint32_t i = r.first; i < r.first + r.count; ++i)
            if (length(model.vertices[model.indices[i]].position - r.middle) > r.radius * 1.001f + 1e-4f) return fail("a corner is outside of its range's ball", i);
        next = r.first + r.count;
    }
    return next == model.indices.size() || fail("ranges leave triangles out", next);
}

// A box: sharp edges stay sharp, flat faces flat, equal corners are shared, and a
// triangle without area disappears.
bool meshes() {
    Builder b;
    const uint32_t m = b.material({});
    const auto side = [&](Vec3 middle, Vec3 u, Vec3 v) {
        const Corner a{middle - u - v, {}, {0, 0}}, c{middle + u - v, {}, {1, 0}}, d{middle + u + v, {}, {1, 1}}, e{middle - u + v, {}, {0, 1}};
        b.triangle(a, c, d, m);
        b.triangle(a, d, e, m);
    };
    side({1, 0, 0}, {0, 1, 0}, {0, 0, 1});
    side({-1, 0, 0}, {0, 0, 1}, {0, 1, 0});
    side({0, 1, 0}, {0, 0, 1}, {1, 0, 0});
    side({0, -1, 0}, {1, 0, 0}, {0, 0, 1});
    side({0, 0, 1}, {1, 0, 0}, {0, 1, 0});
    side({0, 0, -1}, {0, 1, 0}, {1, 0, 0});
    b.triangle({{0, 0, 0}, {}, {}}, {{1, 1, 1}, {}, {}}, {{2, 2, 2}, {}, {}}, m);
    const auto box = b.finish(40, 0);
    if (!valid(*box)) return false;
    if (box->indices.size() != 36) return fail("a box has other than 12 triangles", double(box->indices.size()) / 3);
    if (box->vertices.size() != 24) return fail("a box has other than 24 vertices", double(box->vertices.size()));
    for (size_t i = 0; i < box->indices.size(); i += 3) {
        const auto p = [&](size_t k) { return box->vertices[box->indices[i + k]]; };
        const Vec3 face = normalize(cross(p(1).position - p(0).position, p(2).position - p(0).position));
        if (dot(face, p(0).position) < 0.5f) return fail("a side of the box looks inward", double(i));
        for (size_t k = 0; k < 3; ++k)
            if (dot(face, unpack_normal(p(k).normal)) < 0.999f) return fail("a sharp edge was smoothed", double(i));
    }
    if (std::fabs(box->half.x - 1) > 1e-6f || std::fabs(box->radius - std::sqrt(3.0f)) > 1e-4f) return fail("the box's size", box->radius);

    const auto wheel = make_wheel({});
    if (!valid(*wheel)) return false;
    return std::fabs(wheel->half.x - WheelShape{}.radius) < 0.01f || fail("the wheel's radius", wheel->half.x);
}

// A closed octahedron that is rounded stays closed, grows outward and has round normals.
bool rounding() {
    Builder b;
    const uint32_t m = b.material({});
    for (float x : {-1.0f, 1.0f})
        for (float y : {-1.0f, 1.0f})
            for (float z : {-1.0f, 1.0f}) {
                const Corner a{{x, 0, 0}, {x, 0, 0}, {}}, c{{0, y, 0}, {0, y, 0}, {}}, d{{0, 0, z}, {0, 0, z}, {}};
                if (x * y * z > 0) b.triangle(a, c, d, m);
                else b.triangle(a, d, c, m);
            }
    b.round_off(6, 170);
    const auto ball = b.finish(170, 0);
    if (!valid(*ball)) return false;
    if (ball->indices.size() != 8 * 36 * 3) return fail("rounding gives another number of triangles", double(ball->indices.size()) / 3);
    using Place = std::tuple<int, int, int>;
    const auto place = [&](uint32_t i) { const Vec3 p = ball->vertices[i].position; return Place(int(std::lround(p.x * 4096)), int(std::lround(p.y * 4096)), int(std::lround(p.z * 4096))); };
    std::map<std::pair<Place, Place>, int> edges;
    for (size_t i = 0; i < ball->indices.size(); i += 3)
        for (size_t k = 0; k < 3; ++k) ++edges[{place(ball->indices[i + k]), place(ball->indices[i + (k + 1) % 3])}];
    for (const auto& [edge, count] : edges)
        if (edges.find({edge.second, edge.first}) == edges.end()) return fail("rounding opens a gap", count);
    for (const Vertex& v : ball->vertices) {
        const float r = length(v.position);
        // Flat, the middle of a side is at 0.58.
        if (r < 0.76f || r > 1.06f) return fail("the rounded shape is no ball, radius", r);
    }
    return true;
}

// A 16-bit texture of one half red, one half see-through, through the same
// commands as the ROM's materials: SetTImage, SetTile, LoadBlock, SetTile, SetTileSize.
bool materials() {
    std::vector<uint8_t> memory(0x1000);
    for (uint32_t y = 0; y < 8; ++y)
        for (uint32_t x = 0; x < 8; ++x) {
            const uint16_t texel = x < 4 ? 0xF801 : 0x0000;
            // Odd rows of a block have their words changed over.
            const uint32_t at = (y * 8 + (y & 1 ? x ^ 2 : x)) * 2;
            memory[at] = uint8_t(texel >> 8);
            memory[at + 1] = uint8_t(texel);
        }
    const std::vector<Command> lists{{0xEF0C2CF0, 0x00552078 | 0x1000}, {0xFCFFFFFF, 0xFFFCF279}, {0xFD100000, 0}, {0xF5100000, 0x07000000}, {0xF3000000, 0x0703F000},
        {0xF5100400, 0x00080200 | 3 << 14 | 3 << 4}, {0xF2000000, 0x0001C01C}};
    const Decoded d = decode_material(lists, [&](uint32_t at) { return at < memory.size() ? memory[at] : uint8_t(0); });
    if (d.image.width != 8 || d.image.height != 8 || d.tile_width != 8) return fail("the decoded size", d.image.width);
    if (d.blend != Blend::CutOut) return fail("a coverage by alpha mode is not a cut-out", double(d.blend));
    for (uint32_t y = 0; y < 8; ++y)
        for (uint32_t x = 0; x < 8; ++x) {
            const uint8_t* p = &d.image.pixels[(y * 8 + x) * 4];
            if (x < 4 ? !(p[0] == 255 && p[1] == 0 && p[3] == 255) : p[3] != 0) return fail("a decoded texel, number", y * 8 + x);
        }
    return true;
}

// The road's kind of material: tile 0 is a grain, tile 1 the picture, moved by three texels.
bool details() {
    std::vector<uint8_t> memory(0x1000);
    for (uint32_t i = 0; i < 8 * 8; ++i) { // rows are equal, so changed halves are as well
        memory[i] = i % 4 == 0 ? 200 : 100;     // the picture
        memory[64 + i] = i & 1 ? 120 : 40;      // the grain
    }
    const std::vector<Command> lists{{0xEF000000 | 1 << 20 | 2 << 17 | 1 << 16, 0}, {0xFD100000, 0}, {0xF5100000, 0x07000000}, {0xF3000000, 0x0703F000},
        {0xF5880208, 3 << 14 | 13 << 10 | 3 << 4 | 13}, {0xF5880200, 1 << 24 | 3 << 14 | 15 << 10 | 3 << 4 | 15}, {0xF200C000, 1 << 24 | 0x2801C}};
    const Decoded d = decode_material(lists, [&](uint32_t at) { return at < memory.size() ? memory[at] : uint8_t(0); });
    if (d.tile_width != 8 || d.detail_scale != 4 || d.detail.width != 8) return fail("the detail's scale", d.detail_scale);
    for (uint32_t x = 0; x < 8; ++x)
        if (d.image.pixels[x * 4] != (x % 4 == 3 ? 200 : 100)) return fail("a texel of a picture that moved, number", x);
    Image large = enlarge(d.image, 4);
    const Image before = large;
    add_detail(large, d);
    double change = 0, sum = 0;
    for (size_t i = 0; i < large.pixels.size(); i += 4) {
        const int by = int(large.pixels[i]) - int(before.pixels[i]);
        change += std::abs(by);
        sum += by;
    }
    if (change < 1000 || std::abs(sum) > change / 50) return fail("the grain changes the mean by", sum);
    return true;
}

// A pack's picture takes the texels' place at its own size, and the coordinates stay.
bool replacements() {
    std::vector<uint8_t> memory(0x1000, 0xFF);
    const std::vector<Command> lists{{0xFD100000, 0}, {0xF5100000, 0x07000000}, {0xF3000000, 0x0703F000},
        {0xF5100400, 0x00080200 | 3 << 14 | 3 << 4}, {0xF2000000, 0x0001C01C}};
    Image other;
    other.width = 32;
    other.height = 16;
    for (uint32_t i = 0; i < 32 * 16; ++i) other.pixels.insert(other.pixels.end(), {uint8_t(i), 100, 50, 255});
    Loaded seen;
    const auto given = std::make_shared<const Image>(other);
    const Decoded d = decode_material(lists, [&](uint32_t at) { return at < memory.size() ? memory[at] : uint8_t(0); },
        [&](const Loaded& l) { seen = l; return Replacement{given, given, nullptr}; });
    if (seen.width != 8 || seen.height != 8 || seen.size != 2 || seen.line != 2) return fail("what a pack is asked for", seen.width);
    if (!d.replaced || d.image.width != 32 || d.image.height != 16 || d.tile_width != 8) return fail("the size with a replacement", d.image.width);
    if (d.image.pixels != other.pixels) return fail("a replacement changed", 0);
    if (!d.normal || d.normal->width != 32 || d.surface) return fail("a pack's normal map", 0);
    // The same tile mirrored across: the picture turns over, and its normals lean back.
    auto mirrored = lists;
    mirrored[3].second = (mirrored[3].second & ~(1u << 9)) | 1 << 8; // does not clamp, mirrors
    const Decoded m = decode_material(mirrored, [](uint32_t) { return uint8_t(0xFF); }, [&](const Loaded&) { return Replacement{given, given, nullptr}; });
    if (m.image.width != 64 || m.tile_width != 16 || m.image.pixels[63 * 4] != other.pixels[0]) return fail("a mirrored replacement", m.image.width);
    if (m.normal->pixels[63 * 4] != 255 - other.pixels[0] || m.normal->pixels[63 * 4 + 1] != other.pixels[1]) return fail("a mirrored normal", m.normal->pixels[63 * 4]);
    // It still mirrors when it clamps, but only after four of the picture.
    auto later = mirrored;
    later[3].second |= 1 << 9;
    later[4].second = 31 << 14 | 0x1C;
    const Decoded l = decode_material(later, [](uint32_t) { return uint8_t(0xFF); });
    if (!l.repeats_x || l.repeats_y || l.tile_width != 16) return fail("a tile that clamps after its repetitions", l.tile_width);
    const ImageRef dark = follow_palette(other, {0.1f, 0.2f, 0.1f});
    if (std::abs(int(dark->pixels[1]) - 51) > 1 || dark->pixels[3] != 255) return fail("the mean color of a palette", dark->pixels[1]);
    return true;
}

bool dds() {
    std::vector<uint8_t> file(128 + 8);
    const auto put = [&](size_t at, uint32_t v) { for (int i = 0; i < 4; ++i) file[at + i] = uint8_t(v >> i * 8); };
    std::memcpy(file.data(), "DDS ", 4);
    put(4, 124), put(12, 3), put(16, 4), put(80, 4);
    std::memcpy(&file[84], "DXT1", 4);
    // Red and blue, the first row red, the second blue, the third their third parts.
    file[128] = 0x00, file[129] = 0xF8, file[130] = 0x1F, file[131] = 0x00;
    file[132] = 0x00, file[133] = 0x55, file[134] = 0xAA;
    std::string problem;
    const auto made = read_dds(file, problem);
    if (!made || made->width != 4 || made->height != 3) return fail("a BC1 picture was refused", 0);
    const uint8_t expected[3][4] = {{255, 0, 0, 255}, {0, 0, 255, 255}, {170, 0, 85, 255}};
    for (size_t y = 0; y < 3; ++y)
        if (std::memcmp(&made->pixels[y * 16], expected[y], 4)) return fail("a BC1 row", double(y));
    for (size_t size = 0; size < file.size(); ++size)
        if (read_dds(std::span(file).first(size), problem)) return fail("a cut off file was read", double(size));
    put(12, 16384), put(16, 16384);     // its size says a gigabyte, which has to be there first
    if (read_dds(file, problem) || problem != "It is cut off") return fail("a large file without its data", 0);
    if (read_picture({}, problem)) return fail("an empty picture was read", 0);
    put(16, 1u << 30);
    if (read_dds(file, problem)) return fail("a huge file was read", 0);
    // Mode 6: one pair of ends with 7 bits and a last one each, white and clear black.
    uint8_t block[16]{}, texels[64];
    const auto bits = [&, at = 0](uint32_t value, int count) mutable { for (int i = 0; i < count; ++i, ++at) block[at / 8] |= uint8_t((value >> i & 1) << at % 8); };
    auto write = bits;
    write(0x40, 7);
    for (int c = 0; c < 4; ++c) write(127, 7), write(0, 7);
    write(1, 1), write(0, 1);
    write(0, 3);
    for (int i = 1; i < 16; ++i) write(uint32_t(i), 4);
    decode_bc7(block, texels);
    if (texels[0] != 255 || texels[3] != 255 || texels[60] != 0 || texels[63] != 0) return fail("the ends of a BC7 block", texels[0]);
    if (texels[4] != uint8_t((60 * 255 + 32) >> 6)) return fail("a BC7 texel between", texels[4]);
    return true;
}

// Markings count as lying on the road, whatever order the faces come in.
bool layers() {
    const auto quad = [](float x, float y, float size, float z, int order) {
        return Flat{{Vec3{x, y, z}, Vec3{x + size, y, z}, Vec3{x + size, y + size, z}, Vec3{x, y + size, z}}, 4, order};
    };
    std::vector<Flat> faces{quad(2, 2, 1, 0, -44), quad(0, 0, 10, 0, -64), quad(10, 0, 10, 0, -44), quad(2.2f, 2.2f, 0.2f, 0.01f, -40), quad(3, 6, 1, 0.5f, -40)};
    std::swap(faces[4].corners[1], faces[4].corners[3]); // and one that faces down
    const std::vector<int> expected{1, 0, 0, 2, 0};
    const auto made = layers_of(faces);
    for (size_t i = 0; i < expected.size(); ++i)
        if (made[i] != expected[i]) return fail("the layer of a face, number", double(i));
    return true;
}

// Enlarging keeps flat color and the picture's mean. Smaller levels keep a cut-out's share.
bool pictures() {
    Image i;
    i.width = i.height = 32;
    i.pixels.resize(32 * 32 * 4);
    std::mt19937 random(3);
    for (uint32_t k = 0; k < 32 * 32; ++k) {
        const uint32_t x = k % 32, y = k / 32;
        const int dx = int(x % 16) - 8, dy = int(y % 16) - 8;
        const bool leaf = dx * dx + 3 * dy * dy < 60;
        const uint8_t v[4] = {40, 160, 60, uint8_t(leaf ? 255 : 0)};
        std::memcpy(&i.pixels[k * 4], v, 4);
    }
    const Image large = enlarge(i, 4);
    if (large.width != 128 || large.height != 128) return fail("the enlarged size", large.width);
    for (size_t k = 0; k < large.pixels.size(); k += 4)
        if (large.pixels[k + 3] > 128 && (std::abs(large.pixels[k] - 40) > 2 || std::abs(large.pixels[k + 1] - 160) > 2)) return fail("one color became another", large.pixels[k]);
    const auto levels = mip_levels(i, true);
    if (levels.size() != 6 || levels.back().width != 1) return fail("the number of levels", double(levels.size()));
    const auto share = [](const Image& m) {
        int passed = 0;
        for (size_t k = 3; k < m.pixels.size(); k += 4) passed += m.pixels[k] >= 128;
        return double(passed) / double(m.pixels.size() / 4);
    };
    for (size_t k = 1; k < 4; ++k)
        if (std::fabs(share(levels[k]) - share(levels[0])) > 0.15) return fail("leaves vanish with distance, level", double(k));
    for (float v = 0; v <= 1; v += 1.0f / 64)
        if (std::fabs(linear_to_srgb(srgb_to_linear(v)) - v) > 1e-4f) return fail("sRGB does not come back", v);
    return true;
}
}

int main() {
    const std::pair<const char*, bool (*)()> cases[] = {{"depth", depth}, {"screen", screen}, {"culling", culling}, {"shadows", shadows}, {"meshes", meshes},
        {"rounding", rounding}, {"materials", materials}, {"replacements", replacements}, {"dds", dds}, {"layers", layers}, {"details", details}, {"pictures", pictures}};
    bool passed = true;
    for (const auto& [name, run] : cases)
        if (!run()) {
            std::fprintf(stderr, "%s failed\n", name);
            passed = false;
        }
    return passed ? 0 : 1;
}
