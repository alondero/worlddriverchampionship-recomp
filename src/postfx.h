#pragma once
#include "postfx_config.h"
#include <memory>

namespace plume {
struct RenderCommandList;
struct RenderDevice;
struct RenderFramebuffer;
struct RenderTexture;
enum class RenderFormat;
}

// Picture effects between RT64's finished picture and the port's own panels and
// menus. Presentation thread only, which waits for each picture's commands
// before it records the next, so one set of targets is enough.
namespace wdc::postfx {
class Renderer {
public:
    // `output` is the format of the framebuffer that `finish` draws to, `input`
    // the one that the picture is drawn in. `spirv` picks Vulkan's shaders, else
    // Direct3D's, which only Windows builds have.
    Renderer(plume::RenderDevice* device, bool spirv, plume::RenderFormat input, plume::RenderFormat output);
    ~Renderer();
    // A target of this size for the game's picture, ready to be drawn to.
    plume::RenderFramebuffer* begin(plume::RenderCommandList* commands, uint32_t width, uint32_t height);
    // What `begin` returned draws to this texture.
    plume::RenderTexture* picture() const;
    // Draws that picture with its effects to `output`, which has the same size
    // and is ready to be drawn to.
    void finish(plume::RenderCommandList* commands, const plume::RenderFramebuffer* output, Constants constants);
private:
    struct Parts;
    std::unique_ptr<Parts> parts_;
};
}
