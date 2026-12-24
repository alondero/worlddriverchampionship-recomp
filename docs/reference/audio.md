# Audio reference

WDC's BOSS microcode combines graphics and audio in graphics tasks. Its measured
location and handshake are recorded in [peer research](../research/first-playable.md).
The game selects 22000 Hz during startup. The host receives signed 16-bit
stereo samples through the runtime's audio callbacks.

`aspMain.us.toml` translates BOSS, not a borrowed standalone audio microcode.
The SDK AI entries in `rom-symbols.toml` use the port's `src/audio_ai.cpp`
hooks. WDC submits its 0x4000-byte circular buffer at 0x803F0400 from
`func_80042FA8` (`src/game_audio_retire.cpp`) and derives the next write position from the current DMA's
remaining byte count. Treating each graphics-frame submission as an immediately
completed, copied buffer causes an ever-growing backlog and reads samples
before BOSS fills them.

`src/audio_dma.cpp` models two hardware DMA descriptors and an elapsed sample
clock. Status reports busy/full; length reports only the current descriptor in
8-byte units. Polling AI copies the elapsed portion of runtime-owned RDRAM
synchronously on the calling guest thread, before the next BOSS ring update.
It retains addresses rather than host pointers. A frequency reset discards DMA
state. The existing runtime dispatches AI events at VI boundaries.

BOSS synthesizes 349-frame blocks during the intro, writing each block to the
ring as 512, 512, and 372-byte RSP DMA requests. Every second block begins four
bytes into an eight-byte word. The hardware aligns DRAM addresses down and
rounds inclusive DMA lengths up to eight bytes; a request with length register
`0x173` transfers 376 bytes. The pinned runtime only added one to that register,
copying 372 bytes. This left one stereo frame from the previous ring lap every
698 frames, producing periodic clicks already present in PCM before SDL.

Patch 0018 fixes rounding in both RSP DMA directions. The addressing and guest
AI clock are unchanged. The current upstream
[runtime helper](https://github.com/N64Recomp/N64ModernRuntime/blob/main/librecomp/include/librecomp/rsp.hpp)
has the same short-copy behavior; the reference
[ares register handling](https://github.com/ares-emulator/ares/blob/master/ares/n64/rsp/io.cpp)
and [DMA loop](https://github.com/ares-emulator/ares/blob/master/ares/n64/rsp/dma.cpp)
transfer whole eight-byte words. `wdc_rsp_dma` reproduces the two-block pattern
with synthetic word-swapped memory and checks both transfer directions, short
lengths, full-page transfers, address masking and guard bytes.

Verification used the USA ROM and a captured intro BOSS task: replaying it with
rounded DMA lengths corrected exactly the missing stereo frame in the output
ring. In the first 40 seconds of captured PCM, the original player had 168
isolated impulses on one 698-frame phase; the patched player had none under
the same check (opposite adjacent differences above 800 s16 units and six
times the surrounding 32-frame difference RMS). This is a signal diagnostic,
not a physical-output listening comparison. These checks distinguish
synthesis corruption from host starvation;
long scheduling stalls can still exhaust the playback reserve described below.

The ROM's SFX voice update has a separate one-shot lifetime bug exposed by
native 60 fps. `func_80043A30` stops non-looping voices whose source position
has reached their length, then merges pending pitch changes. With one synthesis
block per game frame, a pitch change can repeatedly undo that stop. Hawaii's
passing-car sample 80 was observed with position 8,255 beyond its 8,240-frame
length and a nonzero pitch. Multiple blocks per frame often hide this because
the next block stops the voice without another pending update.

`src/game_audio_build.cpp` recovers that function and asks `src/game_audio.cpp`
before it merges a pending pitch into an exhausted positional SFX voice. Channels 6..9 are always positional. The ROM uses
channels 0..3 for music while music is enabled: `func_80021850` resets those
four low positional objects and reduces the active object count byte at
`8007E850` to four. When music volume is zero, `func_800217CC` expands the
count to eight and channels 0..3 carry positional effects too. The query reads
that game-owned byte and applies the same exhausted one-shot guard to low
channels only while the positional pool owns them; music-owned low channels,
volume updates, looping engines and the full-state transfer for a new sound
retain their ROM behavior. This ownership split explains the issue-98 report
that crackling at 60 fps appeared only with music volume zero.

`wdc_audio_voice_rom` executes the recovered stop/merge stage and finished
query, including repeated pending updates, the exact endpoint, the last valid
frame, looping, slot reuse, low-channel ownership with the pool expanded, and
music ownership with the pool reduced. Synthesis is outside that fixture. In a
separate two-minute replay of captured Hawaii effect parameters through the
real audio generator and BOSS, the original high-channel change reduced
isolated impulses from 113 to 3; those same 3 were present with the affected
effects muted. This is signal evidence, not a listening test.

`src/audio.cpp` reverses the halfwords in each word-swapped signed stereo pair,
queues host-owned buffers under a mutex, and opens/feeds SDL only on the main
thread. Playback starts paused and waits for 100 ms of actual PCM or three
obtained SDL callback periods, whichever is larger (capped at 200 ms to leave
room for a 30 Hz batch below the 250 ms backlog ceiling). An empty
playing queue pauses and rebuilds the same reserve before resuming. Synthetic
silence is not inserted between PCM blocks. Host output is bounded to 250 ms
at each pump; long stalls discard stale sound. Device-open and queue
failures retry after one second. Frequency changes discard both pending and
device audio, including resets to the same frequency. Host queue size is not
used as the guest DMA cursor.

The SDL device accepts the guest's s16 stereo rate with no allowed format/rate
changes. SDL owns any persistent conversion to the physical endpoint; the port
does not create a fresh resampler per DMA fragment. Windows defaults to WASAPI
before SDL initialization, while honoring an explicit `SDL_AUDIODRIVER`.
`WDC_AUDIO_STATS=1` logs device period/reserve, detected empty queues, playback
starts and backlog discards. Every two seconds it also reports PCM frames
submitted to SDL and whether the device has started playing.

Peer comparison: [Zelda64Recomp](https://github.com/Zelda64Recomp/Zelda64Recomp/blob/dev/src/main/main.cpp)
and [BanjoRecomp](https://github.com/BanjoRecomp/BanjoRecomp/blob/main/src/main/main.cpp)
use a 48 kHz host device, preserve boundary samples for their chunk resampler,
reserve audio in feedback, bound accumulated latency and select WASAPI on
Windows because of DirectSound queueing issues. AeroGauge's `src/aero_audio.cpp`
uses a persistent SDL conversion stream and waits for 100 ms or three device
periods of PCM at startup and after starvation. WDC adopts that buffering
policy, retaining its own DMA cursor because BOSS streams a circular buffer
inside graphics tasks rather than submitting standalone audio tasks.

Host tests exercise the circular-buffer submission cadence, deferred reads,
FIFO status/current length, fractional clock, idle/reset behavior, stereo byte
order, device recovery and bounded output. The output test feeds the real DMA
clock into the host sink at 30 Hz while a simulated device consumes independent
512/1024-frame periods at 22000/48000 Hz. Twenty-second runs include recurring
80 ms main-thread delays; a separate starvation case checks that tiny fragments
cannot restart playback before the PCM reserve is restored. A 2048-frame
startup case checks that a capped reserve remains reachable by 30 Hz batches.
The device is stubbed, so these tests do not validate SDL's resampler or physical
playback. Captured output and successful driving do not alone establish full
audio fidelity; listening acceptance and other tracks remain necessary.

## Music

The music is 19 songs, converted from six-channel FastTracker II modules.
`src/game_music.h` has the memory layout, `src/game_music_load.cpp` loads a song
and `src/game_music_player.cpp` plays it. The mixer advances the song by one tick
at a time while 800927A0 is set. Channel n plays on voice n.

- Songs: the sample banks are listed at 800928E0 and the songs at 8009292C, both
  u32[19]. Every song first loads the common bank at cartridge 0xC0F890 into the
  sample slots from 0 on, then its own bank over it. Slots 0x3C to 0x91 hold the
  86 sound effects, listed at 800929A0 as cartridge start and end.
- A bank's sample: s32 flags, s32 PCM bytes, u16 panning at +0xC, s8 relative
  note, s8 finetune, volume and type at +0x10, 0x80 bytes of decoding tables at
  +0x14, 0x400 bytes of decoder states if flag 1 is set, then the coded data at
  an even address. Flag 0x80 in a song's bank keeps the common bank's data. The
  last sample's flags are -1.
- A song: s32 instrument count, 96 bytes of sample numbers per instrument, the
  header (s16 orders, restart, channels, patterns, speed, tempo, u8[256] order
  table), u32[256] pattern offsets, u16[256] pattern lengths and the packed rows.
- Rows use FastTracker II's packing. The unpacker subtracts 0x10 from the volume
  column, so 0 to 0x40 is a volume, 0xB0 to 0xBF a panning and 0xF0 nothing.
- Timing: `speed` ticks per row, 2/5 of the tempo in ticks per second.
- Pitch uses Amiga periods: 8363 * 1712 / period Hz. Periods are four times the
  parameter units, and an upward portamento stops at 0x38.
- Played effects: 1, 2, 3, 4, 8, 9, A, B, C, D to row 0, F, G, and E9, EC, ED,
  EE. Effects 5, 6 and 7 are read but do nothing between rows, there is no
  arpeggio, and samples never loop. Other effects only print a message that the
  release build drops. The songs use 195 extra fine portamentos (X), all ignored.
- D with a row other than 0, and 9 on a sample without decoder states, hang the
  game on purpose. No song uses D.
- A negative finetune interpolates the period table away from the next entry.
- Decoder states have room for ten samples at 803F4A70. Song 0 has twelve, and
  its patterns, loaded later at 803F7270, overwrite the last two, of
  which the twelfth is the empty end entry.
- Loading runs in its own thread. `func_800441D8` asks for a song and
  `func_80044264` starts it when it is there; `func_80044130` does both and waits.

## Unused CPU mixer

`src/game_software_mixer.cpp` holds four functions that nothing calls: a mono to
stereo copy and three forms of mixing two voices at their own pitch. They read
decoded samples through the TLB, from an 8 KiB ring at n MiB for voice n, and no
code maps those addresses. BOSS replaced them. Their voices are 0x68 bytes with
a 32.32 byte position at 0, a 16.16 step at 8 and the volumes at 0x14 and 0x16;
the live voices of `src/game_voices.cpp` have another layout.

## Sound requests of cars

Continues "Sounds in space". Layouts are in `src/game_sound_requests.h`.

- A request is 20 bytes: source, scene, u16 kind, float32 distance, next. Two
  banks of 32 start at `800B1BD0`; `8007E85C` points at the one being filled and
  `8007E834` counts it. Kind 7 marks a dropped request.
- A car source is 12 bytes: car, s16 sound (-1 free), u16 volume (`0x4000` is
  full), 16.16 pitch. There are 16 at `800B20D0`, and four at `800B2190` for the
  rolling and echo sounds (kind 6). A car keeps the indices of its engine and
  event sources at `+0xA04` and `+0xA06`.
- Requests are ordered by distance to the camera. The own car sorts first (-100)
  and kind 6 last (32000); both are dropped when the camera is more than 100
  units from that car. A source heard in the last frame counts as 2% nearer for
  each place it had in that frame's order.
- `800927A4` is the music volume, 0 to 64, and `800927A0` says whether music
  plays; `8009297C` is the effects volume. Changing the music volume to or from 0
  moves mixer channels 0 to 3 between the music and the voices.

Sounds of a car:

| Sound | Numbers | Follows |
| --- | --- | --- |
| Engine | the car model's `+0x7C`; the next one from outside | engine speed, sampled at 4000 rpm |
| Skid | `0x41` to `0x44`, by surface | slide strength of wheels 1 and 3 |
| Wall impact | `0x48` up to `0x45` | closing speed |
| Car contact | `0x4C` up to `0x49` | contact strength |
| Gear up, down, first | `0x50`, `0x51`, `0x52` | |
| Rolling | `0x73` to `0x78`, by surface | road speed |
| Echo | `0x4D` to `0x4F` | road and engine speed |

The echo plays on track regions whose kind has byte `+0xB` equal to 13, 19 or 22.
No data names it; the reading comes from its engine pitch and slow fade.

Oddity kept from the ROM: kind 6 requests check that a source is free, but not
that the request bank has room.

## Sound effects and volumes

`func_80044504(channel, sample, volume, pitch)` in `src/game_sound_start.cpp`
plays an effect once. A pitch of 0x20000 is the recorded one, twice the mixer's
16.16 unit. The menus use channel 6, volume 0x4000 and samples 0x3D to 0x3F.
`func_800444BC` sets the audio up at boot; it loads song 0 and leaves it off.

Two faders at 80092980 (u16 mode, s16 target, s16 level) can move the music
volume at 800927A4 and the effects volume at 8009297C, both 0 to 64. The game
steps them once, at boot, and later writes the volumes itself: 7 times the
setting of 0 to 9. Modes: 0 jump, 1 fade by an eighth of the way, 2 decay by an
eighth, 3 hold, 4 silence, 5 fade out by 1.

Coded samples are 9 bytes for 16 samples. Byte 0 is a shift (high half, plus 11)
and a predictor (low half); the other eight hold signed 4-bit residuals, high
half first. A predictor is two s16, c0 and c1, and a sample is
`(c0 * second last + c1 * last + (residual << shift)) >> 11`. An uncalled CPU
decoder at 80044600 shows this; BOSS decodes on the RSP. The decoder's state is
the last two samples.

## Sounds in space

During a race, cars and the course ask for sounds each frame. A request names a
source, the scene that hears it and a kind; there is room for 32 a frame.
`src/game_sound_list.cpp` gives the requests to voices, and
`src/game_sound_voices.cpp` works out what the viewer hears of each voice.

There are eight voices of 0x38 bytes at `800B2280`. The first four have mixer
channels 6 to 9. The others have channels 0 to 3 and are used only when no music
plays. The order of importance, which decides who may take a voice, is: a
one-shot, the viewer's own car, another car, a course sound, tyres and echo,
and free. A sound that plays once is never taken away; one that loops ends when
nobody asks for it in a frame.

| Kind | Source | Heard at |
| --- | --- | --- |
| 0 | course sound in the track data | its fixed position |
| 1, 3 | another car, looping or once | the car |
| 2, 4 | the viewer's car, looping or once | the viewer in views 0 and 1, else the car |
| 5 | one-shot of the game itself | everywhere the same |
| 6 | tyres, road and echo of the car | the viewer |

A course sound is 0x14 bytes: u8 instrument, u8 flags (0x10: no Doppler), u16
volume, +0x06 u16 interval in frames, +0x08 float32[3] position. Interval 0
loops; any other plays once each time the source has been asked for that often.
Only 16 of those are counted in a race, and later ones stay silent.

Volume falls with the square of the distance and reaches nothing at 100 m, or at
140 m for a course sound. A voice beyond that is freed. In views 0 and 1,
everything but the own car is a quarter quieter. The direction to the source
splits the volume between the sides, each at most 0x4000.

Pitch is 16.16 with 0x20000 as recorded; the mixer gets half of it. Course sounds
play at 0x10000. The Doppler shift uses how far the source and the viewer moved
since the last frame, a speed of sound of 343 m/s, and limits of 3/16 and 3 times
the recorded pitch. The frame after a camera cut keeps the last pitch.

When the race is paused or a replay is stopped, one frame silences and frees
every voice and later frames do nothing until it goes on.

## Music

The music is 19 songs, converted from six-channel FastTracker II modules.
`src/game_music.h` has the memory layout, `src/game_music_load.cpp` loads a song
and `src/game_music_player.cpp` plays it. The mixer advances the song by one tick
at a time while 800927A0 is set. Channel n plays on voice n.

- Songs: the sample banks are listed at 800928E0 and the songs at 8009292C, both
  u32[19]. Every song first loads the common bank at cartridge 0xC0F890 into the
  sample slots from 0 on, then its own bank over it. Slots 0x3C to 0x91 hold the
  86 sound effects, listed at 800929A0 as cartridge start and end.
- A bank's sample: s32 flags, s32 PCM bytes, u16 panning at +0xC, s8 relative
  note, s8 finetune, volume and type at +0x10, 0x80 bytes of decoding tables at
  +0x14, 0x400 bytes of decoder states if flag 1 is set, then the coded data at
  an even address. Flag 0x80 in a song's bank keeps the common bank's data. The
  last sample's flags are -1.
- A song: s32 instrument count, 96 bytes of sample numbers per instrument, the
  header (s16 orders, restart, channels, patterns, speed, tempo, u8[256] order
  table), u32[256] pattern offsets, u16[256] pattern lengths and the packed rows.
- Rows use FastTracker II's packing. The unpacker subtracts 0x10 from the volume
  column, so 0 to 0x40 is a volume, 0xB0 to 0xBF a panning and 0xF0 nothing.
- Timing: `speed` ticks per row, 2/5 of the tempo in ticks per second.
- Pitch uses Amiga periods: 8363 * 1712 / period Hz. Periods are four times the
  parameter units, and an upward portamento stops at 0x38.
- Played effects: 1, 2, 3, 4, 8, 9, A, B, C, D to row 0, F, G, and E9, EC, ED,
  EE. Effects 5, 6 and 7 are read but do nothing between rows, there is no
  arpeggio, and samples never loop. Other effects only print a message that the
  release build drops. The songs use 195 extra fine portamentos (X), all ignored.
- D with a row other than 0, and 9 on a sample without decoder states, hang the
  game on purpose. No song uses D.
- A negative finetune interpolates the period table away from the next entry.
- Decoder states have room for ten samples at 803F4A70. Song 0 has twelve, and
  its patterns, loaded later at 803F7270, overwrite the last two, of
  which the twelfth is the empty end entry.
- Loading runs in its own thread. `func_800441D8` asks for a song and
  `func_80044264` starts it when it is there; `func_80044130` does both and waits.

## Unused CPU mixer

`src/game_software_mixer.cpp` holds four functions that nothing calls: a mono to
stereo copy and three forms of mixing two voices at their own pitch. They read
decoded samples through the TLB, from an 8 KiB ring at n MiB for voice n, and no
code maps those addresses. BOSS replaced them. Their voices are 0x68 bytes with
a 32.32 byte position at 0, a 16.16 step at 8 and the volumes at 0x14 and 0x16;
the live voices of `src/game_voices.cpp` have another layout.

## Sound requests of cars

Continues "Sounds in space". Layouts are in `src/game_sound_requests.h`.

- A request is 20 bytes: source, scene, u16 kind, float32 distance, next. Two
  banks of 32 start at `800B1BD0`; `8007E85C` points at the one being filled and
  `8007E834` counts it. Kind 7 marks a dropped request.
- A car source is 12 bytes: car, s16 sound (-1 free), u16 volume (`0x4000` is
  full), 16.16 pitch. There are 16 at `800B20D0`, and four at `800B2190` for the
  rolling and echo sounds (kind 6). A car keeps the indices of its engine and
  event sources at `+0xA04` and `+0xA06`.
- Requests are ordered by distance to the camera. The own car sorts first (-100)
  and kind 6 last (32000); both are dropped when the camera is more than 100
  units from that car. A source heard in the last frame counts as 2% nearer for
  each place it had in that frame's order.
- `800927A4` is the music volume, 0 to 64, and `800927A0` says whether music
  plays; `8009297C` is the effects volume. Changing the music volume to or from 0
  moves mixer channels 0 to 3 between the music and the voices.

Sounds of a car:

| Sound | Numbers | Follows |
| --- | --- | --- |
| Engine | the car model's `+0x7C`; the next one from outside | engine speed, sampled at 4000 rpm |
| Skid | `0x41` to `0x44`, by surface | slide strength of wheels 1 and 3 |
| Wall impact | `0x48` up to `0x45` | closing speed |
| Car contact | `0x4C` up to `0x49` | contact strength |
| Gear up, down, first | `0x50`, `0x51`, `0x52` | |
| Rolling | `0x73` to `0x78`, by surface | road speed |
| Echo | `0x4D` to `0x4F` | road and engine speed |

The echo plays on track regions whose kind has byte `+0xB` equal to 13, 19 or 22.
No data names it; the reading comes from its engine pitch and slow fade.

Oddity kept from the ROM: kind 6 requests check that a source is free, but not
that the request bank has room.

## Sound effects and volumes

`func_80044504(channel, sample, volume, pitch)` in `src/game_sound_start.cpp`
plays an effect once. A pitch of 0x20000 is the recorded one, twice the mixer's
16.16 unit. The menus use channel 6, volume 0x4000 and samples 0x3D to 0x3F.
`func_800444BC` sets the audio up at boot; it loads song 0 and leaves it off.

Two faders at 80092980 (u16 mode, s16 target, s16 level) can move the music
volume at 800927A4 and the effects volume at 8009297C, both 0 to 64. The game
steps them once, at boot, and later writes the volumes itself: 7 times the
setting of 0 to 9. Modes: 0 jump, 1 fade by an eighth of the way, 2 decay by an
eighth, 3 hold, 4 silence, 5 fade out by 1.

Coded samples are 9 bytes for 16 samples. Byte 0 is a shift (high half, plus 11)
and a predictor (low half); the other eight hold signed 4-bit residuals, high
half first. A predictor is two s16, c0 and c1, and a sample is
`(c0 * second last + c1 * last + (residual << shift)) >> 11`. An uncalled CPU
decoder at 80044600 shows this; BOSS decodes on the RSP. The decoder's state is
the last two samples.

## Sounds in space

During a race, cars and the course ask for sounds each frame. A request names a
source, the scene that hears it and a kind; there is room for 32 a frame.
`src/game_sound_list.cpp` gives the requests to voices, and
`src/game_sound_voices.cpp` works out what the viewer hears of each voice.

There are eight voices of 0x38 bytes at `800B2280`. The first four have mixer
channels 6 to 9. The others have channels 0 to 3 and are used only when no music
plays. The order of importance, which decides who may take a voice, is: a
one-shot, the viewer's own car, another car, a course sound, tyres and echo,
and free. A sound that plays once is never taken away; one that loops ends when
nobody asks for it in a frame.

| Kind | Source | Heard at |
| --- | --- | --- |
| 0 | course sound in the track data | its fixed position |
| 1, 3 | another car, looping or once | the car |
| 2, 4 | the viewer's car, looping or once | the viewer in views 0 and 1, else the car |
| 5 | one-shot of the game itself | everywhere the same |
| 6 | tyres, road and echo of the car | the viewer |

A course sound is 0x14 bytes: u8 instrument, u8 flags (0x10: no Doppler), u16
volume, +0x06 u16 interval in frames, +0x08 float32[3] position. Interval 0
loops; any other plays once each time the source has been asked for that often.
Only 16 of those are counted in a race, and later ones stay silent.

Volume falls with the square of the distance and reaches nothing at 100 m, or at
140 m for a course sound. A voice beyond that is freed. In views 0 and 1,
everything but the own car is a quarter quieter. The direction to the source
splits the volume between the sides, each at most 0x4000.

Pitch is 16.16 with 0x20000 as recorded; the mixer gets half of it. Course sounds
play at 0x10000. The Doppler shift uses how far the source and the viewer moved
since the last frame, a speed of sound of 343 m/s, and limits of 3/16 and 3 times
the recorded pitch. The frame after a camera cut keeps the last pitch.

When the race is paused or a replay is stopped, one frame silences and frees
every voice and later frames do nothing until it goes on.
