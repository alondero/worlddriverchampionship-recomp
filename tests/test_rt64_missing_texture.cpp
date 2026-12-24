// ROM-free reproducer for draws whose tile has no texture in RT64's cache.
//
// Drives RT64 with raw RDP commands on a real device and reads the result back
// from RDRAM. Each case ends in a draw that RT64 cannot resolve to a texture:
//
//   undefined  the tile was never described (SetTile line = 0)
//   regrown    the same draw, after one full sync evicted the texture at cache
//              index 0 and grew the descriptor set, as loading a race over
//              the menu can
//   evicted    with readback off, the cache evicts the texture in the same full
//              sync that queues the draw using it
//
// All of them used to sample descriptor 0, which nothing guarantees is written.
// Exit code 77 (skipped) means no Vulkan device or window was available.
#ifndef HLSL_CPU
#define HLSL_CPU
#endif
#include "hle/rt64_application.h"
#include "hle/rt64_state.h"
#include "hle/rt64_workload_queue.h"

#include <SDL.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <string>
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

    // Load a solid 8x8 RGBA16 texture into TMEM 0 and describe it as tile 0.
    // RT64 reads the texels at the full sync, so each load of a frame needs
    // its own copy.
    void load(uint16_t color) {
        const uint32_t address = texture_address + loads++ * 128;
        for (uint32_t i = 0; i < 64; ++i) half(rdram, address + i * 2) = color;
        command(0xFD100007, address);
        command(0xF5100400, loaded_tile << 24);
        command(0xF4000000, loaded_tile << 24 | (7 * 4) << 12 | 7 * 4);
        command(0xF2000000, loaded_tile << 24 | (7 * 4) << 12 | 7 * 4);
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
    if (name != "undefined" && name != "regrown" && name != "evicted") {
        std::fprintf(stderr, "usage: %s undefined|regrown|evicted\n", argv[0]);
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
