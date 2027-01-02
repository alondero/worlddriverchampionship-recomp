// glTF models in the modern renderer: what becomes of a car's parts, and how
// they look on a real device. See render3d_bench.h.
#include "render3d_bench.h"
#include "glb_fixture.h"
#include "mod_manager.h"
#include "render3d_mods.h"
#include <chrono>
#include <numbers>
#include <thread>

namespace {
namespace fs = std::filesystem;
namespace mods = wdc::mods;
constexpr float pi = std::numbers::pi_v<float>;
constexpr float hubs[4][3] = {{1.3f, 0.8f, -0.2f}, {1.3f, -0.8f, -0.2f}, {-1.3f, 0.8f, -0.2f}, {-1.3f, -0.8f, -0.2f}};
constexpr int rings = 48, sides = 96; // of the ball

fs::path folder(const char* name) {
    const auto made = fs::temp_directory_path() / "wdc-render3d-gltf" / name;
    fs::remove_all(made);
    fs::create_directories(made);
    return made;
}
bool same(Vec3 a, Vec3 b, float by = 1e-3f) { return length(a - b) < by; }

// A smooth ball of `radius` metres whose picture goes around it once.
int ball(glb_fixture::Builder& b, float radius, int material) {
    std::vector<float> positions, normals, places;
    std::vector<uint32_t> corners;
    for (int r = 0; r <= rings; ++r)
        for (int s = 0; s <= sides; ++s) {
            const float down = pi * float(r) / rings, turn = 2 * pi * float(s) / sides;
            const float n[3] = {std::sin(down) * std::cos(turn), std::cos(down), -std::sin(down) * std::sin(turn)};
            for (float v : n) { positions.push_back(v * radius); normals.push_back(v); }
            places.push_back(float(s) / sides);
            places.push_back(float(r) / rings);
        }
    for (int r = 0; r < rings; ++r)
        for (int s = 0; s < sides; ++s) {
            const uint32_t a = uint32_t(r * (sides + 1) + s), c = a + sides + 1;
            corners.insert(corners.end(), {a, c, c + 1, a, c + 1, a + 1});
        }
    const int p = b.floats(positions, "VEC3", 3), n = b.floats(normals, "VEC3", 3), t = b.floats(places, "VEC2", 2);
    return b.mesh({{"attributes", {{"POSITION", p}, {"NORMAL", n}, {"TEXCOORD_0", t}}}, {"indices", b.accessor(b.view(corners), glb_fixture::UnsignedInt, "SCALAR", corners.size())}, {"material", material}});
}
int image(glb_fixture::Builder& b, std::array<uint8_t, 4> color) {
    b.root["images"].push_back({{"bufferView", b.view(glb_fixture::png(4, 4, color))}, {"mimeType", "image/png"}});
    b.root["textures"].push_back({{"source", b.root["images"].size() - 1}});
    return int(b.root["textures"].size()) - 1;
}
std::shared_ptr<const ModCar> load(const glb_fixture::Builder& b, const char* name) {
    const auto file = folder(name) / "car.glb";
    glb_fixture::write(file, b.glb());
    std::string problem;
    auto model = wdc::assets::load_model(file, problem);
    if (!model) { std::fprintf(stderr, "%s\n", problem.c_str()); return nullptr; }
    return make_mod_car(std::move(*model), hubs);
}
// Axes are turned by `roll` around the axle and `steer` around up; those on the right by half a turn first.
Pose wheel_pose(const Pose& body, int i, float steer, float roll) {
    const float c = std::cos(roll), s = std::sin(roll), cs = std::cos(steer), ss = std::sin(steer);
    Pose out{{c, 0, -s}, {0, 1, 0}, {s, 0, c}, {}};
    if (i & 1) out = Pose{{-1, 0, 0}, {0, -1, 0}, {0, 0, 1}, {}} * out;
    out = out * Pose{{cs, ss, 0}, {-ss, cs, 0}, {0, 0, 1}, {hubs[i][0], hubs[i][1], hubs[i][2]}};
    return out * body;
}

// Without a device's help: where the corners of wheels, calipers and the steering wheel come to lie.
bool parts(Bench&) {
    auto b = glb_fixture::car();
    const int square = b.square(0);
    b.root["materials"].push_back({{"name", "livery"}});
    b.root["materials"].push_back({{"emissiveFactor", {1, 0.1, 0.1}}});
    b.node({{"name", "caliper_fr"}, {"mesh", square}, {"translation", {-0.8, 0.3, 1.3}}, {"scale", {0.1, 0.1, 0.1}}});
    b.node({{"name", "taillight_l"}, {"mesh", b.square(2)}, {"translation", {0.5, 0.6, -2}}});
    b.node({{"name", "roof"}, {"mesh", b.square(1)}});
    b.node({{"name", "cockpit_interior"}, {"mesh", square}});
    b.node({{"name", "steering_wheel"}, {"mesh", square}, {"translation", {0.4, 0.9, 0.3}}, {"scale", {0.2, 0.2, 0.2}}});
    const auto car = load(b, "parts");
    if (!car || !car->body || !car->steering_wheel || !car->cockpit) return fail("parts are missing", 0);
    for (int i = 0; i < 4; ++i)
        if (!car->wheels[i] || car->wheels[i]->vertices.size() != 4 || bool(car->calipers[i]) != (i == 1)) return fail("a wheel or caliper", i);
    if (car->vertices != 4 * (4 + 4 + 1 + 1) || car->triangles != 20) return fail("vertices", double(car->vertices));
    const Model& body = *car->body;
    if (car->livery < 0 || size_t(car->livery) >= body.images.size()) return fail("the livery's picture", car->livery);
    int brakes = 0;
    for (const Range& r : body.ranges) brakes += body.materials[r.material].shines == Shines::Brakes && body.materials[r.material].emission.x > 4;
    if (brakes != 1) return fail("tail lights", brakes);

    // At rest every part is where the file has it, moved to the game's hubs.
    const Pose at = Pose{{0, 1, 0}, {-1, 0, 0}, {0, 0, 1}, {50, 20, 3}}; // the car looks along +y
    for (int i = 0; i < 4; ++i) {
        const Vec3 hub{hubs[i][0], hubs[i][1], hubs[i][2]};
        const Pose rest = wheel_pose(at, i, 0, 0);
        // glTF's (-1, -1, 0) * 0.3 is 0.3 m to the right and below.
        if (!same(rest.point(car->wheels[i]->vertices[0].position), at.point(hub + Vec3{0, -0.3f, -0.3f}))) return fail("a wheel at rest", i);
        // A quarter turn forward brings what is below to the back.
        const Pose rolled = wheel_pose(at, i, 0, pi / 2);
        if (!same(rolled.point(car->wheels[i]->vertices[0].position), at.point(hub + Vec3{-0.3f, -0.3f, 0}))) return fail("a wheel that rolls", i);
    }
    // A caliper follows the steering and not the rolling.
    for (float roll : {0.0f, 1.0f, 4.0f}) {
        const Pose caliper = caliper_pose(wheel_pose(at, 1, 0.3f, roll), at);
        const float c = std::cos(0.3f), s = std::sin(0.3f);
        const Vec3 to{0.1f * s, -0.1f * c, -0.1f};
        if (!same(caliper.point(car->calipers[1]->vertices[0].position), at.point(Vec3{hubs[1][0], hubs[1][1], hubs[1][2]} + to))) return fail("a caliper", roll);
        if (std::fabs(steer_angle(wheel_pose(at, 0, 0.3f, roll), at) - 0.3f) > 1e-4f) return fail("the steering's angle", roll);
    }
    // To the left the steering wheel's left side goes down. The first corner is right and below.
    const auto first = [&](float steer) { return steering_wheel_pose(*car, steer, at).point(car->steering_wheel->vertices[0].position); };
    const Vec3 middle = at.point(car->steering.origin), straight = first(0) - middle, left = first(0.05f) - middle;
    if (!same(straight, at.direction({0, -0.2f, -0.2f}))) return fail("the steering wheel at rest", length(straight));
    if (!(left.z > straight.z + 0.02f)) return fail("the steering wheel turns the wrong way", left.z - straight.z);

    // Without wheels only the body is there.
    glb_fixture::Builder bare;
    bare.node({{"mesh", bare.square()}});
    const auto plain_car = load(bare, "bare");
    return (plain_car && plain_car->body && !plain_car->wheels[0]) || fail("a car without wheels", 0);
}

// A ball with maps in place of a car: every triangle is drawn, and the light is that of its numbers.
bool car(Bench& bench) {
    const auto shade = [&](std::array<uint8_t, 4> normal, double metallic, size_t& triangles) {
        glb_fixture::Builder b;
        b.root["materials"] = {{{"pbrMetallicRoughness", {{"baseColorTexture", {{"index", image(b, {230, 40, 40, 255})}}}, {"metallicFactor", metallic}, {"roughnessFactor", 0.9}}},
            {"normalTexture", {{"index", image(b, normal)}}}}};
        b.node({{"name", "body"}, {"mesh", ball(b, 1, 0)}});
        const auto made = load(b, "ball");
        if (!made) return Picture{};
        triangles = made->triangles;
        View v = world({-4, 0, 0}, {0, 0, 0});
        v.weather.to_sun = {0, 0, 1};
        v.weather.sun = {3, 3, 3};
        v.weather.sky = v.weather.ground = {0.02f, 0.02f, 0.02f};
        v.weather.fog_density = 0;
        v.draws = {place(made->body, {0, 0, 0})};
        return bench.run(v, plain());
    };
    size_t triangles = 0;
    View v = world({-4, 0, 0}, {0, 0, 0});
    const Vec3 upper = normalize({-1, 0, 0.5f}), lower = normalize({-1, 0, -0.5f});
    const Picture flat = shade({128, 128, 255, 255}, 0, triangles);
    if (flat.pixels.empty() || triangles != size_t(rings) * sides * 2) return fail("triangles of the file", double(triangles));
    if (bench.statistics().triangles < triangles) return fail("triangles drawn", bench.statistics().triangles);
    const Vec3 lit = flat.near(v, upper), dark = flat.near(v, lower);
    if (!(lit.x > lit.y * 5)) return fail("the picture's red", lit.x / lit.y);
    // Lambert: albedo * sun * cosine.
    const float expected = linear({230.0f / 255, 0, 0}).x * 3 * upper.z;
    if (std::fabs(lit.x - std::min(expected, 1.0f)) > 0.2f) return fail("light of the lit side", lit.x);
    if (!(light(dark) < light(lit) * 0.15f)) return fail("the far side is lit", light(dark));
    // A map whose normals lean up the picture turns the surface to the sun above, in glTF's direction.
    const Picture up = shade({128, 218, 218, 255}, 0, triangles), down = shade({128, 38, 218, 255}, 0, triangles);
    const Vec3 middle{-1, 0, 0};
    const float a = light(up.near(v, middle)), c = light(flat.near(v, middle)), e = light(down.near(v, middle));
    if (!(a > c * 1.5f && c > e)) return fail("the normal map leans the wrong way", a / c);
    const Picture metal = shade({128, 128, 255, 255}, 1, triangles);
    return light(metal.near(v, upper)) < light(lit) * 0.8f || fail("metal is as bright as paint", light(metal.near(v, upper)));
}

// Leaves are cut where the file says, and vertex colors count.
bool prop(Bench& bench) {
    glb_fixture::Builder b;
    b.root["materials"] = {{{"alphaMode", "MASK"}, {"alphaCutoff", 0.3}, {"doubleSided", true}, {"pbrMetallicRoughness", {{"baseColorTexture", {{"index", image(b, {40, 200, 40, 100})}}}, {"metallicFactor", 0}}}},
        {{"alphaMode", "MASK"}, {"alphaCutoff", 0.5}, {"pbrMetallicRoughness", {{"baseColorTexture", {{"index", image(b, {40, 200, 40, 100})}}}, {"metallicFactor", 0}}}}};
    b.node({{"mesh", b.square(0)}, {"translation", {2, 0, 0}}});
    b.node({{"mesh", b.square(1)}, {"translation", {-2, 0, 0}}});
    const auto file = folder("prop") / "tree.glb";
    glb_fixture::write(file, b.glb());
    std::string problem;
    const auto model = wdc::assets::load_model(file, problem);
    if (!model) return fail(problem.c_str(), 0);
    View v = world({8, 0, 0}, {0, 0, 0}); // the squares face +x
    v.weather.to_sun = normalize({1, 0, 0.3f});
    v.weather.fog_density = 0;
    v.draws = {place(make_mod_prop(*model), {0, 0, 0})};
    v.draws[0].world = true;
    const Picture seen = bench.run(v, plain(), {0, 0, 0, 1});
    v.draws.clear();
    const Picture empty = bench.run(v, plain(), {0, 0, 0, 1});
    const auto change = [&](Vec3 at) { return length(seen.near(v, at) - empty.near(v, at)); };
    if (change({0, 2, 0}) < 0.02f) return fail("what is above the cut is gone", change({0, 2, 0}));
    return change({0, -2, 0}) < 0.005f || fail("what is below the cut is there", change({0, -2, 0}));
}

// The mods' files load behind the game's back, and a broken one gives way to the next.
bool files(Bench&) {
    const auto data = folder("data");
    const auto mod = [&](const char* name, const std::vector<uint8_t>& bytes) {
        const auto at = data / "mods" / name;
        glb_fixture::write(at / "car.glb", bytes);
        glb_fixture::write(at / "red.png", glb_fixture::png(2, 2, {255, 0, 0, 255}));
        glb_fixture::write(at / "mod.json", std::string("{\"schema\":1,\"id\":\"") + name + "\",\"name\":\"" + name +
            "\",\"version\":\"1.0\",\"provides\":{\"cars\":{\"3\":\"car.glb\"},\"liveries\":[{\"car\":3,\"image\":\"red.png\"}]}}");
    };
    mod("a-broken", {1, 2, 3});
    mod("b-good", glb_fixture::car().glb());
    mods::open(data, "1.0");
    ModFiles all;
    std::shared_ptr<const ModCar> car;
    ImageRef livery;
    for (int i = 0; i < 1000 && !(car && livery); ++i) {
        all.refresh();
        car = all.car(3, hubs);
        livery = all.livery(3, 1);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    if (!car || car->vertices != 20) return fail("the good mod's car", car ? double(car->vertices) : 0);
    if (!livery || livery->pixels[0] != 255 || livery->pixels[1] != 0) return fail("its livery", 0);
    if (all.car(4, hubs)) return fail("a car that no mod has", 4);
    mods::set_enabled("b-good", false);
    all.refresh();
    return !all.car(3, hubs) || fail("the car of a mod that is off", 3);
}
}

int main(int argc, char** argv) {
    const Case cases[] = {{"parts", parts}, {"car", car}, {"prop", prop}, {"files", files}};
    return run_case(cases, argc, argv);
}
