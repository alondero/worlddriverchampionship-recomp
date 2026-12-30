#include "game_polygons.h"
#include "guest_globals.h"

extern "C" {
void packet_append_at_tail(uint8_t*, recomp_context*); // tail, packet, kind: adds it at the end
void packet_prepend_at_head(uint8_t*, recomp_context*); // head, packet, kind: adds it at the start
void packet_prepend_lists_at_head(uint8_t*, recomp_context*); // head, three display lists: adds a packet that runs them at the start
void packet_append_lists_at_tail(uint8_t*, recomp_context*); // tail, three display lists: adds a packet that runs them at the end
void draw_memory_empty_packet(uint8_t*, recomp_context*); // (): arena packet without vertices, 16 bytes
}

// Adding packets to the depth buckets of a view: by the number of the bucket,
// 0 the farthest, or by the address of its head or tail. "kind" is what the
// packet draws, see src/game_polygons.h. Those with a head do not move the
// tail, so a bucket that was empty then loses the packet to the next one added
// at its end. Only the functions with a tail are used with a bucket number.
namespace {
using namespace wdc::polygon;
using wdc::guest::Frame;

gpr entry(const uint8_t* rdram, gpr table, gpr bucket) { return ADD32(AT_W(table), bucket * 4); }

struct Lists {
    gpr first, second, third;
    explicit Lists(const recomp_context* ctx) : first(ctx->r5), second(ctx->r6), third(ctx->r7) {}

    gpr packet(uint8_t* rdram, const Frame& frame) const {
        const gpr made = frame.call(draw_memory_empty_packet);
        MEM_W(packet_lists, made) = int32_t(first);
        MEM_W(packet_lists + 1 * 4, made) = int32_t(second);
        MEM_W(packet_lists + 2 * 4, made) = int32_t(third);
        return made;
    }
};
}

// packet_append_to_bucket(bucket, packet, kind): adds a packet at a bucket's end.
extern "C" void packet_append_to_bucket(uint8_t* rdram, recomp_context* ctx) {
    const gpr bucket = ctx->r4, packet = ctx->r5, kind = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(packet_append_at_tail, entry(rdram, globals::bucket_tails, bucket), packet, kind);
}

// packet_append_at_tail(tail, packet, kind): adds a packet at a bucket's end.
extern "C" void packet_append_at_tail(uint8_t* rdram, recomp_context* ctx) {
    append(rdram, ctx->r4, ctx->r5, ctx->r6);
}

// packet_prepend_to_bucket(bucket, packet, kind): adds a packet at a bucket's start.
extern "C" void packet_prepend_to_bucket(uint8_t* rdram, recomp_context* ctx) {
    const gpr bucket = ctx->r4, packet = ctx->r5, kind = ctx->r6;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(packet_prepend_at_head, entry(rdram, globals::bucket_heads, bucket), packet, kind);
}

// packet_prepend_at_head(head, packet, kind): adds a packet at a bucket's start. The
// head is any link; a car uses the last link of its own packets.
extern "C" void packet_prepend_at_head(uint8_t* rdram, recomp_context* ctx) {
    const gpr head = ctx->r4, packet = ctx->r5;
    MEM_W(packet_next, packet) = AT_W(head);
    AT_W(head) = link(packet, ctx->r6);
}

// packet_prepend_lists_to_bucket(bucket, three display lists): adds a packet that only runs
// them at a bucket's start. It fills one packet and then calls a function that
// makes another, so the first is wasted.
extern "C" void packet_prepend_lists_to_bucket(uint8_t* rdram, recomp_context* ctx) {
    const gpr bucket = ctx->r4;
    const Lists lists(ctx);
    const Frame frame(rdram, ctx, 0x18);
    lists.packet(rdram, frame);
    frame.call(packet_prepend_lists_at_head, entry(rdram, globals::bucket_heads, bucket), lists.first, lists.second, lists.third);
}

// packet_prepend_lists_at_head(head, three display lists): adds a packet that only runs
// them at a bucket's start.
extern "C" void packet_prepend_lists_at_head(uint8_t* rdram, recomp_context* ctx) {
    const gpr head = ctx->r4;
    const Lists lists(ctx);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(packet_prepend_at_head, head, lists.packet(rdram, frame), lists_only);
}

// packet_append_lists_to_bucket(bucket, three display lists): adds a packet that only runs
// them at a bucket's end. A list may be 0.
extern "C" void packet_append_lists_to_bucket(uint8_t* rdram, recomp_context* ctx) {
    const gpr bucket = ctx->r4;
    const Lists lists(ctx);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(packet_append_lists_at_tail, entry(rdram, globals::bucket_tails, bucket), lists.first, lists.second, lists.third);
}

// packet_append_lists_at_tail(tail, three display lists): adds a packet that only runs
// them at a bucket's end.
extern "C" void packet_append_lists_at_tail(uint8_t* rdram, recomp_context* ctx) {
    const gpr tail = ctx->r4;
    const Lists lists(ctx);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(packet_append_at_tail, tail, lists.packet(rdram, frame), lists_only);
}
