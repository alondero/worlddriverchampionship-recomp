#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace plume {
struct RenderCommandList;
struct RenderDevice;
struct RenderFramebuffer;
}

// Saves a finished picture as a PNG file. The GPU copies it to memory with the
// commands of the picture itself, and the next picture, before which the
// presentation waited for those commands anyway, hands it to a thread of its own
// that packs and writes it. So nothing waits for an export.
namespace wdc::picture_export {
void open(const std::filesystem::path& folder); // main thread; made with the first picture

// 8 bits each of red, green and blue from rows of B8G8R8A8.
std::vector<uint8_t> encode_png(const uint8_t* pixels, uint32_t width, uint32_t height, uint32_t row_bytes);
// Writes it under a new name made of the time. The name, or nothing when it failed.
std::string save(const std::filesystem::path& folder, const std::vector<uint8_t>& png);

// Presentation thread.
class Exporter {
public:
    explicit Exporter(plume::RenderDevice* device);
    ~Exporter();                        // finishes what it has
    // Something of this size to draw the picture to, then the copy to memory.
    plume::RenderFramebuffer* begin(plume::RenderCommandList* commands, uint32_t width, uint32_t height);
    void finish(plume::RenderCommandList* commands);
    // Before the commands of each picture: hands over what the last one copied.
    void collect();
private:
    struct Parts;
    std::unique_ptr<Parts> parts_;
};
}
