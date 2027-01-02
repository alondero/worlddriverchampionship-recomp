#pragma once
#include "render3d_types.h"
#include <optional>
#include <span>
#include <string>

// Pictures of texture packs as plain RGBA. Files are not trusted: sizes are checked
// against the bytes that are there. No guest memory and no device; any thread.
namespace wdc::render3d {
// The largest level of a DDS file: BC1, BC2, BC3, BC7, or 32 bits a texel. Nothing,
// and a sentence in `problem`, for another kind or a damaged file.
std::optional<Image> read_dds(std::span<const uint8_t> file, std::string& problem);
// A PNG, JPEG, BMP or TGA.
std::optional<Image> read_picture(std::span<const uint8_t> file, std::string& problem);
// One block of 4x4 texels, rows from the top, RGBA.
void decode_bc7(const uint8_t (&block)[16], uint8_t (&texels)[64]);
}
