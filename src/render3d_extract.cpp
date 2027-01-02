#include "render3d_extract.h"
#include "log.h"
#include "game_car.h"
#include "game_polygons.h"
#include "game_race_config.h"
#include "game_track.h"
#include "game_vfx.h"
#include "game_vfx_draw.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "mod_manager.h"
#include "race_rules.h"
#include "render3d_mods.h"
#include "render3d_packs.h"
#include "render3d_scene.h"
#include "render3d_texture.h"
#include "vfx_rain.h"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <map>
#include <thread>
#include <unordered_map>
#define XXH_INLINE_ALL
#include "xxHash/xxh3.h"

namespace wdc::render3d {
namespace {
using guest::address, guest::load_float;
using layout::CarFile;
namespace polygon = wdc::polygon;
namespace track = wdc::track;

constexpr int list_limit = 64;           // commands of one display list
constexpr uint32_t palette_place = 0xF00000; // a physical address behind RAM, for palettes that are handed over
constexpr float fixed = 1.0f / 65536;    // 16.16 metres
constexpr float point_scale = 1.0f / 32, car_point_scale = 1.0f / 256, texel_scale = 1.0f / 16, car_texel_scale = 1;
constexpr int point_stride = 6, color_stride = 4, texture_stride = 4, normal_stride = 3;
constexpr int enlarged = 4;

bool inside(uint64_t at, uint64_t bytes) {
    const uint32_t a = uint32_t(at);
    return a >= guest::ram && bytes <= guest::ram_bytes && a - guest::ram <= guest::ram_bytes - bytes;
}

// Guest memory, read only.
struct Guest {
    const uint8_t* rdram;
    int32_t word(gpr base, int field = 0) const { return MEM_W(field, base); }
    gpr pointer(gpr base, int field = 0) const { return int32_t(MEM_W(field, base)); }
    float real(gpr base, int field = 0) const { return load_float(rdram, base, field); }
    Vec3 vector(gpr base, int field = 0) const {
        const gpr at = ADD32(base, field);
        return {real(at, layout::Vec3::x), real(at, layout::Vec3::y), real(at, layout::Vec3::z)};
    }
    // Element i of an array of 16-bit or of 8-bit numbers.
    int half(gpr array, int i) const { return MEM_H(i * 2, array); }
    int byte(gpr array, int i) const { return MEM_BU(i, array); }
    int signed_byte(gpr array, int i) const { return MEM_B(i, array); }
    Vec3 halves(gpr array) const { return {float(half(array, 0)), float(half(array, 1)), float(half(array, 2))}; }
    // Three bytes, 0 to 1.
    Vec3 color(gpr array) const {
        constexpr int red = 0, green = 1, blue = 2;
        return Vec3{float(byte(array, red)), float(byte(array, green)), float(byte(array, blue))} * (1.0f / 255);
    }
    uint8_t physical(uint32_t at) const { return at < guest::ram_bytes ? uint8_t(byte(address(guest::ram), int(at))) : uint8_t(0); }
    Pose pose(gpr base, int field) const {
        using layout::Matrix;
        return {vector(base, field + Matrix::forward), vector(base, field + Matrix::left), vector(base, field + Matrix::up), vector(base, field + Matrix::position)};
    }
    uint64_t hash(gpr at, uint64_t bytes, uint64_t seed) const {
        if (bytes == 0) return seed;
        const uint32_t from = (uint32_t(at) - guest::ram) & ~3u;
        return inside(at, bytes + 8) ? XXH3_64bits_withSeed(rdram + from, (bytes + 7) & ~uint64_t(3), seed) : seed;
    }
};

// A model's arrays, checked once.
struct Mesh {
    gpr points, polygons, textures, colors, normals;
    int32_t point_count, polygon_count, texture_count, color_count, normal_count;
};
bool read_mesh(const Guest& guest, gpr model, Mesh& out) {
    using layout::Model;
    if (!inside(model, layout::Model::bytes) || (uint32_t(model) & 3)) return false;
    const auto array = [&](int field, int stride, gpr& at, int32_t& count) {
        at = guest.pointer(model, field);
        count = guest.word(model, field + Model::point_count - Model::points);
        if (count == 0) return true;
        return count > 0 && count < 0x10000 && inside(at, uint64_t(count) * stride);
    };
    return array(Model::points, point_stride, out.points, out.point_count) && array(polygon::model_polygons, polygon::polygon_bytes, out.polygons, out.polygon_count) &&
        array(Model::texture_places, texture_stride, out.textures, out.texture_count) && array(Model::colors, color_stride, out.colors, out.color_count) &&
        array(Model::normals, normal_stride, out.normals, out.normal_count);
}
Vec3 point_of(const Guest& guest, const Mesh& mesh, int32_t i, float scale) {
    return guest.halves(ADD32(mesh.points, i * point_stride)) * scale;
}

void read_list(const Guest& guest, gpr at, std::vector<Command>& out) {
    for (int i = 0; i < list_limit; ++i, at = ADD32(at, layout::Command::bytes)) {
        if (!inside(at, layout::Command::bytes) || (uint32_t(at) & 3)) return;
        const Command c{uint32_t(guest.word(at, layout::Command::first)), uint32_t(guest.word(at, layout::Command::second))};
        if (c.first >> 24 == 0xDF) return;
        out.push_back(c);
    }
}
// The lists of material `number` of a set, in the order a packet runs them.
std::vector<Command> material_lists(const Guest& guest, gpr set, int32_t number) {
    std::vector<Command> out;
    if (number < 0) return out;
    for (int table : {polygon::material_set_ups, polygon::material_textures, polygon::material_colors}) {
        const gpr lists = guest.pointer(set, table);
        if (inside(lists, uint64_t(number + 1) * 4)) read_list(guest, guest.pointer(lists, number * 4), out);
    }
    return out;
}
uint64_t hash_commands(const Guest& guest, const std::vector<Command>& commands) {
    uint64_t h = XXH3_64bits(commands.data(), commands.size() * sizeof(Command));
    uint32_t source = 0, size = 0;
    for (const Command& c : commands) {
        const uint32_t kind = c.first >> 24;
        if (kind == 0xFD) { source = c.second & 0xFFFFFF; size = c.first >> 19 & 3; }
        else if (kind == 0xF3) h = guest.hash(address(guest::ram + source), (((c.second >> 12 & 0xFFF) + 1) << size) / 2, h);
        else if (kind == 0xF0) h = guest.hash(address(guest::ram + source), ((c.second >> 14 & 0x3FF) + 1) * 2, h);
    }
    return h;
}

// The average color, linear, of what an image shows, and how even it is.
struct Look { Vec3 mean; float shown = 0; };
Look look_of(const Image& image) {
    Look out;
    for (size_t i = 0; i < image.pixels.size(); i += 4) {
        const float a = float(image.pixels[i + 3]) / 255;
        out.mean = out.mean + Vec3{srgb_to_linear(float(image.pixels[i]) / 255), srgb_to_linear(float(image.pixels[i + 1]) / 255), srgb_to_linear(float(image.pixels[i + 2]) / 255)} * a;
        out.shown += a;
    }
    if (out.shown > 0) out.mean = out.mean * (1 / out.shown);
    out.shown /= float(std::max<size_t>(image.pixels.size() / 4, 1));
    return out;
}
float brightness(Vec3 c) { return dot(c, {0.2126f, 0.7152f, 0.0722f}); }

// The same turn as rotation_from_angles of the game, rows.
Pose turned(Vec3 a) {
    const float cx = std::cos(a.x), sx = std::sin(a.x), cy = std::cos(a.y), sy = std::sin(a.y), cz = std::cos(a.z), sz = std::sin(a.z);
    return {{cy * cz, cy * sz, -sy}, {sx * cz * sy - cx * sz, sx * sz * sy + cx * cz, sx * cy}, {cx * cz * sy + sx * sz, cx * sz * sy - sx * cz, cx * cy}, {}};
}
}

// Calls `work` for each number below `count`, on as many threads as the computer has.
static void in_parallel(size_t count, const std::function<void(size_t)>& work) {
    std::atomic<size_t> next{0};
    const auto run = [&] { for (size_t n; (n = next++) < count;) work(n); };
    std::vector<std::thread> helpers;
    const size_t wanted = std::min<size_t>(count, std::clamp(std::thread::hardware_concurrency(), 1u, 16u));
    for (size_t i = 1; i < wanted; ++i) helpers.emplace_back(run);
    run();
    for (std::thread& helper : helpers) helper.join();
}

struct Extractor::Parts {
    Guest guest{};
    std::shared_ptr<View> view;                                          // what is being recorded
    std::array<std::shared_ptr<View>, 8> waiting;                        // by scene, two for each player, recorded and not drawn yet
    static uint32_t slot_of(gpr scene) { return uint32_t(uint32_t(scene) - globals::scenes.address) / layout::Scene::bytes; }

    struct Course {
        uint64_t shape = 0;                   // hash of what the model was made of
        ModelRef model, sky;
        std::vector<Draw> props;              // models of mods that stand on it
        struct Set {                          // one of the track's sets of materials
            std::vector<uint64_t> pictures;   // hash of each material's content
            std::vector<Decoded> decoded;     // without pixels: sizes only
            std::vector<Look> looks;
            std::vector<ImageRef> images;     // by material, as decoded first
            std::map<uint32_t, ImageRef> changed;
        } near, far_away;                     // the best of the course, and the sky's
        Vec3 sky_light{0.5f, 0.6f, 0.8f}, horizon{0.6f, 0.65f, 0.7f};
        Vec3 road_color{1, 1, 1};              // of the light that is painted on the road
        float road_light = 0.2f;              // what the road sends back, linear, before exposure
        vfx::Cover cover;                      // where it does not rain
    } course;
    std::unordered_map<uint64_t, ImageRef> animation; // pictures of animated materials by content
    struct CarLook { ModelRef body, wheel; Vec3 pipe; }; // the exhaust, in the car's axes
    std::unordered_map<uint64_t, CarLook> cars;
    Packs packs;
    Replace replacement() { return [this](const Loaded& texture) { return packs.find(texture); }; }

    gpr track_data() const { return int32_t(globals::track(guest.rdram)); }

    // ---- the course ----

    // Each section and prop with its place, and what its polygons need.
    template <typename Visit> void each_mesh(Visit visit) const {
        const gpr data = track_data();
        const gpr first = guest.pointer(data, track::sections + track::first_section);
        gpr section = first;
        for (int i = 0; i < 1024 && inside(section, track::Section::bytes) && !(uint32_t(section) & 3); ++i) {
            using track::Section, track::PlacedModel;
            const auto place = [&](gpr at, int field) {
                return Vec3{float(guest.word(at, field)) * fixed, float(guest.word(at, field + 4)) * fixed, float(guest.word(at, field + 8)) * fixed};
            };
            Mesh mesh;
            if (read_mesh(guest, guest.pointer(section, Section::model), mesh)) visit(mesh, place(section, Section::position), section, -1);
            const uint8_t* rdram = guest.rdram;
            const int count = MEM_BU(Section::prop_count, section);
            const gpr props = guest.pointer(section, Section::props);
            if (count != 0 && inside(props, count * PlacedModel::bytes))
                for (int p = 0; p < count; ++p) {
                    const gpr prop = ADD32(props, p * PlacedModel::bytes);
                    if (read_mesh(guest, guest.pointer(prop, PlacedModel::model), mesh)) visit(mesh, place(prop, PlacedModel::position), section, mods::prop_id(i, p));
                }
            section = guest.pointer(section, Section::next);
            if (section == first) break;
        }
    }

    // Faces that this course and a full front view show, at the best detail.
    uint32_t hidden() const {
        constexpr uint32_t of_course = 0x0F, in_front = 0x20, no_target_speed = 0x80, best_detail = 0x100;
        return (uint32_t(globals::hidden_faces(guest.rdram)) & of_course) | in_front | best_detail |
            (globals::target_speeds_shown(guest.rdram) != 0 ? 0 : no_target_speed);
    }

    // Triangles of a mesh with colors and s16 texture places. `place` makes a
    // world position of a point's number.
    template <typename Place, typename Use>
    void add_faces(const Course::Set& set, const Mesh& mesh, Place place, uint32_t hide, Use use) const {
        const uint8_t* rdram = guest.rdram;
        struct Found { uint32_t number; std::array<Corner, 4> corners; int count; };
        std::vector<Found> found;
        std::vector<Flat> flats;
        for (int32_t f = 0; f < mesh.polygon_count; ++f) {
            const gpr face = ADD32(mesh.polygons, f * polygon::polygon_bytes);
            if (MEM_HU(polygon::hide, face) & hide) continue;
            const uint32_t number = MEM_BU(polygon::material, face);
            std::array<Corner, 4> corners;
            const int count = MEM_H(polygon::fourth_point, face) < 0 ? 3 : 4;
            bool valid = number < set.decoded.size();
            for (int i = 0; i < count && valid; ++i) {
                const int32_t point = MEM_H(polygon::corner_point + i * 2, face), texture = MEM_H(polygon::corner_texture + i * 2, face), color = MEM_H(polygon::corner_color + i * 2, face);
                valid = point >= 0 && point < mesh.point_count && (mesh.texture_count == 0 || (texture >= 0 && texture < mesh.texture_count)) &&
                    (mesh.color_count == 0 || (color >= 0 && color < mesh.color_count));
                if (!valid) break;
                corners[i].position = place(point);
                if (mesh.texture_count != 0 && set.decoded[number].tile_width != 0) {
                    const gpr at = ADD32(mesh.textures, texture * texture_stride);
                    corners[i].texture = {(float(guest.half(at, 0)) * texel_scale + set.decoded[number].offset_x) / float(set.decoded[number].tile_width), (float(guest.half(at, 1)) * texel_scale + set.decoded[number].offset_y) / float(set.decoded[number].tile_height)};
                }
                // Colors that a material ignores can hold anything: the sky's are a copy of the depth.
                if (mesh.color_count != 0 && set.decoded[number].uses_shade) {
                    const gpr at = ADD32(mesh.colors, color * color_stride);
                    for (int c = 0; c < 4; ++c) corners[i].color[c] = MEM_BU(c, at);
                }
            }
            if (!valid) continue;
            found.push_back({number, corners, count});
            flats.push_back({{corners[0].position, corners[1].position, corners[2].position, corners[3].position}, count, MEM_H(polygon::bias, face)});
        }
        const std::vector<int> layers = layers_of(flats);
        for (size_t i = 0; i < found.size(); ++i) {
            for (Corner& c : found[i].corners) c.nearer = float(layers[i]) * nearer_by_layer;
            use(found[i].number, found[i].corners, found[i].count);
        }
    }

    // What lies under the track, seen from above: the surface number, or -1.
    struct GroundMap {
        struct Triangle { Vec3 a, b, c; int surface; };
        static constexpr float cell = 16;
        std::vector<Triangle> triangles;
        std::unordered_map<int64_t, std::vector<uint32_t>> cells;
        static int64_t key(int x, int y) { return int64_t(x) << 32 ^ uint32_t(y); }
        static int part(float v) { return int(std::floor(v / cell)); }
        void add(const Triangle& t) {
            const auto least = [](float a, float b, float c) { return std::min({a, b, c}); };
            const auto most = [](float a, float b, float c) { return std::max({a, b, c}); };
            const int x1 = part(most(t.a.x, t.b.x, t.c.x)), y1 = part(most(t.a.y, t.b.y, t.c.y));
            const int x0 = std::max(part(least(t.a.x, t.b.x, t.c.x)), x1 - 32), y0 = std::max(part(least(t.a.y, t.b.y, t.c.y)), y1 - 32);
            for (int x = x0; x <= x1; ++x)
                for (int y = y0; y <= y1; ++y) cells[key(x, y)].push_back(uint32_t(triangles.size()));
            triangles.push_back(t);
        }
        int surface(Vec3 p) const {
            const auto found = cells.find(key(part(p.x), part(p.y)));
            if (found == cells.end()) return -1;
            for (uint32_t i : found->second) {
                const Triangle& t = triangles[i];
                const auto side = [&](Vec3 a, Vec3 b) { return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x); };
                const float u = side(t.b, t.c), v = side(t.c, t.a), w = side(t.a, t.b), sum = u + v + w;
                if (std::abs(sum) < 1e-6f || u / sum < -0.01f || v / sum < -0.01f || w / sum < -0.01f) continue;
                if (std::abs((t.a.z * u + t.b.z * v + t.c.z * w) / sum - p.z) < 1.0f) return t.surface;
            }
            return -1;
        }
    };
    GroundMap ground() const {
        GroundMap map;
        const uint8_t* rdram = guest.rdram;
        const gpr data = track_data(), table = guest.pointer(data, track::ground + track::entries);
        const int32_t count = guest.word(data, track::ground + track::entry_count);
        if (count <= 0 || count > 4096 || !inside(table, uint64_t(count) * 4)) return map;
        using layout::GroundTriangle;
        for (int32_t i = 0; i < count; ++i) {
            const gpr mesh = guest.pointer(table, i * 4);
            if (!inside(mesh, track::shared_place_count + 4)) continue;
            const gpr triangles = guest.pointer(mesh, track::triangles), vertices = guest.pointer(mesh, track::vertices);
            const int32_t faces = guest.word(mesh, track::triangle_count), points = guest.word(mesh, track::vertex_count);
            if (faces <= 0 || points <= 0 || faces > 65535 || points > 65535 || !inside(triangles, uint64_t(faces) * GroundTriangle::bytes) ||
                !inside(vertices, uint64_t(points) * track::vertex_bytes)) continue;
            for (int32_t f = 0; f < faces; ++f) {
                const gpr face = ADD32(triangles, f * GroundTriangle::bytes);
                GroundMap::Triangle t{};
                bool valid = true;
                for (int k = 0; k < 3; ++k) {
                    const int32_t v = MEM_HU(GroundTriangle::vertices + k * 2, face);
                    if (v >= points) { valid = false; break; }
                    (k == 0 ? t.a : k == 1 ? t.b : t.c) = guest.vector(ADD32(vertices, v * track::vertex_bytes));
                }
                t.surface = MEM_BU(GroundTriangle::surface, face);
                if (valid) map.add(t);
            }
        }
        return map;
    }

    // ---- models of mods ----

    ModFiles mod_files;
    int track_number() const { return globals::race_track_number(guest.rdram); }
    // A mod's model for a prop or an object, by its number or its shape.
    std::optional<std::pair<mods::Prop, ModelRef>> mod_prop(const Mesh& mesh, int number) {
        const int track = track_number();
        if (!mods::has_props(track)) return std::nullopt;
        uint32_t shape = 0;
        const auto take = [&](gpr at, int bytes) { for (int i = 0; i < bytes; ++i) shape = mods::shape_add(shape, uint8_t(guest.byte(at, i))); };
        take(mesh.points, mesh.point_count * point_stride);
        take(mesh.polygons, mesh.polygon_count * polygon::polygon_bytes);
        constexpr int most_mods = 16;
        for (int i = 0; i < most_mods; ++i) { // one that cannot be used makes way for the next mod's
            auto prop = mods::prop(track, number, shape);
            if (!prop) return std::nullopt;
            if (const ModelRef model = mod_files.prop(prop->model)) return std::pair{std::move(*prop), model};
        }
        return std::nullopt;
    }
    static Pose standing(const mods::Prop& prop, int number, const Pose& at) {
        constexpr float pi = 3.14159265f;
        const float a = prop.vary ? float(uint32_t(number) * 2654435761u >> 16) / 65536 * 2 * pi : prop.turn * pi / 180;
        const float c = std::cos(a) * prop.scale, s = std::sin(a) * prop.scale;
        return Pose{{c, s, 0}, {-s, c, 0}, {0, 0, prop.scale}, {}} * at;
    }
    // Puts a mod's model where a prop of the course stands.
    bool stand_in(const Mesh& mesh, Vec3 at, int number) {
        const auto found = mod_prop(mesh, number);
        if (!found) return false;
        Draw draw;
        draw.model = found->second;
        draw.pose = standing(found->first, number, {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, at});
        draw.world = true;
        // As light as the artists painted what it replaces.
        if (mesh.color_count > 0) {
            Vec3 sum;
            for (int32_t i = 0; i < mesh.color_count; ++i) sum = sum + guest.color(ADD32(mesh.colors, i * color_stride));
            draw.ambient = sum * (1 / float(mesh.color_count));
        }
        course.props.push_back(std::move(draw));
        return true;
    }

    uint64_t course_hash() const {
        uint64_t h = XXH3_64bits_withSeed("course", 6, uint64_t(hidden()) << 32 | uint32_t(globals::track_loaded_course(guest.rdram)));
        if (const int track = track_number(); mods::has_props(track)) h ^= mods::revision() * 0x9E3779B97F4A7C15u + 1;
        each_mesh([&](const Mesh& mesh, Vec3 at, gpr section, int) {
            h = XXH3_64bits_withSeed(&at, sizeof at, h ^ uint32_t(section));
            h = guest.hash(mesh.polygons, uint64_t(mesh.polygon_count) * polygon::polygon_bytes, h);
            h = guest.hash(mesh.points, uint64_t(mesh.point_count) * point_stride, h);
            h = guest.hash(mesh.colors, uint64_t(mesh.color_count) * color_stride, h);
        });
        return h;
    }

    // Reads the pictures of all materials; those that changed since the course was
    // made become `changed`.
    void read_pictures(int number, Course::Set& course, bool fresh) {
        const gpr set = ADD32(track_data(), track::materials + number * track::materials_bytes);
        const int32_t count = std::clamp(guest.word(set, polygon::material_count), 0, 256);
        if (fresh) {
            course.pictures.assign(count, 0);
            course.decoded.assign(count, {});
            course.looks.assign(count, {});
            course.images.assign(count, nullptr);
            course.changed.clear();
        }
        struct Work { std::vector<Command> commands; uint64_t content = 0; Decoded decoded; Look look; ImageRef image; };
        std::vector<Work> work;
        for (int32_t i = 0; i < std::min<int32_t>(count, int32_t(course.pictures.size())); ++i) {
            auto commands = material_lists(guest, set, i);
            const uint64_t content = hash_commands(guest, commands);
            if (content == course.pictures[i]) continue;
            course.pictures[i] = content;
            if (std::ranges::any_of(work, [&](const Work& w) { return w.content == content; })) continue;
            const auto known = animation.find(content);
            if (fresh || known == animation.end()) work.push_back({std::move(commands), content, {}, {}, nullptr});
            else course.changed[uint32_t(i)] = known->second;
        }
        // The game waits here, so guest memory stands still. Only a new course has many.
        const Replace replace = replacement();
        in_parallel(work.size(), [&](size_t n) {
            Work& w = work[n];
            const auto memory = [&](uint32_t at) { return guest.physical(at); };
            Decoded d = decode_material(w.commands, memory, replace);
            d.image.cut_out = d.blend == Blend::CutOut;
            // What a surface is made of follows from the game's own picture.
            if (fresh) w.look = look_of(d.replaced ? decode_material(w.commands, memory).image : d.image);
            if (!d.replaced) {
                d.image = enlarge(d.image, enlarged);
                add_detail(d.image, d);
            }
            w.image = keyed(std::move(d.image));
            d.image = {};
            d.detail = {};
            if (d.normal) d.normal = keyed(Image(*d.normal));
            if (d.surface) d.surface = keyed(Image(*d.surface));
            w.decoded = std::move(d);
        });
        if (animation.size() > 4096) animation.clear();
        for (const Work& w : work) {
            animation[w.content] = w.image;
            for (size_t i = 0; i < course.pictures.size(); ++i) {
                if (course.pictures[i] != w.content) continue;
                if (fresh) {
                    course.images[i] = w.image;
                    course.decoded[i] = w.decoded;
                    course.looks[i] = w.look;
                } else {
                    course.changed[uint32_t(i)] = w.image;
                }
            }
        }
    }

    // What a pack says of a surface, in place of a guess.
    static void add_maps(Builder& builder, const Decoded& from, Material& m) {
        if (from.normal) m.normal = builder.image(from.normal);
        if (!from.surface) return;
        m.metal_rough = builder.image(from.surface);
        m.roughness = m.metallic = 1;
    }

    static constexpr int near_set = 0, sky_set = 1;
    void make_course() {
        Course::Set& set = course.near;
        animation.clear();
        object_models.clear();
        read_pictures(near_set, set, true);
        const GroundMap map = ground();
        const uint32_t hide = hidden();
        struct Votes { float road = 0, soft = 0, all = 0; };
        std::vector<Votes> votes(set.decoded.size());
        float road_light = 0, road_area = 0;
        Vec3 road_color;

        Builder builder;
        for (size_t i = 0; i < set.decoded.size(); ++i) {
            Material m;
            m.color = builder.image(set.images[i]);
            m.blend = set.decoded[i].blend;
            m.baked_light = set.decoded[i].uses_shade;
            add_maps(builder, set.decoded[i], m);
            builder.material(m);
        }
        each_mesh([&](const Mesh& mesh, Vec3 at, gpr, int number) {
            if (number >= 0 && stand_in(mesh, at, number)) return;
            add_faces(set, mesh, [&](int32_t i) { return point_of(guest, mesh, i, point_scale) + at; }, hide,
                [&](uint32_t number, const std::array<Corner, 4>& c, int count) {
                    const Vec3 across = cross(c[1].position - c[0].position, c[2].position - c[0].position);
                    const float area = length(across) * 0.5f;
                    Votes& v = votes[number];
                    v.all += area;
                    if (area > 0 && std::abs(across.z) > area) { // flatter than 60 degrees
                        const int surface = map.surface((c[0].position + c[1].position + c[2].position) * (1.0f / 3));
                        if (surface >= 2) {
                            v.road += area;
                            Vec3 baked;
                            for (int i = 0; i < 3; ++i) baked = baked + linear({float(c[i].color[0]) / 255, float(c[i].color[1]) / 255, float(c[i].color[2]) / 255}) * (1.0f / 3);
                            road_light += brightness(baked * set.looks[number].mean) * area;
                            road_color = road_color + baked * area;
                            road_area += area;
                        } else if (surface >= 0) {
                            v.soft += area;
                        }
                    }
                    builder.triangle(c[0], c[1], c[2], number);
                    if (count == 4) builder.triangle(c[0], c[2], c[3], number);
                });
        });
        for (size_t i = 0; i < votes.size(); ++i) {
            Material& m = builder.material_at(uint32_t(i));
            const Votes& v = votes[i];
            const Vec3 mean = set.looks[i].mean;
            const bool green = mean.y > mean.x * 1.15f && mean.y > mean.z * 1.25f;
            if (!m.baked_light) m.surface = Surface::Lit;
            else if (m.blend == Blend::CutOut && green) m.surface = Surface::Foliage;
            else if (v.road > v.all * 0.4f) m.surface = Surface::Asphalt;
            else if (v.soft > v.all * 0.3f || (green && m.blend == Blend::Opaque)) m.surface = Surface::Grass;
            if (m.metal_rough < 0) m.roughness = m.surface == Surface::Asphalt ? 0.82f : m.surface == Surface::Grass ? 0.95f : 0.75f;
            m.two_sided = m.blend != Blend::Opaque;
        }
        course.road_light = road_area > 0 ? road_light / road_area : 0.15f;
        course.road_color = road_area > 0 ? road_color * (1 / std::max(brightness(road_color), 1e-4f)) : Vec3{1, 1, 1};
        course.model = builder.finish(42, 192);
        // What the rain does not reach.
        Vec3 low{1e9f, 1e9f, 0}, high{-1e9f, -1e9f, 0};
        for (const render3d::Vertex& v : course.model->vertices) {
            low = {std::min(low.x, v.position.x), std::min(low.y, v.position.y), 0};
            high = {std::max(high.x, v.position.x), std::max(high.y, v.position.y), 0};
        }
        if (low.x < high.x) {
            course.cover.begin(low, high);
            const auto& points = course.model->vertices;
            const auto& corners = course.model->indices;
            for (size_t i = 0; i + 2 < corners.size(); i += 3) course.cover.add(points[corners[i]].position, points[corners[i + 1]].position, points[corners[i + 2]].position);
        }
        make_sky();
    }

    void make_sky() {
        course.sky = nullptr;
        Mesh mesh;
        const gpr model = guest.pointer(track_data(), track::sky);
        if (!read_mesh(guest, model, mesh)) return;
        Course::Set& set = course.far_away;
        read_pictures(sky_set, set, true);
        Builder builder;
        for (size_t i = 0; i < set.decoded.size(); ++i) {
            Material m;
            m.color = builder.image(set.images[i]);
            m.surface = Surface::Lit;
            m.two_sided = true;
            builder.material(m);
        }
        Vec3 up, around;
        float up_area = 0, around_area = 0;
        add_faces(set, mesh, [&](int32_t i) { return point_of(guest, mesh, i, point_scale); }, 0, [&](uint32_t number, const std::array<Corner, 4>& c, int count) {
            builder.triangle(c[0], c[1], c[2], number);
            if (count == 4) builder.triangle(c[0], c[2], c[3], number);
            const Vec3 middle = (c[0].position + c[1].position + c[2].position) * (1.0f / 3);
            const float area = length(cross(c[1].position - c[0].position, c[2].position - c[0].position));
            const Vec3 shade = linear({float(c[0].color[0]) / 255, float(c[0].color[1]) / 255, float(c[0].color[2]) / 255});
            const Vec3 color = set.looks[number].mean * shade * area;
            if (normalize(middle).z > 0.3f) { up = up + color; up_area += area; }
            else if (middle.z > 0) { around = around + color; around_area += area; }
        });
        if (up_area > 0) course.sky_light = up * (1 / up_area);
        course.horizon = around_area > 0 ? around * (1 / around_area) : course.sky_light;
        course.sky = builder.finish(180, 0);
    }

    // ---- light ----

    // Seconds since the last view of this part of the screen, and how far its viewer went.
    struct Viewer { Vec3 position; float seconds = -1; };
    std::array<Viewer, 8> viewers;
    void add_rain() {
        Viewer& last = viewers[view->slot % viewers.size()];
        const float passed = view->seconds - last.seconds;
        Vec3 moving;
        if (!view->cut && last.seconds >= 0 && passed > 0.001f && passed < 0.5f) moving = (view->camera.position - last.position) * (1 / passed);
        if (length(moving) > 120) moving = {};
        last = {view->camera.position, view->seconds};
        const size_t before = view->sprites.size();
        vfx::rain(*view, course.cover, moving);
        vfx::counts.rain_drops = std::max(vfx::counts.rain_drops, uint32_t(view->sprites.size() - before));
    }

    void set_weather(gpr scene) {
        const uint8_t* rdram = guest.rdram;
        Weather& w = view->weather;
        const int32_t number = std::clamp<int32_t>(globals::weather_number(rdram), 0, 5), time = number >> 1;
        const int32_t flags = guest.word(int32_t(globals::weather(rdram)), layout::Weather::flags);
        const Vec3 sun = guest.vector(globals::sun_position);
        w.to_sun = normalize(sun, {0.4f, 0.3f, 0.85f});
        if (w.to_sun.z < 0.12f) w.to_sun = normalize({w.to_sun.x, w.to_sun.y, 0.12f});
        w.night = time == 1;
        // A dark course was painted for its hour. A bright one that is raced at
        // night has the daylight in its colors, which the night takes out.
        const float painted = course.road_light;
        const bool repaint = w.night && painted > 0.05f;
        const Vec3 sky = course.sky_light;
        const float strength = std::max(brightness(sky), 1e-3f);
        const auto toward_white = [](Vec3 c, float share) { const float b = std::max(brightness(c), 1e-4f); return c * ((1 - share) / b) + Vec3{1, 1, 1} * share; };
        const Vec3 tint = toward_white(sky, 0.8f); // the painted light has the hour's color already
        if (w.night) {
            w.sun = Vec3{0.32f, 0.42f, 0.7f} * 0.08f; // the moon
            w.sky = (repaint ? Vec3{0.08f, 0.095f, 0.14f} : Vec3{0.5f, 0.55f, 0.72f});
            w.ground = w.sky * 0.4f;
            w.exposure = repaint ? 1.9f : std::clamp(0.085f / std::max(painted, 1e-3f), 1.0f, 3.5f);
        } else {
            // The lower the sun the warmer and weaker it is.
            const float height = std::clamp(w.to_sun.z / 0.6f, 0.0f, 1.0f);
            const Vec3 warm{1.0f, 0.52f + 0.42f * height, 0.24f + 0.62f * height};
            w.sun = warm * (flags & layout::has_sun || time != 1 ? 1.6f + 0.9f * height : 1.0f);
            w.sky = tint * (0.95f + 0.1f * std::min(strength, 1.0f));
            w.ground = toward_white(sky, 0.7f) * 0.55f;
            w.exposure = std::clamp(0.11f / std::max(painted, 1e-3f), 0.8f, 4.5f);
            if (time == 2) w.sun = w.sun * Vec3{1.0f, 0.86f, 0.7f};
        }
        // The console's fog ends in a wall. What reaches half of it at a place sets
        // how thick the air is; some haze is always there.
        const float range = guest.real(scene, layout::Scene::draw_range);
        float density = w.night ? 0.0006f : 0.00085f;
        Vec3 fog = course.horizon;
        if (flags & layout::has_fog) {
            constexpr int steps = 256;
            int half = steps;
            for (int i = 0; i < steps; ++i)
                if (MEM_BU(layout::Scene::fog_table + i, scene) >= 128) { half = i + 1; break; }
            const int last = guest.byte(ADD32(scene, layout::Scene::fog_table), steps - 1);
            if (half < steps && std::isfinite(range) && range > 1) density = std::max(density, 0.693f / (range * float(half) / steps));
            else if (last > 0 && last < 255 && std::isfinite(range) && range > 1) density = std::max(density, -std::log(1 - float(last) / 255) / range);
            density = std::clamp(density, 0.004f, 0.05f);
            fog = linear(guest.color(ADD32(scene, layout::Scene::fog_color)));
            w.sun = w.sun * 0.45f;
            w.fog_height = 60;
        }
        // A dark course is not one with a stronger sun.
        if (!w.night) w.sun = w.sun * std::pow(w.exposure, -0.45f);
        // Eyes get used to the color of the light; half of it stays.
        const auto used_to = [](float c) { return 1 / std::sqrt(std::clamp(c, 0.25f, 4.0f)); };
        const Vec3 balance{used_to(course.road_color.x), used_to(course.road_color.y), used_to(course.road_color.z)};
        if (!w.night) w.sky = w.sky * Vec3{0.93f, 0.99f, 1.1f}; // shade is lit by the blue above
        w.sky = w.sky * balance;
        w.ground = w.ground * balance;
        // The sky and the haze are as bright as they were painted, whatever the road's light.
        fog = fog * std::pow(std::max(w.exposure, 1.0f), -0.8f);
        if (w.night) fog = repaint ? Vec3{0.012f, 0.017f, 0.032f} : fog * 0.6f;
        w.fog = fog;
        w.fog_density = density;
        if (race_rules::race.air.rain) {
            // A closed sky: the same grey from everywhere, and little sun.
            const float light = w.night ? brightness(w.sky) : std::clamp(brightness(w.sky), 0.4f, 1.0f) * 0.8f;
            w.rain = 1;
            w.wetness = 0.92f;
            w.sun = w.sun * (w.night ? 0.5f : 0.1f);
            w.sky = Vec3{0.92f, 0.98f, 1.08f} * light;
            w.ground = w.sky * 0.45f;
            w.fog = w.night ? Vec3{0.88f, 1.0f, 1.25f} * std::clamp(brightness(w.fog) * 0.5f, 0.008f, 0.03f) : Vec3{0.3f, 0.34f, 0.39f} * std::pow(std::max(w.exposure, 1.0f), -0.8f);
            w.fog_density = std::max(density, w.night ? 0.0028f : 0.0034f);
            w.fog_height = 90;
        }
        w.fog_base = view->camera.position.z;
    }

    // ---- cars ----

    static constexpr int tile_list_bytes = 0x20; // of each entry of globals::car_part_tiles: up to four commands
    static constexpr int part_kind_bytes = 8, part_kind_tile = 3; // of globals::car_part_kind_table: u8, which tile list
    Decoded car_picture(gpr file, int part, int tile, std::array<gpr, 6> palettes, bool cut_out) {
        std::vector<Command> commands{{0xEF008000, 0}}; // texels are palette entries
        read_list(guest, ADD32(globals::car_part_tiles, tile * tile_list_bytes), commands);
        const gpr pictures = guest.pointer(file, CarFile::materials + polygon::material_textures);
        if (!inside(pictures, (part + 1) * 4)) return {};
        read_list(guest, guest.pointer(pictures, part * 4), commands);
        commands.push_back({0xFD100000, palette_place});
        commands.push_back({0xF5000100, 0x06000000});
        commands.push_back({0xF0000000, 0x0603C000 + 0x60 * 0x4000}); // seven palettes, the first unused
        const uint8_t* rdram = guest.rdram;
        Decoded d = decode_material(commands, [&](uint32_t at) -> uint8_t {
            if (at < guest::ram_bytes) return guest.physical(at);
            const uint32_t place = at - palette_place, number = place / CarFile::palette_bytes;
            return number >= 1 && number <= 6 ? MEM_BU(place % CarFile::palette_bytes, palettes[number - 1]) : uint8_t(0);
        }, replacement());
        d.image.wrap_x = d.image.wrap_y = false;
        d.image.cut_out = cut_out;
        if (!cut_out)
            for (size_t i = 3; i < d.image.pixels.size(); i += 4) d.image.pixels[i] = 255;
        d.image = d.replaced ? std::move(d.image) : enlarge(d.image, enlarged);
        if (d.normal) d.normal = keyed(Image(*d.normal));
        if (d.surface) d.surface = keyed(Image(*d.surface));
        return d;
    }

    CarLook car_models(gpr car) {
        using layout::Car;
        const uint8_t* rdram = guest.rdram;
        const gpr file = guest.pointer(car, Car::model);
        // The check below reaches from the file's start, so it covers the wheels' hubs too.
        static_assert(CarFile::wheel_hubs + 4 * layout::Vec3::bytes <= CarFile::parts);
        if (!inside(file, CarFile::parts + CarFile::part_count * layout::PlacedModel::bytes) || (uint32_t(file) & 3)) return {};
        uint64_t key = guest.hash(ADD32(car, Car::palettes), CarFile::palette_bytes * 2, uint32_t(file) ^ uint64_t(guest.word(car, Car::record)) << 32);
        key = guest.hash(file, CarFile::parts + CarFile::part_count * layout::PlacedModel::bytes, key);
        if (const auto found = cars.find(key); found != cars.end()) return found->second;
        if (cars.size() > 64) cars.clear();

        std::array<gpr, 6> file_palettes;
        for (int i = 0; i < CarFile::palette_count; ++i)
            if (!inside(guest.pointer(file, CarFile::palettes + i * 4), CarFile::palette_bytes)) return {};
        const auto file_palette = [&](int i) { return guest.pointer(file, CarFile::palettes + i * 4); };
        const auto own = [&](int i) { return gpr(ADD32(car, Car::palettes + i * CarFile::palette_bytes)); };
        file_palettes = {own(0), own(1), file_palette(4), file_palette(6), own(4), own(5)};
        auto lit = file_palettes;
        lit[2] = file_palette(5);
        lit[3] = file_palette(7);

        Builder builder;
        constexpr int kinds = 11, glass = 2, mirrors = 3, sides = 4, underside = 8, front_lamp = 6, rear_lamp = 7, far_parts = 26;
        float floor = 0, top = 0;
        for (int part = 0; part < far_parts; ++part) {
            Mesh mesh;
            if (!read_mesh(guest, guest.pointer(file, CarFile::parts + part * layout::PlacedModel::bytes), mesh) || mesh.polygon_count == 0) continue;
            const int kind = guest.byte(globals::car_part_kinds, part);
            if (kind >= kinds) continue;
            const int tile = guest.byte(ADD32(globals::car_part_kind_table, kind * part_kind_bytes), part_kind_tile);
            if (tile > 6) continue;
            Material m;
            m.blend = kind == sides || kind == front_lamp || kind == rear_lamp ? Blend::CutOut : Blend::Opaque;
            if (kind == underside) {
                m.base = {0.012f, 0.012f, 0.013f, 1};
                m.roughness = 0.9f;
                m.surface = Surface::Rubber;
                m.two_sided = true;
            } else {
                Decoded picture = car_picture(file, part, tile, file_palettes, m.blend == Blend::CutOut);
                if (picture.image.pixels.empty()) continue;
                m.color = builder.image(keyed(std::move(picture.image)));
                m.surface = Surface::Paint;
                m.roughness = 0.42f;
                m.metallic = 0.25f;
                m.clearcoat = 1;
                if (kind != glass && kind != front_lamp && kind != rear_lamp) add_maps(builder, picture, m);
            }
            if (kind == glass) {
                m.surface = Surface::Glass;
                m.roughness = 0.06f;
                m.metallic = 0;
            } else if (kind == front_lamp || kind == rear_lamp) {
                m.surface = Surface::Lamp;
                m.roughness = 0.12f;
                m.metallic = 0;
                m.glow = builder.image(keyed(car_picture(file, part, tile, lit, true).image));
                m.shines = kind == front_lamp ? Shines::Headlamps : Shines::Brakes;
                m.emission = kind == front_lamp ? Vec3{9, 8.6f, 7.8f} : Vec3{7, 0.9f, 0.55f};
            } else if (kind == mirrors && m.metal_rough < 0) {
                m.roughness = 0.3f;
            }
            const uint32_t material = builder.material(m);
            const int width = 80, height = 38; // texels of every part's picture
            for (int32_t f = 0; f < mesh.polygon_count; ++f) {
                const gpr face = ADD32(mesh.polygons, f * polygon::polygon_bytes);
                std::array<Corner, 4> corners;
                // The lamps lie flat on the body, which bulges once it is rounded.
                if (kind == front_lamp || kind == rear_lamp)
                    for (Corner& c : corners) c.nearer = 0.012f;
                const int count = MEM_H(polygon::fourth_point, face) < 0 ? 3 : 4;
                bool valid = true;
                for (int i = 0; i < count; ++i) {
                    const int32_t point = MEM_H(polygon::corner_point + i * 2, face), normal = MEM_H(polygon::corner_color + i * 2, face);
                    if (point < 0 || point >= mesh.point_count) { valid = false; break; }
                    corners[i].position = point_of(guest, mesh, point, car_point_scale);
                    if (normal >= 0 && normal < mesh.normal_count) {
                        const gpr at = ADD32(mesh.normals, normal * normal_stride);
                        corners[i].normal = normalize({float(guest.signed_byte(at, 0)), float(guest.signed_byte(at, 1)), float(guest.signed_byte(at, 2))});
                    }
                    corners[i].texture = {float(guest.signed_byte(ADD32(face, polygon::corner_texture), i * 2)) * car_texel_scale / width, float(guest.signed_byte(ADD32(face, polygon::corner_texture), i * 2 + 1)) * car_texel_scale / height};
                    floor = std::min(floor, corners[i].position.z);
                    top = std::max(top, corners[i].position.z);
                }
                if (!valid) continue;
                // Flat black plates stand in the arches behind the console's wheels.
                // These wheels are round and have a liner.
                if (kind == underside && std::abs(normalize(cross(corners[1].position - corners[0].position, corners[2].position - corners[0].position)).y) > 0.7f) continue;
                builder.triangle(corners[0], corners[1], corners[2], material);
                if (count == 4) builder.triangle(corners[0], corners[2], corners[3], material);
            }
        }
        builder.round_off(4, 40);
        const float height = top - floor;
        // The arches are holes in a picture: dark liners close them from inside.
        Mesh rim;
        float radius = 0.32f, width = 0.24f;
        if (read_mesh(guest, guest.pointer(file, CarFile::parts + CarFile::first_wheel * layout::PlacedModel::bytes), rim) && rim.point_count > 0) {
            radius = width = 0;
            for (int32_t i = 0; i < rim.point_count; ++i) {
                const Vec3 p = point_of(guest, rim, i, car_point_scale);
                radius = std::max(radius, std::max(std::abs(p.x), std::abs(p.z)) );
                width = std::max(width, std::abs(p.y) * 2);
            }
            radius = std::clamp(radius, 0.2f, 0.6f);
            width = std::clamp(width, 0.12f, 0.5f);
        }
        Material liner;
        liner.base = {0.006f, 0.006f, 0.007f, 1};
        liner.roughness = 1;
        liner.surface = Surface::Rubber;
        liner.two_sided = true;
        const uint32_t dark = builder.material(liner);
        for (int wheel = 0; wheel < 4; ++wheel) {
            const Vec3 hub = guest.vector(file, CarFile::wheel_hubs + wheel * 12);
            const float side = hub.y > 0 ? 1.0f : -1.0f, outer = hub.y + side * width * 0.42f, inner = hub.y - side * width * 1.1f, r = radius * 1.16f;
            constexpr int steps = 20;
            for (int i = 0; i < steps; ++i) {
                const auto at = [&](int step, float y) {
                    const float a = float(step) / steps * 3.14159265f;
                    return Corner{{hub.x + std::cos(a) * r, y, hub.z + std::sin(a) * r}, {}, {}};
                };
                const Corner middle{{hub.x, inner, hub.z}, {}, {}};
                builder.triangle(at(i, outer), at(i + 1, outer), at(i + 1, inner), dark);
                builder.triangle(at(i, outer), at(i + 1, inner), at(i, inner), dark);
                builder.triangle(middle, at(i, inner), at(i + 1, inner), dark);
            }
        }
        const ModelRef body = builder.finish(40, 0);
        WheelShape shape;
        shape.radius = radius;
        shape.width = width;
        const uint32_t style = uint32_t(guest.word(car, Car::record)) / 0x40;
        constexpr int spokes[] = {5, 10, 7, 12, 6, 15, 9};
        shape.spokes = spokes[style % 7];
        shape.split = style % 3 == 0 && shape.spokes < 10;
        // The exhausts are low at the very back.
        Vec3 pipe{0, body->half.y * 0.34f, floor + height * 0.17f};
        for (const render3d::Vertex& v : body->vertices)
            if (v.position.z < floor + height * 0.4f) pipe.x = std::min(pipe.x, v.position.x);
        return cars[key] = {body, make_wheel(shape), pipe};
    }

    // The car of a mod in place of the game's; false when there is none or it still loads.
    bool add_mod_car(gpr car, const Draw& like, const Pose& body, float scale, bool driving) {
        using layout::Car, layout::Wheel;
        const int id = int(uint32_t(guest.word(car, Car::record)) - globals::car_model_records.address) / record_bytes;
        const gpr file = guest.pointer(car, Car::model);
        if (!inside(file, CarFile::wheel_hubs + 4 * layout::Vec3::bytes)) return false;
        float hubs[4][3];
        for (int i = 0; i < 4; ++i) {
            const Vec3 hub = guest.vector(file, CarFile::wheel_hubs + i * layout::Vec3::bytes);
            hubs[i][0] = hub.x, hubs[i][1] = hub.y, hubs[i][2] = hub.z;
        }
        const auto made = mod_files.car(id, hubs);
        if (!made) return false;
        const auto add = [&](const ModelRef& model, Pose at, float heat = 0) {
            if (!model) return;
            Draw d = like;
            d.model = model;
            at.origin = like.pose.origin + (at.origin - body.origin) * scale;
            at.x = at.x * scale, at.y = at.y * scale, at.z = at.z * scale;
            d.pose = at;
            d.heat = heat;
            if (driving && made->cockpit) d.visible = true;
            if (model == made->body && made->livery >= 0)
                if (const ImageRef picture = mod_files.livery(id, guest.word(car, Car::paint))) d.changed.push_back({uint32_t(made->livery), picture});
            view->draws.push_back(std::move(d));
        };
        add(made->body, body);
        const int number = car_number(car);
        float steer = 0;
        for (int i = 0; i < 4; ++i) {
            const Pose wheel = guest.pose(car, Car::wheels + i * Wheel::bytes);
            if (i == 0) steer = steer_angle(wheel, body);
            add(made->wheels[i], wheel, number >= 0 ? vfx::brake_glow(number, i) : 0);
            add(made->calipers[i], caliper_pose(wheel, body));
        }
        if (made->steering_wheel) add(made->steering_wheel, steering_wheel_pose(*made, steer, body));
        if (driving && made->cockpit) {
            view->camera.position = like.pose.origin + (body.point(made->eye) - body.origin) * scale;
            view->camera.nearest = 0.05f;
            view->inside = true;
        }
        if (number >= 0 && like.opacity > 0.5f) vfx::draw_flames(*view, number, like.pose, made->pipe);
        ++mod_cars;
        return true;
    }
    static constexpr int record_bytes = 0x80; // of globals::car_model_records
    uint32_t mod_cars = 0;
    static int car_number(gpr car) {
        const uint32_t offset = uint32_t(car) - globals::cars.address;
        return offset % layout::Car::bytes == 0 && offset / layout::Car::bytes < 8 ? int(offset / layout::Car::bytes) : -1;
    }

    void add_car(gpr car) {
        using layout::Car, layout::Wheel, layout::Scene;
        const uint8_t* rdram = guest.rdram;
        if (!inside(car, Car::bytes) || guest.word(car, Car::hidden) != 0) return;
        const Pose body = guest.pose(car, Car::forward);
        const gpr scene = int32_t(globals::active_scene(rdram));
        if (!inside(scene, Scene::bytes)) return;
        if (!(length(body.origin - view->camera.position) < 420)) return; // also when it is not a number
        const auto models = car_models(car);
        if (!models.body) return;
        // Its own driver sees the car from inside; its shadow stays.
        const int32_t kind = guest.word(scene, Scene::view_kind);
        const bool own = guest.pointer(scene, Scene::car) == car, seen = !(own && kind >= 0 && kind <= 2);
        const bool small = globals::small_cars(rdram) != 0;
        const float scale = small ? 0.5f : 1;
        const auto scaled = [&](Pose p) { p.x = p.x * scale; p.y = p.y * scale; p.z = p.z * scale; return p; };

        Draw draw;
        draw.model = models.body;
        draw.pose = scaled(body);
        if (small) draw.pose.origin = body.origin - body.z * 0.1f;
        draw.visible = seen;
        draw.opacity = std::clamp(float(guest.word(car, Car::opacity)) / 255, 0.0f, 1.0f);
        draw.casts_shadow = draw.opacity > 0.9f;
        draw.ambient = guest.color(ADD32(car, Car::track_color));
        const bool lamps = guest.word(int32_t(globals::weather(rdram)), layout::Weather::flags) & layout::has_lamps;
        draw.lamps = lamps ? 1.0f : 0.0f;
        draw.brake = guest.word(car, Car::braking) != 0 ? 1.0f : 0.0f;
        if (!add_mod_car(car, draw, body, scale, own && kind == 0)) {
        view->draws.push_back(draw);
        const int number = car_number(car);
        if (number >= 0 && draw.opacity > 0.5f) vfx::draw_flames(*view, number, draw.pose, models.pipe);

        for (int i = 0; i < 4; ++i) {
            Pose wheel = guest.pose(car, Car::wheels + i * Wheel::bytes);
            // Those on the right are turned already: the outside is toward +y.
            Draw w = draw;
            w.model = models.wheel;
            w.heat = number >= 0 ? vfx::brake_glow(number, i) : 0;
            w.pose = scaled(wheel);
            if (small) w.pose.origin = wheel.origin - (wheel.origin - body.origin) * 0.5f - body.z * 0.1f;
            view->draws.push_back(w);
        }
        }
        if (!lamps || draw.opacity < 0.5f || !(length(body.origin - view->camera.position) < 160)) return;
        const Vec3 front = body.point({2.05f * scale, 0, 0.12f * scale}), down = normalize(body.x - body.z * 0.04f);
        for (float side : {0.55f, -0.55f})
            view->lights.push_back({front + body.y * (side * scale), 75, normalize(down + body.y * (side * 0.05f)), 0.985f, 0.8f, Vec3{1.0f, 0.95f, 0.86f} * 130});
        const Vec3 back = body.point({-2.1f * scale, 0, 0.2f * scale});
        view->lights.push_back({back, 9, -body.x, 0.4f, -0.2f, Vec3{1.0f, 0.06f, 0.03f} * (draw.brake != 0 ? 2.4f : 0.6f)});
    }

    // ---- objects that move ----

    void pose_joint(gpr joint, const Pose& parent, const Mesh& mesh, std::vector<Vec3>& points, int levels) const {
        using track::Joint, track::PointGroup;
        const uint8_t* rdram = guest.rdram;
        if (levels == 0 || !inside(joint, Joint::bytes)) return;
        const float scale = guest.real(joint, Joint::scale);
        const auto matrix = [&](float factor) {
            const Pose turn = turned(guest.vector(joint, Joint::angles) * factor);
            Pose own{{scale * factor, 0, 0}, {0, scale * factor, 0}, {0, 0, scale * factor}, guest.vector(joint, Joint::pivot) * factor};
            Pose placed = turn;
            placed.origin = guest.vector(joint, Joint::position) * factor;
            return own * placed * parent;
        };
        const int32_t groups = guest.word(joint, Joint::group_count), children = guest.word(joint, Joint::child_count);
        const gpr group = guest.pointer(joint, Joint::groups), child = guest.pointer(joint, Joint::children);
        if (groups > 0 && groups < 4096 && inside(group, uint64_t(groups) * PointGroup::bytes))
            for (int32_t i = 0; i < groups; ++i) {
                const gpr at = ADD32(group, i * PointGroup::bytes);
                const Pose to = matrix(guest.real(at, PointGroup::size));
                const int first = MEM_HU(PointGroup::first, at), count = MEM_HU(PointGroup::count, at);
                for (int p = first; p < std::min(first + count, mesh.point_count); ++p) points[p] = to.point(point_of(guest, mesh, p, point_scale));
            }
        if (children > 0 && children < 4096 && inside(child, uint64_t(children) * 4)) {
            const Pose own = matrix(1);
            for (int32_t i = 0; i < children; ++i) pose_joint(guest.pointer(child, i * 4), own, mesh, points, levels - 1);
        }
    }
    std::map<std::pair<int, uint64_t>, std::optional<std::pair<mods::Prop, ModelRef>>> object_models; // by number and the mods' revision
    void add_object(gpr object) {
        using track::CourseObject;
        Mesh mesh;
        if (!inside(object, CourseObject::bytes) || !read_mesh(guest, guest.pointer(object, CourseObject::model), mesh) || mesh.point_count == 0) return;
        const gpr root = guest.pointer(object, CourseObject::root_joint);
        if (root == 0) return;
        const uint32_t first = uint32_t(guest.word(track_data(), track::objects));
        if (uint32_t(object) >= first && inside(root, track::Joint::bytes)) {
            const int number = mods::object_id(int((uint32_t(object) - first) / CourseObject::bytes));
            const std::pair key{number, mods::revision()};
            auto found = object_models.find(key);
            if (found == object_models.end() && mods::has_props(track_number())) {
                if (object_models.size() > 256) object_models.clear();
                found = object_models.emplace(key, mod_prop(mesh, number)).first;
            }
            if (found != object_models.end() && found->second) {
                Pose at = turned(guest.vector(root, track::Joint::angles));
                at.origin = guest.vector(root, track::Joint::position);
                Draw draw;
                draw.model = found->second->second;
                draw.pose = standing(found->second->first, number, at);
                draw.world = true;
                view->draws.push_back(std::move(draw));
                return;
            }
        }
        std::vector<Vec3> points(mesh.point_count);
        pose_joint(root, Pose{}, mesh, points, 64);
        Builder builder;
        std::map<uint32_t, uint32_t> materials;
        add_faces(course.near, mesh, [&](int32_t i) { return points[i]; }, hidden(), [&](uint32_t number, const std::array<Corner, 4>& c, int count) {
            auto [found, added] = materials.try_emplace(number, 0);
            if (added) {
                Material m;
                const auto changed = course.near.changed.find(number);
                m.color = builder.image(changed != course.near.changed.end() ? changed->second : course.near.images[number]);
                m.blend = course.near.decoded[number].blend;
                m.baked_light = course.near.decoded[number].uses_shade;
                m.surface = m.baked_light ? Surface::Plain : Surface::Lit;
                m.roughness = 0.6f;
                m.two_sided = true;
                found->second = builder.material(m);
            }
            builder.triangle(c[0], c[1], c[2], found->second);
            if (count == 4) builder.triangle(c[0], c[2], c[3], found->second);
        });
        if (builder.triangles() == 0) return;
        auto model = builder.finish(42, 0);
        model->key = 0;
        Draw draw;
        draw.model = model;
        draw.world = true;
        view->draws.push_back(std::move(draw));
    }

    void add_smoke(gpr smoke) {
        using layout::Smoke, layout::Puffs, layout::PuffLook;
        const uint8_t* rdram = guest.rdram;
        if (!inside(smoke, Smoke::bytes)) return;
        const gpr puffs = guest.pointer(smoke, Smoke::puffs);
        if (!inside(puffs, Puffs::bytes)) return;
        const int32_t count = guest.word(puffs, Puffs::capacity);
        const gpr points = guest.pointer(puffs, Puffs::points), looks = guest.pointer(puffs, Puffs::looks);
        if (count <= 0 || count > 4096 || !inside(points, uint64_t(count) * point_stride) || !inside(looks, uint64_t(count) * PuffLook::bytes)) return;
        const Vec3 origin{float(guest.word(smoke, Smoke::origin)) * fixed, float(guest.word(smoke, Smoke::origin + 4)) * fixed, float(guest.word(smoke, Smoke::origin + 8)) * fixed};
        for (int32_t i = 0; i < count; ++i) {
            const gpr look = ADD32(looks, i * PuffLook::bytes), at = ADD32(points, i * point_stride);
            const int size = MEM_H(PuffLook::size, look);
            if (size == 0) continue;
            constexpr float unit = 1.0f / 128;
            const int age = MEM_BU(PuffLook::age, look), samples = age & 31;
            Sprite s;
            s.position = origin + guest.halves(at) * unit;
            s.size = std::clamp(float(size) * unit * 1.5f, 0.1f, 6.0f) * (1 + float(samples) * 0.05f);
            const float fade = std::min(float(samples + 1) / 4, 1.0f) * (1 - float(samples) / 32);
            const Vec3 color = linear({float(MEM_BU(PuffLook::red, look)) / 255, float(MEM_BU(PuffLook::green, look)) / 255, float(MEM_BU(PuffLook::blue, look)) / 255});
            s.color = {color.x, color.y, color.z, (age >= 32 ? 0.5f : 0.34f) * fade};
            view->sprites.push_back(s);
        }
    }
};

Extractor::Extractor() : parts_(std::make_unique<Parts>()) {}
Extractor::~Extractor() = default;
bool Extractor::recording() const { return parts_->view != nullptr; }
View& Extractor::view() { return *parts_->view; }
void Extractor::forget() {
    parts_->course = {};
    parts_->animation.clear();
    parts_->cars.clear();
    parts_->mod_files.forget();
    parts_->view = nullptr;
    parts_->waiting = {};
}
void Extractor::use_texture_packs(bool wanted) {
    if (!parts_->packs.refresh(wanted)) return;
    parts_->course = {};
    parts_->animation.clear();
    parts_->cars.clear();
}
ViewRef Extractor::finish(gpr scene) {
    const uint32_t slot = Parts::slot_of(scene);
    if (slot >= parts_->waiting.size()) return nullptr;
    parts_->view = std::exchange(parts_->waiting[slot], nullptr);
    if (!parts_->view) return nullptr;
    vfx::draw_particles(*parts_->view);
    parts_->add_rain();
    vfx::counts.mod_cars = std::max(vfx::counts.mod_cars, parts_->mod_cars);
    parts_->mod_cars = 0;
    return std::move(parts_->view);
}

void Extractor::begin(const uint8_t* rdram, gpr scene, float seconds) {
    Parts& p = *parts_;
    using layout::Camera, layout::Scene;
    p.guest = {rdram};
    p.view = nullptr;
    const uint32_t slot = Parts::slot_of(scene);
    if (!inside(scene, Scene::bytes) || slot >= p.waiting.size()) return;
    p.waiting[slot] = nullptr;
    const gpr camera = p.guest.pointer(scene, Scene::active_camera);
    if (!inside(camera, Camera::bytes)) return;
    auto view = std::make_shared<View>();
    view->seconds = seconds;
    view->slot = slot;
    const Pose eye = p.guest.pose(camera, Camera::forward);
    view->camera.position = eye.origin;
    view->camera.forward = normalize(eye.x, {1, 0, 0});
    view->camera.left = normalize(eye.y, {0, 1, 0});
    view->camera.up = normalize(eye.z);
    view->camera.half_height = p.guest.real(camera, Camera::tangent);
    view->camera.half_width = p.guest.real(camera, Camera::horizontal_extent);
    view->camera.mirrored = p.guest.word(scene, Scene::mirrored) != 0;
    view->cut = p.guest.word(camera, Camera::cut) != 0;
    const auto usable = [](float v) { return std::isfinite(v) && v > 0.001f && v < 100; };
    if (!usable(view->camera.half_height) || !usable(view->camera.half_width) || !std::isfinite(dot(eye.origin, {1, 1, 1}))) return;
    view->reflection_at = eye.origin;
    view->backdrop = p.guest.word(scene, Scene::plain) != 1;
    for (int i = 0; i < 3; ++i) view->background[i] = float(MEM_BU(Scene::background + i, scene)) / 255;
    p.view = p.waiting[slot] = view;
    p.mod_files.refresh();

    const gpr data = p.track_data();
    if (inside(data, track::data_bytes) && p.guest.word(globals::track, track::loaded_course) >= 0) {
        if (const uint64_t shape = p.course_hash(); shape != p.course.shape) {
            p.course = {};
            p.make_course();
            p.course.shape = shape;
            if (const auto count = p.packs.take_counts(); count.found != 0)
                log(LogLevel::Info, "[wdc:textures] packs replace %u of the %u textures of this course\n", count.found, count.asked);
        } else {
            p.read_pictures(Parts::near_set, p.course.near, false);
        }
        if (p.course.model && !p.course.model->indices.empty() && globals::draw_track(rdram) != 0) {
            Draw draw;
            draw.model = p.course.model;
            draw.world = true;
            draw.changed.assign(p.course.near.changed.begin(), p.course.near.changed.end());
            view->draws.push_back(std::move(draw));
            view->draws.insert(view->draws.end(), p.course.props.begin(), p.course.props.end());
            vfx::counts.mod_props = std::max(vfx::counts.mod_props, uint32_t(p.course.props.size()));
        }
    }
    p.set_weather(scene);
    vfx::draw_marks(*view);
}
void Extractor::sky() { if (recording()) parts_->view->sky = parts_->course.sky; }
void Extractor::car(gpr car) { if (recording()) parts_->add_car(car); }
void Extractor::object(gpr object) { if (recording()) parts_->add_object(object); }
void Extractor::smoke(gpr smoke) { if (recording()) parts_->add_smoke(smoke); }
}
