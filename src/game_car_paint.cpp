#include "game_career.h"
#include "game_cheats.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"
#include "guest_memory.h"

extern "C" {
void car_request_palette(uint8_t*, recomp_context*); // publish the car's palettes
void memory_copy(uint8_t*, recomp_context*); // memcpy(destination, source, bytes)
void career_driver_name(uint8_t*, recomp_context*); // driver -> name
void career_driver(uint8_t*, recomp_context*); // career -> current driver
void wdc_compare_string(uint8_t*, recomp_context*);
}

namespace {
using layout::Car, layout::CarFile;
constexpr int palette_count = 6, palette_colors = 16;
constexpr int file_palette(int number) { return CarFile::palettes + number * 4; }
constexpr int palette_sources[palette_count] = {file_palette(0), file_palette(1), file_palette(4), file_palette(6),
                                                file_palette(2), file_palette(3)};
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
    wdc_require_guest_range(car, Car::palettes + palette_count * CarFile::palette_bytes, 4);
    const wdc::guest::Frame frame(rdram, ctx, 0x40);
    for (int i = 0; i < palette_count; ++i)
        frame.call(memory_copy, ADD32(car, Car::palettes + i * CarFile::palette_bytes),
                   MEM_W(palette_sources[i], gpr(MEM_W(Car::model, car))), CarFile::palette_bytes);

    bool make_pink = globals::pink_cars(rdram) != 0;
    if (!make_pink) {
        const gpr driver = frame.call(career_driver, globals::career);
        const gpr name = frame.call(career_driver_name, driver);
        make_pink = frame.call(wdc_compare_string, name, rom_text::ign64) == 0;
    }
    make_pink = wdc::cheats::pink_cars(make_pink);
    const bool make_black = wdc::cheats::black_cars(globals::black_cars(rdram) != 0);
    if (make_pink || make_black) {
        for (int palette : body_palettes) {
            for (int entry = 0; entry < palette_colors; ++entry) {
                const int offset = Car::palettes + palette * CarFile::palette_bytes + entry * 2;
                const uint32_t colour = MEM_HU(offset, car);
                MEM_H(offset, car) = make_black ? colour & 1 : pink(colour);
            }
        }
    }
    frame.call(car_request_palette, car);
}
