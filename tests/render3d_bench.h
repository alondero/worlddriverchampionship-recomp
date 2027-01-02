#pragma once
// What the tests share that draw small worlds with the modern renderer on a real
// device and read them back. Skipped without a device, like the other tests of
// this kind: Direct3D 12 on Windows, elsewhere Vulkan, which also needs a window.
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
#include <iterator>
#include <utility>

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
    const Statistics& statistics() const { return gpu_.statistics(); }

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

using Case = std::pair<const char*, bool (*)(Bench&)>;
// Runs the case that the command line names.
template <size_t count> int run_case(const Case (&cases)[count], int argc, char** argv) {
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
}
