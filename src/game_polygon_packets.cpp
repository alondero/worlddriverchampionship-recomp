#include "game_polygons.h"

extern "C" {
void func_80026E80(uint8_t*, recomp_context*); // tail, packet, kind: adds it at the end
void func_80026ED8(uint8_t*, recomp_context*); // head, packet, kind: adds it at the start
void func_80026F58(uint8_t*, recomp_context*); // head, three display lists: adds a packet that runs them at the start
void func_80026FE4(uint8_t*, recomp_context*); // tail, three display lists: adds a packet that runs them at the end
void func_8002D618(uint8_t*, recomp_context*); // (): arena packet without vertices, 16 bytes
}

// Adding packets to the depth buckets of a view: by the number of the bucket,
// 0 the farthest, or by the address of its head or tail. "kind" is what the
// packet draws, see src/game_polygons.h. Those with a head do not move the
// tail, so a bucket that was empty then loses the packet to the next one added
// at its end. Only the functions with a tail are used with a bucket number.
namespace {
using namespace wdc::polygon;
using wdc::guest::Frame;

gpr entry(const uint8_t* rdram, gpr table, gpr bucket) { return ADD32(MEM_W(0, table), bucket * 4); }

struct Lists {
    gpr first, second, third;
    explicit Lists(const recomp_context* ctx) : first(ctx->r5), second(ctx->r6), third(ctx->r7) {}

    gpr packet(uint8_t* rdram, const Frame& frame) const {
        const gpr made = frame.call(func_8002D618);
        MEM_W(packet_lists, made) = int32_t(first);
        MEM_W(packet_lists + 4, made) = int32_t(second);
        MEM_W(packet_lists + 8, made) = int32_t(third);
        return made;
    }
};
}

// USA func_80026E50(bucket, packet, kind): adds a packet at a bucket's end.
extern "C" void func_80026E50(uint8_t* rdram, recomp_context* ctx) {
    const gpr bucket = ctx->r4, packet = ctx->r5, kind = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80026E80, entry(rdram, bucket_tails, bucket), packet, kind);
}

// USA func_80026E80(tail, packet, kind): adds a packet at a bucket's end.
extern "C" void func_80026E80(uint8_t* rdram, recomp_context* ctx) {
    append(rdram, ctx->r4, ctx->r5, ctx->r6);
}

// USA func_80026EA8(bucket, packet, kind): adds a packet at a bucket's start.
extern "C" void func_80026EA8(uint8_t* rdram, recomp_context* ctx) {
    const gpr bucket = ctx->r4, packet = ctx->r5, kind = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80026ED8, entry(rdram, bucket_heads, bucket), packet, kind);
}

// USA func_80026ED8(head, packet, kind): adds a packet at a bucket's start. The
// head is any link; a car uses the last link of its own packets.
extern "C" void func_80026ED8(uint8_t* rdram, recomp_context* ctx) {
    const gpr head = ctx->r4, packet = ctx->r5;
    MEM_W(0, packet) = MEM_W(0, head);
    MEM_W(0, head) = link(packet, ctx->r6);
}

// USA func_80026EF8(bucket, three display lists): adds a packet that only runs
// them at a bucket's start. It fills one packet and then calls a function that
// makes another, so the first is wasted.
extern "C" void func_80026EF8(uint8_t* rdram, recomp_context* ctx) {
    const gpr bucket = ctx->r4;
    const Lists lists(ctx);
    const Frame frame(rdram, ctx, 0x18);
    lists.packet(rdram, frame);
    frame.call(func_80026F58, entry(rdram, bucket_heads, bucket), lists.first, lists.second, lists.third);
}

// USA func_80026F58(head, three display lists): adds a packet that only runs
// them at a bucket's start.
extern "C" void func_80026F58(uint8_t* rdram, recomp_context* ctx) {
    const gpr head = ctx->r4;
    const Lists lists(ctx);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80026ED8, head, lists.packet(rdram, frame), lists_only);
}

// USA func_80026FB0(bucket, three display lists): adds a packet that only runs
// them at a bucket's end. A list may be 0.
extern "C" void func_80026FB0(uint8_t* rdram, recomp_context* ctx) {
    const gpr bucket = ctx->r4;
    const Lists lists(ctx);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80026FE4, entry(rdram, bucket_tails, bucket), lists.first, lists.second, lists.third);
}

// USA func_80026FE4(tail, three display lists): adds a packet that only runs
// them at a bucket's end.
extern "C" void func_80026FE4(uint8_t* rdram, recomp_context* ctx) {
    const gpr tail = ctx->r4;
    const Lists lists(ctx);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_80026E80, tail, lists.packet(rdram, frame), lists_only);
}
