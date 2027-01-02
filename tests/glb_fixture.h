#pragma once
#include "json/json.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

// Makes small glTF files for the tests of src/asset_mesh_loader.h.
namespace glb_fixture {
using nlohmann::json;
enum : int { Byte = 5120, UnsignedByte, Short, UnsignedShort, UnsignedInt = 5125, Float };

struct Builder {
    json root = {{"asset", {{"version", "2.0"}}}, {"scene", 0}, {"scenes", {{{"nodes", json::array()}}}}, {"nodes", json::array()},
        {"meshes", json::array()}, {"accessors", json::array()}, {"bufferViews", json::array()}};
    std::vector<uint8_t> data;

    template <typename T> int view(const std::vector<T>& values, int stride = 0) {
        while (data.size() % 4) data.push_back(0);
        const size_t at = data.size();
        data.resize(at + values.size() * sizeof(T));
        if (!values.empty()) std::memcpy(data.data() + at, values.data(), values.size() * sizeof(T));
        json view{{"buffer", 0}, {"byteOffset", at}, {"byteLength", values.size() * sizeof(T)}};
        if (stride) view["byteStride"] = stride;
        root["bufferViews"].push_back(view);
        return int(root["bufferViews"].size()) - 1;
    }
    int accessor(int view, int type, const char* shape, size_t count, size_t offset = 0, bool normalized = false) {
        json made{{"componentType", type}, {"type", shape}, {"count", count}, {"byteOffset", offset}};
        if (view >= 0) made["bufferView"] = view;
        if (normalized) made["normalized"] = true;
        root["accessors"].push_back(made);
        return int(root["accessors"].size()) - 1;
    }
    int floats(const std::vector<float>& values, const char* shape, int width) { return accessor(view(values), Float, shape, values.size() / size_t(width)); }
    int mesh(json primitive) {
        root["meshes"].push_back({{"primitives", {std::move(primitive)}}});
        return int(root["meshes"].size()) - 1;
    }
    int node(json node, bool top = true) {
        root["nodes"].push_back(std::move(node));
        const int number = int(root["nodes"].size()) - 1;
        if (top) root["scenes"][0]["nodes"].push_back(number);
        return number;
    }
    // A square of 2 metres across x and y at z = 0 that faces +z, the car's front.
    int square(int material = -1) {
        const int positions = floats({-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0}, "VEC3", 3), normals = floats({0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1}, "VEC3", 3);
        const int places = floats({0, 1, 1, 1, 1, 0, 0, 0}, "VEC2", 2), corners = accessor(view(std::vector<uint16_t>{0, 1, 2, 0, 2, 3}), UnsignedShort, "SCALAR", 6);
        json primitive{{"attributes", {{"POSITION", positions}, {"NORMAL", normals}, {"TEXCOORD_0", places}}}, {"indices", corners}};
        if (material >= 0) primitive["material"] = material;
        return mesh(std::move(primitive));
    }

    std::vector<uint8_t> glb() const {
        auto all = root;
        all["buffers"] = {{{"byteLength", data.size()}}};
        std::string text = all.dump();
        while (text.size() % 4) text += ' ';
        auto bytes = data;
        while (bytes.size() % 4) bytes.push_back(0);
        std::vector<uint8_t> out;
        const auto word = [&](uint32_t value) { for (int i = 0; i < 4; ++i) out.push_back(uint8_t(value >> i * 8)); };
        word(0x46546C67);
        word(2);
        word(uint32_t(12 + 8 + text.size() + 8 + bytes.size()));
        word(uint32_t(text.size()));
        word(0x4E4F534A);
        out.insert(out.end(), text.begin(), text.end());
        word(uint32_t(bytes.size()));
        word(0x004E4942);
        out.insert(out.end(), bytes.begin(), bytes.end());
        return out;
    }
};
// The car that the tests use: a body, four wheels that share a mesh, and lamps.
inline Builder car() {
    Builder made;
    made.root["materials"] = {{{"name", "paint"}, {"pbrMetallicRoughness", {{"baseColorFactor", {0.8, 0.1, 0.1, 1}}, {"metallicFactor", 0.2}, {"roughnessFactor", 0.4}}}}};
    const int square = made.square(0);
    made.node({{"name", "body"}, {"mesh", square}, {"translation", {0, 0.6, 0}}});
    const struct { const char* name; double x, z; } wheels[] = {{"wheel_fl", 0.8, 1.3}, {"wheel_fr", -0.8, 1.3}, {"wheel_rl", 0.8, -1.3}, {"wheel_rr", -0.8, -1.3}};
    for (const auto& wheel : wheels) made.node({{"name", wheel.name}, {"mesh", square}, {"translation", {wheel.x, 0.3, wheel.z}}, {"scale", {0.3, 0.3, 0.3}}});
    return made;
}

inline void write(const std::filesystem::path& file, const std::vector<uint8_t>& bytes) {
    std::filesystem::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
}
inline void write(const std::filesystem::path& file, const std::string& text) { write(file, std::vector<uint8_t>(text.begin(), text.end())); }

inline std::string base64(const std::vector<uint8_t>& bytes) {
    static constexpr char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (size_t i = 0; i < bytes.size(); i += 3) {
        uint32_t bits = 0;
        for (size_t k = 0; k < 3; ++k) bits = bits << 8 | (i + k < bytes.size() ? bytes[i + k] : 0u);
        for (size_t k = 0; k < 4; ++k) out += i + k > bytes.size() ? '=' : digits[bits >> (18 - 6 * k) & 63];
    }
    return out;
}
// An RGBA PNG without compression.
inline std::vector<uint8_t> png(uint32_t width, uint32_t height, std::array<uint8_t, 4> color) {
    std::vector<uint8_t> out{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    const auto big = [](std::vector<uint8_t>& to, uint32_t value) { for (int i = 3; i >= 0; --i) to.push_back(uint8_t(value >> i * 8)); };
    const auto chunk = [&](const char* name, const std::vector<uint8_t>& content) {
        big(out, uint32_t(content.size()));
        std::vector<uint8_t> body(name, name + 4);
        body.insert(body.end(), content.begin(), content.end());
        uint32_t crc = ~0u;
        for (const uint8_t byte : body) {
            crc ^= byte;
            for (int bit = 0; bit < 8; ++bit) crc = crc & 1 ? 0xEDB88320u ^ crc >> 1 : crc >> 1;
        }
        out.insert(out.end(), body.begin(), body.end());
        big(out, ~crc);
    };
    std::vector<uint8_t> header;
    big(header, width);
    big(header, height);
    header.insert(header.end(), {8, 6, 0, 0, 0});
    chunk("IHDR", header);
    std::vector<uint8_t> rows;
    for (uint32_t y = 0; y < height; ++y) {
        rows.push_back(0);
        for (uint32_t x = 0; x < width; ++x) rows.insert(rows.end(), color.begin(), color.end());
    }
    std::vector<uint8_t> packed{0x78, 0x01};
    for (size_t at = 0; at < rows.size(); at += 65535) {
        const auto count = uint16_t(std::min<size_t>(65535, rows.size() - at));
        packed.insert(packed.end(), {uint8_t(at + count == rows.size()), uint8_t(count), uint8_t(count >> 8), uint8_t(~count), uint8_t(~count >> 8)});
        packed.insert(packed.end(), rows.begin() + std::ptrdiff_t(at), rows.begin() + std::ptrdiff_t(at + count));
    }
    uint32_t a = 1, b = 0;
    for (const uint8_t byte : rows) b = (b + (a = (a + byte) % 65521)) % 65521;
    big(packed, b << 16 | a);
    chunk("IDAT", packed);
    chunk("IEND", {});
    return out;
}
}
