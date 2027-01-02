#pragma once
#include "render3d_texture.h"
#include <atomic>
#include <memory>

// The texture packs of src/texture_packs.h for the native renderer: the same files,
// names and order that RT64 uses, found by the same hash of texture memory.
// Files are read when a texture is first needed, while a course loads.
//
// A pack can add what RT64 has no use for, beside a texture `name.png` or `name.dds`:
// `name_normal`, a normal map with +y up, and `name_surface`, with occlusion in red,
// roughness in green and metal in blue, both as in glTF and linear.
namespace wdc::render3d {
class Packs {
public:
    Packs();
    ~Packs();
    // Once a view. True if the packs changed: pictures have to be made again.
    bool refresh(bool wanted);
    Replacement find(const Loaded& texture); // for decode_material; any thread between two calls of refresh
    // Since the last call, for the log.
    struct Counts { uint32_t asked = 0, found = 0; };
    Counts take_counts() { return {asked_.exchange(0), found_.exchange(0)}; }
private:
    Replacement search(const Loaded& texture);
    std::atomic<uint32_t> asked_{0}, found_{0};
    struct Parts;
    std::unique_ptr<Parts> parts_;
};
}
