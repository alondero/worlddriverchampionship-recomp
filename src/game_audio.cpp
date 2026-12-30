#include "game_audio.h"
#include "recomp.h"
#include "guest_globals.h"

// audio_update_voices_and_plan (src/game_audio_build.cpp), game thread. The ROM stops
// exhausted one-shot voices, then merges pending pitch updates. At one
// synthesis block per rendered frame (common at 60 fps), that merge resurrects
// the voice on every frame, reading beyond the sample end. Multiple blocks at
// 30 fps often hide the problem because the second block stops it without
// another update.
//
// High SFX slots (voices 6..9) always stay stopped. Low slots (voices 0..3) do
// only while the positional pool owns them: game byte sound_voice_count (u8 slot count,
// fixed address, game thread) is 4 when music owns the low voices and 8 when
// music is muted and the pool expands. Voices 4 and 5 always belong to music.
// A full-state update for a new sound does not ask, so reusing a finished slot
// still works.
bool wdc::audio::keeps_stopped(uint8_t* rdram, int voice) {
    if (voice < 4) return 4 + voice < int(globals::sound_voice_count(rdram));
    return voice >= 6;
}
