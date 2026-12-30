#include "game_screen.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void cartridge_read(uint8_t*, recomp_context*); // out, ROM start, ROM end, bytes or 0 for all: read
void ticker_follow_selected_line(uint8_t*, recomp_context*); // ticker, whether it names the selected line
void ticker_show_text(uint8_t*, recomp_context*); // ticker, string, font: show
void title_band_choose_picture(uint8_t*, recomp_context*); // band, picture: the one to show after its fade
void text_set_small(uint8_t*, recomp_context*); // text, slot, string, style: set
void text_set_shadow(uint8_t*, recomp_context*); // text, blended
void career_team_name(uint8_t*, recomp_context*); // team: name
void career_team_owner_name(uint8_t*, recomp_context*); // team: owner's name
void career_news_count(uint8_t*, recomp_context*); // career: team messages queued
void career_news_left(uint8_t*, recomp_context*); // career: team messages left
void career_next_news_team(uint8_t*, recomp_context*); // career: team of the next message
void career_next_news_text(uint8_t*, recomp_context*); // career: the next message
void career_skip_news_item(uint8_t*, recomp_context*); // career: drops the next message
void career_team_by_id(uint8_t*, recomp_context*); // career, id: team
void image_load(uint8_t*, recomp_context*); // sprite, ROM address: load
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // debug print
}

// Page 0x2B: a message from the owner of a team, taken from the queue the
// career keeps. screen_draw_team_message draws what this loads. Game thread; a0 is the
// screen.
namespace {
using namespace wdc::screen;

// In the ROM: for each team eight messages of five line offsets, then the
// lines. Offsets count from the start of the block.
constexpr uint32_t messages = 0xA37E0, messages_end = 0xAA2B0;
constexpr int message_kinds = 8, message_lines = 5, offsets_bytes = message_lines * 4, line_bytes = 0x28;
constexpr int won = 5, lost = 6, teams = 15; // see Message in src/game_career_records.h

constexpr int calm = 0, angry = 4, happy = 8, owner_bytes = 12;

// "TEAM MESSAGE", blue for GT2 and red for GT1.
struct Title { int upper, lower, song; };
constexpr Title gt2_title{0x2E, 0x1B, Gt2Song}, gt1_title{0x2F, 0x1C, Gt1Song};
constexpr int small_font = 2;
constexpr Color heading{0xFF, 0x9C, 0x19};
}

// menu_load_team_owner_message(screen): sets the page's title, drops the next message
// from the queue and loads its lines, names and pictures.
extern "C" void menu_load_team_owner_message(uint8_t* rdram, recomp_context* ctx) {
    const gpr screen = ctx->r4;
    wdc_require_guest_range(screen, Screen::bytes, 4);
    const Frame frame(rdram, ctx, 0x30);
    const View view{rdram, frame, screen};

    const Title title = globals::career_series(rdram) == 1 ? gt2_title : gt1_title;
    if (view.get(Screen::song) != title.song) view.set(Screen::wanted_song, title.song);
    frame.call(title_band_choose_picture, view.part(Screen::top_title), title.upper);
    frame.call(title_band_choose_picture, view.part(Screen::bottom_title), title.lower);
    frame.call(ticker_follow_selected_line, view.part(Screen::lower_ticker), 0);
    frame.call(ticker_follow_selected_line, view.part(Screen::upper_ticker), 0);

    const int32_t team = frame.call(career_next_news_team, globals::career), message = frame.call(career_next_news_text, globals::career);
    wdc_require_guest_index(team, teams);
    wdc_require_guest_index(message, message_kinds);
    frame.call(sdk_rmonPrintf_empty, rom_text::inside_setup_team_message); // "inside setup team message\n"
    frame.call(sdk_rmonPrintf_empty, rom_text::team_is_number, team); // "team is %d\n"
    frame.call(sdk_rmonPrintf_empty, rom_text::message_is_number, message); // "message is %d\n"
    frame.call(sdk_rmonPrintf_empty, rom_text::message_count_is_number, frame.call(career_news_count, globals::career)); // "message count is %d\n"
    frame.call(sdk_rmonPrintf_empty, rom_text::pending_coutn_is_number, frame.call(career_news_left, globals::career)); // "pending coutn is %d\n"
    frame.call(career_skip_news_item, globals::career);
    const auto team_record = [&] { return frame.call(career_team_by_id, globals::career, team); };
    const auto team_name = [&] { return frame.call(career_team_name, team_record()); };
    frame.call(ticker_show_text, view.part(Screen::upper_ticker), team_name(), small_font);

    const uint32_t entry = uint32_t(team * message_kinds + message) + uint32_t(globals::message_offset(rdram));
    frame.call(cartridge_read, globals::message_line_offsets, messages + entry * offsets_bytes, messages_end, offsets_bytes);
    const auto line = [](int index) { return address(globals::message_lines.address + index * line_bytes); };
    for (int i = 0; i < message_lines; ++i)
        frame.call(cartridge_read, line(i), messages + uint32_t(MEM_W(i * 4, globals::message_line_offsets)), messages_end, line_bytes);

    for (int i = 0; i < message_lines; ++i) {
        frame.call(text_set_small, view.text(i), i + 2, line(i), 0);
        color(frame, view.text(i), light);
        frame.call(text_set_shadow, view.text(i), 1);
    }
    const gpr owner_text = view.text(5), team_text = view.text(6);
    frame.call(text_set_small, owner_text, 7, frame.call(career_team_owner_name, team_record()), 0);
    frame.call(text_set_small, team_text, 8, team_name(), 0);
    for (const gpr name : {owner_text, team_text}) {
        color(frame, name, heading);
        frame.call(text_set_shadow, name, 1);
    }

    const gpr pictures = address(globals::team_art.address + team * TeamArt::bytes);
    frame.call(image_load, view.part(Screen::helmet), MEM_W(TeamArt::helmet, pictures));
    frame.call(image_load, view.part(Screen::team_logo), MEM_W(TeamArt::logo, pictures));
    frame.call(image_load, view.part(Screen::flag), MEM_W(TeamArt::flag, pictures));
    const int face = message == won ? happy : message == lost ? angry : calm;
    frame.call(image_load, view.part(Screen::portrait), MEM_W(face, address(globals::team_owner_pictures.address + team * owner_bytes)));
}
