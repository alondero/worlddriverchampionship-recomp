#include "race_display.h"
#include "game_camera_modern.h"
#include "game_framerate.h"
#include "game_photo_mode.h"
#include "game_scenario.h"
#include "ghost_verifier.h"
#include "graphics_config.h"
#include "guest_context.h"
#include "log.h"
#include "race_clock.h"
#include "race_globals.h"
#include "race_motion.h"
#include "presentation_hooks.h"
#include "race_telemetry.h"
#include "render_statistics.h"
#include "savestate.h"
#include "ultramodern/swap_presentation.hpp"
#include "ultramodern/ultramodern.hpp"
#include "guest_globals.h"
#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <mutex>
#include <string_view>
#include <thread>

extern "C" {
void rsp_leave_idle(uint8_t*, recomp_context*); // shows the last picture and leaves no task running
void osRecvMesg_recomp(uint8_t*, recomp_context*);
void osViSwapBuffer_recomp(uint8_t*, recomp_context*);
}

namespace wdc::race_display {
namespace {
namespace race = render::race;
using render::DisplayRate;

double now() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// WDC_DISPLAY_HZ=<number> or <numerator>/<denominator>, instead of the setting.
DisplayRate rate_from_environment() {
    const char* value = std::getenv("WDC_DISPLAY_HZ");
    if (!value) return {};
    DisplayRate rate;
    const std::string_view text(value);
    const auto end = text.data() + text.size();
    auto [next, error] = std::from_chars(value, end, rate.numerator);
    if (error == std::errc{} && next != end && *next == '/') {
        const auto denominator = std::from_chars(next + 1, end, rate.denominator);
        next = denominator.ptr;
        error = denominator.ec;
    }
    if (error == std::errc{} && next == end && rate.supported()) return rate;
    wdc::log(wdc::LogLevel::Warn, "[wdc:render] invalid WDC_DISPLAY_HZ\n");
    return {};
}
DisplayRate wanted_rate() {
    static const DisplayRate from_environment = rate_from_environment();
    if (from_environment.supported()) return from_environment;
#ifdef WDC_PLAYER // the headless build has no settings
    const auto settings = graphics::snapshot();
    switch (settings.frame_rate) {
    case graphics::FrameRateMode::Display: return {ultramodern::get_display_refresh_rate(), 1};
    case graphics::FrameRateMode::Custom:
        return DisplayRate::from_millihertz(unsigned(std::lround(settings.custom_rate * 1000)));
    default: break;
    }
#endif
    return {};
}

// The input worker reports samples here; the game thread plans with them.
std::mutex clock_mutex;
render::RaceClock race_clock;

// Set by the runtime around each requested screen update, on its thread.
thread_local bool requested_update = false;

// Game thread only.
struct Display {
    render::RaceMotion motion;
    double shown = 1, due = 0, begun = 0;
    uint64_t restored = 0;
    bool presenting = false; // the swap shows pictures when asked, not on a retrace
    bool drawing = false;    // between begin_drawing and finish_drawing
    render::PictureReadback readback;
} display;

// Graphics thread: whether the task it runs may leave its picture on the GPU. The
// game thread settles it before it submits the picture's drawing task, and changes it
// again only when that is done.
std::atomic<bool> keep_on_gpu{};

void present_on_swap(bool enabled) {
    if (display.presenting == enabled) return;
    ultramodern::set_swap_presentation(enabled, {[](bool active) { requested_update = active; }});
    display.presenting = enabled;
}

void wait_until_due(uint8_t* rdram) {
    {
        std::lock_guard lock(clock_mutex);
        race_clock.prepared(now() - display.begun);
    }
    for (double left; (left = display.due - now()) > 0;) {
        if (left > 0.002) {
            wait(rdram);
        } else {
            ultramodern::wait_for_external_message_timed(rdram, 0);
            ultramodern::check_running_queue(rdram);
            std::this_thread::sleep_for(std::chrono::duration<double>(std::min(left, 0.0002)));
        }
    }
    render::record_due(now() - display.due);
}
}

void release(const char* reason) {
    if (display.presenting) render::record_release(reason);
    present_on_swap(false);
    display.motion.forget();
    display.readback.restart();
    framerate::set_picture(true, 1);
    std::lock_guard lock(clock_mutex);
    race_clock.restart();
}

bool active(uint8_t* rdram) {
    const DisplayRate rate = wanted_rate();
    // Every race takes 30 samples a second. The check only guards the clock.
    if (!rate.supported() || !rdram || race::word(rdram, globals::sample_poll_divider.address) != 1 || race::word(rdram, globals::sample_step.address) != 0 ||
        race::word(rdram, race::step_lo) != timebase::sample_counts(1)) {
        release("no display rate");
        return false;
    }
    bool changed;
    {
        std::lock_guard lock(clock_mutex);
        changed = !(race_clock.rate() == rate);
        if (changed) race_clock.set_rate(rate);
    }
    if (changed || !display.presenting) render::record_rate(rate);
    if (const uint64_t restored = state::restore_generation(); restored != display.restored) {
        display.restored = restored;
        release("checkpoint restore");
    }
    present_on_swap(true);
    return true;
}

Picture next_picture(uint8_t* rdram) {
    render::RaceClock::Picture picture;
    {
        std::lock_guard lock(clock_mutex);
        picture = race_clock.next(now(), race::word(rdram, globals::samples_waiting.address));
    }
    if (picture.restarted) display.motion.forget();
    display.shown = picture.shown;
    display.due = picture.due;
    display.begun = now();
    framerate::set_picture(picture.samples != 0, picture.advance);
    render::record_picture(race::word(rdram, globals::race_steps.address));
    return {picture.samples, picture.shown};
}

void show(double share) { display.shown = share; }

void wait(uint8_t* rdram) {
    ultramodern::wait_for_external_message_timed(rdram, 1);
    ultramodern::check_running_queue(rdram);
    display.begun = std::max(display.begun, now());
}

void remember(const uint8_t* rdram) { display.motion.remember(rdram); }
render::RaceMotion& motion() { return display.motion; }

void begin_drawing(uint8_t* rdram) {
    auto& views = camera::modern::views();
    if (!display.presenting) {
        views.begin(rdram, 1.0f);
        return photo::place(rdram);
    }
    display.motion.place(rdram, display.shown);
    views.begin(rdram, float(display.shown));
    photo::place(rdram);
    scenario::race_picture(rdram, display.due);
    display.readback.begin(framerate::counts_picture());
    keep_on_gpu.store(!display.readback.wanted());
    display.drawing = true;
}

// The ROM presents a picture while the next one is drawn. Here it is finished
// and presented at once, so that it comes when it is due; no task is running
// when the race goes back to its sample.
void finish_drawing(uint8_t* rdram, recomp_context* ctx) {
    auto& views = camera::modern::views();
    // Without a display rate the RSP may still work on the picture. It only reads
    // what was copied out of the cameras and scenes for it.
    if (!display.drawing) {
        telemetry::picture(rdram);
        photo::restore(rdram);
        return views.end(rdram);
    }
    recomp_context drain;
    copy_guest_context(drain, *ctx);
    rsp_leave_idle(rdram, &drain);
    display.drawing = false;
    keep_on_gpu.store(false);
    display.readback.finish();
    telemetry::picture(rdram);
    photo::restore(rdram);
    views.end(rdram);
    display.motion.restore(rdram);
}

bool drawing() { return display.drawing; }
render::PictureReadback::Last last_picture() { return display.readback.last(); }
void light_marked() {
    if (!display.drawing) return;
    display.readback.light_marked();
    keep_on_gpu.store(!display.readback.wanted());
}

void sample_arrived() {
    scenario::race_sample();
    std::lock_guard lock(clock_mutex);
    race_clock.arrived(now());
}
}

// framebuffer_swap (src/game_swap.cpp), game thread: its waits for a retrace
// (message queue, 0, OS_MESG_BLOCK) and its swap. A picture drawn at the display's
// rate waits until it is due instead.
extern "C" void wdc_render_swap_wait(uint8_t* rdram, recomp_context* ctx) {
    if (wdc::race_display::display.drawing) ctx->r2 = 0;
    else osRecvMesg_recomp(rdram, ctx);
}
extern "C" void wdc_render_swap_buffer(uint8_t* rdram, recomp_context* ctx) {
    if (wdc::race_display::display.drawing) wdc::race_display::wait_until_due(rdram);
    osViSwapBuffer_recomp(rdram, ctx);
}

// game_dispatch_scenes (src/game_dispatcher.cpp), game thread, before each frame of
// the current scene. Leaving a race gives the screen back.
extern "C" void wdc_render_dispatcher_tick(uint8_t* rdram) {
    wdc::scenario::dispatcher_tick(rdram);
    wdc::verifier::frame(rdram);
    if (!rdram) return;
    const auto callback = wdc::render::race::word(rdram, globals::frame_callback.address);
    if (wdc::race_display::display.presenting && callback != wdc::render::race::race_callback)
        wdc::race_display::release("scene transition");
    if (!wdc::render::diagnostics()) return;
    static uint32_t previous;
    if (callback != previous) wdc::log(wdc::LogLevel::Info, "[wdc:render] dispatcher callback=%08x\n", callback);
    previous = callback;
}

extern "C" const wdc::render::FrameCallbacks* wdc_render_frame_callbacks() {
    using namespace wdc::render;
    static const FrameCallbacks callbacks{
        diagnostics() ? +[](uint64_t before, uint64_t after) { observe_screen(before, after, wdc::race_display::requested_update); } : nullptr,
        [] { return wdc::race_display::requested_update; },
        [] { return wdc::race_display::keep_on_gpu.load(); }};
    return &callbacks;
}
