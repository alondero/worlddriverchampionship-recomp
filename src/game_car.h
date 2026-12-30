#pragma once
#include "guest_call.h"
#include "guest_globals.h"

// The race/menu car array: USA cars, 0x18A0-byte game-owned objects.
namespace wdc::car {
inline constexpr uint32_t car_bytes = 0x18A0u;
constexpr gpr object(int32_t index) { return guest::address(globals::cars.address + uint32_t(index) * car_bytes); }
}
