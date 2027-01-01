#include "picture_export.h"
#include "miniz.h"
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <stdexcept>

namespace wdc::picture_export {
std::vector<uint8_t> encode_png(const uint8_t* pixels, uint32_t width, uint32_t height, uint32_t row_bytes) {
    std::vector<uint8_t> rgb(size_t(width) * height * 3);
    uint8_t* to = rgb.data();
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x, to += 3) {
            const uint8_t* at = pixels + size_t(y) * row_bytes + size_t(x) * 4;
            to[0] = at[2];
            to[1] = at[1];
            to[2] = at[0];
        }
    size_t bytes = 0;
    void* png = tdefl_write_image_to_png_file_in_memory_ex(rgb.data(), int(width), int(height), 3, &bytes, 6, MZ_FALSE);
    if (!png) throw std::runtime_error("no memory for the PNG");
    std::vector<uint8_t> result(static_cast<uint8_t*>(png), static_cast<uint8_t*>(png) + bytes);
    mz_free(png);
    return result;
}

std::string save(const std::filesystem::path& folder, const std::vector<uint8_t>& png) {
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char stamp[32];
    std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H-%M-%S", &local);
    for (int number = 1; number < 1000; ++number) {
        const std::string name = std::string(stamp) + (number == 1 ? "" : " " + std::to_string(number)) + ".png";
        const auto path = folder / name;
        if (std::filesystem::exists(path, error)) continue;
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(png.data()), std::streamsize(png.size()));
        file.close();
        if (file) return name;
        std::filesystem::remove(path, error);
        return {};
    }
    return {};
}
}
