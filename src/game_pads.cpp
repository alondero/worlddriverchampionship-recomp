#include "guest_call.h"
#include "race_timebase.h"

#include <initializer_list>

extern "C" {
void pads_start_read(uint8_t*, recomp_context*); // controllers: start reading, if not started
void rumble_forbid_changes(uint8_t*, recomp_context*); // holds rumble back once more
void rumble_permit_changes(uint8_t*, recomp_context*); // holds rumble back once less
void stick_units_to_fraction(uint8_t*, recomp_context*); // record, stick units: -1 to 1
void input_hide_held_actions(uint8_t*, recomp_context*); // record, actions: hide until released
void stick_is_right_or_up(uint8_t*, recomp_context*); // record, timer, axis, action: repeat while the stick is right or up
void stick_is_left_or_down(uint8_t*, recomp_context*); // record, timer, axis, action: repeat while it is left or down
void stick_dead_zone_and_curve(uint8_t*, recomp_context*); // record, axis bits: dead zone and curve
void fault_note_failed_check(uint8_t*, recomp_context*); // text: keeps it for a crash report
void osContGetReadData_recomp(uint8_t*, recomp_context*);
void osContStartReadData_recomp(uint8_t*, recomp_context*);
void osRecvMesg_recomp(uint8_t*, recomp_context*);
}

// Reading the controllers, and the controller record: what the menus and the
// race make of one pad. input_map_controller_actions (src/game_input.cpp) fills a record from
// the pad on the input worker's thread. The game thread copies it to its own
// records at 800B7400 and uses the entries below on those.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;

// Record fields. Four records and a sample's length make a snapshot.
constexpr int actions = 0x00;       // u32, actions held and not hidden
constexpr int hidden = 0x04;        // u32, actions hidden until they are released
constexpr int up_timer = 0x08, down_timer = 0x0C, left_timer = 0x10, right_timer = 0x14; // float32 seconds, see Repeat
constexpr int stick_x = 0x18, stick_y = 0x1C, steering = 0x20; // float32, -1 to 1
constexpr int raw_x = 0x24, raw_y = 0x25, raw_steering = 0x26; // s8, the pad's units
constexpr int no_controller = 0x28; // s32
constexpr int pad = 0x74;           // OSContPad*
constexpr int snapshot = 0x78;
using wdc::timebase::snapshot_seconds; // float32
constexpr int right_action = 1, down_action = 2, left_action = 4, up_action = 8;

constexpr uint32_t pads = 0x800AAAE0; // OSContPad[4]
constexpr int pad_bytes = 6;
constexpr gpr controller_queue = address(0x800AAAB0);
constexpr gpr reading = address(0x8007D850);      // u32 flag
constexpr gpr rumble_holds = address(0x8007D858); // s32

constexpr float full_stick = 1.0f / 70.0f; // a pad reaches about 80
constexpr float pressed = 0.6f, released = 0.3f;

// The stick as a button. The timer is 0 while the stick rests. A press sets it
// to 0.5 seconds; from the first repeat on it is negative and runs up from -0.2.
// `direction` is the sign of the axis that counts.
void repeat(uint8_t* rdram, recomp_context* ctx, float direction) {
    constexpr float first_repeat = 0.5f, next_repeat = -0.2f;
    const gpr record = ctx->r4, timer = ctx->r5, axis = ctx->r6;
    const uint32_t action = ctx->r7;
    const float left = load_float(rdram, timer), push = load_float(rdram, axis) * direction;
    const auto fire = [&](float next) {
        MEM_W(actions, record) = MEM_W(actions, record) | action;
        store_float(rdram, timer, 0, next);
    };
    if (left == 0.0f) {
        if (push > pressed) fire(first_repeat);
        return;
    }
    if (push < released) {
        store_float(rdram, timer, 0, 0.0f);
        return;
    }
    const float step = load_float(rdram, MEM_W(snapshot, record), snapshot_seconds);
    const float now = left > 0.0f ? left - step : left + step;
    store_float(rdram, timer, 0, now);
    if (left > 0.0f ? now <= 0.0f : now >= 0.0f) fire(next_repeat);
}
}

// pads_start_read(): asks for the controllers' state, unless a request is
// under way. Rumble shares the bus and waits until it is answered.
extern "C" void pads_start_read(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, reading) != 0) return;
    MEM_W(0, reading) = 1;
    frame.call(rumble_forbid_changes);
    frame.call(osContStartReadData_recomp, controller_queue);
}

// pads_read(): reads all four controllers into the pads at 800AAAE0.
extern "C" void pads_read(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(pads_start_read);
    frame.call(osRecvMesg_recomp, controller_queue, 0, 1);
    frame.call(osContGetReadData_recomp, address(pads));
    frame.call(rumble_permit_changes);
    MEM_W(0, reading) = 0;
}

// rumble_forbid_changes(): forbids starting and stopping the rumble motors, until
// rumble_permit_changes has been called as often.
extern "C" void rumble_forbid_changes(uint8_t* rdram, recomp_context*) {
    MEM_W(0, rumble_holds) = MEM_W(0, rumble_holds) + 1;
}

// rumble_permit_changes(): permits it again. Stops the game when it was not forbidden.
extern "C" void rumble_permit_changes(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, rumble_holds) != 0) MEM_W(0, rumble_holds) = MEM_W(0, rumble_holds) - 1;
    else frame.call(fault_note_failed_check, address(0x8009A058)); // "Unbalanced Forbid/PermitRumbleChange"
}

// stick_units_to_fraction(record, s8 stick units): -1 to 1, reached at 70 units. The
// record is not used.
extern "C" void stick_units_to_fraction(uint8_t*, recomp_context* ctx) {
    const float value = float(int8_t(ctx->r5)) * full_stick;
    ctx->f0.fl = value > 1.0f ? 1.0f : value < -1.0f ? -1.0f : value;
}

// input_convert_stick(record): the stick's float values from its raw ones.
extern "C" void input_convert_stick(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    const Frame frame(rdram, ctx, 0x20);
    const auto convert = [&](int raw, int value) {
        store_float(rdram, record, value, frame.call_float(stick_units_to_fraction, record, int(MEM_B(raw, record))));
    };
    convert(raw_x, stick_x);
    convert(raw_y, stick_y);
    convert(raw_steering, steering);
}

// input_copy_sample_record(record, source): takes over what a snapshot's record holds
// of the pad. Hidden actions and the repeat timers stay.
extern "C" void input_copy_sample_record(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4, source = ctx->r5;
    MEM_W(no_controller, record) = MEM_W(no_controller, source);
    MEM_W(actions, record) = MEM_W(actions, source);
    for (int raw : {raw_x, raw_y, raw_steering}) MEM_B(raw, record) = MEM_B(raw, source);
}

// input_hide_held_actions(record, actions): hides those that are held, until they are
// released, so that one press counts once.
extern "C" void input_hide_held_actions(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    const uint32_t held = MEM_W(actions, record), taken = ctx->r5;
    MEM_W(hidden, record) = MEM_W(hidden, record) | (held & taken);
    MEM_W(actions, record) = held & ~taken;
}

// input_apply_hidden_actions(record): after a new sample, removes the hidden actions and
// forgets those that were released.
extern "C" void input_apply_hidden_actions(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    const uint32_t held = MEM_W(actions, record), old = MEM_W(hidden, record);
    MEM_W(actions, record) = held & ~old;
    MEM_W(hidden, record) = held & old;
}

// stick_is_right_or_up(record, timer, axis, action): adds the action when the stick
// is pushed past 0.6 of its way right or up, and again while it stays there: after
// half a second, then every 0.2 seconds. Back below 0.3 ends it.
extern "C" void stick_is_right_or_up(uint8_t* rdram, recomp_context* ctx) {
    repeat(rdram, ctx, 1.0f);
}

// stick_is_left_or_down(record, timer, axis, action): the same for left or down.
extern "C" void stick_is_left_or_down(uint8_t* rdram, recomp_context* ctx) {
    repeat(rdram, ctx, -1.0f);
}

// stick_as_dpad(record): lets the stick act as the D-Pad, for the menus.
extern "C" void stick_as_dpad(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const auto field = [&](int offset) { return ADD32(record, offset); };
    frame.call(stick_is_right_or_up, record, field(up_timer), field(stick_y), up_action);
    frame.call(stick_is_left_or_down, record, field(down_timer), field(stick_y), down_action);
    frame.call(stick_is_left_or_down, record, field(left_timer), field(stick_x), left_action);
    frame.call(stick_is_right_or_up, record, field(right_timer), field(stick_x), right_action);
}

// stick_dead_zone_and_curve(record, float32 bits of an axis): 0 within a tenth of the
// center, from there to 1 a square curve. The record is not used.
extern "C" void stick_dead_zone_and_curve(uint8_t*, recomp_context* ctx) {
    constexpr float dead_zone = 0.1f, scale = 1.0f / (1.0f - dead_zone);
    const float axis = std::bit_cast<float>(uint32_t(ctx->r5));
    float value = 0.0f;
    if (axis > dead_zone) {
        value = (axis - dead_zone) * scale;
        value = value * value;
    } else if (axis < -dead_zone) {
        value = (axis + dead_zone) * scale;
        value = value * -value;
    }
    ctx->f0.fl = value;
}

// stick_curve_both_axes(record): applies that to both axes of the stick.
extern "C" void stick_curve_both_axes(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    for (int axis : {stick_x, stick_y})
        store_float(rdram, record, axis, frame.call_float(stick_dead_zone_and_curve, record, int32_t(MEM_W(axis, record))));
}

// input_take_press(record, actions): takes the presses among these. Returns the
// ones that were held, 0 without any.
extern "C" void input_take_press(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4, wanted = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t held = MEM_W(actions, record) & int32_t(wanted);
    if (held != 0) frame.call(input_hide_held_actions, record, wanted);
    ctx->r2 = held;
}

// input_take_chord(record, actions): the same, but only when all of them are
// held together; otherwise 0. Nothing calls it.
extern "C" void input_take_chord(uint8_t* rdram, recomp_context* ctx) {
    const gpr record = ctx->r4, wanted = ctx->r5;
    const Frame frame(rdram, ctx, 0x20);
    const int32_t held = MEM_W(actions, record) & int32_t(wanted);
    const bool all = held == int32_t(wanted);
    if (all) frame.call(input_hide_held_actions, record, wanted);
    ctx->r2 = all ? held : 0;
}

// input_bind_record_to_pad(record, port): the pad this record is filled from. Port 0 to 3.
extern "C" void input_bind_record_to_pad(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(pad, ctx->r4) = address(pads + uint32_t(ctx->r5) * pad_bytes);
}
