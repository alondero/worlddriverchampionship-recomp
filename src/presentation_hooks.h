#pragma once
#include <cstdint>

namespace wdc::render {
// Graphics thread, around RT64's screen updates. Installed when the renderer is
// created and valid until shutdown. src/race_display.cpp.
struct FrameCallbacks {
    // Optional: RT64's present ids before and after an update.
    void (*screen_updated)(uint64_t previous_id, uint64_t current_id);
    // True for an update that a swap asked for. RT64 then presents the picture
    // even when the video registers and RAM look the same as before.
    bool (*force_present)();
    // True for a task whose picture nobody reads from RDRAM.
    bool (*skip_readback)();
};
}

extern "C" const wdc::render::FrameCallbacks* wdc_render_frame_callbacks();
