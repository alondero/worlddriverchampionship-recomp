#include "race_telemetry.h"
#include "car_dynamics.h"
#include "game_drivers.h"
#include "game_driving.h"
#include "game_track.h"
#include "game_netplay.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "perf_metrics.h"
#include "race_globals.h"
#include "race_rules.h"
#include <bit>
#include <chrono>
#include <mutex>
#include <utility>

namespace wdc::telemetry {
namespace {
using layout::Car, layout::Display, layout::PadRecord, layout::Scene, layout::Vec3;
namespace physics = wdc::dynamics;
using guest::ram, guest::ram_bytes;

std::mutex mutex;
Snapshot newest;

double now() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
bool readable(uint32_t address, uint32_t bytes) {
    return address >= ram && !(address & 3) && bytes <= ram_bytes && address - ram <= ram_bytes - bytes;
}
uint32_t word(const uint8_t* rdram, uint32_t address) { return render::race::word(rdram, address); }
int32_t whole(const uint8_t* rdram, uint32_t address) { return int32_t(word(rdram, address)); }
float real(const uint8_t* rdram, uint32_t address) {
    const float value = std::bit_cast<float>(word(rdram, address));
    return std::isfinite(value) ? value : 0.0f;
}
Point point(const uint8_t* rdram, uint32_t address) { return {real(rdram, address), real(rdram, address + 4)}; }

constexpr float rpm_per_revolutions = 30.0f / 3.14159265f;
constexpr float limiter = 1256.6371f; // radians/second, src/game_engine.cpp
constexpr int32_t action_throttle = 0x10000, action_brake = 0x40000;
constexpr uint32_t time_attack = 5, target_speed_event = 7, first_demonstration = 10;
constexpr uint32_t line_speed = Car::driver_path + driver::path_speed; // float32 m/s
constexpr float no_target_mph = 200.0f; // the mark of a place without a target

// The game thread's memory of a race.
struct Memory {
    std::shared_ptr<const Track> track;
    std::array<uint32_t, 5> track_key{};
    Laps laps;
    Pace own, ghost;                // whole race, against a ghost
    int32_t steps = -1;
    uint64_t number = 0;
} memory;

// The driving line: the first point of every segment of the ring of road pieces.
std::shared_ptr<const Track> read_track(const uint8_t* rdram, uint32_t first, float length) {
    constexpr uint32_t most_pieces = 512, most_segments = 256;
    auto track = std::make_shared<Track>();
    track->length = length;
    uint32_t piece = first;
    for (uint32_t i = 0; i < most_pieces; ++i) {
        if (!readable(piece, track::nodes)) return {};
        const uint32_t segments = word(rdram, piece + track::segment_count);
        if (segments > most_segments || !readable(piece + track::nodes, segments * track::node_bytes)) return {};
        for (uint32_t at = 0; at < segments; ++at) {
            const Point here = point(rdram, piece + track::nodes + at * track::node_bytes);
            // Closer points than this add nothing to a map.
            if (track->line.empty() || std::hypot(here.x - track->line.back().x, here.y - track->line.back().y) > 3.0f)
                track->line.push_back(here);
        }
        piece = word(rdram, piece + track::next);
        if (piece == first) break;
    }
    if (piece != first || track->line.size() < 3) return {};
    track->low = track->high = track->line.front();
    for (const Point p : track->line) {
        track->low = {std::min(track->low.x, p.x), std::min(track->low.y, p.y)};
        track->high = {std::max(track->high.x, p.x), std::max(track->high.y, p.y)};
    }
    return track;
}
void find_track(const uint8_t* rdram) {
    const uint32_t data = word(rdram, globals::track.address);
    if (!readable(data, track::data_bytes)) return;
    const uint32_t first = word(rdram, data + track::road + track::road_first);
    if (!readable(first, track::nodes + track::node_bytes)) return;
    const uint32_t length = data + track::road + track::road_length;
    const uint32_t start = first + track::nodes;
    const std::array<uint32_t, 5> key{first, word(rdram, length), word(rdram, start), word(rdram, start + 4), word(rdram, first + track::next)};
    if (memory.track && key == memory.track_key) return;
    memory.track = read_track(rdram, first, real(rdram, length));
    memory.track_key = key;
    memory.laps.forget();
}

uint32_t car_at(uint32_t index) { return globals::cars.address + index * Car::bytes; }
uint32_t own_car(const uint8_t* rdram) {
    const uint32_t offset = word(rdram, globals::scenes.address + Scene::car) - globals::cars.address;
    return offset % Car::bytes == 0 && offset / Car::bytes < most_cars ? offset / Car::bytes : 0;
}
bool ghost_race(const uint8_t* rdram) {
    return word(rdram, globals::next_race_kind.address) == time_attack && word(rdram, globals::race_car_count.address) == 2;
}
float lap_time(const uint8_t* rdram, uint32_t car, int32_t lap) {
    constexpr int32_t most = 30;
    return lap >= 0 && lap < most ? real(rdram, car + Car::lap_times + uint32_t(lap) * 4) : 0.0f;
}
}

std::shared_ptr<const Track> track_of(const uint8_t* rdram) {
    find_track(rdram);
    return memory.track;
}

void Pace::add(float distance, float time) {
    if (!std::isfinite(distance) || !std::isfinite(time) || distance < 0) return;
    if (!begun_) {
        // Until the first mark behind it, assume that it came at one speed.
        const std::size_t count = std::size_t(distance / step) + 1;
        for (std::size_t i = 0; i < count; ++i) marks_.push_back(distance > 0 ? time * float(i) * step / distance : time);
        last_distance_ = distance;
        last_time_ = time;
        begun_ = true;
        return;
    }
    if (distance <= last_distance_) return;
    const float per_metre = (time - last_time_) / (distance - last_distance_);
    for (float mark = float(marks_.size()) * step; mark <= distance; mark = float(marks_.size()) * step)
        marks_.push_back(last_time_ + (mark - last_distance_) * per_metre);
    last_distance_ = distance;
    last_time_ = time;
}
float Pace::time_at(float distance) const {
    const float at = std::clamp(distance, 0.0f, last_distance_) / step;
    const std::size_t mark = std::min(std::size_t(at), marks_.size() - 1);
    const float from = float(mark) * step;
    const bool last = mark + 1 >= marks_.size();
    const float to = last ? last_distance_ : from + step, end = last ? last_time_ : marks_[mark + 1];
    return to > from ? marks_[mark] + (end - marks_[mark]) * (std::min(distance, last_distance_) - from) / (to - from) : marks_[mark];
}
bool difference(const Pace& own, const Pace& other, float& seconds) {
    const float shared = std::min(own.reached(), other.reached());
    if (!(shared > Pace::step) || !own.knows(shared) || !other.knows(shared)) return false;
    seconds = own.time_at(shared) - other.time_at(shared);
    return true;
}

void Laps::sample(int lap, float along, float time, float track_length) {
    if (lap != lap_) {
        // The lap that ended counts when it was driven from line to line.
        if (lap_ >= 0 && lap == lap_ + 1 && current_.reached() > track_length * 0.97f) {
            const float ended = last_time_;
            if (ended > 0 && (best_time_ == 0 || ended < best_time_)) {
                best_ = current_;
                best_time_ = ended;
            }
        }
        current_.clear();
        lap_ = lap;
        last_along_ = 0;
    }
    if (along < 0 || along > track_length) return;
    if (current_.reached() < 0 && along > track_length * 0.1f) return; // not from the line
    current_.add(along, time);
    last_along_ = along;
    last_time_ = time;
}
bool Laps::delta(float& seconds) const {
    if (best_time_ == 0 || !best_.knows(last_along_) || !current_.knows(last_along_)) return false;
    return difference(current_, best_, seconds);
}

void sample(uint8_t* rdram) {
    if (word(rdram, globals::next_race_kind.address) >= first_demonstration) return;
    find_track(rdram);
    if (!memory.track) return;
    const int32_t steps = whole(rdram, globals::race_steps.address);
    if (steps == memory.steps) return;
    if (steps != memory.steps + 1) { // another race, a restart or a loaded state
        memory.laps.restart();
        memory.own.clear();
        memory.ghost.clear();
    }
    memory.steps = steps;
    const uint32_t car = car_at(own_car(rdram));
    const float length = memory.track->length, distance = real(rdram, car + Car::distance);
    if (whole(rdram, car + Car::line_lap) < 0 || !(length > 0)) return; // not yet over the line
    const int32_t lap = whole(rdram, car + Car::lap);
    memory.laps.sample(lap, distance - float(lap) * length, lap_time(rdram, car, lap), length);
    if (!ghost_race(rdram)) return;
    const uint32_t other = car_at(own_car(rdram) ^ 1);
    memory.own.add(distance, real(rdram, car + Car::race_time));
    if (whole(rdram, other + Car::line_lap) >= 0) memory.ghost.add(real(rdram, other + Car::distance), real(rdram, other + Car::race_time));
}

void picture(uint8_t* rdram) {
    Snapshot s;
    s.time = now();
    s.number = ++memory.number;
    const int level = std::exchange(panel_level, -1);
    s.race_kind = whole(rdram, globals::next_race_kind.address);
    const uint32_t scene = globals::scenes.address;
    s.held = word(rdram, globals::race_held.address) != 0;
    s.shown = level > 0 && uint32_t(s.race_kind) < first_demonstration && !s.held;
    s.full = level == 1;
    s.racing = true;
    s.weather = whole(rdram, globals::weather_number.address);
    s.mirrored = word(rdram, globals::race_track_mirrored.address) != 0;
    s.step = word(rdram, globals::race_steps.address);
    s.metric = globals::option_units(rdram) == 'K';
    s.own = own_car(rdram);
    s.cars = std::clamp(whole(rdram, globals::race_car_count.address), 1, int32_t(most_cars));
    const uint32_t car = car_at(s.own), body = car + Car::physics;

    s.speed = real(rdram, car + Car::speed);
    s.engine_rpm = std::fabs(real(rdram, car + Car::engine_revolutions)) * rpm_per_revolutions;
    s.limit_rpm = limiter * rpm_per_revolutions;
    s.gears = std::clamp(int(real(rdram, body + physics::gear_count)), 0, physics::gear_slots - 1);
    const int32_t gear = whole(rdram, car + Car::gear);
    s.gear = gear < 1 && whole(rdram, car + Car::reversing) != 0 ? -1 : gear + 1;
    // Where the ROM's automatic gearbox changes up. The highest gear has no such place.
    for (int32_t from = 0; from + 1 < s.gears; ++from) {
        const float ratio = real(rdram, body + physics::gear_ratio + uint32_t(from) * 4) * real(rdram, body + physics::final_ratio);
        const float shift = std::min(real(rdram, body + physics::shift_speed + uint32_t(from) * 4) * 1.05f * ratio * rpm_per_revolutions, s.limit_rpm);
        s.highest_shift_rpm = std::max(s.highest_shift_rpm, shift);
        if (from == gear) s.shift_rpm = shift;
    }
    if (!(s.highest_shift_rpm > 0)) s.highest_shift_rpm = s.limit_rpm;
    if (!(s.shift_rpm > 0)) s.shift_rpm = s.highest_shift_rpm;

    s.laps = std::max(whole(rdram, globals::race_lap_count.address), 1);
    const int32_t lap = std::clamp(whole(rdram, car + Car::lap), 0, 29);
    s.lap = std::min(lap, s.laps - 1) + 1;
    s.place = std::clamp(whole(rdram, car + Car::place), 0, int32_t(most_cars) - 1) + 1;
    s.placed = word(rdram, globals::race_against.address) != 0 && s.cars > 1;
    s.lap_time = lap_time(rdram, car, s.lap - 1);
    s.last_lap = lap > 0 ? lap_time(rdram, car, lap - 1) : 0;
    s.best_lap = real(rdram, car + Car::best_lap);
    s.race_time = real(rdram, car + Car::race_time);
    constexpr int qualifying = 1;
    s.qualifying = s.race_kind == qualifying;
    if (s.qualifying) s.target_time = globals::next_race_rival_time(rdram);
    else if (s.placed) s.record_time = globals::next_race_best_lap(rdram);

    const uint32_t player = netrace::race.active ? 0 : uint32_t(s.own), pad = globals::current_snapshot.address + player * PadRecord::bytes;
    const int32_t actions = player < 2 ? whole(rdram, pad + PadRecord::actions) : 0;
    const uint64_t record = uint64_t(int64_t(int32_t(pad)));
    if (actions & action_throttle) s.throttle = std::clamp(driving::throttle(rdram, record, 1.0f), 0.0f, 1.0f);
    if (actions & action_brake) {
        float front = 1, rear = 1;
        driving::scale_brakes(rdram, record, front, rear);
        s.brake = std::clamp(front, 0.0f, 1.0f);
    }
    if (uint32_t(s.race_kind) == target_speed_event) {
        const float target = real(rdram, car + line_speed);
        if (int(target * mph_per_speed) != int(no_target_mph)) s.target_speed = target;
    }
    s.steering = player < 2 ? std::clamp(real(rdram, pad + PadRecord::steering), -1.0f, 1.0f) : 0.0f;
    const auto across = [&](int row) {
        float sum = 0;
        for (int axis = 0; axis < layout::Vec3::bytes; axis += 4) sum += real(rdram, body + physics::velocity + axis) * real(rdram, body + row + axis);
        return sum;
    };
    const float ahead = across(physics::forward), sideways = across(physics::left);
    s.drift = std::hypot(ahead, sideways) > 5.0f ? std::fabs(std::atan2(sideways, ahead)) : 0.0f;
    for (int axle = 0; axle < 2; ++axle) s.slide[axle] = std::max(real(rdram, body + physics::axle_slide + axle * 4), 0.0f);
    s.abs = race_rules::abs_active.load(std::memory_order_relaxed);
    s.traction = race_rules::traction_active.load(std::memory_order_relaxed);
    s.has_delta = ghost_race(rdram) ? difference(memory.own, memory.ghost, s.delta) : memory.laps.delta(s.delta);

    const auto heading = [&](uint32_t of) {
        const Point forward = point(rdram, of + Car::forward);
        return std::atan2(forward.y, forward.x);
    };
    const Point here = point(rdram, car + Car::position);
    const float own_heading = heading(car);
    for (int i = 0; i < s.cars; ++i) {
        const uint32_t other = car_at(i);
        Rival& rival = s.car[i];
        rival.present = whole(rdram, other + Car::hidden) == 0;
        rival.ghost = whole(rdram, other + Car::opacity) < 0xFF;
        rival.world = point(rdram, other + Car::position);
        rival.heading = heading(other);
        rival.turned = std::remainder(rival.heading - own_heading, 2 * 3.14159265f);
        rival.place = whole(rdram, other + Car::place) + 1;
        place_from(here, own_heading, rival.world, rival.ahead, rival.left);
    }
    s.track = memory.track;
    const uint32_t mirror = scene + Scene::bytes, screen = word(rdram, globals::display.address);
    if (word(rdram, globals::scene_count.address) == 2 && word(rdram, mirror + Scene::shown) != 0 && readable(screen, Display::bytes))
        s.mirror_bottom = std::clamp(float(whole(rdram, mirror + Scene::bottom)) / float(std::max(whole(rdram, screen + Display::height), 1)), 0.0f, 1.0f);

    if (const uint32_t camera = word(rdram, scene + Scene::active_camera); readable(camera, layout::Camera::bytes))
        s.view_angle = real(rdram, camera + layout::Camera::half_angle);

    // What the picture left free in both arenas, see src/game_arena.cpp.
    const auto room = [&](uint32_t low, uint32_t high) { return high > low ? high - low : 0; };
    perf::arenas(room(word(rdram, globals::scene_commands.address), word(rdram, globals::scene_data.address)),
        room(word(rdram, globals::frame_commands.address), word(rdram, globals::packet_cursor.address)));

    std::lock_guard lock(mutex);
    newest = std::move(s);
}

Snapshot latest(double patience) {
    Snapshot copy;
    {
        std::lock_guard lock(mutex);
        copy = newest;
    }
    if (now() - copy.time > patience) copy.shown = copy.racing = false;
    return copy;
}
}
