#pragma once

#include <atomic>
#include <cstdint>

namespace wdc::visibility {
// SDL publishes host policy; hooks consume it on the guest render thread.
// Defaults preserve ROM behavior, including in the headless diagnostic.
// Distance 16 is the UI's bounded Unlimited mode; projection still needs a
// finite matrix, so it uses a large 64x practical range rather than infinity.
inline constexpr int unlimited_draw_distance = 16;
inline constexpr float unlimited_draw_distance_scale = 64.0f;
inline constexpr int max_track_sections = 1024;
void configure(bool full_cars, bool full_track, int distance);
float distance_scale();

// The rear-view mirror shows what the main view does: props, course objects,
// tire marks, sky and cars in full, instead of the ROM's short plain version.
// Set with the camera settings; read on the game thread for each picture, and
// for the arenas while a race loads. A thing without room is left out
// (src/game_scene_room.h).
inline std::atomic<bool> mirror_detail{};
// The views of two players show what one player's does: tire marks, smoke, the
// sun's glow, cars and track in full and as far, instead of the ROM's plainer
// and shorter version. Read like the mirror's.
inline std::atomic<bool> split_detail{};
inline bool split_in_full() { return split_detail.load(std::memory_order_relaxed); }
// Whether the views of a race with `scenes` of them have a single player's effects.
inline bool full_views(uint32_t scenes) { return scenes == 2 || split_in_full(); }
inline bool full_mirror() { return mirror_detail.load(std::memory_order_relaxed); }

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
