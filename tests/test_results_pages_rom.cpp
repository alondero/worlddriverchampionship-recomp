// The pages of results over the ROM's own texts and tables: every lap of a long
// race with the fastest in gold, the career points multiplier, and the way
// through all pages at once. Text objects are stand-ins that keep their string.
#undef NDEBUG
#include "game_career_object.h"
#include "game_career_records.h"
#include "game_race_results.h"
#include "game_save_hooks.h"
#include "guest_texts.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {
struct Text { std::string string; int red = 0; };
std::map<uint32_t, Text> texts;              // by the text object's address
uint32_t pressed = 0;                        // actions of the first pad

std::string read(uint8_t* rdram, gpr at) {
    std::string result;
    for (int i = 0; i < 80 && MEM_BU(i, at) != 0; ++i) result += char(MEM_BU(i, at));
    return result;
}
void set_text(uint8_t* rdram, recomp_context* ctx) { texts[uint32_t(ctx->r4)].string = read(rdram, ctx->r6); }
}

extern "C" {
void sdk_sprintf(uint8_t*, recomp_context*);
void results_page_player_times(uint8_t*, recomp_context*);
void results_page_career_points(uint8_t*, recomp_context*);
void results_count_career_points_step(uint8_t*, recomp_context*);
void results_step_page(uint8_t*, recomp_context*);
void results_handle_buttons(uint8_t*, recomp_context*);
void results_start_page(uint8_t*, recomp_context*);
void switch_error(const char*, uint32_t, uint32_t) { std::abort(); }
void do_break(uint32_t) { std::abort(); }

void text_set_game(uint8_t* rdram, recomp_context* ctx) { set_text(rdram, ctx); }
void text_set_small_game(uint8_t* rdram, recomp_context* ctx) { set_text(rdram, ctx); }
void text_set_small_number(uint8_t* rdram, recomp_context* ctx) { set_text(rdram, ctx); }
void text_set_big_number(uint8_t* rdram, recomp_context* ctx) { set_text(rdram, ctx); }
void text_set_color(uint8_t*, recomp_context* ctx) { texts[uint32_t(ctx->r4)].red = int(ctx->r5); }
void input_take_press(uint8_t*, recomp_context* ctx) {
    ctx->r2 = pressed & uint32_t(ctx->r5);
    pressed &= ~uint32_t(ctx->r5);
}
// Parts of the game that these pages only tell something.
#define QUIET(name) void name(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
QUIET(career_add_points_and_sort) QUIET(career_file_qualifying) QUIET(career_find_beaten_records) QUIET(credits_load_page)
QUIET(music_request_song) QUIET(music_start_when_loaded) QUIET(scene_request_layout) QUIET(sdk_rmonPrintf_empty)
QUIET(sound_return_music_channels) QUIET(sound_take_music_channels) QUIET(stick_as_dpad) QUIET(image_set_color) QUIET(image_get_color)
QUIET(career_team_id) QUIET(career_car_team_id) QUIET(career_gt1_events_offered) QUIET(career_count_finished_event) QUIET(career_end_ghost_replay) QUIET(career_file_arcade_race) QUIET(career_file_championship_race)
QUIET(career_file_time_attack) QUIET(career_file_versus_race) QUIET(career_ghost_is_watched) QUIET(career_setup_championship_race)
QUIET(career_setup_win_sequence) QUIET(frame_callback_set) QUIET(music_load_and_start_song) QUIET(race_exit_scene) QUIET(race_leave)
#undef QUIET
void text_copy_name_12(uint8_t*, recomp_context*) {}
void float_truncate(uint8_t*, recomp_context* ctx) { ctx->r2 = int32_t(ctx->f12.fl); }
void sdk_proutSprintf(uint8_t*, recomp_context*);
recomp_func_t* get_function(int32_t) { return sdk_proutSprintf; } // where sdk_sprintf writes
void career_car_model(uint8_t*, recomp_context* ctx) { ctx->r2 = 0; }
void career_car_name(uint8_t*, recomp_context* ctx) { ctx->r2 = int32_t(rom_text::space_5.address); }
void career_team_name(uint8_t*, recomp_context* ctx) { ctx->r2 = int32_t(rom_text::space_5.address); }
}

int main(int argc, char** argv) {
    namespace results = wdc::race_texts;
    namespace career = wdc::career;
    namespace hooks = wdc::saves::hooks;
    assert(argc == 2);
    std::vector<uint8_t> memory(8 * 1024 * 1024);
    auto* rdram = memory.data();
    std::ifstream rom(argv[1], std::ios::binary);
    rom.seekg(0x1000);
    std::vector<char> data(0x100000);
    assert(rom.read(data.data(), std::streamsize(data.size())));
    for (size_t i = 0; i < data.size(); ++i) MEM_B(int(i), int32_t(0x80000400)) = data[i];
    const auto call = [&](recomp_func_t* function, gpr argument = 0) {
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000);
        ctx.r4 = argument;
        function(rdram, &ctx);
        return int32_t(ctx.r2);
    };
    const auto label = [](int index) { return texts[uint32_t(results::Texts::text(index))]; };
    const gpr own = career::result(0), race = globals::next_race;
    constexpr int first_lap = 7;

    // Ten laps, the eighth is the fastest.
    const std::vector<float> laps{95.5f, 92.25f, 91.75f, 93.0f, 92.5f, 91.5f, 92.0f, 89.25f, 90.5f, 91.0f};
    MEM_W(career::RaceSetup::laps, race) = int(laps.size());
    MEM_W(career::RaceSetup::mode, race) = career::Arcade;
    globals::race_human_count(rdram) = 1;
    float total = 0;
    for (size_t i = 0; i < laps.size(); ++i) {
        wdc::guest::store_float(rdram, own, int(i * 4), laps[i]);
        total += laps[i];
    }
    wdc::guest::store_float(rdram, own, career::Result::seconds, total);
    wdc::guest::store_float(rdram, own, career::Result::best_lap, 89.25f);
    const auto row = [&](int i) { return label(first_lap + i); };
    const auto expect = [&](int i, int lap, const char* time) {
        const std::string wanted = std::to_string(lap) + "  " + time;
        if (row(i).string != wanted) std::cerr << "row " << i << ": '" << row(i).string << "', expected '" << wanted << "'\n";
        assert(row(i).string == wanted);
        assert((row(i).red == results::gold.red) == (lap == 8));
    };
    call(results_page_player_times); // the ROM: laps 5 to 9 under the numbers 1 to 5, and none gold
    assert(row(0).string == "1  001:32.50" && row(4).string == "5  001:30.50");
    for (int i = 0; i < 5; ++i) assert(row(i).red != results::gold.red);

    hooks::all_laps = true;
    globals::results_page(rdram) = results::TimesPage;
    globals::results_page_shown(rdram) = 0;
    globals::results_texts_wanted(rdram) = 0;
    globals::results_page_updates(rdram) = 0;
    call(results_page_player_times);
    const char* const shown[] = {"001:35.50", "001:32.25", "001:31.75", "001:33.00", "001:32.50", "001:31.50", "001:32.00", "001:29.25", "001:30.50", "001:31.00"};
    std::vector<bool> seen(laps.size());
    const auto look = [&](int from) {
        for (int i = 0; i < 5; ++i) {
            expect(i, from + i + 1, shown[from + i]);
            seen[size_t(from + i)] = true;
        }
        const int gold_row = 7 - from;
        assert(globals::results_best_lap_row(rdram) == (gold_row >= 0 && gold_row < 5 ? gold_row : -1));
    };
    look(0);
    // By itself it moves on to the last laps, before the page ends.
    int from = 0;
    for (int update = 0; update < 400 && globals::results_page(rdram) == results::TimesPage && from < 5; ++update) {
        call(results_step_page);
        if (row(0).string.starts_with(std::to_string(from + 2) + " ")) look(++from);
    }
    assert(from == 5);
    for (const bool one : seen) assert(one);
    // And with the buttons, as far as it goes.
    constexpr uint32_t up = 0x8, down = 0x2, accept = 0x10;
    for (int i = 4; i >= -1; --i) {
        pressed = up;
        call(results_handle_buttons);
        look(std::max(i, 0));
    }
    pressed = down;
    call(results_handle_buttons);
    look(1);
    // Five laps stay as they were.
    MEM_W(career::RaceSetup::laps, race) = 5;
    call(results_page_player_times);
    for (int i = 0; i < 5; ++i) assert(row(i).string == std::to_string(i + 1) + "  " + shown[i]);

    // Career points, for a race that also wins the cup from the pole.
    for (int i = 0; i < career::Object::bytes; i += 4) MEM_W(i, globals::career) = 0;
    MEM_W(career::RaceSetup::slots, race) = 0;
    const gpr event = ADD32(globals::career, career::Object::events), driver = wdc::guest::address(globals::career.address);
    const auto earn = [&](int percent, int32_t before, int place, std::vector<int32_t>* parts = nullptr) {
        hooks::points_percent = percent;
        MEM_W(career::EventRecord::id, event) = 0;
        MEM_W(career::EventRecord::rounds, event) = 1;
        MEM_W(career::EventRecord::round, event) = 0;
        MEM_W(career::EventRecord::prize, event) = MEM_W(career::EventInfo::prize, int32_t(career::EventInfo::table));
        MEM_W(career::Driver::points, driver) = before;
        MEM_W(career::Result::place, own) = place;
        call(results_page_career_points);
        if (parts) for (int i = 0; i < 3; ++i) parts->push_back(MEM_W(i * 4, globals::results_points_left));
        int steps = 0;
        while (globals::results_counting(rdram) != 0) {
            call(results_count_career_points_step);
            assert(++steps < 100000);
        }
        return int32_t(MEM_W(career::Driver::points, driver));
    };
    std::vector<int32_t> plain, half, twice;
    const int32_t once = earn(100, 1000, 0, &plain);
    const auto word = [&](uint32_t address) { return int32_t(MEM_W(0, int32_t(address))); };
    const int32_t prize = word(career::EventInfo::table);
    assert(plain[0] == word(globals::career_race_points.address) * prize); // the ROM's tables, untouched
    assert(plain[1] == word(globals::event_bonuses.address + 0xC));
    assert(plain[2] == word(globals::event_bonuses.address));
    assert(once == 1000 + plain[0] + plain[1] + plain[2]);
    const int32_t two = earn(200, 1000, 0, &twice), one_and_half = earn(150, 1000, 0, &half);
    for (int i = 0; i < 3; ++i) assert(twice[size_t(i)] == 2 * plain[size_t(i)] && half[size_t(i)] == plain[size_t(i)] * 3 / 2);
    assert(two - 1000 == 2 * (once - 1000) && one_and_half - 1000 == (once - 1000) * 3 / 2);
    // Near the ROM's limit.
    for (const int32_t before : {99'999'000, 99'999'990, 99'999'999})
        for (const int percent : {150, 200}) {
            const int32_t after = earn(percent, before, 0);
            assert(after >= before && after <= 99'999'999);
        }
    hooks::points_percent = 100;

    // One press of A goes through every page to the question, and the next answers it.
    hooks::fast_results = true;
    globals::results_page(rdram) = results::PlacePage;
    globals::results_page_shown(rdram) = 1;
    globals::results_texts_wanted(rdram) = 0;
    MEM_W(career::RaceSetup::mode, race) = career::Championship;
    for (int i = 0; i < 8; ++i) {
        MEM_W(career::RaceSetup::models + i * 4, race) = i;
        MEM_W(career::Result::place, career::result(i)) = i;
    }
    std::vector<int> pages{results::PlacePage};
    earn(100, 1000, 0);
    MEM_W(career::Driver::points, driver) = 1000;
    pressed = accept;
    for (int update = 0; update < 30; ++update) {
        if (globals::results_texts_wanted(rdram) != 0) { // as at the start of a frame
            globals::results_texts_wanted(rdram) = 0;
            call(results_start_page);
        }
        call(results_handle_buttons);
        if (const int page = globals::results_page(rdram); page != pages.back()) pages.push_back(page);
    }
    assert(globals::results_page(rdram) == results::QuestionPage);
    assert((pages == std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8}));
    assert(MEM_W(career::Driver::points, driver) == once); // the points are counted on the way
    std::cout << "Results: ten laps with the fastest in gold, points at 1x, 1.5x and 2x, and all pages at one press\n";
}
