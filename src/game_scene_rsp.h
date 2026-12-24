#pragma once
#include "scene_commands.h"

// BOSS commands that move geometry through the RSP's data memory. Matrices are
// 0x40 bytes in the RSP's fixed point form. Game thread.
namespace wdc::scene {
inline constexpr uint32_t rsp_viewport = 0x000, rsp_colors = 0x020, rsp_buffer = 0x030, rsp_light_colors = 0x230,
    rsp_texture_points = 0x430, rsp_points = 0x440, rsp_model = 0x830, rsp_view = 0x870, rsp_product = 0x8B0;
inline constexpr int matrix_bytes = 0x40;

// Copies between RAM and the RSP. Lengths are multiples of 8.
inline void rsp_load(uint8_t* rdram, uint32_t to, gpr from, int bytes) {
    command(rdram, 0x04000000 | (uint32_t(bytes - 1) & 0x7FF) << 12 | to, uint32_t(from) & 0xFFFFFF);
}
inline void rsp_store(uint8_t* rdram, gpr to, uint32_t from, int bytes) {
    command(rdram, 0x04800000 | (uint32_t(bytes - 1) & 0x7FF) << 12 | from, uint32_t(to) & 0xFFFFFF);
}
inline void rsp_load_matrix(uint8_t* rdram, uint32_t to, gpr from) { rsp_load(rdram, to, from, matrix_bytes); }
// out = first * second, for row vectors.
inline void rsp_multiply(uint8_t* rdram, uint32_t first, uint32_t second, uint32_t out) {
    command(rdram, 0x0A000000 | first, second << 16 | out);
}
// Projects points at rsp_points with rsp_product into rsp_buffer: s16[3] each
// in, 16 bytes each out.
inline void rsp_transform(uint8_t* rdram, uint32_t count) {
    command(rdram, 0x0C000000 | rsp_product, (count - 1) << 24 | rsp_points << 12 | rsp_buffer);
}
inline constexpr int point_bytes = 6, transformed_bytes = 0x10;
inline constexpr int points_at_once = 0x68; // both ways then end at 0x6B0 of its memory
}
