#include "game_car.h"
#include "game_framerate.h"
#include "guest_call.h"
#include "guest_memory.h"
#include "race_timebase.h"

#include <initializer_list>

extern "C" {
void vec3_copy(uint8_t*, recomp_context*); // out, source: copy a vector
void vec3_length_squared(uint8_t*, recomp_context*); // vector: length squared in f0
void vec3_dot(uint8_t*, recomp_context*); // vector, vector: dot product in f0
void vec3_subtract(uint8_t*, recomp_context*); // out, a, b: a - b
void vec3_divide_in_place(uint8_t*, recomp_context*); // vector, divisor: divide
void vec3_normalize_in_place(uint8_t*, recomp_context*); // vector: normalize
void course_voice_setup_free(uint8_t*, recomp_context*); // voice, mixer channel: set up as free
void course_voice_place(uint8_t*, recomp_context*); // voice, point: put it there, at rest
void course_sound_play(uint8_t*, recomp_context*); // voice, request: play a course sound
void car_sound_play_viewer(uint8_t*, recomp_context*); // voice, request: play a sound of the viewer's car
void car_sound_play_tires_road_echo(uint8_t*, recomp_context*); // voice, request: play tyres, road or echo of the viewer's car
void car_sound_play_other(uint8_t*, recomp_context*); // voice, request: play a sound of another car
void course_sound_play_once(uint8_t*, recomp_context*); // voice, request: play a one-shot, the same everywhere
void course_voice_silence_and_free(uint8_t*, recomp_context*); // voice: silence and free it
void course_voice_free(uint8_t*, recomp_context*); // voice: free it
void course_voice_update(uint8_t*, recomp_context*); // voice: update the mixer
void course_voice_volume_by_distance(uint8_t*, recomp_context*); // voice: volumes for its distance and side
void course_voice_doppler_pitch(uint8_t*, recomp_context*); // voice: Doppler pitch
void course_sound_is_due(uint8_t*, recomp_context*); // sound source: whether it is due
void sound_enable_positional(uint8_t*, recomp_context*); // starts the race's sounds, with or without music
void sound_channel_start_sample(uint8_t*, recomp_context*); // mixer channel, instrument, loops: start
void sound_channel_is_idle(uint8_t*, recomp_context*); // mixer channel: whether nothing plays on it
void sound_channel_set_pitch(uint8_t*, recomp_context*); // mixer channel, pitch: 0 stops it
void sound_channel_set_volumes(uint8_t*, recomp_context*); // mixer channel, left, right volume
void wdc_length3(uint8_t*, recomp_context*);   // vector: length in f0
}

// The race's sounds in space: what each of up to 8 voices plays, where it is,
// and how loud and how high the viewer hears it. src/game_sound_list.cpp gives
// the requests of a frame to voices; src/game_voices.cpp owns the mixer
// channels. Positions are world metres. Game thread; fixed USA addresses.
namespace {
using wdc::guest::address, wdc::guest::load_float, wdc::guest::store_float;
using wdc::guest::Frame;

// A voice.
constexpr uint32_t voices = 0x800B2280, voice_bytes = 0x38;
constexpr int voice_count = 8, first_effects_channel = 6;
constexpr int priority = 0x00;                    // u8, below
constexpr int channel = 0x01;                     // u8, mixer channel
constexpr int flags = 0x02;                       // u16, below
constexpr int instrument = 0x04;                  // s16
constexpr int left = 0x06, right = 0x08;          // u16, volumes for the mixer
constexpr int volume = 0x0A;                      // u16, at the source
constexpr int pitch = 0x0C, heard_pitch = 0x10;   // u32, 0x20000 as recorded; the second with Doppler
constexpr int distance = 0x14;                    // float32, squared
constexpr int at = 0x18, was_at = 0x24;           // float32[3], now and a frame ago
constexpr int voice_scene = 0x30, voice_source = 0x34; // u32, from the request

enum Priority { OneShot = 1, OwnCar, OtherCar, Course, Rolling, Free }; // a lower one takes the voice
constexpr int loops = 0x1, once = 0x2, flat = 0x4;   // once: nothing may take the voice; flat: same everywhere
constexpr int no_doppler = 0x1000, starts = 0x8000;  // starts: not yet handed to the mixer
constexpr int loudest = 0x4000;                      // for one side
constexpr int32_t recorded_pitch = 0x20000;

// A request, 32 at most in a frame: +0x00 u32 source, +0x04 u32 scene, +0x08 u16
// kind. The rest is the list's.
enum Kind { FixedSound, OtherCarSound, OwnCarSound, OtherCarSoundOnce, OwnCarSoundOnce, OneShotSound, RollingSound };
constexpr int request_source = 0x00, request_scene = 0x04, request_kind = 0x08, request_bytes = 0x14;
constexpr int request_limit = 32, once_kinds = 2; // added to a car's kind for a sound that plays once
constexpr gpr request_list = address(0x8007E85C), request_count = address(0x8007E834); // u32, u8

// What a car wants to be heard, 16 of these.
constexpr uint32_t car_sounds = 0x800B20D0;
constexpr int car_sound_count = 16, car_sound_bytes = 0x0C;
constexpr int sound_car = 0x00, sound_instrument = 0x04, sound_volume = 0x06, sound_pitch = 0x08; // u32, s16, u16, u32

// A sound that belongs to a place on the course, from the track data.
constexpr int course_instrument = 0x00, course_flags = 0x01; // u8 each
constexpr int course_volume = 0x02;                          // u16
constexpr int course_interval = 0x06;                        // u16, frames between two plays; 0 loops
constexpr int course_position = 0x08, course_bytes = 0x14;
constexpr int course_no_doppler = 0x10;

// Frames each course sound that repeats has waited: u32 source, u16 frames.
constexpr uint32_t waits = 0x800B2200;
constexpr int wait_count = 16, wait_bytes = 8;

// A scene and its viewer, the matrix of the camera that is on.
constexpr gpr active_scene = address(0x8007E570);
constexpr int scene_view = 0x74, scene_viewer = 0x2DC, scene_car = 0x2E0; // s32, u32, u32
constexpr int viewer_left = 0x10, viewer_at = 0x30, viewer_was_at = 0x40; // rows of the matrix
constexpr int viewer_jumped = 0x4C;                                       // s32, nonzero after a cut
constexpr int car_at = 0x44, car_was_at = 0x84;

constexpr gpr held = address(wdc::timebase::race_held), replay_held = address(0x8007DFA0); // s32, the race stands still
constexpr gpr silenced = address(0x8007E83C), silencing = address(0x8007E840); // u8, for a race that stands still
constexpr gpr write_bank = address(0x8007E844), read_bank = address(0x8007E848), previous_count = address(0x8007E84C); // u8
constexpr gpr stereo = address(0x8007E830);         // u8, always 1
constexpr gpr voices_used = address(0x8007E850);    // u8, 4 or 8
constexpr gpr sounds_on = address(0x8007E858);      // s16
constexpr gpr pending_sound = address(0x8007E868);  // s16, -1 without one
constexpr gpr music_plays = address(0x800927A0);    // s32: the mixer's channels 0 to 5 are not for effects
constexpr gpr volume_settings = address(0x80099970); // s32 music, s32 effects, 0 to 9
constexpr gpr music_volume = address(0x800927A4), effects_volume = address(0x8009297C); // s32, 0 to 63
constexpr gpr sample_seconds = address(wdc::timebase::sample_seconds); // float32

// Car record fields.
constexpr int engine_sound = 0xA04, event_sound = 0xA06; // s16, index of a car sound, -1 for none
constexpr int engine_heard = 0xA08;                      // float32, engine speed that is heard, -1 to begin with
constexpr int heard_gear = 0xA0C, heard_crash = 0xA0E;   // s16
constexpr int tyre_sound = 0xA10, tyre_volume = 0xA12;   // s16, u16
constexpr int cars = 8;

gpr checked_voice(gpr voice) {
    wdc_require_guest_range(voice, voice_bytes, 4);
    return voice;
}
gpr scene_of(uint8_t* rdram, gpr voice) {
    const gpr scene = MEM_W(voice_scene, voice);
    wdc_require_guest_range(scene, scene_car + 4, 4);
    return scene;
}
// Views 0 (bonnet) and 1 are from the car itself.
bool inside_car(uint8_t* rdram, gpr scene) { return uint32_t(MEM_W(scene_view, scene)) <= 1; }
gpr source_of(uint8_t* rdram, gpr request) {
    const gpr source = MEM_W(request_source, request);
    wdc_require_guest_range(source, car_sound_bytes, 4);
    return source;
}
void set_pitch(uint8_t* rdram, gpr voice, int32_t value) {
    MEM_W(pitch, voice) = value;
    MEM_W(heard_pitch, voice) = value;
}
// Sound, volume and pitch of a request that a car or the game itself made.
void take_car_sound(uint8_t* rdram, gpr voice, gpr request) {
    const gpr source = source_of(rdram, request);
    MEM_H(volume, voice) = MEM_HU(sound_volume, source);
    MEM_H(instrument, voice) = MEM_H(sound_instrument, source);
    set_pitch(rdram, voice, MEM_W(sound_pitch, source));
}
bool race_stands_still(uint8_t* rdram) { return MEM_W(0, replay_held) != 0 || MEM_W(0, held) != 0; }

// Starts a sound at a point if the voice can be taken: always from a less
// important sound, from an equal one only when that one loops.
void take_for_point(uint8_t* rdram, recomp_context* ctx, int more_flags) {
    const gpr voice = checked_voice(ctx->r4), point = ctx->r7;
    const int number = int16_t(ctx->r5), loudness = uint16_t(ctx->r6);
    const int wanted_flags = int16_t(MEM_W(0x10, ctx->r29)), wanted = int16_t(MEM_W(0x14, ctx->r29));
    const Frame frame(rdram, ctx, 0x18);
    const int now = MEM_HU(flags, voice), current = MEM_BU(priority, voice);
    if ((now & once) || !(wanted < current || (wanted == current && (now & loops)))) return;
    MEM_B(priority, voice) = wanted;
    MEM_H(flags, voice) = wanted_flags | starts | more_flags;
    MEM_H(volume, voice) = loudness;
    MEM_H(instrument, voice) = number;
    frame.call(course_voice_place, voice, point);
    set_pitch(rdram, voice, recorded_pitch);
}
// Adds a request of this frame's scene. The caller has seen that there is room.
void publish(uint8_t* rdram, gpr source, int kind) {
    const gpr request = ADD32(MEM_W(0, request_list), MEM_BU(0, request_count) * request_bytes);
    wdc_require_guest_range(request, request_bytes, 4);
    MEM_H(request_kind, request) = kind;
    MEM_W(request_source, request) = source;
    MEM_W(request_scene, request) = MEM_W(0, active_scene);
    MEM_B(0, request_count) = MEM_BU(0, request_count) + 1;
}
}

// course_voice_setup_free(voice, channel): sets a voice up as free on a mixer channel.
// It first silences the channel it had, unless that is one of the music's.
extern "C" void course_voice_setup_free(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4);
    const int next_channel = uint8_t(ctx->r5);
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, music_plays) == 0 || MEM_BU(channel, voice) >= first_effects_channel) {
        frame.call(sound_channel_set_pitch, MEM_BU(channel, voice), 0);
        frame.call(sound_channel_set_volumes, MEM_BU(channel, voice), 0, 0);
    }
    MEM_B(priority, voice) = Free;
    MEM_B(channel, voice) = next_channel;
}

// course_voice_move(voice, point): where it is now.
extern "C" void course_voice_move(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = ctx->r4, point = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(vec3_copy, ADD32(voice, at), point);
}

// course_voice_place(voice, point): puts it there, at rest.
extern "C" void course_voice_place(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = ctx->r4, point = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    for (int position : {at, was_at}) frame.call(vec3_copy, ADD32(voice, position), point);
}

// course_voice_set_last_position(voice, point): where it was a frame ago.
extern "C" void course_voice_set_last_position(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = ctx->r4, point = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(vec3_copy, ADD32(voice, was_at), point);
}

// course_voice_take_for_point(voice, instrument, volume, point, flags, priority): starts a
// sound at a point if the voice can be taken. Nothing calls it.
extern "C" void course_voice_take_for_point(uint8_t* rdram, recomp_context* ctx) { take_for_point(rdram, ctx, 0); }

// course_sound_play(voice, request): plays a sound of the course, at half the
// recorded pitch. One with an interval plays once.
extern "C" void course_sound_play(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4), request = ctx->r5;
    wdc_require_guest_range(request, request_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    const auto source = [&] {
        const gpr sound = MEM_W(request_source, request);
        wdc_require_guest_range(sound, course_bytes, 4);
        return sound;
    };
    MEM_B(priority, voice) = Course;
    MEM_H(volume, voice) = MEM_HU(course_volume, source());
    MEM_H(instrument, voice) = MEM_BU(course_instrument, source());
    frame.call(course_voice_place, voice, ADD32(source(), course_position));
    set_pitch(rdram, voice, recorded_pitch / 2);
    const int constant_pitch = MEM_BU(course_flags, source()) & course_no_doppler ? no_doppler : 0;
    MEM_H(flags, voice) = starts | constant_pitch | (MEM_HU(course_interval, source()) != 0 ? once : loops);
}

// car_sound_play_viewer(voice, request): plays a sound of the car the scene follows:
// at the viewer when that is in the car, else at the car. The flags are set.
extern "C" void car_sound_play_viewer(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4), request = ctx->r5;
    wdc_require_guest_range(request, request_bytes, 4);
    const Frame frame(rdram, ctx, 0x20);
    MEM_B(priority, voice) = OwnCar;
    const gpr scene = scene_of(rdram, voice), car = MEM_W(sound_car, source_of(rdram, request));
    if (int32_t(car) == int32_t(MEM_W(scene_car, scene)) && inside_car(rdram, scene)) {
        frame.call(vec3_copy, ADD32(voice, at), ADD32(MEM_W(scene_viewer, scene), viewer_at));
        frame.call(vec3_copy, ADD32(voice, was_at), ADD32(MEM_W(scene_viewer, scene_of(rdram, voice)), viewer_at));
    } else {
        frame.call(vec3_copy, ADD32(voice, at), ADD32(car, car_at));
        frame.call(vec3_copy, ADD32(voice, was_at), ADD32(MEM_W(sound_car, source_of(rdram, request)), car_was_at));
    }
    take_car_sound(rdram, voice, request);
}

// car_sound_play_tires_road_echo(voice, request): plays tyres, road or echo of the car, at the viewer.
extern "C" void car_sound_play_tires_road_echo(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4), request = ctx->r5;
    wdc_require_guest_range(request, request_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(priority, voice) = Rolling;
    for (int position : {at, was_at})
        frame.call(vec3_copy, ADD32(voice, position), ADD32(MEM_W(scene_viewer, scene_of(rdram, voice)), viewer_at));
    take_car_sound(rdram, voice, request);
    MEM_H(flags, voice) = starts | loops;
}

// car_sound_play_other(voice, request): plays a sound of another car, which moves
// with it. The flags are set.
extern "C" void car_sound_play_other(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4), request = ctx->r5;
    wdc_require_guest_range(request, request_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_B(priority, voice) = OtherCar;
    frame.call(vec3_copy, ADD32(voice, at), ADD32(MEM_W(sound_car, source_of(rdram, request)), car_at));
    frame.call(vec3_copy, ADD32(voice, was_at), ADD32(MEM_W(sound_car, source_of(rdram, request)), car_was_at));
    take_car_sound(rdram, voice, request);
}

// course_sound_play_once(voice, request): plays a one-shot, the same everywhere.
extern "C" void course_sound_play_once(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4), request = ctx->r5;
    wdc_require_guest_range(request, request_bytes, 4);
    MEM_B(priority, voice) = OneShot;
    take_car_sound(rdram, voice, request);
    MEM_H(flags, voice) = starts | flat | once;
    store_float(rdram, voice, distance, 0.0f);
}

// course_voice_assign_request(voice, request): makes a voice play what is requested.
extern "C" void course_voice_assign_request(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4), request = ctx->r5;
    wdc_require_guest_range(request, request_bytes, 4);
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(voice_scene, voice) = MEM_W(request_scene, request);
    MEM_W(voice_source, voice) = MEM_W(request_source, request);
    const auto play = [&](recomp_func_t* start, int how) {
        MEM_H(flags, voice) = starts | how;
        frame.call(start, voice, request);
    };
    switch (MEM_HU(request_kind, request)) {
    case FixedSound: frame.call(course_sound_play, voice, request); break;
    case OtherCarSound: play(car_sound_play_other, loops); break;
    case OwnCarSound: play(car_sound_play_viewer, loops); break;
    case OtherCarSoundOnce: play(car_sound_play_other, once); break;
    case OwnCarSoundOnce: play(car_sound_play_viewer, once); break;
    case OneShotSound: frame.call(course_sound_play_once, voice, request); break;
    case RollingSound: frame.call(car_sound_play_tires_road_echo, voice, request); break;
    }
}

// course_voice_take_for_loop(voice, instrument, volume, point, flags, priority): the same
// as course_voice_take_for_point for a sound that loops. Nothing calls it.
extern "C" void course_voice_take_for_loop(uint8_t* rdram, recomp_context* ctx) { take_for_point(rdram, ctx, loops); }

// course_voice_silence_and_free(voice): silences and frees it.
extern "C" void course_voice_silence_and_free(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4);
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sound_channel_set_volumes, MEM_BU(channel, voice), 0, 0);
    frame.call(sound_channel_set_pitch, MEM_BU(channel, voice), 0);
    frame.call(course_voice_free, voice);
}

// course_voice_free(voice): frees it.
extern "C" void course_voice_free(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4);
    MEM_W(pitch, voice) = 0;
    for (int field : {volume, left, right, flags}) MEM_H(field, voice) = 0;
    MEM_B(priority, voice) = Free;
}

// course_voice_set_pitch(voice, pitch): changes its pitch at once. Nothing calls it.
extern "C" void course_voice_set_pitch(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4);
    const uint32_t value = ctx->r5;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sound_channel_set_pitch, MEM_BU(channel, voice), value >> 1);
    MEM_W(pitch, voice) = value;
}

// course_voice_update(voice): once a frame, starts a new sound, frees a voice that
// is done, and sends the volumes and pitch heard to the mixer. A race that
// stands still keeps the voices as they are, silenced on its first frame.
extern "C" void course_voice_update(uint8_t* rdram, recomp_context* ctx) {
    const gpr voice = checked_voice(ctx->r4);
    const Frame frame(rdram, ctx, 0x20);
    if (race_stands_still(rdram)) {
        if (MEM_BU(0, silencing) != 0) frame.call(course_voice_silence_and_free, voice);
        return;
    }
    if (MEM_BU(priority, voice) == Free) return;
    const int now = MEM_HU(flags, voice);
    if (now & starts) {
        frame.call(sound_channel_start_sample, MEM_BU(channel, voice), MEM_HU(instrument, voice), now & loops);
        MEM_H(flags, voice) = MEM_HU(flags, voice) & ~starts;
    } else if ((!(now & loops) && int32_t(frame.call(sound_channel_is_idle, MEM_BU(channel, voice))) != 0) || MEM_W(pitch, voice) == 0) {
        frame.call(course_voice_silence_and_free, voice);
        return;
    }
    frame.call(course_voice_volume_by_distance, voice);
    frame.call(course_voice_doppler_pitch, voice);
    frame.call(sound_channel_set_pitch, MEM_BU(channel, voice), uint32_t(MEM_W(heard_pitch, voice)) >> 1);
    frame.call(sound_channel_set_volumes, MEM_BU(channel, voice), MEM_HU(left, voice), MEM_HU(right, voice));
}

// course_voice_volume_by_distance(voice): how loud it is on each side. It fades with the
// square of the distance, to nothing at 100 m, or 140 m for a course sound, and
// is freed beyond that. Inside a car everything but the car itself is a quarter
// quieter. A side gets from nothing to twice the volume, at most 0x4000.
extern "C" void course_voice_volume_by_distance(uint8_t* rdram, recomp_context* ctx) {
    constexpr float course_range = 140.0f * 140.0f, car_range = 100.0f * 100.0f;
    const gpr voice = checked_voice(ctx->r4);
    const Frame frame(rdram, ctx, 0x48);
    if (MEM_HU(flags, voice) & flat) {
        const int loudness = MEM_HU(volume, voice);
        MEM_H(right, voice) = loudness;
        MEM_H(left, voice) = loudness;
        return;
    }
    float loudness = float(MEM_HU(volume, voice));
    const int kind = MEM_BU(priority, voice);
    const float range = kind == Course ? course_range : car_range;
    const auto viewer = [&] { return gpr(MEM_W(scene_viewer, scene_of(rdram, voice))); };
    if (kind != OwnCar && inside_car(rdram, scene_of(rdram, voice))) loudness *= 0.75f;

    const gpr towards = frame.local(0x3C);
    frame.call(vec3_subtract, towards, ADD32(voice, at), ADD32(viewer(), viewer_at));
    const float squared = frame.call_float(vec3_length_squared, towards);
    store_float(rdram, voice, distance, squared);
    if (range < squared) {
        MEM_H(right, voice) = 0;
        MEM_H(left, voice) = 0;
        frame.call(course_voice_silence_and_free, voice);
        return;
    }
    loudness *= (range - squared) / range;
    frame.call(vec3_normalize_in_place, towards);
    const float to_left = frame.call_float(vec3_dot, ADD32(viewer(), viewer_left), towards);
    const auto rounded = [](float value) { return uint16_t(wdc::guest::to_unsigned(value)); };
    if (MEM_BU(0, stereo) == 0) {
        MEM_H(right, voice) = rounded(loudness);
        MEM_H(left, voice) = rounded(loudness);
        return;
    }
    MEM_H(right, voice) = rounded(loudness - loudness * to_left);
    MEM_H(left, voice) = rounded(loudness + loudness * to_left);
    for (int side : {left, right})
        if (MEM_HU(side, voice) > loudest) MEM_H(side, voice) = loudest;
}

// course_voice_doppler_pitch(voice): the pitch heard, with the Doppler shift of the
// source and the viewer along the line between them. After a cut the last one
// stays. Between 3/16 and three times the recorded pitch.
extern "C" void course_voice_doppler_pitch(uint8_t* rdram, recomp_context* ctx) {
    constexpr float sound_slowness = 1.0f / 343.0f; // seconds a metre
    constexpr uint32_t lowest = 0x6000, highest = 0x60000;
    const gpr voice = checked_voice(ctx->r4);
    const Frame frame(rdram, ctx, 0x60);
    const auto viewer = [&] {
        const gpr matrix = MEM_W(scene_viewer, scene_of(rdram, voice));
        wdc_require_guest_range(matrix, viewer_jumped + 4, 4);
        return matrix;
    };
    if (MEM_W(viewer_jumped, viewer()) == 0) {
        const uint32_t own = MEM_W(pitch, voice);
        if (own == 0 || (MEM_HU(flags, voice) & (flat | no_doppler))) {
            MEM_W(heard_pitch, voice) = own;
            return;
        }
        const gpr towards = frame.local(0x54), viewer_moved = frame.local(0x38), moved = frame.local(0x44);
        frame.call(vec3_subtract, towards, ADD32(voice, at), ADD32(viewer(), viewer_at));
        const gpr matrix = viewer();
        frame.call(vec3_subtract, viewer_moved, ADD32(matrix, viewer_at), ADD32(matrix, viewer_was_at));
        frame.call(vec3_subtract, moved, ADD32(voice, at), ADD32(voice, was_at));
        const float length = frame.call_float(wdc_length3, towards);
        if (length != 0.0f) frame.call(vec3_divide_in_place, towards, length);
        const float source_speed = -frame.call_float(vec3_dot, moved, towards) / load_float(rdram, sample_seconds);
        const float viewer_speed = frame.call_float(vec3_dot, viewer_moved, towards) / load_float(rdram, sample_seconds);
        float shift = 1.0f;
        if (viewer_speed != 0.0f || source_speed != 0.0f) {
            shift = (viewer_speed * sound_slowness + 1.0f) / (1.0f - source_speed * sound_slowness);
            if (shift > 3.0f) shift = 3.0f;
            else if (shift < 0.1875f) shift = 0.1875f;
            MEM_W(heard_pitch, voice) = wdc::guest::to_unsigned(float(uint32_t(MEM_W(pitch, voice))) * shift);
        } else {
            MEM_W(heard_pitch, voice) = MEM_W(pitch, voice);
        }
    }
    const uint32_t heard = MEM_W(heard_pitch, voice);
    if (heard < lowest) MEM_W(heard_pitch, voice) = lowest;
    else if (heard > highest) MEM_W(heard_pitch, voice) = highest;
}

// race_sounds_reset(): resets the race's sounds and starts them. Voices 0 to 3
// have mixer channels 6 to 9, voices 4 to 7 have 0 to 3, which the music uses
// when it plays.
extern "C" void race_sounds_reset(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    MEM_W(0, music_volume) = uint32_t(MEM_W(0, volume_settings)) * 7;
    MEM_W(0, effects_volume) = uint32_t(MEM_W(4, volume_settings)) * 7;
    for (int i = 0; i < wait_count; ++i) {
        const gpr wait = address(waits + i * wait_bytes);
        MEM_W(0, wait) = 0;
        MEM_H(4, wait) = 0;
    }
    for (int i = 0; i < voice_count; ++i)
        frame.call(course_voice_setup_free, address(voices + i * voice_bytes), i < 4 ? first_effects_channel + i : i - 4);
    for (int i = 0; i < cars; ++i) {
        const gpr car = wdc::car::object(i);
        MEM_H(engine_sound, car) = -1;
        MEM_H(event_sound, car) = -1;
        store_float(rdram, car, engine_heard, -1.0f);
        MEM_H(heard_gear, car) = 1;
        MEM_H(heard_crash, car) = 0;
        MEM_H(tyre_sound, car) = -1;
        MEM_H(tyre_volume, car) = 0;
    }
    for (int i = 0; i < car_sound_count; ++i) {
        const gpr sound = address(car_sounds + i * car_sound_bytes);
        MEM_H(sound_instrument, sound) = -1;
        MEM_W(sound_car, sound) = 0;
    }
    for (gpr state : {silenced, silencing, write_bank, read_bank, previous_count, request_count}) MEM_B(0, state) = 0;
    MEM_H(0, pending_sound) = -1;
    frame.call(sound_enable_positional);
}

// course_voices_update_all(): updates every voice, once a frame. When the race stops
// moving, one frame silences them all and later ones do nothing.
extern "C" void course_voices_update_all(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    if (MEM_H(0, sounds_on) == 0) return;
    if (!race_stands_still(rdram)) {
        MEM_B(0, silenced) = 0;
        MEM_B(0, silencing) = 0;
    } else if (MEM_BU(0, silencing) != 0) {
        MEM_B(0, silencing) = 0;
        MEM_B(0, silenced) = 1;
    } else if (MEM_BU(0, silenced) == 0) {
        MEM_B(0, silencing) = 1;
    }
    for (int i = 0; i < MEM_BU(0, voices_used); ++i) frame.call(course_voice_update, address(voices + i * voice_bytes));
}

// car_sound_request(car sound, instrument, volume, pitch, car, once): fills in
// a car's sound and requests it. The caller has seen that there is room.
extern "C" void car_sound_request(uint8_t* rdram, recomp_context* ctx) {
    const int index = int16_t(ctx->r4);
    wdc_require_guest_index(index, car_sound_count);
    const gpr sound = address(car_sounds + index * car_sound_bytes);
    const int32_t car = MEM_W(0x10, ctx->r29);
    const bool plays_once = int16_t(MEM_W(0x14, ctx->r29)) != 0;
    MEM_H(sound_instrument, sound) = ctx->r5;
    MEM_H(sound_volume, sound) = ctx->r6;
    MEM_W(sound_pitch, sound) = ctx->r7;
    MEM_W(sound_car, sound) = car;
    const gpr scene = MEM_W(0, active_scene);
    wdc_require_guest_range(scene, scene_car + 4, 4);
    const int kind = car == int32_t(MEM_W(scene_car, scene)) ? OwnCarSound : OtherCarSound;
    publish(rdram, sound, kind + (plays_once ? once_kinds : 0));
}

// course_sound_is_due(course sound): whether it is to be requested in this frame:
// always when it has no interval, else once every so many frames of being near.
// At most 16 such sounds are counted; any more stay silent.
extern "C" void course_sound_is_due(uint8_t* rdram, recomp_context* ctx) {
    const gpr sound = ctx->r4;
    wdc_require_guest_range(sound, course_bytes, 4);
    ctx->r2 = 1;
    if (MEM_HU(course_interval, sound) == 0) return;
    ctx->r2 = 0;
    for (int i = 0; i < wait_count; ++i) {
        const gpr wait = address(waits + i * wait_bytes);
        const int32_t waiting = MEM_W(0, wait);
        if (waiting == int32_t(sound)) {
            MEM_H(4, wait) = MEM_HU(4, wait) + 1;
            if (MEM_HU(4, wait) < MEM_HU(course_interval, sound)) return;
            MEM_H(4, wait) = 0;
            ctx->r2 = 1;
            return;
        }
        if (waiting == 0) {
            MEM_W(0, wait) = sound;
            return;
        }
    }
}

// course_sound_request(course sound): requests it if there is room and it is due.
// Only in a picture that counts, so the time between two plays stays the same.
extern "C" void course_sound_request(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) return;
    const gpr sound = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_BU(0, request_count) >= request_limit || int32_t(frame.call(course_sound_is_due, sound)) == 0) return;
    publish(rdram, sound, FixedSound);
}
