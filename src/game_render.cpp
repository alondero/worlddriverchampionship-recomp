#include "recomp.h"
#include "display_rate_draw.h"
#include "race_benchmark.h"

extern "C" void func_8000A30C(uint8_t*, recomp_context*);

// USA func_8000C560's draw (src/game_race_frame.cpp), game thread. It owns the live context and RDRAM
// for the duration of the call. Its original draw owns audio, arena turnover
// and graphics submission. All guest outputs flow back to that same caller.
extern "C" void wdc_render_race_draw(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::render::benchmark::before_draw(rdram) || !wdc::render::draw_at_display_rate(rdram, *ctx))
        func_8000A30C(rdram, ctx);
}
