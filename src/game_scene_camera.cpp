#include "game_car.h"
#include "game_career_object.h"
#include "game_cheats.h"
#include "game_track.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"
#include "race_timebase.h"

extern "C" {
void race_leave(uint8_t*, recomp_context*); // leaves the scene
void scene_choose_view(uint8_t*, recomp_context*); // scene, view kind
void scene_turn_to_car(uint8_t*, recomp_context*); // scene, car: follow
void camera_move_to_point(uint8_t*, recomp_context*); // matrix, position: move to
void camera_set_view_angle(uint8_t*, recomp_context*); // chase camera, half angle bits: angle of view
void chase_camera_turn(uint8_t*, recomp_context*); // chase camera, angle bits: turn at once
void chase_camera_go_behind_target(uint8_t*, recomp_context*); // chase camera: start behind the target
void chase_camera_update(uint8_t*, recomp_context*); // chase camera, snap, car: follow
void aimed_camera_measure_target_distance(uint8_t*, recomp_context*); // matrix: look at the car
void aimed_camera_turn_to_point(uint8_t*, recomp_context*); // matrix, point: look at it
void aimed_camera_turn_to_target(uint8_t*, recomp_context*); // matrix: look along the track
void trackside_camera_zoom(uint8_t*, recomp_context*); // matrix: zoom on the car
void vec3_rotate_around_axis(uint8_t*, recomp_context*); // vector, angle bits, axis: rotate in place
void matrix_look_at_point(uint8_t*, recomp_context*); // matrix, up, target, position
void path_place_at(uint8_t*, recomp_context*); // out matrix, points, index, weight bits, first, end: spline
void vec3_copy(uint8_t*, recomp_context*); // to, from: copy vector
void vec3_negate_in_place(uint8_t*, recomp_context*); // vector: negate in place
void vec3_add_in_place(uint8_t*, recomp_context*); // vector, vector: add in place
void vec3_add_scaled_in_place(uint8_t*, recomp_context*); // vector, direction, scale bits: add in place
void vec3_add_scaled(uint8_t*, recomp_context*); // out, base, vector, scale bits
void vec3_dot(uint8_t*, recomp_context*); // vector, vector: dot product
void vec3_subtract_in_place(uint8_t*, recomp_context*); // vector, vector: subtract in place
void vec3_subtract(uint8_t*, recomp_context*); // out, vector, vector: difference
void vec3_scale_in_place(uint8_t*, recomp_context*); // vector, scale bits: scale in place
void vec3_cross(uint8_t*, recomp_context*); // out, vector, vector: cross product
void vec3_direction_between(uint8_t*, recomp_context*); // out, from, to: unit direction
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void matrix_copy(uint8_t*, recomp_context*); // to, from: copy rotation
}

// scene_update_cameras(scene, secondary): moves one scene's camera on
// the game thread, once per race frame and view. A scene normally follows its
// car from a view the player picks. Its camera mode can instead fly
// along the track (1), use the trackside cameras placed on the driving line
// (2), or follow the track's camera script (3). `secondary` marks a repeated
// update of the same frame, which must not advance time.
//
// The port's trackside camera option answers for the mode of a race scene
// (src/game_cheat_camera.cpp) and never writes it.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

constexpr gpr sample_seconds = address(wdc::timebase::sample_seconds); // float32
constexpr float turned = 3.14159274f;              // looks back from ahead

using layout::Camera, layout::Car, layout::CarFile, layout::Matrix, layout::flies, layout::scripted, layout::trackside;
using wdc::track::CameraKey, wdc::track::CameraPath, wdc::track::Flight;
using Fields = layout::Scene;

// The scene's three cameras: at the car, behind it and beside the track.
constexpr int forward = Fields::car_camera, side = forward + Camera::left, up = forward + Camera::up,
    position = forward + Camera::position, old_position = forward + Camera::old_position, travelled = forward + Camera::travelled;
constexpr int chase = Fields::chase_camera, chase_side = chase + Camera::left, chase_position = chase + Camera::position,
    old_chase_position = chase + Camera::old_position, chase_travelled = chase + Camera::travelled;
constexpr int track_camera = Fields::key_camera, track_side = track_camera + Camera::left, track_up = track_camera + Camera::up,
    track_position = track_camera + Camera::position, old_track_position = track_camera + Camera::old_position,
    track_travelled = track_camera + Camera::travelled;
constexpr int introduction = 0x11;                 // next_race_kind
enum View { on_bonnet, in_mirror = 2, chasing, ahead, on_left, on_right, on_track_key, on_flight };

// Flags of a trackside camera key: type bits, then what the camera does.
constexpr uint32_t aims = 0x40, repeats = 0x80, timed = 0x100, rolls = 0x200, relative = 0x400, looks = 0x800,
    moves = 0x2000, fixed = 0x4000, zooms = 0x8000;

struct Scene {
    uint8_t* rdram;
    const wdc::guest::Frame& frame;
    gpr scene;
    bool secondary;

    gpr at(int field) const { return ADD32(scene, field); }
    int32_t get(int field) const { return MEM_W(field, scene); }
    void set(int field, int32_t value) const { MEM_W(field, scene) = value; }
    float real(int field) const { return load_float(rdram, scene, field); }
    void set_real(int field, float value) const { store_float(rdram, scene, field, value); }
    static int32_t word(const uint8_t* rdram, gpr base, int field) { return MEM_W(field, base); }
    int32_t global(gpr value) const { return AT_W(value); }

    gpr car() const { return get(Fields::car); }
    gpr track() const { return global(globals::track); }
    int32_t mode() const { return wdc::cheats::camera_mode(rdram, scene, get(Fields::camera_mode)); }
    // `entry` is a road piece. The camera script is the ring of them.
    int32_t course_key(gpr entry) const { return MEM_HU(wdc::track::piece_camera_keys, ADD32(entry, uint32_t(global(globals::track_loaded_course)) * 2)); }
    void view(int32_t kind) const { frame.call(scene_choose_view, scene, kind); }
    void turn(float angle) const { frame.call(chase_camera_turn, at(chase), angle); }
    void move(int direction, float distance) const {
        frame.call(vec3_add_scaled_in_place, at(position), at(direction), distance);
    }

    void begin() const {
        if (get(Fields::restart) != 0) {
            MEM_W(Camera::cut, get(Fields::active_camera)) = 0;
            set(Fields::restart, 0);
        }
        if (secondary) return;
        frame.call(vec3_copy, at(old_chase_position), at(chase_position));
        frame.call(vec3_copy, at(old_position), at(position));
        frame.call(vec3_copy, at(old_track_position), at(track_position));
    }

    // Straight flights of five seconds each, between fades.
    void fly() const {
        set(Fields::view_kind, on_flight);
        set(Fields::active_camera, int32_t(at(forward)));
        const auto left = [&] { return globals::flight_seconds_left(rdram); };
        if (0.0f < left()) {
            frame.call(vec3_add_scaled_in_place, at(position), globals::flight_speed, load_float(rdram, sample_seconds));
            globals::flight_seconds_left(rdram) = left() - load_float(rdram, sample_seconds);
            if (global(globals::race_leaving) != 0) return;
            const auto level = [&](float seconds, uint32_t rate) {
                return int32_t(seconds * load_float(rdram, address(rate)) * 255.0f);
            };
            if (4.25f < left()) globals::race_fade(rdram) = level(left() - 4.25f, globals::flight_fade_in_rate.address);
            else if (left() < 0.75f) globals::race_fade(rdram) = level(0.75f - left(), globals::flight_fade_out_rate.address);
            else globals::race_fade(rdram) = 0;
            return;
        }
        globals::flight_camera(rdram) = 0;
        gpr flight;
        do {
            const int32_t next = global(globals::next_flight);
            if (next >= word(rdram, track(), wdc::track::flight_count)) {
                frame.call(race_leave);
                return;
            }
            flight = ADD32(word(rdram, track(), wdc::track::flights), uint32_t(next) * Flight::bytes);
            globals::next_flight(rdram) = next + 1;
        } while ((MEM_HU(Flight::not_on, flight) >> (uint32_t(global(globals::track_loaded_course)) & 31) & 1) != 0); // hidden on this course

        globals::flight_camera(rdram) = int32_t(flight);
        frame.call(vec3_copy, at(forward), ADD32(flight, Flight::direction));
        frame.call(vec3_cross, at(side), globals::world_up, at(forward));
        frame.call(vec3_normalize_in_place, at(side));
        frame.call(vec3_cross, at(up), at(forward), at(side));
        frame.call(vec3_copy, at(position), flight);
        frame.call(vec3_subtract, globals::flight_speed, ADD32(flight, Flight::to), flight);
        frame.call(vec3_scale_in_place, globals::flight_speed, 0.2f);
        globals::flight_seconds_left(rdram) = 5.0f;
        globals::race_fade(rdram) = 0xFF;
        globals::race_fade_step(rdram) = 0;
    }

    // Takes camera `key` of the track, unless the scene already uses it.
    // Returns false when the scene turned to another car instead.
    bool take_key(int32_t key) const {
        const auto entry = [&] { return int32_t(AT_W(ADD32(word(rdram, track(), wdc::track::camera_keys), uint32_t(key) * 4))); };
        for (;;) {
            if (entry() == get(Fields::key)) {
                set(Fields::attract_left, 0);
                return true;
            }
            if (global(globals::next_race_kind) != introduction) break;
            // The introduction keeps the first camera of its script at first.
            if (load_float(rdram, wdc::car::object(0), Car::distance) < 10.0f) {
                const int32_t first = course_key(word(rdram, track(), wdc::track::road + wdc::track::road_first));
                if (first != key) {
                    key = first;
                    continue;
                }
            }
            globals::intro_cameras(rdram) = global(globals::intro_cameras) + 1;
            break;
        }
        if (global(globals::next_race_kind) == wdc::career::Versus) {
            // Two players: a new camera shows whoever is ahead.
            const int32_t number = (int32_t(car()) - int32_t(globals::cars.address)) / int32_t(wdc::car::car_bytes);
            const gpr other = wdc::car::object(number ^ 1);
            if (word(rdram, other, Car::place) < word(rdram, car(), Car::place)) {
                frame.call(scene_turn_to_car, scene, other);
                frame.call(chase_camera_go_behind_target, at(chase));
                if (get(Fields::mirror) != 0) frame.call(scene_turn_to_car, get(Fields::mirror), other);
                return false;
            }
        }
        set(Fields::key, entry());
        switch (word(rdram, get(Fields::key), CameraKey::flags) & ~0x380) {
        case 1: view(chasing); turn(0.0f); break;
        case 2: view(chasing); turn(turned); break;
        case 3: view(ahead); break;
        case 4: view(on_bonnet); break;
        case 5: view(on_left); break;
        case 6: view(on_right); break;
        case 0x3809: case 0x3849: case 0x3C09: case 0x5007: case 0xB80A: case 0xBC0A: case 0xD008:
            view(on_track_key);
            break;
        }
        set(Fields::key_point, 0);
        set_real(Fields::key_time, 0.0f);
        set(Fields::attract_left, 0);
        return true;
    }
    // Without cameras on the driving line: six views, 480 frames each.
    void cycle_views() const {
        set(Fields::key, 0);
        if (!secondary) set(Fields::attract_left, get(Fields::attract_left) - 1);
        if (get(Fields::attract_left) >= 0) return;
        set(Fields::attract_view, get(Fields::attract_view) + 1);
        if (get(Fields::attract_view) == 6) set(Fields::attract_view, 0);
        set(Fields::attract_left, 480);
        view(AT_W(ADD32(globals::attract_view_kinds, uint32_t(get(Fields::attract_view)) * 4)));
        turn((get(Fields::attract_view) & 1) != 0 ? turned : 0.0f);
    }
    void choose_camera(bool from_script) const {
        for (;;) {
            int32_t key;
            if (from_script) {
                if (get(Fields::key) == 0) globals::flight_script_step(rdram) = word(rdram, track(), wdc::track::road + wdc::track::road_first);
                key = course_key(global(globals::flight_script_step));
            } else {
                if (get(Fields::hold) >= 0) {
                    if (!secondary) set(Fields::hold, get(Fields::hold) - 1);
                    set(Fields::attract_left, 0);
                    break;
                }
                const gpr line = word(rdram, car(), Car::road_piece);
                if (line == 0) {
                    cycle_views();
                    break;
                }
                key = course_key(line);
            }
            if (take_key(key)) break;
            from_script = false;
        }
        set(Fields::hud_level, get(Fields::view_kind) == 0 || get(Fields::view_kind) == 1);
    }

    // Views fixed to the car.
    void view_from_car() const {
        const int32_t kind = get(Fields::view_kind);
        if (kind == on_bonnet && get(Fields::mirror) != 0)
            frame.call(camera_set_view_angle, word(rdram, get(Fields::mirror), Fields::active_camera),
                       real(forward + Camera::set_angle) * globals::bonnet_mirror_angle_scale(rdram));
        frame.call(matrix_copy, at(forward), ADD32(car(), Car::forward));
        const auto reverse = [&] {
            frame.call(vec3_negate_in_place, at(forward));
            frame.call(vec3_negate_in_place, at(side));
        };
        const auto eye = [&](int field) { return load_float(rdram, word(rdram, car(), Car::model), field); };
        switch (kind) {
        case 0: case 1:
            move(forward, eye(CarFile::eye_forward));
            move(up, eye(CarFile::eye_up));
            if (get(Fields::look_back) != 0) reverse();
            break;
        case in_mirror:
            move(forward, eye(CarFile::eye_forward));
            move(up, eye(CarFile::eye_up) + globals::mirror_view_rise_1(rdram) + globals::mirror_view_rise_2(rdram));
            reverse();
            break;
        case ahead:
            move(forward, load_float(rdram, car(), Car::box_high) * 0.75f);
            move(up, 0.6f);
            break;
        default: // over either side
            move(forward, load_float(rdram, car(), Car::box_low) * 1.5f);
            move(side, load_float(rdram, address(kind == on_left ? globals::view_over_left_side.address : globals::view_over_right_side.address)));
            move(up, 0.6f);
            break;
        }
    }

    uint32_t key_flags() const { return uint32_t(word(rdram, get(Fields::key), CameraKey::flags)); }
    // A key's points: their count, then a position and a float32 duration or
    // length each. With `aims`, half of them are the points to look at.
    struct Points {
        gpr data;
        int32_t count;
        gpr position(int32_t i) const { return address(uint32_t(data) + uint32_t(i) * CameraPath::point_bytes + CameraPath::points); }
        float length(const uint8_t* rdram, int32_t i) const { return load_float(rdram, position(i), CameraPath::point_length); }
    };
    // Stack locals whose addresses the callees see.
    gpr eye_point() const { return frame.local(0x108); }
    gpr aim_point() const { return frame.local(0x114); }

    void spline(gpr matrix, const Points& points, int32_t i, float weight) const {
        const int32_t n = points.count;
        frame.call(path_place_at, matrix, points.data, i, weight, 0, n);
        frame.call(vec3_copy, eye_point(), ADD32(matrix, Matrix::position));
        if ((key_flags() & aims) == 0) return;
        frame.call(path_place_at, matrix, points.data, i + n + 1, weight, n + 1, n + n + 1);
        frame.call(vec3_copy, aim_point(), ADD32(matrix, Matrix::position));
    }

    // The introduction's own fade to its last camera and out.
    void fade_introduction(const Points& points, int32_t segment) const {
        for (int channel = 0; channel < 3; ++channel) MEM_W(channel * 4, globals::race_fade_color) = 0xFF;
        const int32_t camera = global(globals::intro_cameras), total = word(rdram, points.data, CameraPath::segments);
        if (camera == 1) {
            frame.call(vec3_copy, points.position(total), ADD32(wdc::car::object(0), Car::position));
        } else if (camera == 0xF) {
            if (total - segment < 3) {
                if (global(globals::race_leaving) == 0) frame.call(race_leave);
                return;
            }
            const float facing = frame.call_float(vec3_dot, ADD32(car(), Car::forward), get(Fields::active_camera));
            const int32_t level = int32_t(-facing * globals::start_view_fade_levels(rdram));
            globals::race_fade(rdram) = level / (word(rdram, points.data, CameraPath::segments) - segment);
            if (global(globals::race_fade) >= 0x100) globals::race_fade(rdram) = 0xFF;
        }
    }

    // Moves along the points in time. Returns false when the camera script goes
    // on to its next entry instead.
    bool follow_time(const Points& points, gpr line) const {
        if (mode() == scripted && global(globals::picture_blur) != 0 && global(globals::picture_blur) < 0xC0)
            globals::picture_blur(rdram) = global(globals::picture_blur) + 2;
        const auto point = [&] { return get(Fields::key_point); };
        if (point() >= points.count) {
            set(Fields::key_point, 0);
            set_real(Fields::key_time, 0.0f);
        }
        if (!secondary)
            set_real(Fields::key_time, real(Fields::key_time) + load_float(rdram, sample_seconds) * load_float(rdram, get(Fields::key), CameraKey::speed));
        while (points.length(rdram, point()) < real(Fields::key_time)) {
            set_real(Fields::key_time, real(Fields::key_time) - points.length(rdram, point()));
            set(Fields::key_point, point() + 1);
            if (point() < points.count) continue;
            if ((key_flags() & repeats) != 0) {
                if (mode() == scripted && global(globals::picture_blur) == 0) globals::picture_blur(rdram) = 2;
                set(Fields::key_point, 0);
            } else if (mode() == scripted) {
                set(Fields::key_point, 0);
                globals::flight_script_step(rdram) = word(rdram, global(globals::flight_script_step), wdc::track::next);
                return false;
            } else {
                set(Fields::key_point, points.count - 1);
                set_real(Fields::key_time, points.length(rdram, point()));
                break;
            }
        }
        const float length = points.length(rdram, point());
        if (length == 0.0f) frame.call(vec3_copy, eye_point(), points.position(point()));
        else spline(frame.local(0xA4), points, point(), real(Fields::key_time) / length);
        if ((key_flags() & relative) != 0) {
            frame.call(vec3_subtract_in_place, eye_point(), ADD32(line, wdc::track::nodes));
            frame.call(vec3_add_in_place, eye_point(), ADD32(car(), Car::position));
        }
        return true;
    }

    // Moves along the points with the car, one for each driving line segment.
    void follow_line(const Points& points, gpr line, int32_t segment) const {
        const auto node = [&](int32_t i) { return ADD32(line, uint32_t(i) * wdc::track::node_bytes); };
        const float along = load_float(rdram, car(), Car::along_segment);
        if (segment < points.count) {
            const float length = load_float(rdram, node(segment), wdc::track::nodes + wdc::track::node_length);
            if ((key_flags() & relative) != 0) {
                const gpr from = points.position(segment);
                frame.call(vec3_direction_between, eye_point(), from, points.position(segment + 1));
                frame.call(vec3_add_scaled, eye_point(), from, eye_point(), points.length(rdram, segment) * (along / length));
            } else {
                spline(frame.local(0x54), points, segment, along / length);
            }
        } else {
            frame.call(vec3_copy, eye_point(), points.position(points.count));
            frame.call(vec3_copy, aim_point(), points.position(points.count + points.count + 1));
        }
        if ((key_flags() & relative) == 0) return;
        const gpr centre = frame.local(0xFC);
        if (segment < word(rdram, line, wdc::track::segment_count)) {
            const gpr from = ADD32(node(segment), wdc::track::nodes);
            frame.call(vec3_direction_between, centre, from, ADD32(node(segment), wdc::track::nodes + wdc::track::node_bytes));
            frame.call(vec3_add_scaled, centre, from, centre, along);
        } else {
            frame.call(vec3_copy, centre, ADD32(node(word(rdram, line, wdc::track::segment_count)), wdc::track::nodes));
        }
        frame.call(vec3_subtract_in_place, eye_point(), centre);
        frame.call(vec3_add_in_place, eye_point(), ADD32(car(), Car::position));
    }

    // Returns false when the camera script goes on to its next entry.
    bool view_from_key() const {
        const gpr matrix = at(track_camera), data = word(rdram, get(Fields::key), CameraKey::path);
        if ((key_flags() & moves) != 0) {
            const gpr line = word(rdram, car(), Car::road_piece);
            const int32_t segment = word(rdram, car(), Car::road_segment);
            const int32_t total = word(rdram, data, CameraPath::segments);
            const Points points{data, (key_flags() & aims) != 0 ? total >> 1 : total};
            if (global(globals::next_race_kind) == introduction) fade_introduction(points, segment);
            if ((key_flags() & timed) == 0) follow_line(points, line, segment);
            else if (!follow_time(points, line)) return false;
            frame.call(camera_move_to_point, matrix, eye_point());
        }
        if ((key_flags() & fixed) != 0)
            frame.call(matrix_look_at_point, matrix, globals::world_up, ADD32(data, CameraPath::points + CameraPath::point_bytes), ADD32(data, CameraPath::points));
        if ((key_flags() & looks) == 0) frame.call(aimed_camera_measure_target_distance, matrix);
        else if ((key_flags() & aims) != 0) frame.call(aimed_camera_turn_to_point, matrix, aim_point());
        else frame.call(aimed_camera_turn_to_target, matrix);
        if ((key_flags() & zooms) != 0) frame.call(trackside_camera_zoom, matrix);
        if ((key_flags() & rolls) != 0) {
            const gpr key = word(rdram, get(Fields::key), CameraKey::path);
            const Points points{key, word(rdram, key, CameraPath::segments)};
            frame.call(vec3_rotate_around_axis, at(track_up), load_float(rdram, points.position(points.count), CameraPath::point_bytes), matrix);
            frame.call(vec3_cross, at(track_side), at(track_up), matrix);
            frame.call(vec3_normalize_in_place, at(track_side));
        }
        return true;
    }

    // How far each camera went sideways, in 64ths of a unit, scrolls the sky.
    void finish() const {
        frame.call(chase_camera_update, at(chase), int32_t(secondary_word), car());
        if (secondary) return;
        const auto add_travel = [&](int now, int before, int direction, int total) {
            const gpr step = frame.local(0x3C);
            frame.call(vec3_subtract, step, at(now), at(before));
            const float distance = frame.call_float(vec3_dot, step, at(direction));
            set(total, int32_t(uint32_t(get(total)) + uint32_t(int32_t(distance * 64.0f))));
        };
        add_travel(chase_position, old_chase_position, chase_side, chase_travelled);
        add_travel(position, old_position, side, travelled);
        add_travel(track_position, old_track_position, track_side, track_travelled);
    }
    int32_t secondary_word;

    void update() const {
        begin();
        for (;;) {
            if (mode() == flies) fly();
            else if (mode() == scripted) choose_camera(true);
            else if (mode() == trackside) choose_camera(false);

            const int32_t kind = get(Fields::view_kind);
            if (kind == on_track_key) {
                if (!view_from_key()) continue;
            } else if (uint32_t(kind) <= on_right && kind != chasing) {
                view_from_car();
            }
            break;
        }
        finish();
    }
};
}

extern "C" void scene_update_cameras(uint8_t* rdram, recomp_context* ctx) {
    const gpr scene = ctx->r4;
    const int32_t secondary = int32_t(ctx->r5);
    wdc_require_guest_range(scene, Fields::bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x130);
    Scene{rdram, frame, scene, secondary != 0, secondary}.update();
}
