#include "game_car.h"
#include "guest_memory.h"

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

constexpr gpr weather = address(0x8007FD54);   // its record; s32 flags at +14
constexpr int weather_flags = 0x14, lights_on = 4;

// Car fields.
constexpr int model = 0x0;
constexpr int palettes = 0x400, palette_bytes = 0x20;  // six; src/game_car_paint.cpp fills them
constexpr int braking = 0x2E8, reversing = 0x2F0;      // s32
constexpr int painted = 0x5E0, paint_version = 0xB6C;  // s32, differ when a palette was filled again
constexpr int light = 0x9C0, painted_light = 0x9C4;    // u32 RGBA
constexpr int hidden = 0xB68;                          // s32
constexpr int gear = 0xDE4;                            // s32, 0 or less is not a forward gear

// The palettes with lamps, and the same ones in the model, u32 addresses.
constexpr int front = 2, rear = 3, glowing = 4;
constexpr int front_colors = 0x8C, front_lit = 0x90, rear_colors = 0x94, rear_lit = 0x98, glowing_colors = 0x84;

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
    gpr entry(int palette, int number) const { return ADD32(car, palettes + palette * palette_bytes + number * 2); }
    gpr source(int field, int number) const { return ADD32(MEM_W(field, MEM_W(model, car)), number * 2); }
    void shine(int palette, Entries to, int from_field, int from) const {
        frame.call(memory_copy, entry(palette, to.first), source(from_field, from), to.count * 2);
    }
    void shade(int palette, Entries to, int from_field, int from) const {
        frame.call(car_lamp_light_colors, entry(palette, to.first), source(from_field, from), to.count, get(light));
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

    const uint32_t now = lamps.get(light), before = lamps.get(painted_light);
    int32_t squared = 0;
    for (int shift : {24, 16, 8}) {
        const int32_t change = int32_t(now >> shift & 0xFF) - int32_t(before >> shift & 0xFF);
        squared += change * change;
    }
    if (squared > new_light) MEM_W(paint_version, car) = lamps.get(paint_version) + 1;
    else if (lamps.get(paint_version) == lamps.get(painted)) return;
    if (lamps.get(hidden) != 0) return;

    // Made to glow towards red, but the ROM passes a weight of 0.
    constexpr int glow = 0xF8DF, glowing_entry = 2;
    MEM_H(0, lamps.entry(glowing, glowing_entry)) =
        frame.call(color_mix_5551, glow, int(MEM_HU(0, lamps.source(glowing_colors, glowing_entry))), 0);

    const auto brakes = [&] { return lamps.get(braking) != 0; };
    if (brakes()) {
        lamps.shine(rear, brake_lamps, rear_lit, brake_lamps.first);
        lamps.shine(rear, tail_lamps, rear_lit, tail_lamps_braking);
    } else {
        lamps.shade(rear, brake_lamps, rear_colors, brake_lamps.first);
    }
    if (MEM_W(weather_flags, MEM_W(0, weather)) & lights_on) {
        lamps.shine(front, front_lamps, front_lit, front_lamps.first);
        if (!brakes()) lamps.shine(rear, tail_lamps, rear_lit, tail_lamps_lit);
        lamps.shine(rear, side_lamps, rear_lit, side_lamps.first);
    } else {
        lamps.shade(front, front_lamps, front_colors, front_lamps.first);
        if (!brakes()) lamps.shade(rear, tail_lamps, rear_colors, tail_lamps_lit);
        lamps.shade(rear, side_lamps, rear_colors, side_lamps.first);
    }
    lamps.shade(rear, rear_trim, rear_colors, rear_trim.first);
    if (lamps.get(reversing) != 0 && lamps.get(gear) <= 0)
        lamps.shine(rear, reversing_lamps, rear_lit, reversing_lamps.first);
    else
        lamps.shade(rear, reversing_lamps, rear_colors, reversing_lamps.first);
    MEM_W(painted, car) = lamps.get(paint_version);
    MEM_W(painted_light, car) = lamps.get(light);
}
