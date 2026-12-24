#include "game_menu.h"

extern "C" {
void func_80050B40(uint8_t*, recomp_context*); // text, slot, string: set
void func_80056418(uint8_t*, recomp_context*); // car: class
void func_800564A4(uint8_t*, recomp_context*); // car: engine
void func_800564C0(uint8_t*, recomp_context*); // car: torque
void func_800564DC(uint8_t*, recomp_context*); // car: power
void func_800564F8(uint8_t*, recomp_context*); // car: gearbox
void func_80056514(uint8_t*, recomp_context*); // car: wheelbase
void func_80056530(uint8_t*, recomp_context*); // car: track
void func_8005654C(uint8_t*, recomp_context*); // car: weight
void func_80056568(uint8_t*, recomp_context*); // car: tires
void func_80056584(uint8_t*, recomp_context*); // car: brakes
void func_800565A0(uint8_t*, recomp_context*); // car: rank that unlocks it
void func_80056930(uint8_t*, recomp_context*); // team: name
void func_80056968(uint8_t*, recomp_context*); // team: id
void func_80056CA4(uint8_t*, recomp_context*); // team: events finished for it since joining
void func_800664AC(uint8_t*, recomp_context*); // career: team 10's rank is hidden
void func_800664B8(uint8_t*, recomp_context*); // career: team 3's progress
void func_80066C08(uint8_t*, recomp_context*); // career: own team's id
void func_80066C30(uint8_t*, recomp_context*); // career: own team
void func_8006C518(uint8_t*, recomp_context*); // page, team: load its badge
void func_80074274(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// USA func_8006B998(page, team, car): the texts of a car's details page. A
// locked car also shows the rank that unlocks it. Game thread; all three are
// guest records. The strings are the ROM's.
namespace {
using namespace wdc::menu;
constexpr int texts = 0x248, first_shown = 0x7C0, last_shown = 0x7C4, columns = 0x7C8, scroll = 0x7CC, text_count = 0x7D0;
constexpr int unlock_text = 0x18, team_text = 9, first_value = 0xF;
constexpr gpr availability = address(0x800A158C), next_rank = address(0x800A159C), rank = address(0x800A15A4);
constexpr gpr hidden_rank = address(0x800A15AC), hidden_rank_2 = address(0x800A15B4); // both "rank --"
// Captions of texts 1 to 14; the team's name takes the place of one.
constexpr uint32_t captions[] = {
    0x800A15BC, 0x800A15C8, 0x800A15D8, 0x800A15E4, 0x800A15EC, 0x800A15F4, 0x800A15FC, 0x800A1604,
    0, 0x800A1610, 0x800A161C, 0x800A1624, 0x800A162C, 0x800A1634};
constexpr recomp_func_t* values[] = {func_800564A4, func_800564C0, func_800564DC, func_800564F8, func_80056514,
    func_80056530, func_8005654C, func_80056568, func_80056584};
}

extern "C" void func_8006B998(uint8_t* rdram, recomp_context* ctx) {
    const gpr page = ctx->r4, team = ctx->r5, car = ctx->r6;
    wdc_require_guest_range(page, text_count + 4, 4);
    const Frame frame(rdram, ctx, 0x38);
    const auto text = [&](int index) { return ADD32(page, texts + index * Menu::label_bytes); };
    const auto set = [&](int index, gpr string) { frame.call(func_80050B40, text(index), index, string); };
    MEM_W(scroll, page) = 0;
    MEM_W(columns, page) = 9;
    MEM_W(text_count, page) = 25;
    MEM_W(first_shown, page) = MEM_W(last_shown, page);

    if (!offers_car(rdram, frame, car)) {
        const gpr line = frame.local(0x30);
        set(0, availability);
        const auto team_id = [&] { return int32_t(frame.call(func_80056968, team)); };
        const int32_t id = team_id();
        // The own team's next car needs one rank more once two are earned.
        if (int32_t(frame.call(func_80066C08, career)) == id &&
            int32_t(frame.call(func_80056CA4, frame.call(func_80066C30, career))) >= 2)
            frame.call(func_80074274, line, next_rank, frame.call(func_800565A0, car) + 1);
        else
            frame.call(func_80074274, line, rank, frame.call(func_800565A0, car));
        if (team_id() == 10 && frame.call(func_800664AC, career) != 0) frame.call(func_80074274, line, hidden_rank);
        if (team_id() == 3) {
            const auto progress = [&] { return int32_t(frame.call(func_800664B8, career)); };
            if ((progress() == 0 && int32_t(frame.call(func_80056418, car)) < 2) || progress() == 2)
                frame.call(func_80074274, line, hidden_rank_2);
        }
        set(unlock_text, line);
    }
    for (int i = 1; i < first_value; ++i)
        set(i, i == team_text ? frame.call(func_80056930, team) : address(captions[i - 1]));
    for (int i = 0; i < int(std::size(values)); ++i) set(first_value + i, frame.call(values[i], car));
    for (int32_t i = 0; i < int32_t(MEM_W(text_count, page)); ++i) color(frame, text(i), light);
    frame.call(func_8006C518, page, MEM_W(0, selected_team));
}
