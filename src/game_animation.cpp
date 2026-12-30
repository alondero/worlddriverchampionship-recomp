#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void cartridge_delay_read_keep_cache(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0: read
void animation_clock_advance(uint8_t*, recomp_context*); // clock, seconds: advances it
void animation_clock_rewind(uint8_t*, recomp_context*); // clock: back to the start
void float_truncate(uint8_t*, recomp_context*); // float: its integer part
}

// What moves by itself on a course: a clock that steps through keys at given
// times, pictures that change with it, and colors that run through a palette.
// Clocks also move course objects. Records of the track data; seconds, float32.
// Game thread, once per simulation sample.
namespace {
using namespace wdc::guest;

// A clock.
constexpr int key_count = 0x00;             // s32
constexpr int key = 0x04;                   // s32: the last key at or before now; -1 before the first step
constexpr int fraction = 0x08;              // of the way to the next key, 0 when there is none
constexpr int now = 0x0C;
constexpr int clock_flags = 0x10;           // s32, below
constexpr int key_times = 0x14;             // u32: float32[key_count], ascending
enum Flags { RepeatBefore = 1, RepeatAfter = 2, ReverseBefore = 4, ReverseAfter = 8, Stopped = 0x10 };

// A changing picture is a clock and then this. ROM addresses, u32 a key.
constexpr int texture_bytes = 0x1A, palette_bytes = 0x1E;   // u16
constexpr int texture = 0x20, palette = 0x24;               // u32: where they go
constexpr int texture_keys = 0x28, palette_keys = 0x2C;     // u32; 0 when it never changes

// Colors that run: 0x10 bytes.
constexpr int runs_up = 0x0, first_color = 0x1;             // u8: up is toward higher places
constexpr int color_count = 0x2;                            // u16
constexpr int period = 0x4, elapsed = 0x8;                  // float32
constexpr int colors = 0xC;                                 // u32: u16[]
}

// animation_clock_advance(clock, seconds): advances a clock and finds its key. Time
// before the first key and after the last can stay there, or repeat the whole,
// forward or with every second time reversed.
extern "C" void animation_clock_advance(uint8_t* rdram, recomp_context* ctx) {
    const gpr clock = ctx->r4;
    const float seconds = std::bit_cast<float>(uint32_t(ctx->r5));
    wdc_require_guest_range(clock, 0x18, 4);
    const Frame frame(rdram, ctx, 0x30);
    const auto flag = [&](int flags) { return (MEM_W(clock_flags, clock) & flags) != 0; };
    const auto time_of = [&](int32_t number) { return load_float(rdram, ADD32(MEM_W(key_times, clock), number * 4)); };
    const auto stay_at = [&](int32_t number) {
        store_float(rdram, clock, fraction, 0.0f);
        MEM_W(key, clock) = number;
    };
    if (flag(Stopped)) return;
    if (int32_t(MEM_W(key_count, clock)) < 2) {
        stay_at(0);
        return;
    }
    store_float(rdram, clock, now, load_float(rdram, clock, now) + seconds);
    float time = load_float(rdram, clock, now);
    const float since_first = time - time_of(0), length = time_of(int32_t(MEM_W(key_count, clock)) - 1) - time_of(0);
    if (since_first < 0.0f) {
        if (!flag(RepeatBefore)) {
            stay_at(0);
            return;
        }
        int32_t turn = int32_t(frame.call(float_truncate, since_first / length)) - 1;
        float into = since_first - float(turn) * length;
        if (length == into) {
            into = 0.0f;
            ++turn;
        }
        if (flag(ReverseBefore) && (turn & 1)) {
            into = length - into;
            if (into == length) into = 0.0f;
        }
        time = into + time_of(0);
    } else if (length <= since_first) {
        if (!flag(RepeatAfter)) {
            stay_at(int32_t(MEM_W(key_count, clock)) - 1);
            return;
        }
        const int32_t turn = frame.call(float_truncate, since_first / length);
        float into = since_first - float(turn) * length;
        // Two turns later the clock is wound back.
        if (turn & 2) store_float(rdram, clock, now, time_of(0) + into);
        if (flag(ReverseAfter) && (turn & 1)) {
            into = length - into;
            if (into == length) into = 0.0f;
        }
        time = into + time_of(0);
    }

    const int32_t count = MEM_W(key_count, clock);
    int32_t number = MEM_W(key, clock);
    if (number == -1) number = 0;
    wdc_require_guest_index(number, count);
    while (number > 0 && time < time_of(number)) --number;
    if (!(time < time_of(number)))
        while (number + 1 < count && !(time < time_of(number + 1))) ++number;
    if (number + 1 >= count) store_float(rdram, clock, fraction, 0.0f);
    else store_float(rdram, clock, fraction, (time - time_of(number)) / (time_of(number + 1) - time_of(number)));
    MEM_W(key, clock) = number;
}

// animation_texture_advance(picture, seconds): advances a changing picture. At a new key
// it reads the texture and the palette that differ from the last key's.
extern "C" void animation_texture_advance(uint8_t* rdram, recomp_context* ctx) {
    const gpr picture = ctx->r4;
    const float seconds = std::bit_cast<float>(uint32_t(ctx->r5));
    wdc_require_guest_range(picture, 0x30, 4);
    const Frame frame(rdram, ctx, 0x28);
    const int32_t before = MEM_W(key, picture);
    frame.call(animation_clock_advance, picture, seconds);
    if (before == int32_t(MEM_W(key, picture))) return;
    const auto change = [&](int keys_field, int to_field, int bytes_field) {
        const gpr keys = MEM_W(keys_field, picture);
        if (keys == 0) return;
        const auto file = [&](int32_t number) { return int32_t(MEM_W(0, ADD32(keys, number * 4))); };
        const int32_t wanted = MEM_W(key, picture);
        if (before != -1 && file(before) == file(wanted)) return;
        frame.call(cartridge_delay_read_keep_cache, int32_t(MEM_W(to_field, picture)), file(wanted),
            uint32_t(file(wanted)) + uint32_t(MEM_HU(bytes_field, picture)), 0);
    };
    change(texture_keys, texture, texture_bytes);
    change(palette_keys, palette, palette_bytes);
}

// animation_clock_rewind(clock): back to the start; the next step finds its key.
extern "C" void animation_clock_rewind(uint8_t* rdram, recomp_context* ctx) {
    const gpr clock = ctx->r4;
    MEM_W(key, clock) = -1;
    store_float(rdram, clock, fraction, 0.0f);
    store_float(rdram, clock, now, 0.0f);
}

// animation_texture_rewind(picture): back to the start. The next step reads its first
// texture and palette.
extern "C" void animation_texture_rewind(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(animation_clock_rewind, gpr(ctx->r4));
}

// color_cycle_apply_palette(colors, seconds): moves the running colors on by one place
// for every period that has passed; the one at the end goes to the other end.
extern "C" void color_cycle_apply_palette(uint8_t* rdram, recomp_context* ctx) {
    const gpr run = ctx->r4;
    const float seconds = std::bit_cast<float>(uint32_t(ctx->r5));
    wdc_require_guest_range(run, 0x10, 4);
    const gpr first = ADD32(MEM_W(colors, run), MEM_BU(first_color, run) * 2);
    const auto at = [&](int number) { return gpr(ADD32(first, number * 2)); };
    const auto last_place = [&] { return int(MEM_HU(color_count, run)) - 1; };
    store_float(rdram, run, elapsed, load_float(rdram, run, elapsed) + seconds);
    while (load_float(rdram, run, period) < load_float(rdram, run, elapsed)) {
        if (MEM_BU(runs_up, run) != 0) {
            const uint16_t last = MEM_HU(0, at(last_place()));
            for (int i = last_place(); i > 0; --i) MEM_H(0, at(i)) = MEM_HU(0, at(i - 1));
            MEM_H(0, at(0)) = last;
        } else {
            const uint16_t leaving = MEM_HU(0, at(0));
            for (int i = 0; i < last_place(); ++i) MEM_H(0, at(i)) = MEM_HU(0, at(i + 1));
            MEM_H(0, at(last_place())) = leaving;
        }
        store_float(rdram, run, elapsed, load_float(rdram, run, elapsed) - load_float(rdram, run, period));
    }
}
