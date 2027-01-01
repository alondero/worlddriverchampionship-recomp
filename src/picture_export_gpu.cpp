#include "picture_export.h"
#include "log.h"
#include "photo_mode.h"
#ifndef HLSL_CPU
#define HLSL_CPU
#endif
#include "common/rt64_plume.h"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace wdc::picture_export {
using namespace plume;
namespace {
std::filesystem::path chosen;
constexpr RenderFormat format = RenderFormat::B8G8R8A8_UNORM;
constexpr uint32_t pixel_bytes = 4, row_alignment = 256; // of Direct3D 12
}
void open(const std::filesystem::path& folder) { chosen = folder; }

struct Exporter::Parts {
    struct Picture {
        std::vector<uint8_t> pixels;
        uint32_t width, height, row_bytes;
    };
    RenderDevice* device;
    std::unique_ptr<RenderTexture> texture;
    std::unique_ptr<RenderFramebuffer> framebuffer;
    std::unique_ptr<RenderBuffer> memory;
    uint32_t width = 0, height = 0, row_bytes = 0;
    bool copied = false;

    std::mutex mutex;
    std::condition_variable wake;
    std::deque<Picture> waiting;
    bool ends = false;
    std::thread worker;

    void work() {
        for (;;) {
            Picture picture;
            {
                std::unique_lock lock(mutex);
                wake.wait(lock, [&] { return ends || !waiting.empty(); });
                if (waiting.empty()) return;
                picture = std::move(waiting.front());
                waiting.pop_front();
            }
            std::string name;
            try {
                name = save(chosen, encode_png(picture.pixels.data(), picture.width, picture.height, picture.row_bytes));
            } catch (const std::exception& error) {
                log(LogLevel::Error, "[wdc:photo] %s\n", error.what());
            }
            log(name.empty() ? LogLevel::Error : LogLevel::Info, "[wdc:photo] %s %ux%u\n", name.empty() ? "could not save" : name.c_str(), picture.width, picture.height);
            photo::exported(name);
        }
    }
};

Exporter::Exporter(RenderDevice* device) : parts_(std::make_unique<Parts>()) {
    parts_->device = device;
    parts_->worker = std::thread([p = parts_.get()] { p->work(); });
}
Exporter::~Exporter() {
    {
        std::lock_guard lock(parts_->mutex);
        parts_->ends = true;
    }
    parts_->wake.notify_all();
    parts_->worker.join();
}

RenderFramebuffer* Exporter::begin(RenderCommandList* commands, uint32_t width, uint32_t height) {
    auto& p = *parts_;
    if (p.width != width || p.height != height) {
        p.framebuffer.reset();
        p.texture = p.device->createTexture(RenderTextureDesc::ColorTarget(width, height, format));
        const RenderTexture* color = p.texture.get();
        p.framebuffer = p.device->createFramebuffer(RenderFramebufferDesc(&color, 1));
        p.row_bytes = (width * pixel_bytes + row_alignment - 1) / row_alignment * row_alignment;
        p.memory = p.device->createBuffer(RenderBufferDesc::ReadbackBuffer(uint64_t(p.row_bytes) * height));
        p.width = width;
        p.height = height;
    }
    commands->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(p.texture.get(), RenderTextureLayout::COLOR_WRITE));
    return p.framebuffer.get();
}
void Exporter::finish(RenderCommandList* commands) {
    auto& p = *parts_;
    commands->barriers(RenderBarrierStage::COPY, RenderTextureBarrier(p.texture.get(), RenderTextureLayout::COPY_SOURCE));
    commands->copyTextureRegion(RenderTextureCopyLocation::PlacedFootprint(p.memory.get(), format, p.width, p.height, 1, p.row_bytes / pixel_bytes),
        RenderTextureCopyLocation::Subresource(p.texture.get()));
    p.copied = true;
}
void Exporter::collect() {
    auto& p = *parts_;
    if (!p.copied) return;
    p.copied = false;
    const size_t bytes = size_t(p.row_bytes) * p.height;
    const auto* from = static_cast<const uint8_t*>(p.memory->map());
    Parts::Picture picture{{from, from + bytes}, p.width, p.height, p.row_bytes};
    p.memory->unmap();
    {
        std::lock_guard lock(p.mutex);
        p.waiting.push_back(std::move(picture));
    }
    p.wake.notify_one();
}
}
