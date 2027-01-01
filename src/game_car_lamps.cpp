#include "game_car.h"
#include "game_menu_hooks.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"

#include <initializer_list>

extern "C" {
void memory_copy(uint8_t*, recomp_context*); // out, source, bytes: copy
void car_lamp_light_colors(uint8_t*, recomp_context*); // out, colours, count, light RGBA: tint
void color_mix_5551(uint8_t*, recomp_context*); // colour, base, weight: mix
}

// A car's lamps, windows and trim are drawn with palettes of its own: the
// model's colours under the light at the car, or the model's lit ones for a lamp
// that is on. Colours are RGBA 5551. Game thread, while no graphics task reads
// the palettes.
namespace {
using namespace wdc::guest;
using layout::Car, layout::CarFile, layout::Weather;

// The palettes with lamps, and the same ones in the model, u32 addresses.
constexpr int front = 2, rear = 3, glowing = 4;
constexpr int glowing_colors = CarFile::palettes + 2 * 4;
constexpr int front_colors = CarFile::palettes + 4 * 4, front_lit = CarFile::palettes + 5 * 4;
constexpr int rear_colors = CarFile::palettes + 6 * 4, rear_lit = CarFile::palettes + 7 * 4;

// Entries of the rear palette: first and count.
struct Entries { int first, count; };
constexpr Entries rear_trim{2, 2}, reversing_lamps{4, 2}, brake_lamps{6, 4}, tail_lamps{10, 3}, side_lamps{13, 3};
constexpr Entries front_lamps{2, 14};
constexpr int tail_lamps_braking = 10, tail_lamps_lit = 13; // where the model keeps their colours

constexpr int new_light = 192;                 // squared distance of two lights that are worth a repaint

struct Lamps {
    uint8_t* rdram;
    const Frame& frame;
    gpr car;

    int32_t get(int field) const { return MEM_W(field, car); }
    gpr entry(int palette, int number) const { return ADD32(car, Car::palettes + palette * CarFile::palette_bytes + number * 2); }
    gpr source(int field, int number) const { return ADD32(MEM_W(field, MEM_W(Car::model, car)), number * 2); }
    void shine(int palette, Entries to, int from_field, int from) const {
        frame.call(memory_copy, entry(palette, to.first), source(from_field, from), to.count * 2);
    }
    void shade(int palette, Entries to, int from_field, int from) const {
        frame.call(car_lamp_light_colors, entry(palette, to.first), source(from_field, from), to.count, get(Car::light));
    }
};
}

// car_lamp_light_colors(out, colours, count, light RGBA): colours under a light. It
// keeps their alpha and ignores the light's.
extern "C" void car_lamp_light_colors(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4, colors = ctx->r5;
    const int32_t count = ctx->r6;
    const uint32_t tint = ctx->r7;
    const uint32_t red = tint >> 24, green = tint >> 16 & 0xFF, blue = tint >> 8 & 0xFF;
    const auto widen = [](uint32_t channel) { return channel << 3 | channel >> 2; };
    for (int32_t i = 0; i < count; ++i) {
        const uint32_t color = MEM_HU(i * 2, colors);
        MEM_H(i * 2, out) = widen(color >> 11) * red & 0xF800 | widen(color >> 6 & 0x1F) * green >> 5 & 0x7C0 |
            widen(color >> 1 & 0x1F) * blue >> 10 & 0x3E | color & 1;
    }
}

// color_mix_5551(colour, base, weight): opaque mix of two colours. Weight 0
// is all base and 256 all colour.
extern "C" void color_mix_5551(uint8_t*, recomp_context* ctx) {
    const uint32_t color = uint16_t(ctx->r4), base = uint16_t(ctx->r5);
    const int32_t weight = ctx->r6;
    uint32_t mixed = 1;
    for (int shift : {11, 6, 1}) {
        const int32_t from = base >> shift & 0x1F, to = color >> shift & 0x1F;
        mixed += uint32_t(((to - from) * weight >> 8) + from) << shift;
    }
    ctx->r2 = mixed & 0xFFFF;
}

// car_repaint_lamps(car): repaints the lamps when the light at the car has
// changed enough, or when the car was painted or a lamp switched. Not while the
// car is hidden.
extern "C" void car_repaint_lamps(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, wdc::car::car_bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    const Lamps lamps{rdram, frame, car};

    const uint32_t now = lamps.get(Car::light), before = lamps.get(Car::painted_light);
    int32_t squared = 0;
    for (int shift : {24, 16, 8}) {
        const int32_t change = int32_t(now >> shift & 0xFF) - int32_t(before >> shift & 0xFF);
        squared += change * change;
    }
    if (squared > new_light) MEM_W(Car::paint_version, car) = lamps.get(Car::paint_version) + 1;
    else if (lamps.get(Car::paint_version) == lamps.get(Car::painted)) return;
    if (lamps.get(Car::hidden) != 0) return;

    // Made to glow towards red, but the ROM passes a weight of 0.
    constexpr int glow = 0xF8DF, glowing_entry = 2;
    AT_H(lamps.entry(glowing, glowing_entry)) =
        frame.call(color_mix_5551, glow, int(AT_HU(lamps.source(glowing_colors, glowing_entry))), 0);

    const auto brakes = [&] { return lamps.get(Car::braking) != 0; };
    if (brakes()) {
        lamps.shine(rear, brake_lamps, rear_lit, brake_lamps.first);
        lamps.shine(rear, tail_lamps, rear_lit, tail_lamps_braking);
    } else {
        lamps.shade(rear, brake_lamps, rear_colors, brake_lamps.first);
    }
    if ((MEM_W(Weather::flags, globals::weather(rdram)) & layout::has_lamps) || wdc::menu_modern::hooks::lit_car == car) {
        lamps.shine(front, front_lamps, front_lit, front_lamps.first);
        if (!brakes()) lamps.shine(rear, tail_lamps, rear_lit, tail_lamps_lit);
        lamps.shine(rear, side_lamps, rear_lit, side_lamps.first);
    } else {
        lamps.shade(front, front_lamps, front_colors, front_lamps.first);
        if (!brakes()) lamps.shade(rear, tail_lamps, rear_colors, tail_lamps_lit);
        lamps.shade(rear, side_lamps, rear_colors, side_lamps.first);
    }
    lamps.shade(rear, rear_trim, rear_colors, rear_trim.first);
    if (lamps.get(Car::reversing) != 0 && lamps.get(Car::gear) <= 0)
        lamps.shine(rear, reversing_lamps, rear_lit, reversing_lamps.first);
    else
        lamps.shade(rear, reversing_lamps, rear_colors, reversing_lamps.first);
    MEM_W(Car::painted, car) = lamps.get(Car::paint_version);
    MEM_W(Car::painted_light, car) = lamps.get(Car::light);
}
