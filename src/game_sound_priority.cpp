#include "game_sound_requests.h"
#include "guest_memory.h"

extern "C" {
void func_80001D4C(uint8_t*, recomp_context*); // callback: whether it is the frame callback now
void func_8001E744(uint8_t*, recomp_context*); // voice, position: move
void func_8001E7A8(uint8_t*, recomp_context*); // voice, position: where it was a frame ago
void func_8001ED94(uint8_t*, recomp_context*); // voice: silence and free it
void func_8001EDDC(uint8_t*, recomp_context*); // voice: free it
void func_80020D78(uint8_t*, recomp_context*); // request: factor on its distance, f0
void func_80020DF8(uint8_t*, recomp_context*); // request: gives it a distance or drops it
void func_800217CC(uint8_t*, recomp_context*); // (): voices without music
void func_80021850(uint8_t*, recomp_context*); // (): voices beside music
void func_80042A44(uint8_t*, recomp_context*); // channel, pitch: 0 stops it
void func_80042A8C(uint8_t*, recomp_context*); // channel, left, right volume
void func_80044130(uint8_t*, recomp_context*); // song, or -1 for the current one: start
void func_8004D99C(uint8_t*, recomp_context*); // (): look for rumble packs again
void wdc_distance3(uint8_t*, recomp_context*); // position, position: distance, f0
}

// The parts of the positional sound list in src/game_sound_list.cpp: order the
// requests, choose their voices and retire the others. Then the voice pool,
// which shares its ten channels with the music. Game thread.
namespace {
using namespace wdc::sound;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;

constexpr gpr write_bank = address(0x8007E844), read_bank = address(0x8007E848); // u8
constexpr gpr positional_enabled = address(0x8007E858);                          // s16
constexpr gpr pending_sound = address(0x8007E868);                               // s16, the next frame's one-shot
constexpr gpr music_enabled = address(0x800927A0), music_volume = address(0x800927A4); // s32; 0 to 64
constexpr gpr race_callback = address(0x8000C560);

constexpr float out_of_earshot = 100.0f; // world units, for a sound of the scene's car
constexpr int channels = 10;
constexpr int current_song = -1;

float distance_to_camera(uint8_t* rdram, const Frame& frame, gpr position, gpr scene) {
    return frame.call_float(wdc_distance3, position, ADD32(MEM_W(scene_camera, scene), camera_position));
}
}

// USA func_80020D78(request): a factor on its distance, in f0. A source that
// was heard in the last frame counts as nearer, 2% for each place in that
// frame's order; presumably so that similar sounds do not take turns.
extern "C" void func_80020D78(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = 1.0f;
    if (MEM_BU(0, write_bank) == MEM_BU(0, read_bank)) return; // the first frame
    const gpr request = ctx->r4;
    float nearer = 0.0f;
    for (gpr heard = MEM_W(0, previous_requests); heard != 0; heard = MEM_W(request_next, heard)) {
        nearer += 0.02f;
        if (int32_t(MEM_W(request_source, request)) != int32_t(MEM_W(request_source, heard))) continue;
        ctx->f0.fl = 1.0f - nearer;
        return;
    }
}

// USA func_80020DF8(request): sets the distance the list is ordered by. The
// scene's own car comes first, then a one-shot, and extra sounds last. That car
// is heard only while the camera is near it.
extern "C" void func_80020DF8(uint8_t* rdram, recomp_context* ctx) {
    const gpr request = ctx->r4;
    wdc_require_guest_range(request, request_bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const float factor = frame.call_float(func_80020D78, request);
    gpr source = MEM_W(request_source, request), scene = MEM_W(request_scene, request);
    const auto set = [&](float distance) { store_float(rdram, request, request_distance, distance); };
    const auto car_distance = [&] {
        return distance_to_camera(rdram, frame, ADD32(MEM_W(source_car, source), car_position), scene);
    };
    switch (MEM_HU(request_kind, request)) {
    case ExtraSound:
        MEM_W(source_car, source) = MEM_W(scene_car, scene);
        source = MEM_W(request_source, request); // read again, as in the ROM
        scene = MEM_W(request_scene, request);
        set(32000.0f);
        if (car_distance() > out_of_earshot) MEM_H(request_kind, request) = TooFar;
        return;
    case OwnCarSound:
    case OwnCarEvent:
        set(-100.0f);
        if (car_distance() > out_of_earshot) MEM_H(request_kind, request) = TooFar;
        return;
    case OneShot:
        set(0.0f);
        return;
    case CourseSound:
        set(distance_to_camera(rdram, frame, ADD32(source, 8), scene) * factor);
        return;
    default:
        set(car_distance() * factor);
        return;
    }
}

// USA func_80020F58(): links the requests by distance, nearest first. Equal
// ones stay in the order they were made.
extern "C" void func_80020F58(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    MEM_W(0, active_requests) = 0;
    for (int i = 0; i < int(MEM_BU(0, request_count)); ++i) {
        const gpr request = ADD32(MEM_W(0, requests), i * request_bytes);
        frame.call(func_80020DF8, request);
        if (MEM_H(request_kind, request) == TooFar) continue;
        const float distance = load_float(rdram, request, request_distance);
        gpr before = 0, after = MEM_W(0, active_requests);
        while (after != 0 && !(distance < load_float(rdram, after, request_distance))) {
            before = after;
            after = MEM_W(request_next, after);
        }
        MEM_W(request_next, request) = int32_t(after);
        if (before == 0) MEM_W(0, active_requests) = int32_t(request);
        else MEM_W(request_next, before) = int32_t(request);
    }
}

// USA func_800210A8(): silences the voices, but lets sounds that play once end.
extern "C" void func_800210A8(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < int(MEM_BU(0, voice_count)); ++i)
        if (!(MEM_HU(voice_flags, voice(i)) & plays_once)) frame.call(func_8001ED94, voice(i));
}

// USA func_80021114(): the same for the voices no request claimed this frame.
extern "C" void func_80021114(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int i = 0; i < int(MEM_BU(0, voice_count)); ++i) {
        const uint32_t flags = MEM_HU(voice_flags, voice(i));
        if (flags & claimed) MEM_H(voice_flags, voice(i)) = flags & ~claimed;
        else if (MEM_BU(voice_priority, voice(i)) != free_voice && !(flags & plays_once)) frame.call(func_8001ED94, voice(i));
    }
}

// USA func_800211B8(request, voice index): moves a voice to its car and takes
// over volume and pitch. In a driver's view its own car sounds from the camera.
extern "C" void func_800211B8(uint8_t* rdram, recomp_context* ctx) {
    const gpr request = ctx->r4, playing = voice(ctx->r5);
    wdc_require_guest_range(request, request_bytes, 4);
    wdc_require_guest_index(int32_t(ctx->r5), max_voices);
    const Frame frame(rdram, ctx, 0x20);
    const auto source = [&] { return gpr(MEM_W(request_source, request)); };
    const auto car = [&] { return gpr(MEM_W(source_car, source())); };
    const gpr scene = MEM_W(request_scene, request);
    if (int32_t(car()) == int32_t(MEM_W(scene_car, scene)) && drivers_view(rdram, scene)) {
        frame.call(func_8001E744, playing, ADD32(MEM_W(scene_camera, scene), camera_position));
        frame.call(func_8001E7A8, playing, ADD32(MEM_W(scene_camera, MEM_W(request_scene, request)), camera_old_position));
    } else {
        frame.call(func_8001E744, playing, ADD32(car(), car_position));
        frame.call(func_8001E7A8, playing, ADD32(car(), car_old_position));
    }
    MEM_H(voice_volume, playing) = MEM_HU(source_volume, source());
    MEM_H(voice_flags, playing) = MEM_HU(voice_flags, playing) | claimed;
    MEM_W(voice_pitch, playing) = MEM_W(source_pitch, source());
}

// USA func_800212A8(request, s16* playing, s16* free, s16* steal): the voice
// that already plays the request, or else -1 with the last free voice and the
// least important one it may take, each -1 for none. A sound that plays once is
// never taken. When `playing` is found the other two are not written.
extern "C" void func_800212A8(uint8_t* rdram, recomp_context* ctx) {
    const gpr request = ctx->r4;
    wdc_require_guest_range(request, request_bytes, 4);
    const int kind = MEM_H(request_kind, request);
    int priority = 3;
    switch (kind) {
    case OneShot: priority = 1; break;
    case OwnCarSound:
    case OwnCarEvent: priority = 2; break;
    case CourseSound: priority = 4; break;
    case ExtraSound: priority = 5; break;
    }
    const auto priority_of = [&](int index) { return int(MEM_BU(voice_priority, voice(index))); };
    int unused = -1, steal = -1;
    for (int i = 0; i < int(MEM_BU(0, voice_count)); ++i) {
        if (priority_of(i) == free_voice) {
            unused = i;
            continue;
        }
        if (MEM_HU(voice_flags, voice(i)) & plays_once) continue;
        // The ROM means to break ties by distance, but compares the request's with itself.
        if (priority < priority_of(i) && (steal == -1 || priority_of(steal) < priority_of(i))) steal = i;
        const gpr source = MEM_W(request_source, request);
        if (kind == OneShot || int32_t(source) != int32_t(MEM_W(voice_source, voice(i))) ||
            int32_t(MEM_W(request_scene, request)) != int32_t(MEM_W(voice_scene, voice(i)))) continue;
        if (kind == ExtraSound || kind == CourseSound || MEM_H(source_sound, source) == int(MEM_HU(voice_sound, voice(i)))) {
            MEM_H(0, ctx->r5) = i;
            return;
        }
        if (steal == -1) steal = i; // the source changed its sound
    }
    MEM_H(0, ctx->r5) = -1;
    MEM_H(0, ctx->r6) = unused;
    MEM_H(0, ctx->r7) = steal;
}

// USA func_800216D0(): stops all sound and music, and has the rumble packs
// looked for again. Called before a screen changes.
extern "C" void func_800216D0(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    MEM_H(0, positional_enabled) = 0;
    MEM_W(0, music_enabled) = 0;
    for (int i = 0; i < int(MEM_BU(0, voice_count)); ++i) frame.call(func_8001ED94, voice(i));
    for (int channel = 0; channel < channels; ++channel) {
        frame.call(func_80042A8C, channel, 0, 0);
        frame.call(func_80042A44, channel, 0);
    }
    frame.call(func_8004D99C);
}

// USA func_80021784(): turns positional sound on, with or without music.
extern "C" void func_80021784(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_H(0, positional_enabled) = 1;
    frame.call(MEM_W(0, music_volume) != 0 ? func_80021850 : func_800217CC);
}

// USA func_800217CC(): music off, and its channels go to four more voices.
extern "C" void func_800217CC(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    MEM_B(0, voice_count) = max_voices;
    for (int i = 0; i < max_voices; ++i) frame.call(func_8001ED94, voice(i));
    MEM_W(0, music_enabled) = 0;
    for (int channel = 0; channel < channels; ++channel) frame.call(func_80042A8C, channel, 0, 0);
}

// USA func_80021850(): gives the lower channels back to the music and, in a
// race, starts its song again.
extern "C" void func_80021850(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    MEM_B(0, voice_count) = voices_beside_music;
    for (int i = voices_beside_music; i < max_voices; ++i) frame.call(func_8001EDDC, voice(i));
    if (frame.call(func_80001D4C, race_callback) == 0) return;
    frame.call(func_80044130, current_song);
    MEM_W(0, music_enabled) = 1;
}

// USA func_800218CC(sound): plays it once from the next frame on, 0 to 255.
extern "C" void func_800218CC(uint8_t* rdram, recomp_context* ctx) {
    MEM_H(0, pending_sound) = uint8_t(ctx->r4);
}
