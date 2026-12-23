#pragma once

#include <cstdint>

namespace wdc::audio {
// Whether a pending pitch may not restart an exhausted one-shot voice. Voice
// is 0..9. Guest audio thread of the frame build; reads one game byte.
bool keeps_stopped(uint8_t* rdram, int voice);
}
