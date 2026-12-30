#include "car_dynamics.h"
#include "guest_memory.h"
#include <initializer_list>

extern "C" {
void wall_car_box_is_behind(uint8_t*, recomp_context*);
void wall_car_box_crosses(uint8_t*, recomp_context*);
void wall_test_car_separation(uint8_t*, recomp_context*);
void wall_impulse(uint8_t*, recomp_context*);
void euler_angle_rates(uint8_t*, recomp_context*);
}

// A car against the track's walls, seen from above. The car is a box; a wall
// is a segment in a ring of candidates at `contacts`:
//   +0x00 start and +0x0C end (float32[3]);
//   +0x18 a line as unit normal and distance (float32[4]): the one that last
//   separated the wall from the car, or the wall's own line when they touch;
//   +0x28 s32 what that line is, +0x2C the same before the last contact.
// Game thread.
namespace {
using namespace wdc::dynamics;
constexpr int segment_start = 0x00, segment_end = 0x0C, line = 0x18, kind = 0x28, last_kind = 0x2C;
constexpr int32_t touching_wall = 0, wall_line = 1, past_start = 2, past_end = 3, unknown = -1;

constexpr gpr half_size = address(0x8007E7C0); // float32 length, width: 2.22, 0.996
constexpr gpr corners = address(0x8007E7D0);   // float32[4][2], car axes
constexpr float reach = 7.0f;                  // no part of a car is further from its centre
// The contact being resolved.
constexpr gpr roll_and_pitch = address(0x800B1BA0); // float32 sine and cosine of each
constexpr int sin_roll = 0, cos_roll = 4, sin_pitch = 8, cos_pitch = 12;
constexpr gpr level_forward = address(0x800B1BB0), level_left = address(0x800B1BC0); // float32[3]
constexpr gpr impossible_corner_text = address(0x8009A810), impossible_end_text = address(0x8009A828);

// A box against a line: how far its centre is, and half its extent along each
// of its own axes, both measured along the line's normal.
struct Extent { float distance, length, width; };
float line_distance(const wdc::guest::Frame& frame, uint8_t* rdram, gpr of, gpr point) {
    return frame.call_float(dot, of, point) - load_float(rdram, of, 0xC);
}
Extent extent(const wdc::guest::Frame& frame, uint8_t* rdram, gpr of, gpr matrix, gpr half, float distance) {
    wdc_require_guest_range(matrix, 0x40, 4);
    wdc_require_guest_range(half, 8, 4);
    const float length = frame.call_float(dot, matrix, of) * load_float(rdram, half);
    const float width = frame.call_float(dot, ADD32(matrix, 0x10), of) * load_float(rdram, half, 4);
    return {distance, length, width};
}
}

// wall_car_box_is_behind(line, rotation, position, half size): -1 when any corner of
// the box is behind the line, 0 when the whole box is in front.
extern "C" void wall_car_box_is_behind(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 16, 4);
    wdc_require_guest_range(ctx->r6, 12, 4);
    const gpr of = ctx->r4, matrix = ctx->r5, centre = ctx->r6, half = ctx->r7;
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    const float distance = line_distance(frame, rdram, of, centre);
    int32_t result = 0;
    if (!(distance > reach)) {
        const auto [d, l, w] = extent(frame, rdram, of, matrix, half, distance);
        if (d + l + w < 0.0f || d + l < w || d - l + w < 0.0f || d - l < w) result = -1;
    }
    ctx->r2 = result;
}

// wall_car_box_crosses(line, rotation, position, half size): -1 when the line cuts
// the box, 0 when every corner is on the centre's side.
extern "C" void wall_car_box_crosses(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 16, 4);
    wdc_require_guest_range(ctx->r6, 12, 4);
    const gpr of = ctx->r4, matrix = ctx->r5, centre = ctx->r6, half = ctx->r7;
    const wdc::guest::Frame frame(rdram, ctx, 0x20);
    const float distance = line_distance(frame, rdram, of, centre);
    int32_t result = 0;
    if (!(magnitude(distance) > reach)) {
        const auto [d, l, w] = extent(frame, rdram, of, matrix, half, distance);
        const bool front = d > 0.0f;
        if ((d + l + w > 0.0f) != front || (w < d + l) != front || (d - l + w > 0.0f) != front || (w < d - l) != front)
            result = -1;
    }
    ctx->r2 = result;
}

// wall_test_car_separation(contact, car, state): whether the car touches a wall: -1,
// or 0 with a line that separates them, which is tried first the next time.
// The candidates are the wall's own line, then the car's sides past either end
// of the wall. car_rotation_matrix must have placed the car's axes for the state.
extern "C" void wall_test_car_separation(uint8_t* rdram, recomp_context* ctx) {
    const gpr contact = ctx->r4, car = ctx->r5, centre = ctx->r6;
    wdc_require_guest_range(contact, contact_bytes, 4);
    wdc_require_guest_range(car, object_bytes, 4);
    wdc_require_guest_range(centre, state_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x60);
    const Reals wall(rdram, contact), candidate(rdram, frame.local(0x50)), along(rdram, frame.local(0x40));
    const gpr matrix = ADD32(car, rotation), known = wall.at(line);
    const auto is = [&] { return int32_t(MEM_W(kind, contact)); };
    const auto clear_of = [&](recomp_func_t* test, gpr of) {
        return int32_t(frame.call(test, of, matrix, centre, half_size)) == 0;
    };
    const auto separate = [&](int32_t found) {
        frame.call(copy, known, candidate.at(0));
        wall[line + 0xC] = candidate[0xC];
        MEM_W(kind, contact) = found;
        ctx->r2 = 0;
    };

    // The line that separated them last time.
    const int32_t before = is();
    const bool across = before == wall_line || (before == touching_wall && MEM_W(last_kind, contact) == wall_line);
    if (before != unknown && clear_of(across ? wall_car_box_crosses : wall_car_box_is_behind, known)) {
        if (is() == touching_wall) MEM_W(kind, contact) = MEM_W(last_kind, contact);
        ctx->r2 = 0;
        return;
    }

    if (is() != wall_line) {
        candidate[0] = wall[segment_end + 4] - wall[segment_start + 4];
        candidate[4] = wall[segment_start] - wall[segment_end];
        candidate[8] = 0.0f;
        frame.call(normalize, candidate.at(0));
        candidate[0xC] = wall[segment_end + 4] * candidate[4] + candidate[0] * wall[segment_end];
        if (clear_of(wall_car_box_crosses, candidate.at(0))) return separate(wall_line);
    }

    along[0] = wall[segment_start] - wall[segment_end];
    along[4] = wall[segment_start + 4] - wall[segment_end + 4];
    along[8] = 0.0f;
    frame.call(normalize, along.at(0));
    for (const int32_t end : {past_start, past_end}) {
        const gpr point = wall.at(end == past_start ? segment_start : segment_end);
        for (const int side : {forward, left}) {
            // The side of the car facing this end, level with the ground.
            const gpr axis = ADD32(car, side);
            const float facing = frame.call_float(dot, along.at(0), axis);
            if (end == past_start ? facing > 0.0f : facing < 0.0f) {
                frame.call(copy, candidate.at(0), axis);
            } else {
                candidate[0] = -load_float(rdram, axis);
                candidate[4] = -load_float(rdram, axis, 4);
            }
            candidate[8] = 0.0f;
            frame.call(normalize, candidate.at(0));
            candidate[0xC] = frame.call_float(dot, candidate.at(0), point);
            if (clear_of(wall_car_box_is_behind, candidate.at(0))) return separate(end);
        }
    }
    if (const int32_t now = is(); now != touching_wall) {
        MEM_W(last_kind, contact) = now;
        MEM_W(kind, contact) = touching_wall;
    }
    ctx->r2 = -1;
}

// wall_find_touched(car, state): the first candidate wall the car touches, or 0.
extern "C" void wall_find_touched(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4, state = ctx->r5;
    wdc_require_guest_range(car, object_bytes, 4);
    wdc_require_guest_range(state, state_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x30);
    gpr found = 0;
    for (int32_t i = MEM_W(contact_first, car); i != int32_t(MEM_W(contact_end, car));) {
        wdc_require_guest_index(i, contact_capacity);
        const gpr contact = ADD32(car, contacts + i * contact_bytes);
        if (int32_t(frame.call(wall_test_car_separation, contact, car, state)) == -1) {
            found = contact;
            break;
        }
        if (++i >= contact_capacity) i -= contact_capacity;
    }
    ctx->r2 = found;
}

// euler_angle_rates(out, state): Euler angle rates, as in car_state_derivative.
extern "C" void euler_angle_rates(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 12, 4);
    wdc_require_guest_range(ctx->r5, state_bytes, 4);
    const Reals rates(rdram, ctx->r4), turning(rdram, ADD32(ctx->r5, angular_velocity)), angle(rdram, roll_and_pitch);
    const float sr = angle[sin_roll], cr = angle[cos_roll], sp = angle[sin_pitch], cp = angle[cos_pitch];
    const float inverse = 1.0f / ((sr * sr + cr) * cp);
    const float x = turning[0], y = turning[4], z = turning[8];
    rates[0] = x + sp * (z + sr * y) * inverse;
    rates[4] = (cp * cr * y - z * (sr * cp)) * inverse;
    rates[8] = (y * sr + z) * inverse;
}

// wall_impulse(state, car, arm x, arm y, normal, Euler rates, approach):
// the impulse of a wall hit. `arm` is the lever (-y, x) of the point that was
// hit. It rebounds at a tenth of its approach speed, and never slower than
// one metre a second would. Changes velocity and yaw rate only.
extern "C" void wall_impulse(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, state_bytes, 4);
    wdc_require_guest_range(ctx->r5, object_bytes, 4);
    wdc_require_guest_range(MEM_W(0x10, ctx->r29), 8, 4);
    wdc_require_guest_range(MEM_W(0x14, ctx->r29), 12, 4);
    const Reals state(rdram, ctx->r4), car(rdram, ctx->r5), arguments(rdram, ctx->r29);
    const float arm_x = std::bit_cast<float>(int32_t(ctx->r6)), arm_y = std::bit_cast<float>(int32_t(ctx->r7));
    const Reals normal(rdram, MEM_W(0x10, ctx->r29)), rates(rdram, MEM_W(0x14, ctx->r29));
    float change = -1.1f * arguments[0x18];
    if (magnitude(change) < 1.0f) change = sign(change);

    const float lever = normal[4] * arm_y + arm_x * normal[0];
    const float impulse = change / (car[inverse_mass] + lever * lever * car[inverse_yaw_inertia]);
    state[velocity] = normal[0] * (impulse * car[inverse_mass]) + state[velocity];
    state[velocity + 4] = normal[4] * (impulse * car[inverse_mass]) + state[velocity + 4];

    // The new yaw rate, back about the car's axes.
    const Reals angle(rdram, roll_and_pitch), turning(rdram, state.at(angular_velocity));
    const float yaw_rate = lever * impulse * car[inverse_yaw_inertia] + rates[8];
    turning[0] = rates[0] - yaw_rate * angle[sin_pitch];
    turning[4] = rates[4] + yaw_rate * angle[sin_roll] * angle[cos_pitch];
    turning[8] = yaw_rate * angle[cos_pitch] * angle[cos_roll] - rates[4] * angle[sin_roll];
}

// wall_hit_response(contact, car, state): bounces a car off the wall it
// touches. Against the wall's face the nearest corner hits, or the second
// nearest when that one already moves away; otherwise an end of the wall hits
// the car's side. The hit costs a tenth of the speed.
extern "C" void wall_hit_response(uint8_t* rdram, recomp_context* ctx) {
    const gpr contact = ctx->r4, at = ctx->r5;
    wdc_require_guest_range(contact, contact_bytes, 4);
    wdc_require_guest_range(at, object_bytes, 4);
    wdc_require_guest_range(ctx->r6, state_bytes, 4);
    const Reals wall(rdram, contact), car(rdram, at), state(rdram, ctx->r6);
    const wdc::guest::Frame frame(rdram, ctx, 0xE8);
    const Reals angle(rdram, roll_and_pitch), ahead(rdram, level_forward), side(rdram, level_left);
    angle[sin_roll] = frame.call_float(sine, float(state[roll]));
    angle[cos_roll] = frame.call_float(cosine, float(state[roll]));
    angle[sin_pitch] = frame.call_float(sine, float(state[pitch]));
    angle[cos_pitch] = frame.call_float(cosine, float(state[pitch]));
    ahead[0] = car[forward];
    ahead[4] = car[forward + 4];
    ahead[8] = 0.0f;
    side[0] = car[left];
    side[4] = car[left + 4];
    side[8] = 0.0f;
    frame.call(normalize, ahead.at(0));
    frame.call(normalize, side.at(0));
    const Reals rates(rdram, frame.local(0xDC));
    frame.call(euler_angle_rates, rates.at(0), state.at(0));

    const gpr normal = wall.at(line), moving = state.at(velocity);
    struct Lever { float x, y; }; // (-y, x) of the point that hits, from the centre
    const auto approach = [&](Lever arm) {
        return wall[line + 4] * (state[velocity + 4] + rates[8] * arm.y) +
            (state[velocity] + rates[8] * arm.x) * wall[line];
    };
    const auto bounce = [&](Lever arm, float speed) {
        if (car[wall_impact] == 0.0f) car[wall_impact] = speed;
        frame.call(wall_impulse, state.at(0), at, arm.x, arm.y, normal, rates.at(0), speed);
    };

    if (const int32_t found = MEM_W(kind, contact); found != wall_line) {
        const int end = found == past_start ? segment_start : segment_end;
        const Lever arm{-(wall[end + 4] - state[position + 4]), wall[end] - state[position]};
        frame.call(scale, moving, moving, 0.9f);
        float speed = approach(arm);
        if (speed > 0.0f) {
            frame.call(print, impossible_end_text);
            speed = -1.0f;
        }
        bounce(arm, speed);
        return;
    }

    float distance = frame.call_float(dot, normal, state.at(position)) - wall[line + 0xC];
    if (distance < 0.0f) { // face the line towards the car
        distance = -distance;
        for (int i = 0; i < 16; i += 4) wall[line + i] = -wall[line + i];
    }
    const auto [d, l, w] = extent(frame, rdram, normal, car.at(rotation), half_size, distance);
    const float gaps[4] = {magnitude(d + l + w), magnitude(d + l - w), magnitude(d - l + w), magnitude(d - l - w)};
    int nearest = 0, second = 0;
    float smallest = 99999.0f, next = 99999.0f;
    for (int i = 0; i < 4; ++i) {
        if (gaps[i] < smallest) {
            next = smallest;
            second = nearest;
            smallest = gaps[i];
            nearest = i;
        } else if (gaps[i] < next) {
            next = gaps[i];
            second = i;
        }
    }
    const auto corner = [&](int index) {
        const Reals from(rdram, ADD32(corners, index * 8));
        return Lever{-from[0] * ahead[4] - side[4] * from[4], side[0] * from[4] + from[0] * ahead[0]};
    };
    Lever arm = corner(nearest);
    float speed = approach(arm);
    if (speed > 0.0f) {
        arm = corner(second);
        speed = approach(arm);
    }
    const gpr push = frame.local(0x8C);
    frame.call(scale, moving, moving, 0.9f);
    frame.call(scale, push, normal, 0.5f);
    frame.call(add_to, moving, push);
    if (speed > 0.0f) {
        frame.call(print, impossible_corner_text, at);
        return;
    }
    bounce(arm, speed);
}
