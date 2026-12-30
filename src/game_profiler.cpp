#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "guest_memory.h"
#include <algorithm>

extern "C" {
void frame_set_scissor(uint8_t*, recomp_context*); // left, top, width, height: scissor
void profiler_start_span(uint8_t*, recomp_context*); // track, red, green, blue, label: starts a span
void profiler_open_span_color(uint8_t*, recomp_context*); // track: the color of its open span
void draw_memory_display_list(uint8_t*, recomp_context*); // command count: arena display list
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void wdc_get_count(uint8_t*, recomp_context*); // (): ticks of 1 / 46.875 MHz
}

// The developers' profiler, which the ROM calls the frame bar. Whatever takes
// time names a color for its track when it starts, and the overlay shows each
// frame as five colored columns. Several guest threads write their own tracks; no
// lock guards them.
namespace {
using namespace wdc::guest;
using layout::Command, layout::Display;

constexpr int tracks = 5, spans = 128, last_span = spans - 2;

// A span: u32 color, twice an RGBA 5551, then u32 end in ticks after the frame's
// start. The first span of a frame ends at 0; the last is open.
constexpr int span_color = 0x0, span_end = 0x4, span_bytes = 8;

gpr span_at(int32_t in_bank, int32_t track, int32_t number) {
    return ADD32(globals::profiler_spans, ((in_bank * tracks + track) * spans + number) * span_bytes);
}
gpr open_span(int32_t in_bank, int32_t track) { return ADD32(globals::profiler_open_spans, (in_bank * tracks + track) * 4); }

uint32_t since_start(uint8_t* rdram, const Frame& frame) {
    const uint32_t now = frame.call(wdc_get_count);
    return now - uint32_t(globals::profiler_frame_start(rdram));
}

constexpr uint32_t field = 781250;                   // 1/60 s
constexpr uint32_t margin = 8000, shortest_reduced = 1736111, longest = 15 * field, shortest = 1700000, least_scale = 2350000;
constexpr int hold_frames = 30;

// The scale jumps up to a longer frame at once. It comes down a sixtieth of a
// second at a time, after half a second each.
uint32_t choose_scale(uint8_t* rdram, uint32_t time) {
    uint32_t scale = globals::profiler_longest_shown(rdram);
    if (time >= scale + margin) {
        globals::profiler_frames_to_hold(rdram) = hold_frames;
        scale = time;
    } else if (const int32_t held = globals::profiler_frames_to_hold(rdram); held != 0) {
        globals::profiler_frames_to_hold(rdram) = held - 1;
        time = scale;
    } else if (scale >= shortest_reduced) {
        scale -= field;
        if (time >= scale + margin) scale = time;
        else time = scale;
        globals::profiler_frames_to_hold(rdram) = hold_frames;
    }
    scale = std::min(scale, longest);
    globals::profiler_longest_shown(rdram) = scale;
    time = std::min(time, scale);
    return time < shortest ? least_scale : time;
}

struct Bars {
    uint8_t* rdram;
    gpr at;

    void add(uint32_t first, uint32_t second) {
        MEM_W(Command::first, at) = first;
        MEM_W(Command::second, at) = second;
        at = ADD32(at, Command::bytes);
    }
    void sync() { add(0xE7000000, 0); }
    void color(uint32_t pixels) { add(0xF7000000, pixels); }
    static uint32_t corner(uint32_t x, uint32_t y) { return (x & 0x3FF) << 14 | (y & 0x3FF) << 2; }
    // Fills a rectangle; both corners belong to it.
    void fill(uint32_t left, uint32_t top, uint32_t right, uint32_t bottom) {
        add(0xF6000000 | corner(right, bottom), corner(left, top));
    }
    // Has the BOSS command stream run a display list.
    void run(gpr list) const {
        const gpr command = globals::frame_commands(rdram);
        globals::frame_commands(rdram) = int32_t(ADD32(command, Command::bytes));
        MEM_W(Command::second, command) = uint32_t(list) & 0xFFFFFF;
        MEM_W(Command::first, command) = 0x0E000000;
    }
};
}

// profiler_start_span(track, red, green, blue, label): ends the open span of a
// track and starts one of this color. A color of 8 bits a channel; nothing uses
// the label. When a track is full, its last span starts over.
extern "C" void profiler_start_span(uint8_t* rdram, recomp_context* ctx) {
    const int32_t track = ctx->r4;
    const uint32_t red = ctx->r5, green = ctx->r6, blue = ctx->r7;
    wdc_require_guest_index(track, tracks);
    const Frame frame(rdram, ctx, 0x20);
    const gpr open = open_span(globals::profiler_bank(rdram), track);
    const int32_t number = AT_W(open);
    wdc_require_guest_index(number, last_span + 1);
    if (number < last_span) AT_W(open) = number + 1;
    const gpr span = span_at(globals::profiler_bank(rdram), track, number);
    const uint32_t color = (red << 8 & 0xF800) | (green << 3 & 0x7C0) | (blue >> 2 & 0x3E) | 1;
    MEM_W(span_bytes + span_color, span) = color | color << 16;
    MEM_W(span_end, span) = since_start(rdram, frame);
}

// profiler_open_span_color(track): the color of its open span, for profiler_return_to_color.
extern "C" void profiler_open_span_color(uint8_t* rdram, recomp_context* ctx) {
    const int32_t track = ctx->r4, now = globals::profiler_bank(rdram);
    wdc_require_guest_index(track, tracks);
    ctx->r2 = MEM_W(span_color, span_at(now, track, AT_W(open_span(now, track))));
}

// profiler_return_to_color(track, color): ends the open span of a track and goes back
// to a color that profiler_open_span_color gave.
extern "C" void profiler_return_to_color(uint8_t* rdram, recomp_context* ctx) {
    const int32_t track = ctx->r4, color = ctx->r5;
    wdc_require_guest_index(track, tracks);
    const Frame frame(rdram, ctx, 0x28);
    const int32_t number = AT_W(open_span(globals::profiler_bank(rdram), track));
    wdc_require_guest_index(number, last_span + 1);
    const gpr span = span_at(globals::profiler_bank(rdram), track, number);
    MEM_W(span_bytes + span_color, span) = color;
    MEM_W(span_end, span) = since_start(rdram, frame);
    if (number < last_span) AT_W(open_span(globals::profiler_bank(rdram), track)) = number + 1;
}

// profiler_end_frame(): ends the frame of every track and starts the next one in
// the other bank, where each goes on with the color it had.
extern "C" void profiler_end_frame(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x60);
    int32_t colors[tracks];
    for (int track = 0; track < tracks; ++track) {
        colors[track] = frame.call(profiler_open_span_color, track);
        frame.call(profiler_start_span, track, 0xFF, 0, 0xFF, rom_text::end);
    }
    globals::profiler_bank(rdram) = globals::profiler_bank(rdram) ^ 1;
    const int32_t now = frame.call(wdc_get_count);
    globals::profiler_unused_time(rdram) = 0;
    globals::profiler_frame_start(rdram) = now;
    const int32_t next = globals::profiler_bank(rdram);
    for (int track = 0; track < tracks; ++track) {
        MEM_W(span_end, span_at(next, track, 0)) = 0;
        MEM_W(span_color, span_at(next, track, 1)) = colors[track];
        AT_W(open_span(next, track)) = 1;
    }
}

// profiler_draw_bar(): draws the last frame's spans at the right of the picture,
// time downward, with a line for every sixtieth of a second. The two bars to the
// left show how full the command and packet arenas are, from both ends.
extern "C" void profiler_draw_bar(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t black = 0x00010001, white = 0xFFFFFFFF, red = 0xF801F801, cyan = 0x03FF03FF;
    constexpr int span_width = 4;
    const Frame frame(rdram, ctx, 0x110);
    const int32_t last_frame = globals::profiler_bank(rdram) ^ 1;
    uint32_t time = 0;
    for (int track = 0; track < tracks; ++track) {
        const int32_t open = AT_W(open_span(last_frame, track));
        for (int32_t i = 1; i < open; ++i)
            time = std::max(time, uint32_t(MEM_W(span_end, span_at(last_frame, track, i))));
    }
    time = choose_scale(rdram, time);

    const int32_t width = MEM_W(Display::width, globals::display(rdram)), height = MEM_W(Display::height, globals::display(rdram));
    const uint32_t left = width - (width > 512 ? 54 : 38), top = height < 200 ? 4 : 16;
    const uint32_t length = height * 208 / 240, bottom = top + length;
    frame.call(frame_set_scissor, 0, 0, width, height);

    int32_t commands = (time + field - 1) / field * 2 + 20;
    for (int track = 0; track < tracks; ++track) {
        const int32_t open = AT_W(open_span(globals::profiler_bank(rdram) ^ 1, track));
        if (open >= 2) commands += (open - 1) * 4;
    }
    const gpr start = frame.call(draw_memory_display_list, commands);
    Bars bars{rdram, start};
    bars.run(start);
    bars.sync();
    bars.add(0xE200001C, 0x0F0A4000);
    bars.add(0xE3000A01, 0x00300000); // fills
    bars.color(black);
    bars.fill(left - 4, top - 2, left + 23, bottom + 2);
    bars.fill(left - 16, top - 2, left - 8, bottom + 2);
    bars.sync();
    bars.color(white);
    for (uint32_t line = 0; line * field < time; ++line) {
        // A list of its own for each line.
        bars.add(0xDF000000, 0);
        bars.run(bars.at);
        const uint32_t y = top + line * (length * field) / time;
        bars.fill(left - 3, y, left - 2, y);
    }
    bars.sync();

    const auto used = [&](gpr counts, gpr capacity) {
        return uint32_t(MEM_W(int32_t(globals::profiler_bank(rdram)) * 4, counts)) * length / uint32_t(AT_W(capacity));
    };
    bars.color(red);
    bars.fill(left - 14, top, left - 13, top + used(globals::scene_command_statistics, globals::scene_commands_capacity));
    bars.fill(left - 11, top, left - 10, top + used(globals::command_statistics, globals::packet_capacity));
    bars.sync();
    bars.color(cyan);
    bars.fill(left - 14, bottom - used(globals::scene_data_statistics, globals::scene_commands_capacity), left - 13, bottom);
    bars.fill(left - 11, bottom - used(globals::packet_statistics, globals::packet_capacity), left - 10, bottom);
    bars.sync();

    for (int track = 0; track < tracks; ++track) {
        const int32_t shown = globals::profiler_bank(rdram) ^ 1, open = AT_W(open_span(shown, track));
        const uint32_t x = left + track * span_width;
        const auto end_of = [&](int32_t i) {
            return uint32_t(MEM_W(span_end, span_at(shown, track, i))) * length / time;
        };
        for (int32_t i = 1; i < open; ++i) {
            const uint32_t from = end_of(i - 1), to = std::min(end_of(i), length);
            if (from > length) continue;
            bars.color(MEM_W(span_color, span_at(shown, track, i)));
            bars.fill(x, top + from, x + 2, top + to);
            bars.sync();
        }
    }
    bars.add(0xE3000A01, 0);
    bars.add(0xE200001C, AT_W(globals::profiler_render_modes) | MEM_W(1 * 4, globals::profiler_render_modes));
    bars.add(0xDF000000, 0);
    if (commands < int32_t(bars.at - start) >> 3) frame.call(sdk_rmonPrintf_empty, rom_text::framebar_alloc_error);
}
