#pragma once
#include "display_rate.h"

namespace wdc::render {
// Logging for WDC_RENDER_STATS=1, and with WDC_DIAGNOSTIC=1.
bool diagnostics();
// Graphics thread: one screen update by RT64, asked for by a swap or a retrace.
void observe_screen(uint64_t before, uint64_t after, bool explicit_update);
// Game thread.
void record_release(const char* reason);
void record_rate(DisplayRate rate);
void record_picture(uint32_t race_step);
void record_due(double seconds_late);
}
