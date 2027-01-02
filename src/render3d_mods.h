#pragma once
#include "asset_mesh_loader.h"
#include "render3d_types.h"
#include <filesystem>
#include <memory>

// Models of mods (src/mod_manager.h) for the native renderer. They are only
// pictures: nothing here reads or writes guest memory, and a race is the same
// with them. docs/modding.md tells modders what becomes of their files.
namespace wdc::render3d {

// A car. Each part has the axes of the car: x forward, y left, z up, metres.
struct ModCar {
    ModelRef body;                          // all that stands still, its lamps too
    std::array<ModelRef, 4> wheels, calipers; // around their hub, null without one. Those on the right are turned by half, as layout::Car::wheels has them
    ModelRef steering_wheel;                // around `steering.origin`, turned with the wheel straight
    Pose steering;                          // its x axis is what it turns around, pointing ahead
    Vec3 eye;                               // where a driver looks from
    bool cockpit = false;                   // there is something to see inside
    Vec3 pipe;                              // the lowest rear edge, for flames
    int32_t livery = -1;                    // the picture of `body` that a livery takes the place of
    size_t vertices = 0, triangles = 0;
};
// `hubs`: of the game's car, metres, front left to rear right.
std::shared_ptr<const ModCar> make_mod_car(assets::Model model, const float (&hubs)[4][3]);
ModelRef make_mod_prop(const assets::Model& model);
ImageRef make_mod_picture(const assets::Image& image);

// How a car's parts stand. `wheel` is the game's pose of a wheel, rolled.
Pose caliper_pose(const Pose& wheel, const Pose& body);
// From the front left wheel's pose: radians, positive to the left.
float steer_angle(const Pose& wheel, const Pose& body);
Pose steering_wheel_pose(const ModCar& car, float steer, const Pose& body);

// Loads files behind the game's back and remembers them. Game thread. A file
// that cannot be used is reported to src/mod_manager.h, which then names another.
class ModFiles {
public:
    ModFiles();
    ~ModFiles();
    void refresh();                         // once a view: looks at the mods again after a change
    // Null while the file loads and when no mod has this car.
    std::shared_ptr<const ModCar> car(int id, const float (&hubs)[4][3]);
    ImageRef livery(int id, int paint);     // null like `car`
    // Waits for the file; for the time when a course loads. Null if it cannot be used.
    ModelRef prop(const std::filesystem::path& file);
    void forget();

private:
    struct Parts;
    std::unique_ptr<Parts> parts_;
};
}
