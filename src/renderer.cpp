// RT64 owns raw RDP decoding and GPU presentation; BOSS RSP remains translated.
#define HLSL_CPU
#include "hle/rt64_application.h"
#include "log.h"
#include "hle/rt64_state.h"
#include "hle/rt64_rdp.h"
#include "render/rt64_shader_library.h"
#include "ultramodern/renderer_context.hpp"
#include "boss_rsp.h"
#include "graphics_rt64.h"
#include "game_camera.h"
#include "game_hud.h"
#include "game_scenario.h"
#include "rdp_capture.h"
#include "render_memory.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <memory>

namespace {
uint8_t header[64]{}, imem[4096]{}, renderer_dmem[4096]{};
uint32_t mi{}, dpc[8]{};
void interrupts() {
    if (mi & 0x20) {
        mi &= ~0x20u;
        wdc::rsp::signal_dp_complete();
    }
}
class Renderer final : public ultramodern::renderer::RendererContext {
    std::unique_ptr<RT64::Application> app;
    uint8_t* const rdram;
    const wdc::render::FrameCallbacks* const frame_callbacks = wdc_render_frame_callbacks();

    std::unique_lock<std::mutex> lock_frame_memory() const {
        return frame_callbacks ? std::unique_lock(frame_callbacks->mutex) : std::unique_lock<std::mutex>();
    }

    wdc::graphics::Settings settings;
    float aspect_target = 0.0f;
    bool hud_active = false;
    bool menu_left_active = false;
    bool menu_bars_active = false;
    int32_t menu_clip_ulx = 0, menu_clip_lrx = 0, menu_clip_uly = 0, menu_clip_lry = 0;
    uint8_t menu_clip_mode = 0;
    uint32_t hud_left = 0, hud_right = 0;
    RT64::ExtendedAlignment saved_rect;
    float rect_scale = 1.0f;
    // Active picture size for this task. H-RES texrects are corrected from a
    // stack copy; a split command keeps its first word until the coefficient
    // arrives in a later BOSS chunk. Guest memory is not modified.
    int32_t picture_logical_h = 0, picture_buffer_h = 0;
    wdc::hud::RdpTask frame;
    void end_hud() {
        if (!hud_active) return;
        app->state->rdp->setRectAlign(saved_rect);
        app->state->rdp->popScissor();
        hud_active = false;
        menu_left_active = false;
        menu_bars_active = false;
    }
    void set_menu_clip() {
        auto& rdp = *app->state->rdp;
        RT64::ExtendedAlignment scissor_align;
        const int32_t center = int32_t(rdp.colorImage.width) * 2;
        if (menu_clip_ulx <= 0) {
            // The left strip runs from the output edge to the title graphic's
            // authentic left boundary.
            scissor_align.leftOrigin = G_EX_ORIGIN_LEFT;
            scissor_align.rightOrigin = G_EX_ORIGIN_CENTER;
            rdp.setScissor(menu_clip_mode, 0, menu_clip_uly, menu_clip_lrx - center, menu_clip_lry, scissor_align);
        }
        else {
            // The main strip keeps the title graphic's authentic right
            // boundary and runs to the output's right edge.
            scissor_align.leftOrigin = G_EX_ORIGIN_CENTER;
            scissor_align.rightOrigin = G_EX_ORIGIN_RIGHT;
            rdp.setScissor(menu_clip_mode, menu_clip_ulx - center, menu_clip_uly, 0, menu_clip_lry, scissor_align);
        }
    }
    void hud_marker(uint32_t payload) {
        end_hud();
        if (payload == wdc::hud::end_marker || payload == wdc::hud::edge_fill) return;
        auto& rdp = *app->state->rdp;
        if (payload == wdc::hud::menu_left || payload == wdc::hud::menu_bars) {
            saved_rect = rdp.extended.global.rect;
            const auto scissor = rdp.scissorRectStack[rdp.scissorStackSize - 1];
            const auto mode = rdp.scissorModeStack[rdp.scissorStackSize - 1];
            menu_clip_ulx = scissor.ulx;
            menu_clip_lrx = scissor.lrx;
            menu_clip_mode = mode;
            menu_clip_uly = scissor.uly;
            menu_clip_lry = scissor.lry;
            rdp.pushScissor();
            set_menu_clip();
            RT64::ExtendedAlignment rect_align;
            const int32_t center = int32_t(rdp.colorImage.width) * 2;
            if (payload == wdc::hud::menu_left) {
                rect_align.leftOrigin = G_EX_ORIGIN_CENTER;
                rect_align.rightOrigin = G_EX_ORIGIN_CENTER;
                rect_align.leftOffset = rect_align.rightOffset = -center;
            }
            else {
                rect_align.leftOrigin = G_EX_ORIGIN_LEFT;
                rect_align.rightOrigin = G_EX_ORIGIN_NONE;
                rect_align.leftOffset = -8 * 4;
            }
            rdp.setRectAlign(rect_align);
            hud_active = true;
            menu_left_active = payload == wdc::hud::menu_left;
            menu_bars_active = payload == wdc::hud::menu_bars;
            return;
        }
        hud_left = payload >> 16; hud_right = payload & 0xFFFF;
        const unsigned width = rdp.colorImage.width;
        if (!width || hud_left >= hud_right || hud_right > width) return;
        saved_rect = rdp.extended.global.rect;
        const auto scissor = rdp.scissorRectStack[rdp.scissorStackSize - 1];
        const auto mode = rdp.scissorModeStack[rdp.scissorStackSize - 1];
        rdp.pushScissor();
        RT64::ExtendedAlignment align;
        align.leftOrigin = hud_left * G_EX_ORIGIN_RIGHT / width;
        align.rightOrigin = hud_right * G_EX_ORIGIN_RIGHT / width;
        // Origins supply the viewport edges; retain the ROM's vertical clip.
        rdp.setScissor(mode, 0, scissor.uly, 0, scissor.lry, align);
        hud_active = true;
    }
    // Called once the bracketed texrect has been processed, so RT64's tile,
    // TMEM and modes are still the art's. Fills use stretch rects, whose
    // 0..width spans the output, over a full-width copy of the scissor.
    void fill_edges(uint32_t rect_w0, uint32_t rect_w1, uint32_t c0, uint32_t c1) {
        auto& rdp = *app->state->rdp;
        const uint32_t cycle = rdp.otherMode.cycleType();
        if (cycle == G_CYC_COPY || cycle == G_CYC_FILL) return;
        const int32_t ulx = (rect_w1 >> 12) & 0xFFF, uly = rect_w1 & 0xFFF;
        const int32_t lrx = (rect_w0 >> 12) & 0xFFF, lry = rect_w0 & 0xFFF;
        const unsigned width = rdp.colorImage.width;
        const auto fills = wdc::hud::edge_fills(ulx, lrx, int16_t(c0 >> 16), int16_t(c1 >> 16), width, rect_scale);
        if (!fills.count) return;
        const auto scissor = rdp.scissorRectStack[rdp.scissorStackSize - 1];
        const auto mode = rdp.scissorModeStack[rdp.scissorStackSize - 1];
        const uint8_t aspect = rdp.extended.global.rectAspect;
        rdp.pushScissor();
        rdp.setScissor(mode, 0, scissor.uly, int32_t(width * 4), scissor.lry, RT64::ExtendedAlignment{});
        rdp.setRectAspect(G_EX_ASPECT_STRETCH);
        for (unsigned i = 0; i < fills.count; ++i)
            rdp.drawTexRect(fills.fill[i].x0, uly, fills.fill[i].x1, lry, (rect_w1 >> 24) & 7,
                int16_t(fills.fill[i].s), int16_t(c0), 0, int16_t(c1), false, RT64::ExtendedAlignment{});
        rdp.setRectAspect(aspect);
        rdp.popScissor();
    }
    void align_rect(uint32_t w0, uint32_t w1) {
        if (menu_left_active || menu_bars_active) return;
        const float midpoint = float(hud_left + hud_right) * 2.0f;
        const float rect_center = float(((w0 >> 12) & 4095) + ((w1 >> 12) & 4095)) / 2.0f;
        const unsigned anchor = rect_center < midpoint ? hud_left : hud_right;
        RT64::ExtendedAlignment align;
        align.leftOrigin = align.rightOrigin = anchor * G_EX_ORIGIN_RIGHT / app->state->rdp->colorImage.width;
        align.leftOffset = align.rightOffset = -int(anchor * 4);
        app->state->rdp->setRectAlign(align);
    }
    // Nested so it can call the private RT64 hooks. walk_rdp is the tested
    // submission decision; this only performs the calls it asks for.
    struct ChunkSink {
        Renderer* self;
        uint8_t* memory;
        void guest(uint32_t begin, uint32_t until) {
            if (begin < until) self->app->processDisplayLists(memory, begin, until, false);
        }
        void corrected(wdc::hud::Texrect fixed) {
            alignas(8) uint32_t local[4] = {fixed.w0, fixed.w1, fixed.w2, fixed.w3};
            self->app->processDisplayLists(reinterpret_cast<uint8_t*>(local), 0, 16, false);
        }
        void align(uint32_t w0, uint32_t w1) { self->align_rect(w0, w1); }
        void marker(uint32_t payload) { self->hud_marker(payload); }
        void fill(uint32_t w0, uint32_t w1, uint32_t c0, uint32_t c1) {
            self->fill_edges(w0, w1, c0, c1);
        }
        void held(uint32_t w0, uint32_t w1) {
            alignas(8) uint32_t pending[2] = {w0, w1};
            self->app->processDisplayLists(reinterpret_cast<uint8_t*>(pending), 0, 8, false);
        }
    };
    void send_rdp(uint8_t* memory, uint32_t start, uint32_t end) {
        wdc::rdp_capture::write(memory, start, end);
        // BOSS supplies aligned, word-swapped RDRAM or DMEM synchronously on
        // the graphics worker (range checked by boss_rsp.cpp). The picture
        // size was read from RDRAM, not from this buffer. Corrections are a
        // 16-byte stack copy; the guest command stream is not written.
        wdc::hud::walk_rdp(memory, start, end, picture_logical_h, picture_buffer_h,
                           hud_active, frame, ChunkSink{this, memory});
    }
    void sync_settings() {
        const auto next = wdc::graphics::snapshot();
        const auto size = app->core.decodeVI().fbSize();
        const float source = size.y > 0 ? float(size.x) / float(size.y) : 4.0f / 3.0f;
        const float scale = wdc::camera::width_scale();
        const float target = source * scale;
        if (next == settings && target == aspect_target) return;
        const auto old_samples = app->userConfig.antialiasing;
        const auto color_format = app->userConfig.internalColorFormat;
        wdc::graphics::configure(app->userConfig, next, scale, source);
        // RT64 allocates color-format-dependent shaders during setup only.
        app->userConfig.internalColorFormat = color_format;
        const auto counts = app->device->getSampleCountsSupported(RT64::RenderTarget::colorBufferFormat(app->shaderLibrary->usesHDR)) &
            app->device->getSampleCountsSupported(RT64::RenderTarget::depthBufferFormat());
        if (!(counts & app->userConfig.msaaSampleCount())) {
            app->userConfig.antialiasing = RT64::UserConfiguration::Antialiasing::None;
            wdc::log(wdc::LogLevel::Warn, "[wdc] requested MSAA unsupported; using no MSAA\n");
        }
        app->updateUserConfig(true);
        if (old_samples != app->userConfig.antialiasing) app->updateMultisampling();
        settings = next;
        aspect_target = target;
        rect_scale = scale; // RT64 shrinks regular rects by exactly this factor
    }
public:
    Renderer(uint8_t* memory, ultramodern::renderer::WindowHandle window) : rdram(memory) {
        RT64::Application::Core core{};
#ifdef _WIN32
        core.window = window.window;
#else
        core.window = window;
#endif
        core.HEADER = header;
        core.RDRAM = memory;
        core.DMEM = renderer_dmem;
        core.IMEM = imem;
        core.checkInterrupts = interrupts;
        core.MI_INTR_REG = &mi;
        core.DPC_START_REG = &dpc[0];
        core.DPC_END_REG = &dpc[1];
        core.DPC_CURRENT_REG = &dpc[2];
        core.DPC_STATUS_REG = &dpc[3];
        core.DPC_CLOCK_REG = &dpc[4];
        core.DPC_BUFBUSY_REG = &dpc[5];
        core.DPC_PIPEBUSY_REG = &dpc[6];
        core.DPC_TMEM_REG = &dpc[7];
        auto* vi = ultramodern::renderer::get_vi_regs();
#define VI(field) core.field = &vi->field
        VI(VI_STATUS_REG); VI(VI_ORIGIN_REG); VI(VI_WIDTH_REG); VI(VI_INTR_REG);
        VI(VI_V_CURRENT_LINE_REG); VI(VI_TIMING_REG); VI(VI_V_SYNC_REG);
        VI(VI_H_SYNC_REG); VI(VI_LEAP_REG); VI(VI_H_START_REG); VI(VI_V_START_REG);
        VI(VI_V_BURST_REG); VI(VI_X_SCALE_REG); VI(VI_Y_SCALE_REG);
#undef VI
        RT64::ApplicationConfiguration config;
        config.appId = "WorldDriverChampionshipRecomp";
        config.useConfigurationFile = false;
        if (wdc::scenario::enabled()) config.detectDataPath = false;
        app = std::make_unique<RT64::Application>(core, config);
        // WDC switches between 320x240 racing and 320x480 menu buffers. Both
        // represent the same 4:3 TV output, not square-pixel framebuffers.
        app->enhancementConfig.presentation.removeBlackBorders = false;
        settings = wdc::graphics::snapshot();
        wdc::graphics::configure(app->userConfig, settings);
#ifdef _WIN32
        app->userConfig.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::D3D12;
        auto result = app->setup(window.thread_id);
        chosen_api = ultramodern::renderer::GraphicsApi::D3D12;
#else
        app->userConfig.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Vulkan;
        auto result = app->setup(0);
        chosen_api = ultramodern::renderer::GraphicsApi::Vulkan;
#endif
        setup_result = static_cast<ultramodern::renderer::SetupResult>(result);
        // This pinned RT64 version incorrectly reports Success on DLL failure.
        if (result == RT64::Application::SetupResult::Success && (!app->state || !app->device))
            setup_result = ultramodern::renderer::SetupResult::DynamicLibrariesNotFound;
        if (valid() && app->userConfig.msaaSampleCount() != unsigned(settings.samples))
            wdc::log(wdc::LogLevel::Warn, "[wdc] requested MSAA unsupported; using no MSAA\n");
        wdc::log(wdc::LogLevel::Info, "[wdc] RT64 setup=%d\n", int(result));
    }
    bool valid() override { return setup_result == ultramodern::renderer::SetupResult::Success; }
    bool owns_task_interrupts() const override { return true; }
    bool update_config(const ultramodern::renderer::GraphicsConfig&, const ultramodern::renderer::GraphicsConfig&) override { return false; }
    void enable_instant_present() override {}
    void send_dl(const OSTask* task) override {
        send_dl_from(rdram, task);
    }
    void send_dl_from(uint8_t* task_memory, const OSTask* task) override {
        wdc::scenario::graphics_task();
        auto lock = lock_frame_memory();
        // The next queued screen update can still read this task's image.
        app->core.RDRAM = task_memory;
        app->state->RDRAM = task_memory;
        const bool disable_readback = frame_callbacks && frame_callbacks->disable_readback &&
                                      frame_callbacks->disable_readback(task_memory);
        const auto saved_readback = app->state->extended.renderToRAM;
        if (disable_readback) app->state->setRenderToRAM(0);
        sync_settings();
        wdc::hud::active_picture_size(task_memory, picture_logical_h, picture_buffer_h);
        wdc::rdp_capture::begin_task();
        wdc::rsp::run(task_memory, task, [](void* context, uint8_t* memory, uint32_t start, uint32_t end) {
            static_cast<Renderer*>(context)->send_rdp(memory, start, end);
        }, this);
        wdc::hud::release_held_texrect(frame, ChunkSink{this, nullptr});
        end_hud(); // Fail closed if a task ever omits its closing marker.
        frame.fill_active = frame.fill_pending = false;
        wdc::rdp_capture::end_task();
        if (disable_readback) app->state->setRenderToRAM(saved_readback);
        if (frame_callbacks && frame_callbacks->task_finished) frame_callbacks->task_finished();
    }
    void send_dummy_workload(uint32_t) override {}
    void update_screen() override {
        auto lock = lock_frame_memory();
        sync_settings();
        static uint64_t reported = ~uint64_t{};
        auto* vi = ultramodern::renderer::get_vi_regs();
        uint64_t signature = uint64_t(vi->VI_WIDTH_REG) << 32 | vi->VI_Y_SCALE_REG;
        if (reported != signature && vi->VI_H_START_REG) {
            reported = signature;
            wdc::log(wdc::LogLevel::Trace, "[wdc] VI status=%x width=%u x=%x y=%x h=%x v=%x\n",
                vi->VI_STATUS_REG, vi->VI_WIDTH_REG, vi->VI_X_SCALE_REG,
                vi->VI_Y_SCALE_REG, vi->VI_H_START_REG, vi->VI_V_START_REG);
        }
        const auto previous_id = app->state->presentId;
        app->updateScreen(frame_callbacks && frame_callbacks->force_present && frame_callbacks->force_present());
        if (app->state->presentId != previous_id) wdc::scenario::presentation();
        if (frame_callbacks && frame_callbacks->screen_updated) {
            frame_callbacks->screen_updated(previous_id, app->state->presentId);
        }
    }
    void shutdown() override { app->end(); }
    uint32_t get_display_framerate() const override {
        std::lock_guard lock(app->sharedQueueResources->configurationMutex);
        const auto rate = app->sharedQueueResources->swapChainRate;
        return rate ? rate : 60;
    }
    float get_resolution_scale() const override {
        // RT64's actual VI-derived scale handles both 240-line racing and
        // 480-line menus; a hard-coded reference height would misreport menus.
        std::lock_guard lock(app->sharedQueueResources->configurationMutex);
        return std::max(float(app->sharedQueueResources->resolutionScale.y), 1.0f);
    }
};
}
std::unique_ptr<ultramodern::renderer::RendererContext> wdc_create_renderer(
    uint8_t* memory, ultramodern::renderer::WindowHandle window, bool) {
    return std::make_unique<Renderer>(memory, window);
}
