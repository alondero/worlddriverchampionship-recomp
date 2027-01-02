#include "vfx_particles.h"
#include <algorithm>

namespace wdc::vfx {
using render3d::normalize;
namespace {
constexpr float gravity = 9.81f;
}

void Particles::add(const Particle& particle) {
    if (!std::isfinite(particle.position.x + particle.position.y + particle.position.z + particle.velocity.x + particle.velocity.y + particle.velocity.z)) return;
    if (all_.size() < capacity) { all_.push_back(particle); return; }
    next_ %= capacity;
    all_[next_++] = particle;
}

void Particles::step(float seconds) {
    for (size_t i = 0; i < all_.size();) {
        Particle& p = all_[i];
        p.age += seconds;
        if (p.age >= p.life) {
            p = all_.back();
            all_.pop_back();
            continue;
        }
        if (p.kind == Kind::Spark) p.velocity.z -= gravity * seconds;
        else if (p.kind == Kind::Spray) {
            p.velocity = p.velocity * std::exp(-2.2f * seconds);
            p.velocity.z -= 1.2f * seconds;
        }
        // A flame's place is beside its pipe, which moves: draw_flames goes from there by its age.
        if (p.kind != Kind::Flame) p.position = p.position + p.velocity * seconds;
        if (p.kind == Kind::Spark && p.position.z < p.floor) {
            p.position.z = p.floor;
            p.velocity = {p.velocity.x * 0.7f, p.velocity.y * 0.7f, -p.velocity.z * 0.4f};
        }
        ++i;
    }
}

int spark(Particles& particles, Random& random, const Hit& hit) {
    const float sliding = render3d::length(hit.sliding), closing = std::abs(hit.closing);
    if (closing < 1.2f && sliding < 6) return 0;
    const int count = int(std::clamp(closing * 2.5f + sliding * 0.3f, 4.0f, 48.0f));
    const Vec3 out = normalize(hit.normal, {0, 0, 1});
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.position = hit.point + Vec3{random.between(-0.1f, 0.1f), random.between(-0.1f, 0.1f), random.between(-0.15f, 0.25f)};
        const float spread = 1.5f + 0.12f * (sliding + closing);
        p.velocity = hit.sliding * random.between(0.35f, 0.95f) + out * random.between(0.2f, 2.0f + closing * 0.25f) +
            Vec3{random.between(-spread, spread), random.between(-spread, spread), random.between(0, spread * 1.4f)};
        p.life = random.between(0.25f, 0.95f);
        p.size = random.between(0.006f, 0.014f);
        p.strength = random.between(0.5f, 1);
        p.floor = hit.floor;
        particles.add(p);
    }
    return count;
}

void Rotor::advance(float watts, float metres_per_second, float seconds) {
    constexpr float air = 25, heat_capacity = 1.2f * 460; // J/K
    const float cooling = 14 + 3.2f * std::abs(metres_per_second); // W/K
    // Exact for constant power, so that no step is too long for it.
    const float settles = air + std::max(watts, 0.0f) / cooling;
    celsius_ = settles + (celsius_ - settles) * std::exp(-cooling / heat_capacity * seconds);
    celsius_ = std::clamp(celsius_, air, 1100.0f);
}
float Rotor::glow() const { return std::clamp((celsius_ - 430) / 350, 0.0f, 1.0f); }

float Exhaust::advance(float revolutions, int gear, float throttle, bool limited, float seconds) {
    wait_ = std::max(wait_ - seconds, 0.0f);
    armed_ = std::max(armed_ - seconds, 0.0f);
    float pop = 0;
    if (gear < gear_ && gear >= 0 && revolutions > 0.6f) pop = 0.6f + 0.4f * revolutions;   // down
    else if (gear > gear_ && gear_ >= 0 && revolutions_ > 0.85f) pop = 0.55f;                // up
    else if (throttle < 0.2f && throttle_ > 0.8f && revolutions > 0.8f) { pop = 0.7f; armed_ = 0.5f; }
    else if (throttle > 0.8f && limited) pop = 0.45f;                           // at the limiter
    else if (armed_ > 0 && throttle < 0.2f) pop = 0.35f;                                      // it crackles for a while
    gear_ = gear;
    revolutions_ = revolutions;
    throttle_ = throttle;
    if (pop == 0 || wait_ > 0) return 0;
    wait_ = 0.13f;
    return pop;
}

void Marks::add(int wheel, const Edge& from, const Edge& to, uint8_t ground, bool stretch, bool joined) {
    if (wheel < 0 || wheel >= wheels) return;
    constexpr int64_t most = int64_t(block_pieces * blocks);
    int64_t& open = open_[size_t(wheel)];
    const auto block = [&](int64_t number) -> Block& { return blocks_[size_t(number / int64_t(block_pieces)) % blocks]; };
    // A block is emptied as a whole before it is used again.
    const int64_t oldest = count_ == 0 ? 0 : ((count_ - 1) / int64_t(block_pieces) + 1) * int64_t(block_pieces) - most;
    if (stretch && open >= 0 && open >= oldest) {
        Block& b = block(open);
        Piece& piece = b.pieces[size_t(open % int64_t(block_pieces))];
        if (piece.ground == ground) {
            piece.to = to;
            b.revision = ++revision_;
            return;
        }
    }
    if (!joined || open < 0) ++strips_;
    open = count_++;
    Block& b = block(open);
    if (open % int64_t(block_pieces) == 0) b.pieces.clear();
    b.pieces.push_back({from, to, ground});
    b.revision = ++revision_;
}
void Marks::take_back(int64_t count) {
    while (count_ > std::max<int64_t>(count, 0)) {
        Block& b = blocks_[size_t((count_ - 1) / int64_t(block_pieces)) % blocks];
        if (b.pieces.size() != size_t((count_ - 1) % int64_t(block_pieces)) + 1) break; // older ones are gone
        b.pieces.pop_back();
        b.revision = ++revision_;
        --count_;
    }
    open_.fill(-1);
}
void Marks::clear() {
    for (Block& b : blocks_) { b.pieces.clear(); b.revision = ++revision_; }
    open_.fill(-1);
    count_ = 0;
    strips_ = 0;
}
size_t Marks::pieces() const {
    size_t sum = 0;
    for (const Block& b : blocks_) sum += b.pieces.size();
    return sum;
}
}
