#include "game_career.h"
#include "game_cheats.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void car_request_palette(uint8_t*, recomp_context*); // publish the car's palettes
void memory_copy(uint8_t*, recomp_context*); // memcpy(destination, source, bytes)
void career_driver_name(uint8_t*, recomp_context*); // driver -> name
void career_driver(uint8_t*, recomp_context*); // career -> current driver
void wdc_compare_string(uint8_t*, recomp_context*);
}

namespace {
using wdc::guest::address;
constexpr gpr pink_cars = address(0x8007DF80), black_cars = address(0x8007DF7C); // u32 flags
constexpr gpr pink_password = address(0x8009B214); // driver name "ign64"
constexpr int palettes = 0x400, palette_bytes = 0x20;
constexpr int palette_sources[] = {0x7C, 0x80, 0x8C, 0x94, 0x84, 0x88}; // in the car model
constexpr int body_palettes[] = {0, 1, 5};

// RGBA5551 body colour to a shade of pink with the same luminance and alpha.
uint16_t pink(uint32_t colour) {
    const uint32_t red = (colour >> 11) & 0x1E, green = (colour >> 6) & 0x1E, blue = (colour >> 1) & 0x1F;
    const uint32_t luminance = (red * 86 + green * 126 + blue * 44) >> 8;
    const uint32_t level = luminance < 24 ? luminance * 31 / 24 : 31;
    return ((level * 31) >> 5) << 11 | ((level * 8) >> 5) << 6 | ((level * 12) >> 5) << 1 | (colour & 1);
}
}

// car_build_palettes(car): rebuilds a car's six 16-entry palettes from its
// model, then applies the paint cheats to the bodywork. Game thread.
extern "C" void car_build_palettes(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, 0x4C0, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x40);
    for (int i = 0; i < 6; ++i)
        frame.call(memory_copy, ADD32(car, palettes + i * palette_bytes),
                   MEM_W(palette_sources[i], gpr(MEM_W(0, car))), palette_bytes);

    bool make_pink = MEM_W(0, pink_cars) != 0;
    if (!make_pink) {
        const gpr driver = frame.call(career_driver, address(wdc::career::usual_career));
        const gpr name = frame.call(career_driver_name, driver);
        make_pink = frame.call(wdc_compare_string, name, pink_password) == 0;
    }
    make_pink = wdc::cheats::pink_cars(make_pink);
    const bool make_black = wdc::cheats::black_cars(MEM_W(0, black_cars) != 0);
    if (make_pink || make_black) {
        for (int palette : body_palettes) {
            for (int entry = 0; entry < 16; ++entry) {
                const int offset = palettes + palette * palette_bytes + entry * 2;
                const uint32_t colour = MEM_HU(offset, car);
                MEM_H(offset, car) = make_black ? colour & 1 : pink(colour);
            }
        }
    }
    frame.call(car_request_palette, car);
}
