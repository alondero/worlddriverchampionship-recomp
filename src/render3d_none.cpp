// A build without the frontend has no modern renderer: BOSS draws everything.
#include "render3d.h"

namespace wdc::render3d {
bool begin_view(const uint8_t*, gpr) { return false; }
bool recording() { return false; }
void record_sky() {}
void record_car(gpr) {}
void record_object(gpr) {}
void record_smoke(gpr) {}
uint32_t end_view(gpr) { return 0; }
void choose(const graphics::Settings&) {}
bool chosen() { return false; }
void attach(plume::RenderDevice*, bool) {}
void detach() {}
}
