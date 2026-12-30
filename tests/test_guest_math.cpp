#include <bit>
#include <cstdio>
#include <vector>
#include "recomp.h"
#include "guest_call.h"
extern "C" void wdc_length3(uint8_t*, recomp_context*);
extern "C" void wdc_length2(uint8_t*, recomp_context*);
extern "C" void wdc_distance3(uint8_t*, recomp_context*);
extern "C" void wdc_distance2(uint8_t*, recomp_context*);
extern "C" void wdc_compare_string(uint8_t*, recomp_context*);

// A Global writes only through writable RDRAM, and only as a type that has an access.
using wdc::guest::Global, wdc::guest::GuestInteger;
template <typename T, typename Memory> using Access = decltype(Global<T>{}(static_cast<Memory*>(nullptr)));
static_assert(std::same_as<Access<int32_t, uint8_t>, int32_t&> && std::same_as<Access<int32_t, const uint8_t>, int32_t>);
static_assert(std::same_as<Access<uint8_t, uint8_t>, uint8_t&> && std::same_as<Access<uint8_t, const uint8_t>, uint8_t>);
static_assert(std::same_as<Access<float, uint8_t>, Global<float>::Value> && std::same_as<Access<float, const uint8_t>, float>);
static_assert(GuestInteger<int16_t> && GuestInteger<uint16_t> && GuestInteger<int8_t>);
static_assert(!GuestInteger<uint32_t> && !GuestInteger<int64_t> && !GuestInteger<double> && !GuestInteger<bool>);

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Failed: %s\n", #x); return 1; } } while (0)
int main() {
    std::vector<uint8_t> memory(4096);
    uint8_t* rdram = memory.data();
    recomp_context ctx{};
    ctx.r4 = int32_t(0x80000100); ctx.r5 = int32_t(0x80000200);
    auto put = [&](gpr addr, int offset, float value) { MEM_W(offset, addr) = std::bit_cast<uint32_t>(value); };
    put(ctx.r4,0,3); put(ctx.r4,4,4); put(ctx.r4,8,12);
    // Frame::call follows o32: only leading floats use f12 and f14, and each
    // uses up its integer register.
    {
        recomp_context call{};
        call.r29 = int32_t(0x80000800); call.r4 = 0x11; call.r5 = 0x22;
        const auto callee = [](uint8_t*, recomp_context*) {};
        const wdc::guest::Frame frame(rdram, &call, 0x20);
        frame.call(callee, 1.5f, 2.5f, 3.5f, 4, 5.5f);
        CHECK(call.f12.fl == 1.5f && call.f14.fl == 2.5f && call.r4 == 0x11 && call.r5 == 0x22);
        CHECK(call.r6 == wdc::guest::word(3.5f) && call.r7 == 4);
        CHECK(MEM_W(0x10, call.r29) == int32_t(wdc::guest::word(5.5f)));
        frame.call(callee, -6.5f, 7, 8.5f);
        CHECK(call.f12.fl == -6.5f && call.f14.fl == 2.5f && call.r4 == 0x11 && call.r5 == 7);
        CHECK(call.r6 == wdc::guest::word(8.5f));
        frame.call(callee, 9, 10.5f);
        CHECK(call.f12.fl == -6.5f && call.f14.fl == 2.5f && call.r4 == 9 && call.r5 == wdc::guest::word(10.5f));
    }
    {
        const uint8_t* read_only = rdram;
        constexpr Global<int32_t> count{0x80000300};
        constexpr Global<int16_t> level{0x80000304};
        constexpr Global<uint8_t> flag{0x80000307};
        constexpr Global<float> speed{0x80000308};
        count(rdram) = -5; level(rdram) = -7; flag(rdram) = 0xFE; speed(rdram) = 2.5f;
        CHECK(count(read_only) == -5 && level(read_only) == -7 && flag(read_only) == 0xFE && speed(read_only) == 2.5f);
        CHECK(MEM_W(0, count) == -5 && MEM_H(0, level) == -7 && MEM_BU(0, flag) == 0xFE);
        ++count(rdram);
        CHECK(count(read_only) == -4 && speed(rdram) == 2.5f);
    }
    ctx.r31 = 0x1234;
    wdc_length3(rdram,&ctx);
    CHECK(ctx.f0.fl == 13 && ctx.r25 == 0x1234 && ctx.f8.fl == 144);
    wdc_length2(rdram,&ctx); CHECK(ctx.f0.fl == 5);
    put(ctx.r5,0,6); put(ctx.r5,4,8); put(ctx.r5,8,24);
    wdc_distance3(rdram,&ctx); CHECK(ctx.f0.fl == 13);
    wdc_distance2(rdram,&ctx); CHECK(ctx.f0.fl == 5);
    wdc_distance3(rdram,&ctx); CHECK(ctx.f4.fl == 3 && ctx.f6.fl == 16);
    MEM_B(0,ctx.r4) = 0x80; MEM_B(0,ctx.r5) = 0x7f;
    wdc_compare_string(rdram,&ctx); CHECK(ctx.r2 == 1);
    ctx.r4 = int32_t(0x80000100); ctx.r5 = int32_t(0x80000200);
    MEM_B(0,ctx.r4) = 'a'; MEM_B(0,ctx.r5) = 'b';
    wdc_compare_string(rdram,&ctx); CHECK(int64_t(ctx.r2) == -1);
    ctx.r4 = int32_t(0x80000100); ctx.r5 = int32_t(0x80000200);
    MEM_B(0,ctx.r4) = 'a'; MEM_B(0,ctx.r5) = 'a';
    MEM_B(1,ctx.r4) = 0; MEM_B(1,ctx.r5) = 0;
    wdc_compare_string(rdram,&ctx); CHECK(ctx.r2 == 0);
    CHECK(ctx.r4 == gpr(int32_t(0x80000102)) && ctx.r5 == gpr(int32_t(0x80000202)));
    return 0;
}
