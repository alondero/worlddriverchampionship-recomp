#pragma once
#include "render3d_types.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <vector>

// What the modern renderer shows beside the game's own smoke: sparks, spray,
// exhaust flames, hot brakes and tire marks that stay. Without the game and
// without a GPU; src/game_vfx.h connects it to both. Metres, seconds, z up.
// It has its own random numbers, and nothing of it reaches the race.
namespace wdc::vfx {
using render3d::Vec3;

enum class Kind : uint8_t { Spark, Spray, Flame };
struct Particle {
    Vec3 position, velocity;
    float age = 0, life = 1, size = 0.01f;
    float floor = -1e9f;     // where a spark bounces
    float strength = 1;
    Kind kind = Kind::Spark;
    int8_t car = -1;         // a flame's place is in this car's axes
};

// Never holds more than `capacity`: a new one takes an old one's place.
class Particles {
public:
    static constexpr size_t capacity = 6000;
    void add(const Particle& particle);
    void step(float seconds);
    void clear() { all_.clear(); }
    std::span<const Particle> all() const { return all_; }
private:
    std::vector<Particle> all_;
    size_t next_ = 0;
};

class Random {
public:
    float operator()() { state_ = state_ * 1664525u + 1013904223u; return float(state_ >> 8) / 16777216.0f; } // 0 to 1
    float between(float low, float high) { return low + (high - low) * (*this)(); }
private:
    uint32_t state_ = 0x2F6E2B1;
};

// Something hard touched at `point`. `sliding` is the velocity along it, `normal`
// points away from it, and `closing` is how fast they met.
struct Hit { Vec3 point, normal, sliding; float closing = 0, floor = -1e9f; };
int spark(Particles& particles, Random& random, const Hit& hit); // how many it gave

// The temperature of a brake disc's face, which is what glows: 1.2 kg of iron
// that braking heats by torque times turning speed and moving air cools. A wheel
// that is locked heats its tire instead.
class Rotor {
public:
    void advance(float watts, float metres_per_second, float seconds);
    float celsius() const { return celsius_; }
    float glow() const;      // 0 below 430, 1 from 780 degrees on
private:
    float celsius_ = 30;
};

// Notices when unburnt fuel lights in the exhaust: on leaving the accelerator or a
// gear at high revolutions, and at the limiter.
class Exhaust {
public:
    // `revolutions` 0 to 1 where the next gear is due; `limited` at the limiter. Returns how strong a pop there is, 0 for none.
    float advance(float revolutions, int gear, float throttle, bool limited, float seconds);
private:
    float revolutions_ = 0, throttle_ = 0, wait_ = 0, armed_ = 0;
    int gear_ = 0;
};

// The marks of the whole race. A ring of blocks: when all are in use, the oldest
// block goes. 2048 strips of 24 pieces fit, 49,152 pieces.
class Marks {
public:
    struct Edge { Vec3 left, right; float strength = 0; }; // 0 to 1
    struct Piece { Edge from, to; uint8_t ground = 0; };
    static constexpr size_t block_pieces = 512, blocks = 96;
    struct Block { std::vector<Piece> pieces; uint64_t revision = 0; };
    // A wheel's mark goes on to `to`. `stretch` moves the end of its newest piece,
    // if that is still there; otherwise a new one starts at `from`. `joined` says that
    // the mark goes on from that wheel's last piece.
    void add(int wheel, const Edge& from, const Edge& to, uint8_t ground, bool stretch, bool joined);
    // Forgets every piece from number `count` on, as far as they are still there.
    void take_back(int64_t count);
    int64_t count() const { return count_; }       // pieces ever
    size_t newest_block() const { return size_t(std::max<int64_t>(count_ - 1, 0) / int64_t(block_pieces)) % blocks; }
    void clear();
    size_t pieces() const;
    uint64_t strips() const { return strips_; } // since the last clear
    std::span<const Block> all() const { return blocks_; }
private:
    static constexpr int wheels = 32;
    std::vector<Block> blocks_ = std::vector<Block>(blocks);
    std::array<int64_t, wheels> open_ = [] { std::array<int64_t, wheels> none; none.fill(-1); return none; }();
    int64_t count_ = 0;      // pieces ever, the number of the next one
    uint64_t strips_ = 0, revision_ = 0;
};
}
