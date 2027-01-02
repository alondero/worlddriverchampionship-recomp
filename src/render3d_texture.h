#pragma once
#include "render3d_types.h"
#include <functional>
#include <span>

// Turns one of the ROM's materials, three short display lists, into an ordinary
// picture, by doing what the RDP would do for every texel. Without the game: the
// caller says what is in memory.
namespace wdc::render3d {

struct Command { uint32_t first = 0, second = 0; };
// The byte at a physical guest address.
using Memory = std::function<uint8_t(uint32_t)>;

// The texture that a material leaves in texture memory, as the RDP's base tile has it.
struct Loaded {
    const uint8_t* memory = nullptr; // 4 KiB, valid during the call
    uint32_t format = 0, size = 0, line = 0, start = 0, palette = 0; // the tile's fields; line and start in 8 bytes
    uint32_t palette_kind = 0;       // the other mode's two bits in place: 0 none, 0x8000 RGBA16, 0xC000 IA16
    uint32_t width = 0, height = 0;  // texels before they repeat
};
// Other pictures for the same texels, null where there is none. A normal's second
// axis points down the picture; `surface` is Material::metal_rough.
struct Replacement { ImageRef color, normal, surface; };
using Replace = std::function<Replacement(const Loaded&)>;

struct Decoded {
    Image image;
    bool replaced = false;    // `image` has the size of the replacement
    ImageRef normal, surface; // of the replacement, turned over where the tile mirrors
    Blend blend = Blend::Opaque;
    bool uses_shade = true;   // the vertex colors matter
    // Texture coordinates in texels / size are coordinates in `image`. 0 when the
    // lists have no texture.
    uint32_t tile_width = 0, tile_height = 0;
    // To add to texture coordinates, in texels: the RDP has the middle of a texel at
    // its whole number, and a tile that clamps may start elsewhere than at 0.
    float offset_x = 0, offset_y = 0;
    // A road seen from close by has a grain over its picture, in the RDP's detail
    // mode: it repeats `detail_scale` of its texels for each texel of `image`.
    Image detail;
    float detail_scale = 0;
    bool repeats_x = true, repeats_y = true;
};
// Runs the lists one after another and reads the base level. An unknown command
// has no effect; a texture beyond 4 KiB repeats as it does in the RDP.
// A replacement takes the place of the texels; the material still colors it.
Decoded decode_material(std::span<const Command> commands, const Memory& memory, const Replace& replace = {});
// `image` with its mean color made `mean` (0..1, as in the palette), as RT64 does
// for a texture that is known by its texels alone.
ImageRef follow_palette(const Image& image, const std::array<float, 3>& mean);

// Makes a picture `factor` (2 or 4) times as large. Follows edges instead of
// mixing across them, so writing stays sharp and slopes do not become stairs.
Image enlarge(const Image& image, int factor);

// Lays the grain of `from` over its picture, which has become `large`. Only what
// differs from the grain's own mean is added, so far away nothing changes.
void add_detail(Image& large, const Decoded& from);

// Every level down to 1x1, averaged in linear light, color weighted by alpha.
// With `keep_coverage` the share of texels that pass an alpha test at one half
// stays that of the base level, so that leaves do not vanish far away.
std::vector<Image> mip_levels(const Image& image, bool keep_coverage);

float srgb_to_linear(float value);
float linear_to_srgb(float value);
}
