#pragma once
#include "render3d_types.h"
#include <vector>

// Falling rain around a viewer. No game, no GPU.
namespace wdc::vfx {
// How high the course reaches over each square of the ground, so that it does not
// rain in tunnels and under bridges.
class Cover {
public:
    void begin(render3d::Vec3 low, render3d::Vec3 high); // what will be added lies between these
    void add(render3d::Vec3 a, render3d::Vec3 b, render3d::Vec3 c);
    bool dry(render3d::Vec3 place) const;                // something is above it
private:
    float x_ = 0, y_ = 0, cell_ = 2;
    int width_ = 0, height_ = 0;
    std::vector<float> top_;
};
// Streaks for the view, which has its camera, weather and seconds. The drops keep their
// places in the world while the viewer moves. `moving` is the viewer's velocity.
void rain(render3d::View& view, const Cover& cover, render3d::Vec3 moving);
}
