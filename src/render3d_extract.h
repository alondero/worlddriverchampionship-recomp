#pragma once
#include "render3d_types.h"
#include "recomp.h"
#include <functional>

// Reads the game's world out of guest memory for the native renderer. Game
// thread only, between the two passes of src/game_scene_draw.cpp, when the
// poses of the picture are in place. It reads and never writes guest memory,
// so a race is the same with it. Every address and count is checked first;
// what is not valid is left out of the picture.
namespace wdc::render3d {

class Extractor {
public:
    Extractor();
    ~Extractor();
    // Once before `begin`: whether texture packs count. A change makes every picture again.
    void use_texture_packs(bool wanted);
    // Starts a view of the scene at `scene` (layout::Scene) with its camera,
    // weather and course. `seconds`: a clock for what moves by itself.
    void begin(const uint8_t* rdram, gpr scene, float seconds);
    bool recording() const;
    void car(gpr car);           // layout::Car
    void object(gpr object);     // track::CourseObject
    void smoke(gpr smoke);       // layout::Smoke
    void sky();
    View& view();                // what is being made; for effects of other sources
    // Takes the view of `scene`. The game queues every scene, mirrors and the other player's
    // too, before it draws the first: each waits here for its own.
    ViewRef finish(gpr scene);
    void forget();               // all models, as when the option is turned off

private:
    struct Parts;
    std::unique_ptr<Parts> parts_;
};
}
