#pragma once
#include "guest_call.h"

// The race/menu car array: USA 800BA7F0, 0x18A0-byte game-owned objects.
namespace wdc::car {
inline constexpr uint32_t cars = 0x800BA7F0u;
inline constexpr uint32_t car_bytes = 0x18A0u;
constexpr gpr object(int32_t index) { return guest::address(cars + uint32_t(index) * car_bytes); }
}
