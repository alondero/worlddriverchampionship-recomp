#include "race_motion.h"
#include "race_globals.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace wdc::render {
namespace {
using guest::ram, guest::ram_bytes;

constexpr uint32_t scene_bytes = 0x1418; // s32, up to 4
constexpr uint32_t most_scenes = 4;

// A scene: its view and the camera it looks through.
constexpr uint32_t view_kind = 0x74, look_back = 0x78, active_camera = 0x2DC, scene_car = 0x2E0;
constexpr uint32_t first_fixed_view = 7;           // this kind and up stand beside the track
// A camera: float32 rows forward, left, up and position, in metres.
constexpr uint32_t cut = 0x4C;                     // s32: 1 when it jumped in the last sample
constexpr uint32_t travelled = 0x50;               // s32, sideways, 1/64 units
constexpr uint32_t lens = 0x60, lens_words = 8, camera_bytes = 0x80; // float32: angles of view and what follows

// A car.
constexpr uint32_t car_bytes = 0x18A0, most_cars = 16;
constexpr uint32_t model = 0x0, body = 0x14, wheels = 0x94, wheel_bytes = 0x84;
constexpr uint32_t mark_strip = 0x80;              // of a wheel: u32
constexpr uint32_t ground = 0x2F4;                 // u32: the polygon under it, or 0
constexpr uint32_t ground_normal = 0x360, ground_point = 0x36C, wheel_contacts = 0xC6C; // float32[3], [3], [4][3]
constexpr uint32_t smoke = 0xB78, revolutions = 0x1898; // u32; float32, radians/second

// A tire mark, src/game_tire_mark_strips.cpp. Its newest piece owns the last
// four vertices, s16[3] each: old right, old left, new right, new left.
constexpr uint32_t strip_vertices = 0x10, strip_vertex_count = 0x14, strip_bytes = 0x498, most_strip_vertices = 56;

// Smoke, src/game_tire_marks.cpp: s16[3] points, 1/128 m from an origin in
// 16.16 metres, and 8 bytes of looks each: s16 size, u8 age in samples.
constexpr uint32_t smoke_origin = 0x4, smoke_bytes = 0x1C, puffs_bytes = 0x14;
constexpr uint32_t puff_capacity = 0x4, puff_looks = 0x10, most_puffs = 1024;

// Farther than anything moves in a sample, so it was put there.
constexpr double jump = 64.0;
// Metres. A shift beyond it would show a car where it clearly is not.
constexpr double most_shift = 15.0;

bool readable(uint32_t address, uint32_t bytes, uint32_t alignment = 4) {
    return address >= ram && !(address & (alignment - 1)) && address - ram <= ram_bytes - bytes;
}
uint32_t word(const uint8_t* rdram, uint32_t address) { return race::word(rdram, address); }
float real(const uint8_t* rdram, uint32_t address) { return std::bit_cast<float>(word(rdram, address)); }
// s16 and u8 in word-swapped RDRAM.
int16_t half(const uint8_t* rdram, uint32_t address) {
    int16_t value;
    std::memcpy(&value, rdram + ((address - ram) ^ 2), sizeof(value));
    return value;
}
uint8_t byte(const uint8_t* rdram, uint32_t address) { return rdram[(address - ram) ^ 3]; }
Pose pose_at(const uint8_t* rdram, uint32_t address) {
    Pose pose;
    std::memcpy(pose.data(), rdram + (address - ram), sizeof(pose));
    return pose;
}

double mix(double a, double b, double share) { return a + (b - a) * share; }
bool finite(const float* values, int count) { return std::all_of(values, values + count, [](float v) { return std::isfinite(v); }); }

// How far apart two poses' positions are; not finite when either is not.
double distance(const Pose& a, const Pose& b) {
    double squared = 0;
    for (unsigned i = 12; i < 15; ++i) squared += (component(b, i) - component(a, i)) * (component(b, i) - component(a, i));
    return std::sqrt(squared);
}

// A trackside camera's axes need not have the length 1. Then each goes straight.
bool interpolate_camera(const Pose& a, const Pose& b, double share, Pose& result) {
    if (interpolate_pose(a, b, share, result)) return true;
    Pose mixed = b;
    for (unsigned row = 0; row < 4; ++row) {
        double from = 0, to = 0, between = 0, value[3];
        for (unsigned i = 0; i < 3; ++i) {
            const double x = component(a, row * 4 + i), y = component(b, row * 4 + i);
            value[i] = mix(x, y, share);
            from += x * x;
            to += y * y;
            between += value[i] * value[i];
        }
        if (!std::isfinite(between)) return false;
        const double length = row == 3 || between < 1e-12 ? 1 : mix(std::sqrt(from), std::sqrt(to), share) / std::sqrt(between);
        for (unsigned i = 0; i < 3; ++i) mixed[row * 4 + i] = std::bit_cast<uint32_t>(float(value[i] * length));
    }
    result = mixed;
    return true;
}
}

bool interpolate_wheel(const Pose& previous, const Pose& current, const double up[3], const double moved[3],
                       double share, Pose& result) {
    constexpr double pi = 3.14159265358979323846;
    Quaternion checked;
    if (!rotation(previous, checked) || !rotation(current, checked)) return false;
    // Rows 0 and 2 turn about row 1, the axle.
    const auto dot = [](const Pose& a, unsigned i, const Pose& b, unsigned j) {
        double sum = 0;
        for (unsigned k = 0; k < 3; ++k) sum += component(a, i * 4 + k) * component(b, j * 4 + k);
        return sum;
    };
    double turned = std::atan2(dot(current, 0, previous, 2), dot(current, 0, previous, 0));
    // Turning row 0 towards row 2 is right-handed about the axle reversed; a
    // wheel that rolls along `moved` turns so about up x moved.
    double rolls = 0, across[3] = {up[1] * moved[2] - up[2] * moved[1], up[2] * moved[0] - up[0] * moved[2],
                                   up[0] * moved[1] - up[1] * moved[0]};
    for (unsigned k = 0; k < 3; ++k) rolls -= across[k] * component(current, 4 + k);
    // At rest or nearly so the shorter way is right. Otherwise up to a radian
    // may be the other way round, as when braking makes a wheel slip.
    if (std::abs(rolls) > 0.05) {
        if (rolls > 0 && turned < -1.0) turned += 2 * pi;
        if (rolls < 0 && turned > 1.0) turned -= 2 * pi;
    }
    const auto turn = [](const Pose& from, double angle) {
        Pose to = from;
        const double c = std::cos(angle), s = std::sin(angle);
        for (unsigned k = 0; k < 3; ++k) {
            const double x = component(from, k), z = component(from, 8 + k);
            to[k] = std::bit_cast<uint32_t>(float(c * x + s * z));
            to[8 + k] = std::bit_cast<uint32_t>(float(c * z - s * x));
        }
        return to;
    };
    if (share >= 1) {
        result = current;
        return true;
    }
    Pose carried;
    if (!interpolate_pose(previous, turn(current, -turned), share, carried)) return false;
    result = turn(carried, turned * share);
    return true;
}

void RaceMotion::shift(uint32_t car, const double by[3], double turn) {
    if (car >= most_shifts) return;
    Shift next = shifts_[car];
    for (int i = 0; i < 3; ++i) next.by[i] += by[i];
    next.turn = std::remainder(next.turn + turn, 2 * 3.14159265358979323846);
    const double far = std::hypot(next.by[0], next.by[1], next.by[2]);
    shifts_[car] = far < most_shift && std::isfinite(next.turn) ? next : Shift{};
}
void RaceMotion::settle(double kept) {
    for (Shift& shift : shifts_) {
        for (double& axis : shift.by) axis *= kept;
        shift.turn *= kept;
        if (std::hypot(shift.by[0], shift.by[1], shift.by[2]) < 0.002 && std::abs(shift.turn) < 0.0005) shift = {};
    }
}
double RaceMotion::shifted(uint32_t car) const {
    return car < most_shifts ? std::hypot(shifts_[car].by[0], shifts_[car].by[1], shifts_[car].by[2]) : 0;
}

void RaceMotion::capture(const uint8_t* rdram, State& state) const {
    // Moves a pose with the car whose body is at `middle`.
    const auto along = [&](uint32_t number, const double middle[3], Pose& pose) {
        if (number >= most_shifts || !shifts_[number].any()) return;
        const Shift& shift = shifts_[number];
        const double c = std::cos(shift.turn), s = std::sin(shift.turn);
        for (unsigned row = 0; row < 4; ++row) {
            const double x = component(pose, row * 4) - (row == 3 ? middle[0] : 0), y = component(pose, row * 4 + 1) - (row == 3 ? middle[1] : 0);
            pose[row * 4] = std::bit_cast<uint32_t>(float(c * x - s * y + (row == 3 ? middle[0] + shift.by[0] : 0)));
            pose[row * 4 + 1] = std::bit_cast<uint32_t>(float(s * x + c * y + (row == 3 ? middle[1] + shift.by[1] : 0)));
        }
        pose[14] = std::bit_cast<uint32_t>(float(component(pose, 14) + shift.by[2]));
    };
    const auto middle_of = [&](uint32_t car, double middle[3]) {
        for (uint32_t axis = 0; axis < 3; ++axis) middle[axis] = real(rdram, car + body + layout::Matrix::position + axis * 4);
    };
    state.valid = true;
    state.mode = word(rdram, globals::next_race_kind.address);
    state.fade = int32_t(word(rdram, globals::race_fade.address));
    state.views.resize(std::min(word(rdram, globals::scene_count.address), most_scenes));
    for (uint32_t i = 0; i < state.views.size(); ++i) {
        const uint32_t scene = globals::scenes.address + i * scene_bytes;
        auto& view = state.views[i];
        view = {word(rdram, scene + active_camera), word(rdram, scene + view_kind),
                word(rdram, scene + look_back), word(rdram, scene + scene_car)};
        if (!readable(view.camera, camera_bytes)) {
            view.camera = 0;
            continue;
        }
        view.pose = pose_at(rdram, view.camera);
        if (const uint32_t offset = view.car - globals::cars.address; view.kind < first_fixed_view && view.car >= globals::cars.address &&
            offset % car_bytes == 0 && offset / car_bytes < most_shifts) {
            double middle[3];
            middle_of(view.car, middle);
            along(offset / car_bytes, middle, view.pose);
        }
        view.travelled = int32_t(word(rdram, view.camera + travelled));
        for (uint32_t j = 0; j < lens_words; ++j) view.lens[j] = real(rdram, view.camera + lens + j * 4);
    }
    const uint32_t cars = word(rdram, globals::race_car_count.address);
    state.cars.resize(cars <= most_cars ? cars : 0);
    for (uint32_t i = 0; i < state.cars.size(); ++i) {
        const uint32_t car = globals::cars.address + i * car_bytes;
        auto& saved = state.cars[i];
        saved.model = word(rdram, car + model);
        saved.ground = word(rdram, car + ground);
        saved.body = pose_at(rdram, car + body);
        double middle[3];
        middle_of(car, middle);
        along(i, middle, saved.body);
        saved.revolutions = real(rdram, car + revolutions);
        const auto by = [&](uint32_t axis) { return i < most_shifts ? shifts_[i].by[axis] : 0.0; };
        for (uint32_t axis = 0; axis < 3; ++axis) {
            saved.normal[axis] = real(rdram, car + ground_normal + axis * 4);
            saved.point[axis] = float(real(rdram, car + ground_point + axis * 4) + by(axis));
        }
        for (uint32_t w = 0; w < 4; ++w) {
            const uint32_t wheel = car + wheels + w * wheel_bytes;
            saved.wheels[w] = pose_at(rdram, wheel);
            along(i, middle, saved.wheels[w]);
            for (uint32_t axis = 0; axis < 3; ++axis)
                saved.contacts[w][axis] = float(real(rdram, car + wheel_contacts + w * 12 + axis * 4) + by(axis));
            auto& mark = saved.marks[w];
            mark = {word(rdram, wheel + mark_strip)};
            if (!readable(mark.strip, strip_bytes)) mark.strip = 0;
            if (mark.strip == 0) continue;
            mark.vertices = word(rdram, mark.strip + strip_vertex_count);
            const uint32_t vertices = word(rdram, mark.strip + strip_vertices);
            if (mark.vertices < 4 || mark.vertices > most_strip_vertices || !readable(vertices, most_strip_vertices * 6, 2)) {
                mark.strip = 0;
                continue;
            }
            for (uint32_t side = 0; side < 2; ++side)
                for (uint32_t axis = 0; axis < 3; ++axis)
                    mark.end[side][axis] = half(rdram, vertices + (mark.vertices - 2 + side) * 6 + axis * 2);
        }

        saved.puffs.clear();
        saved.ages.clear();
        saved.smoke = word(rdram, car + smoke);
        if (saved.smoke == 0 || !readable(saved.smoke, smoke_bytes)) {
            saved.smoke = 0;
            continue;
        }
        const uint32_t buffer = word(rdram, saved.smoke);
        const uint32_t capacity = readable(buffer, puffs_bytes) ? word(rdram, buffer + puff_capacity) : 0;
        if (capacity == 0 || capacity > most_puffs || !readable(word(rdram, buffer), capacity * 6, 2) ||
            !readable(word(rdram, buffer + puff_looks), capacity * 8)) {
            saved.smoke = 0;
            continue;
        }
        for (uint32_t axis = 0; axis < 3; ++axis)
            saved.smoke_origin[axis] = int32_t(word(rdram, saved.smoke + smoke_origin + axis * 4));
        for (uint32_t p = 0; p < capacity; ++p) {
            const uint32_t point = word(rdram, buffer) + p * 6, look = word(rdram, buffer + puff_looks) + p * 8;
            for (uint32_t axis = 0; axis < 3; ++axis) saved.puffs.push_back(half(rdram, point + axis * 2));
            saved.puffs.push_back(half(rdram, look));
            saved.ages.push_back(byte(rdram, look + 3));
        }
    }
}

void RaceMotion::remember(const uint8_t* rdram) { capture(rdram, before_); }

void RaceMotion::write(uint8_t* rdram, uint32_t address, uint32_t value) {
    const uint32_t old = word(rdram, address);
    if (old == value) return;
    undo_.emplace_back(address, old);
    std::memcpy(rdram + (address - ram), &value, sizeof(value));
}
void RaceMotion::write(uint8_t* rdram, uint32_t address, float value) {
    write(rdram, address, std::bit_cast<uint32_t>(value));
}
void RaceMotion::write_half(uint8_t* rdram, uint32_t address, int32_t value) {
    const uint32_t old = word(rdram, address & ~3u), kept = address & 2 ? old & 0xFFFF0000u : old & 0xFFFFu;
    const uint32_t bits = uint16_t(int16_t(std::clamp(value, -0x8000, 0x7FFF)));
    write(rdram, address & ~3u, kept | (address & 2 ? bits : bits << 16));
}
void RaceMotion::write_pose(uint8_t* rdram, uint32_t address, const Pose& pose) {
    for (uint32_t i = 0; i < pose.size(); ++i) write(rdram, address + i * 4, pose[i]);
}

// `back` becomes how far the shown body is behind the sample's.
void RaceMotion::place_car(uint8_t* rdram, uint32_t car, const Car& before, const Car& now, double share, double back[3]) {
    Pose placed;
    if (before.model != now.model || !(distance(before.body, now.body) < jump) ||
        !interpolate_pose(before.body, now.body, share, placed)) return;
    double up[3], moved[3];
    for (unsigned i = 0; i < 3; ++i) {
        up[i] = component(now.body, 8 + i);
        moved[i] = component(now.body, 12 + i) - component(before.body, 12 + i);
        back[i] = component(placed, 12 + i) - component(now.body, 12 + i);
    }
    write_pose(rdram, car + body, placed);
    for (uint32_t w = 0; w < 4; ++w)
        if (interpolate_wheel(before.wheels[w], now.wheels[w], up, moved, share, placed))
            write_pose(rdram, car + wheels + w * wheel_bytes, placed);
    if (std::isfinite(before.revolutions) && std::isfinite(now.revolutions))
        write(rdram, car + revolutions, float(mix(before.revolutions, now.revolutions, share)));

    if (before.ground != 0 && now.ground != 0) {
        const auto place = [&](uint32_t address, const float* from, const float* to, bool direction) {
            double value[3], squared = 0;
            if (!finite(from, 3) || !finite(to, 3)) return;
            for (int i = 0; i < 3; ++i) squared += (value[i] = mix(from[i], to[i], share)) * value[i];
            if (direction && !(squared > 1e-6)) return;
            for (uint32_t i = 0; i < 3; ++i)
                write(rdram, address + i * 4, float(direction ? value[i] / std::sqrt(squared) : value[i]));
        };
        if (word(rdram, globals::cars_simulated.address) == 0) place(car + ground_normal, before.normal, now.normal, true);
        else for (uint32_t w = 0; w < 4; ++w) place(car + wheel_contacts + w * 12, before.contacts[w], now.contacts[w], false);
        place(car + ground_point, before.point, now.point, false);
    }

    // The end of a mark that a wheel is still drawing follows the wheel.
    for (const uint32_t w : {0, 1, 2, 3}) {
        const Mark &old = before.marks[w], &mark = now.marks[w];
        if (mark.strip == 0) continue;
        const uint32_t end = word(rdram, mark.strip + strip_vertices) + (mark.vertices - 2) * 6;
        const bool same_piece = old.strip == mark.strip && old.vertices == mark.vertices;
        for (uint32_t side = 0; side < 2; ++side)
            for (uint32_t axis = 0; axis < 3; ++axis) {
                const uint32_t at = end + side * 6 + axis * 2;
                const int from = same_piece ? old.end[side][axis] : half(rdram, at - 12); // a new piece starts at the old end
                write_half(rdram, at, int32_t(std::lround(mix(from, mark.end[side][axis], share))));
            }
    }
}

void RaceMotion::place_smoke(uint8_t* rdram, const Car& before, const Car& now, double share, const double back[3]) {
    if (now.smoke == 0) return;
    const uint32_t buffer = word(rdram, now.smoke), points = word(rdram, buffer);
    const bool same = before.smoke == now.smoke && before.ages.size() == now.ages.size();
    for (uint32_t p = 0; p < now.ages.size(); ++p) {
        const int16_t *to = &now.puffs[p * 4], *from = same ? &before.puffs[p * 4] : nullptr;
        if (to[3] == 0) continue;
        const bool older = from && from[3] != 0 && now.ages[p] == before.ages[p] + 1;
        for (uint32_t axis = 0; axis < 3; ++axis) {
            // A new puff comes out of the wheel, so it moves with the car at first.
            const double moved = older ? (from[axis] + double((int64_t(before.smoke_origin[axis]) - now.smoke_origin[axis]) >> 9) - to[axis]) * (1 - share)
                                       : back[axis] * 128.0;
            write_half(rdram, points + p * 6 + axis * 2, to[axis] + int32_t(std::lround(moved)));
        }
    }
}

void RaceMotion::place(uint8_t* rdram, double share) {
    undo_.clear();
    const bool shifted = std::any_of(std::begin(shifts_), std::end(shifts_), [](const Shift& shift) { return shift.any(); });
    if (!before_.valid || !(share < 1 || shifted)) return;
    capture(rdram, now_);
    if (before_.mode != now_.mode || before_.views.size() != now_.views.size() || before_.cars.size() != now_.cars.size()) return;
    write(rdram, globals::race_fade.address, uint32_t(std::lround(mix(before_.fade, now_.fade, share))));

    double back[most_cars][3]{};
    for (uint32_t i = 0; i < now_.cars.size(); ++i) {
        place_car(rdram, globals::cars.address + i * car_bytes, before_.cars[i], now_.cars[i], share, back[i]);
        place_smoke(rdram, before_.cars[i], now_.cars[i], share, back[i]);
    }
    for (std::size_t i = 0; i < now_.views.size(); ++i) {
        const View &old = before_.views[i], &view = now_.views[i];
        if (view.camera == 0) continue;
        const bool follows = old.camera == view.camera && old.kind == view.kind && old.look_back == view.look_back &&
            old.car == view.car && word(rdram, view.camera + cut) == 0 && distance(old.pose, view.pose) < jump;
        Pose placed;
        if (follows && interpolate_camera(old.pose, view.pose, share, placed)) {
            write_pose(rdram, view.camera, placed);
            write(rdram, view.camera + travelled, uint32_t(std::lround(mix(old.travelled, view.travelled, share))));
            if (finite(old.lens, lens_words) && finite(view.lens, lens_words))
                for (uint32_t j = 0; j < lens_words; ++j)
                    write(rdram, view.camera + lens + j * 4, float(mix(old.lens[j], view.lens[j], share)));
        } else if (const uint32_t car = (view.car - globals::cars.address) / car_bytes;
                   view.kind < first_fixed_view && view.car >= globals::cars.address && (view.car - globals::cars.address) % car_bytes == 0 && car < now_.cars.size()) {
            // After a cut the new view keeps its place beside the car.
            for (uint32_t axis = 0; axis < 3; ++axis)
                write(rdram, view.camera + layout::Matrix::position + axis * 4, float(component(view.pose, 12 + axis) + back[car][axis]));
        }
    }
}

void RaceMotion::restore(uint8_t* rdram) {
    for (auto it = undo_.rbegin(); it != undo_.rend(); ++it)
        std::memcpy(rdram + (it->first - ram), &it->second, sizeof(it->second));
    undo_.clear();
}
}
