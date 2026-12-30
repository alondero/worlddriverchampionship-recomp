#undef NDEBUG
#include "game_visibility.h"
#include "game_depth_sort.h"
#include "recomp.h"

#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <csignal>
#include <span>
#include <string_view>
#include <iostream>
#include <vector>

using Entry = void (*)(uint8_t*, recomp_context*);
int test_depth_sort_runtime(const char*, const char*, std::span<const uint8_t>, const recomp_context&);
extern "C" {
void stock_scene_setup_depth_buckets(uint8_t*, recomp_context*);
void frozen_scene_setup_depth_buckets(uint8_t*, recomp_context*);
}

namespace {
constexpr int32_t scene = int32_t(0x80200000u);
constexpr int32_t heads = int32_t(0x80300000u);
constexpr int32_t primary_top = int32_t(0x80400000u);
constexpr int32_t reserved_tails = int32_t(0x807C0000u);
constexpr int32_t stack = int32_t(0x807FF000u);
constexpr int32_t link_address = int32_t(0x80010EB4u);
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

struct Result {
    std::vector<Call> calls;
    recomp_context context;
};

void check_context(const recomp_context& reference, const recomp_context& candidate) {
    assert(reference.status_reg == candidate.status_reg && reference.mips3_float_mode == candidate.mips3_float_mode);
    const auto want = std::as_bytes(std::span{&reference, 1});
    const auto got = std::as_bytes(std::span{&candidate, 1});
    const auto end = want.begin() + offsetof(recomp_context, f_odd);
    const auto diff = std::mismatch(want.begin(), end, got.begin());
    if (diff.first != end) {
        std::cerr << "Depth-sort register context differs at byte " << diff.first - want.begin() << '\n';
        std::abort();
    }
}

Result run(Entry entry, uint8_t* rdram, const Scenario& scenario) {
    recomp_context ctx{};
    ctx.f_odd = &ctx.f0.u32h;
    // Deliberately live-in the temporary, saved and coprocessor state. The
    // fixture compares the complete post-call context, while the ABI checks
    // below call out the state the outer render caller may rely on.
    for (unsigned index = 0; index < 32; ++index) {
        (&ctx.r0)[index] = 0x1111111111111111ull * index + 0x0BADF00Dull;
        (&ctx.f0)[index].u64 = 0x0102030405060708ull + 0x1111111111111111ull * index;
    }
    ctx.r0 = 0;
    ctx.hi = 0x123456789ABCDEF0;
    ctx.lo = 0x0F1E2D3C4B5A6978;
    ctx.r4 = scene;
    ctx.r29 = stack;
    ctx.r31 = link_address;
    calls.clear();
    entry(rdram, &ctx);
    assert(ctx.r16 == 0x1111111111111111ull * 16 + 0x0BADF00Dull);
    assert(ctx.r28 == 0x1111111111111111ull * 28 + 0x0BADF00Dull);
    assert(ctx.r29 == stack && ctx.r31 == link_address);
    assert(ctx.f20.u64 == 0x0102030405060708ull + 0x1111111111111111ull * 20);
    check(rdram, scenario);
    return {calls, ctx};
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

int main(int argc, char** argv) {
    if (argc == 4 && std::string_view(argv[2]) == "--runtime-mods") {
        std::vector<uint8_t> initial(8 * 1024 * 1024, 0xAC);
        auto* rdram = initial.data();
        MEM_W(0x60, scene) = std::bit_cast<uint32_t>(384.875f);
        MEM_W(0, cursor) = heads - 8;
        MEM_W(0, primary_cursor) = primary_top;
        MEM_W(0, int32_t(0x8007ED40u)) = heads;
        MEM_W(0, callback) = int32_t(0x8000C560u);
        MEM_W(0, int32_t(0x80410000u)) = 0;
        wdc::visibility::configure(false, false, 4);
        recomp_context input{};
        input.f_odd = &input.f0.u32h;
        input.r4 = scene;
        input.r29 = stack;
        input.r31 = link_address;
        return test_depth_sort_runtime(argv[1], argv[3], {rdram, initial.size()}, input);
    }
    if (argc == 3 && std::string_view(argv[1]) == "--invalid-scene") {
        std::vector<uint8_t> memory(8 * 1024 * 1024, 0xAC);
        recomp_context input{};
        input.f_odd = &input.f0.u32h;
        input.r4 = int32_t(std::strtoul(argv[2], nullptr, 16));
        input.r29 = stack;
        input.r31 = link_address;
        std::signal(SIGABRT, [](int) { std::_Exit(73); });
        scene_setup_depth_buckets(memory.data(), &input);
        return 0;
    }
    assert(argc == 1);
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
        const auto frozen_result = run(frozen_scene_setup_depth_buckets, frozen.data(), scenario);
        const auto current_result = run(scene_setup_depth_buckets, current.data(), scenario);
        assert(current_result.calls == frozen_result.calls);
        check_context(frozen_result.context, current_result.context);
        // Both sides retain the ROM stack frame. Also compare caller home slots,
        // the old table ranges and the unused relocated list bytes.
        assert(current == frozen);
        if (!scenario.expanded) {
            const auto stock_result = run(stock_scene_setup_depth_buckets, initial.data(), scenario);
            assert(stock_result.calls == frozen_result.calls);
            check_context(frozen_result.context, stock_result.context);
            assert(initial == frozen);
        }
    }
    std::puts("Depth-sort ROM: stock and frozen enhancement policy, ordered calls, registers and full RDRAM agree");
}
