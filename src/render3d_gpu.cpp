#include "render3d_gpu.h"
#include "render3d_scene.h"
#include "render3d_texture.h"
#ifndef HLSL_CPU
#define HLSL_CPU
#endif
#include "common/rt64_plume.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <deque>
#include <map>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "render3d_shaders.h"

namespace wdc::render3d {
using namespace plume;
namespace {
constexpr RenderFormat hdr = RenderFormat::R16G16B16A16_FLOAT, depth_format = RenderFormat::D32_FLOAT, single = RenderFormat::R8_UNORM;
constexpr uint32_t most_lights = 24, most_cars = 12, most_pictures = 4096, bloom_levels = 6;
constexpr uint32_t cube_size = 128, cube_levels = 6;
constexpr uint32_t white_picture = 0, noise_picture = 1, first_free = 2;
constexpr float shadow_far = 220;
constexpr uint64_t keep_pictures = 240; // drawn views until what nothing uses is freed
constexpr uint64_t in_flight = 16;      // views that one list may hold, more than four players with mirrors

// The layouts of src/shaders/render3d.hlsli.
struct FrameLight { Vec4 place, direction, color; };
struct FrameCar { Vec4 middle, forward; };
struct FrameNumbers {
    Matrix4 view_projection, before, cascade[cascade_count];
    Vec4 cascade_end, cascade_texel, eye, forward, left, up, to_sun, sun, sky, ground, fog, air, size, choices;
    FrameLight lights[most_lights];
    FrameCar cars[most_cars];
};
struct MeshPush {
    std::array<float, 12> rows;
    Vec4 base, emission, numbers;
    uint32_t pictures, pictures2, surface, ambient;
};
static_assert(sizeof(MeshPush) == 112);
struct ScreenPush { Vec4 a, b; };
enum Flag : uint32_t { Baked = 0x100, CutOut = 0x200, ClampX = 0x400, ClampY = 0x800, TranslucentFlag = 0x1000, Sky = 0x2000, Painted = 0x4000 };

Vec4 with(Vec3 v, float w) { return {v.x, v.y, v.z, w}; }
float luminance(Vec3 c) { return dot(c, {0.2126f, 0.7152f, 0.0722f}); }

// Four noises that repeat: fine grain, soft clouds, and a slope each way.
Image noise_image() {
    constexpr int size = 256;
    Image out;
    out.width = out.height = size;
    out.linear = true;
    out.pixels.resize(size * size * 4);
    const auto random = [](uint32_t x, uint32_t y, uint32_t seed) {
        uint32_t h = x * 374761393u + y * 668265263u + seed * 2147483647u;
        h = (h ^ h >> 13) * 1274126177u;
        return float((h ^ h >> 16) & 0xFFFF) / 65535;
    };
    const auto value = [&](float x, float y, int period, uint32_t seed) {
        const int ix = int(std::floor(x)), iy = int(std::floor(y));
        const auto soft = [](float t) { return t * t * (3 - 2 * t); };
        const float fx = soft(x - float(ix)), fy = soft(y - float(iy));
        const auto at = [&](int a, int b) { return random(uint32_t((a % period + period) % period), uint32_t((b % period + period) % period), seed); };
        return (at(ix, iy) * (1 - fx) + at(ix + 1, iy) * fx) * (1 - fy) + (at(ix, iy + 1) * (1 - fx) + at(ix + 1, iy + 1) * fx) * fy;
    };
    const auto clouds = [&](float u, float v, int first, int octaves, uint32_t seed, float fall) {
        float sum = 0, weight = 1, all = 0;
        for (int o = 0, p = first; o < octaves; ++o, p *= 2, weight *= fall) {
            sum += value(u * float(p), v * float(p), p, seed + o) * weight;
            all += weight;
        }
        return sum / all;
    };
    std::vector<float> height(size * size);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) height[y * size + x] = clouds(float(x) / size, float(y) / size, 16, 4, 11, 0.8f);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const auto h = [&](int a, int b) { return height[((b + size) % size) * size + (a + size) % size]; };
            const auto byte = [](float v) { return uint8_t(std::lround(std::clamp(v, 0.0f, 1.0f) * 255)); };
            uint8_t* p = &out.pixels[(y * size + x) * 4];
            p[0] = byte((h(x, y) - 0.5f) * 1.7f + 0.5f);
            p[1] = byte((clouds(float(x) / size, float(y) / size, 4, 5, 77, 0.55f) - 0.5f) * 1.9f + 0.5f);
            p[2] = byte(0.5f + (h(x - 1, y) - h(x + 1, y)) * 2.2f);
            p[3] = byte(0.5f + (h(x, y - 1) - h(x, y + 1)) * 2.2f);
        }
    return out;
}
}

struct Gpu::Parts {
    RenderDevice* device;
    bool spirv;
    RenderCommandList* list = nullptr;
    uint64_t now = 0;
    Statistics stats;

    std::vector<std::unique_ptr<RenderBuffer>> staging;
    std::vector<std::unique_ptr<RenderDescriptorSet>> sets; // both of this view only
    std::unique_ptr<RenderSampler> repeating, smooth, shading;
    RenderDescriptorSetBuilder frame_set, picture_set, screen_set;
    std::unique_ptr<RenderPipelineLayout> mesh_layout, screen_layout;
    std::unique_ptr<RenderDescriptorSet> pictures;
    std::vector<uint32_t> free_slots;

    struct Picture { std::unique_ptr<RenderTexture> texture; uint32_t slot = 0; uint64_t used = 0, bytes = 0; };
    std::unordered_map<uint64_t, Picture> known_pictures;
    struct Shape { std::unique_ptr<RenderBuffer> vertices, indices; uint64_t used = 0; uint32_t vertex_bytes = 0, index_bytes = 0; };
    std::unordered_map<uint64_t, Shape> shapes;

    struct Target {
        std::unique_ptr<RenderTexture> texture;
        std::unique_ptr<RenderFramebuffer> framebuffer;
        uint32_t width = 0, height = 0;
        RenderTextureLayout layout = RenderTextureLayout::UNKNOWN;
    };
    Target shadow;
    std::unique_ptr<RenderTexture> cube;
    std::unique_ptr<RenderTextureView> cube_view;
    struct Face { std::unique_ptr<RenderTextureView> view; std::unique_ptr<RenderFramebuffer> framebuffer; };
    // A texture is in one state as a whole, so each level is made in a texture of
    // its own from the level before, and then put into the cube.
    struct Level { std::unique_ptr<RenderTexture> texture; std::unique_ptr<RenderTextureView> view; std::array<Face, 6> faces; };
    std::array<Level, cube_levels> chain;
    std::array<std::array<Face, 6>, cube_levels> faces;
    Target cube_depth;
    Target black, white;

    // What each part of the screen has of its own.
    struct Slot {
        uint32_t width = 0, height = 0, samples = 0;
        uint64_t used = 0;
        Target depth, occlusion, occlusion_soft, color, color_depth, resolved, last;
        std::unique_ptr<RenderFramebuffer> main;
        std::vector<Target> bloom;
        Matrix4 before;
        bool has_last = false;
    };
    std::map<uint32_t, Slot> slots;
    // What lists that the GPU has yet to finish may still use.
    struct Retired { uint64_t at; decltype(staging) buffers; decltype(sets) descriptors; std::vector<Slot> slots; std::vector<Target> targets; };
    std::deque<Retired> retired;
    std::vector<Slot> old_slots;     // replaced in this view, as when the resolution follows the GPU's load
    std::vector<Target> old_targets;
    int cube_owner = -1;
    bool cube_ready = false;
    int next_face = 0;

    std::map<std::array<uint32_t, 4>, std::unique_ptr<RenderPipeline>> pipelines;
    std::map<std::string, std::unique_ptr<RenderShader>> shaders;
    std::map<std::string, uint32_t> screen_numbers; // of screen_pipeline, in its keys

    Parts(RenderDevice* device, bool spirv) : device(device), spirv(spirv) {
#ifndef _WIN32
        if (!spirv) throw std::runtime_error("no shaders for this graphics API");
#endif
        RenderSamplerDesc s;
        s.anisotropyEnabled = true;
        s.maxAnisotropy = 8;
        repeating = device->createSampler(s);
        s = {};
        s.addressU = s.addressV = s.addressW = RenderTextureAddressMode::CLAMP;
        smooth = device->createSampler(s);
        s.comparisonEnabled = true;
        s.comparisonFunc = RenderComparisonFunction::GREATER_EQUAL;
        s.mipmapMode = RenderMipmapMode::NEAREST;
        shading = device->createSampler(s);

        frame_set.begin();
        frame_set.addConstantBuffer(0);
        for (uint32_t i = 1; i <= 5; ++i) frame_set.addTexture(i);
        // Last, see src/postfx.cpp.
        frame_set.addImmutableSampler(6, repeating.get());
        frame_set.addImmutableSampler(7, smooth.get());
        frame_set.addImmutableSampler(8, shading.get());
        frame_set.end();
        picture_set.begin();
        picture_set.addTexture(0, most_pictures);
        picture_set.end(true, most_pictures);
        screen_set.begin();
        screen_set.addTexture(0);
        screen_set.addTexture(1);
        screen_set.end();

        RenderPipelineLayoutBuilder layout;
        layout.begin(false, true);
        layout.addPushConstant(0, 2, sizeof(MeshPush), RenderShaderStageFlag::VERTEX | RenderShaderStageFlag::PIXEL);
        layout.addDescriptorSet(frame_set);
        layout.addDescriptorSet(picture_set);
        layout.end();
        mesh_layout = layout.create(device);
        RenderPipelineLayoutBuilder screen;
        screen.begin();
        screen.addPushConstant(0, 2, sizeof(ScreenPush), RenderShaderStageFlag::PIXEL);
        screen.addDescriptorSet(frame_set);
        screen.addDescriptorSet(screen_set);
        screen.end();
        screen_layout = screen.create(device);

        pictures = picture_set.create(device);
        for (uint32_t i = most_pictures; i-- > first_free;) free_slots.push_back(i);
    }

    // ---- resources ----

    void to(Target& t, RenderTextureLayout layout) {
        if (t.layout == layout) return;
        list->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(t.texture.get(), layout));
        t.layout = layout;
    }
    Target color_target(uint32_t width, uint32_t height, RenderFormat format, uint32_t samples = 1) const {
        Target t;
        t.width = std::max(width, 1u);
        t.height = std::max(height, 1u);
        t.texture = device->createTexture(RenderTextureDesc::ColorTarget(t.width, t.height, format, RenderMultisampling(samples)));
        const RenderTexture* texture = t.texture.get();
        t.framebuffer = device->createFramebuffer(RenderFramebufferDesc(&texture, 1));
        return t;
    }
    Target depth_target(uint32_t width, uint32_t height, uint32_t samples = 1) const {
        Target t;
        t.width = width;
        t.height = height;
        t.texture = device->createTexture(RenderTextureDesc::DepthTarget(width, height, depth_format, RenderMultisampling(samples)));
        if (samples == 1) t.framebuffer = device->createFramebuffer(RenderFramebufferDesc(nullptr, 0, t.texture.get()));
        return t;
    }
    RenderBuffer* stage(const void* data, uint64_t bytes, RenderBufferFlags flags = RenderBufferFlag::NONE) {
        staging.push_back(device->createBuffer(RenderBufferDesc::UploadBuffer(bytes, flags)));
        std::memcpy(staging.back()->map(), data, bytes);
        staging.back()->unmap();
        return staging.back().get();
    }

    uint32_t upload(Picture& out, const Image& image, uint32_t slot) {
        const auto levels = mip_levels(image, image.cut_out);
        const RenderFormat format = RenderFormat::R8G8B8A8_UNORM; // Plume has no sRGB formats: the shaders decode colors
        std::vector<uint8_t> bytes;
        std::vector<std::pair<uint64_t, uint32_t>> places;
        for (const Image& level : levels) {
            const uint32_t row = (level.width * 4 + 255) / 256 * 256; // as Direct3D 12 wants it
            bytes.resize((bytes.size() + 511) / 512 * 512);
            places.emplace_back(bytes.size(), row / 4);
            const size_t start = bytes.size();
            bytes.resize(start + size_t(row) * level.height);
            for (uint32_t y = 0; y < level.height; ++y) std::memcpy(&bytes[start + size_t(y) * row], &level.pixels[size_t(y) * level.width * 4], size_t(level.width) * 4);
        }
        out.texture = device->createTexture(RenderTextureDesc::Texture2D(image.width, image.height, uint32_t(levels.size()), format));
        out.bytes = bytes.size();
        const RenderBuffer* from = stage(bytes.data(), bytes.size());
        list->barriers(RenderBarrierStage::COPY, RenderTextureBarrier(out.texture.get(), RenderTextureLayout::COPY_DEST));
        for (uint32_t i = 0; i < levels.size(); ++i)
            list->copyTextureRegion(RenderTextureCopyLocation::Subresource(out.texture.get(), i),
                RenderTextureCopyLocation::PlacedFootprint(from, format, levels[i].width, levels[i].height, 1, places[i].second, places[i].first));
        list->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(out.texture.get(), RenderTextureLayout::SHADER_READ));
        out.slot = slot;
        pictures->setTexture(slot, out.texture.get(), RenderTextureLayout::SHADER_READ);
        return slot;
    }
    // The place of a picture in the shaders' table; 0xFFFF for none.
    uint32_t picture(const ImageRef& image) {
        if (!image || image->width == 0 || image->height == 0 || image->pixels.size() != size_t(image->width) * image->height * 4) return 0xFFFF;
        Picture& p = known_pictures[image->key];
        if (!p.texture) {
            if (free_slots.empty()) { known_pictures.erase(image->key); return 0xFFFF; }
            const uint32_t slot = free_slots.back();
            free_slots.pop_back();
            upload(p, *image, slot);
        }
        p.used = now;
        return p.slot;
    }
    Shape* shape(const Model& model) {
        if (model.indices.empty() || model.vertices.empty()) return nullptr;
        static thread_local uint64_t passing = 1ull << 63;
        Shape& s = shapes[model.key != 0 ? model.key : ++passing];
        s.used = now;
        if (s.vertices) return &s;
        s.vertex_bytes = uint32_t(model.vertices.size() * sizeof(Vertex));
        s.index_bytes = uint32_t(model.indices.size() * 4);
        if (model.key == 0) {
            s.vertices = device->createBuffer(RenderBufferDesc::VertexBuffer(s.vertex_bytes, RenderHeapType::UPLOAD));
            s.indices = device->createBuffer(RenderBufferDesc::IndexBuffer(s.index_bytes, RenderHeapType::UPLOAD));
            std::memcpy(s.vertices->map(), model.vertices.data(), s.vertex_bytes);
            s.vertices->unmap();
            std::memcpy(s.indices->map(), model.indices.data(), s.index_bytes);
            s.indices->unmap();
            return &s;
        }
        s.vertices = device->createBuffer(RenderBufferDesc::VertexBuffer(s.vertex_bytes, RenderHeapType::DEFAULT));
        s.indices = device->createBuffer(RenderBufferDesc::IndexBuffer(s.index_bytes, RenderHeapType::DEFAULT));
        const auto fill = [&](RenderBuffer* buffer, const void* data, uint64_t bytes) {
            const RenderBuffer* from = stage(data, bytes);
            list->barriers(RenderBarrierStage::COPY, RenderBufferBarrier(buffer, RenderBufferAccess::WRITE));
            list->copyBufferRegion(buffer->at(0), from->at(0), bytes);
            list->barriers(RenderBarrierStage::GRAPHICS, RenderBufferBarrier(buffer, RenderBufferAccess::READ));
        };
        fill(s.vertices.get(), model.vertices.data(), s.vertex_bytes);
        fill(s.indices.get(), model.indices.data(), s.index_bytes);
        return &s;
    }
    void free_unused() {
        retired.push_back({now, std::move(staging), std::move(sets), std::move(old_slots), std::move(old_targets)});
        staging.clear();
        sets.clear();
        old_slots.clear();
        old_targets.clear();
        while (!retired.empty() && retired.front().at + in_flight < now) retired.pop_front();
        for (auto i = shapes.begin(); i != shapes.end();) i = i->second.used + (i->first >> 63 ? in_flight : keep_pictures) < now ? shapes.erase(i) : std::next(i);
        for (auto i = known_pictures.begin(); i != known_pictures.end();) {
            if (i->second.used + keep_pictures < now && i->second.slot >= first_free) {
                free_slots.push_back(i->second.slot);
                i = known_pictures.erase(i);
            } else ++i;
        }
        for (auto i = slots.begin(); i != slots.end();) i = i->second.used + keep_pictures < now ? slots.erase(i) : std::next(i);
    }

    // ---- pipelines ----

    enum class Pass : uint32_t { Shadow, ShadowCut, Depth, DepthCut, Opaque, CutOut, Translucent, SkyPass, Mirror, MirrorCut, MirrorSky, Sprites };
    const RenderShader* shader(const std::string& name) {
        auto& s = shaders[name];
        if (!s) {
            const ShaderCode code = shader_code(name, spirv);
            const bool vertex = name.ends_with("_vs");
            s = device->createShader(code.data, code.size, vertex ? "VSMain" : "PSMain", spirv ? RenderShaderFormat::SPIRV : RenderShaderFormat::DXIL);
        }
        return s.get();
    }
    const RenderPipeline* pipeline(Pass pass, uint32_t samples, bool mirrored, bool two_sided) {
        auto& p = pipelines[{uint32_t(pass), samples, mirrored, two_sided}];
        if (p) return p.get();
        static const RenderInputSlot mesh_slot(0, sizeof(Vertex)), sprite_slot(0, sizeof(Sprite), RenderInputSlotClassification::PER_INSTANCE_DATA);
        static const RenderInputElement mesh_elements[] = {
            {"POSITION", 0, 0, RenderFormat::R32G32B32_FLOAT, 0, 0}, {"NORMAL", 0, 1, RenderFormat::R16G16B16A16_SNORM, 0, 12},
            {"TEXCOORD", 0, 2, RenderFormat::R32G32_FLOAT, 0, 20}, {"COLOR", 0, 3, RenderFormat::R8G8B8A8_UNORM, 0, 28}};
        static const RenderInputElement sprite_elements[] = {
            {"POSITION", 0, 0, RenderFormat::R32G32B32A32_FLOAT, 0, 0}, {"NORMAL", 0, 1, RenderFormat::R32G32B32A32_FLOAT, 0, 16},
            {"COLOR", 0, 2, RenderFormat::R32G32B32A32_FLOAT, 0, 32}, {"TEXCOORD", 0, 3, RenderFormat::R32G32B32A32_FLOAT, 0, 48}};
        const bool shadow_pass = pass == Pass::Shadow || pass == Pass::ShadowCut, depth_pass = pass == Pass::Depth || pass == Pass::DepthCut;
        const bool mirror = pass == Pass::Mirror || pass == Pass::MirrorCut || pass == Pass::MirrorSky, sprites = pass == Pass::Sprites;
        RenderGraphicsPipelineDesc d;
        d.pipelineLayout = mesh_layout.get();
        d.inputSlots = sprites ? &sprite_slot : &mesh_slot;
        d.inputSlotsCount = 1;
        d.inputElements = sprites ? sprite_elements : mesh_elements;
        d.inputElementsCount = 4;
        d.vertexShader = shader(sprites ? "render3d_sprite_vs" : shadow_pass ? "render3d_caster_vs" : depth_pass ? "render3d_depth_vs" : "render3d_mesh_vs");
        d.pixelShader = pass == Pass::Shadow || pass == Pass::Depth ? nullptr : shader(sprites ? "render3d_sprite_ps" : shadow_pass || depth_pass ? "render3d_depth_ps" : mirror ? "render3d_mirror_ps" : "render3d_mesh_ps");
        d.depthEnabled = true;
        d.depthWriteEnabled = pass != Pass::Translucent && pass != Pass::SkyPass && pass != Pass::MirrorSky && !sprites;
        d.depthFunction = RenderComparisonFunction::GREATER_EQUAL;
        d.depthTargetFormat = depth_format;
        d.depthClipEnabled = true;
        d.cullMode = two_sided || shadow_pass || sprites ? RenderCullMode::NONE : RenderCullMode::BACK;
        d.frontFace = mirrored ? RenderFrontFace::CLOCKWISE : RenderFrontFace::COUNTER_CLOCKWISE;
        d.multisampling = RenderMultisampling(samples);
        if (shadow_pass) {
            d.depthBias = -8;
            d.slopeScaledDepthBias = -1.8f;
        } else if (!depth_pass) {
            d.renderTargetCount = 1;
            d.renderTargetFormat[0] = hdr;
            d.renderTargetBlend[0] = RenderBlendDesc::Copy();
            if (pass == Pass::Translucent || sprites) {
                auto& b = d.renderTargetBlend[0];
                b.blendEnabled = true;
                b.srcBlend = sprites ? RenderBlend::ONE : RenderBlend::SRC_ALPHA;
                b.dstBlend = RenderBlend::INV_SRC_ALPHA;
                b.blendOp = RenderBlendOperation::ADD;
                b.srcBlendAlpha = RenderBlend::ONE;
                b.dstBlendAlpha = RenderBlend::INV_SRC_ALPHA;
                b.blendOpAlpha = RenderBlendOperation::ADD;
            }
            d.alphaToCoverageEnabled = pass == Pass::CutOut && samples > 1;
        }
        p = device->createGraphicsPipeline(d);
        return p.get();
    }
    const RenderPipeline* screen_pipeline(const char* name, RenderFormat format, uint32_t samples, int blend) { // 1 adds by the source's alpha, 2 puts over
        const auto number = screen_numbers.try_emplace(name, uint32_t(screen_numbers.size())).first->second;
        auto& p = pipelines[{1000 + number, uint32_t(format), samples, uint32_t(blend)}];
        if (p) return p.get();
        RenderGraphicsPipelineDesc d;
        d.pipelineLayout = screen_layout.get();
        d.vertexShader = shader("render3d_screen_vs");
        d.pixelShader = shader(name);
        d.renderTargetCount = 1;
        d.renderTargetFormat[0] = format;
        d.renderTargetBlend[0] = RenderBlendDesc::Copy();
        d.multisampling = RenderMultisampling(samples);
        if (blend != 0) {
            auto& b = d.renderTargetBlend[0];
            b.blendEnabled = true;
            b.srcBlend = blend == 1 ? RenderBlend::SRC_ALPHA : RenderBlend::ONE;
            b.dstBlend = blend == 1 ? RenderBlend::ONE : RenderBlend::INV_SRC_ALPHA;
            b.srcBlendAlpha = RenderBlend::ONE;
            b.dstBlendAlpha = blend == 1 ? RenderBlend::ONE : RenderBlend::INV_SRC_ALPHA;
        }
        p = device->createGraphicsPipeline(d);
        return p.get();
    }

    // ---- passes ----

    void aim(const RenderFramebuffer* framebuffer, int32_t left, int32_t top, uint32_t width, uint32_t height) {
        list->setFramebuffer(framebuffer);
        list->setViewports(RenderViewport(float(left), float(top), float(width), float(height)));
        list->setScissors(RenderRect(left, top, left + int32_t(width), top + int32_t(height)));
    }
    void screen(const RenderPipeline* pipeline, const RenderFramebuffer* framebuffer, int32_t left, int32_t top, uint32_t width, uint32_t height,
                RenderDescriptorSet* frame, const RenderTexture* source, const RenderTexture* second, ScreenPush push) {
        auto set = screen_set.create(device);
        set->setTexture(0, source, RenderTextureLayout::SHADER_READ);
        set->setTexture(1, second ? second : source, RenderTextureLayout::SHADER_READ);
        screen_with(pipeline, framebuffer, left, top, width, height, frame, set.get(), push);
        sets.push_back(std::move(set));
    }
    void screen_with(const RenderPipeline* pipeline, const RenderFramebuffer* framebuffer, int32_t left, int32_t top, uint32_t width, uint32_t height,
                     RenderDescriptorSet* frame, RenderDescriptorSet* set, ScreenPush push) {
        aim(framebuffer, left, top, width, height);
        list->setGraphicsPipelineLayout(screen_layout.get());
        list->setPipeline(pipeline);
        list->setGraphicsDescriptorSet(frame, 0);
        list->setGraphicsDescriptorSet(set, 1);
        list->setGraphicsPushConstants(0, &push);
        list->setVertexBuffers(0, nullptr, 0, nullptr);
        list->drawInstanced(3, 1, 0, 0);
    }

    // One range with everything a pass needs to know of it.
    struct Item {
        MeshPush push;
        const Shape* shape;
        Range range;
        Blend blend;
        bool two_sided, casts, visible, world;
        Vec3 middle;
        float radius, distance;
    };
    std::vector<Item> items;

    void collect(const View& view) {
        items.clear();
        for (const Draw& draw : view.draws) {
            if (!draw.model || draw.opacity <= 0) continue;
            add(draw, view, false);
        }
        std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.distance < b.distance; });
    }
    void add(const Draw& draw, const View& view, bool sky) {
        const Model& model = *draw.model;
        const Shape* s = shape(model);
        if (!s) return;
        std::vector<uint32_t> places(model.images.size());
        for (size_t i = 0; i < places.size(); ++i) places[i] = 0xFFFFFFFF; // on demand
        const auto place = [&](int32_t image) -> uint32_t {
            if (image < 0 || size_t(image) >= places.size()) return 0xFFFF;
            if (places[image] == 0xFFFFFFFF) {
                const auto other = std::find_if(draw.changed.begin(), draw.changed.end(), [&](const auto& c) { return c.first == uint32_t(image); });
                places[image] = picture(other != draw.changed.end() ? other->second : model.images[image]);
            }
            return places[image];
        };
        const Pose& p = draw.pose;
        const float scale = std::max({length(p.x), length(p.y), length(p.z)});
        for (const Range& range : model.ranges) {
            if (range.material >= model.materials.size() || range.count == 0) continue;
            const Material& m = model.materials[range.material];
            Item item{};
            item.shape = s;
            item.range = range;
            item.blend = draw.opacity < 0.99f && m.blend == Blend::Opaque ? Blend::Translucent : m.blend;
            item.two_sided = m.two_sided;
            item.casts = draw.casts_shadow && m.blend != Blend::Translucent && !sky;
            item.visible = draw.visible;
            item.world = draw.world;
            item.middle = p.point(range.middle);
            item.radius = range.radius * scale;
            item.distance = length(item.middle - view.camera.position) - item.radius;
            MeshPush& push = item.push;
            push.rows = {p.x.x, p.y.x, p.z.x, p.origin.x, p.x.y, p.y.y, p.z.y, p.origin.y, p.x.z, p.y.z, p.z.z, p.origin.z};
            push.base = m.base;
            if (m.surface == Surface::Paint) { push.base.x *= draw.tint.x; push.base.y *= draw.tint.y; push.base.z *= draw.tint.z; }
            float shine = 1;
            if (m.shines == Shines::Headlamps) shine = draw.lamps;
            else if (m.shines == Shines::Brakes) shine = std::min(draw.lamps * 0.22f + draw.brake, 1.0f);
            else if (m.shines == Shines::Heat) shine = draw.heat * draw.heat;
            push.emission = with(m.emission * shine, m.metallic);
            push.numbers = {m.roughness, m.clearcoat, draw.opacity, m.coat_roughness};
            push.pictures = place(m.color) | place(m.normal) << 16;
            push.pictures2 = place(m.metal_rough) | place(m.glow) << 16;
            push.surface = uint32_t(m.surface) | (m.baked_light ? Baked : 0u) | (m.blend == Blend::CutOut ? CutOut : 0u) |
                (m.blend == Blend::Translucent ? TranslucentFlag : 0u) | (sky ? Sky : 0u) | (m.painted ? Painted : 0u);
            if (m.color >= 0 && size_t(m.color) < model.images.size() && model.images[m.color]) {
                if (!model.images[m.color]->wrap_x) push.surface |= ClampX;
                if (!model.images[m.color]->wrap_y) push.surface |= ClampY;
            }
            const auto byte = [](float v) { return uint32_t(std::lround(std::clamp(v, 0.0f, 1.0f) * 255)); };
            push.ambient = byte(draw.ambient.x) | byte(draw.ambient.y) << 8 | byte(draw.ambient.z) << 16;
            items.push_back(item);
        }
    }

    void begin_meshes(RenderDescriptorSet* frame) {
        list->setGraphicsPipelineLayout(mesh_layout.get());
        list->setGraphicsDescriptorSet(frame, 0);
        list->setGraphicsDescriptorSet(pictures.get(), 1);
        bound_pipeline = nullptr;
        bound_shape = nullptr;
    }
    const RenderPipeline* bound_pipeline = nullptr;
    const Shape* bound_shape = nullptr;
    void use(const RenderPipeline* p) {
        if (p != bound_pipeline) list->setPipeline(p);
        bound_pipeline = p;
    }
    void draw_item(const Item& item, const RenderPipeline* p, uint32_t cascade = 0) {
        use(p);
        if (bound_shape != item.shape) {
            const RenderVertexBufferView vertices(item.shape->vertices.get(), item.shape->vertex_bytes);
            const RenderInputSlot slot(0, sizeof(Vertex));
            list->setVertexBuffers(0, &vertices, 1, &slot);
            const RenderIndexBufferView indices(item.shape->indices.get(), item.shape->index_bytes, RenderFormat::R32_UINT);
            list->setIndexBuffer(&indices);
            bound_shape = item.shape;
        }
        if (cascade != 0) {
            MeshPush push = item.push;
            push.ambient = cascade - 1;
            list->setGraphicsPushConstants(0, &push);
        } else {
            list->setGraphicsPushConstants(0, &item.push);
        }
        list->drawIndexedInstanced(item.range.count, 1, item.range.first, 0, 0);
        ++stats.draws;
        stats.triangles += item.range.count / 3;
    }

    Face make_face(RenderTexture* of, uint32_t level, uint32_t face, const RenderTexture* depth) const {
        RenderTextureViewDesc v = RenderTextureViewDesc::Texture2D(hdr);
        v.mipSlice = level;
        v.mipLevels = 1;
        v.arrayIndex = face;
        v.arraySize = 1;
        Face f;
        f.view = of->createTextureView(v);
        const RenderTexture* texture = of;
        const RenderTextureView* view = f.view.get();
        RenderFramebufferDesc d(&texture, 1, depth);
        d.colorAttachmentViews = &view;
        f.framebuffer = device->createFramebuffer(d);
        return f;
    }

    void prepare_once() {
        if (black.texture) return;
        Image one;
        one.width = one.height = 1;
        one.pixels = {255, 255, 255, 255};
        upload(known_pictures[~0ull], one, white_picture);
        upload(known_pictures[~0ull - 1], noise_image(), noise_picture);
        black = color_target(1, 1, hdr);
        white = color_target(1, 1, single);
        for (Target* t : {&black, &white}) {
            to(*t, RenderTextureLayout::COLOR_WRITE);
            list->setFramebuffer(t->framebuffer.get());
            list->clearColor(0, t == &black ? RenderColor(0, 0, 0, 0) : RenderColor(1, 1, 1, 1));
            to(*t, RenderTextureLayout::SHADER_READ);
        }
        cube = device->createTexture(RenderTextureDesc::Texture(RenderTextureDimension::TEXTURE_2D, cube_size, cube_size, 1, cube_levels, 6, hdr,
            RenderTextureFlag::RENDER_TARGET | RenderTextureFlag::CUBE));
        RenderTextureViewDesc whole = RenderTextureViewDesc::TextureCube(hdr);
        whole.mipLevels = cube_levels;
        whole.arraySize = 6;
        cube_view = cube->createTextureView(whole);
        cube_depth = depth_target(cube_size, cube_size);
        for (uint32_t level = 0; level < cube_levels; ++level) {
            Level& l = chain[level];
            l.texture = device->createTexture(RenderTextureDesc::Texture(RenderTextureDimension::TEXTURE_2D, cube_size >> level, cube_size >> level, 1, 1, 6, hdr,
                RenderTextureFlag::RENDER_TARGET | RenderTextureFlag::CUBE));
            RenderTextureViewDesc one_level = whole;
            one_level.mipLevels = 1;
            l.view = l.texture->createTextureView(one_level);
            for (uint32_t face = 0; face < 6; ++face) {
                l.faces[face] = make_face(l.texture.get(), 0, face, level == 0 ? cube_depth.texture.get() : nullptr);
                faces[level][face] = make_face(cube.get(), level, face, nullptr);
            }
        }
    }

    void prepare(Slot& s, uint32_t width, uint32_t height, const Quality& q) {
        if (s.width == width && s.height == height && s.samples == q.samples) return;
        if (s.width != 0) old_slots.push_back(std::move(s));
        s = {};
        s.width = width;
        s.height = height;
        s.samples = q.samples;
        s.depth = depth_target(width, height);
        s.occlusion = color_target((width + 1) / 2, (height + 1) / 2, single);
        s.occlusion_soft = color_target((width + 1) / 2, (height + 1) / 2, single);
        s.color = color_target(width, height, hdr, q.samples);
        s.color_depth = depth_target(width, height, q.samples);
        const RenderTexture* color = s.color.texture.get();
        s.main = device->createFramebuffer(RenderFramebufferDesc(&color, 1, s.color_depth.texture.get()));
        s.resolved = color_target(width, height, hdr);
        s.last = color_target(width, height, hdr);
        to(s.last, RenderTextureLayout::COLOR_WRITE); // it is read before anything was drawn
        list->setFramebuffer(s.last.framebuffer.get());
        list->clearColor(0, RenderColor(0, 0, 0, 0));
        for (uint32_t i = 0, w = (width + 1) / 2, h = (height + 1) / 2; i < bloom_levels && std::min(w, h) > 2; ++i, w = (w + 1) / 2, h = (h + 1) / 2) s.bloom.push_back(color_target(w, h, hdr));
    }
    static constexpr uint64_t numbers_stride = (sizeof(FrameNumbers) + 255) / 256 * 256;

    // The set of a pass: which pictures it may read. Each pass has its own numbers.
    std::unique_ptr<RenderDescriptorSet> frame_descriptors(const FrameNumbers& numbers, const RenderTexture* shadow_map, bool cube_readable,
                                                           const RenderTexture* occlusion, const RenderTexture* depth, const RenderTexture* last) {
        auto set = frame_set.create(device);
        auto buffer = device->createBuffer(RenderBufferDesc::UploadBuffer(numbers_stride, RenderBufferFlag::CONSTANT));
        std::memcpy(buffer->map(), &numbers, sizeof numbers);
        buffer->unmap();
        set->setBuffer(0, buffer.get(), numbers_stride);
        set->setTexture(1, shadow_map, RenderTextureLayout::SHADER_READ);
        set->setTexture(2, cube_readable ? cube.get() : empty_cube.get(), RenderTextureLayout::SHADER_READ, cube_readable ? cube_view.get() : empty_cube_view.get());
        set->setTexture(3, occlusion, RenderTextureLayout::SHADER_READ);
        set->setTexture(4, depth, RenderTextureLayout::SHADER_READ);
        set->setTexture(5, last, RenderTextureLayout::SHADER_READ);
        staging.push_back(std::move(buffer));
        return set;
    }
    std::unique_ptr<RenderTexture> empty_cube;
    std::unique_ptr<RenderTextureView> empty_cube_view;
    std::array<Face, 6> empty_faces;
    void prepare_empty_cube() {
        if (empty_cube) return;
        empty_cube = device->createTexture(RenderTextureDesc::Texture(RenderTextureDimension::TEXTURE_2D, 1, 1, 1, 1, 6, hdr, RenderTextureFlag::RENDER_TARGET | RenderTextureFlag::CUBE));
        RenderTextureViewDesc d = RenderTextureViewDesc::TextureCube(hdr);
        d.mipLevels = 1;
        d.arraySize = 6;
        empty_cube_view = empty_cube->createTextureView(d);
        list->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(empty_cube.get(), RenderTextureLayout::COLOR_WRITE));
        for (uint32_t face = 0; face < 6; ++face) {
            empty_faces[face] = make_face(empty_cube.get(), 0, face, nullptr);
            list->setFramebuffer(empty_faces[face].framebuffer.get());
            list->clearColor(0, RenderColor(0, 0, 0, 0));
        }
        list->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(empty_cube.get(), RenderTextureLayout::SHADER_READ));
    }

    void draw_shadows(const View& view, const Quality& q, const std::array<Cascade, cascade_count>& parts, RenderDescriptorSet* frame) {
        const uint32_t side = q.shadow_texels * 2;
        if (shadow.width != side) {
            if (shadow.texture) old_targets.push_back(std::move(shadow));
            shadow = depth_target(side, side);
        }
        to(shadow, RenderTextureLayout::DEPTH_WRITE);
        list->setFramebuffer(shadow.framebuffer.get());
        list->clearDepth(true, 0);
        begin_meshes(frame);
        const Vec3 to_sun = normalize(view.weather.to_sun);
        for (uint32_t i = 0; i < cascade_count; ++i) {
            const Cascade& c = parts[i];
            const int32_t left = int32_t((i & 1) * q.shadow_texels), top = int32_t((i >> 1) * q.shadow_texels);
            list->setViewports(RenderViewport(float(left), float(top), float(q.shadow_texels), float(q.shadow_texels)));
            list->setScissors(RenderRect(left, top, left + int32_t(q.shadow_texels), top + int32_t(q.shadow_texels)));
            for (const Item& item : items) {
                if (!item.casts) continue;
                const Vec3 d = item.middle - c.middle;
                const float along = dot(d, to_sun), reach = c.radius + item.radius;
                if (dot(d, d) - along * along > reach * reach || along < -reach) continue;
                if (item.radius < c.texel) continue;
                draw_item(item, pipeline(item.blend == Blend::CutOut ? Pass::ShadowCut : Pass::Shadow, 1, false, true), i + 1);
            }
        }
        to(shadow, RenderTextureLayout::SHADER_READ);
    }

    // Renews one face of the surroundings, or all after a cut.
    void draw_surroundings(const View& view, const FrameNumbers& numbers) {
        const bool all = !cube_ready || view.cut || cube_owner != int(view.slot);
        cube_owner = int(view.slot);
        static constexpr Vec3 ahead[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        static constexpr Vec3 above[6] = {{0, 1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}, {0, 1, 0}};
        const int first = all ? 0 : next_face, last = all ? 5 : next_face;
        next_face = (next_face + 1) % 6;
        const auto turn = [&](RenderTexture* texture, RenderTextureLayout layout) { list->barriers(RenderBarrierStage::GRAPHICS, RenderTextureBarrier(texture, layout)); };
        turn(chain[0].texture.get(), RenderTextureLayout::COLOR_WRITE);
        to(cube_depth, RenderTextureLayout::DEPTH_WRITE);
        for (int face = first; face <= last; ++face) {
            FrameNumbers n = numbers;
            Camera c = view.camera;
            c.position = view.reflection_at + Vec3{0, 0, 0.3f};
            c.forward = ahead[face];
            c.up = above[face];
            c.left = cross(c.forward, c.up); // a cube is seen from inside: its faces are mirrored
            c.half_width = c.half_height = 1;
            c.nearest = 0.3f;
            c.mirrored = false;
            n.view_projection = view_projection(c);
            n.eye = with(c.position, view.seconds);
            n.forward = with(c.forward, 1);
            n.left = with(c.left, 1);
            n.up = with(c.up, c.nearest);
            n.size = {cube_size, cube_size, 1.0f / cube_size, 1.0f / cube_size};
            n.choices = {0, 0, 0, numbers.choices.w};
            auto set = frame_descriptors(n, shadow_texture(), false, white.texture.get(), black.texture.get(), black.texture.get());
            aim(chain[0].faces[face].framebuffer.get(), 0, 0, cube_size, cube_size);
            list->clearDepth(true, 0);
            list->clearColor(0, RenderColor(view.weather.fog.x, view.weather.fog.y, view.weather.fog.z, 1));
            begin_meshes(set.get());
            const Frustum f = frustum(c);
            for (const Item& item : items)
                if (item.world && item.blend != Blend::Translucent && f.sees(item.middle, item.radius))
                    draw_item(item, pipeline(item.blend == Blend::CutOut ? Pass::MirrorCut : Pass::Mirror, 1, true, item.two_sided));
            for (const Item& item : sky_items) draw_item(item, pipeline(Pass::MirrorSky, 1, true, true));
            sets.push_back(std::move(set));
        }
        // The smaller levels of these faces, each from the whole level before.
        auto plain = frame_descriptors(numbers, black.texture.get(), false, white.texture.get(), black.texture.get(), black.texture.get());
        turn(cube.get(), RenderTextureLayout::COLOR_WRITE);
        for (uint32_t level = 0; level < cube_levels; ++level) {
            const uint32_t side = cube_size >> level;
            if (level > 0) {
                turn(chain[level].texture.get(), RenderTextureLayout::COLOR_WRITE);
                for (int face = first; face <= last; ++face)
                    filter(chain[level - 1], chain[level].faces[face], side, plain.get(), {with(ahead[face], 0), with(above[face], 2.6f / float(side))});
            }
            turn(chain[level].texture.get(), RenderTextureLayout::SHADER_READ);
            for (int face = first; face <= last; ++face) filter(chain[level], faces[level][face], side, plain.get(), {with(ahead[face], 0), with(above[face], 0)});
        }
        sets.push_back(std::move(plain));
        turn(cube.get(), RenderTextureLayout::SHADER_READ);
        cube_ready = true;
    }
    void filter(const Level& from, const Face& to, uint32_t side, RenderDescriptorSet* frame, ScreenPush push) {
        auto set = screen_set.create(device);
        set->setTexture(0, from.texture.get(), RenderTextureLayout::SHADER_READ, from.view.get());
        set->setTexture(1, black.texture.get(), RenderTextureLayout::SHADER_READ);
        screen_with(screen_pipeline("render3d_cube_ps", hdr, 1, 0), to.framebuffer.get(), 0, 0, side, side, frame, set.get(), push);
        sets.push_back(std::move(set));
    }
    const RenderTexture* shadow_texture() const { return shadow.texture && shadow.layout == RenderTextureLayout::SHADER_READ ? shadow.texture.get() : black.texture.get(); }

    std::vector<Item> sky_items;

    void draw(RenderCommandList* commands, const Gpu::Target& target, const View& view, Quality q) {
        if (target.width < 8 || target.height < 8 || !target.framebuffer) return;
        list = commands;
        ++now;
        stats = {};
        const auto supported = device->getSampleCountsSupported(hdr) & device->getSampleCountsSupported(depth_format);
        while (q.samples > 1 && !(supported & q.samples)) q.samples /= 2;
        q.samples = std::max(q.samples, 1u);
        free_unused();
        prepare_once();
        prepare_empty_cube();
        Slot& s = slots[view.slot];
        prepare(s, target.width, target.height, q);
        s.used = now;
        for (uint64_t k : {~0ull, ~0ull - 1}) known_pictures[k].used = now;

        collect(view);
        sky_items.clear();
        if (view.sky && view.backdrop) {
            Draw sky;
            sky.model = view.sky;
            std::vector<Item> others = std::move(items);
            items.clear();
            add(sky, view, true);
            sky_items = std::move(items);
            items = std::move(others);
        }
        const Camera& c = view.camera;
        const Weather& w = view.weather;
        const bool shadows = q.shadows && luminance(w.sun) > 0;
        const auto parts = cascades(c, w.to_sun, shadow_far, q.shadow_texels);
        const bool surroundings = q.surroundings && view.backdrop;

        FrameNumbers n{};
        n.view_projection = view_projection(c);
        if (view.cut) s.has_last = false;
        n.before = s.has_last ? s.before : n.view_projection;
        for (int i = 0; i < cascade_count; ++i) n.cascade[i] = parts[i].matrix;
        n.cascade_end = {parts[0].end, parts[1].end, parts[2].end, 0.5f / float(q.shadow_texels)};
        n.cascade_texel = {parts[0].texel, parts[1].texel, parts[2].texel, shadows ? 1.0f : 0.0f};
        n.eye = with(c.position, view.seconds);
        n.forward = with(c.forward, c.half_width);
        n.left = with(c.mirrored ? -c.left : c.left, c.half_height);
        n.up = with(c.up, c.nearest);
        n.to_sun = with(normalize(w.to_sun), w.night ? 1.0f : 0.0f);
        n.sun = with(w.sun, w.wetness);
        n.sky = with(w.sky, w.rain);
        n.ground = with(w.ground, float(cube_levels - 1));
        n.fog = with(w.fog, view.backdrop ? w.fog_density : 0);
        n.size = {float(s.width), float(s.height), 1.0f / float(s.width), 1.0f / float(s.height)};
        // The lamps and cars nearest to the viewer.
        auto lamps = view.lights;
        std::erase_if(lamps, [&](const Light& l) { return !frustum(c).sees(l.position + l.direction * (l.range * 0.5f), l.range * 0.6f); });
        std::stable_sort(lamps.begin(), lamps.end(), [&](const Light& a, const Light& b) { return length(a.position - c.position) - a.range < length(b.position - c.position) - b.range; });
        const size_t lamp_count = std::min<size_t>(lamps.size(), most_lights);
        for (size_t i = 0; i < lamp_count; ++i) {
            const Light& l = lamps[i];
            n.lights[i] = {with(l.position, 1 / std::max(l.range, 0.1f)), with(l.direction, l.outer), with(l.color, 1 / std::max(l.inner - l.outer, 1e-3f))};
        }
        int cars = 0;
        for (const Draw& d : view.draws)
            if (!d.world && d.model && d.casts_shadow && d.model->radius > 1 && cars < int(most_cars))
                n.cars[cars++] = {with(d.pose.origin, d.model->half.x * length(d.pose.x)), with(normalize(d.pose.x), d.model->half.y * length(d.pose.y))};
        n.air = {w.fog_base, 1 / std::max(w.fog_height, 1.0f), w.exposure, float(lamp_count)};
        n.choices = {surroundings ? 1.0f : 0.0f, q.occlusion ? 1.0f : 0.0f, s.has_last ? 1.0f : 0.0f, float(cars)};

        auto first = frame_descriptors(n, black.texture.get(), false, white.texture.get(), black.texture.get(), black.texture.get());
        if (shadows) draw_shadows(view, q, parts, first.get());
        if (surroundings) draw_surroundings(view, n);

        // Depth first, without samples: occlusion, reflections and smoke read it.
        const Frustum seen = frustum(c);
        const auto in_view = [&](const Item& i) { return i.visible && seen.sees(i.middle, i.radius); };
        to(s.depth, RenderTextureLayout::DEPTH_WRITE);
        aim(s.depth.framebuffer.get(), 0, 0, s.width, s.height);
        list->clearDepth(true, 0);
        begin_meshes(first.get());
        for (const Item& item : items)
            if (item.blend != Blend::Translucent && in_view(item)) draw_item(item, pipeline(item.blend == Blend::CutOut ? Pass::DepthCut : Pass::Depth, 1, c.mirrored, item.two_sided));
        to(s.depth, RenderTextureLayout::SHADER_READ);

        auto deep = frame_descriptors(n, black.texture.get(), false, white.texture.get(), s.depth.texture.get(), black.texture.get());
        if (q.occlusion) {
            to(s.occlusion, RenderTextureLayout::COLOR_WRITE);
            screen(screen_pipeline("render3d_occlusion_ps", single, 1, 0), s.occlusion.framebuffer.get(), 0, 0, s.occlusion.width, s.occlusion.height, deep.get(), black.texture.get(), nullptr, {});
            to(s.occlusion, RenderTextureLayout::SHADER_READ);
            to(s.occlusion_soft, RenderTextureLayout::COLOR_WRITE);
            screen(screen_pipeline("render3d_occlusion_blur_ps", single, 1, 0), s.occlusion_soft.framebuffer.get(), 0, 0, s.occlusion.width, s.occlusion.height, deep.get(), s.occlusion.texture.get(), nullptr,
                {{1.0f / float(s.occlusion.width), 1.0f / float(s.occlusion.height), 0, 0}, {}});
            to(s.occlusion_soft, RenderTextureLayout::SHADER_READ);
        }

        to(s.last, RenderTextureLayout::SHADER_READ);
        auto frame = frame_descriptors(n, shadow_texture(), surroundings, q.occlusion ? s.occlusion_soft.texture.get() : white.texture.get(), s.depth.texture.get(), s.last.texture.get());
        to(s.color, RenderTextureLayout::COLOR_WRITE);
        to(s.color_depth, RenderTextureLayout::DEPTH_WRITE);
        aim(s.main.get(), 0, 0, s.width, s.height);
        list->clearDepth(true, 0);
        list->clearColor(0, view.backdrop ? RenderColor(w.fog.x, w.fog.y, w.fog.z, 1) : RenderColor(0, 0, 0, 0));
        begin_meshes(frame.get());
        for (Blend blend : {Blend::Opaque, Blend::CutOut})
            for (const Item& item : items)
                if (item.blend == blend && in_view(item)) draw_item(item, pipeline(blend == Blend::CutOut ? Pass::CutOut : Pass::Opaque, q.samples, c.mirrored, item.two_sided));
        for (const Item& item : sky_items) draw_item(item, pipeline(Pass::SkyPass, q.samples, c.mirrored, true));
        for (auto i = items.rbegin(); i != items.rend(); ++i)
            if (i->blend == Blend::Translucent && in_view(*i)) draw_item(*i, pipeline(Pass::Translucent, q.samples, c.mirrored, i->two_sided));
        if (!view.sprites.empty()) {
            auto sprites = view.sprites;
            std::stable_sort(sprites.begin(), sprites.end(), [&](const Sprite& a, const Sprite& b) { return dot(a.position - c.position, c.forward) > dot(b.position - c.position, c.forward); });
            const uint32_t bytes = uint32_t(sprites.size() * sizeof(Sprite));
            const RenderVertexBufferView vertices(stage(sprites.data(), bytes, RenderBufferFlag::VERTEX), bytes);
            const RenderInputSlot slot(0, sizeof(Sprite), RenderInputSlotClassification::PER_INSTANCE_DATA);
            use(pipeline(Pass::Sprites, q.samples, c.mirrored, true));
            list->setVertexBuffers(0, &vertices, 1, &slot);
            bound_shape = nullptr;
            list->drawInstanced(6, uint32_t(sprites.size()), 0, 0);
            ++stats.draws;
        }
        to(s.color, RenderTextureLayout::SHADER_READ);

        to(s.resolved, RenderTextureLayout::COLOR_WRITE);
        screen(screen_pipeline(q.samples > 1 ? "render3d_resolve_many_ps" : "render3d_resolve_ps", hdr, 1, 0), s.resolved.framebuffer.get(), 0, 0, s.width, s.height, first.get(), s.color.texture.get(), black.texture.get(), {});
        to(s.resolved, RenderTextureLayout::SHADER_READ);

        const bool glow = q.bloom > 0 && !s.bloom.empty();
        if (glow) {
            const Target* from = &s.resolved;
            for (size_t i = 0; i < s.bloom.size(); ++i) {
                to(s.bloom[i], RenderTextureLayout::COLOR_WRITE);
                screen(screen_pipeline("render3d_bloom_down_ps", hdr, 1, 0), s.bloom[i].framebuffer.get(), 0, 0, s.bloom[i].width, s.bloom[i].height, first.get(), from->texture.get(), nullptr,
                    {{1.0f / float(from->width), 1.0f / float(from->height), i == 0 ? w.exposure : 0, 0}, {}});
                to(s.bloom[i], RenderTextureLayout::SHADER_READ);
                from = &s.bloom[i];
            }
            for (size_t i = s.bloom.size() - 1; i-- > 0;) {
                const Target& below = s.bloom[i + 1];
                to(s.bloom[i], RenderTextureLayout::COLOR_WRITE);
                screen(screen_pipeline("render3d_bloom_up_ps", hdr, 1, 2), s.bloom[i].framebuffer.get(), 0, 0, s.bloom[i].width, s.bloom[i].height, first.get(), below.texture.get(), nullptr,
                    {{1.0f / float(below.width), 1.0f / float(below.height), 0.55f, 0}, {}});
                to(s.bloom[i], RenderTextureLayout::SHADER_READ);
            }
        }
        const ScreenPush grade{{w.exposure, glow ? std::min(q.bloom, 1.0f) : 0, q.saturation, view.backdrop ? 1.0f : 0.0f},
            {view.backdrop ? q.vignette : 0, view.backdrop ? q.sharpening : 0, 1.0f / 255, float(q.tone_mapping)}};
        screen(screen_pipeline("render3d_final_ps", RenderFormat(target.format), std::max(target.samples, 1u), view.backdrop ? 0 : 2), target.framebuffer, target.left, target.top, target.width, target.height,
            first.get(), s.resolved.texture.get(), glow ? s.bloom[0].texture.get() : black.texture.get(), grade);
        std::swap(s.resolved, s.last);
        s.before = n.view_projection;
        s.has_last = true;
        for (auto* set : {&first, &deep, &frame}) sets.push_back(std::move(*set));
        stats.models = uint32_t(shapes.size());
        stats.pictures = uint32_t(known_pictures.size());
        for (const auto& [key, p] : known_pictures) stats.picture_bytes += p.bytes;
        list = nullptr;
    }
};

void Gpu::draw(RenderCommandList* list, const Target& target, const View& view, const Quality& quality) { parts_->draw(list, target, view, quality); }

Gpu::Gpu(RenderDevice* device, bool spirv) : parts_(std::make_unique<Parts>(device, spirv)) {}
Gpu::~Gpu() = default;
const Statistics& Gpu::statistics() const { return parts_->stats; }
}
