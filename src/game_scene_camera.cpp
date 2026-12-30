#include "game_car.h"
#include "game_cheats.h"
#include "guest_call.h"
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

// scene_update_cameras(scene, secondary): moves one 0x1418-byte scene's camera on
// the game thread, once per race frame and view. A scene normally follows its
// car from a view the player picks. Its camera mode at +1400 can instead fly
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

constexpr gpr race_mode = address(0x800923E4), leaving = address(0x8007DF44);
constexpr gpr track_state = address(0x800821B0);  // track data pointer first
constexpr gpr course = address(0x800821B8);
constexpr gpr fade = address(0x8007DF48), fade_step = address(0x8007DF4C), fade_color = address(0x8007DF50);
constexpr gpr brightness = address(0x8007E0AC), world_up = address(0x8007E6E0);
constexpr gpr sample_seconds = address(wdc::timebase::sample_seconds); // float32
constexpr gpr script_step = address(0x800B0EAC);  // the camera script's current entry
constexpr gpr flight_speed = address(0x800B0EA0); // float32[3], per second
constexpr gpr flight_left = address(0x8007E590), flight_camera = address(0x8007E594), flight_next = address(0x8007E58C);
constexpr gpr intro_cameras = address(0x8007E598);
constexpr gpr attract_views = address(0x8007E59C); // s32[6] view kinds
constexpr float turned = 3.14159274f;              // looks back from ahead

// Scene fields.
constexpr int view_kind = 0x74, look_back = 0x78, mirror = 0x88, forward = 0x9C, side = 0xAC, up = 0xBC,
    position = 0xCC, old_position = 0xDC, travelled = 0xEC, chase = 0x11C, chase_forward = 0x12C, chase_position = 0x14C,
    old_chase_position = 0x15C, chase_travelled = 0x16C, track_camera = 0x224, track_side = 0x234, track_up = 0x244,
    track_position = 0x254, old_track_position = 0x264, track_travelled = 0x274, attract_left = 0x2B0,
    attract_view = 0x2B4, hold = 0x2B8, key_field = 0x2C0, active_matrix = 0x2DC, car_field = 0x2E0, hud_shown = 0x2E8,
    camera_mode = 0x1400, key_point = 0x1404, key_time = 0x1408, restart = 0x1410;
// Car fields.
constexpr int car_rotation = 0x14, car_position = 0x44, line_field = 0x3C4, segment_field = 0x3C8, along_field = 0x3CC,
    place = 0xA24, distance_field = 0xA28;
enum Mode { follows_car, flies, trackside, scripted };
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
    static int32_t word(const uint8_t* rdram, gpr base, int field = 0) { return MEM_W(field, base); }
    int32_t global(gpr value) const { return word(rdram, value); }

    gpr car() const { return get(car_field); }
    gpr track() const { return global(track_state); }
    int32_t mode() const { return wdc::cheats::camera_mode(rdram, scene, get(camera_mode)); }
    // Two bytes for each course, from +14 of a driving line or script entry.
    int32_t course_key(gpr entry) const { return MEM_HU(0x14, ADD32(entry, uint32_t(global(course)) * 2)); }
    void view(int32_t kind) const { frame.call(scene_choose_view, scene, kind); }
    void turn(float angle) const { frame.call(chase_camera_turn, at(chase), angle); }
    void move(int direction, float distance) const {
        frame.call(vec3_add_scaled_in_place, at(position), at(direction), distance);
    }

    void begin() const {
        if (get(restart) != 0) {
            MEM_W(0x4C, get(active_matrix)) = 0;
            set(restart, 0);
        }
        if (secondary) return;
        frame.call(vec3_copy, at(old_chase_position), at(chase_position));
        frame.call(vec3_copy, at(old_position), at(position));
        frame.call(vec3_copy, at(old_track_position), at(track_position));
    }

    // Straight flights of five seconds each, between fades.
    void fly() const {
        set(view_kind, on_flight);
        set(active_matrix, int32_t(at(forward)));
        const auto left = [&] { return load_float(rdram, flight_left); };
        if (0.0f < left()) {
            frame.call(vec3_add_scaled_in_place, at(position), flight_speed, load_float(rdram, sample_seconds));
            store_float(rdram, flight_left, 0, left() - load_float(rdram, sample_seconds));
            if (global(leaving) != 0) return;
            const auto level = [&](float seconds, uint32_t rate) {
                return int32_t(seconds * load_float(rdram, address(rate)) * 255.0f);
            };
            if (4.25f < left()) MEM_W(0, fade) = level(left() - 4.25f, 0x8009A564);
            else if (left() < 0.75f) MEM_W(0, fade) = level(0.75f - left(), 0x8009A568);
            else MEM_W(0, fade) = 0;
            return;
        }
        MEM_W(0, flight_camera) = 0;
        gpr flight;
        do {
            const int32_t next = global(flight_next);
            if (next >= word(rdram, track(), 0xEC)) {
                frame.call(race_leave);
                return;
            }
            flight = ADD32(word(rdram, track(), 0xE8), uint32_t(next) * 0x38);
            MEM_W(0, flight_next) = next + 1;
        } while ((MEM_HU(0x34, flight) >> (uint32_t(global(course)) & 31) & 1) != 0); // hidden on this course

        MEM_W(0, flight_camera) = int32_t(flight);
        frame.call(vec3_copy, at(forward), ADD32(flight, 0x18));
        frame.call(vec3_cross, at(side), world_up, at(forward));
        frame.call(vec3_normalize_in_place, at(side));
        frame.call(vec3_cross, at(up), at(forward), at(side));
        frame.call(vec3_copy, at(position), flight);
        frame.call(vec3_subtract, flight_speed, ADD32(flight, 0xC), flight);
        frame.call(vec3_scale_in_place, flight_speed, 0.2f);
        store_float(rdram, flight_left, 0, 5.0f);
        MEM_W(0, fade) = 0xFF;
        MEM_W(0, fade_step) = 0;
    }

    // Takes camera `key` of the track, unless the scene already uses it.
    // Returns false when the scene turned to another car instead.
    bool take_key(int32_t key) const {
        const auto entry = [&] { return word(rdram, ADD32(word(rdram, track(), 0xC8), uint32_t(key) * 4)); };
        for (;;) {
            if (entry() == get(key_field)) {
                set(attract_left, 0);
                return true;
            }
            if (global(race_mode) != 0x11) break;
            // The introduction keeps the first camera of its script at first.
            if (load_float(rdram, wdc::car::object(0), distance_field) < 10.0f) {
                const int32_t first = course_key(word(rdram, track(), 0x5C));
                if (first != key) {
                    key = first;
                    continue;
                }
            }
            MEM_W(0, intro_cameras) = global(intro_cameras) + 1;
            break;
        }
        if (global(race_mode) == 4) {
            // Two players: a new camera shows whoever is ahead.
            const int32_t number = (int32_t(car()) - int32_t(wdc::car::cars)) / int32_t(wdc::car::car_bytes);
            const gpr other = wdc::car::object(number ^ 1);
            if (word(rdram, other, place) < word(rdram, car(), place)) {
                frame.call(scene_turn_to_car, scene, other);
                frame.call(chase_camera_go_behind_target, at(chase));
                if (get(mirror) != 0) frame.call(scene_turn_to_car, get(mirror), other);
                return false;
            }
        }
        set(key_field, entry());
        switch (word(rdram, get(key_field)) & ~0x380) {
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
        set(key_point, 0);
        set_real(key_time, 0.0f);
        set(attract_left, 0);
        return true;
    }
    // Without cameras on the driving line: six views, 480 frames each.
    void cycle_views() const {
        set(key_field, 0);
        if (!secondary) set(attract_left, get(attract_left) - 1);
        if (get(attract_left) >= 0) return;
        set(attract_view, get(attract_view) + 1);
        if (get(attract_view) == 6) set(attract_view, 0);
        set(attract_left, 480);
        view(word(rdram, ADD32(attract_views, uint32_t(get(attract_view)) * 4)));
        turn((get(attract_view) & 1) != 0 ? turned : 0.0f);
    }
    void choose_camera(bool from_script) const {
        for (;;) {
            int32_t key;
            if (from_script) {
                if (get(key_field) == 0) MEM_W(0, script_step) = word(rdram, track(), 0x5C);
                key = course_key(global(script_step));
            } else {
                if (get(hold) >= 0) {
                    if (!secondary) set(hold, get(hold) - 1);
                    set(attract_left, 0);
                    break;
                }
                const gpr line = word(rdram, car(), line_field);
                if (line == 0) {
                    cycle_views();
                    break;
                }
                key = course_key(line);
            }
            if (take_key(key)) break;
            from_script = false;
        }
        set(hud_shown, get(view_kind) == 0 || get(view_kind) == 1);
    }

    // Views fixed to the car. Its model starts with the driver's eye point.
    void view_from_car() const {
        const int32_t kind = get(view_kind);
        if (kind == on_bonnet && get(mirror) != 0)
            frame.call(camera_set_view_angle, word(rdram, get(mirror), active_matrix),
                       real(0x100) * load_float(rdram, address(0x8009A5B0)));
        frame.call(matrix_copy, at(forward), ADD32(car(), car_rotation));
        const auto reverse = [&] {
            frame.call(vec3_negate_in_place, at(forward));
            frame.call(vec3_negate_in_place, at(side));
        };
        const auto eye = [&](int field) { return load_float(rdram, word(rdram, car()), field); };
        switch (kind) {
        case 0: case 1:
            move(forward, eye(4));
            move(up, eye(0xC));
            if (get(look_back) != 0) reverse();
            break;
        case in_mirror:
            move(forward, eye(4));
            move(up, eye(0xC) + load_float(rdram, address(0x8009A5A8)) + load_float(rdram, address(0x8009A5AC)));
            reverse();
            break;
        case ahead:
            move(forward, load_float(rdram, car(), 0x2B0) * 0.75f);
            move(up, 0.6f);
            break;
        default: // over either side
            move(forward, load_float(rdram, car(), 0x2A4) * 1.5f);
            move(side, load_float(rdram, address(kind == on_left ? 0x8009A5B4 : 0x8009A5B8)));
            move(up, 0.6f);
            break;
        }
    }

    uint32_t key_flags() const { return uint32_t(word(rdram, get(key_field))); }
    // A key's points: their count, then a position and a float32 duration or
    // length each. With `aims`, half of them are the points to look at.
    struct Points {
        gpr data;
        int32_t count;
        gpr position(int32_t i) const { return address(uint32_t(data) + uint32_t(i) * 16 + 4); }
        float length(const uint8_t* rdram, int32_t i) const { return load_float(rdram, position(i), 12); }
    };
    // Stack locals whose addresses the callees see.
    gpr eye_point() const { return frame.local(0x108); }
    gpr aim_point() const { return frame.local(0x114); }

    void spline(gpr matrix, const Points& points, int32_t i, float weight) const {
        const int32_t n = points.count;
        frame.call(path_place_at, matrix, points.data, i, weight, 0, n);
        frame.call(vec3_copy, eye_point(), ADD32(matrix, 0x30));
        if ((key_flags() & aims) == 0) return;
        frame.call(path_place_at, matrix, points.data, i + n + 1, weight, n + 1, n + n + 1);
        frame.call(vec3_copy, aim_point(), ADD32(matrix, 0x30));
    }

    // The introduction's own fade to its last camera and out.
    void fade_introduction(const Points& points, int32_t segment) const {
        for (int channel = 0; channel < 3; ++channel) MEM_W(channel * 4, fade_color) = 0xFF;
        const int32_t camera = global(intro_cameras), total = word(rdram, points.data);
        if (camera == 1) {
            frame.call(vec3_copy, points.position(total), ADD32(wdc::car::object(0), car_position));
        } else if (camera == 0xF) {
            if (total - segment < 3) {
                if (global(leaving) == 0) frame.call(race_leave);
                return;
            }
            const float facing = frame.call_float(vec3_dot, ADD32(car(), car_rotation), get(active_matrix));
            const int32_t level = int32_t(-facing * load_float(rdram, address(0x8009A5BC)));
            MEM_W(0, fade) = level / (word(rdram, points.data) - segment);
            if (global(fade) >= 0x100) MEM_W(0, fade) = 0xFF;
        }
    }

    // Moves along the points in time. Returns false when the camera script goes
    // on to its next entry instead.
    bool follow_time(const Points& points, gpr line) const {
        if (mode() == scripted && global(brightness) != 0 && global(brightness) < 0xC0)
            MEM_W(0, brightness) = global(brightness) + 2;
        const auto point = [&] { return get(key_point); };
        if (point() >= points.count) {
            set(key_point, 0);
            set_real(key_time, 0.0f);
        }
        if (!secondary)
            set_real(key_time, real(key_time) + load_float(rdram, sample_seconds) * load_float(rdram, get(key_field), 8));
        while (points.length(rdram, point()) < real(key_time)) {
            set_real(key_time, real(key_time) - points.length(rdram, point()));
            set(key_point, point() + 1);
            if (point() < points.count) continue;
            if ((key_flags() & repeats) != 0) {
                if (mode() == scripted && global(brightness) == 0) MEM_W(0, brightness) = 2;
                set(key_point, 0);
            } else if (mode() == scripted) {
                set(key_point, 0);
                MEM_W(0, script_step) = word(rdram, global(script_step));
                return false;
            } else {
                set(key_point, points.count - 1);
                set_real(key_time, points.length(rdram, point()));
                break;
            }
        }
        const float length = points.length(rdram, point());
        if (length == 0.0f) frame.call(vec3_copy, eye_point(), points.position(point()));
        else spline(frame.local(0xA4), points, point(), real(key_time) / length);
        if ((key_flags() & relative) != 0) {
            frame.call(vec3_subtract_in_place, eye_point(), ADD32(line, 0x28));
            frame.call(vec3_add_in_place, eye_point(), ADD32(car(), car_position));
        }
        return true;
    }

    // Moves along the points with the car, one for each driving line segment.
    void follow_line(const Points& points, gpr line, int32_t segment) const {
        const auto node = [&](int32_t i) { return ADD32(line, uint32_t(i) * 24); };
        const float along = load_float(rdram, car(), along_field);
        if (segment < points.count) {
            const float length = load_float(rdram, node(segment), 0x34);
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
        if (segment < word(rdram, line, 8)) {
            const gpr from = ADD32(node(segment), 0x28);
            frame.call(vec3_direction_between, centre, from, ADD32(node(segment), 0x40));
            frame.call(vec3_add_scaled, centre, from, centre, along);
        } else {
            frame.call(vec3_copy, centre, ADD32(node(word(rdram, line, 8)), 0x28));
        }
        frame.call(vec3_subtract_in_place, eye_point(), centre);
        frame.call(vec3_add_in_place, eye_point(), ADD32(car(), car_position));
    }

    // Returns false when the camera script goes on to its next entry.
    bool view_from_key() const {
        const gpr matrix = at(track_camera), data = word(rdram, get(key_field), 4);
        if ((key_flags() & moves) != 0) {
            const gpr line = word(rdram, car(), line_field);
            const int32_t segment = word(rdram, car(), segment_field);
            const int32_t total = word(rdram, data);
            const Points points{data, (key_flags() & aims) != 0 ? total >> 1 : total};
            if (global(race_mode) == 0x11) fade_introduction(points, segment);
            if ((key_flags() & timed) == 0) follow_line(points, line, segment);
            else if (!follow_time(points, line)) return false;
            frame.call(camera_move_to_point, matrix, eye_point());
        }
        if ((key_flags() & fixed) != 0)
            frame.call(matrix_look_at_point, matrix, world_up, ADD32(data, 0x14), ADD32(data, 4));
        if ((key_flags() & looks) == 0) frame.call(aimed_camera_measure_target_distance, matrix);
        else if ((key_flags() & aims) != 0) frame.call(aimed_camera_turn_to_point, matrix, aim_point());
        else frame.call(aimed_camera_turn_to_target, matrix);
        if ((key_flags() & zooms) != 0) frame.call(trackside_camera_zoom, matrix);
        if ((key_flags() & rolls) != 0) {
            const gpr key = word(rdram, get(key_field), 4);
            const Points points{key, word(rdram, key)};
            frame.call(vec3_rotate_around_axis, at(track_up), load_float(rdram, points.position(points.count), 16), matrix);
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
        add_travel(chase_position, old_chase_position, chase_forward, chase_travelled);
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

            const int32_t kind = get(view_kind);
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
    wdc_require_guest_range(scene, 0x1418, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x130);
    Scene{rdram, frame, scene, secondary != 0, secondary}.update();
}
