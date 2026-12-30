#include "game_depth_sort.h"

#include "game_visibility.h"
#include "guest_code.h"
#include "guest_memory.h"
#include "race_globals.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <algorithm>
#include <bit>

extern "C" {
void scene_memory_allocate(uint8_t*, recomp_context*);
void scene_empty_depth_buckets(uint8_t*, recomp_context*);
}

namespace {
using layout::Command, layout::Scene;

constexpr uint32_t empty_bucket = 0x10000000u;
// The original frame, and stack places in it.
constexpr int frame_bytes = 0x20;
constexpr int saved_return_address = 0x14, scratch = 0x1C, saved_scene = 0x20;
constexpr int even = -2; // a mask

struct Counts {
    uint32_t stock;
    uint32_t effective;
};

// The ROM's stock count is three times the truncated scene far distance,
// rounded down to an even bucket count. Enhancement is decided here, at the
// owning setup, so the allocator and table initializer observe one count.
Counts counts_for(const uint8_t* rdram, uint32_t distance_bits) {
    const float distance = std::bit_cast<float>(distance_bits);
    const uint32_t truncated = uint32_t(TRUNC_W_S(distance));
    Counts result{(truncated * 3u) & ~1u, 0};
    result.effective = result.stock;

    const auto scale = uint32_t(wdc::visibility::distance_scale());
    namespace race = wdc::render::race;
    if (scale != 1 && result.stock < wdc::depth_sort::max_buckets &&
        race::word(rdram, globals::frame_callback.address) == race::race_callback)
        result.effective = std::min(result.stock * scale, wdc::depth_sort::max_buckets);
    return result;
}
}

// See the depth-sort contract in docs/reference/visibility.md. The generated
// allocator and table initializer retain their original o32 context ABI.
void wdc::depth_sort::setup(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const gpr caller_stack = ctx->r29;
    const gpr return_address = ctx->r31;
    wdc_require_guest_range(scene, Scene::shown, 4);

    // Retain the original frame shape: the scene spill lives in the caller's
    // outgoing-argument area at depth sp+0x20, and sp+0x1C is compiler scratch.
    ctx->r29 = ADD32(caller_stack, -frame_bytes);
    MEM_W(saved_return_address, ctx->r29) = return_address;
    MEM_W(saved_scene, ctx->r29) = scene;

    const uint32_t distance_bits = uint32_t(MEM_W(Scene::draw_range, scene));
    const Counts counts = counts_for(rdram, distance_bits);
    ctx->r14 = MEM_W(saved_scene, ctx->r29);
    ctx->r1 = ADD32(0, even);
    ctx->f4.u32l = distance_bits;
    ctx->f6.u32l = TRUNC_W_S(ctx->f4.fl);
    ctx->r24 = int32_t(ctx->f6.u32l);
    ctx->r25 = S32(ctx->r24 << 2);
    ctx->r25 = SUB32(ctx->r25, ctx->r24);
    ctx->r8 = ctx->r25 & ctx->r1;
    if (counts.effective != counts.stock) ctx->r8 = counts.effective;
    globals::bucket_count(rdram) = ctx->r8;

    // The head table belongs to the ascending BOSS command stream. The ROM's
    // 16-byte alignment split writes two empty BOSS entries into an 8-byte pad.
    ctx->r9 = globals::frame_commands(rdram);
    ctx->r10 = ctx->r9 & 8;
    if (ctx->r10 != 0) {
        ctx->r11 = globals::frame_commands(rdram);
        ctx->r1 = code::variables_upper_half;
        ctx->r12 = ADD32(ctx->r11, Command::bytes);
        globals::frame_commands(rdram) = ctx->r12;
        MEM_W(scratch, ctx->r29) = ctx->r11;
        ctx->r14 = MEM_W(scratch, ctx->r29);
        ctx->r13 = S32(empty_bucket);
        MEM_W(Command::first, ctx->r14) = ctx->r13;
        ctx->r24 = MEM_W(scratch, ctx->r29);
        ctx->r15 = S32(empty_bucket);
        MEM_W(Command::second, ctx->r24) = ctx->r15;
    }

    ctx->r25 = globals::frame_commands(rdram);
    ctx->r1 = code::variables_upper_half;
    globals::bucket_heads(rdram) = ctx->r25;

    // Expansion of the CPU-side tail table uses the port reservation rather
    // than the descending frame arena. Stock-sized tables keep the original
    // allocator, including its cursor update and low-space diagnostic call.
    ctx->r4 = globals::bucket_count(rdram);
    ctx->r8 = S32(ctx->r4 << 2);
    ctx->r4 = ctx->r8;
    const bool use_reserved_tails = counts.effective > counts.stock &&
        counts.effective <= wdc::depth_sort::max_buckets;
    if (use_reserved_tails) {
        ctx->r2 = int32_t(globals::depth_sort_tails.address);
    } else {
        scene_memory_allocate(rdram, ctx);
    }

    ctx->r1 = code::variables_upper_half;
    globals::bucket_tails(rdram) = ctx->r2;
    ctx->r6 = globals::bucket_count(rdram);
    ctx->r5 = globals::bucket_tails(rdram);
    ctx->r4 = globals::bucket_heads(rdram);
    scene_empty_depth_buckets(rdram, ctx);

    // The head cursor advances by count*4 bytes. Keep the ROM's signed shift
    // sequence for bit compatibility even though the published count is even.
    ctx->r10 = globals::bucket_count(rdram);
    ctx->r9 = globals::frame_commands(rdram);
    ctx->r11 = S32(SIGNED(ctx->r10) >> 1);
    ctx->r12 = S32(ctx->r11 << 3);
    ctx->r1 = code::variables_upper_half;
    ctx->r13 = ADD32(ctx->r9, ctx->r12);
    globals::frame_commands(rdram) = ctx->r13;

    ctx->r31 = wdc::guest::argument(rdram, ctx, 6);
    ctx->r29 = ADD32(ctx->r29, frame_bytes);
}

// scene_setup_depth_buckets(scene): sets up its depth-sort buckets; see setup() above.
extern "C" void scene_setup_depth_buckets(uint8_t* rdram, recomp_context* ctx) {
    wdc::depth_sort::setup(rdram, ctx);
}
