#pragma once

#include <cstdint>

namespace wdc::visibility {
// SDL publishes host policy; hooks consume it on the guest render thread.
// Defaults preserve ROM behavior, including in the headless diagnostic.
// Distance 16 is the UI's bounded Unlimited mode; projection still needs a
// finite matrix, so it uses a large 64x practical range rather than infinity.
inline constexpr int unlimited_draw_distance = 16;
inline constexpr float unlimited_draw_distance_scale = 64.0f;
inline constexpr int max_track_sections = 1024;
inline constexpr uint32_t track_section_list = 0x807F2880u; // up to 807F3880
void configure(bool full_cars, bool full_track, int distance);
float distance_scale();

// Queries for recovered scene code, on the game thread. No guest writes.
bool hide_menu_cars(uint8_t* rdram);              // title and main-menu pages
int32_t track_detail(int32_t level);
float car_detail_size(float size);
void extend_sections(uint8_t* rdram, uint32_t start, int& ahead, int& behind); // section counts
float scenery_cutoff(float squared);              // square world units
bool effect_too_far(int32_t squared);             // tire marks and smoke; square world units
bool small_track_faces();                         // draw faces the ROM drops for being tiny on screen
bool small_car_faces();
uint32_t reserve_command_arena(uint32_t& bytes);  // 0: use the ROM allocator
uint32_t reserve_packet_arenas(uint32_t& bytes);  // the first of two; 0: use the ROM allocator
}
