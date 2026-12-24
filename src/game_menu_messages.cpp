#include "game_screen.h"

extern "C" {
void func_80002060(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0 for all: read
void func_8004F63C(uint8_t*, recomp_context*); // ticker, whether it names the selected line
void func_8004F694(uint8_t*, recomp_context*); // ticker, string, font: show
void func_80050030(uint8_t*, recomp_context*); // band, picture: the one to show after its fade
void func_80050BDC(uint8_t*, recomp_context*); // text, slot, string, style: set
void func_80051010(uint8_t*, recomp_context*); // text, blended
void func_80056930(uint8_t*, recomp_context*); // team: name
void func_8005694C(uint8_t*, recomp_context*); // team: owner's name
void func_80066908(uint8_t*, recomp_context*); // career: team messages queued
void func_80066914(uint8_t*, recomp_context*); // career: team messages left
void func_80066928(uint8_t*, recomp_context*); // career: team of the next message
void func_80066940(uint8_t*, recomp_context*); // career: the next message
void func_80066958(uint8_t*, recomp_context*); // career: drops the next message
void func_80066C7C(uint8_t*, recomp_context*); // career, id: team
void func_8006C958(uint8_t*, recomp_context*); // sprite, ROM address: load
void func_8006F63C(uint8_t*, recomp_context*); // debug print
}

// Page 0x2B: a message from the owner of a team, taken from the queue the
// career keeps. func_800538BC draws what this loads. Game thread; a0 is the
// screen.
namespace {
using namespace wdc::screen;

// In the ROM: for each team eight messages of five line offsets, then the
// lines. Offsets count from the start of the block.
constexpr uint32_t messages = 0xA37E0, messages_end = 0xAA2B0;
constexpr int message_kinds = 8, message_lines = 5, offsets_bytes = message_lines * 4, line_bytes = 0x28;
constexpr int won = 5, lost = 6, teams = 15; // see Message in src/game_career_records.h
constexpr gpr line_offsets = address(0x800DF8F8); // u32[5]
constexpr uint32_t line_texts = 0x800DF830;       // char[5][40]
constexpr gpr message_offset = address(0x80095684); // s32 added to the message; nothing sets it

constexpr uint32_t owner_pictures = 0x800957F8;   // for each team: the owner calm, angry and happy
constexpr uint32_t team_pictures = 0x800958AC;    // for each team: helmet, logo, flag, and one not used here
constexpr int calm = 0, angry = 4, happy = 8, owner_bytes = 12, team_bytes = 16;

// "TEAM MESSAGE", blue for GT2 and red for GT1.
struct Title { int upper, lower, song; };
constexpr Title gt2_title{0x2E, 0x1B, Gt2Song}, gt1_title{0x2F, 0x1C, Gt1Song};
constexpr int small_font = 2;
constexpr Color heading{0xFF, 0x9C, 0x19};
}

// USA func_80055334(screen): sets the page's title, drops the next message
// from the queue and loads its lines, names and pictures.
extern "C" void func_80055334(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const View view{rdram, frame, screen};

    const Title title = MEM_W(0, series) == 1 ? gt2_title : gt1_title;
    if (view.get(Screen::song) != title.song) view.set(Screen::wanted_song, title.song);
    frame.call(func_80050030, view.part(Screen::top_title), title.upper);
    frame.call(func_80050030, view.part(Screen::bottom_title), title.lower);
    frame.call(func_8004F63C, view.part(Screen::lower_ticker), 0);
    frame.call(func_8004F63C, view.part(Screen::upper_ticker), 0);

    const int32_t team = frame.call(func_80066928, career), message = frame.call(func_80066940, career);
    wdc_require_guest_index(team, teams);
    wdc_require_guest_index(message, message_kinds);
    frame.call(func_8006F63C, address(0x8009E1D8)); // "inside setup team message\n"
    frame.call(func_8006F63C, address(0x8009E1F4), team); // "team is %d\n"
    frame.call(func_8006F63C, address(0x8009E200), message); // "message is %d\n"
    frame.call(func_8006F63C, address(0x8009E210), frame.call(func_80066908, career)); // "message count is %d\n"
    frame.call(func_8006F63C, address(0x8009E228), frame.call(func_80066914, career)); // "pending coutn is %d\n"
    frame.call(func_80066958, career);
    const auto team_record = [&] { return frame.call(func_80066C7C, career, team); };
    const auto team_name = [&] { return frame.call(func_80056930, team_record()); };
    frame.call(func_8004F694, view.part(Screen::upper_ticker), team_name(), small_font);

    const uint32_t entry = uint32_t(team * message_kinds + message) + uint32_t(MEM_W(0, message_offset));
    frame.call(func_80002060, line_offsets, messages + entry * offsets_bytes, messages_end, offsets_bytes);
    const auto line = [](int index) { return address(line_texts + index * line_bytes); };
    for (int i = 0; i < message_lines; ++i)
        frame.call(func_80002060, line(i), messages + uint32_t(MEM_W(i * 4, line_offsets)), messages_end, line_bytes);

    for (int i = 0; i < message_lines; ++i) {
        frame.call(func_80050BDC, view.text(i), i + 2, line(i), 0);
        color(frame, view.text(i), light);
        frame.call(func_80051010, view.text(i), 1);
    }
    const gpr owner_text = view.text(5), team_text = view.text(6);
    frame.call(func_80050BDC, owner_text, 7, frame.call(func_8005694C, team_record()), 0);
    frame.call(func_80050BDC, team_text, 8, team_name(), 0);
    for (const gpr name : {owner_text, team_text}) {
        color(frame, name, heading);
        frame.call(func_80051010, name, 1);
    }

    const gpr pictures = address(team_pictures + team * team_bytes);
    frame.call(func_8006C958, view.part(Screen::helmet), MEM_W(0, pictures));
    frame.call(func_8006C958, view.part(Screen::team_logo), MEM_W(4, pictures));
    frame.call(func_8006C958, view.part(Screen::flag), MEM_W(8, pictures));
    const int face = message == won ? happy : message == lost ? angry : calm;
    frame.call(func_8006C958, view.part(Screen::portrait), MEM_W(face, address(owner_pictures + team * owner_bytes)));
}
