#include "game_career_object.h"
#include "game_screen.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"

#include <algorithm>

extern "C" {
void frame_callback_set(uint8_t*, recomp_context*); // function: the frame loop calls it from the next frame on
void memory_fill(uint8_t*, recomp_context*); // address, byte, bytes: fill
void sound_stop_all(uint8_t*, recomp_context*); // stops all sound and music
void frame_begin_scene_list(uint8_t*, recomp_context*); // begins the command list
void frame_run_scene_list(uint8_t*, recomp_context*); // display list preamble
void frame_fill_picture(uint8_t*, recomp_context*); // red, green, blue: clears the picture
void frame_blend_rectangle(uint8_t*, recomp_context*); // left, top, width, height, red, green, blue, alpha: blends over it
void frame_begin_list(uint8_t*, recomp_context*); // picks the picture to draw in, begins the display list
void frame_submit(uint8_t*, recomp_context*); // submits the frame
void rsp_leave_idle(uint8_t*, recomp_context*); // waits for the graphics tasks
void input_worker_end(uint8_t*, recomp_context*); // stops the input worker
void music_load_and_start_song(uint8_t*, recomp_context*); // song: load, start and wait meanwhile
void screen_transition_frame(uint8_t*, recomp_context*); // screen: the frame its transition is in
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
}

// The ends of the menus: the fades that src/game_menu_frame.cpp draws over the
// picture as its last thing, and the way out to the race that was set up.
// Game thread.
namespace {
using namespace wdc::screen;
namespace records = wdc::career;

constexpr int practice = 0, target_speed = 7, quick_practice = 8, information = 10, intro = 17, demo = 18, last_demo = 19;
constexpr int sound_output_bytes = 0x4000;
constexpr int song_count = 5, intro_song = 6;
constexpr gpr load_race = address(entry::race_load);

struct Span { int top, height; };
constexpr Span middle{120, 240};                   // where the introduction and the demos have their picture

struct Picture {
    uint8_t* rdram;
    const Frame& frame;

    int32_t width() const { return MEM_W(layout::Display::width, globals::display(rdram)); }
    Span whole() const { return {0, int32_t(MEM_W(layout::Display::height, globals::display(rdram)))}; }
    void clip(Span rows) const { frame.call(frame_set_scissor, 0, rows.top, width(), rows.height); }
    void blend(Span rows, int gray, int32_t alpha) const {
        frame.call(frame_blend_rectangle, 0, rows.top, width(), rows.height, gray, gray, gray, alpha);
    }
};
// From opaque to nothing in 20 frames of the title page.
int32_t title_cover(uint8_t* rdram) {
    const int32_t idle = globals::menu_idle_frames(rdram);
    return idle > 20 ? 0 : 255 - int32_t(uint32_t(idle) * 255) / 20;
}

// The page the menus open at after the race; -1 keeps the current one. The
// credits lead to the options, but an ending sets TeamMessage first.
int32_t page_after(int32_t mode) {
    switch (mode) {
    case practice: case records::Qualifying: case information: return EventPage;
    case records::Championship: return TeamMessage;
    case records::Arcade: return ArcadePage;
    case records::Versus: return VersusPage;
    case records::TimeAttack: return AttackPage;
    case target_speed: return MainPage;
    case quick_practice: return QuickRace;
    case records::TestDrive: return CarOffer;
    case records::Credits: case records::Gt2Ending: case records::Gt1Ending: return OptionsPage;
    case intro: case demo: case last_demo: return TitlePage;
    default: return -1;
    }
}
}

// menu_fade_title_to_demo(frame): covers the title page before a demo, black after
// ten frames.
extern "C" void menu_fade_title_to_demo(uint8_t* rdram, recomp_context* ctx) {
    const int32_t step = ctx->r4;
    const Frame frame(rdram, ctx, 0x30);
    const Picture picture{rdram, frame};
    const int32_t alpha = step > 10 ? 255 : int32_t(uint32_t(step) * 255) / 10;
    picture.clip(picture.whole());
    picture.blend(picture.whole(), 0, alpha);
}

// menu_fade_to_race(): covers the menus on the way to a race, from frame 10 of
// their last transition to frame 20.
extern "C" void menu_fade_to_race(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Picture picture{rdram, frame};
    const auto step = [&] { return int32_t(frame.call(screen_transition_frame, globals::menu_screen)); };
    const int32_t alpha = step() > 20 ? 255 : int32_t(uint32_t(step()) * 255 - 2550) / 10;
    picture.clip(picture.whole());
    picture.blend(picture.whole(), 0, alpha);
}

// menu_fade_title_in_from_black(): uncovers the title page from black, after a demo that
// faded out.
extern "C" void menu_fade_title_in_from_black(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Picture picture{rdram, frame};
    const int32_t alpha = title_cover(rdram);
    picture.clip(middle);
    picture.blend(picture.whole(), 0, alpha);
}

// menu_fade_title_in_from_white(): uncovers the title page from the white picture that the
// introduction ends on.
extern "C" void menu_fade_title_in_from_white(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    const Picture picture{rdram, frame};
    const int32_t alpha = title_cover(rdram);
    picture.clip(middle);
    picture.blend(middle, 0xFF, alpha);
}

// menu_leave_for_race(): leaves the menus for the race that was set up: draws
// black frames until the first of the two pictures was drawn last, stops the
// sound, starts the race's song and notes the page to come back to. Car models
// that do not exist become the first one.
extern "C" void menu_leave_for_race(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    const Picture picture{rdram, frame};
    const auto mode = [&]() -> int32_t { return globals::next_race_kind(rdram); };
    frame.call(sound_stop_all);
    do {
        for (recomp_func_t* begin : {frame_begin_scene_list, frame_run_scene_list, frame_begin_list}) frame.call(begin);
        picture.clip(picture.whole());
        frame.call(frame_fill_picture, 0, 0, 0);
        frame.call(frame_submit);
    } while (globals::next_frame_buffer_index(rdram) == 0);
    frame.call(rsp_leave_idle);
    frame.call(memory_fill, globals::output_ring, 0, sound_output_bytes);
    frame.call(input_worker_end);
    frame.call(frame_callback_set, load_race);

    globals::high_resolution(rdram) = globals::option_resolution(rdram) == 'L';
    if (mode() != information && mode() != intro) {
        const int32_t place = globals::race_next_song(rdram);
        const int32_t song = AT_W(ADD32(globals::race_song_order, place * 4));
        globals::race_next_song(rdram) = place + 1;
        frame.call(music_load_and_start_song, song);
        globals::race_next_song(rdram) = int32_t(globals::race_next_song(rdram)) % song_count;
    }
    frame.call(sdk_rmonPrintf_empty, rom_text::race_type_is_number, mode()); // "race type is %d\n"
    const int32_t after = mode();
    if (after == intro) frame.call(music_load_and_start_song, intro_song);
    if (const int32_t page = page_after(after); page >= 0) globals::menu_page(rdram) = page;
    globals::menu_active(rdram) = 1;

    for (int car = 0; car < 8; ++car) {
        const gpr model = ADD32(globals::next_race, records::RaceSetup::models + car * 4);
        if (uint32_t(AT_W(model)) >= uint32_t(records::CarModel::count)) AT_W(model) = 0;
    }
}
