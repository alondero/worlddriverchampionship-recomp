#include "game_cheats.h"
#include "game_framerate.h"
#include "guest_code.h"
#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"
#include <algorithm>
#include <cmath>

extern "C" {
void frame_callback_is_set(uint8_t*, recomp_context*); // is this the active dispatcher callback?
void frame_set_scissor(uint8_t*, recomp_context*); // x, y, width, height: scissor
void draw_memory_display_list(uint8_t*, recomp_context*); // command count: arena display list
void do_break(uint32_t vram);
}

// frame_motion_blur(): while racing, blends the previous picture over the new
// one to blur motion. TMEM holds 4 KiB, so the picture is drawn in strips of
// at most 0x800 16-bit texels. Game thread; it writes only arena memory and
// the frame's command list.
namespace {
using layout::Command, layout::Display;
using wdc::guest::address;

constexpr uint32_t race_callback = entry::race_run_frame;
constexpr uint32_t call_list = 0x0E000000;

struct Writer {
    uint8_t* rdram;
    gpr at;
    void operator()(uint32_t first, uint32_t second) {
        MEM_W(Command::first, at) = first;
        MEM_W(Command::second, at) = second;
        at = ADD32(at, Command::bytes);
    }
};
// The part of the last picture that stays, 0 to 255, is meant for 30 pictures a
// second. With more of them each keeps a larger part, so that a trail is as long.
uint32_t in_this_picture(uint32_t alpha) {
    const double samples = wdc::framerate::picture_samples();
    if (samples == 1 || alpha == 0 || alpha > 0xFF) return alpha;
    return uint32_t(std::lround(255 * std::pow(alpha / 255.0, samples)));
}
void run_list(uint8_t* rdram, uint32_t list) {
    const gpr at = globals::frame_commands(rdram);
    globals::frame_commands(rdram) = int32_t(ADD32(at, Command::bytes));
    MEM_W(Command::second, at) = list & 0xFFFFFF;
    MEM_W(Command::first, at) = call_list;
}
}

extern "C" void frame_motion_blur(uint8_t* rdram, recomp_context* ctx) {
    // The setting is read once, because the options screen can change it from
    // another thread. The stored fade is read again after the calls, as the ROM does.
    const uint32_t without_fade = wdc::cheats::blur(0);
    const auto alpha = [&] {
        const uint32_t fade = globals::picture_blur(rdram);
        return in_this_picture(fade != 0 ? fade : without_fade);
    };
    if (alpha() == 0) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x58);
    if (int32_t(frame.call(frame_callback_is_set, race_callback)) == 0) return;
    const gpr mode = globals::display(rdram);
    if (int32_t(globals::queued_display(rdram)) != int32_t(mode)) return; // the picture sizes differ
    wdc_require_guest_range(mode, 0x14, 4);

    const int32_t stride = MEM_W(Display::line_pixels, mode), height = MEM_W(Display::height, mode); // texels
    if (stride == 0) do_break(code::blend_without_stride);
    int32_t strip_rows = 0x800 / stride;
    int32_t strip = stride * strip_rows, left = height * stride; // texels
    uint32_t image = globals::draw_frame_buffer(rdram);
    frame.call(frame_set_scissor, 0, 0, int32_t(MEM_W(Display::width, mode)), height);
    run_list(rdram, globals::blend_setup.address);
    if (strip == 0) do_break(code::blend_without_strip);
    const gpr list = frame.call(draw_memory_display_list, left / strip * 7 + 10);
    run_list(rdram, uint32_t(list));

    // The callees may have changed the descriptor; the ROM reads it again.
    const auto field = [&](int offset) { return int32_t(MEM_W(offset, globals::display(rdram))); };
    const int32_t texels = field(Display::line_pixels);
    Writer emit{rdram, list};
    emit(0xF5100000 | uint32_t((texels >> 2) & 0x1FF) << 9, 0x000280A0);
    emit(0xFA001700, alpha() & 0xFF);

    const int32_t words = std::max(texels * 2 / 8, 1); // 64-bit words per row
    const uint32_t row_step = uint32_t((words + 0x7FF) / words) & 0xFFF;
    const uint32_t right = 0xE4000000 | (uint32_t(texels * 4) & 0xFFF) << 12;
    int32_t top = 0, rows = strip_rows * 4; // quarter pixels
    for (;;) {
        if (left < strip) {
            strip = left;
            rows = field(Display::height) * 4 - top;
        }
        left -= strip;
        const int32_t bottom = top + rows;
        emit(0xFD100000, image);
        emit(0xE7000000, 0);
        emit(0xE6000000, 0);
        emit(0xF3000000, 0x07000000 | (uint32_t(std::min(strip - 1, 0x7FF)) & 0xFFF) << 12 | row_step);
        emit(right | (uint32_t(bottom) & 0xFFF), uint32_t(top) & 0xFFF);
        emit(0xE1000000, 0);
        emit(0xF1000000, 0x04000400);
        if (left == 0) break;
        image += uint32_t(strip) * 2;
        top = bottom;
    }
    emit(0xDF000000, 0);
    run_list(rdram, globals::blend_restore.address);
}
