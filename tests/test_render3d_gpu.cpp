// Draws small worlds with the modern renderer on a real device and reads them
// back. Skipped without a device, like the other tests of this kind: Direct3D 12
// on Windows, elsewhere Vulkan, which also needs a window.
#include "render3d_gpu.h"
#include "render3d_scene.h"
#ifdef _WIN32
#include "common/rt64_plume.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
namespace plume { std::unique_ptr<RenderInterface> CreateD3D12Interface(); }
#else
#include "rt64_player.h"
namespace plume { std::unique_ptr<RenderInterface> CreateVulkanInterface(RenderWindow window); }
#endif
#include <algorithm>
#include <cmath>

using namespace plume;
using namespace wdc::render3d;

namespace {
#ifdef _WIN32
constexpr bool spirv = false;
#else
constexpr bool spirv = true;
#endif
constexpr RenderFormat bytes = RenderFormat::B8G8R8A8_UNORM;
constexpr uint32_t width = 160, height = 96;

struct Picture {
    std::vector<Vec4> pixels;
    Vec4 at(uint32_t x, uint32_t y) const { return pixels[size_t(y) * width + x]; }
    // The mean of a 5x5 square in the middle of `p` on screen, linear.
    Vec3 near(const View& view, Vec3 p) const {
        const Vec4 v = project(view_projection(view.camera), p);
        const int x = int((v.x / v.w * 0.5f + 0.5f) * width), y = int((0.5f - v.y / v.w * 0.5f) * height);
        Vec3 sum;
        for (int dy = -2; dy <= 2; ++dy)
            for (int dx = -2; dx <= 2; ++dx) {
                const Vec4 c = at(uint32_t(std::clamp(x + dx, 0, int(width) - 1)), uint32_t(std::clamp(y + dy, 0, int(height) - 1)));
                sum = sum + linear({c.x, c.y, c.z}) * (1.0f / 25);
            }
        return sum;
    }
};
float light(Vec3 c) { return dot(c, {0.2126f, 0.7152f, 0.0722f}); }

class Bench {
public:
    explicit Bench(RenderDevice* device) : device_(device), queue_(device->createCommandQueue(RenderCommandListType::DIRECT)),
        list_(queue_->createCommandList()), fence_(device->createCommandFence()), gpu_(device, spirv) {}

    // The second of two equal pictures: then reflections have a last one.
    Picture run(const View& view, const Quality& quality, Vec4 before = {0, 0, 0, 1}) {
        const uint32_t row = (width * 4 + 255) / 256 * 256;
        auto target = device_->createTexture(RenderTextureDesc::ColorTarget(width, height, bytes));
        const RenderTexture* color = target.get();
        auto framebuffer = device_->createFramebuffer(RenderFramebufferDesc(&color, 1));
        auto back = device_->createBuffer(RenderBufferDesc::ReadbackBuffer(uint64_t(row) * height));
        for (int i = 0; i < 2; ++i) {
            list_->begin();
            list_->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(target.get(), RenderTextureLayout::COLOR_WRITE));
            list_->setFramebuffer(framebuffer.get());
            list_->clearColor(0, RenderColor(before.x, before.y, before.z, before.w));
            gpu_.draw(list_.get(), {framebuffer.get(), uint32_t(bytes), 1, 0, 0, width, height}, view, quality);
            list_->barriers(RenderBarrierStage::COPY, RenderTextureBarrier(target.get(), RenderTextureLayout::COPY_SOURCE));
            list_->copyTextureRegion(RenderTextureCopyLocation::PlacedFootprint(back.get(), bytes, width, height, 1, row / 4),
                RenderTextureCopyLocation::Subresource(target.get()));
            list_->end();
            const RenderCommandList* lists = list_.get();
            queue_->executeCommandLists(&lists, 1, nullptr, 0, nullptr, 0, fence_.get());
            queue_->waitForCommandFence(fence_.get());
        }
        Picture out;
        const auto* from = static_cast<const uint8_t*>(back->map());
        for (uint32_t y = 0; y < height; ++y)
            for (uint32_t x = 0; x < width; ++x) {
                const uint8_t* p = from + y * row + x * 4;
                out.pixels.push_back({float(p[2]) / 255, float(p[1]) / 255, float(p[0]) / 255, float(p[3]) / 255});
            }
        back->unmap();
        return out;
    }
private:
    RenderDevice* device_;
    std::unique_ptr<RenderCommandQueue> queue_;
    std::unique_ptr<RenderCommandList> list_;
    std::unique_ptr<RenderCommandFence> fence_;
    Gpu gpu_;
};

bool fail(const char* what, double value) {
    std::fprintf(stderr, "%s (%g)\n", what, value);
    return false;
}

Material paint(Vec3 color) {
    Material m;
    m.base = {color.x, color.y, color.z, 1};
    m.roughness = 0.9f;
    return m;
}
ModelRef ground(Material material) {
    Builder b;
    const uint32_t m = b.material(material);
    const Corner a{{-200, -200, 0}, {}, {}}, c{{200, -200, 0}, {}, {}}, d{{200, 200, 0}, {}, {}}, e{{-200, 200, 0}, {}, {}};
    b.triangle(a, c, d, m);
    b.triangle(a, d, e, m);
    return b.finish(40, 0);
}
ModelRef box(Vec3 half, Material material) {
    Builder b;
    const uint32_t m = b.material(material);
    for (int axis = 0; axis < 3; ++axis)
        for (float side : {-1.0f, 1.0f}) {
            const Vec3 axes[3] = {{half.x, 0, 0}, {0, half.y, 0}, {0, 0, half.z}};
            const Vec3 out = axes[axis] * side, u = axes[(axis + 1) % 3] * side, v = axes[(axis + 2) % 3];
            const Corner p{out - u - v, {}, {}}, q{out + u - v, {}, {}}, r{out + u + v, {}, {}}, s{out - u + v, {}, {}};
            b.triangle(p, q, r, m);
            b.triangle(p, r, s, m);
        }
    return b.finish(40, 0);
}
Draw place(ModelRef model, Vec3 at) {
    Draw d;
    d.model = std::move(model);
    d.pose.origin = at;
    d.world = d.model->radius > 100; // the ground is no car
    return d;
}
View world(Vec3 eye, Vec3 to) {
    View v;
    v.camera.position = eye;
    v.camera.forward = normalize(to - eye);
    v.camera.left = normalize(cross({0, 0, 1}, v.camera.forward));
    v.camera.up = cross(v.camera.forward, v.camera.left);
    v.camera.half_height = 0.5f;
    v.camera.half_width = 0.5f * width / height;
    v.weather.to_sun = normalize({0, 1, 1});
    v.reflection_at = {0, 0, 1};
    return v;
}
// Only what a case is about.
Quality plain() {
    Quality q;
    q.shadows = q.occlusion = q.surroundings = false;
    q.bloom = q.vignette = q.sharpening = 0;
    q.tone_mapping = 0;
    q.saturation = 1;
    return q;
}

// The near box hides the far one, whichever is drawn first.
bool depth(Bench& bench) {
    const auto red = box({1, 1, 1}, paint({0.8f, 0.05f, 0.05f})), green = box({1, 1, 1}, paint({0.05f, 0.8f, 0.05f}));
    for (int order = 0; order < 2; ++order) {
        View v = world({-10, 0, 1}, {0, 0, 1});
        v.draws = {place(red, {0, 0, 1}), place(green, {0.9f + 2, 0, 1})};
        v.draws[0].world = v.draws[1].world = true;
        if (order) std::swap(v.draws[0], v.draws[1]);
        const Vec3 c = bench.run(v, plain()).near(v, {-1, 0, 1});
        if (!(c.x > c.y * 4)) return fail("the far box shows through the near one, order", order);
    }
    return true;
}

bool shadow(Bench& bench) {
    View v = world({-12, 0, 6}, {0, 0, 0});
    v.weather.to_sun = normalize({0, 1, 1});
    v.draws = {place(ground(paint({0.5f, 0.5f, 0.5f})), {}), place(box({1, 1, 1}, paint({0.5f, 0.5f, 0.5f})), {0, 0, 3})};
    Quality q = plain();
    const Picture without = bench.run(v, q);
    q.shadows = true;
    const Picture with_shadow = bench.run(v, q);
    // The sun stands at 45 degrees toward +y: the shadow of a box 3 m up is 3 m toward -y.
    const float dark = light(with_shadow.near(v, {0, -3, 0})), lit = light(with_shadow.near(v, {0, 4, 0})), before = light(without.near(v, {0, -3, 0}));
    if (!(dark < lit * 0.6f)) return fail("the shadow is not darker than the ground beside it", dark / lit);
    if (!(dark < before * 0.6f)) return fail("shadows change nothing", dark / before);
    if (std::fabs(lit / light(without.near(v, {0, 4, 0})) - 1) > 0.05f) return fail("a shadow where there is none", lit);
    return true;
}

// At night the road in the lamps' cone is much brighter than the road beside and behind them.
bool headlight(Bench& bench) {
    View v = world({-14, 0, 7}, {2, 0, 0});
    v.weather.night = true;
    v.weather.sun = {};
    v.weather.sky = {0.01f, 0.01f, 0.02f};
    v.weather.ground = {0.005f, 0.005f, 0.005f};
    v.draws = {place(ground(paint({0.3f, 0.3f, 0.3f})), {})};
    v.lights = {{{0, 0, 0.7f}, 60, normalize({1, 0, -0.1f}), 0.985f, 0.8f, {60, 57, 52}}};
    const Picture p = bench.run(v, plain());
    const float inside = light(p.near(v, {7, 0, 0})), behind = light(p.near(v, {-4, 0, 0})), beside = light(p.near(v, {2, 6, 0}));
    if (!(inside > behind * 5)) return fail("the cone is not brighter than the road behind the lamp", inside / behind);
    return inside > beside * 5 || fail("the cone is not brighter than the road beside it", inside / beside);
}

// Clear coat mirrors the surroundings more, the flatter the view.
bool fresnel(Bench& bench) {
    Material coat = paint({0.02f, 0.02f, 0.02f});
    coat.surface = Surface::Glass;
    coat.roughness = 0.1f;
    coat.clearcoat = 1;
    Material bright = paint({0.8f, 0.8f, 0.8f});
    bright.surface = Surface::Lit;
    const auto mirrored = [&](float height) {
        View v = world({-8, 0, height}, {0, 0, 0});
        v.weather.sun = {};
        v.weather.sky = {0.2f, 0.2f, 0.2f};
        v.cut = true;
        v.draws = {place(ground(coat), {}), place(box({1, 60, 60}, bright), {40, 0, 30})};
        v.draws[1].world = true;
        v.draws[0].world = false; // what is mirrored is the wall alone
        v.draws[0].casts_shadow = false;
        Quality q = plain();
        q.surroundings = true;
        return light(bench.run(v, q).near(v, {0, 0, 0}));
    };
    const float flat = mirrored(0.9f), steep = mirrored(12);
    return flat > steep * 2 || fail("a flat view does not reflect more than a steep one", flat / steep);
}

// A box close above the ground takes light from under it, without any sun.
bool occlusion(Bench& bench) {
    View v = world({-6, 0, 3}, {0, 0, 0});
    v.weather.sun = {};
    v.draws = {place(ground(paint({0.5f, 0.5f, 0.5f})), {}), place(box({1, 1, 1}, paint({0.5f, 0.5f, 0.5f})), {0, 0, 1.0f})};
    v.draws[1].world = true;
    Quality q = plain();
    const float before = light(bench.run(v, q).near(v, {-1.15f, 0, 0}));
    q.occlusion = true;
    const Picture p = bench.run(v, q);
    const float corner = light(p.near(v, {-1.15f, 0, 0})), open = light(p.near(v, {-2.2f, 2.6f, 0}));
    if (!(corner < before * 0.9f)) return fail("no shade in a corner", corner / before);
    return corner < open * 0.95f || fail("a corner is as light as open ground", corner / open);
}

// Without a backdrop only the model covers what was in the picture.
bool overlay(Bench& bench) {
    View v = world({-8, 0, 1}, {0, 0, 1});
    v.backdrop = false;
    v.draws = {place(box({1, 1, 1}, paint({0.8f, 0.05f, 0.05f})), {0, 0, 1})};
    const Picture p = bench.run(v, plain(), {0, 0, 1, 1});
    const Vec4 corner = p.at(3, 3);
    if (std::fabs(corner.z - 1) > 0.01f || corner.x > 0.01f) return fail("the picture beside the model changed", corner.z);
    const Vec3 c = p.near(v, {-1, 0, 1});
    return c.x > c.z * 4 || fail("the model is not in the picture", c.x);
}

// Smoke and sparks far away are as clear as near ones, and hidden behind things.
bool sprites(Bench& bench) {
    const auto level = [](Vec3 c) { return (c.x + c.y + c.z) / 3; };
    for (const float shine : {0.0f, 1.0f}) {
        View v = world({-30, 0, 2}, {0, 0, 2});
        v.draws.clear();
        v.weather.sun = {};
        v.weather.fog_density = 0;
        const Picture before = bench.run(v, plain());
        Sprite s;
        s.position = {0, 0, 2};
        s.size = 2.5f;
        s.softness = shine > 0 ? 0.0f : 1.0f;
        s.shine = shine;
        s.color = {4, 4, 4, 1};
        s.picture = shine > 0 ? 1.0f : 2.0f;
        v.sprites = {s};
        const float with = level(bench.run(v, plain()).near(v, {0, 0, 2})), without = level(before.near(v, {0, 0, 2}));
        if (std::fabs(with - without) < 0.1f) return fail("nothing 30 m away", with - without);
        v.draws = {place(box({1, 4, 4}, paint({0.1f, 0.1f, 0.1f})), {-8, 0, 2})};
        const float covered = level(bench.run(v, plain()).near(v, {0, 0, 2}));
        v.sprites.clear();
        if (std::fabs(covered - level(bench.run(v, plain()).near(v, {0, 0, 2}))) > 0.02f) return fail("seen through a box", covered);
    }
    return true;
}

// Wet asphalt mirrors a lit wall that stands on it.
bool wet(Bench& bench) {
    Material road = paint({0.1f, 0.1f, 0.1f});
    road.surface = Surface::Asphalt;
    road.roughness = 0.85f;
    Material sign = paint({0.1f, 0.9f, 0.1f});
    sign.surface = Surface::Lit;
    const auto green = [&](float wetness) {
        View v = world({-10, 0, 1.2f}, {0, 0, 0.3f});
        v.weather.sun = {};
        v.weather.sky = {0.1f, 0.1f, 0.1f};
        v.weather.wetness = wetness;
        v.draws = {place(ground(road), {}), place(box({0.5f, 30, 4}, sign), {6, 0, 4})};
        v.draws[1].world = true;
        const Vec3 c = bench.run(v, plain()).near(v, {1, 0, 0});
        return c.y / std::max(c.x, 1e-4f);
    };
    const float dry = green(0), rain = green(1);
    return rain > dry * 1.5f || fail("a wet road does not mirror the wall", rain / dry);
}
}

int main(int argc, char** argv) {
    const std::pair<const char*, bool (*)(Bench&)> cases[] = {{"depth", depth}, {"shadow", shadow}, {"headlight", headlight}, {"fresnel", fresnel},
        {"occlusion", occlusion}, {"overlay", overlay}, {"wet", wet}, {"sprites", sprites}};
    const std::string wanted = argc > 1 ? argv[1] : "";
    const auto found = std::find_if(std::begin(cases), std::end(cases), [&](const auto& c) { return wanted == c.first; });
    if (found == std::end(cases)) return 2;
#ifdef _WIN32
    auto api = CreateD3D12Interface();
    constexpr int skipped = 77;
#else
    using rt64_player::skipped;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return skipped;
    SDL_Window* window = SDL_CreateWindow("render3d", 0, 0, 64, 64, SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN);
    if (!window) return skipped;
    auto api = CreateVulkanInterface(window);
#endif
    auto device = api ? api->createDevice() : nullptr;
    if (!device) {
        std::fprintf(stderr, "no device\n");
        return skipped;
    }
    Bench bench(device.get());
    return found->second(bench) ? 0 : 1;
}
