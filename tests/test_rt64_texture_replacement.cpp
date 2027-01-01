// Texture packs and anisotropic filtering, measured in pixels on a real device
// and without a ROM:
//
//   exact       a PNG named after a texture's hash is drawn instead of it
//   database    the same through the path that an rt64.json gives
//   corrupt     a PNG that cannot be read leaves the console's texture
//   palette     a PNG named after the hash of the texels alone follows every
//               palette, in its shade; one named after the exact hash wins
//   order       of two packs, the later one wins
//   anisotropy  a surface seen at a slant: one sample a pixel flickers between
//               the stripes of its texture, sixteen give their mean
//
// Exit code 77 (skipped) means no Vulkan device or window was available.
#include "rt64_player.h"

#include "common/rt64_tmem_hasher.h"

#include <cinttypes>
#include <cmath>
#include <filesystem>
#include <fstream>

#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "stb/stb_image_write.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

using namespace rt64_player;
namespace fs = std::filesystem;

namespace {
constexpr uint32_t palette_address = 0x280000, indices_address = 0x290000;
constexpr uint16_t magenta = 0xF83F;

// The whole picture is one 8x8 texture, each texel eight pixels wide.
void stretch(Player& player) {
    player.command(0xE4000000 | (width * 4) << 12 | height * 4, loaded_tile << 24);
    player.command(0, 0x00800080);
}
uint16_t at(Player& player, uint32_t x, uint32_t y) { return half(player.rdram, color_address + (y * width + x) * 2); }

void draw_plain(Player& player, uint16_t color) {
    player.begin();
    player.load(color);
    stretch(player);
    player.end();
}

// Colour index 3 of an 8-bit texture, with its palette loaded right before it.
void draw_indexed(Player& player, uint16_t color) {
    for (uint32_t i = 0; i < 256; ++i) half(player.rdram, palette_address + i * 2) = i == 3 ? color : 1;
    std::memset(&player.rdram[indices_address], 3, 64);
    player.begin();
    player.command(0xEF008000, 0x0F0A4000);           // palette of RGBA16 colors
    player.command(0xFD100000, palette_address);
    player.command(0xF5000100, 7 << 24);              // the upper half of TMEM
    player.command(0xF0000000, 7 << 24 | (255 * 4) << 12);
    player.command(0xFD480007, indices_address);
    player.command(0xF5480200, loaded_tile << 24);
    player.command(0xF4000000, loaded_tile << 24 | (7 * 4) << 12 | 7 * 4);
    player.command(0xF2000000, loaded_tile << 24 | (7 * 4) << 12 | 7 * 4);
    stretch(player);
    player.end();
}

// Triangle (64,0) (64,64) (0,64) whose texture runs 6.6 texels to the right a
// pixel and one down, over columns that alternate between white and black.
void draw_slanted(Player& player) {
    for (uint32_t i = 0; i < 64; ++i) half(player.rdram, texture_address + i * 2) = i & 1 ? 0xFFFF : 0x0001;
    player.begin();
    player.command(0xFD100007, texture_address);
    player.command(0xF5100400, 3 << 14 | 3 << 4);     // repeats every eight texels
    player.command(0xF4000000, (7 * 4) << 12 | 7 * 4);
    player.command(0xF2000000, (7 * 4) << 12 | 7 * 4);
    player.command(0xEF002000, 0x0F0A4000);           // one cycle, filtered, no perspective
    const int32_t across = 420, down = 64, minus_one = -0x10000;
    const auto pair = [](int32_t s, int32_t t) { return uint32_t(s) << 16 | (uint32_t(t) & 0xFFFF); };
    player.command(0x0A800000 | 64 * 4, 64 * 4 << 16);
    player.command(64 << 16, 0);
    player.command(64 << 16, uint32_t(minus_one));
    player.command(64 << 16, 0);
    player.command(pair(64 * across, 0), 0x7FFF0000);
    player.command(pair(across, 0), 0);
    player.command(0, 0);
    player.command(0, 0);
    player.command(pair(-across, down), 0);
    player.command(pair(0, down), 0);
    player.command(0, 0);
    player.command(0, 0);
    player.end();
}

struct Spread { double mean, deviation; };
Spread slanted_spread(Player& player) {
    double sum = 0, squares = 0;
    int count = 0;
    for (uint32_t y = 40; y < 60; ++y) {
        for (uint32_t x = 32; x < 60; ++x, ++count) {
            const double value = at(player, x, y) >> 11;
            sum += value;
            squares += value * value;
        }
    }
    return {sum / count, std::sqrt(std::max(squares / count - sum / count * sum / count, 0.0))};
}

// A 64x64 picture whose left and right halves have these greys, or one color.
void write_png(const fs::path& path, std::array<uint8_t, 3> left, std::array<uint8_t, 3> right) {
    std::vector<uint8_t> pixels;
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            const auto& color = x < 32 ? left : right;
            pixels.insert(pixels.end(), {color[0], color[1], color[2], 255});
        }
    fs::create_directories(path.parent_path());
    stbi_write_png(path.string().c_str(), 64, 64, 4, pixels.data(), 64 * 4);
}

std::string hex(uint64_t value) {
    char text[17];
    std::snprintf(text, sizeof text, "%016" PRIx64, value);
    return text;
}

// The exact hash of the only texture drawn so far, or the one of its texels.
uint64_t texture_hash(Player& player, bool texels) {
    auto& map = player.app->textureCache->textureMap;
    if (map.hashMap.size() != 1) return 0;
    const auto [hash, index] = *map.hashMap.begin();
    const RT64::Texture& texture = *map.textures[index];
    return texels ? RT64::TMEMHasher::hashIndices(texture.bytesTMEM.data(), texture.loadTile, uint16_t(texture.width), uint16_t(texture.height)) : hash;
}

// Replacements arrive from another thread, so draw until the picture is right.
template <typename Draw>
bool settles(const char* what, Player& player, uint32_t x, uint16_t wanted, Draw draw, int tolerance = 0) {
    uint16_t actual = 0;
    for (int i = 0; i < 300; ++i) {
        draw();
        actual = at(player, x, height / 2);
        bool same = true;
        for (const int shift : {11, 6, 1})
            same = same && std::abs(int(actual >> shift & 31) - int(wanted >> shift & 31)) <= tolerance;
        if (same) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    std::fprintf(stderr, "%s: pixel %04x, expected %04x\n", what, actual, wanted);
    return false;
}
bool stays(const char* what, Player& player, uint16_t wanted) {
    for (int i = 0; i < 20; ++i) {
        draw_plain(player, wanted);
        if (at(player, 16, 32) != wanted) {
            std::fprintf(stderr, "%s: pixel %04x, expected %04x\n", what, at(player, 16, 32), wanted);
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return true;
}

bool run(const std::string& name, Player& player, const fs::path& root) {
    auto& cache = *player.app->textureCache;
    constexpr uint16_t stock = 0x07C1;
    if (name == "anisotropy") {
        Spread spread[2];
        for (int i = 0; i < 2; ++i) {
            player.app->userConfig.anisotropy = i ? 16 : 1;
            draw_slanted(player);
            spread[i] = slanted_spread(player);
            if (std::getenv("WDC_TEST_ROWS"))
                for (uint32_t x = 0; x < width; ++x) std::printf("%d ", at(player, x, 50) >> 11);
            std::printf("%dx: mean %.2f, deviation %.2f of 31\n", i ? 16 : 1, spread[i].mean, spread[i].deviation);
        }
        // A rect is never slanted, so its texture keeps every texel.
        draw_plain(player, stock);
        return spread[0].deviation > 5 && spread[1].deviation * 4 < spread[0].deviation &&
            std::fabs(spread[1].mean - 15.5) < 2.5 && at(player, 32, 32) == stock;
    }
    if (name == "palette") {
        draw_indexed(player, 0xF801);
        const uint64_t texels = texture_hash(player, true), exact = texture_hash(player, false);
        write_png(root / "a" / (hex(texels) + ".png"), {64, 64, 64}, {192, 192, 192});
        write_png(root / "a" / "cars" / (hex(exact) + ".png"), {255, 0, 255}, {255, 0, 255});
        if (!cache.loadReplacementDirectory(root / "a")) return false;
        // Mid grey keeps the picture's shades; a darker blue scales them.
        return settles("exact palette", player, 16, magenta, [&] { draw_indexed(player, 0xF801); }) &&
            settles("grey palette, left", player, 16, 0x4211, [&] { draw_indexed(player, 0x8421); }, 1) &&
            settles("grey palette, right", player, 48, 0xC631, [&] { draw_indexed(player, 0x8421); }, 1) &&
            settles("blue palette, left", player, 16, 0x0009, [&] { draw_indexed(player, 0x0011); }, 1) &&
            settles("blue palette, right", player, 48, 0x0019, [&] { draw_indexed(player, 0x0011); }, 1);
    }
    draw_plain(player, stock);
    if (!expect("console texture", at(player, 16, 32), stock)) return false;
    const std::string hash = hex(texture_hash(player, false));
    const auto draw = [&] { draw_plain(player, stock); };
    if (name == "exact") {
        write_png(root / "a" / (hash + ".png"), {255, 0, 255}, {255, 0, 255});
        if (!cache.loadReplacementDirectory(root / "a")) return false;
        if (!settles("replaced texture", player, 16, magenta, draw)) return false;
        // Turning the packs off brings the console's texture back.
        cache.clearReplacementDirectories();
        return settles("after the pack", player, 16, stock, draw);
    }
    if (name == "database") {
        write_png(root / "a" / "road" / "asphalt.png", {255, 0, 255}, {255, 0, 255});
        std::ofstream(root / "a" / "rt64.json") << R"({"configuration":{"autoPath":"rt64","configurationVersion":2,"hashVersion":5},"textures":[{"path":"road/asphalt.png","hashes":{"rt64":")" << hash << R"("}}]})";
        if (!cache.loadReplacementDirectory(root / "a")) return false;
        return settles("replaced texture", player, 16, magenta, draw);
    }
    if (name == "corrupt") {
        fs::create_directories(root / "a");
        for (const std::string bytes : {std::string("\x89PNG\r\n\x1a\nnot a picture"), std::string("no"), std::string()}) {
            std::ofstream(root / "a" / (hash + ".png"), std::ios::binary | std::ios::trunc) << bytes;
            if (!cache.loadReplacementDirectory(root / "a") || !stays("corrupt replacement", player, stock)) return false;
        }
        return true;
    }
    write_png(root / "a" / (hash + ".png"), {255, 0, 0}, {255, 0, 0});
    write_png(root / "b" / (hash + ".png"), {0, 0, 255}, {0, 0, 255});
    return cache.loadReplacementDirectories({root / "a", root / "b"}) && settles("second pack", player, 16, 0x003F, draw) &&
        cache.loadReplacementDirectories({root / "b", root / "a"}) && settles("first pack", player, 16, 0xF801, draw);
}
}

int main(int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    bool known = false;
    for (const char* each : {"exact", "database", "corrupt", "palette", "order", "anisotropy"}) known = known || name == each;
    if (!known) {
        std::fprintf(stderr, "usage: %s exact|database|corrupt|palette|order|anisotropy\n", argv[0]);
        return 2;
    }
    Player player;
    if (!start(player)) return skipped;
    const auto root = fs::temp_directory_path() /
        ("wdc-replacement-" + name + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    const bool passed = run(name, player, root);
    std::error_code error;
    fs::remove_all(root, error);
    finish(name, passed);
}
