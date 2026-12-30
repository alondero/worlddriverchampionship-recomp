#include "game_career_object.h"
#include "game_screen.h"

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

constexpr gpr screen = address(0x80092EE8), menu_active = address(0x80092EBC); // u8
constexpr gpr display = address(0x8007D75C);       // descriptor; s32 width, height
constexpr gpr idle_frames = address(0x80092ECC);   // s32: since the title page opened
constexpr gpr next_picture = address(0x8007EDC0);  // s32, 0 or 1
constexpr gpr race_mode = address(0x800923E4);
constexpr int practice = 0, target_speed = 7, quick_practice = 8, information = 10, intro = 17, demo = 18, last_demo = 19;
constexpr gpr double_height = address(0x80099C60), resolution_setting = address(0x80099981); // s32; u8 'L' or 'N'
constexpr gpr sound_output = address(0x803F0400);
constexpr int sound_output_bytes = 0x4000;
constexpr gpr race_songs = address(0x80092ED0), next_song = address(0x80092EE4); // s32[5], s32 index
constexpr int song_count = 5, intro_song = 6;
constexpr gpr load_race = address(0x800369E0);

struct Span { int top, height; };
constexpr Span middle{120, 240};                   // where the introduction and the demos have their picture

struct Picture {
    uint8_t* rdram;
    const Frame& frame;

    int32_t width() const { return MEM_W(0, MEM_W(0, display)); }
    Span whole() const { return {0, int32_t(MEM_W(4, MEM_W(0, display)))}; }
    void clip(Span rows) const { frame.call(frame_set_scissor, 0, rows.top, width(), rows.height); }
    void blend(Span rows, int gray, int32_t alpha) const {
        frame.call(frame_blend_rectangle, 0, rows.top, width(), rows.height, gray, gray, gray, alpha);
    }
};
// From opaque to nothing in 20 frames of the title page.
int32_t title_cover(uint8_t* rdram) {
    const int32_t idle = MEM_W(0, idle_frames);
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
    const auto step = [&] { return int32_t(frame.call(screen_transition_frame, screen)); };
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
    const auto mode = [&]() -> int32_t { return MEM_W(0, race_mode); };
    frame.call(sound_stop_all);
    do {
        for (recomp_func_t* begin : {frame_begin_scene_list, frame_run_scene_list, frame_begin_list}) frame.call(begin);
        picture.clip(picture.whole());
        frame.call(frame_fill_picture, 0, 0, 0);
        frame.call(frame_submit);
    } while (MEM_W(0, next_picture) == 0);
    frame.call(rsp_leave_idle);
    frame.call(memory_fill, sound_output, 0, sound_output_bytes);
    frame.call(input_worker_end);
    frame.call(frame_callback_set, load_race);

    MEM_W(0, double_height) = MEM_BU(0, resolution_setting) == 'L';
    if (mode() != information && mode() != intro) {
        const int32_t place = MEM_W(0, next_song);
        const int32_t song = MEM_W(0, ADD32(race_songs, place * 4));
        MEM_W(0, next_song) = place + 1;
        frame.call(music_load_and_start_song, song);
        MEM_W(0, next_song) = int32_t(MEM_W(0, next_song)) % song_count;
    }
    frame.call(sdk_rmonPrintf_empty, address(0x8009DDCC), mode()); // "race type is %d\n"
    const int32_t after = mode();
    if (after == intro) frame.call(music_load_and_start_song, intro_song);
    if (const int32_t page = page_after(after); page >= 0) MEM_W(0, current_page) = page;
    MEM_B(0, menu_active) = 1;

    for (int car = 0; car < 8; ++car) {
        const gpr model = ADD32(records::next_race, records::RaceSetup::models + car * 4);
        if (uint32_t(MEM_W(0, model)) >= uint32_t(records::CarModel::count)) MEM_W(0, model) = 0;
    }
}
