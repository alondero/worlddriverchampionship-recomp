#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include "librecomp/rsp.hpp"
#include "librecomp/rsp_vu_impl.hpp"

// Synthetic RSP DMEM: 4096 bytes, N64 byte order in word-swapped host storage.
// This fixture exercises the dependency helpers used by generated BOSS code.
uint8_t dmem[4096]{};

static void check(const RSP::r128& actual, const RSP::r128& expected, const char* op) {
    for (unsigned byte = 0; byte < 16; ++byte) {
        if (actual.byte(byte) != expected.byte(byte)) {
            std::fprintf(stderr, "%s byte %u: got %02x, expected %02x\n",
                op, byte, actual.byte(byte), expected.byte(byte));
            std::exit(1);
        }
    }
}

template<unsigned element>
static void exercise(RSP& rsp, uint32_t address) {
    RSP::r128 actual{}, expected{}, packed{};
    const uint32_t base = address & ~7u;
    const uint32_t index = (address & 7u) - element;
    auto byte = [&](unsigned offset) { return uint16_t(dmem[((base + ((index + offset) & 15u)) & 4095u) ^ 3u]); };

    for (unsigned lane = 0; lane < 8; ++lane) expected.element(lane) = byte(lane) * 128u;
    rsp.LUV<element>(actual, address, 0);
    check(actual, expected, "LUV");

    for (unsigned lane = 0; lane < 8; ++lane) expected.element(lane) = byte(lane * 2u) * 128u;
    rsp.LHV<element>(actual, address, 0);
    check(actual, expected, "LHV");

    for (unsigned lane = 0; lane < 8; ++lane) expected.element(lane) = byte(lane) * 256u;
    rsp.LPV<element>(actual, address, 0);
    check(actual, expected, "LPV");

    for (unsigned lane = 0; lane < 4; ++lane) {
        packed.element(lane) = byte(lane * 4u) * 128u;
        packed.element(lane + 4) = byte(lane * 4u + 8u) * 128u;
    }
    for (unsigned b = 0; b < 16; ++b) actual.byte(b) = expected.byte(b) = 0xa5;
    for (unsigned b = element; b < std::min(element + 8u, 16u); ++b) expected.byte(b) = packed.byte(b);
    rsp.LFV<element>(actual, address, 0);
    check(actual, expected, "LFV");
}

// Scalar and short vector accesses against a plain byte-by-byte model of DMEM.
// Aligned addresses take a path of their own, as do even elements.
static uint8_t& guest_byte(uint32_t address) { return dmem[(address & 4095u) ^ 3u]; }

static void expect(bool condition, const char* op, uint32_t address, unsigned element = 0) {
    if (condition) return;
    std::fprintf(stderr, "%s mismatch at %x, element %u\n", op, address, element);
    std::exit(1);
}

static void exercise_scalar(uint32_t address) {
    uint32_t word = 0;
    for (unsigned i = 0; i < 4; ++i) word = word << 8 | guest_byte(address + i);
    const uint16_t half = uint16_t(word >> 16);
    expect(RSP_MEM_W_LOAD(4, address - 4) == word, "word load", address);
    expect(RSP_MEM_HU_LOAD(2, address - 2) == half, "unsigned halfword load", address);
    expect(RSP_MEM_H_LOAD(2, address - 2) == uint32_t(int32_t(int16_t(half))), "halfword load", address);
    const auto before = std::to_array(dmem);
    auto stored = [&](const char* op, uint32_t value, unsigned bytes) {
        auto memory = before;
        for (unsigned i = 0; i < bytes; ++i) memory[((address + i) & 4095u) ^ 3u] = uint8_t(value >> (8 * (bytes - 1 - i)));
        expect(std::equal(memory.begin(), memory.end(), dmem), op, address);
        std::copy(before.begin(), before.end(), dmem);
    };
    RSP_MEM_W_STORE(0, address, 0x89ABCDEFu);
    stored("word store", 0x89ABCDEFu, 4);
    RSP_MEM_H_STORE(0, address, 0x1234CDEFu);
    stored("halfword store", 0xCDEFu, 2);
}

template<unsigned element>
static void exercise_short(RSP& rsp, uint32_t address, const RSP::r128& lanes) {
    auto load = [&](const char* op, unsigned bytes, auto instruction) {
        RSP::r128 actual = lanes, expected = lanes;
        for (unsigned b = element; b < std::min(element + bytes, 16u); ++b) expected.byte(b) = guest_byte(address + b - element);
        instruction(actual);
        check(actual, expected, op);
    };
    load("LSV", 2, [&](RSP::r128& vt) { rsp.LSV<element>(vt, address, 0); });
    load("LLV", 4, [&](RSP::r128& vt) { rsp.LLV<element>(vt, address, 0); });
    load("LDV", 8, [&](RSP::r128& vt) { rsp.LDV<element>(vt, address, 0); });

    const auto before = std::to_array(dmem);
    auto store = [&](const char* op, unsigned bytes, auto value, auto instruction) {
        auto memory = before;
        for (unsigned i = 0; i < bytes; ++i) memory[((address + i) & 4095u) ^ 3u] = value(i);
        instruction();
        expect(std::equal(memory.begin(), memory.end(), dmem), op, address, element);
        std::copy(before.begin(), before.end(), dmem);
    };
    RSP::r128 source = lanes;
    auto byte = [&](unsigned i) { return uint8_t(source.byte((element + i) & 15u)); };
    store("SSV", 2, byte, [&] { rsp.SSV<element>(source, address, 0); });
    store("SLV", 4, byte, [&] { rsp.SLV<element>(source, address, 0); });
    store("SDV", 8, byte, [&] { rsp.SDV<element>(source, address, 0); });
    if constexpr (element == 0) {
        store("SUV", 8, [&](unsigned i) { return uint8_t(source.element(i) >> 7); },
            [&] { rsp.SUV<element>(source, address, 0); });
    }

    const uint16_t half = uint16_t(source.byte(element) << 8 | source.byte((element + 1) & 15u));
    RSP::r32 moved{};
    rsp.MFC2<element>(moved, source);
    expect(uint32_t(moved) == uint32_t(int32_t(int16_t(half))), "MFC2", address, element);
    RSP::r128 actual = lanes, expected = lanes;
    expected.byte(element) = uint8_t(address >> 8);
    if (element != 15) expected.byte(element + 1) = uint8_t(address);
    const RSP::r32 value = 0xABCD0000u | (address & 0xFFFFu);
    rsp.MTC2<element>(value, actual);
    check(actual, expected, "MTC2");
}

int main() {
    RSP rsp{};
    RSP::r128 lanes{};
    for (unsigned i = 0; i < 8; ++i) lanes.element(i) = 0x1234u + i * 0x101u;
    for (unsigned selector = 0; selector < 16; ++selector) {
        const unsigned group = selector < 2 ? 1 : selector < 4 ? 2 : selector < 8 ? 4 : 8;
        RSP::r128 expected{};
        for (unsigned lane = 0; lane < 8; ++lane)
            expected.element(lane) = lanes.element((lane & ~(group - 1)) | (selector & (group - 1)));
        check(lanes(selector), expected, "vector element selector");
    }
    for (unsigned address = 0xff0; address < 0x1010; ++address) {
        for (unsigned i = 0; i < sizeof(dmem); ++i) dmem[i] = uint8_t(i * 29);
        RSP::r128 loaded = lanes, expected = lanes;
        const unsigned count = 16 - (address & 15);
        for (unsigned i = 0; i < count; ++i) expected.byte(i) = dmem[((address + i) & 4095) ^ 3];
        rsp.LQV<0>(loaded, address, 0);
        check(loaded, expected, "LQV");
        auto memory = std::to_array(dmem);
        for (unsigned i = 0; i < count; ++i) memory[((address + i) & 4095) ^ 3] = lanes.byte(i);
        rsp.SQV<0>(lanes, address, 0);
        if (!std::equal(memory.begin(), memory.end(), dmem)) {
            std::fprintf(stderr, "SQV mismatch at %x\n", address);
            return 1;
        }
    }
    // The first case includes 0x80: LUV must yield 0x4000, never 0xc000.
    for (unsigned seed = 128; seed < 384; ++seed) {
        for (unsigned b = 0; b < 4096; ++b) dmem[b ^ 3u] = uint8_t(seed + b * 37u);
        for (uint32_t base : {0x100u, 0xff8u}) {
            for (unsigned alignment = 0; alignment < 8; ++alignment) {
                const auto address = base + alignment;
#define CASE(e) exercise<e>(rsp, address)
                CASE(0); CASE(1); CASE(2); CASE(3); CASE(4); CASE(5); CASE(6); CASE(7);
                CASE(8); CASE(9); CASE(10); CASE(11); CASE(12); CASE(13); CASE(14); CASE(15);
#undef CASE
            }
        }
    }
    // Byte values from 0x80 up show a wrong sign extension.
    for (unsigned b = 0; b < 4096; ++b) dmem[b] = uint8_t(b * 73u + (b >> 5));
    RSP::r128 source{};
    for (unsigned i = 0; i < 8; ++i) source.element(i) = 0x8F31u + i * 0x2A97u;
    for (uint32_t base : {0x200u, 0xff0u, 0x1ff8u}) {
        for (uint32_t address = base; address < base + 24; ++address) {
            exercise_scalar(address);
#define CASE(e) exercise_short<e>(rsp, address, source)
            CASE(0); CASE(1); CASE(2); CASE(3); CASE(4); CASE(5); CASE(6); CASE(7);
            CASE(8); CASE(9); CASE(10); CASE(11); CASE(12); CASE(13); CASE(14); CASE(15);
#undef CASE
        }
    }
    std::puts("RSP packed unsigned-byte loads passed");
}
