#include "car_dynamics.h"
#include "game_vfx.h"
#include "game_car.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include <initializer_list>

extern "C" {
void rotation_multiply(uint8_t*, recomp_context*); // out, a, b: 3x3 product a * b
void vec3_length_squared(uint8_t*, recomp_context*); // vector: f0 length squared
void vec2_copy(uint8_t*, recomp_context*);
void vec2_negate(uint8_t*, recomp_context*);
void vec2_add_in_place(uint8_t*, recomp_context*);
void vec2_add(uint8_t*, recomp_context*);
void vec2_subtract_in_place(uint8_t*, recomp_context*);
void vec2_subtract(uint8_t*, recomp_context*);
void vec2_scale_in_place(uint8_t*, recomp_context*);
void vec2_scale(uint8_t*, recomp_context*);
void vec2_dot(uint8_t*, recomp_context*);
void rotation_transpose(uint8_t*, recomp_context*); // out, a: transpose, translation row kept
void car_contact_impulse(uint8_t*, recomp_context*);
void car_boxes_overlap(uint8_t*, recomp_context*);
void car_axes_to_world_flat(uint8_t*, recomp_context*);
void world_to_car_axes_flat(uint8_t*, recomp_context*);
void car_outline_clip(uint8_t*, recomp_context*);
void car_outline_debug_print(uint8_t*, recomp_context*);
void car_overlap_centroid(uint8_t*, recomp_context*);
void car_contact_resolve_pair(uint8_t*, recomp_context*);
}

// Contacts between cars. Two cars are boxes of the same size. When the boxes
// meet, the overlap of their outlines seen from above gives one contact point,
// and an impulse at that point pushes them apart in the horizontal plane.
// Game thread, once per simulation sample, after every car has moved.
namespace {
using namespace wdc::dynamics;
using wdc::guest::Frame, wdc::guest::high_word, wdc::guest::low_word;

constexpr int corner_count = 4, point_bytes = 8;
constexpr int line_distance = 8; // float32, behind the float32[2] normal of a line

// Guest routines on horizontal vectors, float32[2].
constexpr auto copy_flat = vec2_copy;       // out, source
constexpr auto negate_flat = vec2_negate;     // in place
constexpr auto add_to_flat = vec2_add_in_place;     // out += vector
constexpr auto add_flat = vec2_add;        // out, a, b
constexpr auto subtract_from_flat = vec2_subtract_in_place; // out -= vector
constexpr auto subtract_flat = vec2_subtract;   // out, a, b
constexpr auto scale_by_flat = vec2_scale_in_place;   // out *= factor
constexpr auto scale_flat = vec2_scale;      // out, vector, factor
constexpr auto dot_flat = vec2_dot;        // a, b: f0
constexpr auto to_world_flat = car_axes_to_world_flat;   // out, car-axes vector, rotation
constexpr auto to_car_flat = world_to_car_axes_flat;     // out, world vector, rotation
constexpr auto length_squared = vec3_length_squared;  // three floats: f0

// One car in a contact. `lever` runs from its centre of mass to the contact
// and `speed` is its velocity there; both are world axes.
struct Side {
    gpr car;
    Reals lever, speed;
};
}

// car_contact_impulse(car, arm, other car, other arm, normal, speed): changes the
// velocity of `car` by its share of the impulse that changes the two cars'
// relative speed along the normal by `speed`, m/s. An arm is a lever turned
// left by 90 degrees, so its dot product with the normal is the turning arm.
// The yaw inertia counts five times, which damps spinning.
extern "C" void car_contact_impulse(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, object_bytes, 4);
    wdc_require_guest_range(ctx->r7, object_bytes, 4);
    wdc_require_guest_range(wdc::guest::argument(rdram, ctx, 7), 8, 4);
    const auto real = [](gpr bits) { return std::bit_cast<float>(uint32_t(bits)); };
    const Reals car(rdram, ctx->r4), other(rdram, ctx->r7);
    const float arm_x = real(ctx->r5), arm_y = real(ctx->r6);
    const float other_x = std::bit_cast<float>(wdc::guest::argument(rdram, ctx, 5)), other_y = std::bit_cast<float>(wdc::guest::argument(rdram, ctx, 6));
    const Reals normal(rdram, wdc::guest::argument(rdram, ctx, 7));
    const float speed = std::bit_cast<float>(wdc::guest::argument(rdram, ctx, 8));

    const float turning = normal[Vec3::y] * arm_y + arm_x * normal[Vec3::x];
    const float other_turning = normal[Vec3::y] * other_y + other_x * normal[Vec3::x];
    const float yields = car[inverse_yaw_inertia] * 0.2f;
    const float impulse = speed / (car[inverse_mass] + other[inverse_mass] + turning * turning * yields
        + other_turning * other_turning * (other[inverse_yaw_inertia] * 0.2f));
    const float push = impulse * car[inverse_mass];
    car[velocity] = normal[Vec3::x] * push + car[velocity];
    car[velocity + Vec3::y] = normal[Vec3::y] * push + car[velocity + Vec3::y];
    car[angular_velocity + Vec3::z] = turning * impulse * yields + car[angular_velocity + Vec3::z];
}

// car_boxes_overlap(rotation, offset, half size, other half size): 1 when two
// boxes overlap. `rotation` takes the other box's axes to this one's, and
// `offset` is the distance between centres in this box's axes. This is the
// separating axis test: three face normals of each box, and the nine cross
// products of their edges.
extern "C" void car_boxes_overlap(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    wdc_require_guest_range(ctx->r5, Vec3::bytes, 4);
    wdc_require_guest_range(ctx->r6, Vec3::bytes, 4);
    wdc_require_guest_range(ctx->r7, Vec3::bytes, 4);
    const auto element = [&](int row, int column) { return load_float(rdram, ctx->r4, row * Matrix::row_bytes + column * 4); };
    const auto offset = [&](int axis) { return load_float(rdram, ctx->r5, axis * 4); };
    const auto half = [&](int axis) { return load_float(rdram, ctx->r6, axis * 4); };
    const auto other = [&](int axis) { return load_float(rdram, ctx->r7, axis * 4); };
    const auto size = [&](int row, int column) { return magnitude(element(row, column)); };

    bool overlap = true;
    for (int i = 0; i < 3; ++i) {
        const float own_face = half(i) + other(0) * size(i, 0) + other(1) * size(i, 1) + other(2) * size(i, 2);
        overlap &= magnitude(offset(i)) <= own_face;
        const float along = offset(0) * element(0, i) + offset(1) * element(1, i) + offset(2) * element(2, i);
        const float other_face = other(i) + half(0) * size(0, i) + half(1) * size(1, i) + half(2) * size(2, i);
        overlap &= magnitude(along) <= other_face;
    }
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) {
        const int next = (i + 1) % 3, last = (i + 2) % 3;
        const float along = offset(last) * element(next, j) - offset(next) * element(last, j);
        const int p = i == 0 ? 1 : 0, q = i == 2 ? 1 : 2; // the axes other than i, and other than j
        const int s = j == 0 ? 1 : 0, t = j == 2 ? 1 : 2;
        const float reach = half(p) * size(q, j) + half(q) * size(p, j) + other(s) * size(i, t) + other(t) * size(i, s);
        overlap &= magnitude(along) <= reach;
    }
    ctx->r2 = overlap;
}

// car_axes_to_world_flat(out, vector, rotation): a horizontal vector from car axes
// to world axes, ignoring the car's roll and pitch terms.
extern "C" void car_axes_to_world_flat(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 8, 4);
    wdc_require_guest_range(ctx->r5, 8, 4);
    wdc_require_guest_range(ctx->r6, Matrix::bytes, 4);
    const Reals out(rdram, ctx->r4), vector(rdram, ctx->r5), rows(rdram, ctx->r6);
    const float y = vector[Vec3::y], x = vector[Vec3::x];
    out[Vec3::x] = rows[Matrix::left] * y + x * rows[Matrix::forward];
    out[Vec3::y] = rows[Matrix::left + Vec3::y] * y + x * rows[Matrix::forward + Vec3::y];
}

// world_to_car_axes_flat(out, vector, rotation): the reverse of car_axes_to_world_flat.
extern "C" void world_to_car_axes_flat(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, 8, 4);
    wdc_require_guest_range(ctx->r5, 8, 4);
    wdc_require_guest_range(ctx->r6, Matrix::bytes, 4);
    const Reals out(rdram, ctx->r4), vector(rdram, ctx->r5), rows(rdram, ctx->r6);
    const float y = vector[Vec3::y], x = vector[Vec3::x];
    out[Vec3::x] = rows[Matrix::forward + Vec3::y] * y + x * rows[Matrix::forward];
    out[Vec3::y] = rows[Matrix::left + Vec3::y] * y + x * rows[Matrix::left];
}

// car_outline_clip(outline, count, line, out): clips a closed convex outline to
// the side of a line where normal . point < distance. Returns the new count and
// closes the result. Points within a millimetre of the line are inside. `out`
// needs room for two more points than `outline`.
extern "C" void car_outline_clip(uint8_t* rdram, recomp_context* ctx) {
    const gpr points = ctx->r4, line = ctx->r6, out = ctx->r7;
    const int32_t count = ctx->r5;
    wdc_require_guest_array(points, int64_t(count) + 1, point_bytes, 4);
    wdc_require_guest_range(line, line_distance + 4, 4);
    wdc_require_guest_array(out, int64_t(count) + 3, point_bytes, 4);
    const Frame frame(rdram, ctx, 0xA8);
    const gpr edge = frame.local(0x94), part = frame.local(0x8C);
    constexpr float tolerance = 0.001f, parallel = 0.00001f;
    const auto inside = [&](gpr point) {
        return frame.call_float(dot_flat, line, point) - load_float(rdram, line, line_distance) < tolerance;
    };
    int32_t kept = 0;
    const auto next_out = [&] { return ADD32(out, kept++ * point_bytes); };

    bool was_inside = inside(points);
    if (was_inside) frame.call(copy_flat, next_out(), points);
    for (int32_t i = 1; i <= count; ++i) {
        const gpr point = ADD32(points, i * point_bytes), previous = ADD32(point, -point_bytes);
        const bool is_inside = inside(point);
        if (is_inside != was_inside) {
            frame.call(subtract_flat, edge, point, previous);
            float along = frame.call_float(dot_flat, line, edge);
            if (magnitude(along) < parallel) along = sign(along) * parallel;
            const float start = frame.call_float(dot_flat, line, previous);
            frame.call(scale_flat, part, edge, (load_float(rdram, line, line_distance) - start) / along);
            frame.call(add_flat, next_out(), part, previous);
        }
        if (is_inside && i < count) frame.call(copy_flat, next_out(), point);
        was_inside = is_inside;
    }
    frame.call(copy_flat, ADD32(out, kept * point_bytes), out);
    ctx->r2 = kept;
}

// car_outline_debug_print(outline, count): prints an outline. Nothing calls it.
extern "C" void car_outline_debug_print(uint8_t* rdram, recomp_context* ctx) {
    const gpr points = ctx->r4;
    const int32_t count = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    if (count > 0) wdc_require_guest_array(points, count, point_bytes, 4);
    frame.call(print, rom_text::output_polygon_is);
    for (int32_t i = 0; i < count; ++i) {
        const double x = load_float(rdram, points, i * point_bytes + Vec3::x), y = load_float(rdram, points, i * point_bytes + Vec3::y);
        frame.call(print, rom_text::real_real, 0, high_word(x), low_word(x), high_word(y), low_word(y));
    }
}

// car_overlap_centroid(rotation, offset, half size, other half size, out): the
// centroid, in this car's axes, of the overlap of the two cars seen from above:
// the average of its corners. Returns the number of corners, 0 without overlap.
// The other car's size comes from the fixed corner table.
extern "C" void car_overlap_centroid(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, Matrix::bytes, 4);
    wdc_require_guest_range(ctx->r5, 8, 4);
    wdc_require_guest_range(ctx->r6, 8, 4);
    wdc_require_guest_range(wdc::guest::argument(rdram, ctx, 5), 8, 4);
    const gpr matrix = ctx->r4, offset = ctx->r5, half = ctx->r6, centroid = wdc::guest::argument(rdram, ctx, 5);
    const Frame frame(rdram, ctx, 0x50);
    const gpr line = frame.local(0x44); // normal, distance
    for (int i = 0; i < corner_count; ++i) {
        const gpr point = ADD32(globals::car_contact_outline, i * point_bytes);
        frame.call(to_world_flat, point, ADD32(globals::car_contact_corners, i * point_bytes), matrix);
        frame.call(subtract_from_flat, point, offset);
    }
    frame.call(copy_flat, ADD32(globals::car_contact_outline, corner_count * point_bytes), globals::car_contact_outline);

    int32_t count = corner_count;
    const auto clip = [&](float x, float y, float distance, gpr from, gpr to) {
        store_float(rdram, line, Vec3::x, x);
        store_float(rdram, line, Vec3::y, y);
        store_float(rdram, line, line_distance, distance);
        count = frame.call(car_outline_clip, from, count, line, to);
    };
    clip(1.0f, 0.0f, load_float(rdram, half, Vec3::x), globals::car_contact_outline, globals::car_contact_clipped);
    clip(-1.0f, 0.0f, load_float(rdram, line, line_distance), globals::car_contact_clipped, globals::car_contact_outline);
    clip(0.0f, 1.0f, load_float(rdram, half, Vec3::y), globals::car_contact_outline, globals::car_contact_clipped);
    clip(0.0f, -1.0f, load_float(rdram, line, line_distance), globals::car_contact_clipped, globals::car_contact_outline);

    store_float(rdram, centroid, Vec3::y, 0.0f);
    store_float(rdram, centroid, Vec3::x, 0.0f);
    if (count > 0) {
        gpr point = globals::car_contact_outline;
        do frame.call(add_to_flat, centroid, point);
        while (uint32_t(point = ADD32(point, point_bytes)) < uint32_t(ADD32(globals::car_contact_outline, count * point_bytes)));
    }
    if (count != 0) frame.call(scale_by_flat, centroid, 1.0f / float(count));
    ctx->r2 = count;
}

// car_contact_resolve_pair(car, other car): makes two cars bounce off each other when
// they touch. Each car in turn supplies the normal: the side of its box nearest
// to the contact. A pair that separates fast enough is left alone.
extern "C" void car_contact_resolve_pair(uint8_t* rdram, recomp_context* ctx) {
    wdc_require_guest_range(ctx->r4, object_bytes, 4);
    wdc_require_guest_range(ctx->r5, object_bytes, 4);
    const gpr car = ctx->r4, other = ctx->r5;
    const Frame frame(rdram, ctx, 0x1A8);
    const Reals half(rdram, frame.local(0x158));
    const gpr between = frame.local(0x19C), offset = frame.local(0x190);
    const gpr to_own = frame.local(0x118), relative = frame.local(0xD8), relative_inverse = frame.local(0x98);
    const Reals contact(rdram, frame.local(0x8C)), other_contact(rdram, frame.local(0x58));
    const Reals axis(rdram, frame.local(0x180));
    const gpr normal = frame.local(0x188), unused = frame.local(0x68);
    const Side own{car, {rdram, frame.local(0x168)}, {rdram, frame.local(0x84)}};
    const Side their{other, {rdram, frame.local(0x174)}, {rdram, frame.local(0x7C)}};
    const gpr own_rotation = ADD32(car, rotation), other_rotation = ADD32(other, rotation);

    wdc::guest::copy_words(rdram, half.at(0), globals::car_contact_half_size, Vec3::bytes);
    frame.call(subtract, between, car, other);
    if (frame.call_float(length_squared, between) > 49.0f) return; // 7 m apart
    frame.call(rotation_transpose, to_own, own_rotation);
    frame.call(rotation_multiply, relative, other_rotation, to_own);
    frame.call(rotation_transpose, relative_inverse, relative);
    frame.call(to_world, offset, between, to_own);
    if (int32_t(frame.call(car_boxes_overlap, relative_inverse, offset, half.at(0), half.at(0))) == 0) return;
    if (int32_t(frame.call(car_overlap_centroid, relative, offset, half.at(0), half.at(0), contact.at(0))) == 0) return;
    const double x = contact[Vec3::x], y = contact[Vec3::y];
    frame.call(print, rom_text::collision_centroid_reported_as_real_real, 0, high_word(x), low_word(x), high_word(y), low_word(y));

    frame.call(to_world_flat, own.lever.at(0), contact.at(0), own_rotation);
    frame.call(add_flat, their.lever.at(0), own.lever.at(0), ADD32(own_rotation, Matrix::position));
    frame.call(subtract_from_flat, their.lever.at(0), ADD32(other_rotation, Matrix::position));
    for (const Side& side : {own, their}) {
        const Reals body(rdram, side.car);
        side.speed[Vec3::x] = body[velocity] - body[angular_velocity + Vec3::z] * side.lever[Vec3::y];
        side.speed[Vec3::y] = body[angular_velocity + Vec3::z] * side.lever[Vec3::x] + body[velocity + Vec3::y];
    }

    // The outward normal of the owner's side nearest to the contact, and the
    // speed at which the other car leaves it: negative while they close in.
    const auto leaving = [&](bool own_axes, const Reals& at) {
        const float to_end = magnitude(half[Vec3::x] - magnitude(at[Vec3::x])), to_flank = magnitude(half[Vec3::y] - magnitude(at[Vec3::y]));
        const bool end = to_end < to_flank;
        axis[Vec3::x] = end ? sign(at[Vec3::x]) : 0.0f;
        axis[Vec3::y] = end ? 0.0f : sign(at[Vec3::y]);
        frame.call(to_world_flat, normal, axis.at(0), own_axes ? own_rotation : other_rotation);
        const float own_speed = frame.call_float(dot_flat, own.speed.at(0), normal);
        const float their_speed = frame.call_float(dot_flat, their.speed.at(0), normal);
        frame.call(scale_flat, unused, normal, 0.01f);
        return own_axes ? their_speed - own_speed : own_speed - their_speed;
    };
    // `flip` is the sign the ROM gives the other car's arm. It has no effect:
    // car_contact_impulse only uses the square of that arm.
    const auto bounce = [&](const Side& owner, const Side& striker, float speed, float flip) {
#ifndef WDC_ORACLE
        if (auto* effects = wdc::vfx::listening()) effects->cars_hit(rdram, owner.car, striker.car, owner.lever.at(0), normal, speed);
#endif
        if (speed > -0.5f) speed = -0.5f;
        float change = -(1.02f * speed);
        for (const gpr at : {striker.car, owner.car}) {
            const Reals body(rdram, at);
            if (body[scrape] < change) body[scrape] = change;
        }
        // Above 75 m/s the bounce adds almost nothing to stopping the approach.
        if (magnitude(0.02f * speed) > 1.5f) change = -speed * 1.001f;
        const auto push = [&](const Side& pushed, const Side& against) {
            frame.call(car_contact_impulse, pushed.car, -pushed.lever[Vec3::y], float(pushed.lever[Vec3::x]), against.car,
                -against.lever[Vec3::y] * flip, against.lever[Vec3::x] * flip, normal, change);
        };
        push(striker, owner);
        frame.call(negate_flat, normal);
        push(owner, striker);
    };

    const float speed = leaving(true, contact);
    // Slow cars that touch are kept apart even while they separate. The lengths
    // also take in the word after each two-word velocity, as the ROM does.
    float limit = 1.1f;
    if (frame.call_float(length_squared, own.speed.at(0)) > 10.0f
        && frame.call_float(length_squared, their.speed.at(0)) > 10.0f) limit = 0.1f;
    if (speed < limit) bounce(own, their, speed, 1.0f);

    frame.call(to_car_flat, other_contact.at(0), their.lever.at(0), other_rotation);
    const float other_speed = leaving(false, other_contact);
    if (other_speed < limit) bounce(their, own, other_speed, -1.0f);
}

// car_contacts_resolve_all(): resolves contacts between every pair of cars.
extern "C" void car_contacts_resolve_all(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const auto count = [&] { return int32_t(globals::race_car_count(rdram)); };
    const auto body = [](int32_t index) { return ADD32(wdc::car::object(index), in_car_record); };
    const int32_t cars = count();
    if (cars > 0) {
        wdc_require_guest_array(wdc::car::object(0), cars, wdc::car::car_bytes, 4);
        gpr at = body(0);
        do store_float(rdram, at, scrape, 0.0f);
        while (uint32_t(at = ADD32(at, wdc::car::car_bytes)) < uint32_t(body(cars)));
    }
    for (int32_t i = 0; i < count() - 1; ++i)
        for (int32_t j = i + 1; j < count(); ++j) frame.call(car_contact_resolve_pair, body(i), body(j));
}
