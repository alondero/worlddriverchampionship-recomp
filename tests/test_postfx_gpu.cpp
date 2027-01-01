// Runs the picture effects on a real device and reads the result back. Like the
// other tests of this kind it is skipped without a device: Direct3D 12 on
// Windows, elsewhere Vulkan, which also needs a window.
#include "postfx.h"
#ifdef _WIN32
#include "common/rt64_plume.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
namespace plume { std::unique_ptr<RenderInterface> CreateD3D12Interface(); }
#else
#include "rt64_player.h"
#endif
#include <cmath>
#include <functional>

using namespace plume;
using namespace wdc::postfx;

namespace {
struct Color { float r, g, b; };
#ifdef _WIN32
constexpr bool spirv = false;
#else
constexpr bool spirv = true;
#endif
constexpr RenderFormat bytes = RenderFormat::B8G8R8A8_UNORM, floats = RenderFormat::R32G32B32A32_FLOAT;

class Bench {
public:
    explicit Bench(RenderDevice* device) : device_(device), queue_(device->createCommandQueue(RenderCommandListType::DIRECT)),
        list_(queue_->createCommandList()), fence_(device->createCommandFence()) {}

    // Draws `picture` as the game's, applies the effects and returns the result.
    // Values are as displayed, 0 to 1, when `format` has bytes.
    std::vector<Color> run(uint32_t width, uint32_t height, RenderFormat format, const Constants& constants,
                           const std::function<Color(uint32_t, uint32_t)>& picture) {
        const uint32_t pixel = format == bytes ? 4 : 16;
        const uint32_t row = (width * pixel + 255) / 256 * 256;
        auto upload = device_->createBuffer(RenderBufferDesc::UploadBuffer(uint64_t(row) * height));
        auto* to = static_cast<uint8_t*>(upload->map());
        for (uint32_t y = 0; y < height; ++y)
            for (uint32_t x = 0; x < width; ++x) {
                const Color c = picture(x, y);
                uint8_t* at = to + y * row + x * pixel;
                if (format == bytes) {
                    const auto byte = [](float v) { return uint8_t(std::lround(std::clamp(v, 0.0f, 1.0f) * 255)); };
                    const uint8_t packed[4] = {byte(c.b), byte(c.g), byte(c.r), 255};
                    std::memcpy(at, packed, 4);
                } else {
                    const float packed[4] = {c.r, c.g, c.b, 1};
                    std::memcpy(at, packed, 16);
                }
            }
        upload->unmap();
        auto target = device_->createTexture(RenderTextureDesc::ColorTarget(width, height, format));
        const RenderTexture* color = target.get();
        auto framebuffer = device_->createFramebuffer(RenderFramebufferDesc(&color, 1));
        auto back = device_->createBuffer(RenderBufferDesc::ReadbackBuffer(uint64_t(row) * height));
        Renderer effects(device_, spirv, format, format);

        // The port draws the game's picture with RT64; a copy stands in for it.
        list_->begin();
        effects.begin(list_.get(), width, height);
        const RenderTexture* game = effects.picture();
        list_->barriers(RenderBarrierStage::COPY, RenderTextureBarrier(const_cast<RenderTexture*>(game), RenderTextureLayout::COPY_DEST));
        list_->copyTextureRegion(RenderTextureCopyLocation::Subresource(game),
            RenderTextureCopyLocation::PlacedFootprint(upload.get(), format, width, height, 1, row / pixel));
        list_->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(target.get(), RenderTextureLayout::COLOR_WRITE));
        effects.finish(list_.get(), framebuffer.get(), constants);
        list_->barriers(RenderBarrierStage::COPY, RenderTextureBarrier(target.get(), RenderTextureLayout::COPY_SOURCE));
        list_->copyTextureRegion(RenderTextureCopyLocation::PlacedFootprint(back.get(), format, width, height, 1, row / pixel),
            RenderTextureCopyLocation::Subresource(target.get()));
        list_->end();
        const RenderCommandList* lists = list_.get();
        queue_->executeCommandLists(&lists, 1, nullptr, 0, nullptr, 0, fence_.get());
        queue_->waitForCommandFence(fence_.get());

        std::vector<Color> result(size_t(width) * height);
        const auto* from = static_cast<const uint8_t*>(back->map());
        for (uint32_t y = 0; y < height; ++y)
            for (uint32_t x = 0; x < width; ++x) {
                const uint8_t* at = from + y * row + x * pixel;
                float values[4];
                if (format == bytes) for (int i = 0; i < 3; ++i) values[i] = float(at[2 - i]) / 255;
                else std::memcpy(values, at, 16);
                result[size_t(y) * width + x] = {values[0], values[1], values[2]};
            }
        back->unmap();
        return result;
    }
private:
    RenderDevice* device_;
    std::unique_ptr<RenderCommandQueue> queue_;
    std::unique_ptr<RenderCommandList> list_;
    std::unique_ptr<RenderCommandFence> fence_;
};

bool fail(const char* what, double value) {
    std::fprintf(stderr, "%s (%g)\n", what, value);
    return false;
}

// A white square of 8x8 on black.
bool bloom(Bench& bench) {
    constexpr uint32_t size = 128, middle = size / 2;
    const auto square = [](uint32_t x, uint32_t y) {
        const bool in = x >= middle - 4 && x < middle + 4 && y >= middle - 4 && y < middle + 4;
        return in ? Color{1, 1, 1} : Color{0, 0, 0};
    };
    Constants c;
    c.threshold = 0.5f;
    const auto dark = bench.run(size, size, bytes, c, square);
    for (uint32_t y = 0; y < size; ++y)
        for (uint32_t x = 0; x < size; ++x)
            if (dark[y * size + x].g != square(x, y).g) return fail("without bloom a pixel changed", dark[y * size + x].g);
    c.bloom = 1;
    const auto lit = bench.run(size, size, bytes, c, square);
    for (const auto& [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
        float before = 1;
        for (int distance = 4; distance <= 24; ++distance) {
            // The square has no pixel in its middle: count from its edge.
            const int x = dx ? (dx > 0 ? int(middle) + 3 + distance : int(middle) - 4 - distance) : int(middle);
            const int y = dy ? (dy > 0 ? int(middle) + 3 + distance : int(middle) - 4 - distance) : int(middle);
            const float glow = lit[size_t(y) * size + x].g;
            if (!(glow > 0)) return fail("no glow beside a light, pixels away", distance);
            if (glow > before) return fail("the glow rises further out, pixels away", distance);
            before = glow;
        }
        const float close = lit[size_t(int(middle) + dy * 8) * size + size_t(int(middle) + dx * 8)].g;
        if (!(close > before * 1.5f)) return fail("the glow does not fade", before);
    }
    return true;
}

// Light from 0 to 4 as the shader sees it, in a picture that ends at white.
bool tone(Bench& bench) {
    constexpr uint32_t steps = 256;
    const auto shown = [](float light) { return light <= 0.0031308f ? light * 12.92f : 1.055f * std::pow(light, 1 / 2.4f) - 0.055f; };
    for (const ToneMapping curve : {ToneMapping::Aces, ToneMapping::Agx}) {
        Constants c;
        c.tone_mapping = uint32_t(curve);
        c.white = 4;
        const auto out = bench.run(steps, 4, floats, c, [&](uint32_t x, uint32_t) {
            const float light = 4.0f * float(x) / float(steps - 1), v = shown(light / (1 + 0.75f * light));
            return Color{v, v, v};
        });
        for (uint32_t x = 0; x < steps; ++x) {
            if (!(out[x].g >= 0 && out[x].g <= 1)) return fail("tone mapping leaves 0 to 1", out[x].g);
            if (x && !(out[x].g > out[x - 1].g)) return fail("tone mapping does not rise at step", x);
        }
        const float first = out[steps / 4].g - out[0].g, last = out[steps - 1].g - out[steps * 3 / 4 - 1].g;
        if (!(last < first * 0.25f)) return fail("the bright end is not compressed", last / first);
        if (out[steps - 1].g < 0.999f) return fail("white is no longer white", out[steps - 1].g);
        // Ordinary brightness stays near where it was.
        const auto grey = bench.run(4, 4, floats, c, [](uint32_t, uint32_t) { return Color{0.46f, 0.46f, 0.46f}; });
        if (std::fabs(grey[5].g - 0.46f) > 0.08f) return fail("middle grey moved", grey[5].g);
    }
    return true;
}

bool blur(Bench& bench) {
    constexpr uint32_t width = 256, height = 64;
    const auto stripes = [](uint32_t x, uint32_t) { return x / 2 % 2 ? Color{0.9f, 0.9f, 0.9f} : Color{0.1f, 0.1f, 0.1f}; };
    const auto variance = [&](const std::vector<Color>& image, uint32_t from, uint32_t to) {
        double sum = 0, squares = 0;
        for (uint32_t x = from; x < to; ++x) {
            const double v = image[height / 2 * width + x].g;
            sum += v;
            squares += v * v;
        }
        const double n = to - from;
        return squares / n - sum * sum / (n * n);
    };
    const auto speed = [](float speed) {
        Constants c;
        pack({Preset::Custom, 0, ToneMapping::Original, 100, 0, 0, 0}, {true, false, speed, 0}, width, height, c);
        return c;
    };
    const auto still = bench.run(width, height, bytes, speed(0), stripes), fast = bench.run(width, height, bytes, speed(blur_full), stripes);
    for (const auto& [from, to] : {std::pair{0u, 32u}, {224u, 256u}})
        if (!(variance(fast, from, to) < variance(still, from, to) * 0.5)) return fail("speed does not blur the edge", variance(fast, from, to));
    const double before = variance(still, 104, 152), after = variance(fast, 104, 152);
    return after == before || fail("speed blurs the middle", after / before);
}

// The shaders at rest give back what they get, and so does a round of every
// color through the conversions. Off does not even run them (wdc_postfx_config).
bool identity(Bench& bench) {
    const auto colors = [](uint32_t x, uint32_t y) {
        return Color{float(x) / 255, float(y) / 255, float((x * 7 + y * 13) % 256) / 255};
    };
    const auto out = bench.run(256, 256, bytes, Constants{}, colors);
    for (uint32_t y = 0; y < 256; ++y)
        for (uint32_t x = 0; x < 256; ++x) {
            const Color want = colors(x, y), got = out[y * 256 + x];
            if (want.r != got.r || want.g != got.g || want.b != got.b) return fail("an unchanged picture differs in row", y);
        }
    return true;
}

// Sharpening brings out an edge and never leaves the range around it.
bool sharpen(Bench& bench) {
    constexpr uint32_t size = 32;
    const auto slope = [](uint32_t x, uint32_t) {
        const float t = std::clamp((float(x) - 12) / 7, 0.0f, 1.0f), v = 0.3f + 0.4f * t * t * (3 - 2 * t);
        return Color{v, v, v};
    };
    Constants c;
    c.sharpening = 1;
    const auto out = bench.run(size, size, floats, c, slope);
    const Color* row = &out[size_t(size) * 16];
    for (uint32_t x = 0; x < size; ++x)
        if (row[x].g < 0.299f || row[x].g > 0.701f) return fail("sharpening overshoots", row[x].g);
    const float before = slope(17, 0).g - slope(14, 0).g, after = row[17].g - row[14].g;
    return after > before * 1.05f || fail("sharpening does nothing", after / before);
}
}

int main(int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
#ifdef _WIN32
    constexpr int skipped = 77;
    const auto graphics = CreateD3D12Interface();
    const auto device = graphics ? graphics->createDevice() : nullptr;
    if (!device) return skipped;
    Bench bench(device.get());
#else
    rt64_player::Player player;
    if (!rt64_player::start(player)) return rt64_player::skipped;
    Bench bench(player.app->device.get());
#endif
    bool passed = false;
    if (name == "bloom") passed = bloom(bench);
    else if (name == "tone") passed = tone(bench);
    else if (name == "blur") passed = blur(bench);
    else if (name == "identity") passed = identity(bench);
    else if (name == "sharpen") passed = sharpen(bench);
    else std::fprintf(stderr, "unknown case %s\n", name.c_str());
#ifdef _WIN32
    std::printf("%s: %s\n", name.c_str(), passed ? "passed" : "failed");
    std::fflush(nullptr);
    std::_Exit(passed ? 0 : 1); // teardown is not under test
#else
    rt64_player::finish(name, passed);
#endif
}
