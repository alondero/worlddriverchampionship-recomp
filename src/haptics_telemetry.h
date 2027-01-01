#pragma once
#include <cstdint>

namespace wdc::haptics {
// Game thread, after each input sample of a race: what the players' cars feel
// like now, or nothing unless the step ran. Reads the first two cars' records
// and never writes guest memory.
void sample(uint8_t* rdram, bool running, float seconds);
}
