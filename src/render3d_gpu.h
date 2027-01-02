#pragma once
#include "render3d_types.h"
#include <memory>
#include <string>

namespace plume {
struct RenderDevice;
struct RenderCommandList;
struct RenderFramebuffer;
struct RenderTexture;
}

// Draws a View with Plume, on Direct3D 12 and Vulkan. One thread at a time; the
// caller records `draw` into a list that has ended on the GPU before the next
// call, which is when what an earlier one left unused is freed.
namespace wdc::render3d {

struct Quality {
    uint32_t samples = 4;       // 1, 2, 4 or 8
    uint32_t shadow_texels = 2048; // of each cascade
    bool shadows = true, occlusion = true, surroundings = true;
    float bloom = 0.05f;        // share of the glow
    int tone_mapping = 1;       // 0 none, 1 ACES, 2 AgX
    float vignette = 0.25f, sharpening = 0.2f, saturation = 1.06f;
    bool operator==(const Quality&) const = default;
};

struct Statistics {
    uint32_t draws = 0, triangles = 0, models = 0, pictures = 0;
    uint64_t picture_bytes = 0;
};

class Gpu {
public:
    // `spirv` for Vulkan, else DXIL. Throws when the device has no such shaders.
    Gpu(plume::RenderDevice* device, bool spirv);
    ~Gpu();
    // Draws into a part of `target`, whose texture has to be a color target.
    // Leaves it in that state; pipeline, descriptor sets, viewport, scissors and
    // buffers of the list are others than before.
    struct Target {
        const plume::RenderFramebuffer* framebuffer = nullptr;
        uint32_t format = 0, samples = 1; // plume::RenderFormat, and its samples
        int32_t left = 0, top = 0;
        uint32_t width = 0, height = 0;
    };
    void draw(plume::RenderCommandList* list, const Target& target, const View& view, const Quality& quality);
    const Statistics& statistics() const;

private:
    struct Parts;
    std::unique_ptr<Parts> parts_;
};
}
