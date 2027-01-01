#include "postfx.h"
#ifndef HLSL_CPU
#define HLSL_CPU
#endif
#include "common/rt64_plume.h"
#include <algorithm>
#include <stdexcept>
#include <vector>

#include "shaders/postfx_vs.hlsl.spirv.h"
#include "shaders/postfx_bright.hlsl.spirv.h"
#include "shaders/postfx_down.hlsl.spirv.h"
#include "shaders/postfx_up.hlsl.spirv.h"
#include "shaders/postfx_final.hlsl.spirv.h"
#ifdef _WIN32
#include "shaders/postfx_vs.hlsl.dxil.h"
#include "shaders/postfx_bright.hlsl.dxil.h"
#include "shaders/postfx_down.hlsl.dxil.h"
#include "shaders/postfx_up.hlsl.dxil.h"
#include "shaders/postfx_final.hlsl.dxil.h"
#define WDC_SHADER(name) spirv ? name##BlobSPIRV : name##BlobDXIL, spirv ? sizeof(name##BlobSPIRV) : sizeof(name##BlobDXIL)
#else
#define WDC_SHADER(name) name##BlobSPIRV, sizeof(name##BlobSPIRV)
#endif

namespace wdc::postfx {
using namespace plume;
namespace {
constexpr RenderFormat glow_format = RenderFormat::R16G16B16A16_FLOAT;
constexpr size_t most_levels = 6;
constexpr uint32_t picture_slot = 0, glow_slot = 1; // in a set
}

struct Renderer::Parts {
    struct Target {
        std::unique_ptr<RenderTexture> texture;
        std::unique_ptr<RenderFramebuffer> framebuffer;
        uint32_t width = 0, height = 0;
        // What a pass that reads this target binds.
        std::unique_ptr<RenderDescriptorSet> source;
    };
    RenderDevice* device;
    RenderFormat input;
    std::unique_ptr<RenderSampler> sampler;
    RenderDescriptorSetBuilder set;
    std::unique_ptr<RenderPipelineLayout> layout;
    std::unique_ptr<RenderPipeline> bright, down, up, final;
    Target picture;
    std::vector<Target> glow;
    std::unique_ptr<RenderDescriptorSet> both; // the picture and its glow

    std::unique_ptr<RenderDescriptorSet> bind(const RenderTexture* read, const RenderTexture* light) {
        auto made = set.create(device);
        made->setTexture(picture_slot, read, RenderTextureLayout::SHADER_READ);
        made->setTexture(glow_slot, light, RenderTextureLayout::SHADER_READ);
        return made;
    }
    Target target(uint32_t width, uint32_t height, RenderFormat format) {
        Target t;
        t.width = width;
        t.height = height;
        t.texture = device->createTexture(RenderTextureDesc::ColorTarget(width, height, format));
        const RenderTexture* color = t.texture.get();
        t.framebuffer = device->createFramebuffer(RenderFramebufferDesc(&color, 1));
        t.source = bind(color, color);
        return t;
    }
    void resize(uint32_t width, uint32_t height) {
        if (picture.width == width && picture.height == height) return;
        both.reset();
        glow.clear();
        picture = target(width, height, input);
        for (uint32_t w = (width + 1) / 2, h = (height + 1) / 2; glow.size() < most_levels; w = (w + 1) / 2, h = (h + 1) / 2) {
            glow.push_back(target(w, h, glow_format));
            if (std::min(w, h) < 8) break;
        }
        both = bind(picture.texture.get(), glow.front().texture.get());
    }
    void pass(RenderCommandList* commands, const RenderPipeline* pipeline, RenderDescriptorSet* source,
              const RenderFramebuffer* to, Constants constants, const Target& read) {
        constants.texel[0] = 1.0f / float(read.width);
        constants.texel[1] = 1.0f / float(read.height);
        const float width = float(to->getWidth()), height = float(to->getHeight());
        commands->setFramebuffer(to);
        commands->setViewports(RenderViewport(0, 0, width, height));
        commands->setScissors(RenderRect(0, 0, int32_t(width), int32_t(height)));
        commands->setPipeline(pipeline);
        commands->setGraphicsPipelineLayout(layout.get());
        commands->setGraphicsDescriptorSet(source, 0);
        commands->setGraphicsPushConstants(0, &constants);
        commands->setVertexBuffers(0, nullptr, 0, nullptr);
        commands->drawInstanced(3, 1, 0, 0);
    }
    static void turn(RenderCommandList* commands, const Target& t, RenderTextureLayout to) {
        commands->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(t.texture.get(), to));
    }
};

Renderer::Renderer(RenderDevice* device, bool spirv, RenderFormat input, RenderFormat output) : parts_(std::make_unique<Parts>()) {
    auto& p = *parts_;
    p.device = device;
    p.input = input;
    RenderSamplerDesc sampling;
    sampling.addressU = sampling.addressV = sampling.addressW = RenderTextureAddressMode::CLAMP;
    p.sampler = device->createSampler(sampling);
    p.set.begin();
    p.set.addTexture(1);
    p.set.addTexture(2);
    // Last: on Direct3D 12 Plume puts what follows an immutable sampler one place
    // after where the shader looks for it.
    p.set.addImmutableSampler(3, p.sampler.get());
    p.set.end();
    RenderPipelineLayoutBuilder layout;
    layout.begin();
    layout.addPushConstant(0, 0, sizeof(Constants), RenderShaderStageFlag::PIXEL);
    layout.addDescriptorSet(p.set);
    layout.end();
    p.layout = layout.create(device);

#ifndef _WIN32
    if (!spirv) throw std::runtime_error("no shaders for this graphics API");
#endif
    const auto format = spirv ? RenderShaderFormat::SPIRV : RenderShaderFormat::DXIL;
    const auto covering = device->createShader(WDC_SHADER(postfx_vs), "VSMain", format);
    const auto pipeline = [&](const void* code, size_t size, RenderFormat to, bool add) {
        const auto shader = device->createShader(code, size, "PSMain", format);
        RenderGraphicsPipelineDesc desc;
        desc.pipelineLayout = p.layout.get();
        desc.vertexShader = covering.get();
        desc.pixelShader = shader.get();
        desc.renderTargetFormat[0] = to;
        desc.renderTargetBlend[0] = RenderBlendDesc::Copy();
        if (add) {
            desc.renderTargetBlend[0].blendEnabled = true;
            desc.renderTargetBlend[0].dstBlend = RenderBlend::ONE;
        }
        desc.renderTargetCount = 1;
        return device->createGraphicsPipeline(desc);
    };
    p.bright = pipeline(WDC_SHADER(postfx_bright), glow_format, false);
    p.down = pipeline(WDC_SHADER(postfx_down), glow_format, false);
    p.up = pipeline(WDC_SHADER(postfx_up), glow_format, true);
    p.final = pipeline(WDC_SHADER(postfx_final), output, false);
}
Renderer::~Renderer() = default;

RenderFramebuffer* Renderer::begin(RenderCommandList* commands, uint32_t width, uint32_t height) {
    auto& p = *parts_;
    p.resize(width, height);
    Parts::turn(commands, p.picture, RenderTextureLayout::COLOR_WRITE);
    return p.picture.framebuffer.get();
}

RenderTexture* Renderer::picture() const { return parts_->picture.texture.get(); }

void Renderer::finish(RenderCommandList* commands, const RenderFramebuffer* output, Constants constants) {
    auto& p = *parts_;
    constants = guarded(constants);
    Parts::turn(commands, p.picture, RenderTextureLayout::SHADER_READ);
    if (constants.bloom > 0) {
        const Parts::Target* read = &p.picture;
        for (auto& level : p.glow) {
            Parts::turn(commands, level, RenderTextureLayout::COLOR_WRITE);
            p.pass(commands, read == &p.picture ? p.bright.get() : p.down.get(), read->source.get(), level.framebuffer.get(), constants, *read);
            Parts::turn(commands, level, RenderTextureLayout::SHADER_READ);
            read = &level;
        }
        // Each level ends up with the sum of itself and all smaller ones.
        for (size_t i = p.glow.size() - 1; i-- > 0;) {
            Parts::turn(commands, p.glow[i], RenderTextureLayout::COLOR_WRITE);
            p.pass(commands, p.up.get(), p.glow[i + 1].source.get(), p.glow[i].framebuffer.get(), constants, p.glow[i + 1]);
            Parts::turn(commands, p.glow[i], RenderTextureLayout::SHADER_READ);
        }
        constants.bloom /= float(p.glow.size());
    } else {
        Parts::turn(commands, p.glow.front(), RenderTextureLayout::SHADER_READ); // bound, not read
    }
    p.pass(commands, p.final.get(), p.both.get(), output, constants, p.picture);
}
}
