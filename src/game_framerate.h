#pragma once

#include <cstdint>

namespace wdc::framerate {
// SDL thread publishes the saved preference. The game latches it at the next
// input-worker startup, before the ROM initializes its divider and timestep.
void configure(bool native_60fps);

// Latches the rate for a new input worker and returns the poll divider to
// use. Game thread, before the worker starts; may read the scene id.
int32_t start_worker(uint8_t* rdram, uint32_t callback, int32_t divider);
// Per-sample corrections for the latched rate, safe from any game thread.
float animation_scale();
int action_lifetime(int samples);
bool starts_stock_sample(int32_t step);
bool ends_stock_sample(int32_t step);
float stock_sample_seconds(float seconds);
// Whether logic that counts input samples, race pictures or rounds of the input
// worker counts this one. Always at the stock rate.
bool counts_sample(uint8_t* rdram);
void begin_race_frame(uint8_t* rdram);
bool counts_frame();
bool counts_worker_round();
uint32_t stock_age(uint32_t samples);
}
