#include "game_menu.h"

extern "C" {
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, style: set
void text_set_shadow(uint8_t*, recomp_context*); // text, alignment
void career_car_name(uint8_t*, recomp_context*); // car: name
void career_car_specification(uint8_t*, recomp_context*); // car: class
void career_team_select_car(uint8_t*, recomp_context*); // team, index: car
void career_event_name(uint8_t*, recomp_context*); // event: name
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
void career_series_event(uint8_t*, recomp_context*); // career, index: event
void sdk_sprintf(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// The menus' lists of a team's cars and of events, and the car class line.
// Game thread; a0 is the menu, or the details page for the class line.
namespace {
using namespace wdc::menu;
constexpr gpr count_message = address(0x8009F0E8);  // "car count %d\n"
constexpr gpr offered = address(0x8009F0F8), locked = address(0x8009F0FC); // "^%s", " %s"
constexpr gpr class_format = address(0x8009FAA4);   // "class %c"
}

// menu_list_team_cars(menu): fills it with the names of the selected team's cars, marking those on offer.
extern "C" void menu_list_team_cars(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x80);
    const gpr name = frame.local(0x48);
    const int32_t cars = team_cars(rdram, frame, MEM_W(0, selected_team));
    MEM_W(Menu::count, menu) = cars;
    frame.call(sdk_rmonPrintf_empty, count_message, cars);
    MEM_W(Menu::width, menu) = 0;
    for (int32_t i = 0; i < int32_t(MEM_W(Menu::count, menu)); ++i) {
        const gpr car = frame.call(career_team_select_car, MEM_W(0, selected_team), i);
        const gpr format = offers_car(rdram, frame, car) ? offered : locked;
        frame.call(sdk_sprintf, name, format, frame.call(career_car_name, car));
        const gpr text = label(menu, i);
        frame.call(text_set_small, text, i, name, 0);
        color(frame, text, light);
        widen(rdram, frame, menu, text);
    }
    add_margin(rdram, menu);
}

// menu_list_events(menu): fills it with the ten events, those not on offer dimmed and disabled.
extern "C" void menu_list_events(uint8_t* rdram, recomp_context* ctx) {
    const gpr menu = ctx->r4;
    wdc_require_guest_range(menu, Menu::bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(Menu::width, menu) = 0;
    MEM_W(Menu::count, menu) = 10;
    for (int32_t i = 0; i < int32_t(MEM_W(Menu::count, menu)); ++i) {
        const gpr event = frame.call(career_series_event, career, i), text = label(menu, i);
        frame.call(text_set_small, text, i, frame.call(career_event_name, event), 0);
        const bool offered = offers_event(rdram, frame, event);
        color(frame, text, offered ? light : dim);
        MEM_B(Menu::enabled + i, menu) = offered;
        widen(rdram, frame, menu, text);
    }
    add_margin(rdram, menu);
}

// Teams with a single car show no arrow to a next one.
extern "C" void track_panel_load_car_class(uint8_t* rdram, recomp_context* ctx) {
    constexpr int class_text = 0x208, arrow_shown = 0x5BB; // u8
    const gpr page = ctx->r4;
    wdc_require_guest_range(page, arrow_shown + 1);
    const Frame frame(rdram, ctx, 0x40);
    const gpr line = frame.local(0x24), text = ADD32(page, class_text);
    MEM_B(arrow_shown, page) = 1;
    frame.call(sdk_sprintf, line, class_format, frame.call(career_car_specification, MEM_W(0, selected_car)) + 'A');
    frame.call(text_set_small, text, 10, line, 0);
    color(frame, text, light);
    frame.call(text_set_shadow, text, 1);
    if (team_cars(rdram, frame, MEM_W(0, selected_team)) == 1) MEM_B(arrow_shown, page) = 0;
}
