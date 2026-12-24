#include "game_menu.h"

extern "C" {
void func_80050BDC(uint8_t*, recomp_context*); // text, slot, string, style: set
void func_80051010(uint8_t*, recomp_context*); // text, alignment
void func_800563BC(uint8_t*, recomp_context*); // car: name
void func_80056418(uint8_t*, recomp_context*); // car: class
void func_80056BC0(uint8_t*, recomp_context*); // team, index: car
void func_800573F8(uint8_t*, recomp_context*); // event: name
void func_8006F63C(uint8_t*, recomp_context*); // debug print
void func_80066DAC(uint8_t*, recomp_context*); // career, index: event
void func_80074274(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// The menus' lists of a team's cars and of events, and the car class line.
// Game thread; a0 is the menu, or the details page for the class line.
namespace {
using namespace wdc::menu;
constexpr gpr count_message = address(0x8009F0E8);  // "car count %d\n"
constexpr gpr offered = address(0x8009F0F8), locked = address(0x8009F0FC); // "^%s", " %s"
constexpr gpr class_format = address(0x8009FAA4);   // "class %c"
}

// USA func_8005AE44(menu): fills it with the names of the selected team's cars, marking those on offer.
extern "C" void func_8005AE44(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x80);
    const gpr name = frame.local(0x48);
    const int32_t cars = team_cars(rdram, frame, MEM_W(0, selected_team));
    MEM_W(Menu::count, menu) = cars;
    frame.call(func_8006F63C, count_message, cars);
    MEM_W(Menu::width, menu) = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(Menu::count, menu)); ++i) {
        const gpr car = frame.call(func_80056BC0, MEM_W(0, selected_team), i);
        const gpr format = offers_car(rdram, frame, car) ? offered : locked;
        frame.call(func_80074274, name, format, frame.call(func_800563BC, car));
        const gpr text = label(menu, i);
        frame.call(func_80050BDC, text, i, name, 0);
        color(frame, text, light);
        widen(rdram, frame, menu, text);
    }
    add_margin(rdram, menu);
}

// USA func_8005B218(menu): fills it with the ten events, those not on offer dimmed and disabled.
extern "C" void func_8005B218(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(Menu::width, menu) = 0;
    MEM_W(Menu::count, menu) = 10;
    for (int32_t i = 0; i < int32_t(MEM_W(Menu::count, menu)); ++i) {
        const gpr event = frame.call(func_80066DAC, career, i), text = label(menu, i);
        frame.call(func_80050BDC, text, i, frame.call(func_800573F8, event), 0);
        const bool offered = offers_event(rdram, frame, event);
        color(frame, text, offered ? light : dim);
        MEM_B(Menu::enabled + i, menu) = offered;
        widen(rdram, frame, menu, text);
    }
    add_margin(rdram, menu);
}

// Teams with a single car show no arrow to a next one.
extern "C" void func_8005E708(uint8_t* rdram, recomp_context* ctx) {
    constexpr int class_text = 0x208, arrow_shown = 0x5BB; // u8
    const gpr page = ctx->r4;
    wdc_require_guest_range(page, arrow_shown + 1);
    const Frame frame(rdram, ctx, 0x40);
    const gpr line = frame.local(0x24), text = ADD32(page, class_text);
    MEM_B(arrow_shown, page) = 1;
    frame.call(func_80074274, line, class_format, frame.call(func_80056418, MEM_W(0, selected_car)) + 'A');
    frame.call(func_80050BDC, text, 10, line, 0);
    color(frame, text, light);
    frame.call(func_80051010, text, 1);
    if (team_cars(rdram, frame, MEM_W(0, selected_team)) == 1) MEM_B(arrow_shown, page) = 0;
}
