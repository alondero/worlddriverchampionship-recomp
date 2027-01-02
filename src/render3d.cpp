#include "render3d.h"
#include "graphics_config.h"
#include "log.h"
#include "mod_manager.h"
#include "render3d_extract.h"
#include "render3d_gpu.h"
#include "render_statistics.h"
#include "common/rt64_plume.h"
#include "rt64_render_hooks.h"
#include <array>
#include <atomic>
#include <chrono>
#include <exception>
#include <mutex>

namespace wdc::render3d {
namespace {
// A clear of the game has the same RGBA5551 color in both halves.
constexpr uint32_t marker = 0x5743;
constexpr size_t kept_views = 64; // that may wait for the GPU: pictures in flight times their views

struct Shared {
    std::mutex mutex;
    std::array<ViewRef, kept_views> views; // by number % kept_views
    std::array<uint32_t, kept_views> numbers{};
    Quality quality;
};
Shared shared;
std::atomic<bool> on{false}, usable{false};

std::mutex device_mutex; // the workload thread draws, the presentation thread attaches
plume::RenderDevice* device = nullptr;
bool spirv = false;
std::unique_ptr<Gpu> gpu;

Extractor& extractor() {
    static Extractor made;
    return made;
}
uint32_t last_number = 0;

// What the game thread spends on reading the scene, for WDC_RENDER_STATS.
std::atomic<uint64_t> reading_ns{};
struct Reading {
    std::chrono::steady_clock::time_point from;
    bool counts = render::diagnostics();
    Reading() { if (counts) from = std::chrono::steady_clock::now(); }
    ~Reading() { if (counts) reading_ns += uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - from).count()); }
};

ViewRef find(uint32_t number, Quality& quality) {
    std::lock_guard lock(shared.mutex);
    quality = shared.quality;
    return shared.numbers[number % kept_views] == number ? shared.views[number % kept_views] : nullptr;
}

void log_statistics(const Gpu& gpu, double milliseconds) {
    static int views = 0;
    static double sum = 0;
    sum += milliseconds;
    ++views;
    static auto since = std::chrono::steady_clock::now();
    const auto now = std::chrono::steady_clock::now();
    if (now - since < std::chrono::seconds(2)) return;
    since = now;
    const Statistics& s = gpu.statistics();
    log(LogLevel::Info, "[wdc:render3d] %.2f ms to read a view and %.2f ms to record it, %u draws, %u triangles, %u models, %u textures of %llu MB\n",
        double(reading_ns.exchange(0)) / 1e6 / views, sum / views, s.draws, s.triangles, s.models, s.pictures, static_cast<unsigned long long>(s.picture_bytes >> 20));
    views = 0;
    sum = 0;
}

// RT64's workload thread.
bool fill(plume::RenderCommandList* list, const RT64::RenderHookFillTarget& target, uint32_t color) {
    if (color >> 16 != marker || (color & 0xFFFF) == marker) return false;
    Quality quality;
    const ViewRef view = find(color & 0xFFFF, quality);
    std::lock_guard lock(device_mutex);
    if (!view || !device || !usable) return false;
    try {
        if (!gpu) {
            gpu = std::make_unique<Gpu>(device, spirv);
            log(LogLevel::Info, "[wdc:render3d] the modern renderer is on\n");
        }
        const auto before = std::chrono::steady_clock::now();
        gpu->draw(list, {target.framebuffer, uint32_t(target.format), target.samples, target.rect.left, target.rect.top,
            uint32_t(target.rect.right - target.rect.left), uint32_t(target.rect.bottom - target.rect.top)}, *view, quality);
        if (render::diagnostics()) log_statistics(*gpu, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - before).count());
        return true;
    } catch (const std::exception& e) {
        // The next views are BOSS's again.
        usable = false;
        mods::set_models_drawn(false);
        gpu.reset();
        log(LogLevel::Error, "[wdc:render3d] the modern renderer is off: %s\n", e.what());
        return false;
    }
}
}

bool begin_view(const uint8_t* rdram, gpr scene) {
    static bool was_on = false;
    const bool now = chosen();
    if (was_on && !now) extractor().forget();
    was_on = now;
    if (!now) return false;
    const Reading reading;
    using namespace std::chrono;
    static const auto start = steady_clock::now();
    extractor().use_texture_packs(graphics::snapshot().texture_packs);
    extractor().begin(rdram, scene, float(duration_cast<milliseconds>(steady_clock::now() - start).count() % 3600000) * 0.001f);
    return extractor().recording();
}
bool recording() { return extractor().recording(); }
void record_sky() { const Reading reading; extractor().sky(); }
void record_car(gpr car) { const Reading reading; extractor().car(car); }
void record_object(gpr object) { const Reading reading; extractor().object(object); }
void record_smoke(gpr smoke) { const Reading reading; extractor().smoke(smoke); }
uint32_t end_view(gpr scene) {
    const Reading reading;
    ViewRef view = extractor().finish(scene);
    if (!view) return 0;
    last_number = last_number % 0x3FFF + 1; // never `marker`
    std::lock_guard lock(shared.mutex);
    shared.views[last_number % kept_views] = std::move(view);
    shared.numbers[last_number % kept_views] = last_number;
    return marker << 16 | last_number;
}

void choose(const graphics::Settings& s) {
    Quality q;
    const auto& c = s.modern;
    q.samples = uint32_t(c.samples);
    q.shadows = c.shadows != Shadows::Off;
    q.shadow_texels = c.shadows == Shadows::High ? 2048 : c.shadows == Shadows::Medium ? 1536 : 1024;
    q.occlusion = c.occlusion;
    q.surroundings = c.reflections;
    if (s.post.preset == postfx::Preset::Off || s.post.tone_mapping == postfx::ToneMapping::Original) q.tone_mapping = 1;
    else q.tone_mapping = s.post.tone_mapping == postfx::ToneMapping::Agx ? 2 : 1;
    if (s.post.preset != postfx::Preset::Off) q.bloom = float(postfx::resolve(s.post).bloom) * 0.0014f;
    std::lock_guard lock(shared.mutex);
    shared.quality = q;
    on = s.renderer == graphics::Renderer::Modern;
    mods::set_models_drawn(chosen());
}
bool chosen() { return on && usable; }

void attach(plume::RenderDevice* to, bool takes_spirv) {
    std::lock_guard lock(device_mutex);
    gpu.reset();
    device = to;
    spirv = takes_spirv;
    usable = to != nullptr;
    mods::set_models_drawn(chosen());
    RT64::SetRenderFillHook(fill);
}
void detach() {
    std::lock_guard lock(device_mutex);
    usable = false;
    gpu.reset();
    device = nullptr;
}
}
