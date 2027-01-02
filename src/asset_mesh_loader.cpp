#include "asset_mesh_loader.h"
#include "pack_files.h"
#include "json/json.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <numbers>
#include <span>

// A copy of stb_image of its own that no other file can see: RT64 and the
// frontend may have theirs.
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "stb/stb_image.h"
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

namespace wdc::assets {
namespace {
namespace fs = std::filesystem;
using nlohmann::json;
static_assert(std::endian::native == std::endian::little, "glTF is little-endian");

struct Unusable { std::string why; };
[[noreturn]] void refuse(std::string why) { throw Unusable{std::move(why)}; }

using Vec3 = std::array<float, 3>;
Vec3 operator+(const Vec3& a, const Vec3& b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
Vec3 operator-(const Vec3& a, const Vec3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
Vec3 operator*(const Vec3& a, float by) { return {a[0] * by, a[1] * by, a[2] * by}; }
float dot(const Vec3& a, const Vec3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
Vec3 cross(const Vec3& a, const Vec3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
// Nothing if it has no direction.
std::optional<Vec3> unit(const Vec3& v) {
    const float most = std::max({std::fabs(v[0]), std::fabs(v[1]), std::fabs(v[2])});
    if (!(most > 0) || !std::isfinite(most)) return std::nullopt;
    const Vec3 scaled = v * (1 / most); // tiny triangles must not underflow
    if (!std::isfinite(scaled[0]) || !std::isfinite(scaled[1]) || !std::isfinite(scaled[2])) return std::nullopt;
    return scaled * (1 / std::sqrt(dot(scaled, scaled)));
}
Vec3 any_across(const Vec3& normal) {
    const Vec3 axis = std::fabs(normal[0]) < 0.8f ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
    return *unit(axis - normal * dot(axis, normal));
}
// From glTF's axes, y up and z forward, to the car's.
Vec3 to_car(const Vec3& v) { return {v[2], v[0], v[1]}; }

// What the JSON holds, read so that a wrong type is a sentence and not a crash.
const json* member(const json& object, const char* key) {
    if (!object.is_object()) return nullptr;
    const auto found = object.find(key);
    return found == object.end() ? nullptr : &*found;
}
constexpr uint64_t most_count = uint64_t(1) << 40; // sums and products of two stay in 64 bits with a small factor
uint64_t whole(const json& value, const char* what) {
    if (!value.is_number_integer() || (value.is_number_integer() && !value.is_number_unsigned() && value.get<int64_t>() < 0) || value.get<uint64_t>() > most_count)
        refuse(std::string("It has a wrong number for ") + what);
    return value.get<uint64_t>();
}
uint64_t whole_or(const json& object, const char* key, uint64_t otherwise) {
    const auto* value = member(object, key);
    return value ? whole(*value, key) : otherwise;
}
float real(const json& value, const char* what) {
    if (!value.is_number()) refuse(std::string("It has a wrong number for ") + what);
    const float result = float(value.get<double>());
    if (!std::isfinite(result)) refuse(std::string("It has a wrong number for ") + what);
    return result;
}
float real_or(const json& object, const char* key, float otherwise) {
    const auto* value = member(object, key);
    return value ? real(*value, key) : otherwise;
}
template <size_t Count> bool reals(const json& object, const char* key, float (&out)[Count]) {
    const auto* value = member(object, key);
    if (!value) return false;
    if (!value->is_array() || value->size() != Count) refuse(std::string("It has a wrong list for ") + key);
    for (size_t i = 0; i < Count; ++i) out[i] = real((*value)[i], key);
    return true;
}
std::string text_or(const json& object, const char* key, std::string otherwise) {
    const auto* value = member(object, key);
    return value && value->is_string() ? value->get<std::string>() : otherwise;
}
const json& item(const json& root, const char* list, uint64_t index) {
    const auto* all = member(root, list);
    if (!all || !all->is_array() || index >= all->size() || !(*all)[size_t(index)].is_object())
        refuse(std::string("It points to entry ") + std::to_string(index) + " of " + list + ", which it does not have");
    return (*all)[size_t(index)];
}
size_t list_size(const json& root, const char* list) {
    const auto* all = member(root, list);
    return all && all->is_array() ? all->size() : 0;
}
const json* extension(const json& object, const char* name) {
    const auto* all = member(object, "extensions");
    const auto* found = all ? member(*all, name) : nullptr;
    return found && found->is_object() ? found : nullptr;
}

std::vector<uint8_t> read_file(const fs::path& file, size_t most, const std::string& name) {
    std::error_code error;
    if (!fs::is_regular_file(fs::status(file, error)) || error) refuse("The file " + name + " is missing");
    const auto size = fs::file_size(file, error);
    if (error) refuse("The file " + name + " cannot be read");
    if (size > most) refuse("The file " + name + " is too large");
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    std::ifstream in(file, std::ios::binary);
    if (!in || (size != 0 && !in.read(reinterpret_cast<char*>(bytes.data()), std::streamsize(size)))) refuse("The file " + name + " cannot be read");
    return bytes;
}
std::vector<uint8_t> decode_base64(std::string_view text) {
    while (text.ends_with('=')) text.remove_suffix(1);
    if (text.size() % 4 == 1) refuse("It has damaged data inside");
    std::vector<uint8_t> out;
    out.reserve(text.size() / 4 * 3 + 2);
    uint32_t bits = 0;
    int held = 0;
    for (const char c : text) {
        const int value = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 :
            c == '+' ? 62 : c == '/' ? 63 : -1;
        if (value < 0) refuse("It has damaged data inside");
        bits = bits << 6 | uint32_t(value);
        held += 6;
        if (held >= 8) {
            held -= 8;
            out.push_back(uint8_t(bits >> held));
            bits &= (1u << held) - 1;
        }
    }
    return out;
}
std::string decode_percent(const std::string& text) {
    std::string out;
    const auto digit = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
    for (size_t i = 0; i < text.size(); ++i) {
        const bool coded = text[i] == '%' && i + 2 < text.size() && digit(text[i + 1]) >= 0 && digit(text[i + 2]) >= 0;
        out += coded ? char(digit(text[i + 1]) * 16 + digit(text[i + 2])) : text[i];
        if (coded) i += 2;
    }
    return out;
}

Image decode_image(std::span<const uint8_t> bytes, bool srgb, const std::string& name, const Limits& limits, size_t& room) {
    int width = 0, height = 0, channels = 0;
    if (bytes.size() > size_t(std::numeric_limits<int>::max()) || !stbi_info_from_memory(bytes.data(), int(bytes.size()), &width, &height, &channels))
        refuse("The picture " + name + " is not a PNG or JPEG");
    if (width <= 0 || height <= 0 || size_t(width) > limits.image_side || size_t(height) > limits.image_side)
        refuse("The picture " + name + " is larger than " + std::to_string(limits.image_side) + " pixels");
    const size_t size = size_t(width) * size_t(height) * 4;
    if (size > room) refuse("Its pictures need too much memory");
    room -= size;
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(stbi_load_from_memory(bytes.data(), int(bytes.size()), &width, &height, &channels, 4), stbi_image_free);
    if (!pixels || size_t(width) * size_t(height) * 4 != size) refuse("The picture " + name + " is damaged");
    return {uint32_t(width), uint32_t(height), srgb, {pixels.get(), pixels.get() + size}};
}

constexpr std::array supported_extensions{"KHR_mesh_quantization", "KHR_texture_transform", "KHR_materials_clearcoat",
    "KHR_materials_emissive_strength", "KHR_materials_transmission"};

// What a material's maps say about texture coordinates. A vertex has one pair,
// so the maps of a material have to agree.
struct Mapping {
    uint64_t set = 0;
    float offset[2] = {0, 0}, rotation = 0, scale[2] = {1, 1};
    bool operator==(const Mapping& other) const {
        return set == other.set && std::ranges::equal(offset, other.offset) && rotation == other.rotation && std::ranges::equal(scale, other.scale);
    }
};

class Loader {
public:
    Loader(const fs::path& path, const Limits& use) : file(path), limits(use), room(use.file_bytes), picture_room(use.image_bytes) {}

    Model load() {
        open();
        check_extensions();
        read_scene();
        finish_bounds();
        return std::move(model);
    }

private:
    fs::path file;
    const Limits& limits;
    size_t room;                            // bytes of files that may still be read
    size_t picture_room;
    json root;
    std::vector<uint8_t> whole_file;
    std::span<const uint8_t> glb_data;      // the binary part of a .glb
    bool is_glb = false;
    std::map<uint64_t, std::vector<uint8_t>> loaded_buffers;
    std::map<std::pair<uint64_t, bool>, int> loaded_images;
    std::map<uint64_t, int> loaded_materials;
    std::vector<Mapping> mappings;          // beside model.materials
    std::map<std::pair<uint64_t, bool>, std::vector<Primitive>> loaded_meshes; // by mesh, and whether mirrored
    size_t drawn_vertices = 0;
    Model model;

    void note(const std::string& text) {
        if (std::ranges::find(model.notes, text) == model.notes.end() && model.notes.size() < 32) model.notes.push_back(text);
    }

    // The file and what it names.
    void open() {
        whole_file = read_file(file, room, pack_files::utf8(file.filename()));
        room -= whole_file.size();
        std::span<const uint8_t> text = whole_file;
        if (text.size() >= 4 && !std::memcmp(text.data(), "glTF", 4)) {
            is_glb = true;
            text = split_glb();
        }
        root = json::parse(text.begin(), text.end(), nullptr, false);
        if (!root.is_object()) refuse(is_glb ? "It is a damaged .glb file" : "It is not a glTF file");
        const auto* asset = member(root, "asset");
        const auto version = asset ? text_or(*asset, "version", "") : "";
        if (!version.starts_with("2.")) refuse("It is not a glTF 2.0 file");
    }
    uint32_t word(size_t at) const {
        uint32_t value;
        std::memcpy(&value, whole_file.data() + at, 4);
        return value;
    }
    std::span<const uint8_t> split_glb() {
        constexpr uint32_t json_kind = 0x4E4F534A, data_kind = 0x004E4942;
        constexpr size_t header = 12, chunk_header = 8;
        if (whole_file.size() < header + chunk_header) refuse("It is a damaged .glb file");
        if (word(4) != 2) refuse("It is not a glTF 2.0 file");
        const size_t length = word(8);
        if (length > whole_file.size() || length < header + chunk_header) refuse("It is a damaged .glb file: a part is missing");
        std::span<const uint8_t> text;
        for (size_t at = header, number = 0; length - at >= chunk_header; ++number) {
            const size_t size = word(at), kind = word(at + 4);
            at += chunk_header;
            if (size > length - at) refuse("It is a damaged .glb file: a part is missing");
            const auto chunk = std::span(whole_file).subspan(at, size);
            if (number == 0 && kind != json_kind) refuse("It is a damaged .glb file");
            if (number == 0) text = chunk;
            if (number == 1 && kind == data_kind) glb_data = chunk;
            at += std::min((size + 3) & ~size_t(3), length - at);
        }
        return text;
    }
    void check_extensions() {
        const auto* required = member(root, "extensionsRequired");
        if (!required) return;
        if (!required->is_array()) refuse("It has a wrong list for extensionsRequired");
        for (const auto& entry : *required) {
            const auto name = entry.is_string() ? entry.get<std::string>() : std::string("?");
            if (name == "KHR_draco_mesh_compression") refuse("It uses Draco compression. Export it again without compression");
            if (name == "EXT_meshopt_compression" || name == "KHR_meshopt_compression") refuse("It uses meshopt compression. Export it again without compression");
            if (name == "KHR_texture_basisu" || name == "EXT_texture_webp" || name == "EXT_texture_avif" || name == "MSFT_texture_dds")
                refuse("Its pictures have to be PNG or JPEG");
            if (std::ranges::find(supported_extensions, name) == supported_extensions.end()) refuse("It needs " + name + ", which the game does not have");
        }
    }
    // The bytes that a "uri" stands for: inside the text, or a file beside this one.
    std::vector<uint8_t> fetch(const std::string& uri) {
        if (uri.starts_with("data:")) {
            const auto comma = uri.find(',');
            if (comma == std::string::npos || !std::string_view(uri).substr(0, comma).ends_with(";base64")) refuse("It has damaged data inside");
            return decode_base64(std::string_view(uri).substr(comma + 1)); // not more than the file, which was counted
        }
        const auto name = decode_percent(uri);
        if (name.empty() || !pack_files::stays_inside(name)) refuse("It names a file outside its folder");
        // A link could lead out of the folder as well.
        auto path = file.parent_path();
        std::string slashes = name;
        std::ranges::replace(slashes, '\\', '/');
        for (const auto& step : pack_files::from_utf8(slashes)) {
            path /= step;
            std::error_code error;
            if (fs::is_symlink(fs::symlink_status(path, error))) refuse("The file " + name + " is a link");
        }
        if (!pack_files::really_inside(file.parent_path(), path)) refuse("It names a file outside its folder");
        auto bytes = read_file(path, room, name);
        room -= bytes.size();
        return bytes;
    }

    // Buffers, views and accessors.
    std::span<const uint8_t> buffer(uint64_t index) {
        const auto& entry = item(root, "buffers", index);
        const auto* length_value = member(entry, "byteLength");
        if (!length_value) refuse("It has a buffer without a size");
        const uint64_t length = whole(*length_value, "byteLength");
        std::span<const uint8_t> bytes;
        if (const auto* uri = member(entry, "uri")) {
            if (!uri->is_string()) refuse("It has a wrong file name");
            auto at = loaded_buffers.find(index);
            if (at == loaded_buffers.end()) at = loaded_buffers.emplace(index, fetch(uri->get<std::string>())).first;
            bytes = at->second;
        } else if (is_glb && index == 0) {
            bytes = glb_data;
        } else {
            refuse("It has a buffer without data. Export it again without compression");
        }
        if (length > bytes.size()) refuse("It is cut off: its data is shorter than it says");
        return bytes.first(size_t(length));
    }
    std::span<const uint8_t> view(uint64_t index, size_t* stride = nullptr) {
        const auto& entry = item(root, "bufferViews", index);
        const auto* in = member(entry, "buffer");
        const auto* length_value = member(entry, "byteLength");
        if (!in || !length_value) refuse("It has a damaged buffer view");
        const auto bytes = buffer(whole(*in, "buffer"));
        const uint64_t offset = whole_or(entry, "byteOffset", 0), length = whole(*length_value, "byteLength");
        if (offset > bytes.size() || length > bytes.size() - offset) refuse("It points past the end of its data");
        if (stride) {
            *stride = size_t(whole_or(entry, "byteStride", 0));
            if (*stride > 252) refuse("It has a wrong number for byteStride");
        }
        return bytes.subspan(size_t(offset), size_t(length));
    }

    enum Component : uint32_t { Byte = 5120, UnsignedByte, Short, UnsignedShort, UnsignedInt = 5125, Float };
    static size_t component_bytes(uint64_t type) {
        switch (type) {
        case Byte: case UnsignedByte: return 1;
        case Short: case UnsignedShort: return 2;
        case UnsignedInt: case Float: return 4;
        default: refuse("It has numbers of an unknown type");
        }
    }
    struct Accessor {
        const uint8_t* data = nullptr;      // null for zeros
        size_t stride = 0, count = 0;
        int width = 0;                      // numbers in an element
        uint32_t type = 0;
        bool normalized = false;
        const uint8_t* places = nullptr;    // of the elements that differ
        const uint8_t* values = nullptr;
        size_t changes = 0;
        uint32_t place_type = 0;

        static uint32_t index_at(const uint8_t* from, uint32_t type, size_t i) {
            if (type == UnsignedByte) return from[i];
            if (type == UnsignedShort) {
                uint16_t value;
                std::memcpy(&value, from + i * 2, 2);
                return value;
            }
            uint32_t value;
            std::memcpy(&value, from + i * 4, 4);
            return value;
        }
        const uint8_t* element(size_t i) const {
            if (changes) { // in rising order, which was checked
                size_t low = 0, high = changes;
                while (low < high) {
                    const size_t middle = (low + high) / 2;
                    if (index_at(places, place_type, middle) < i) low = middle + 1;
                    else high = middle;
                }
                if (low < changes && index_at(places, place_type, low) == i) return values + low * size_t(width) * component_bytes(type);
            }
            return data ? data + i * stride : nullptr;
        }
        uint32_t index(size_t i) const {
            const uint8_t* at = element(i);
            return at ? index_at(at, type, 0) : 0;
        }
        void read(size_t i, float* out) const {
            const uint8_t* at = element(i);
            for (int part = 0; part < width; ++part) {
                float value = 0;
                const auto get = [&]<typename T>(T, float one) {
                    T raw;
                    std::memcpy(&raw, at + size_t(part) * sizeof(T), sizeof(T));
                    value = normalized && one > 0 ? std::max(float(raw) / one, -1.0f) : float(raw);
                };
                if (at) switch (type) {
                case Byte: get(int8_t{}, 127); break;
                case UnsignedByte: get(uint8_t{}, 255); break;
                case Short: get(int16_t{}, 32767); break;
                case UnsignedShort: get(uint16_t{}, 65535); break;
                case UnsignedInt: get(uint32_t{}, 0); break;
                default: get(float{}, 0); break;
                }
                out[part] = value;
            }
        }
    };
    Accessor accessor(uint64_t index, size_t most, const char* what) {
        const auto& entry = item(root, "accessors", index);
        const auto* type = member(entry, "componentType");
        const auto* count = member(entry, "count");
        if (!type || !count) refuse("It has a damaged accessor");
        Accessor result;
        const auto shape = text_or(entry, "type", "");
        result.width = shape == "SCALAR" ? 1 : shape == "VEC2" ? 2 : shape == "VEC3" ? 3 : shape == "VEC4" ? 4 : 0;
        if (!result.width) refuse("It has a damaged accessor");
        const uint64_t elements = whole(*count, "count");
        if (elements > most) refuse(std::string("It has too many ") + what);
        result.count = size_t(elements);
        const uint64_t type_number = whole(*type, "componentType");
        const size_t size = component_bytes(type_number) * size_t(result.width);
        result.type = uint32_t(type_number);
        const auto* normalized = member(entry, "normalized");
        result.normalized = normalized && normalized->is_boolean() && normalized->get<bool>();
        if (const auto* from = member(entry, "bufferView")) {
            size_t stride = 0;
            const auto bytes = view(whole(*from, "bufferView"), &stride);
            if (stride == 0) stride = size;
            const uint64_t offset = whole_or(entry, "byteOffset", 0);
            if (stride < size) refuse("It has a wrong number for byteStride");
            if (result.count != 0 && (offset > bytes.size() || bytes.size() - offset < size || (bytes.size() - offset - size) / stride < result.count - 1))
                refuse("It points past the end of its data");
            result.data = bytes.data() + (result.count ? size_t(offset) : 0);
            result.stride = stride;
        }
        if (const auto* sparse = member(entry, "sparse")) read_sparse(*sparse, result, size);
        return result;
    }
    void read_sparse(const json& sparse, Accessor& result, size_t size) {
        const auto* indices = member(sparse, "indices");
        const auto* values = member(sparse, "values");
        const auto* places = indices ? member(*indices, "bufferView") : nullptr;
        const auto* type = indices ? member(*indices, "componentType") : nullptr;
        const auto* from = values ? member(*values, "bufferView") : nullptr;
        if (!places || !type || !from) refuse("It has a damaged accessor");
        const uint64_t changes = whole_or(sparse, "count", 0), place_type = whole(*type, "componentType");
        if (changes > result.count || (place_type != UnsignedByte && place_type != UnsignedShort && place_type != UnsignedInt)) refuse("It has a damaged accessor");
        const auto part = [&](const json& of, const json& number, uint64_t bytes) {
            const auto all = view(whole(number, "bufferView"));
            const uint64_t offset = whole_or(of, "byteOffset", 0);
            if (offset > all.size() || bytes > all.size() - offset) refuse("It points past the end of its data");
            return all.data() + offset;
        };
        result.place_type = uint32_t(place_type);
        result.places = part(*indices, *places, changes * component_bytes(place_type));
        result.values = part(*values, *from, changes * size);
        result.changes = size_t(changes);
        for (size_t i = 0; i < result.changes; ++i) {
            const uint32_t at = Accessor::index_at(result.places, result.place_type, i);
            if (at >= result.count || (i && at <= Accessor::index_at(result.places, result.place_type, i - 1))) refuse("It has a damaged accessor");
        }
    }

    // Materials and pictures. Only what the scene uses is read.
    int image(uint64_t source, bool srgb) {
        const auto [at, added] = loaded_images.try_emplace({source, srgb}, int(model.images.size()));
        if (!added) return at->second;
        if (model.images.size() >= limits.images) refuse("It has too many pictures");
        const auto& entry = item(root, "images", source);
        std::string name = text_or(entry, "name", "");
        std::vector<uint8_t> own;
        std::span<const uint8_t> bytes;
        if (const auto* uri = member(entry, "uri"); uri && uri->is_string()) {
            const auto text = uri->get<std::string>();
            if (!text.starts_with("data:")) name = decode_percent(text);
            own = fetch(text);
            bytes = own;
        } else if (const auto* from = member(entry, "bufferView")) {
            bytes = view(whole(*from, "bufferView"));
        } else {
            refuse("It has a picture without data");
        }
        if (name.empty()) name = std::to_string(source);
        model.images.push_back(decode_image(bytes, srgb, name, limits, picture_room));
        return at->second;
    }
    // A material's use of a texture. The first map that is read sets the mapping.
    int map(const json& owner, const char* key, bool srgb, std::optional<Mapping>& mapping, const std::string& material) {
        const auto* use = member(owner, key);
        if (!use) return -1;
        const auto* index = member(*use, "index");
        if (!index) refuse("Its material " + material + " has a texture without a number");
        Mapping wanted{.set = whole_or(*use, "texCoord", 0)};
        if (const auto* transform = extension(*use, "KHR_texture_transform")) {
            reals(*transform, "offset", wanted.offset);
            reals(*transform, "scale", wanted.scale);
            wanted.rotation = real_or(*transform, "rotation", 0);
            wanted.set = whole_or(*transform, "texCoord", wanted.set);
        }
        const auto& texture = item(root, "textures", whole(*index, "texture"));
        const auto* source = member(texture, "source");
        if (!source) refuse("The pictures of its material " + material + " have to be PNG or JPEG");
        if (mapping && !(*mapping == wanted)) {
            note("Material " + material + ": " + key + " is left out, because it does not use the texture coordinates of the other maps");
            return -1;
        }
        mapping = wanted;
        return image(whole(*source, "source"), srgb);
    }
    int material(uint64_t index) {
        if (const auto known = loaded_materials.find(index); known != loaded_materials.end()) return known->second;
        const auto& entry = item(root, "materials", index);
        Material made;
        made.name = text_or(entry, "name", "");
        const std::string shown = made.name.empty() ? std::to_string(index) : made.name;
        std::optional<Mapping> mapping;
        static const json none = json::object();
        const auto* found = member(entry, "pbrMetallicRoughness");
        const json& surface = found ? *found : none;
        reals(surface, "baseColorFactor", made.base_color);
        made.metallic = std::clamp(real_or(surface, "metallicFactor", 1), 0.0f, 1.0f);
        made.roughness = std::clamp(real_or(surface, "roughnessFactor", 1), 0.0f, 1.0f);
        made.base_color_map = map(surface, "baseColorTexture", true, mapping, shown);
        made.normal_map = map(entry, "normalTexture", false, mapping, shown);
        made.metallic_roughness_map = map(surface, "metallicRoughnessTexture", false, mapping, shown);
        made.emissive_map = map(entry, "emissiveTexture", true, mapping, shown);
        made.occlusion_map = map(entry, "occlusionTexture", false, mapping, shown);
        if (const auto* normal = member(entry, "normalTexture")) made.normal_scale = real_or(*normal, "scale", 1);
        if (const auto* occlusion = member(entry, "occlusionTexture")) made.occlusion_strength = std::clamp(real_or(*occlusion, "strength", 1), 0.0f, 1.0f);
        reals(entry, "emissiveFactor", made.emissive);
        if (const auto* strength = extension(entry, "KHR_materials_emissive_strength")) {
            const float by = std::max(real_or(*strength, "emissiveStrength", 1), 0.0f);
            for (float& channel : made.emissive) channel = std::min(channel * by, 65504.0f);
        }
        if (const auto* coat = extension(entry, "KHR_materials_clearcoat")) {
            made.clearcoat = std::clamp(real_or(*coat, "clearcoatFactor", 0), 0.0f, 1.0f);
            made.clearcoat_roughness = std::clamp(real_or(*coat, "clearcoatRoughnessFactor", 0), 0.0f, 1.0f);
            for (const char* key : {"clearcoatTexture", "clearcoatRoughnessTexture", "clearcoatNormalTexture"})
                if (member(*coat, key)) note("Material " + shown + ": " + key + " is left out");
        }
        if (const auto* through = extension(entry, "KHR_materials_transmission")) {
            made.transmission = std::clamp(real_or(*through, "transmissionFactor", 0), 0.0f, 1.0f);
            if (member(*through, "transmissionTexture")) note("Material " + shown + ": transmissionTexture is left out");
        }
        if (const auto* others = member(entry, "extensions"); others && others->is_object())
            for (const auto& [name, value] : others->items())
                if (std::ranges::find(supported_extensions, name) == supported_extensions.end()) note("Material " + shown + ": " + name + " is left out");
        const auto mode = text_or(entry, "alphaMode", "OPAQUE");
        made.alpha = mode == "MASK" ? Material::Alpha::Mask : mode == "BLEND" ? Material::Alpha::Blend : Material::Alpha::Opaque;
        made.alpha_cutoff = real_or(entry, "alphaCutoff", 0.5f);
        const auto* both = member(entry, "doubleSided");
        made.double_sided = both && both->is_boolean() && both->get<bool>();
        const int number = int(model.materials.size());
        model.materials.push_back(std::move(made));
        mappings.push_back(mapping.value_or(Mapping{}));
        loaded_materials[index] = number;
        return number;
    }

    // Meshes.
    void check_type(const Accessor& values, int least, int most, const char* name) {
        if (values.width < least || values.width > most || values.type == UnsignedInt) refuse(std::string("Its ") + name + " values have a wrong type");
    }
    std::vector<uint32_t> triangles(const json& primitive, size_t points) {
        std::optional<Accessor> list;
        if (const auto* indices = member(primitive, "indices")) {
            list = accessor(whole(*indices, "indices"), limits.indices, "triangles");
            if (list->width != 1 || (list->type != UnsignedByte && list->type != UnsignedShort && list->type != UnsignedInt)) refuse("Its indices have a wrong type");
        }
        const size_t count = list ? list->count : points;
        const auto at = [&](size_t i) {
            const uint32_t index = list ? list->index(i) : uint32_t(i);
            if (index >= points) refuse("It has a triangle with a corner that it does not have");
            return index;
        };
        const uint64_t mode = whole_or(primitive, "mode", 4);
        std::vector<uint32_t> result;
        const auto make_room = [&](size_t corners) {
            if (corners > limits.indices - std::min(limits.indices, model.indices.size())) refuse("It has too many triangles");
            result.reserve(corners);
        };
        if (mode == 4) {
            make_room(count);
            for (size_t i = 0; i + 2 < count; i += 3) for (size_t corner = 0; corner < 3; ++corner) result.push_back(at(i + corner));
        } else if (mode == 5 || mode == 6) {
            if (count < 3) return result;
            make_room((count - 2) * 3);
            for (size_t i = 0; i + 2 < count; ++i) {
                const bool fan = mode == 6, odd = !fan && i % 2;
                result.insert(result.end(), {at(fan ? 0 : i), at(odd ? i + 2 : i + 1), at(odd ? i + 1 : i + 2)});
            }
        } else {
            note("Its points and lines are left out");
        }
        return result;
    }
    Primitive primitive(const json& entry, bool mirrored) {
        if (extension(entry, "KHR_draco_mesh_compression") && !has_plain_data(entry)) refuse("It uses Draco compression. Export it again without compression");
        const auto* attributes = member(entry, "attributes");
        const auto* where = attributes ? member(*attributes, "POSITION") : nullptr;
        if (!where) return {};
        const auto positions = accessor(whole(*where, "POSITION"), limits.vertices, "vertices");
        check_type(positions, 3, 3, "POSITION");
        const auto optional = [&](const std::string& name, int least, int most) -> std::optional<Accessor> {
            const auto* number = member(*attributes, name.c_str());
            if (!number) return std::nullopt;
            auto values = accessor(whole(*number, name.c_str()), limits.vertices, "vertices");
            check_type(values, least, most, name.c_str());
            if (values.count < positions.count) refuse("Its " + name + " values are fewer than its vertices");
            return values;
        };
        auto corners = triangles(entry, positions.count);
        if (corners.empty()) return {};
        Primitive made;
        if (const auto* number = member(entry, "material")) made.material = material(whole(*number, "material"));
        const Mapping mapping = made.material >= 0 ? mappings[size_t(made.material)] : Mapping{};
        const auto normals = optional("NORMAL", 3, 3), colors = optional("COLOR_0", 3, 4);
        const auto places = optional("TEXCOORD_" + std::to_string(mapping.set), 2, 2);
        auto tangents = optional("TANGENT", 4, 4);
        if (!normals) tangents.reset();     // the norm says so
        if (made.material >= 0 && !places && model.materials[size_t(made.material)].base_color_map >= 0)
            note("A mesh with a textured material has no texture coordinates");

        // Only the vertices that the triangles use, so that parts of one large
        // list do not each take all of it. Flat shading has none that are shared.
        std::vector<uint32_t> used;
        if (normals) {
            used = corners;
            std::ranges::sort(used);
            used.erase(std::unique(used.begin(), used.end()), used.end());
            for (auto& corner : corners) corner = uint32_t(std::ranges::lower_bound(used, corner) - used.begin());
        } else {
            used = corners;
            for (size_t i = 0; i < corners.size(); ++i) corners[i] = uint32_t(i);
        }
        if (used.size() > limits.vertices - std::min(limits.vertices, model.vertices.size())) refuse("It has too many vertices");
        std::vector<Vertex> vertices(used.size());
        const float turn_sine = std::sin(mapping.rotation), turn_cosine = std::cos(mapping.rotation);
        for (size_t i = 0; i < used.size(); ++i) {
            Vertex& v = vertices[i];
            float raw[4] = {0, 0, 0, 1};
            positions.read(used[i], raw);
            for (int axis = 0; axis < 3; ++axis) if (!std::isfinite(raw[axis]) || std::fabs(raw[axis]) > 1e6f) refuse("It has a vertex that is nowhere");
            store(to_car({raw[0], raw[1], raw[2]}), v.position);
            store({0, 0, 1}, v.normal);
            if (normals) {
                normals->read(used[i], raw);
                if (const auto normal = unit(to_car({raw[0], raw[1], raw[2]}))) store(*normal, v.normal);
            }
            v.tangent[3] = 0;               // none yet
            if (tangents) {
                tangents->read(used[i], raw);
                if (const auto tangent = unit(to_car({raw[0], raw[1], raw[2]}))) {
                    store(*tangent, v.tangent);
                    v.tangent[3] = (raw[3] < 0) != mirrored ? -1.0f : 1.0f;
                }
            }
            v.uv[0] = v.uv[1] = 0;
            if (places) {
                places->read(used[i], raw);
                const float s = raw[0] * mapping.scale[0], t = raw[1] * mapping.scale[1];
                v.uv[0] = turn_cosine * s + turn_sine * t + mapping.offset[0];
                v.uv[1] = -turn_sine * s + turn_cosine * t + mapping.offset[1];
                if (!std::isfinite(v.uv[0]) || !std::isfinite(v.uv[1])) v.uv[0] = v.uv[1] = 0;
            }
            std::ranges::fill(v.color, 1.0f);
            if (colors) {
                colors->read(used[i], v.color);
                for (float& channel : v.color) channel = std::isfinite(channel) ? std::clamp(channel, 0.0f, 1.0f) : 1.0f;
            }
        }
        if (!normals) make_flat_normals(vertices, corners);
        if (!tangents || std::ranges::any_of(vertices, [](const Vertex& v) { return v.tangent[3] == 0; })) make_tangents(vertices, corners, mirrored, limits.vertices - model.vertices.size());
        if (mirrored) for (size_t i = 0; i + 2 < corners.size(); i += 3) std::swap(corners[i + 1], corners[i + 2]);

        if (corners.size() > limits.indices - std::min(limits.indices, model.indices.size())) refuse("It has too many triangles");
        const auto base = uint32_t(model.vertices.size());
        made.first_index = uint32_t(model.indices.size());
        made.index_count = uint32_t(corners.size());
        model.vertices.insert(model.vertices.end(), vertices.begin(), vertices.end());
        model.indices.reserve(model.indices.size() + corners.size());
        for (const uint32_t corner : corners) model.indices.push_back(base + corner);
        return made;
    }
    bool has_plain_data(const json& entry) {
        const auto* attributes = member(entry, "attributes");
        const auto* where = attributes ? member(*attributes, "POSITION") : nullptr;
        return where && member(item(root, "accessors", whole(*where, "POSITION")), "bufferView");
    }
    static void store(const Vec3& from, float* to) { std::ranges::copy(from, to); }
    static Vec3 position(const Vertex& v) { return {v.position[0], v.position[1], v.position[2]}; }
    static void make_flat_normals(std::vector<Vertex>& vertices, const std::vector<uint32_t>& corners) {
        for (size_t i = 0; i + 2 < corners.size(); i += 3) {
            const Vec3 a = position(vertices[corners[i]]);
            const auto normal = unit(cross(position(vertices[corners[i + 1]]) - a, position(vertices[corners[i + 2]]) - a));
            if (normal) for (size_t corner = 0; corner < 3; ++corner) store(*normal, vertices[corners[i + corner]].normal);
        }
    }
    // Like MikkTSpace, which the makers of normal maps use: each triangle gives its
    // direction to its corners by its angle there, and a vertex between two
    // triangles whose pictures are mirrored becomes two. The bitangent points up
    // in the picture. Refuses more than `most` vertices.
    static void make_tangents(std::vector<Vertex>& vertices, std::vector<uint32_t>& corners, bool mirrored, size_t most) {
        struct Sum { Vec3 along{}; bool any = false; };
        std::vector<std::array<Sum, 2>> sums(vertices.size());
        std::vector<int8_t> sides(corners.size() / 3, -1); // of each triangle, -1 without a direction
        for (size_t i = 0; i < sides.size(); ++i) {
            const Vertex* v[3];
            for (size_t corner = 0; corner < 3; ++corner) v[corner] = &vertices[corners[i * 3 + corner]];
            const Vec3 e1 = position(*v[1]) - position(*v[0]), e2 = position(*v[2]) - position(*v[0]);
            const float s1 = v[1]->uv[0] - v[0]->uv[0], t1 = v[0]->uv[1] - v[1]->uv[1], s2 = v[2]->uv[0] - v[0]->uv[0], t2 = v[0]->uv[1] - v[2]->uv[1];
            const float area = s1 * t2 - s2 * t1;
            const auto along = unit((e1 * t2 - e2 * t1) * (area < 0 ? -1.0f : 1.0f));
            if (!(std::fabs(area) > 0) || !along) continue;
            sides[i] = area < 0;
            for (size_t corner = 0; corner < 3; ++corner) {
                const Vec3 normal{v[corner]->normal[0], v[corner]->normal[1], v[corner]->normal[2]};
                const auto flat = unit(*along - normal * dot(*along, normal));
                const auto to = [&](size_t other) { return unit(position(*v[(corner + other) % 3]) - position(*v[corner])); };
                const auto one = to(1), two = to(2);
                if (!flat || !one || !two) continue;
                Sum& sum = sums[corners[i * 3 + corner]][size_t(sides[i])];
                sum.along = sum.along + *flat * std::acos(std::clamp(dot(*one, *two), -1.0f, 1.0f));
                sum.any = true;
            }
        }
        const auto set = [&](Vertex& v, const Sum& sum, bool other_side) {
            const Vec3 normal{v.normal[0], v.normal[1], v.normal[2]};
            const auto along = sum.any ? unit(sum.along) : std::nullopt;
            const auto flat = along ? unit(*along - normal * dot(*along, normal)) : std::nullopt;
            store(flat ? *flat : any_across(normal), v.tangent);
            v.tangent[3] = other_side != mirrored ? -1.0f : 1.0f;
        };
        const size_t count = vertices.size();
        std::vector<uint32_t> twin(count, 0); // for the mirrored side, 0 for none
        for (size_t i = 0; i < count; ++i) {
            if (vertices[i].tangent[3] != 0) { // the file had one
                sums[i] = {};
                continue;
            }
            const bool left = sums[i][0].any, right = sums[i][1].any;
            if (left && right) {
                if (vertices.size() >= most) refuse("It has too many vertices");
                twin[i] = uint32_t(vertices.size());
                vertices.push_back(vertices[i]);
                set(vertices.back(), sums[i][1], true);
            }
            set(vertices[i], sums[i][left || !right ? 0 : 1], !left && right);
        }
        for (size_t i = 0; i < sides.size(); ++i)
            if (sides[i] == 1) for (size_t corner = 0; corner < 3; ++corner)
                if (const uint32_t other = twin[corners[i * 3 + corner]]) corners[i * 3 + corner] = other;
    }
    const std::vector<Primitive>& mesh(uint64_t index, bool mirrored) {
        const auto [at, added] = loaded_meshes.try_emplace({index, mirrored});
        if (!added) return at->second;
        const auto* parts = member(item(root, "meshes", index), "primitives");
        if (!parts || !parts->is_array()) refuse("It has a damaged mesh");
        for (const auto& part : *parts) {
            if (!part.is_object()) refuse("It has a damaged mesh");
            if (const auto made = primitive(part, mirrored); made.index_count) at->second.push_back(made);
        }
        return at->second;
    }

    // The scene.
    using Matrix = std::array<float, 16>; // row vectors, which is how glTF lays out its column vectors
    static Matrix multiply(const Matrix& a, const Matrix& b) {
        Matrix out{};
        for (size_t row = 0; row < 4; ++row) for (size_t column = 0; column < 4; ++column) for (size_t k = 0; k < 4; ++k)
            out[row * 4 + column] += a[row * 4 + k] * b[k * 4 + column];
        return out;
    }
    static Matrix local_matrix(const json& node) {
        float m[16];
        Matrix gltf{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        if (reals(node, "matrix", m)) {
            std::ranges::copy(m, gltf.begin());
        } else {
            float move[3] = {0, 0, 0}, turn[4] = {0, 0, 0, 1}, size[3] = {1, 1, 1};
            reals(node, "translation", move);
            reals(node, "rotation", turn);
            reals(node, "scale", size);
            float length = std::hypot(std::hypot(turn[0], turn[1]), std::hypot(turn[2], turn[3]));
            if (!(length > 1e-6f) || !std::isfinite(length)) refuse("It has a wrong list for rotation");
            const float x = turn[0] / length, y = turn[1] / length, z = turn[2] / length, w = turn[3] / length;
            const float axes[3][3] = {
                {1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w)},
                {2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w)},
                {2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)},
            };
            for (size_t row = 0; row < 3; ++row) for (size_t column = 0; column < 3; ++column) gltf[row * 4 + column] = axes[row][column] * size[row];
            for (size_t column = 0; column < 3; ++column) gltf[12 + column] = move[column];
        }
        // The same turn of the axes on both sides: forward is glTF's z, left its x and up its y.
        constexpr size_t from[4] = {2, 0, 1, 3};
        Matrix car{};
        for (size_t row = 0; row < 4; ++row) for (size_t column = 0; column < 3; ++column) car[row * 4 + column] = gltf[from[row] * 4 + from[column]];
        car[15] = 1;
        return car;
    }
    static float volume(const Matrix& m) { return dot(cross({m[0], m[1], m[2]}, {m[4], m[5], m[6]}), {m[8], m[9], m[10]}); }

    void read_scene() {
        const size_t count = list_size(root, "nodes");
        if (count > limits.nodes) refuse("It has too many nodes");
        std::vector<uint64_t> tops;
        const auto add_all = [&](const json& list, auto&& add) {
            if (!list.is_array()) refuse("It has a damaged scene");
            for (const auto& entry : list) {
                const uint64_t index = whole(entry, "a node");
                if (index >= count) refuse("It points to a node that it does not have");
                add(index);
            }
        };
        if (list_size(root, "scenes")) {
            const auto& scene = item(root, "scenes", whole_or(root, "scene", 0));
            if (const auto* nodes = member(scene, "nodes")) add_all(*nodes, [&](uint64_t index) { tops.push_back(index); });
        } else {
            std::vector<bool> below(count);
            for (size_t i = 0; i < count; ++i)
                if (const auto* children = member(item(root, "nodes", i), "children")) add_all(*children, [&](uint64_t index) { below[size_t(index)] = true; });
            for (size_t i = 0; i < count; ++i) if (!below[i]) tops.push_back(i);
        }
        struct Waiting { uint64_t index; int parent; };
        std::vector<Waiting> waiting;
        for (auto top = tops.rbegin(); top != tops.rend(); ++top) waiting.push_back({*top, -1});
        std::vector<bool> seen(count);
        while (!waiting.empty()) {
            const auto [index, parent] = waiting.back();
            waiting.pop_back();
            if (seen[size_t(index)]) refuse("A node of it is in two places");
            seen[size_t(index)] = true;
            const auto& entry = item(root, "nodes", index);
            Matrix world = local_matrix(entry);
            if (parent >= 0) {
                Matrix above;
                std::ranges::copy(model.nodes[size_t(parent)].world, above.begin());
                world = multiply(world, above);
            }
            for (const float value : world) if (!std::isfinite(value) || std::fabs(value) > 1e7f) refuse("It has a node that is nowhere");
            Node made;
            made.name = text_or(entry, "name", "");
            made.parent = parent;
            std::ranges::copy(world, made.world);
            if (const auto* number = member(entry, "mesh")) {
                made.primitives = mesh(whole(*number, "mesh"), volume(world) < 0);
                if (member(entry, "skin")) note("Its skins are left out: the mesh stands as it was made");
            }
            const int at = int(model.nodes.size());
            model.nodes.push_back(std::move(made));
            if (const auto* children = member(entry, "children")) {
                const size_t first = waiting.size();
                add_all(*children, [&](uint64_t child) { waiting.push_back({child, at}); });
                std::reverse(waiting.begin() + std::ptrdiff_t(first), waiting.end());
            }
        }
        if (list_size(root, "animations")) note("Its animations are left out");
        if (model.indices.empty()) refuse("It has nothing to draw");
    }
    void finish_bounds() {
        bool first = true;
        for (const auto& node : model.nodes)
            for (const auto& part : node.primitives) {
                drawn_vertices += part.index_count;
                if (drawn_vertices / 4 > limits.indices) refuse("It has too many triangles");
                for (uint32_t i = 0; i < part.index_count; ++i) {
                    const auto& v = model.vertices[model.indices[part.first_index + i]];
                    for (size_t axis = 0; axis < 3; ++axis) {
                        const float at = v.position[0] * node.world[axis] + v.position[1] * node.world[4 + axis] + v.position[2] * node.world[8 + axis] + node.world[12 + axis];
                        model.low[axis] = first ? at : std::min(model.low[axis], at);
                        model.high[axis] = first ? at : std::max(model.high[axis], at);
                    }
                    first = false;
                }
            }
    }
};

// Runs what may throw, and turns it into a sentence.
template <typename Result, typename Work> std::optional<Result> guarded(std::string& problem, Work work) {
    problem.clear();
    try {
        return work();
    } catch (const Unusable& reason) {
        problem = reason.why;
    } catch (const std::bad_alloc&) {
        problem = "There is not enough memory for it";
    } catch (const std::exception&) {
        problem = "It is damaged";
    }
    return std::nullopt;
}
}

const Node* Model::find(std::string_view name) const {
    const auto found = std::ranges::find(nodes, name, &Node::name);
    return found == nodes.end() ? nullptr : &*found;
}

std::optional<Model> load_model(const fs::path& file, std::string& problem, const Limits& limits) {
    return guarded<Model>(problem, [&] { return Loader(file, limits).load(); });
}
std::optional<Image> load_image(const fs::path& file, bool srgb, std::string& problem, const Limits& limits) {
    return guarded<Image>(problem, [&] {
        const auto name = pack_files::utf8(file.filename());
        const auto bytes = read_file(file, limits.file_bytes, name);
        size_t room = limits.image_bytes;
        return decode_image(bytes, srgb, name, limits, room);
    });
}

Car identify_car(const Model& model) {
    static constexpr std::pair<std::string_view, CarPart> names[] = {
        {"body", CarPart::Body},
        {"wheel_fl", CarPart::WheelFrontLeft}, {"wheel_fr", CarPart::WheelFrontRight}, {"wheel_rl", CarPart::WheelRearLeft}, {"wheel_rr", CarPart::WheelRearRight},
        {"caliper_fl", CarPart::CaliperFrontLeft}, {"caliper_fr", CarPart::CaliperFrontRight}, {"caliper_rl", CarPart::CaliperRearLeft}, {"caliper_rr", CarPart::CaliperRearRight},
        {"headlight_l", CarPart::HeadlightLeft}, {"headlight_r", CarPart::HeadlightRight}, {"taillight_l", CarPart::TaillightLeft}, {"taillight_r", CarPart::TaillightRight},
        {"cockpit_interior", CarPart::Cockpit}, {"steering_wheel", CarPart::SteeringWheel},
    };
    Car car;
    car.parts.reserve(model.nodes.size());
    for (size_t i = 0; i < model.nodes.size(); ++i) {
        const auto& node = model.nodes[i];
        const auto known = std::ranges::find(names, pack_files::lower(node.name), &std::pair<std::string_view, CarPart>::first);
        const auto part = known != std::end(names) ? known->second : node.parent >= 0 ? car.parts[size_t(node.parent)] : CarPart::Body;
        car.parts.push_back(part);
        const int wheel = int(part) - int(CarPart::WheelFrontLeft);
        if (known != std::end(names) && wheel >= 0 && wheel < 4 && car.wheels[wheel] < 0) car.wheels[wheel] = int(i);
    }
    car.complete = std::ranges::none_of(car.wheels, [](int node) { return node < 0; });
    return car;
}
bool align_to_hubs(Model& model, const Car& car, const float (&hubs)[4][3]) {
    if (!car.complete) return false;
    for (size_t axis = 0; axis < 3; ++axis) {
        float move = 0;
        for (size_t wheel = 0; wheel < 4; ++wheel) move += (hubs[wheel][axis] - model.nodes[size_t(car.wheels[wheel])].world[12 + axis]) * 0.25f;
        for (auto& node : model.nodes) node.world[12 + axis] += move;
        model.low[axis] += move;
        model.high[axis] += move;
    }
    return true;
}
}
