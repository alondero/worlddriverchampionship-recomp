#undef NDEBUG
#include "game_visibility.h"
#include "recomp.h"

#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>

using Entry = void (*)(uint8_t*, recomp_context*);
extern "C" {
void stock_func_80010DA0(uint8_t*, recomp_context*);
void frozen_func_80010DA0(uint8_t*, recomp_context*);
void current_func_80010DA0(uint8_t*, recomp_context*);
}

namespace {
constexpr int32_t scene = int32_t(0x80200000u);
constexpr int32_t heads = int32_t(0x80300000u);
constexpr int32_t primary_top = int32_t(0x80400000u);
constexpr int32_t reserved_tails = int32_t(0x807C0000u);
constexpr int32_t stack = int32_t(0x807FF000u);
constexpr int32_t link = int32_t(0x80010EB4u);
constexpr int32_t callback = int32_t(0x8007D848u);
constexpr int32_t cursor = int32_t(0x8007ED84u);
constexpr int32_t primary_cursor = int32_t(0x8007FE70u);
constexpr int32_t published_heads = int32_t(0x8007ED98u);
constexpr int32_t published_tails = int32_t(0x8007ED9Cu);
constexpr int32_t published_count = int32_t(0x8007EDA0u);

struct Scenario {
    float distance;
    int scale;
    bool race;
    bool pad_heads;
    bool allocator_diagnostic;
    unsigned count;
    bool expanded;
};

struct Call {
    unsigned id;
    std::array<gpr, 4> arguments;
    std::array<uint32_t, 5> globals;
    gpr allocation = 0;
    bool operator==(const Call&) const = default;
};

std::vector<Call> calls;
int frozen_scale = 1;

void check(uint8_t* rdram, const Scenario& scenario) {
    const auto bytes = int32_t(scenario.count * 4);
    const gpr tails = scenario.expanded ? reserved_tails : (primary_top - bytes) & -16;
    assert(MEM_W(0, published_heads) == heads);
    assert(MEM_W(0, published_tails) == tails);
    assert(uint32_t(MEM_W(0, published_count)) == scenario.count);
    assert(MEM_W(0, cursor) == heads + bytes);
    assert(MEM_W(0, primary_cursor) == (scenario.expanded ? primary_top : tails));
    if (scenario.pad_heads) {
        assert(MEM_W(-8, heads) == 0x10000000);
        assert(MEM_W(-4, heads) == 0x10000000);
    }
    for (int32_t offset = 0; offset < bytes; offset += 4) {
        assert(MEM_W(offset, heads) == 0x10000000);
        assert(MEM_W(offset, tails) == heads + offset);
    }
    const std::vector<unsigned> expected = scenario.expanded ? std::vector{1u}
        : scenario.allocator_diagnostic ? std::vector{0u, 2u, 1u} : std::vector{0u, 1u};
    assert(calls.size() == expected.size());
    for (size_t i = 0; i < calls.size(); ++i) assert(calls[i].id == expected[i]);
    if (!scenario.expanded) {
        assert(calls.front().arguments[0] == bytes);
        assert(calls.front().allocation == tails);
    }
    assert(calls.back().arguments[0] == heads);
    assert(calls.back().arguments[1] == tails);
    assert(calls.back().arguments[2] == scenario.count);
}

std::vector<Call> run(Entry entry, uint8_t* rdram, const Scenario& scenario) {
    recomp_context ctx{};
    ctx.f_odd = &ctx.f0.u32h;
    ctx.r4 = scene;
    ctx.r16 = 0x12345678;
    ctx.r28 = 0x76543210;
    ctx.r29 = stack;
    ctx.r31 = link;
    ctx.f20.u64 = 0x0123456789ABCDEF;
    calls.clear();
    entry(rdram, &ctx);
    assert(ctx.r16 == 0x12345678 && ctx.r28 == 0x76543210 && ctx.r29 == stack && ctx.r31 == link);
    assert(ctx.f20.u64 == 0x0123456789ABCDEF);
    check(rdram, scenario);
    return calls;
}
}

// Independent copies of the legacy policy. These intentionally use the old
// register/stack interface and freeze its distance units and reservation.
extern "C" void depth_sort_reference_range(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t count = uint32_t(ctx->r8);
    if (frozen_scale == 1 || count >= 4096 || MEM_W(0, callback) != int32_t(0x8000C560u)) return;
    const uint32_t multiplier = frozen_scale == 16 ? 64u : unsigned(frozen_scale);
    const uint32_t extended = count * multiplier;
    ctx->r8 = extended < 4096 ? extended : 4096;
}

extern "C" bool depth_sort_reference_reserve(uint8_t* rdram, recomp_context* ctx) {
    const gpr saved_scene = MEM_W(0x20, ctx->r29);
    const float distance = std::bit_cast<float>(uint32_t(MEM_W(0x60, saved_scene)));
    const uint32_t stock = (uint32_t(TRUNC_W_S(distance)) * 3u) & ~1u;
    const uint32_t count = uint32_t(ctx->r4) >> 2;
    if (count <= stock || count > 4096) return false;
    ctx->r2 = reserved_tails;
    return true;
}

extern "C" void depth_sort_test_call(uint8_t* rdram, recomp_context* ctx, unsigned id, Entry implementation) {
    // Capture only defined arguments. $a0 is the byte count for allocation.
    // Allocation's diagnostic call also forwards the live $a1-$a3 values.
    const auto index = calls.size();
    calls.push_back({id, {ctx->r4, id ? ctx->r5 : 0, id ? ctx->r6 : 0, id == 2 ? ctx->r7 : 0},
        {uint32_t(MEM_W(0, published_count)), uint32_t(MEM_W(0, published_heads)),
         uint32_t(MEM_W(0, published_tails)), uint32_t(MEM_W(0, cursor)),
         uint32_t(MEM_W(0, primary_cursor))}});
    implementation(rdram, ctx);
    if (id == 0) calls[index].allocation = ctx->r2;
}

int main() {
    constexpr Scenario scenarios[] = {
        {384.875f, 1, true, true, false, 1152, false},
        {384.875f, 2, true, false, false, 2304, true},
        {384.875f, 8, true, true, false, 4096, true},
        {384.875f, 16, true, false, false, 4096, true},
        {384.875f, 16, false, true, false, 1152, false},
        {1.999f, 16, true, true, false, 128, true},
        {2.0f, 1, true, false, true, 6, false},
        {1366.0f, 8, true, false, false, 4098, false},
        {1365.0f, 2, true, true, false, 4096, true},
        {384.875f, 1, true, false, false, 1152, false},
    };
    for (const auto& scenario : scenarios) {
        std::vector<uint8_t> initial(8 * 1024 * 1024, 0xAC);
        auto* rdram = initial.data();
        MEM_W(0x60, scene) = std::bit_cast<uint32_t>(scenario.distance);
        MEM_W(0, cursor) = heads - (scenario.pad_heads ? 8 : 0);
        MEM_W(0, primary_cursor) = primary_top;
        MEM_W(0, int32_t(0x8007ED40u)) = scenario.allocator_diagnostic ? primary_top : heads;
        MEM_W(0, callback) = int32_t(scenario.race ? 0x8000C560u : 0x8004E950u);
        auto frozen = initial;
        auto current = initial;
        frozen_scale = scenario.scale;
        wdc::visibility::configure(false, false, scenario.scale);
        const auto frozen_calls = run(frozen_func_80010DA0, frozen.data(), scenario);
        assert(run(current_func_80010DA0, current.data(), scenario) == frozen_calls);
        // Both sides use the ROM stack frame today. Also compare caller home
        // slots, the old table ranges and the unused relocated list bytes.
        assert(current == frozen);
        if (!scenario.expanded) {
            assert(run(stock_func_80010DA0, initial.data(), scenario) == frozen_calls);
            assert(initial == frozen);
        }
    }
    std::puts("Depth-sort ROM: stock and frozen enhancement policy, ordered calls and full RDRAM agree");
}
