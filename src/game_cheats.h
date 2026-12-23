#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace wdc::cheats {
enum class Cheat {
    Tracks, Gt1Cars, Gt2Cars, Challenger, Interceptor, Gt1Events, Gt2Events,
    InfiniteRestarts, MirrorChampionship, RaceSelect, Ending,
    PinkCars, BlackCars, SmallCars, InvisibleCars, RedSkidmarks, RetroGraphics,
    SuperBlur, ClearScene, EvilRob, TopDown, Cinematic,
    Hawaii, LesGets, LasVegas, NewZealand, Lisbon, Rome, Sydney, Zurich, Kyoto, BlackForest,
    Count
};
struct Description {
    Cheat cheat;
    const char* id;
    const char* name;
    const char* description;
};
// Session-only. The settings tab publishes these flags; the game thread reads them.
// Nothing here is stored in a config file or in the Controller Pak save.
inline constexpr std::array<Description, static_cast<std::size_t>(Cheat::Count)> catalog{{
    {Cheat::Tracks, "unlock_tracks", "All tracks",
     "Every track is available. To unlock only some of them, use the tracks by location below."},
    {Cheat::Gt1Cars, "unlock_gt1_cars", "All GT1 cars",
     "Every GT1 car and team is available. The Falcon Interceptor has its own switch."},
    {Cheat::Gt2Cars, "unlock_gt2_cars", "All GT2 cars",
     "Every GT2 car and team is available."},
    {Cheat::Challenger, "unlock_challenger", "Falcon Challenger",
     "The Falcon Challenger is available."},
    {Cheat::Interceptor, "unlock_interceptor", "Falcon Interceptor",
     "The Falcon Interceptor and the Boss team are available."},
    {Cheat::Gt1Events, "unlock_gt1_events", "All GT1 events",
     "Every GT1 Championship event is available. Results you earn there still count towards your saved career."},
    {Cheat::Gt2Events, "unlock_gt2_events", "All GT2 events",
     "Every GT2 Championship event is available. Results you earn there still count towards your saved career."},
    {Cheat::InfiniteRestarts, "infinite_restarts", "Infinite restarts",
     "Restart Championship races without using up your restart credits. The game shows nine credits while this is on."},
    {Cheat::MirrorChampionship, "mirror_championship", "Mirrored tracks",
     "Championship tracks are flipped left to right, from the next race you load."},
    {Cheat::RaceSelect, "race_select", "Race select",
     "Choose which Championship race to drive. Reopen the Championship menu to see it."},
    {Cheat::Ending, "show_ending", "Show the ending",
     "Plays the Championship ending once, the next time you open the Championship event menu."},
    {Cheat::PinkCars, "pink_cars", "Pink cars",
     "Paints the cars pink from the next race you load. Black cars wins if both are on. Original code: IGN64."},
    {Cheat::BlackCars, "black_cars", "Black cars",
     "Paints the cars black from the next race you load. Wins over Pink cars if both are on."},
    {Cheat::SmallCars, "small_cars", "Small cars",
     "Shrinks the cars on screen. Handling and collisions stay the same."},
    {Cheat::InvisibleCars, "invisible_cars", "Invisible cars",
     "Hides the car bodies. You can still race and crash into them."},
    {Cheat::RedSkidmarks, "red_skidmarks", "Red skid marks",
     "Tires leave red marks."},
    {Cheat::RetroGraphics, "retro_graphics", "Retro graphics",
     "Draws the track with the game's own alternate look."},
    {Cheat::SuperBlur, "super_blur", "Super blur",
     "Blurs the whole screen while racing."},
    {Cheat::ClearScene, "clear_scene", "Clear scene (debug)",
     "A leftover debug effect that clears the scene before the race display is drawn. This can hide the road."},
    {Cheat::EvilRob, "evilrob", "EVILROB McCloud",
     "A lighter, more powerful McCloud F-Type A. Pick that car, then load a new race."},
    {Cheat::TopDown, "top_down_camera", "Bird's-eye camera",
     "Races are shown from high above the car."},
    {Cheat::Cinematic, "cinematic_camera", "Trackside cameras",
     "Races are shown from cameras beside the track. You still drive. Wins over Bird's-eye camera if both are on."},
    {Cheat::Hawaii, "unlock_hawaii", "Hawaii", "Every Hawaii track layout is available. Original code: WEBSTEIN."},
    {Cheat::LesGets, "unlock_les_gets", "Les Gets", "Every Les Gets track layout is available. Original code: FRITZ."},
    {Cheat::LasVegas, "unlock_las_vegas", "Las Vegas", "Every Las Vegas track layout is available. Original code: UNCANNY."},
    {Cheat::NewZealand, "unlock_new_zealand", "New Zealand", "Every New Zealand track layout is available. Original code: VORTEX."},
    {Cheat::Lisbon, "unlock_lisbon", "Lisbon", "Every Lisbon track layout is available. Original code: JIGGLYPUFF."},
    {Cheat::Rome, "unlock_rome", "Rome", "Every Rome track layout is available. Original code: SKATEORDIE."},
    {Cheat::Sydney, "unlock_sydney", "Sydney", "Every Sydney track layout is available. Original code: FROZENSKY."},
    {Cheat::Zurich, "unlock_zurich", "Zurich", "Every Zurich track layout is available. Original code: JACQUELINE."},
    {Cheat::Kyoto, "unlock_kyoto", "Kyoto", "Every Kyoto track layout is available. Original code: STUFFY."},
    {Cheat::BlackForest, "unlock_black_forest", "Black Forest", "Every Black Forest track layout is available. Original code: JACKEDUP."},
}};

bool enabled(Cheat cheat);
void set_enabled(Cheat cheat, bool value);
// Atomically clear the one-shot request without changing native guest state.
bool consume_ending();

// Session views of career values for src/game_career.cpp. Each takes the
// stored value and returns what this caller may see; none writes guest RAM.
// Records are KSEG0 addresses; `caller` is the accessor's MIPS return address.
// An unknown caller, an unreadable record or a disabled cheat returns `stored`.
uint64_t car_available(uint8_t* rdram, uint64_t car, uint64_t stored, uint32_t caller);
uint64_t car_companion(uint8_t* rdram, uint64_t car, uint64_t stored, uint32_t caller);
uint64_t team_available(uint8_t* rdram, uint64_t team, uint64_t stored, uint32_t caller);
uint64_t team_class(uint8_t* rdram, uint64_t team, uint64_t stored, uint32_t caller);
uint64_t track_available(uint8_t* rdram, uint64_t track, uint64_t stored, uint32_t caller);
uint64_t event_available(uint8_t* rdram, uint64_t event, uint64_t stored, uint32_t caller);
uint64_t restart_count(uint64_t stored, uint32_t caller);
uint64_t charged_restarts(uint64_t requested, uint64_t stored, uint32_t caller);
uint64_t race_select(uint64_t stored);
uint64_t ending(uint64_t stored, uint32_t caller); // consumes the one-shot request

// Whether an original effect is on: the game's own flag or its session cheat.
bool mirror_championship(bool stored);
bool pink_cars(bool stored);
bool black_cars(bool stored);
bool red_skids(bool stored);
bool clear_scene(bool stored);

// A scene's camera mode, or the trackside cameras for a race view.
int32_t camera_mode(uint8_t* rdram, uint64_t scene, int32_t original);

// Motion-blur alpha: a transition's own fade wins over the cheat.
uint32_t blur(uint32_t stored);
}
