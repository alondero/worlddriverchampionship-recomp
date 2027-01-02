#include "render3d_texture.h"
#include <algorithm>
#include <cmath>

namespace wdc::render3d {
namespace {
constexpr uint32_t tmem_bytes = 4096;
constexpr uint32_t palette_start = 2048;

struct Tile {
    uint32_t format = 0, size = 0, line = 0, start = 0, palette = 0;
    uint32_t mask_s = 0, mask_t = 0, shift_s = 0, shift_t = 0;
    bool clamp_s = false, clamp_t = false, mirror_s = false, mirror_t = false;
    uint32_t left = 0, top = 0, right = 0, bottom = 0; // quarter texels
};
struct Color { float r = 0, g = 0, b = 0, a = 0; };

struct Rdp {
    const Memory& memory;
    std::array<uint8_t, tmem_bytes> tmem{};
    std::array<Tile, 8> tiles{};
    uint32_t source = 0, source_size = 0;
    uint64_t combiner = 0;
    uint32_t mode_high = 0, mode_low = 0;
    Color primitive{1, 1, 1, 1}, environment{1, 1, 1, 1};
    bool textured = false;

    void load_block(uint32_t first, uint32_t second) {
        const Tile& tile = tiles[second >> 24 & 7];
        const uint32_t texels = (second >> 12 & 0xFFF) + 1, step = second & 0xFFF;
        const uint32_t bytes = ((texels << source_size) + 1) / 2;
        const uint32_t from = source + (((first >> 12 & 0xFFF) << source_size) + 1) / 2;
        uint32_t line = 0;
        for (uint32_t i = 0; i < bytes; ++i) {
            if (i % 8 == 0 && i != 0) line += step;
            // Odd lines have the halves of each 8 bytes changed over.
            const uint32_t swap = (line >> 11 & 1) != 0 ? 4 : 0;
            tmem[(tile.start * 8 + (i ^ swap)) % tmem_bytes] = memory(from + i);
        }
        textured = true;
    }
    void load_palette(uint32_t first, uint32_t second) {
        const Tile& tile = tiles[second >> 24 & 7];
        const uint32_t low = first >> 14 & 0x3FF, high = second >> 14 & 0x3FF;
        for (uint32_t i = low; i <= high && i < low + 256; ++i)
            for (uint32_t copy = 0; copy < 4; ++copy)
                for (uint32_t byte = 0; byte < 2; ++byte)
                    tmem[(tile.start * 8 + (i - low) * 8 + copy * 2 + byte) % tmem_bytes] = memory(source + i * 2 + byte);
    }
    void run(Command c) {
        switch (c.first >> 24) {
        case 0xFD:
            source = c.second & 0xFFFFFF;
            source_size = c.first >> 19 & 3;
            break;
        case 0xF5: {
            Tile& t = tiles[c.second >> 24 & 7];
            t.format = c.first >> 21 & 7;
            t.size = c.first >> 19 & 3;
            t.line = c.first >> 9 & 0x1FF;
            t.start = c.first & 0x1FF;
            t.palette = c.second >> 20 & 0xF;
            t.clamp_t = c.second >> 19 & 1;
            t.mirror_t = c.second >> 18 & 1;
            t.mask_t = c.second >> 14 & 0xF;
            t.shift_t = c.second >> 10 & 0xF;
            t.clamp_s = c.second >> 9 & 1;
            t.mirror_s = c.second >> 8 & 1;
            t.mask_s = c.second >> 4 & 0xF;
            t.shift_s = c.second & 0xF;
            break;
        }
        case 0xF2: {
            Tile& t = tiles[c.second >> 24 & 7];
            t.left = c.first >> 12 & 0xFFF;
            t.top = c.first & 0xFFF;
            t.right = c.second >> 12 & 0xFFF;
            t.bottom = c.second & 0xFFF;
            break;
        }
        case 0xF3: load_block(c.first, c.second); break;
        case 0xF0: load_palette(c.first, c.second); break;
        case 0xFC: combiner = uint64_t(c.first & 0xFFFFFF) << 32 | c.second; break;
        case 0xEF: mode_high = c.first & 0xFFFFFF; mode_low = c.second; break;
        case 0xFA: primitive = color(c.second); break;
        case 0xFB: environment = color(c.second); break;
        default: break;
        }
    }
    static Color color(uint32_t rgba) {
        const auto channel = [&](int shift) { return float(rgba >> shift & 0xFF) / 255; };
        return {channel(24), channel(16), channel(8), channel(0)};
    }
    static Color rgba16(uint32_t v) {
        return {float(v >> 11 & 31) / 31, float(v >> 6 & 31) / 31, float(v >> 1 & 31) / 31, float(v & 1)};
    }

    // x and y are inside the tile's picture.
    Color texel(const Tile& t, uint32_t x, uint32_t y) const {
        const uint32_t swap = y & 1 ? 4 : 0, line = t.start * 8 + y * t.line * 8;
        const auto byte = [&](uint32_t at) { return uint32_t(tmem[((line + at) ^ swap) % tmem_bytes]); };
        const auto half = [&](uint32_t at) { return byte(at) << 8 | byte(at + 1); };
        const auto entry = [&](uint32_t index) {
            const uint32_t at = palette_start + index * 8, v = uint32_t(tmem[at]) << 8 | tmem[at + 1];
            if ((mode_high >> 14 & 3) == 3) { // IA16
                const float i = float(v >> 8) / 255;
                return Color{i, i, i, float(v & 0xFF) / 255};
            }
            return rgba16(v);
        };
        const uint32_t raw = t.size == 0 ? (byte(x / 2) >> (x & 1 ? 0 : 4) & 0xF) : t.size == 1 ? byte(x) : 0;
        const bool palette = mode_high >> 15 & 1;
        if (palette && t.size == 0) return entry(t.palette * 16 + raw);
        if (palette && t.size == 1) return entry(raw);
        const auto grey = [](float i, float a) { return Color{i, i, i, a}; };
        switch (t.size) {
        case 0:
            if (t.format == 3) return grey(float(raw >> 1) / 7, float(raw & 1));
            return grey(float(raw) / 15, float(raw) / 15);
        case 1:
            if (t.format == 3) return grey(float(raw >> 4) / 15, float(raw & 15) / 15);
            return grey(float(raw) / 255, float(raw) / 255);
        case 2: {
            const uint32_t v = half(x * 2);
            if (t.format == 3) return grey(float(v >> 8) / 255, float(v & 0xFF) / 255);
            return rgba16(v);
        }
        default: {
            const uint32_t at = line + x * 2;
            const auto high = [&](uint32_t offset) { return tmem[(((at + offset) ^ swap) % palette_start) + palette_start]; };
            return {float(byte(x * 2)) / 255, float(byte(x * 2 + 1)) / 255, float(high(0)) / 255, float(high(1)) / 255};
        }
        }
    }

    // (a - b) * c + d of one cycle, for color and for alpha.
    Color cycle(int number, Color before, Color texel0, Color shade) const {
        const auto bits = [&](int high, int count) { return uint32_t(combiner >> (high - count + 1)) & ((1u << count) - 1); };
        const bool second = number == 1;
        const uint32_t a = second ? bits(40, 4) : bits(55, 4), c = second ? bits(36, 5) : bits(51, 5);
        const uint32_t b = second ? bits(27, 4) : bits(31, 4), d = second ? bits(8, 3) : bits(17, 3);
        const uint32_t aa = second ? bits(23, 3) : bits(46, 3), ac = second ? bits(20, 3) : bits(43, 3);
        const uint32_t ab = second ? bits(5, 3) : bits(14, 3), ad = second ? bits(2, 3) : bits(11, 3);
        const auto common = [&](uint32_t n, float one) -> Color {
            switch (n) {
            case 0: return before;
            case 1: case 2: return texel0;
            case 3: return primitive;
            case 4: return shade;
            case 5: return environment;
            case 6: return {one, one, one, one};
            default: return {};
            }
        };
        const auto factor = [&](uint32_t n) -> Color {
            const auto grey = [](float v) { return Color{v, v, v, v}; };
            switch (n) {
            case 0: case 1: case 2: case 3: case 4: case 5: return common(n, 0);
            case 7: return grey(before.a);
            case 8: case 9: return grey(texel0.a);
            case 10: return grey(primitive.a);
            case 11: return grey(shade.a);
            case 12: return grey(environment.a);
            default: return {};
            }
        };
        const Color x = common(a, 1), y = b < 6 ? common(b, 0) : Color{}, z = factor(c), w = common(d, 1);
        const float xa = common(aa, 1).a, ya = common(ab, 1).a, wa = common(ad, 1).a;
        const float za = ac == 0 || ac >= 6 ? 0.0f : common(ac, 0).a; // no level of detail: the nearest
        const auto keep = [](float v) { return std::clamp(v, 0.0f, 1.0f); };
        return {keep((x.r - y.r) * z.r + w.r), keep((x.g - y.g) * z.g + w.g), keep((x.b - y.b) * z.b + w.b), keep((xa - ya) * za + wa)};
    }
    Color combine(Color texel0, Color shade) const {
        const bool two_cycles = (mode_high >> 20 & 3) == 1;
        // One cycle is the second of a pair of equal ones.
        Color result = cycle(two_cycles ? 0 : 1, {}, texel0, shade);
        return two_cycles ? cycle(1, result, texel0, shade) : result;
    }
};

uint8_t byte(float v) { return uint8_t(std::clamp(v, 0.0f, 1.0f) * 255 + 0.5f); }
int wrapped(int i, int count, bool wrap) { return wrap ? (i % count + count) % count : std::clamp(i, 0, count - 1); }
}

float srgb_to_linear(float v) { return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); }
float linear_to_srgb(float v) { return v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - 0.055f; }

ImageRef follow_palette(const Image& image, const std::array<float, 3>& mean) {
    std::array<double, 3> sum{};
    double weight = 0;
    for (size_t i = 0; i + 3 < image.pixels.size(); i += 4) {
        const double a = image.pixels[i + 3];
        for (size_t c = 0; c < 3; ++c) sum[c] += a * image.pixels[i + c] / 255;
        weight += a;
    }
    if (weight == 0) return std::make_shared<const Image>(image);
    Image out = image;
    std::array<std::array<uint8_t, 256>, 3> made;
    for (size_t c = 0; c < 3; ++c) {
        const float factor = std::clamp(mean[c] / std::max(float(sum[c] / weight), 1.0f / 255), 0.0f, 4.0f);
        for (size_t v = 0; v < 256; ++v) made[c][v] = byte(float(v) / 255 * factor);
    }
    for (size_t i = 0; i + 3 < out.pixels.size(); i += 4)
        for (size_t c = 0; c < 3; ++c) out.pixels[i + c] = made[c][out.pixels[i + c]];
    return std::make_shared<const Image>(std::move(out));
}

// A tile that mirrors is a picture twice as large that only repeats. A normal
// leans the other way on the other side.
static ImageRef unfolded(const ImageRef& from, bool mirror_x, bool mirror_y, bool wrap_x, bool wrap_y, bool normals) {
    if (!from || from->pixels.empty()) return nullptr;
    Image out;
    out.linear = true;
    out.wrap_x = wrap_x;
    out.wrap_y = wrap_y;
    out.width = from->width * (mirror_x ? 2 : 1);
    out.height = from->height * (mirror_y ? 2 : 1);
    out.pixels.resize(size_t(out.width) * out.height * 4);
    for (uint32_t y = 0; y < out.height; ++y)
        for (uint32_t x = 0; x < out.width; ++x) {
            const bool over_x = x >= from->width, over_y = y >= from->height;
            const uint32_t fx = over_x ? out.width - 1 - x : x, fy = over_y ? out.height - 1 - y : y;
            const uint8_t* p = &from->pixels[(size_t(fy) * from->width + fx) * 4];
            uint8_t* to = &out.pixels[(size_t(y) * out.width + x) * 4];
            std::copy(p, p + 4, to);
            if (normals && over_x) to[0] = uint8_t(255 - to[0]);
            if (normals && over_y) to[1] = uint8_t(255 - to[1]);
        }
    return std::make_shared<const Image>(std::move(out));
}

Decoded decode_material(std::span<const Command> commands, const Memory& memory, const Replace& replace) {
    Rdp rdp{memory};
    rdp.tiles[6].start = palette_start / 8; // the game sets this one once: palettes load through it
    for (const Command& c : commands) rdp.run(c);

    Decoded out;
    constexpr uint32_t alpha_compare = 0x1, coverage_times_alpha = 0x1000, force_blend = 0x4000;
    out.blend = rdp.mode_low & force_blend ? Blend::Translucent : rdp.mode_low & (coverage_times_alpha | alpha_compare) ? Blend::CutOut : Blend::Opaque;

    // In the detail mode tile 0 is a grain and the picture itself is tile 1. The mode
    // has no effect without levels of detail.
    const bool levels = rdp.mode_high >> 16 & 1, detailed = levels && (rdp.mode_high >> 17 & 3) == 2;
    const Tile& tile = rdp.tiles[detailed ? 1 : 0];
    // A list that only loads leaves the set-up's combiner at nothing: the texel itself.
    const bool combines = rdp.combiner != 0;
    uint32_t width = 1, height = 1;
    if (rdp.textured) {
        const auto extent = [](uint32_t from, uint32_t to, uint32_t mask, bool clamps) {
            const uint32_t size = ((to - from) & 0xFFF) / 4 + 1;
            return mask == 0 || (clamps && size < 1u << mask) ? size : 1u << mask;
        };
        width = std::clamp(extent(tile.left, tile.right, tile.mask_s, tile.clamp_s), 1u, 1024u);
        height = std::clamp(extent(tile.top, tile.bottom, tile.mask_t, tile.clamp_t), 1u, 1024u);
        out.tile_width = width;
        out.tile_height = height;
        // A tile that clamps may do so only after some repetitions; nothing reaches beyond those.
        const auto repeats = [](uint32_t from, uint32_t to, uint32_t mask, bool clamps) { return mask != 0 && (!clamps || ((to - from) & 0xFFF) / 4 + 1 > 1u << mask); };
        out.repeats_x = repeats(tile.left, tile.right, tile.mask_s, tile.clamp_s);
        out.repeats_y = repeats(tile.top, tile.bottom, tile.mask_t, tile.clamp_t);
        // A picture that repeats takes the whole texels itself, as this is how the game moves one.
        constexpr uint32_t whole = ~3u;
        out.offset_x = 0.5f - float(out.repeats_x ? tile.left & ~whole : tile.left) / 4;
        out.offset_y = 0.5f - float(out.repeats_y ? tile.top & ~whole : tile.top) / 4;
    }
    Replacement found;
    if (replace && rdp.textured)
        found = replace({rdp.tmem.data(), tile.format, tile.size, tile.line, tile.start, tile.palette, rdp.mode_high & 0xC000, width, height});
    const ImageRef& other = found.color;
    if (other && !other->pixels.empty()) {
        out.replaced = true;
        width = other->width;
        height = other->height;
    }
    const bool mirror_x = out.repeats_x && tile.mirror_s && rdp.textured, mirror_y = out.repeats_y && tile.mirror_t && rdp.textured;
    Image& image = out.image;
    image.width = mirror_x ? width * 2 : width;
    image.height = mirror_y ? height * 2 : height;
    if (mirror_x) out.tile_width *= 2;
    if (mirror_y) out.tile_height *= 2;
    image.wrap_x = out.repeats_x;
    image.wrap_y = out.repeats_y;
    out.normal = unfolded(found.normal, mirror_x, mirror_y, image.wrap_x, image.wrap_y, true);
    out.surface = unfolded(found.surface, mirror_x, mirror_y, image.wrap_x, image.wrap_y, false);
    image.pixels.resize(size_t(image.width) * image.height * 4);
    const auto moved = [](bool repeats, uint32_t by, uint32_t size, uint32_t texels) { return repeats && texels != 0 ? by / 4 % texels * (size / texels) : 0u; };
    const uint32_t right = moved(out.repeats_x, tile.left, image.width, out.tile_width), down = moved(out.repeats_y, tile.top, image.height, out.tile_height);
    out.uses_shade = false;
    for (uint32_t y = 0; y < image.height; ++y)
        for (uint32_t x = 0; x < image.width; ++x) {
            const uint32_t from_x = (x + image.width - right) % image.width, from_y = (y + image.height - down) % image.height;
            const uint32_t tx = from_x < width ? from_x : 2 * width - 1 - from_x, ty = from_y < height ? from_y : 2 * height - 1 - from_y;
            const auto replaced = [&] {
                const uint8_t* p = &other->pixels[(size_t(ty) * width + tx) * 4];
                return Color{float(p[0]) / 255, float(p[1]) / 255, float(p[2]) / 255, float(p[3]) / 255};
            };
            const Color texel = out.replaced ? replaced() : rdp.textured ? rdp.texel(tile, tx, ty) : Color{1, 1, 1, 1};
            Color c = texel;
            if (combines) {
                c = rdp.combine(texel, {1, 1, 1, 1});
                const Color dark = out.uses_shade ? c : rdp.combine(texel, {0, 0, 0, 1});
                if (std::abs(c.r - dark.r) + std::abs(c.g - dark.g) + std::abs(c.b - dark.b) > 1e-4f) out.uses_shade = true;
                // A combiner that ignores the texel's alpha still has the coverage follow it.
                if (out.blend == Blend::Opaque) c.a = 1;
            }
            uint8_t* to = &image.pixels[(size_t(y) * image.width + x) * 4];
            to[0] = byte(c.r);
            to[1] = byte(c.g);
            to[2] = byte(c.b);
            to[3] = byte(c.a);
        }
    const Tile& grain = rdp.tiles[0];
    if (detailed && rdp.textured && !out.replaced && grain.mask_s != 0 && grain.mask_t != 0 && grain.mask_s <= 8 && grain.mask_t <= 8) {
        const auto scale = [](uint32_t shift) { return shift > 10 ? float(1 << (16 - shift)) : 1 / float(1 << shift); };
        out.detail_scale = scale(grain.shift_s) / scale(tile.shift_s);
        const uint32_t w = 1u << grain.mask_s, h = 1u << grain.mask_t;
        Image& detail = out.detail;
        detail.width = grain.mirror_s ? w * 2 : w;
        detail.height = grain.mirror_t ? h * 2 : h;
        for (uint32_t y = 0; y < detail.height; ++y)
            for (uint32_t x = 0; x < detail.width; ++x) {
                const Color c = rdp.texel(grain, x < w ? x : 2 * w - 1 - x, y < h ? y : 2 * h - 1 - y);
                detail.pixels.insert(detail.pixels.end(), {byte(c.r), byte(c.g), byte(c.b), 255});
            }
    }
    return out;
}

namespace {
// Doubles a picture. New texels lie between old ones: those in the middle of
// four take the diagonal along which the picture changes less, then those
// between two take the direction along which it does, with a cubic weight.
Image twice(const Image& in) {
    const int w = int(in.width), h = int(in.height);
    Image out = in;
    out.width *= 2;
    out.height *= 2;
    out.pixels.assign(size_t(out.width) * out.height * 4, 0);
    const int W = w * 2, H = h * 2;
    std::vector<float> f(size_t(W) * H * 4);
    const auto at = [&](int x, int y) { return &f[(size_t(wrapped(y, H, in.wrap_y)) * W + wrapped(x, W, in.wrap_x)) * 4]; };
    const auto clamped = [&](int i, int count, bool wrap) { return wrap ? wrapped(i, count, true) : std::clamp(i, 0, count - 2) & ~1; };
    const auto old = [&](int x, int y) { return &f[(size_t(clamped(y, H, in.wrap_y)) * W + clamped(x, W, in.wrap_x)) * 4]; };
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const uint8_t* from = &in.pixels[(size_t(y) * w + x) * 4];
            float* to = at(x * 2, y * 2);
            // Weighted by alpha, so that what is cut away does not bleed in.
            const float a = float(from[3]) / 255;
            for (int c = 0; c < 3; ++c) to[c] = float(from[c]) / 255 * (a * 0.999f + 0.001f);
            to[3] = a * 0.999f + 0.001f;
        }
    const auto difference = [](const float* a, const float* b) {
        return std::abs(a[0] - b[0]) * 0.3f + std::abs(a[1] - b[1]) * 0.6f + std::abs(a[2] - b[2]) * 0.1f + std::abs(a[3] - b[3]) * 0.5f;
    };
    // Mixes the cubics along two lines through a point by how steady each is.
    const auto mix = [&](float* to, const std::array<const float*, 4>& first, const std::array<const float*, 4>& second) {
        const float change1 = difference(first[1], first[2]) + 0.5f * (difference(first[0], first[1]) + difference(first[2], first[3])) + 0.004f;
        const float change2 = difference(second[1], second[2]) + 0.5f * (difference(second[0], second[1]) + difference(second[2], second[3])) + 0.004f;
        const float ratio = change2 * change2 * change2, part = ratio / (ratio + change1 * change1 * change1);
        for (int c = 0; c < 4; ++c) {
            const auto cubic = [&](const std::array<const float*, 4>& p) {
                const float v = (p[1][c] + p[2][c]) * 0.5625f - (p[0][c] + p[3][c]) * 0.0625f;
                return std::clamp(v, std::min(p[1][c], p[2][c]), std::max(p[1][c], p[2][c]));
            };
            to[c] = cubic(first) * part + cubic(second) * (1 - part);
        }
    };
    for (int y = 1; y < H; y += 2)
        for (int x = 1; x < W; x += 2)
            mix(at(x, y), {old(x - 3, y - 3), old(x - 1, y - 1), old(x + 1, y + 1), old(x + 3, y + 3)},
                {old(x + 3, y - 3), old(x + 1, y - 1), old(x - 1, y + 1), old(x - 3, y + 3)});
    const auto near = [&](int x, int y) {
        // Beyond an edge that does not repeat, the nearest place of the same kind.
        if (!in.wrap_x) x = x < 0 ? -x : x >= W ? 2 * W - 2 - x : x;
        if (!in.wrap_y) y = y < 0 ? -y : y >= H ? 2 * H - 2 - y : y;
        return at(x, y);
    };
    for (int y = 0; y < H; ++y)
        for (int x = (y + 1) % 2; x < W; x += 2)
            mix(at(x, y), {near(x - 3, y), near(x - 1, y), near(x + 1, y), near(x + 3, y)}, {near(x, y - 3), near(x, y - 1), near(x, y + 1), near(x, y + 3)});
    for (size_t i = 0; i < f.size(); i += 4) {
        const float a = f[i + 3];
        for (int c = 0; c < 3; ++c) out.pixels[i + c] = byte(f[i + c] / a);
        out.pixels[i + 3] = byte((a - 0.001f) / 0.999f);
    }
    return out;
}
}

Image enlarge(const Image& image, int factor) {
    Image out = image;
    for (; factor > 1 && out.width != 0 && out.height != 0; factor /= 2) out = twice(out);
    return out;
}

void add_detail(Image& large, const Decoded& from) {
    const Image& detail = from.detail;
    if (detail.pixels.empty() || large.pixels.empty() || detail.width == 0 || detail.height == 0 || from.tile_width == 0 || from.tile_height == 0 || from.detail_scale <= 0) return;
    constexpr float strength = 0.6f; // the console mixes by distance: this is what is left at a few metres
    std::array<float, 3> mean{};
    for (size_t i = 0; i < detail.pixels.size(); i += 4)
        for (size_t c = 0; c < 3; ++c) mean[c] += float(detail.pixels[i + c]) / float(detail.pixels.size() / 4);
    const float step_x = from.detail_scale * float(from.tile_width) / float(large.width), step_y = from.detail_scale * float(from.tile_height) / float(large.height);
    const auto at = [&](int x, int y, size_t c) {
        return float(detail.pixels[(size_t(wrapped(y, int(detail.height), true)) * detail.width + size_t(wrapped(x, int(detail.width), true))) * 4 + c]);
    };
    for (uint32_t y = 0; y < large.height; ++y)
        for (uint32_t x = 0; x < large.width; ++x) {
            const float u = (float(x) + 0.5f) * step_x - 0.5f, v = (float(y) + 0.5f) * step_y - 0.5f;
            const int left = int(std::floor(u)), top = int(std::floor(v));
            const float fx = u - float(left), fy = v - float(top);
            uint8_t* to = &large.pixels[(size_t(y) * large.width + x) * 4];
            for (size_t c = 0; c < 3; ++c) {
                const float grain = (at(left, top, c) * (1 - fx) + at(left + 1, top, c) * fx) * (1 - fy) + (at(left, top + 1, c) * (1 - fx) + at(left + 1, top + 1, c) * fx) * fy;
                to[c] = byte((float(to[c]) + (grain - mean[c]) * strength) / 255);
            }
        }
}

std::vector<Image> mip_levels(const Image& image, bool keep_coverage) {
    std::vector<Image> levels{image};
    static const std::array<float, 256> linear = [] {
        std::array<float, 256> table{};
        for (int i = 0; i < 256; ++i) table[i] = srgb_to_linear(float(i) / 255);
        return table;
    }();
    static const std::array<uint8_t, 4096> encoded = [] {
        std::array<uint8_t, 4096> table{};
        for (int i = 0; i < 4096; ++i) table[i] = byte(linear_to_srgb(float(i) / 4095));
        return table;
    }();
    const auto passing = [](const std::vector<uint8_t>& pixels, float scale) {
        size_t count = 0;
        for (size_t i = 3; i < pixels.size(); i += 4) count += float(pixels[i]) * scale >= 127.5f;
        return float(count) / float(pixels.size() / 4);
    };
    const float wanted = keep_coverage ? passing(image.pixels, 1) : 0;
    while (levels.back().width > 1 || levels.back().height > 1) {
        const Image& from = levels.back();
        Image to = image;
        to.width = std::max(from.width / 2, 1u);
        to.height = std::max(from.height / 2, 1u);
        to.pixels.assign(size_t(to.width) * to.height * 4, 0);
        for (uint32_t y = 0; y < to.height; ++y)
            for (uint32_t x = 0; x < to.width; ++x) {
                float sum[3]{}, plain[3]{}, alpha = 0;
                for (uint32_t i = 0; i < 4; ++i) {
                    const uint32_t fx = std::min(x * 2 + (i & 1), from.width - 1), fy = std::min(y * 2 + (i >> 1), from.height - 1);
                    const uint8_t* p = &from.pixels[(size_t(fy) * from.width + fx) * 4];
                    const float a = float(p[3]) / 255;
                    for (int c = 0; c < 3; ++c) {
                        const float v = image.linear ? float(p[c]) / 255 : linear[p[c]];
                        sum[c] += v * a;
                        plain[c] += v;
                    }
                    alpha += a;
                }
                uint8_t* p = &to.pixels[(size_t(y) * to.width + x) * 4];
                for (int c = 0; c < 3; ++c) {
                    const float v = alpha > 0 ? sum[c] / alpha : plain[c] / 4;
                    p[c] = image.linear ? byte(v) : encoded[size_t(std::clamp(v, 0.0f, 1.0f) * 4095 + 0.5f)];
                }
                p[3] = byte(alpha / 4);
            }
        levels.push_back(std::move(to));
    }
    if (keep_coverage)
        for (size_t i = 1; i < levels.size(); ++i) {
            float low = 0.25f, high = 4;
            for (int step = 0; step < 10; ++step) {
                const float middle = (low + high) / 2;
                (passing(levels[i].pixels, middle) < wanted ? low : high) = middle;
            }
            for (size_t p = 3; p < levels[i].pixels.size(); p += 4) levels[i].pixels[p] = byte(float(levels[i].pixels[p]) / 255 * high);
        }
    return levels;
}
}
