#pragma once

// What the replay director (src/game_replay_director.cpp) tells the ROM's replay
// controls, src/game_replay_controls.cpp. Game thread. All off, they are the ROM's.
namespace wdc::director {
inline bool takes_pad = false;          // the D-pad's wishes go to pad_wishes instead of the ROM's speeds
enum PadWish { faster = 1, slower = 2, step_on = 4, play_or_pause = 8 };
inline int pad_wishes = 0;
inline bool directing = false;          // the director decides which input samples run a step of the race
inline bool holding = false;            // this one does not
}
