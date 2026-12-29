// ROM-free reproducer for texture draws that crashed Vulkan drivers.
//
// Drives RT64 with raw RDP commands on a real device and reads the result back
// from RDRAM. Every case but `lod`, `reused` and `grown` ends in
// a draw without a texture:
//
//   undefined  the tile was never described (SetTile line = 0)
//   regrown    the same draw, after one full sync evicted the texture at cache
//              index 0 and grew the descriptor set
//   lod        two textures picked per pixel by LOD. Every texture exists. The
//              fault is in llvmpipe since Mesa 25.2: see patch 0037.
//   evicted    with readback off, the cache evicts the texture in the same full
//              sync that queues the draw using it
//   reused     a texture that the CPU loaded into a small part of an old frame
//              buffer's memory. RT64 drew the old picture instead: see patch 0038.
//   grown      no draw: a frame buffer that grew has no replaced memory by that
//
// Those used to sample descriptor 0, which nothing guarantees is written.
// Exit code 77 (skipped) means no Vulkan device or window was available.
#ifndef HLSL_CPU
#define HLSL_CPU
#endif
#include "hle/rt64_application.h"
#include "hle/rt64_state.h"
#include "hle/rt64_workload_queue.h"

#include <SDL.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {
constexpr int skipped = 77;
constexpr uint32_t color_address = 0x100000;
constexpr uint32_t texture_address = 0x200000;
constexpr uint32_t list_address = 0x300000;
constexpr uint32_t width = 64, height = 64;
constexpr uint32_t loaded_tile = 0, undefined_tile = 5;

uint8_t header[64]{}, dmem[4096]{}, imem[4096]{};
uint32_t mi{}, dpc[8]{}, vi[14]{};
void interrupts() {}

// RDRAM holds host-order words, so a 16-bit guest address swaps halfwords.
uint16_t& half(std::vector<uint8_t>& rdram, uint32_t address) {
    return *reinterpret_cast<uint16_t*>(&rdram[address ^ 2]);
}

struct Player {
    std::vector<uint8_t> rdram = std::vector<uint8_t>(8 * 1024 * 1024);
    std::unique_ptr<RT64::Application> app;
    std::vector<uint32_t> list;
    uint32_t loads = 0;
    bool readback = true;

    void command(uint32_t w0, uint32_t w1) {
        list.push_back(w0);
        list.push_back(w1);
    }

    // Load a solid 8x8 RGBA16 texture into the tile's own part of TMEM and
    // describe it as that tile. RT64 reads the texels at the full sync, so each
    // load of a frame needs its own copy.
    void load(uint16_t color, uint32_t tile = loaded_tile) {
        const uint32_t address = texture_address + loads++ * 128;
        for (uint32_t i = 0; i < 64; ++i) half(rdram, address + i * 2) = color;
        command(0xFD100007, address);
        command(0xF5100400 | tile * 16, tile << 24);
        command(0xF4000000, tile << 24 | (7 * 4) << 12 | 7 * 4);
        command(0xF2000000, tile << 24 | (7 * 4) << 12 | 7 * 4);
    }

    // Clamp the tile to 6x6 of its 8x8 texels. No host sampler can do that, so
    // RT64 filters it with separate fetches.
    void clamp_inside_mask(uint32_t tile) {
        command(0xF5100400 | tile * 16, tile << 24 | 0x8C230);
        command(0xF2002002, tile << 24 | 22 << 12 | 22);
    }

    // Textured triangle (64,0) (64,64) (0,64), so its slanted edge is on the
    // left. W falls along X and Y, so the texture coordinate derivative, and
    // with it the LOD tile, changes.
    void lod_triangle(uint32_t s, uint32_t dw_dx, uint32_t dw_dy) {
        const uint32_t bottom = 64 * 4, last_level = 4, minus_one = 0xFFFF0000;
        const uint32_t w = 30000 - 64 * dw_dx;
        command(0x0A800000 | last_level << 19 | bottom, bottom << 16);
        command(64 << 16, 0);                      // low edge, unused
        command(64 << 16, minus_one);              // major edge, X falls by 1 per line
        command(64 << 16, 0);                      // middle edge, X = 64
        command(s << 16, w << 16);                 // S, W
        command(0, (0x10000 - dw_dx) << 16);       // per X
        command(0, 0);
        command(0, 0);
        command(0, (dw_dx - dw_dy) << 16);         // along the major edge
        command(0, (0x10000 - dw_dy) << 16);       // per Y
        command(0, 0);
        command(0, 0);
    }

    void draw(uint32_t tile) {
        command(0xE4000000 | (width * 4) << 12 | height * 4, tile << 24);
        command(0, 0x04000400);
    }

    void begin() {
        list.clear();
        loads = 0;
        command(0xFF100000 | (width - 1), color_address);
        command(0xED000000, (width * 4) << 12 | height * 4);
        command(0xEF000000, 0x0F0A4000);  // one cycle, opaque surface
        command(0xFCFFFFFF, 0xFFFCF279);  // output texel 0
    }

    // Submits the frame and waits until RT64 has rendered it.
    void end() {
        command(0xE9000000, 0);
        std::memcpy(&rdram[list_address], list.data(), list.size() * 4);
        // RT64 clears this setting at every full sync.
        app->state->setRenderToRAM(readback);
        app->processDisplayLists(rdram.data(), list_address, list_address + uint32_t(list.size() * 4), false);
        app->workloadQueue->waitForWorkloadId(app->state->workloadId);
        app->workloadQueue->waitForIdle();
    }

    void frame(std::initializer_list<uint16_t> colors) {
        begin();
        for (uint16_t color : colors) {
            load(color);
            draw(loaded_tile);
        }
        end();
    }

    uint16_t pixel() { return half(rdram, color_address + (height / 2 * width + width / 2) * 2); }
};

bool expect(const char* what, uint16_t actual, uint16_t wanted) {
    if (actual == wanted) return true;
    std::fprintf(stderr, "%s: pixel %04x, expected %04x\n", what, actual, wanted);
    return false;
}

void draw_undefined(Player& player) {
    player.begin();
    player.draw(undefined_tile);
    player.end();
}

// Leaves cache index 0 empty and unwritten in a new descriptor set.
void regrow(Player& player) {
    player.frame({0x0843});  // cache index 0
    player.frame({0x07C1});
    player.frame({0xF801});  // the texture `evicted` loses
    for (int i = 0; i < 5; ++i) player.frame({0x07C1});
    player.frame({0x1001, 0x2001, 0x3001, 0x4001, 0x5001, 0x6001});
}

bool index_zero_empty(Player& player) {
    const auto& textures = player.app->textureCache->textureMap.textures;
    if (textures.size() > 1 && textures[0] == nullptr) return true;
    std::fprintf(stderr, "the setup did not leave cache index 0 empty\n");
    return false;
}

// RasterShaderCache::waitForAll drops the shaders that are still queued.
bool wait_for_shaders(RT64::RasterShaderCache& cache) {
    for (int i = 0; i < 6000; ++i) {
        size_t submitted, compiled;
        { std::lock_guard lock(cache.submissionMutex); submitted = cache.shaderHashes.size(); }
        { std::lock_guard lock(cache.GPUShadersMutex); compiled = cache.GPUShaders.size(); }
        if (submitted > 0 && compiled == submitted) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    std::fprintf(stderr, "the specialized shaders were not compiled\n");
    return false;
}

bool run(const std::string& name, Player& player) {
    if (name == "undefined") {
        // RT64 starts from the frame buffer in RDRAM, so make the draw visible.
        for (uint32_t i = 0; i < width * height; ++i) half(player.rdram, color_address + i * 2) = 0xFFFF;
        draw_undefined(player);
        // No texture reads as transparent black.
        return expect("undefined tile", player.pixel() & 0xFFFE, 0);
    }
    if (name == "regrown") {
        regrow(player);
        if (!index_zero_empty(player)) return false;
        draw_undefined(player);
        return expect("undefined tile", player.pixel() & 0xFFFE, 0);
    }
    if (name == "lod") {
        // The first frames use the ubershader. The fault needs the specialized
        // one, so draw again once it is compiled.
        for (int frame = 0; frame < 2; ++frame) {
            player.begin();
            player.command(0xEF192000, 0x0F0A4000);  // two cycles, perspective, LOD, bilinear
            player.command(0xFC117FFF, 0xFFFFF238);  // texel 0 * texel 1
            // Both sides of the last LOD border use the last tile as their second
            // texture, but a different first one.
            for (uint32_t tile = 0; tile < 5; ++tile) {
                player.load(uint16_t((31 - tile) << 11 | 0x7FF), tile);
                player.clamp_inside_mask(tile);
            }
            // Sweep the LOD borders so that some cross the triangle's edge
            // between the two quads the driver shades together.
            for (uint32_t i = 0; i < 64; ++i) player.lod_triangle(2000 + i * 460, 400 - i * 2, 10 + i);
            player.end();
            if (!wait_for_shaders(*player.app->rasterShaderCache)) return false;
        }
        const uint16_t pixel = half(player.rdram, color_address + (56 * width + 56) * 2);
        if (pixel >= 0xC000) return true;
        std::fprintf(stderr, "LOD triangle: pixel %04x is not bright\n", pixel);
        return false;
    }
    if (name == "grown") {
        // The last page is hashed again when more of a frame buffer is drawn.
        std::vector<uint8_t> ram(0x3000, 0x55);
        const auto replaced_after = [&](uint32_t changed) {
            RT64::Framebuffer buffer;
            buffer.syncsSinceDraw = 1000;
            buffer.RAMBytes = 0x1800;
            buffer.hashRAMPages(ram.data(), false);
            buffer.RAMBytes = 0x2800;
            if (changed != 0) ram[changed] ^= 1;
            buffer.hashRAMPages(ram.data(), true);
            return buffer.isRAMReplaced(0, 0x2800);
        };
        if (!replaced_after(0) && !replaced_after(0x1900) && replaced_after(0x1700)) return true;
        std::fprintf(stderr, "a larger frame buffer: wrong pages count as replaced\n");
        return false;
    }
    if (name == "reused") {
        // A white 320x240 picture around the memory that the textures use later.
        constexpr uint32_t old_width = 320, old_height = 240, old_address = texture_address - 0x10000;
        const auto fill = [&](uint32_t address, uint32_t across, uint32_t down) {
            player.begin();
            player.command(0xFF100000 | (across - 1), address);
            player.command(0xED000000, (across * 4) << 12 | down * 4);
            player.command(0xEF300000, 0);
            player.command(0xF7000000, 0xFFFFFFFF);
            player.command(0xF6000000 | ((across - 1) * 4) << 12 | (down - 1) * 4, 0);
            player.end();
        };
        const auto samples_old_picture = [&](uint32_t address) {
            return player.app->state->framebufferManager.findMostRecentContaining(address, address + 128) != nullptr;
        };
        fill(old_address, old_width, old_height);
        if (!expect("old picture", half(player.rdram, texture_address), 0xFFFF)) return false;
        // The CPU edits a picture that is still in use: it stays one picture.
        half(player.rdram, texture_address) = 0x1235;
        fill(color_address, width, height);
        if (!samples_old_picture(texture_address)) {
            std::fprintf(stderr, "a CPU write hid a picture in use\n");
            return false;
        }
        for (int i = 0; i < 10; ++i) fill(color_address, width, height);
        // Once nothing draws it, only what the CPU wrote is lost to it.
        if (samples_old_picture(texture_address) || !samples_old_picture(texture_address + 0x4000)) {
            std::fprintf(stderr, "wrong part of an abandoned picture is left\n");
            return false;
        }
        player.frame({0xF801});
        return expect("texture in the old picture", player.pixel(), 0xF801);
    }
    player.readback = false;
    regrow(player);
    if (!index_zero_empty(player)) return false;
    player.frame({0xF801});
    player.readback = true;
    return true;
}
}

int main(int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    if (name != "undefined" && name != "regrown" && name != "evicted" && name != "lod" && name != "reused" && name != "grown") {
        std::fprintf(stderr, "usage: %s undefined|regrown|evicted|lod|reused|grown\n", argv[0]);
        return 2;
    }
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return skipped;
    SDL_Window* window = SDL_CreateWindow("rt64", 0, 0, 320, 240, SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN);
    if (window == nullptr) return skipped;

    Player player;
    RT64::Application::Core core{};
    core.window = window;
    core.HEADER = header;
    core.RDRAM = player.rdram.data();
    core.DMEM = dmem;
    core.IMEM = imem;
    core.checkInterrupts = interrupts;
    core.MI_INTR_REG = &mi;
    uint32_t** const dpc_fields[] = {&core.DPC_START_REG, &core.DPC_END_REG, &core.DPC_CURRENT_REG, &core.DPC_STATUS_REG,
        &core.DPC_CLOCK_REG, &core.DPC_BUFBUSY_REG, &core.DPC_PIPEBUSY_REG, &core.DPC_TMEM_REG};
    for (int i = 0; i < 8; ++i) *dpc_fields[i] = &dpc[i];
    uint32_t** const vi_fields[] = {&core.VI_STATUS_REG, &core.VI_ORIGIN_REG, &core.VI_WIDTH_REG, &core.VI_INTR_REG,
        &core.VI_V_CURRENT_LINE_REG, &core.VI_TIMING_REG, &core.VI_V_SYNC_REG, &core.VI_H_SYNC_REG, &core.VI_LEAP_REG,
        &core.VI_H_START_REG, &core.VI_V_START_REG, &core.VI_V_BURST_REG, &core.VI_X_SCALE_REG, &core.VI_Y_SCALE_REG};
    for (int i = 0; i < 14; ++i) *vi_fields[i] = &vi[i];

    RT64::ApplicationConfiguration config;
    config.useConfigurationFile = false;
    config.detectDataPath = false;
    player.app = std::make_unique<RT64::Application>(core, config);
    player.app->userConfig.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Vulkan;
    if (player.app->setup(0) != RT64::Application::SetupResult::Success || !player.app->device) return skipped;

    bool passed = run(name, player);
    // The renderer must survive and still draw a texture that does exist.
    player.frame({0x003F});
    passed = expect("texture after the missing one", player.pixel(), 0x003F) && passed;
    std::printf("%s: %s\n", name.c_str(), passed ? "passed" : "failed");
    std::fflush(nullptr);
    // Application::end aborts in the file dialog's D-Bus teardown on hosts
    // without a session bus. Teardown is not under test.
    std::_Exit(passed ? 0 : 1);
}
