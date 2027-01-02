// RT64 owns raw RDP decoding and GPU presentation; BOSS RSP remains translated.
#define HLSL_CPU
#include "hle/rt64_application.h"
#include "log.h"
#include "hle/rt64_state.h"
#include "hle/rt64_rdp.h"
#include "render/rt64_shader_library.h"
#include "ultramodern/renderer_context.hpp"
#include "librecomp/game.hpp"
#include "boss_rsp.h"
#include "dynamic_resolution.h"
#include "graphics_rt64.h"
#include "presentation_hooks.h"
#include "game_camera.h"
#include "game_hud.h"
#include "game_scenario.h"
#include "perf_metrics.h"
#include "rdp_capture.h"
#include "rdp_worker.h"
#include "texture_packs.h"
#include "render3d.h"
#include "common/rt64_filesystem_zip.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <thread>

namespace {
uint8_t header[64]{}, imem[4096]{}, renderer_dmem[4096]{};
uint32_t mi{}, dpc[8]{};
// Presents move it, and the graphics thread takes its scale over before a task.
std::mutex resolution_mutex;
wdc::dynamic_resolution::Controller resolution_controller;
std::atomic<bool> dynamic_resolution_used{};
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

    wdc::graphics::Settings settings;
    float aspect_target = 0.0f, used_dynamic_scale = 0.0f;
    bool hud_active = false;
    bool ticker_active = false;
    uint32_t hud_left = 0, hud_right = 0;
    wdc::hud::Side hud_side = wdc::hud::Side::automatic;
    RT64::ExtendedAlignment saved_rect;
    float rect_scale = 1.0f;
    wdc::hud::RdpTask frame;
    void end_hud() {
        if (!hud_active) return;
        app->state->rdp->setRectAlign(saved_rect);
        app->state->rdp->popScissor();
        hud_active = false;
        ticker_active = false;
    }
    void hud_marker(uint32_t payload) {
        end_hud();
        if (payload == wdc::hud::end_marker || wdc::hud::menu_fill_edges(payload) != wdc::hud::FillEdges::none) return;
        auto& rdp = *app->state->rdp;
        if (payload == wdc::hud::menu_right) {
            saved_rect = rdp.extended.global.rect;
            const auto scissor = rdp.scissorRectStack[rdp.scissorStackSize - 1];
            const auto mode = rdp.scissorModeStack[rdp.scissorStackSize - 1];
            rdp.pushScissor();
            // Give the right edge room for RT64's extended-origin rounding.
            // Offset the extra origin so the RDP scissor still ends exactly
            // at the framebuffer width, in 10.2 coordinates.
            const int32_t width = int32_t(rdp.colorImage.width) * 4;
            RT64::ExtendedAlignment scissor_align;
            scissor_align.rightOrigin = G_EX_ORIGIN_RIGHT + G_EX_ORIGIN_RIGHT / 16;
            rdp.setScissor(mode, scissor.ulx, scissor.uly, -width / 16, scissor.lry, scissor_align);
            RT64::ExtendedAlignment rect_align;
            rect_align.leftOrigin = G_EX_ORIGIN_CENTER;
            rect_align.rightOrigin = G_EX_ORIGIN_CENTER;
            rect_align.leftOffset = rect_align.rightOffset = -width / 2;
            rdp.setRectAlign(rect_align);
            hud_active = true;
            ticker_active = true;
            return;
        }
        const auto view = wdc::hud::read_view_marker(payload);
        hud_left = view.left; hud_right = view.right; hud_side = view.side;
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
    void fill_edges(uint32_t rect_w0, uint32_t rect_w1, uint32_t c0, uint32_t c1, wdc::hud::FillEdges edges) {
        auto& rdp = *app->state->rdp;
        const uint32_t cycle = rdp.otherMode.cycleType();
        if (cycle == G_CYC_COPY || cycle == G_CYC_FILL) return;
        const int32_t ulx = (rect_w1 >> 12) & 0xFFF, uly = rect_w1 & 0xFFF;
        const int32_t lrx = (rect_w0 >> 12) & 0xFFF, lry = rect_w0 & 0xFFF;
        const unsigned width = rdp.colorImage.width;
        const auto fills = wdc::hud::edge_fills(ulx, lrx, int16_t(c0 >> 16), int16_t(c1 >> 16), width, rect_scale, edges);
        if (!fills.count) return;
        const auto scissor = rdp.scissorRectStack[rdp.scissorStackSize - 1];
        const auto mode = rdp.scissorModeStack[rdp.scissorStackSize - 1];
        const uint8_t aspect = rdp.extended.global.rectAspect;
        // Stretch coordinates span the output. Keep the ticker backing to
        // the right of the ROM title clip even while that clip is animated.
        const float center = float(width * 2);
        const int32_t clip_left = edges == wdc::hud::FillEdges::right
            ? int32_t(std::floor(center + (scissor.ulx - center) / rect_scale)) : 0;
        rdp.pushScissor();
        rdp.setScissor(mode, clip_left, scissor.uly, int32_t(width * 4), scissor.lry, RT64::ExtendedAlignment{});
        rdp.setRectAspect(G_EX_ASPECT_STRETCH);
        for (unsigned i = 0; i < fills.count; ++i)
            rdp.drawTexRect(fills.fill[i].x0, uly, fills.fill[i].x1, lry, (rect_w1 >> 24) & 7,
                int16_t(fills.fill[i].s), int16_t(c0), 0, int16_t(c1), false, RT64::ExtendedAlignment{});
        rdp.setRectAspect(aspect);
        rdp.popScissor();
    }
    void align_rect(uint32_t w0, uint32_t w1) {
        if (ticker_active) return;
        using wdc::hud::Side, wdc::hud::RectAnchor;
        const auto side = hud_side == Side::left ? RectAnchor::left : hud_side == Side::right ? RectAnchor::right :
            wdc::hud::texrect_anchor(w0, w1, hud_left, hud_right);
        if (hud_side == Side::view_center) {
            // Quarter pixels from the view's middle, which is the same share of the output.
            pin((hud_left + hud_right) / 2);
            return;
        }
        if (side == RectAnchor::center) {
            app->state->rdp->setRectAlign(saved_rect);
            return;
        }
        pin(side == RectAnchor::left ? hud_left : hud_right);
    }
    void pin(unsigned anchor) {
        RT64::ExtendedAlignment align;
        align.leftOrigin = align.rightOrigin = anchor * G_EX_ORIGIN_RIGHT / app->state->rdp->colorImage.width;
        align.leftOffset = align.rightOffset = -int(anchor * 4);
        app->state->rdp->setRectAlign(align);
    }
    // The second of two views clips to the whole picture for the map they share.
    // RT64 takes that for the original picture's width; here it is the output's.
    void widen_scissor(uint32_t w0, uint32_t w1) {
        auto& rdp = *app->state->rdp;
        const uint32_t width = rdp.colorImage.width;
        if (ticker_active || !width || (w0 >> 12 & 0xFFF) != 0 || (w1 >> 12 & 0xFFF) < width * 4) return;
        RT64::ExtendedAlignment align;
        align.leftOrigin = 0;
        align.rightOrigin = G_EX_ORIGIN_RIGHT;
        rdp.setScissor(w1 >> 24 & 3, 0, w0 & 0xFFF, 0, w1 & 0xFFF, align);
    }
    // Nested so it can call the private RT64 hooks. walk_rdp is the tested
    // submission decision; this only performs the calls it asks for.
    struct ChunkSink {
        Renderer* self;
        uint8_t* memory;
        void guest(uint32_t begin, uint32_t until) {
            if (begin < until) self->app->processDisplayLists(memory, begin, until, false);
        }
        void align(uint32_t w0, uint32_t w1) { self->align_rect(w0, w1); }
        void scissor(uint32_t w0, uint32_t w1) { self->widen_scissor(w0, w1); }
        void marker(uint32_t payload) { self->hud_marker(payload); }
        void fill(uint32_t w0, uint32_t w1, uint32_t c0, uint32_t c1, wdc::hud::FillEdges edges) {
            self->fill_edges(w0, w1, c0, c1, edges);
        }
    };
    // The RDP thread, or the graphics worker when there is none. RT64's state and
    // the HUD framing belong to it from a task's first range until the drain.
    void process_rdp(uint8_t* memory, uint32_t start, uint32_t end) {
        wdc::hud::walk_rdp(memory, start, end, hud_active, frame, ChunkSink{this, memory});
    }
    // BOSS supplies aligned, word-swapped RDRAM or DMEM on the graphics worker
    // (range checked by boss_rsp.cpp). The guest command stream is not written.
    void send_rdp(uint8_t* memory, uint32_t start, uint32_t end) {
        wdc::rdp_capture::write(memory, start, end);
        if (rdp_worker) rdp_worker->submit(memory, start, end);
        else process_rdp(memory, start, end);
    }
    std::unique_ptr<wdc::RdpWorker> rdp_worker; // none on a machine with too few processors to gain from it
    // The multiplier that the dynamic resolution wants, 0 with a fixed one. The
    // presents move the controller; here its limits follow the settings.
    static float choose_resolution(const wdc::graphics::Settings& next) {
        // A test's budget in milliseconds, instead of the screen's.
        static const float forced_budget = [] {
            const char* value = std::getenv("WDC_TEST_DRS_TARGET_MS");
            if (!value) return 0.0f;
            char* end = nullptr;
            const float budget = std::strtof(value, &end);
            if (end == value || *end || !std::isfinite(budget) || budget <= 0 || budget > 1000) {
                wdc::log(wdc::LogLevel::Warn, "[wdc] WDC_TEST_DRS_TARGET_MS is not a time from 0 to 1000 ms and is ignored\n");
                return 0.0f;
            }
            wdc::log(wdc::LogLevel::Info, "[wdc] test: dynamic resolution aims for %.3f ms a picture\n", double(budget));
            return budget;
        }();
        const bool original = next.frame_rate == wdc::graphics::FrameRateMode::Original;
        const double rate = original ? 30 : next.frame_rate == wdc::graphics::FrameRateMode::Custom ? next.custom_rate
            : std::max<double>(ultramodern::get_display_refresh_rate(), 30);
        const float picture_ms = float(1000 / rate);
        const bool dynamic = next.resolution == wdc::graphics::dynamic_resolution;
        float scale = 0;
        if (dynamic) {
            std::lock_guard lock(resolution_mutex);
            resolution_controller.configure({float(next.dynamic_least), float(next.dynamic_most),
                forced_budget > 0 ? forced_budget : picture_ms * float(next.dynamic_budget) * 0.01f});
            scale = resolution_controller.scale();
        }
        dynamic_resolution_used.store(dynamic, std::memory_order_relaxed);
        wdc::perf::resolution(dynamic ? scale : float(next.resolution), dynamic, picture_ms);
        return scale;
    }
    // RT64's presentation thread.
    static void presented() {
        const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        wdc::perf::present(now);
        const float gpu_ms = wdc::perf::take_gpu_time();
        if (gpu_ms <= 0 || !dynamic_resolution_used.load(std::memory_order_relaxed)) return;
        std::lock_guard lock(resolution_mutex);
        const float before = resolution_controller.scale(), after = resolution_controller.picture(gpu_ms, now);
        if (before != after)
            wdc::log(wdc::LogLevel::Info, "[wdc:render] dynamic resolution %.1fx to %.1fx\n", before, after);
    }
    uint64_t used_packs = 0; // texture_packs::revision, which starts at 1
    bool packs_on = false;
    // Graphics thread. RT64 takes all packs or none, so one that it cannot open
    // is found here and left out.
    void sync_texture_packs(bool wanted) {
        namespace packs = wdc::texture_packs;
        const bool dump = packs::dumping();
        if (dump == app->state->dumpingTexturesDirectory.empty()) {
            std::error_code error;
            const auto directory = packs::dump_directory();
            if (dump) std::filesystem::create_directories(directory, error);
            if (error) {
                wdc::log(wdc::LogLevel::Error, "[wdc:textures] cannot create the dump folder: %s\n", error.message().c_str());
                packs::set_dumping(false);
            } else {
                app->state->dumpingTexturesDirectory = dump ? directory : std::filesystem::path{};
            }
        }
        const uint64_t revision = packs::revision();
        if (revision == used_packs && wanted == packs_on) return;
        used_packs = revision;
        packs_on = wanted;
        std::vector<RT64::ReplacementDirectory> directories;
        std::string names;
        for (const auto& pack : wanted ? packs::load_order() : std::vector<packs::Pack>{}) {
            std::string problem;
            if (std::filesystem::is_regular_file(pack.path)) {
                const auto archive = RT64::FileSystemZip::create(pack.path, "");
                std::vector<uint8_t> database;
                if (!archive) problem = "It is not a texture pack file";
                else if (archive->load("rt64.json", database))
                    problem = packs::check_database({reinterpret_cast<const char*>(database.data()), database.size()});
            }
            if (!problem.empty()) {
                wdc::log(wdc::LogLevel::Warn, "[wdc:textures] %s is not used: %s\n", pack.name.c_str(), problem.c_str());
                packs::report_problem(pack.name, problem);
                continue;
            }
            directories.emplace_back(pack.path);
            names = pack.name + (names.empty() ? "" : ", ") + names;
        }
        auto& cache = *app->textureCache;
        if (directories.empty() && cache.textureMap.replacementMap.replacementDirectories.empty()) return;
        app->workloadQueue->waitForIdle();
        cache.waitForGPUUploads();
        if (directories.empty()) {
            cache.clearReplacementDirectories();
            wdc::log(wdc::LogLevel::Info, "[wdc:textures] no texture packs in use\n");
        } else if (cache.loadReplacementDirectories(directories)) {
            wdc::log(wdc::LogLevel::Info, "[wdc:textures] using %s\n", names.c_str());
        } else {
            cache.clearReplacementDirectories();
            wdc::log(wdc::LogLevel::Error, "[wdc:textures] the texture packs could not be loaded\n");
        }
    }
    void sync_settings() {
        const auto next = wdc::graphics::snapshot();
        sync_texture_packs(next.texture_packs);
        wdc::render3d::choose(next);
        const auto size = app->core.decodeVI().fbSize();
        const float source = size.y > 0 ? float(size.x) / float(size.y) : 4.0f / 3.0f;
        const float scale = wdc::camera::width_scale();
        const float target = source * scale;
        const float dynamic_scale = choose_resolution(next);
        if (next == settings && target == aspect_target && dynamic_scale == used_dynamic_scale) return;
        const auto old_samples = app->userConfig.antialiasing;
        const auto color_format = app->userConfig.internalColorFormat;
        wdc::graphics::configure(app->userConfig, next, scale, source, dynamic_scale);
        // The console's levels of detail suit its own resolution.
        app->enhancementConfig.textureLOD.scale = next.anisotropy > 1;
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
        used_dynamic_scale = dynamic_scale;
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
        config.detectDataPath = false;
        config.observeWorkloadTiming = [](double device_ms, double) { wdc::perf::gpu_time(device_ms); };
        config.observeSuccessfulPresent = presented;
        if (!wdc::scenario::enabled()) config.dataPath = recomp::get_config_path() / "cache" / "rt64";
        app = std::make_unique<RT64::Application>(core, config);
        // WDC switches between 320x240 racing and 320x480 menu buffers. Both
        // represent the same 4:3 TV output, not square-pixel framebuffers.
        app->enhancementConfig.presentation.removeBlackBorders = false;
        settings = wdc::graphics::snapshot();
        wdc::render3d::choose(settings);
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
        if (valid() && std::thread::hardware_concurrency() >= 3) {
            rdp_worker = std::make_unique<wdc::RdpWorker>([](void* context, uint8_t* memory, uint32_t start, uint32_t end) {
                static_cast<Renderer*>(context)->process_rdp(memory, start, end);
            }, this, [] { ultramodern::set_native_thread_name("RDP Thread"); });
        }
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
        app->core.RDRAM = task_memory;
        app->state->RDRAM = task_memory;
        const bool disable_readback = frame_callbacks && frame_callbacks->skip_readback && frame_callbacks->skip_readback();
        const auto saved_readback = app->state->extended.renderToRAM;
        if (disable_readback) app->state->setRenderToRAM(0);
        sync_settings();
        wdc::rdp_capture::begin_task();
        wdc::rsp::run(task_memory, task, [](void* context, uint8_t* memory, uint32_t start, uint32_t end) {
            static_cast<Renderer*>(context)->send_rdp(memory, start, end);
        }, this, [](void* context) {
            if (auto& worker = static_cast<Renderer*>(context)->rdp_worker) worker->drain();
        });
        end_hud(); // Fail closed if a task ever omits its closing marker.
        frame.fill_edges = wdc::hud::FillEdges::none;
        frame.fill_pending = false;
        wdc::rdp_capture::end_task();
        if (disable_readback) app->state->setRenderToRAM(saved_readback);
    }
    void send_dummy_workload(uint32_t) override {}
    void update_screen() override {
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
    void shutdown() override {
        rdp_worker.reset();
        app->end();
    }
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
