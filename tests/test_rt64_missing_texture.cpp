// ROM-free reproducer for texture draws that crashed Vulkan drivers.
//
// Drives RT64 with raw RDP commands on a real device and reads the result back
// from RDRAM. Every case but `lod`, `reused`, `grown` and `farthest` ends in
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
//   farthest   triangles with perspective at the farthest primitive depth. RT64
//              left out the parts where it rounded to more: see patch 0043.
//
// Those used to sample descriptor 0, which nothing guarantees is written.
// Exit code 77 (skipped) means no Vulkan device or window was available.
#include "rt64_player.h"

using namespace rt64_player;

namespace {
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
    if (name == "farthest") {
        int missing = 0;
        for (uint32_t i = 0; i < 40; ++i) {
            player.begin();
            player.command(0xEF300000, 0);             // fill black
            player.command(0xF7000000, 0x00010001);
            player.command(0xF6000000 | ((width - 1) * 4) << 12 | (height - 1) * 4, 0);
            player.command(0xE7000000, 0);
            player.command(0xEE000000, 0x7FFF0000);    // primitive depth
            player.command(0xEF080000, 0x0F0A4004);    // one cycle, perspective, primitive depth
            player.command(0xFCFFFFFF, 0xFFFF7DBE);    // white
            player.lod_triangle(2000, 20 + i * 7, 3 + i * 5);
            player.end();
            for (uint32_t y = 0; y < height; ++y)
                for (uint32_t x = width - y + 1; x < width; ++x) missing += (half(player.rdram, color_address + (y * width + x) * 2) | 1) != 0xFFFF;
        }
        if (missing == 0) return true;
        std::fprintf(stderr, "triangles at the farthest depth: %d pixels are missing\n", missing);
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
    if (name != "undefined" && name != "regrown" && name != "evicted" && name != "lod" && name != "reused" && name != "grown" && name != "farthest") {
        std::fprintf(stderr, "usage: %s undefined|regrown|evicted|lod|reused|grown|farthest\n", argv[0]);
        return 2;
    }
    Player player;
    if (!start(player)) return skipped;

    bool passed = run(name, player);
    // The renderer must survive and still draw a texture that does exist.
    player.frame({0x003F});
    passed = expect("texture after the missing one", player.pixel(), 0x003F) && passed;
    finish(name, passed);
}
