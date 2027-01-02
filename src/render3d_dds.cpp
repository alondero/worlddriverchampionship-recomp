#include "render3d_dds.h"
#include <algorithm>
#include <array>
#include <cstring>
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_BMP
#define STBI_ONLY_TGA
#include "stb/stb_image.h"

namespace wdc::render3d {
namespace {
constexpr uint32_t largest = 16384; // texels a side

uint32_t word(const uint8_t* p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
constexpr uint32_t name(const char (&c)[5]) { return uint32_t(uint8_t(c[0])) | uint32_t(uint8_t(c[1])) << 8 | uint32_t(uint8_t(c[2])) << 16 | uint32_t(uint8_t(c[3])) << 24; }

// The color half of BC1 to BC3. Only BC1 has the mode with a clear texel.
void decode_colors(const uint8_t* block, uint8_t (&texels)[64], bool may_be_clear) {
    const uint32_t a = block[0] | uint32_t(block[1]) << 8, b = block[2] | uint32_t(block[3]) << 8, places = word(block + 4);
    uint32_t colors[4][4];
    const auto unpack = [](uint32_t v, uint32_t (&to)[4]) {
        const uint32_t r = v >> 11, g = v >> 5 & 63, bl = v & 31;
        to[0] = r << 3 | r >> 2, to[1] = g << 2 | g >> 4, to[2] = bl << 3 | bl >> 2, to[3] = 255;
    };
    unpack(a, colors[0]);
    unpack(b, colors[1]);
    const bool four = a > b || !may_be_clear;
    for (int c = 0; c < 4; ++c) {
        const uint32_t x = colors[0][c], y = colors[1][c];
        colors[2][c] = four ? (2 * x + y) / 3 : (x + y) / 2;
        colors[3][c] = four ? (x + 2 * y) / 3 : 0;
    }
    if (four) colors[2][3] = colors[3][3] = 255;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 4; ++c) texels[i * 4 + c] = uint8_t(colors[places >> i * 2 & 3][c]);
}
void decode_smooth_alpha(const uint8_t* block, uint8_t (&texels)[64]) {
    uint32_t steps[8] = {block[0], block[1]};
    const uint32_t a = steps[0], b = steps[1];
    if (a > b) for (uint32_t i = 1; i < 7; ++i) steps[i + 1] = ((7 - i) * a + i * b) / 7;
    else {
        for (uint32_t i = 1; i < 5; ++i) steps[i + 1] = ((5 - i) * a + i * b) / 5;
        steps[6] = 0;
        steps[7] = 255;
    }
    uint64_t places = 0;
    for (int i = 0; i < 6; ++i) places |= uint64_t(block[2 + i]) << i * 8;
    for (int i = 0; i < 16; ++i) texels[i * 4 + 3] = uint8_t(steps[places >> i * 3 & 7]);
}

// BC7, from the tables of its specification.
struct Mode { int subsets, partition_bits, rotation_bits, selection_bits, color_bits, alpha_bits; bool own_last_bits, shared_last_bits; int index_bits, second_index_bits; };
constexpr Mode modes[8] = {
    {3, 4, 0, 0, 4, 0, true, false, 3, 0}, {2, 6, 0, 0, 6, 0, false, true, 3, 0}, {3, 6, 0, 0, 5, 0, false, false, 2, 0}, {2, 6, 0, 0, 7, 0, true, false, 2, 0},
    {1, 0, 2, 1, 5, 6, false, false, 2, 3}, {1, 0, 2, 0, 7, 8, false, false, 2, 2}, {1, 0, 0, 0, 7, 7, true, false, 4, 0}, {2, 6, 0, 0, 5, 5, true, false, 2, 0}};
// The subset of each texel: one bit, or two.
constexpr uint16_t in_two[64] = {
    0xcccc, 0x8888, 0xeeee, 0xecc8, 0xc880, 0xfeec, 0xfec8, 0xec80, 0xc800, 0xffec, 0xfe80, 0xe800, 0xffe8, 0xff00, 0xfff0, 0xf000,
    0xf710, 0x008e, 0x7100, 0x08ce, 0x008c, 0x7310, 0x3100, 0x8cce, 0x088c, 0x3110, 0x6666, 0x366c, 0x17e8, 0x0ff0, 0x718e, 0x399c,
    0xaaaa, 0xf0f0, 0x5a5a, 0x33cc, 0x3c3c, 0x55aa, 0x9696, 0xa55a, 0x73ce, 0x13c8, 0x324c, 0x3bdc, 0x6996, 0xc33c, 0x9966, 0x0660,
    0x0272, 0x04e4, 0x4e40, 0x2720, 0xc936, 0x936c, 0x39c6, 0x639c, 0x9336, 0x9cc6, 0x817e, 0xe718, 0xccf0, 0x0fcc, 0x7744, 0xee22};
constexpr uint32_t in_three[64] = {
    0xaa685050, 0x6a5a5040, 0x5a5a4200, 0x5450a0a8, 0xa5a50000, 0xa0a05050, 0x5555a0a0, 0x5a5a5050, 0xaa550000, 0xaa555500, 0xaaaa5500, 0x90909090,
    0x94949494, 0xa4a4a4a4, 0xa9a59450, 0x2a0a4250, 0xa5945040, 0x0a425054, 0xa5a5a500, 0x55a0a0a0, 0xa8a85454, 0x6a6a4040, 0xa4a45000, 0x1a1a0500,
    0x0050a4a4, 0xaaa59090, 0x14696914, 0x69691400, 0xa08585a0, 0xaa821414, 0x50a4a450, 0x6a5a0200, 0xa9a58000, 0x5090a0a8, 0xa8a09050, 0x24242424,
    0x00aa5500, 0x24924924, 0x24499224, 0x50a50a50, 0x500aa550, 0xaaaa4444, 0x66660000, 0xa5a0a5a0, 0x50a050a0, 0x69286928, 0x44aaaa44, 0x66666600,
    0xaa444444, 0x54a854a8, 0x95809580, 0x96969600, 0xa85454a8, 0x80959580, 0xaa141414, 0x96960000, 0xaaaa1414, 0xa05050a0, 0xa0a5a5a0, 0x96000000,
    0x40804080, 0xa9a8a9a8, 0xaaaaaa44, 0x2a4a5254};
// The texel of a subset after the first whose index has a bit less.
constexpr uint8_t short_of_two[64] = {
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 2, 8, 2, 2, 8, 8, 15, 2, 8, 2, 2, 8, 8, 2, 2,
    15, 15, 6, 8, 2, 8, 15, 15, 2, 8, 2, 2, 2, 15, 15, 6, 6, 2, 6, 8, 15, 15, 2, 2, 15, 15, 15, 15, 15, 2, 2, 15};
constexpr uint8_t short_second[64] = {
    3, 3, 15, 15, 8, 3, 15, 15, 8, 8, 6, 6, 6, 5, 3, 3, 3, 3, 8, 15, 3, 3, 6, 10, 5, 8, 8, 6, 8, 5, 15, 15,
    8, 15, 3, 5, 6, 10, 8, 15, 15, 3, 15, 5, 15, 15, 15, 15, 3, 15, 5, 5, 5, 8, 5, 10, 5, 10, 8, 13, 15, 12, 3, 3};
constexpr uint8_t short_third[64] = {
    15, 8, 8, 3, 15, 15, 3, 8, 15, 15, 15, 15, 15, 15, 15, 8, 15, 8, 15, 3, 15, 8, 15, 8, 3, 15, 6, 10, 15, 15, 10, 8,
    15, 3, 15, 10, 10, 8, 9, 10, 6, 15, 8, 15, 3, 6, 6, 8, 15, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 3, 15, 15, 8};
constexpr int weights2[] = {0, 21, 43, 64}, weights3[] = {0, 9, 18, 27, 37, 46, 55, 64}, weights4[] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64};
const int* weights(int bits) { return bits == 2 ? weights2 : bits == 3 ? weights3 : weights4; }

struct Bits {
    const uint8_t (&from)[16];
    int at = 0;
    uint32_t take(int count) {
        uint32_t v = 0;
        for (int i = 0; i < count; ++i, ++at)
            if (at < 128) v |= uint32_t(from[at >> 3] >> (at & 7) & 1) << i;
        return v;
    }
};
}

void decode_bc7(const uint8_t (&block)[16], uint8_t (&texels)[64]) {
    std::memset(texels, 0, sizeof texels);
    if (block[0] == 0) return; // no mode: the specification wants clear black
    Bits bits{block};
    int number = 0;
    while (bits.take(1) == 0) ++number;
    const Mode& m = modes[number];
    const uint32_t partition = bits.take(m.partition_bits), rotation = bits.take(m.rotation_bits), selection = bits.take(m.selection_bits);
    const int ends = m.subsets * 2;
    uint32_t end[6][4];
    for (int c = 0; c < 4; ++c)
        for (int e = 0; e < ends; ++e) end[e][c] = c < 3 ? bits.take(m.color_bits) : m.alpha_bits ? bits.take(m.alpha_bits) : 255;
    const int channels = m.alpha_bits ? 4 : 3, last = m.own_last_bits || m.shared_last_bits;
    if (last)
        for (int e = 0; e < ends; e += m.shared_last_bits ? 2 : 1) {
            const uint32_t bit = bits.take(1);
            for (int k = e; k < e + (m.shared_last_bits ? 2 : 1); ++k)
                for (int c = 0; c < channels; ++c) end[k][c] = end[k][c] << 1 | bit;
        }
    for (int e = 0; e < ends; ++e)
        for (int c = 0; c < channels; ++c) {
            const int count = (c < 3 ? m.color_bits : m.alpha_bits) + last;
            const uint32_t v = end[e][c] << (8 - count);
            end[e][c] = v | v >> count;
        }
    const auto subset = [&](int i) { return m.subsets == 1 ? 0 : m.subsets == 2 ? in_two[partition] >> i & 1 : int(in_three[partition] >> i * 2 & 3); };
    const auto is_short = [&](int i) {
        return i == 0 || (m.subsets == 2 && i == short_of_two[partition]) || (m.subsets == 3 && (i == short_second[partition] || i == short_third[partition]));
    };
    uint32_t first[16], second[16];
    for (int i = 0; i < 16; ++i) first[i] = bits.take(m.index_bits - is_short(i));
    for (int i = 0; i < 16; ++i) second[i] = m.second_index_bits ? bits.take(m.second_index_bits - (i == 0)) : first[i];
    const int* of_first = weights(m.index_bits);
    const int* of_second = m.second_index_bits ? weights(m.second_index_bits) : of_first;
    for (int i = 0; i < 16; ++i) {
        const uint32_t (*e)[4] = &end[subset(i) * 2];
        const int one = of_first[first[i]], two = of_second[second[i]];
        const int color = selection ? two : one, alpha = selection ? one : two;
        uint8_t* to = &texels[i * 4];
        for (int c = 0; c < 4; ++c) {
            const uint32_t w = uint32_t(c < 3 ? color : alpha);
            to[c] = uint8_t(((64 - w) * e[0][c] + w * e[1][c] + 32) >> 6);
        }
        if (rotation) std::swap(to[rotation - 1], to[3]);
    }
}

std::optional<Image> read_dds(std::span<const uint8_t> file, std::string& problem) {
    constexpr size_t header = 128, extended = 20;
    const auto refuse = [&](const char* text) { problem = text; return std::nullopt; };
    if (file.size() < header || word(file.data()) != name("DDS ") || word(&file[4]) != 124) return refuse("It is not a DDS file");
    Image out;
    out.height = word(&file[12]);
    out.width = word(&file[16]);
    if (out.width == 0 || out.height == 0 || out.width > largest || out.height > largest) return refuse("Its size is not usable");
    const uint32_t flags = word(&file[80]), code = word(&file[84]);
    constexpr uint32_t has_code = 4, has_rgb = 0x40;
    size_t at = header;
    enum { None, Bc1, Bc2, Bc3, Bc7, Rgba, Bgra } kind = None;
    if (flags & has_code) {
        if (code == name("DXT1")) kind = Bc1;
        else if (code == name("DXT3")) kind = Bc2;
        else if (code == name("DXT5")) kind = Bc3;
        else if (code == name("DX10") && file.size() >= header + extended) {
            at += extended;
            switch (word(&file[header])) { // DXGI_FORMAT, each with its typeless and sRGB forms
            case 70: case 71: case 72: kind = Bc1; break;
            case 73: case 74: case 75: kind = Bc2; break;
            case 76: case 77: case 78: kind = Bc3; break;
            case 97: case 98: case 99: kind = Bc7; break;
            case 27: case 28: case 29: kind = Rgba; break;
            case 87: case 90: case 91: kind = Bgra; break;
            default: break;
            }
        }
    } else if ((flags & has_rgb) && word(&file[88]) == 32) {
        kind = word(&file[92]) == 0xFF ? Rgba : word(&file[92]) == 0xFF0000 ? Bgra : None;
    }
    if (kind == None) return refuse("Its kind of DDS is not supported");
    // The size comes from the file: it has to be there before memory is taken for it.
    const size_t bytes = kind == Bc1 ? 8 : 16, across = (out.width + 3) / 4, down = (out.height + 3) / 4;
    const size_t texels_bytes = size_t(out.width) * out.height * 4;
    if (file.size() - at < (kind == Rgba || kind == Bgra ? texels_bytes : across * down * bytes)) return refuse("It is cut off");
    out.pixels.resize(texels_bytes);
    if (kind == Rgba || kind == Bgra) {
        std::memcpy(out.pixels.data(), &file[at], out.pixels.size());
        if (kind == Bgra)
            for (size_t i = 0; i < out.pixels.size(); i += 4) std::swap(out.pixels[i], out.pixels[i + 2]);
        return out;
    }
    for (size_t by = 0; by < down; ++by)
        for (size_t bx = 0; bx < across; ++bx) {
            const uint8_t* block = &file[at + (by * across + bx) * bytes];
            uint8_t texels[64];
            if (kind == Bc7) {
                uint8_t copy[16];
                std::memcpy(copy, block, 16);
                decode_bc7(copy, texels);
            } else {
                decode_colors(kind == Bc1 ? block : block + 8, texels, kind == Bc1);
                if (kind == Bc3) decode_smooth_alpha(block, texels);
                if (kind == Bc2) for (int i = 0; i < 16; ++i) texels[i * 4 + 3] = uint8_t((block[i / 2] >> (i & 1) * 4 & 15) * 17);
            }
            const size_t wide = std::min<size_t>(4, out.width - bx * 4), high = std::min<size_t>(4, out.height - by * 4);
            for (size_t y = 0; y < high; ++y) std::memcpy(&out.pixels[((by * 4 + y) * out.width + bx * 4) * 4], &texels[y * 16], wide * 4);
        }
    return out;
}

std::optional<Image> read_picture(std::span<const uint8_t> file, std::string& problem) {
    int width = 0, height = 0, channels = 0;
    const int bytes = int(std::min<size_t>(file.size(), 0x7FFFFFFF));
    if (file.empty() || !stbi_info_from_memory(file.data(), bytes, &width, &height, &channels) || width <= 0 || height <= 0 || uint32_t(width) > largest || uint32_t(height) > largest) {
        problem = "It is not a picture that can be used";
        return std::nullopt;
    }
    stbi_uc* pixels = stbi_load_from_memory(file.data(), bytes, &width, &height, &channels, 4);
    if (!pixels) {
        problem = "It is damaged";
        return std::nullopt;
    }
    Image out;
    out.width = uint32_t(width);
    out.height = uint32_t(height);
    out.pixels.assign(pixels, pixels + size_t(width) * size_t(height) * 4);
    stbi_image_free(pixels);
    return out;
}
}
