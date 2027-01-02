#pragma once
#include "recomp.h"
#include <cstdint>
#include <string>

namespace plume {
struct RenderDevice;
}
namespace wdc::graphics {
struct Settings;
}

// The native renderer of races: Graphics -> Renderer -> Modern. While the game
// queues a view, src/render3d_extract.h reads it into a View instead of BOSS
// drawing it. In the game's command list stands one rectangle with a fill color
// that no clear of the game has. When RT64 comes to it, the hook of patch 0046
// draws the view there. The race panel, menus and fades come after it in the
// list and are drawn over it as always.
namespace wdc::render3d {

// Game thread. True when this view is being recorded: the caller then queues
// nothing for BOSS. `scene` is a layout::Scene whose camera is set up.
bool begin_view(const uint8_t* rdram, gpr scene);
// Whether a view is being recorded. Each of the following adds to it, or does nothing.
bool recording();
void record_sky();
void record_car(gpr car);       // layout::Car
void record_object(gpr object); // track::CourseObject
void record_smoke(gpr smoke);   // layout::Smoke
// Ends the view of `scene`, whichever began last, and returns the fill color of its
// rectangle, 0 without one.
uint32_t end_view(gpr scene);

// Any thread. The choices for the following views.
void choose(const graphics::Settings& settings);
bool chosen(); // the option is on and the device can do it

// Presentation thread: the device of RT64, and its end.
void attach(plume::RenderDevice* device, bool spirv);
void detach();
}
