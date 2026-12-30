#include "game_camera_modern.h"
#include "car_dynamics.h"
#include "game_cheats.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "race_globals.h"
#include <bit>
#include <cstring>

namespace wdc::camera::modern {
namespace {
using layout::Camera, layout::Car, layout::ChaseCamera, layout::Matrix, layout::Scene;
namespace physics = wdc::dynamics;
using guest::ram, guest::ram_bytes;

enum View : uint32_t { bonnet_with_mirror, bonnet, in_mirror, chasing };
constexpr uint32_t first_demonstration = 10; // race kinds from here on are no races
constexpr uint32_t most_cars = 16;

bool readable(uint32_t address, uint32_t bytes) {
    return address >= ram && !(address & 3) && address - ram <= ram_bytes - bytes;
}
uint32_t word(const uint8_t* rdram, uint32_t address) { return render::race::word(rdram, address); }
float real(const uint8_t* rdram, uint32_t address) { return std::bit_cast<float>(word(rdram, address)); }

struct Vector {
    float x = 0, y = 0, z = 0;
    Vector operator+(Vector b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vector operator-(Vector b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vector operator*(float s) const { return {x * s, y * s, z * s}; }
};
Vector vector_at(const uint8_t* rdram, uint32_t address) {
    return {real(rdram, address), real(rdram, address + 4), real(rdram, address + 8)};
}
bool finite(Vector v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
// Right-handed about a unit axis.
Vector turn(Vector v, Vector axis, float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    const float along = (v.x * axis.x + v.y * axis.y + v.z * axis.z) * (1 - c);
    const Vector cross{axis.y * v.z - axis.z * v.y, axis.z * v.x - axis.x * v.z, axis.x * v.y - axis.y * v.x};
    return v * c + cross * s + axis * along;
}
constexpr Vector world_up{0, 0, 1};

struct Pose {
    Vector forward, left, up, position;
    void yaw(float angle) { for (Vector* row : {&forward, &left, &up}) *row = turn(*row, world_up, angle); }
    void pitch(float raise) { for (Vector* row : {&forward, &up}) *row = turn(*row, left, -raise); }
    void roll(float to_left) { for (Vector* row : {&left, &up}) *row = turn(*row, forward, -to_left); }
};

uint32_t car_number(uint32_t car) {
    const uint32_t offset = car - globals::cars.address;
    return car < globals::cars.address || offset % Car::bytes != 0 ? most_cars : offset / uint32_t(Car::bytes);
}
bool in_race(const uint8_t* rdram) {
    return word(rdram, globals::next_race_kind.address) < first_demonstration && word(rdram, globals::cars_simulated.address) != 0;
}
// A scene that shows a person's drive from the car or from behind it.
bool drives(uint8_t* rdram, uint32_t scene) {
    const int32_t kind = int32_t(word(rdram, scene + Scene::view_kind));
    return word(rdram, scene + Scene::secondary) == 0 && kind >= 0 && kind <= int32_t(chasing) && kind != int32_t(in_mirror) &&
        cheats::camera_mode(rdram, uint64_t(int64_t(int32_t(scene))), int32_t(word(rdram, scene + Scene::camera_mode))) == layout::follows_car &&
        !cheats::enabled(cheats::Cheat::TopDown) && car_number(word(rdram, scene + Scene::car)) < most_cars;
}

// How far along from `from` to `to`, seen from above, the first wall near the
// car stands; 1 without one. The ring is the one the car itself is tested with.
float clear_share(const uint8_t* rdram, uint32_t car, Vector from, Vector to) {
    const uint32_t body = car + Car::physics;
    const uint32_t end = word(rdram, body + physics::contact_end);
    uint32_t i = word(rdram, body + physics::contact_first);
    if (i >= uint32_t(physics::contact_capacity) || end >= uint32_t(physics::contact_capacity)) return 1;
    float share = 1;
    const float x = to.x - from.x, y = to.y - from.y;
    for (; i != end; i = (i + 1) % physics::contact_capacity) {
        const uint32_t wall = body + physics::contacts + i * physics::contact_bytes;
        const Vector a = vector_at(rdram, wall + physics::Wall::start), b = vector_at(rdram, wall + physics::Wall::end);
        const float wx = b.x - a.x, wy = b.y - a.y, across = x * wy - y * wx;
        if (!(std::fabs(across) > 1e-6f)) continue;
        const float t = ((a.x - from.x) * wy - (a.y - from.y) * wx) / across;
        const float u = ((a.x - from.x) * y - (a.y - from.y) * x) / across;
        if (t >= 0 && u >= 0 && u <= 1) share = std::min(share, t);
    }
    return share;
}
}

Feel blend(const Feel& a, const Feel& b, float share) {
    const auto mix = [&](float from, float to) { return from + (to - from) * share; };
    return {mix(a.speed_share, b.speed_share), mix(a.lean, b.lean), mix(a.shake_pitch, b.shake_pitch),
        mix(a.shake_roll, b.shake_roll), mix(a.shake_rise, b.shake_rise), mix(a.reach, b.reach)};
}

void Body::advance(const Motion& motion, float seconds) {
    const auto follow = [&](float& value, float wanted, float per_second) {
        if (std::isfinite(wanted)) value += (wanted - value) * (1 - std::exp(-per_second * seconds));
    };
    follow(feel_.speed_share, speed_share(motion.speed), 3.0f);
    follow(feel_.lean, std::clamp(motion.yaw_rate * motion.speed / 14.0f, -1.0f, 1.0f), 4.0f);
    if (motion.wall_impact > 1.0f) {
        const float hit = std::min(motion.wall_impact / 15.0f, 1.0f);
        pitch_.push(-28.0f * hit);
        roll_.push(18.0f * hit * motion.roll_side);
        rise_.push(16.0f * hit);
    }
    // Kerbs and crests. Ordinary road moves the wheels less than this.
    if (constexpr float road = 0.012f; motion.jolt > road) {
        const float bump = std::min((motion.jolt - road) / 0.08f, 1.0f);
        pitch_.push(-9.0f * bump);
        roll_.push(12.0f * bump * motion.roll_side);
        rise_.push(14.0f * bump);
    }
    const auto shake = [&](Spring& spring, float& value) {
        spring.advance(seconds);
        value = std::clamp(spring.at, -1.0f, 1.0f);
    };
    shake(pitch_, feel_.shake_pitch);
    shake(roll_, feel_.shake_roll);
    shake(rise_, feel_.shake_rise);
}
// In at once when a wall comes between, and slowly out again.
void Body::set_reach(float wanted) {
    feel_.reach = wanted < feel_.reach ? wanted : feel_.reach + (wanted - feel_.reach) * 0.08f;
}
void Body::settle(const Motion& motion) {
    *this = {};
    feel_.speed_share = speed_share(motion.speed);
}

void Views::forget() {
    for (Player& player : players_) player = {};
}

void Views::sample(uint8_t* rdram, float seconds) {
    if (!in_race(rdram)) return forget();
    const int32_t steps = int32_t(word(rdram, globals::race_steps.address));
    const uint32_t people = std::min(word(rdram, globals::scene_count.address) / 2, 2u);
    const Tuning tuning = chosen();
    for (uint32_t i = 0; i < people; ++i) {
        const uint32_t scene = globals::scenes.address + i * 2 * Scene::bytes, car = word(rdram, scene + Scene::car);
        Player& player = players_[i];
        if (car_number(car) >= most_cars) {
            player = {};
            continue;
        }
        if (player.steps == steps) {               // held: nothing moved
            player.before = player.now;
            continue;
        }
        const uint32_t body = car + Car::physics;
        Motion motion{real(rdram, car + Car::speed), real(rdram, body + physics::angular_velocity + layout::Vec3::z),
            real(rdram, body + physics::wall_impact), 0, 1};
        float side = 0;
        for (int wheel = 0; wheel < physics::wheels; ++wheel) {
            const float now = real(rdram, body + physics::compression + wheel * 4), moved = std::fabs(now - player.compression[wheel]);
            if (moved > motion.jolt) motion.jolt = moved;
            side += wheel & 1 ? -moved : moved;
            player.compression[wheel] = now;
        }
        if (side < 0) motion.roll_side = -1;
        const uint32_t camera = word(rdram, scene + Scene::active_camera); // 0 until the scene has a view
        const bool looks = camera >= guest::ram && camera - guest::ram <= guest::ram_bytes - Camera::bytes;
        const bool continues = looks && player.settled && player.car == car && player.steps + 1 == steps &&
            word(rdram, camera + Camera::cut) == 0;
        player.car = car;
        player.steps = steps;
        if (!continues) {
            player.body.settle(motion);
            player.settled = true;
            player.before = player.now = player.body.feel();
            continue;
        }
        player.body.advance(motion, seconds);
        if (tuning.chase_distance > 100) {
            const uint32_t chase = scene + Scene::chase_camera;
            const Vector target = vector_at(rdram, car + Car::position), at = vector_at(rdram, chase + Camera::position);
            const float scale = float(tuning.chase_distance) * 0.01f;
            const float clear = clear_share(rdram, car, target, target + (at - target) * scale) * scale - 0.05f;
            player.body.set_reach(std::clamp((clear - 1) / (scale - 1), 0.0f, 1.0f));
        }
        player.before = player.now;
        player.now = player.body.feel();
    }
}

void Views::write(uint8_t* rdram, uint32_t address, uint32_t value) {
    const uint32_t old = word(rdram, address);
    if (old == value) return;
    undo_.emplace_back(address, old);
    std::memcpy(rdram + (address - ram), &value, sizeof(value));
}
void Views::write(uint8_t* rdram, uint32_t address, float value) { write(rdram, address, std::bit_cast<uint32_t>(value)); }

// All of a camera's lens words agree, so culling and projection do too.
// camera_setup_projection writes the picture's horizontal extent while it draws.
void Views::set_lens(uint8_t* rdram, uint32_t camera, float angle) {
    if (!std::isfinite(angle)) return;
    const float half = std::clamp(angle, narrowest, widest), sine = std::sin(half), cosine = std::cos(half);
    undo_.emplace_back(camera + Camera::horizontal_extent, word(rdram, camera + Camera::horizontal_extent));
    write(rdram, camera + Camera::half_angle, half);
    write(rdram, camera + Camera::sine, sine);
    write(rdram, camera + Camera::cosine, cosine);
    write(rdram, camera + Camera::tangent, sine / cosine);
    write(rdram, camera + Camera::cotangent, cosine / sine);
}

void Views::place(uint8_t* rdram, const Tuning& t, uint32_t scene, const Feel& feel) {
    const uint32_t camera = word(rdram, scene + Scene::active_camera), car = word(rdram, scene + Scene::car);
    if (!readable(camera, Camera::bytes)) return;
    const bool behind = word(rdram, scene + Scene::view_kind) == chasing;
    const bool looks_back = word(rdram, scene + Scene::look_back) != 0;
    if (t.fov_offset != 0 || t.speed_fov != 0) {
        const float authored = real(rdram, camera + Camera::set_angle);
        set_lens(rdram, camera, view_angle(t, authored, feel.speed_share) * real(rdram, camera + Camera::lens));
    }

    Pose pose{vector_at(rdram, camera + Camera::forward), vector_at(rdram, camera + Camera::left),
        vector_at(rdram, camera + Camera::up), vector_at(rdram, camera + Camera::position)};
    bool moved = false;
    if (behind) {
        const Vector body = vector_at(rdram, car + Car::position), ahead = vector_at(rdram, car + Car::forward);
        const Vector target = body + world_up * real(rdram, camera + ChaseCamera::look_height);
        Vector away = pose.position - target;
        const auto elevation = [](Vector v) { return std::atan2(v.z, std::max(std::hypot(v.x, v.y), 0.1f)); };
        if (t.chase_stiffness != 100 && real(rdram, camera + ChaseCamera::turn) == 0) {
            // The ROM closes a quarter of the angle in a sample. In a steady
            // turn a blend of k trails by (1 - k) / k samples of turning.
            const float k = 0.25f * float(t.chase_stiffness) * 0.01f, ratio = (1 - k) / k / 3.0f;
            const float trail = std::atan2(-away.x * ahead.y + away.y * ahead.x, -away.x * ahead.x - away.y * ahead.y);
            const float extra = std::clamp(trail * (1 - ratio), -60 * degree, 60 * degree);
            away = turn(away, world_up, extra);
            pose.yaw(extra);
            moved = true;
        }
        if (t.chase_distance != 100 || t.chase_height != 0 || t.chase_pitch != 0) {
            const float before = elevation(away), scale = float(t.chase_distance) * 0.01f;
            away = away * (scale > 1 ? 1 + (scale - 1) * feel.reach : scale);
            away.z = std::max(away.z + float(t.chase_height) * 0.01f, -0.35f); // stays off the road
            pose.pitch(before - elevation(away) + float(t.chase_pitch) * degree);
            moved = true;
        }
        pose.position = target + away;
    }
    const float strength = behind ? 1.0f : 0.45f;
    if (t.sway != 0 && !looks_back) {
        const float lean = feel.lean * float(t.sway) * 0.01f * strength;
        if (behind) pose.position = pose.position - pose.left * (0.55f * lean); // the car runs to the inside of the picture
        pose.yaw(3.5f * degree * lean);                                       // and the view looks into the corner
        pose.roll(-1.8f * degree * lean);
        moved |= lean != 0;
    }
    if (t.shake != 0) {
        const float amount = float(t.shake) * 0.01f * strength;
        pose.pitch(1.6f * degree * feel.shake_pitch * amount);
        pose.roll(1.8f * degree * feel.shake_roll * amount);
        pose.position = pose.position + world_up * (0.07f * feel.shake_rise * amount);
        moved |= feel.shake_pitch != 0 || feel.shake_roll != 0 || feel.shake_rise != 0;
    }
    if (!moved || !finite(pose.forward) || !finite(pose.left) || !finite(pose.up) || !finite(pose.position)) return;
    const auto put = [&](int row, Vector v) {
        write(rdram, camera + row, v.x);
        write(rdram, camera + row + 4, v.y);
        write(rdram, camera + row + 8, v.z);
    };
    put(Camera::forward, pose.forward);
    put(Camera::left, pose.left);
    put(Camera::up, pose.up);
    put(Camera::position, pose.position);
}

void Views::place_mirror(uint8_t* rdram, const Tuning& t, uint32_t scene, uint32_t mirror) {
    const bool authored = word(rdram, mirror + Scene::shown) != 0;
    const bool shown = t.mirror == Mirror::Original ? authored : t.mirror == Mirror::EveryView;
    write(rdram, mirror + Scene::shown, uint32_t(shown));
    if (!shown) return;
    const int32_t width = int32_t(word(rdram, scene + Scene::width)), left = int32_t(word(rdram, scene + Scene::left));
    if (t.mirror_size != MirrorSize::Medium && width > 0 && width <= 4096) {
        const float scale = t.mirror_size == MirrorSize::Small ? 0.72f : 1.4f;
        const auto scaled = [&](int field) { return int32_t(std::lround(float(int32_t(word(rdram, mirror + field))) * scale)); };
        const int32_t wide = std::min(scaled(Scene::width) & ~7, width), tall = scaled(Scene::height) & ~1;
        const int32_t from = left + (width - wide) / 2, top = int32_t(word(rdram, mirror + Scene::top));
        write(rdram, mirror + Scene::left, uint32_t(from));
        write(rdram, mirror + Scene::width, uint32_t(wide));
        write(rdram, mirror + Scene::height, uint32_t(tall));
        write(rdram, mirror + Scene::right, uint32_t(from + wide));
        write(rdram, mirror + Scene::bottom, uint32_t(top + tall));
    }
    const uint32_t main_camera = word(rdram, scene + Scene::active_camera), camera = word(rdram, mirror + Scene::active_camera);
    if ((!authored || t.mirror_fov != 0) && readable(camera, Camera::bytes) && readable(main_camera, Camera::bytes)) {
        // The ROM sets a mirror's angle only while the bonnet view shows it.
        const float angle = real(rdram, scene + Scene::car_camera + Camera::set_angle) * real(rdram, globals::bonnet_mirror_angle_scale.address);
        set_lens(rdram, camera, (angle + float(t.mirror_fov) * 0.5f * degree) * real(rdram, camera + Camera::lens));
    }
    if (t.mirror_detail) {
        constexpr uint32_t plain_shadow = 0x100; // of car_draw_flags
        write(rdram, mirror + Scene::plain, 0u);
        write(rdram, mirror + Scene::draw_range, real(rdram, scene + Scene::draw_range));
        write(rdram, mirror + Scene::car_draw_flags, word(rdram, mirror + Scene::car_draw_flags) & ~plain_shadow);
    }
}

void Views::begin(uint8_t* rdram, float share) {
    undo_.clear();
    const Tuning t = chosen();
    if (t == Tuning{} || !in_race(rdram)) return;
    const uint32_t scenes = word(rdram, globals::scene_count.address);
    if (scenes != 2 && scenes != 4) return;
    for (uint32_t i = 0; i < scenes / 2; ++i) {
        const uint32_t scene = globals::scenes.address + i * 2 * Scene::bytes;
        if (!drives(rdram, scene)) continue;
        const Player& player = players_[i];
        const Feel feel = player.settled && player.car == word(rdram, scene + Scene::car) ? blend(player.before, player.now, share) : Feel{};
        place(rdram, t, scene, feel);
        if (scenes == 2) place_mirror(rdram, t, scene, scene + Scene::bytes);
    }
}

void Views::end(uint8_t* rdram) {
    for (auto it = undo_.rbegin(); it != undo_.rend(); ++it)
        std::memcpy(rdram + (it->first - ram), &it->second, sizeof(it->second));
    undo_.clear();
}

Views& views() {
    static Views instance;
    return instance;
}
}
