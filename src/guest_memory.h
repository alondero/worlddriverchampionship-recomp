#pragma once
#include <cstdint>
#include "guest_call.h"
#include "log.h"
#include <cstdio>
#include <cstdlib>
#ifdef WDC_ORACLE
// tests/oracle/oracle.cpp learns which range a recovered body refused.
extern "C" void wdc_oracle_range(uint32_t address);
#endif

// Native replacements access runtime-owned, word-swapped 8 MiB guest RDRAM
// synchronously on their calling guest thread. Never retain a guest pointer.
// These replacements accept cached KSEG0 addresses only; invalid ranges or
// alignment fail before access. Remove with equivalent generated-code support.
inline void wdc_require_guest_range(uint64_t address, uint32_t bytes, uint32_t alignment = 1) {
    const uint32_t addr = static_cast<uint32_t>(address);
    if (addr < wdc::guest::ram || bytes > wdc::guest::ram_bytes ||
        addr - wdc::guest::ram > wdc::guest::ram_bytes - bytes || (addr & (alignment - 1))) {
#ifdef WDC_ORACLE
        wdc_oracle_range(addr);
#endif
        wdc::log(wdc::LogLevel::Error, "[wdc] invalid native guest range: %08x + %x\n", addr, bytes);
        std::abort();
    }
}

// An index a caller or guest memory supplies, checked before it selects one of
// `count` items.
inline void wdc_require_guest_index(int64_t index, int64_t count) {
    if (index < 0 || index >= count) {
#ifdef WDC_ORACLE
        wdc_oracle_range(0);
#endif
        wdc::log(wdc::LogLevel::Error, "[wdc] invalid native guest index: %lld of %lld\n",
            static_cast<long long>(index), static_cast<long long>(count));
        std::abort();
    }
}

// `count` items of `stride` bytes. No array of more bytes than RAM is valid.
inline void wdc_require_guest_array(uint64_t address, int64_t count, uint32_t stride, uint32_t alignment = 1) {
    wdc_require_guest_index(count, wdc::guest::ram_bytes / stride + 1);
    wdc_require_guest_range(address, static_cast<uint32_t>(count) * stride, alignment);
}
