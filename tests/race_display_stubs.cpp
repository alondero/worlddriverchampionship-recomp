#include "game_scenario.h"
#include "game_photo_mode.h"
#include "game_replay_director.h"
#include "haptics_telemetry.h"
#include "race_display.h"

// For tests without a display: every frame is the ROM's own.
extern "C" {
void osRecvMesg_recomp(uint8_t*, recomp_context*);
void osViSwapBuffer_recomp(uint8_t*, recomp_context*);
void wdc_render_swap_wait(uint8_t* rdram, recomp_context* ctx) { osRecvMesg_recomp(rdram, ctx); }
void wdc_render_swap_buffer(uint8_t* rdram, recomp_context* ctx) { osViSwapBuffer_recomp(rdram, ctx); }
}

void wdc::scenario::race_step(const uint8_t*) {}
void wdc::scenario::drive(uint8_t*) {}
void wdc::haptics::sample(uint8_t*, bool, float) {}

namespace wdc::race_display {
bool active(uint8_t*) { return false; }
Picture next_picture(uint8_t*) { return {}; }
void wait(uint8_t*) {}
void remember(const uint8_t*) {}
void begin_drawing(uint8_t*) {}
void finish_drawing(uint8_t*, recomp_context*) {}
bool drawing() { return false; }
render::PictureReadback::Last last_picture() { return render::PictureReadback::Last::kept; }
void light_marked() {}
void release(const char*) {}
void sample_arrived() {}
void show(double) {}
}
namespace wdc::photo {
void frame(uint8_t*, const guest::Frame&) {}
bool holds_menu() { return false; }
}
namespace wdc::director {
bool begin_frame(uint8_t*, const guest::Frame&) { return false; }
Plan plan(double) { return {}; }
bool hurries(const uint8_t*) { return false; }
void respond(bool) {}
void responded() {}
}
