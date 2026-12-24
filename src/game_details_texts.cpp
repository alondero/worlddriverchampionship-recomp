#include "game_details.h"
#include <iterator>

extern "C" {
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes: read
void func_80050B40(uint8_t*, recomp_context*); // text, slot, string: set
void func_80050BDC(uint8_t*, recomp_context*); // text, slot, string, style: set in the shaded font
void func_80050D80(uint8_t*, recomp_context*); // text, slot, string: set in the digit font
void func_80051010(uint8_t*, recomp_context*); // text, drop shadow
void func_800563BC(uint8_t*, recomp_context*); // car record: name
void func_800563F0(uint8_t*, recomp_context*); // car record: model
void func_800563FC(uint8_t*, recomp_context*); // car record: team id
void func_80056930(uint8_t*, recomp_context*); // team: name
void func_80056968(uint8_t*, recomp_context*); // team: id
void func_80056D24(uint8_t*, recomp_context*); // driver record: name
void func_80056D30(uint8_t*, recomp_context*); // driver record: events finished
void func_80056D7C(uint8_t*, recomp_context*); // driver record: career points
void func_80056DE0(uint8_t*, recomp_context*); // driver record: rank, 1 to 31
void func_80056E9C(uint8_t*, recomp_context*); // driver record: points of the next rank, 0 at the top
void func_80056EE0(uint8_t*, recomp_context*); // driver record, 0 gold 1 silver 2 bronze: cups won
void func_80057048(uint8_t*, recomp_context*); // track: best lap, float seconds
void func_80057098(uint8_t*, recomp_context*); // track: best lap's driver
void func_80057100(uint8_t*, recomp_context*); // track: best race, float seconds
void func_80057150(uint8_t*, recomp_context*); // track: best race's driver
void func_800571B8(uint8_t*, recomp_context*); // track: top speed, float m/s
void func_80057208(uint8_t*, recomp_context*); // track: top speed's driver
void func_80057288(uint8_t*, recomp_context*); // event round: its grid is known
void func_800574CC(uint8_t*, recomp_context*); // event: current round
void func_80057580(uint8_t*, recomp_context*); // event, place from 0: points
void func_800575AC(uint8_t*, recomp_context*); // event: bonus for the pole
void func_800575E4(uint8_t*, recomp_context*); // event, 0 gold 1 silver 2 bronze: bonus points
void func_800665DC(uint8_t*, recomp_context*); // career: driver record
void func_80066A04(uint8_t*, recomp_context*); // career: own car
void func_80066A10(uint8_t*, recomp_context*); // career: a driver is signed
void func_80066C30(uint8_t*, recomp_context*); // career: own team
void func_80066C7C(uint8_t*, recomp_context*); // career, id: team
void func_80066D54(uint8_t*, recomp_context*); // career: current event
void func_80067220(uint8_t*, recomp_context*); // career, place in the standings from 0: car record
void func_800672F8(uint8_t*, recomp_context*); // career, place in the standings from 0: points
void func_80067318(uint8_t*, recomp_context*); // career, model: its points in the event
void func_8006738C(uint8_t*, recomp_context*); // career, place on the grid from 0: car record
void func_80069184(uint8_t*, recomp_context*); // career: track whose records show
void func_800696C0(uint8_t*, recomp_context*); // digits: puts commas between the thousands
void func_8006C518(uint8_t*, recomp_context*); // details, team: load its helmet and logo
void func_8006C958(uint8_t*, recomp_context*); // image, ROM address: load
void func_8006ED00(uint8_t*, recomp_context*); // float: truncated to s32
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
void func_80074274(uint8_t*, recomp_context*); // out, format, value: sprintf
}

// Sets the texts of the details panel for the page that opens. func_80069F18
// picks one of these; src/game_details_draw.cpp has the matching drawers. The
// second number of a text is the slot of the font's memory it is drawn into.
// The strings are the ROM's.
namespace {
using namespace wdc::menu;
constexpr Color gray{0xAF, 0xAF, 0xAF}, own{0xFF, 0x9C, 0x19};

// The teams' art: ROM addresses of helmet, logo, flag and portrait for each.
constexpr uint32_t team_art = 0x800958AC;
constexpr int art_bytes = 0x10, helmet_art = 0, logo_art = 4, flag_art = 8, portrait_art = 0xC;
// The cartridge's strings: offsets of 15 lines for each team, then the strings.
constexpr uint32_t string_rom = 0xA37E0, string_rom_end = 0xAA2B0, stories = 0x960;
constexpr int story_lines = 15, line_bytes = 0x28;
constexpr gpr language = address(0x80095684);       // s32, always 0 in the USA version
constexpr gpr story_offsets = address(0x800DFCE8);  // u32[15]
constexpr uint32_t story_text = 0x800DFA90;         // char[15][40]

constexpr gpr units = address(0x80099980); // u8, 'M' for miles

class Texts {
public:
    Texts(uint8_t* rdram, const Frame& frame, gpr details) : rdram(rdram), frame(frame), details(details) {
        wdc_require_guest_range(details, Details::bytes, 4);
        MEM_W(Details::scroll, details) = 0;
        MEM_W(Details::text_y, details) = MEM_W(Details::panel_y, details);
    }
    gpr text(int index) const { return details_text(details, index); }
    void set(int index, int slot, gpr string) const { frame.call(func_80050B40, text(index), slot, string); }
    void set_shaded(int index, int slot, gpr string) const { frame.call(func_80050BDC, text(index), slot, string, 0); }
    void set_digits(int index, int slot, gpr string) const { frame.call(func_80050D80, text(index), slot, string); }
    void shadow(int index) const { frame.call(func_80051010, text(index), 1); }
    // Writes a number with commas between its thousands.
    gpr number(gpr out, uint32_t format, int32_t value) const {
        frame.call(func_80074274, out, address(format), value);
        frame.call(func_800696C0, out);
        return out;
    }
    void count(int texts) const { MEM_W(Details::text_count, details) = texts; }
    // How many rows of text the panel can scroll.
    void scrollable(int rows) const { MEM_W(Details::last_scroll, details) = rows; }
    void color_all(Color value) const {
        for (int32_t i = 0; i < int32_t(MEM_W(Details::text_count, details)); ++i) color(frame, text(i), value);
    }

private:
    uint8_t* rdram;
    const Frame& frame;
    gpr details;
};
}

// USA func_8006AFDC(details): what a page that uses the Controller Pak needs.
extern "C" void func_8006AFDC(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    const Texts texts(rdram, frame, details);
    texts.scrollable(0);
    texts.count(5);
    constexpr gpr blank = address(0x800A1358);
    for (int32_t i = 0; i < int32_t(MEM_W(Details::text_count, details)); ++i) texts.set(i, i, blank);
    texts.set(0, 10, address(0x800A135C)); // "Ensure a controller pak with"
    const auto need = [&](uint32_t string) { texts.set(1, 11, address(string)); };
    switch (MEM_W(0, current_page)) {
    case 26: case 27: need(0x800A137C); break; // saving the career or the records: 1 note, 11 pages
    case 34: case 41: need(0x800A1398); break; // saving a ghost or a replay: 1 note, 112 pages
    case 16: need(0x800A13B4); break;          // loading: valid save data
    case 40: need(0x800A13D4); break;          // valid replay data
    case 33: need(0x800A13F4); break;          // valid ghost data
    }
    texts.set(2, 12, address(0x800A1414)); // "is inserted in a controller."
    texts.set(4, 4, address(0x800A1434));  // "press b to exit"
    texts.color_all(light);
}

// USA func_8006B18C(details): the records of the selected track, and the
// player's units. It also prints them to the debug output.
extern "C" void func_8006B18C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x68);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(6);
    texts.count(10);
    const gpr track = frame.call(func_80069184, career), line = frame.local(0x44);
    const auto caption = [&](int index, int slot, uint32_t string) { texts.set(index, slot, address(string)); };
    const auto holder = [&](int index, int slot, recomp_func_t* name) {
        texts.set_shaded(index, slot, frame.call(name, track));
        texts.shadow(index);
    };
    const auto time = [&](int index, int slot, uint32_t format, recomp_func_t* record) {
        const float seconds = frame.call_float(record, track);
        const int32_t minutes = frame.call(func_8006ED00, seconds / 60.0f);
        const double rest = seconds - float(int32_t(uint32_t(minutes) * 60));
        frame.call(func_80074274, line, address(format), minutes, 0, wdc::guest::high_word(rest), wdc::guest::low_word(rest));
        texts.set_digits(index, slot, line);
    };
    caption(0, 0, 0x800A1444); // "best lap time:"
    holder(1, 12, func_80057098);
    time(2, 0, 0x800A1454, func_80057048);
    caption(3, 2, 0x800A1460); // "best race time:"
    holder(4, 13, func_80057150);
    time(5, 2, 0x800A1470, func_80057100);
    caption(6, 4, 0x800A147C); // "top speed:"
    holder(7, 14, func_80057208);
    const auto speed = [&](float for_each, uint32_t format, uint32_t unit) {
        const double value = frame.call_float(func_800571B8, track) * for_each;
        frame.call(func_80074274, line, address(format), wdc::guest::high_word(value), wdc::guest::low_word(value));
        texts.set_shaded(9, 15, address(unit));
    };
    if (MEM_BU(0, units) == 'M') speed(2.23694f, 0x800A1488, 0x800A1490); // m/s to mph
    else speed(3.6f, 0x800A1494, 0x800A149C);                            // and to kph
    texts.set_digits(8, 3, line);
    texts.color_all(light);

    frame.call(func_8006F63C, address(0x800A14A0)); // "RECORDS--------------\n"
    const auto print = [&](uint32_t format, recomp_func_t* record) {
        const double value = frame.call_float(record, track);
        frame.call(func_8006F63C, address(format), 0, wdc::guest::high_word(value), wdc::guest::low_word(value));
    };
    print(0x800A14B8, func_80057048);
    print(0x800A14CC, func_80057100);
    print(0x800A14E0, func_800571B8);
}

// USA func_8006B4DC(details): the career: points, rank and the next rank, and
// the team, the own car and the cups. Only a signed driver can scroll to those.
extern "C" void func_8006B4DC(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    const Frame frame(rdram, ctx, 0x70);
    const Texts texts(rdram, frame, details);
    texts.scrollable(frame.call(func_80066A10, career) != 0 ? 10 : 0);
    texts.count(20);
    const gpr line = frame.local(0x48);
    const auto driver = [&](recomp_func_t* field) { return int32_t(frame.call(field, frame.call(func_800665DC, career))); };
    const auto digits = [&](int index, int slot, uint32_t format, int32_t value) {
        frame.call(func_80074274, line, address(format), value);
        texts.set_digits(index, slot, line);
    };
    texts.set(0, 0, address(0x800A14F4));         // "career pts:"
    texts.set(1, 1, address(0x800A1500));         // "next rank:"
    texts.set(2, 2, address(0x800A150C));         // "pts needed:"
    texts.set_shaded(3, 11, address(0x800A1518)); // "rank"
    texts.set_shaded(4, 12, frame.call(func_80056930, frame.call(func_80066C30, career)));
    digits(5, 0, 0x800A1520, driver(func_80056DE0));
    texts.set(6, 6, texts.number(line, 0x800A1524, driver(func_80056D7C)));
    constexpr uint32_t no_next_rank = 0x800A1528, none_needed = 0x800A1534; // both "-"
    if (driver(func_80056DE0) == 1) texts.set(7, 7, address(no_next_rank));
    else texts.set(7, 7, texts.number(line, 0x800A152C, driver(func_80056E9C)));
    if (driver(func_80056E9C) != 0) {
        MEM_W(Details::points_width, details) = frame.call(func_80050F64, texts.text(7));
        const int32_t next = driver(func_80056E9C);
        texts.set(8, 8, texts.number(line, 0x800A1530, next - driver(func_80056D7C)));
    } else {
        MEM_W(Details::points_width, details) = frame.call(func_80050F64, texts.text(6));
        texts.set(8, 8, address(none_needed));
    }
    texts.set(9, 9, frame.call(func_800563BC, frame.call(func_80066A04, career)));
    // "top speed", "acceleration", "handling", "weight", "events", "finished"
    constexpr uint32_t captions[] = {0x800A1538, 0x800A1544, 0x800A1554, 0x800A1560, 0x800A1568, 0x800A1570};
    for (int i = 0; i < int(std::size(captions)); ++i) texts.set(10 + i, 10 + i, address(captions[i]));
    constexpr uint32_t cup_formats[] = {0x800A157C, 0x800A1580, 0x800A1584};
    for (int i = 0; i < 3; ++i)
        digits(16 + i, 1 + i, cup_formats[i], frame.call(func_80056EE0, frame.call(func_800665DC, career), i));
    digits(19, 4, 0x800A1588, driver(func_80056D30));
    for (int i = 0; i < 21; ++i) color(frame, texts.text(i), i >= 6 && i < 9 ? gray : light); // one more than it has
    texts.shadow(3);
    frame.call(func_8006C518, details, frame.call(func_80066C30, career));
}

// USA func_8006BD64(details, event): the points of its first eight places and
// the bonuses for the cups and the pole.
extern "C" void func_8006BD64(uint8_t* rdram, recomp_context* ctx) {
    const gpr event = ctx->r5;
    const Frame frame(rdram, ctx, 0x68);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(0);
    texts.count(18);
    texts.set(0, 0, address(0x800A163C)); // "race points"
    texts.set(1, 1, address(0x800A1648)); // "gold:"
    texts.set(2, 2, address(0x800A1650)); // "silver:"
    texts.set(3, 3, address(0x800A1658)); // "bronze:"
    texts.set(4, 4, address(0x800A1660)); // "pole:"
    texts.set(17, 17, address(0x800A1668)); // "bonus points"
    const gpr points = frame.local(0x50), line = frame.local(0x5C);
    for (int place = 0; place < 8; ++place) {
        texts.number(points, 0x800A1678, frame.call(func_80057580, event, place));
        frame.call(func_80074274, line, address(0x800A167C), place + 1, points); // "%d:%s"
        texts.set(5 + place, 5 + place, line);
    }
    for (int cup = 0; cup < 3; ++cup)
        texts.set(13 + cup, 13 + cup, texts.number(line, 0x800A1684, frame.call(func_800575E4, event, cup)));
    texts.set(16, 16, texts.number(line, 0x800A1688, frame.call(func_800575AC, event)));
    texts.color_all(light);
}

// USA func_8006BF98(details): the round's grid once qualifying has set it, and
// the event's standings before: eight drivers with their cars and their points
// in the event. A rival goes by the team's name. The own line stands out.
extern "C" void func_8006BF98(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x98);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(15);
    texts.count(25);
    texts.color_all(light);
    const bool grid = frame.call(func_80057288, frame.call(func_800574CC, frame.call(func_80066D54, career))) != 0;
    texts.set(0, 0, address(grid ? 0x800A168C : 0x800A16AC)); // "grid order", "event standings"
    const uint32_t own_format = grid ? 0x800A1698 : 0x800A16BC, rival_format = grid ? 0x800A16A0 : 0x800A16C4, // "%d %s"
        points_format = grid ? 0x800A16A8 : 0x800A16CC;
    const gpr line = frame.local(0x70);
    for (int place = 0; place < 8; ++place) {
        const auto car = [&] { return frame.call(grid ? func_8006738C : func_80067220, career, place); };
        const int name = 1 + place, car_name = 9 + place, points = 17 + place;
        const int32_t team = frame.call(func_800563FC, car());
        const int32_t model = frame.call(func_800563F0, car());
        if (int32_t(frame.call(func_800563F0, frame.call(func_80066A04, career))) == model) {
            const gpr driver = frame.call(func_80056D24, frame.call(func_800665DC, career));
            frame.call(func_80074274, line, address(own_format), place + 1, driver);
            color(frame, texts.text(name), own);
            color(frame, texts.text(car_name), own);
        } else {
            const gpr team_name = frame.call(func_80056930, frame.call(func_80066C7C, career, team));
            frame.call(func_80074274, line, address(rival_format), place + 1, team_name);
        }
        texts.set(name, name, line);
        texts.set(car_name, car_name, frame.call(func_800563BC, car()));
        const int32_t scored = grid ? frame.call(func_80067318, career, frame.call(func_800563F0, car()))
                                    : frame.call(func_800672F8, career, place);
        frame.call(func_80074274, line, address(points_format), scored);
        texts.set(points, points, line);
    }
}

// USA func_8006C378(details): the selected team's story, read from the
// cartridge, and its pictures. `text_count` says 11 but there are 15 texts.
extern "C" void func_8006C378(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    const Texts texts(rdram, frame, details);
    texts.scrollable(10);
    texts.count(11);
    const auto team_id = [&] { return int32_t(frame.call(func_80056968, MEM_W(0, selected_team))); };
    constexpr int table_bytes = story_lines * 4;
    const uint32_t table = uint32_t(team_id() + int32_t(MEM_W(0, language))) * table_bytes;
    frame.call(func_80002060, story_offsets, string_rom + stories + table, string_rom_end, table_bytes);
    const auto line = [](int index) { return address(story_text + index * line_bytes); };
    for (int i = 0; i < story_lines; ++i)
        frame.call(func_80002060, line(i), string_rom + uint32_t(MEM_W(i * 4, story_offsets)), string_rom_end, line_bytes);
    for (int i = 0; i < story_lines; ++i) {
        texts.set(i, i, line(i));
        color(frame, texts.text(i), light);
    }
    frame.call(func_8006C518, details, MEM_W(0, selected_team));
    const auto load = [&](int image, int art) {
        const gpr team = address(team_art + uint32_t(team_id()) * art_bytes);
        frame.call(func_8006C958, ADD32(details, image), MEM_W(art, team));
    };
    load(Details::flag, flag_art);
    load(Details::portrait, portrait_art);
}

// USA func_8006C518(details, team): loads its helmet and logo.
extern "C" void func_8006C518(uint8_t* rdram, recomp_context* ctx) {
    const gpr details = ctx->r4, team = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    const auto load = [&](int image, int art) {
        const gpr entry = address(team_art + uint32_t(frame.call(func_80056968, team)) * art_bytes);
        frame.call(func_8006C958, ADD32(details, image), MEM_W(art, entry));
    };
    load(Details::helmet, helmet_art);
    load(Details::logo, logo_art);
}

// USA func_8006C5D8(details): asks for Rumble Paks. It leaves `text_count`.
extern "C" void func_8006C5D8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const Texts texts(rdram, frame, ctx->r4);
    texts.scrollable(0);
    texts.set(0, 0, address(0x800A16D0)); // "If you wish to use Rumble paks"
    texts.set(1, 1, address(0x800A16F0)); // "please insert them now."
    color(frame, texts.text(0), light);
    color(frame, texts.text(1), light);
}

// USA func_8006ED00(float): its integer part, for the callers that split a
// time into minutes and seconds.
extern "C" void func_8006ED00(uint8_t*, recomp_context* ctx) {
    ctx->r2 = TRUNC_W_S(ctx->f12.fl);
}
