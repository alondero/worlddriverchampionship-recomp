#pragma once

#include "recomp.h"

#ifdef __cplusplus
extern "C"
#endif
void scene_setup_depth_buckets(uint8_t* rdram, recomp_context* ctx);

#ifdef __cplusplus
namespace wdc::depth_sort {

inline constexpr uint32_t max_buckets = 4096;
inline constexpr uint32_t tail_table = 0x807C0000u;

void setup(uint8_t* rdram, recomp_context* ctx);

}
#endif
