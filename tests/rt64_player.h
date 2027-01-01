#pragma once
// Runs RT64 on a real device without the game: raw RDP commands go in, and the
// picture comes back from RDRAM. Each program that includes this is one process.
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

namespace rt64_player {
constexpr int skipped = 77;
constexpr uint32_t color_address = 0x100000;
constexpr uint32_t texture_address = 0x200000;
constexpr uint32_t list_address = 0x300000;
constexpr uint32_t width = 64, height = 64;
constexpr uint32_t loaded_tile = 0, undefined_tile = 5;

inline uint8_t header[64]{}, dmem[4096]{}, imem[4096]{};
inline uint32_t mi{}, dpc[8]{}, vi[14]{};
inline void interrupts() {}

// RDRAM holds host-order words, so a 16-bit guest address swaps halfwords.
inline uint16_t& half(std::vector<uint8_t>& rdram, uint32_t address) {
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

inline bool expect(const char* what, uint16_t actual, uint16_t wanted) {
    if (actual == wanted) return true;
    std::fprintf(stderr, "%s: pixel %04x, expected %04x\n", what, actual, wanted);
    return false;
}

// False when the machine has no Vulkan device or window: the test is skipped.
inline bool start(Player& player) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    SDL_Window* window = SDL_CreateWindow("rt64", 0, 0, 320, 240, SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN);
    if (window == nullptr) return false;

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
    if (player.app->setup(0) != RT64::Application::SetupResult::Success || !player.app->device) return false;
    return true;
}

// Application::end aborts in the file dialog's D-Bus teardown on hosts
// without a session bus. Teardown is not under test.
[[noreturn]] inline void finish(const std::string& name, bool passed) {
    std::printf("%s: %s\n", name.c_str(), passed ? "passed" : "failed");
    std::fflush(nullptr);
    std::_Exit(passed ? 0 : 1);
}
}
