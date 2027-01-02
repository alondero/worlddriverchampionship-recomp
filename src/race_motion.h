#pragma once
#include "render_pose.h"
#include <cstdint>
#include <utility>
#include <vector>

namespace wdc::render {
// Rotates a wheel from one sample to the next. Between two samples it can turn
// by nearly a whole turn, so it follows the way the car moved, not the shorter
// way round. `up` is the car's, `moved` what its body moved. Host-only.
bool interpolate_wheel(const Pose& previous, const Pose& current, const double up[3], const double moved[3],
                       double share, Pose& result);

// Shows a race between its last two input samples. The race itself is only ever
// at a sample: `place` puts cars, cameras, wheels, shadows, smoke, fresh tire
// marks and the fade where they were at that moment, for one drawing, and
// `restore` puts back every word it changed. So nothing that a picture shows
// reaches the simulation, sound or a replay.
//
// Game thread, on live RDRAM. All fields are game-owned at fixed USA addresses
// or in the race's car, scene and smoke records; race_motion.cpp states each
// one's type and unit. What cannot be followed, such as a camera cut, a new car
// or a record outside RDRAM, is shown as it is at the later sample.
class RaceMotion {
public:
    // Before a sample is taken: the state the next pictures come from.
    void remember(const uint8_t* rdram);
    // Forgets it: after a restart, a loaded state or a change of rate.
    void forget() {
        before_.valid = false;
        for (Shift& shift : shifts_) shift = {};
    }
    // `share` of the last sample is shown, above 0 and up to 1.
    void place(uint8_t* rdram, double share);
    void restore(uint8_t* rdram);
    // Shows a car, and the view that follows it, this far from where the race has it:
    // metres, and radians to the left. An online race (src/game_netplay.cpp) finds out
    // later where a car really went; so the picture goes there over some samples and
    // does not jump. Adds to what is left of an earlier one. Too far is not shown.
    void shift(uint32_t car, const double by[3], double turn);
    // Keeps this share of every shift, once for each sample.
    void settle(double kept);
    double shifted(uint32_t car) const; // metres
    bool placed() const { return !undo_.empty(); }

private:
    struct View {
        uint32_t camera = 0, kind = 0, look_back = 0, car = 0;
        Pose pose{};
        int32_t travelled = 0;
        float lens[8]{};
    };
    struct Mark {
        uint32_t strip = 0, vertices = 0;
        int16_t end[2][3]{};
    };
    struct Car {
        uint32_t model = 0, ground = 0;
        Pose body{}, wheels[4]{};
        float normal[3]{}, point[3]{}, contacts[4][3]{}, revolutions = 0;
        Mark marks[4];
        uint32_t smoke = 0;
        int32_t smoke_origin[3]{};
        std::vector<int16_t> puffs;   // x, y, z, size
        std::vector<uint8_t> ages;
    };
    struct State {
        bool valid = false;
        uint32_t mode = 0;
        int32_t fade = 0;
        std::vector<View> views;
        std::vector<Car> cars;
    };
    struct Shift {
        double by[3]{}, turn = 0;
        bool any() const { return by[0] != 0 || by[1] != 0 || by[2] != 0 || turn != 0; }
    };
    static constexpr uint32_t most_shifts = 8;
    void capture(const uint8_t* rdram, State& state) const;
    void write(uint8_t* rdram, uint32_t address, uint32_t value);
    void write(uint8_t* rdram, uint32_t address, float value);
    void write_half(uint8_t* rdram, uint32_t address, int32_t value);
    void write_pose(uint8_t* rdram, uint32_t address, const Pose& pose);
    void place_car(uint8_t* rdram, uint32_t car, const Car& before, const Car& now, double share, double back[3]);
    void place_smoke(uint8_t* rdram, const Car& before, const Car& now, double share, const double back[3]);

    State before_, now_;
    Shift shifts_[most_shifts];       // by car
    std::vector<std::pair<uint32_t, uint32_t>> undo_; // address, word
};
}
