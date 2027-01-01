#include "game_audio_hooks.h"
#include "game_sound_requests.h"
#include "guest_memory.h"
#include "guest_entries.h"
#include "guest_globals.h"

extern "C" {
void frame_callback_is_set(uint8_t*, recomp_context*); // callback: whether it is the frame callback now
void course_voice_move(uint8_t*, recomp_context*); // voice, position: move
void course_voice_set_last_position(uint8_t*, recomp_context*); // voice, position: where it was a frame ago
void course_voice_silence_and_free(uint8_t*, recomp_context*); // voice: silence and free it
void course_voice_free(uint8_t*, recomp_context*); // voice: free it
void sound_requests_favor_heard(uint8_t*, recomp_context*); // request: factor on its distance, f0
void sound_request_set_distance(uint8_t*, recomp_context*); // request: gives it a distance or drops it
void sound_take_music_channels(uint8_t*, recomp_context*); // (): voices without music
void sound_return_music_channels(uint8_t*, recomp_context*); // (): voices beside music
void sound_channel_set_pitch(uint8_t*, recomp_context*); // channel, pitch: 0 stops it
void sound_channel_set_volumes(uint8_t*, recomp_context*); // channel, left, right volume
void music_load_and_start_song(uint8_t*, recomp_context*); // song, or -1 for the current one: start
void rumble_request_pak_search(uint8_t*, recomp_context*); // (): look for rumble packs again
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
using layout::Camera, layout::Car, layout::Scene;

constexpr gpr race_callback = address(entry::race_run_frame);

constexpr float out_of_earshot = 100.0f; // world units, for a sound of the scene's car
constexpr int channels = 10;
constexpr int current_song = -1;

float distance_to_camera(uint8_t* rdram, const Frame& frame, gpr position, gpr scene) {
    return frame.call_float(wdc_distance3, position, ADD32(MEM_W(Scene::active_camera, scene), Camera::position));
}
}

// sound_requests_favor_heard(request): a factor on its distance, in f0. A source that
// was heard in the last frame counts as nearer, 2% for each place in that
// frame's order; presumably so that similar sounds do not take turns.
extern "C" void sound_requests_favor_heard(uint8_t* rdram, recomp_context* ctx) {
    ctx->f0.fl = 1.0f;
    if (globals::sound_write_bank(rdram) == globals::sound_read_bank(rdram)) return; // the first frame
    const gpr request = ctx->r4;
    float nearer = 0.0f;
    for (gpr heard = globals::sound_previous_requests(rdram); heard != 0; heard = MEM_W(Request::next, heard)) {
        nearer += 0.02f;
        if (int32_t(MEM_W(Request::source, request)) != int32_t(MEM_W(Request::source, heard))) continue;
        ctx->f0.fl = 1.0f - nearer;
        return;
    }
}

// sound_request_set_distance(request): sets the distance the list is ordered by. The
// scene's own car comes first, then a one-shot, and extra sounds last. That car
// is heard only while the camera is near it.
extern "C" void sound_request_set_distance(uint8_t* rdram, recomp_context* ctx) {
    const gpr request = ctx->r4;
    wdc_require_guest_range(request, Request::bytes, 4);
    const Frame frame(rdram, ctx, 0x28);
    const float factor = frame.call_float(sound_requests_favor_heard, request);
    gpr source = MEM_W(Request::source, request), scene = MEM_W(Request::scene, request);
    const auto set = [&](float distance) { store_float(rdram, request, Request::distance, distance); };
    const auto car_distance = [&] {
        return distance_to_camera(rdram, frame, ADD32(MEM_W(CarSource::car, source), Car::position), scene);
    };
    switch (MEM_HU(Request::kind, request)) {
    case ExtraSound:
        MEM_W(CarSource::car, source) = MEM_W(Scene::car, scene);
        source = MEM_W(Request::source, request); // read again, as in the ROM
        scene = MEM_W(Request::scene, request);
        set(32000.0f);
        if (car_distance() > out_of_earshot) MEM_H(Request::kind, request) = TooFar;
        return;
    case OwnCarSound:
    case OwnCarEvent:
        set(-100.0f);
        if (car_distance() > out_of_earshot) MEM_H(Request::kind, request) = TooFar;
        return;
    case OneShot:
        set(0.0f);
        return;
    case CourseSound:
        set(distance_to_camera(rdram, frame, ADD32(source, CourseSource::position), scene) * factor);
        return;
    default:
        set(car_distance() * factor);
        return;
    }
}

// sound_requests_sort(): links the requests by distance, nearest first. Equal
// ones stay in the order they were made.
extern "C" void sound_requests_sort(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x38);
    globals::sound_active_requests(rdram) = 0;
    for (int i = 0; i < int(globals::sound_source_count(rdram)); ++i) {
        const gpr request = ADD32(globals::sound_filling_requests(rdram), i * Request::bytes);
        frame.call(sound_request_set_distance, request);
        if (MEM_H(Request::kind, request) == TooFar) continue;
        const float distance = load_float(rdram, request, Request::distance);
        gpr before = 0, after = globals::sound_active_requests(rdram);
        while (after != 0 && !(distance < load_float(rdram, after, Request::distance))) {
            before = after;
            after = MEM_W(Request::next, after);
        }
        MEM_W(Request::next, request) = int32_t(after);
        if (before == 0) globals::sound_active_requests(rdram) = int32_t(request);
        else MEM_W(Request::next, before) = int32_t(request);
    }
}

// course_voices_silence(): silences the voices, but lets sounds that play once end.
extern "C" void course_voices_silence(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    for (int i = 0; i < int(globals::sound_voice_count(rdram)); ++i)
        if (!(MEM_HU(Voice::flags, voice(i)) & plays_once)) frame.call(course_voice_silence_and_free, voice(i));
}

// course_voices_retire_unclaimed(): the same for the voices no request claimed this frame.
extern "C" void course_voices_retire_unclaimed(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    for (int i = 0; i < int(globals::sound_voice_count(rdram)); ++i) {
        const uint32_t flags = MEM_HU(Voice::flags, voice(i));
        if (flags & claimed) MEM_H(Voice::flags, voice(i)) = flags & ~claimed;
        else if (MEM_BU(Voice::priority, voice(i)) != free_voice && !(flags & plays_once)) frame.call(course_voice_silence_and_free, voice(i));
    }
}

// course_voice_move_with_request(request, voice index): moves a voice to its car and takes
// over volume and pitch. In a driver's view its own car sounds from the camera.
extern "C" void course_voice_move_with_request(uint8_t* rdram, recomp_context* ctx) {
    const gpr request = ctx->r4, playing = voice(ctx->r5);
    wdc_require_guest_range(request, Request::bytes, 4);
    wdc_require_guest_index(int32_t(ctx->r5), max_voices);
    const Frame frame(rdram, ctx, 0x20);
    const auto source = [&] { return gpr(MEM_W(Request::source, request)); };
    const auto car = [&] { return gpr(MEM_W(CarSource::car, source())); };
    const gpr scene = MEM_W(Request::scene, request);
    if (int32_t(car()) == int32_t(MEM_W(Scene::car, scene)) && drivers_view(rdram, scene)) {
        frame.call(course_voice_move, playing, ADD32(MEM_W(Scene::active_camera, scene), Camera::position));
        frame.call(course_voice_set_last_position, playing, ADD32(MEM_W(Scene::active_camera, MEM_W(Request::scene, request)), Camera::old_position));
    } else {
        frame.call(course_voice_move, playing, ADD32(car(), Car::position));
        frame.call(course_voice_set_last_position, playing, ADD32(car(), Car::old_position));
    }
    MEM_H(Voice::volume, playing) = MEM_HU(CarSource::volume, source());
    MEM_H(Voice::flags, playing) = MEM_HU(Voice::flags, playing) | claimed;
    MEM_W(Voice::pitch, playing) = MEM_W(CarSource::pitch, source());
}

// sound_request_choose_voice(request, s16* playing, s16* free, s16* steal): the voice
// that already plays the request, or else -1 with the last free voice and the
// least important one it may take, each -1 for none. A sound that plays once is
// never taken. When `playing` is found the other two are not written.
extern "C" void sound_request_choose_voice(uint8_t* rdram, recomp_context* ctx) {
    const gpr request = ctx->r4;
    wdc_require_guest_range(request, Request::bytes, 4);
    const int kind = MEM_H(Request::kind, request);
    int priority = 3;
    switch (kind) {
    case OneShot: priority = 1; break;
    case OwnCarSound:
    case OwnCarEvent: priority = 2; break;
    case CourseSound: priority = 4; break;
    case ExtraSound: priority = 5; break;
    }
    const auto priority_of = [&](int index) { return int(MEM_BU(Voice::priority, voice(index))); };
    int unused = -1, steal = -1;
    for (int i = 0; i < int(globals::sound_voice_count(rdram)); ++i) {
        if (priority_of(i) == free_voice) {
            unused = i;
            continue;
        }
        if (MEM_HU(Voice::flags, voice(i)) & plays_once) continue;
        // The ROM means to break ties by distance, but compares the request's with itself.
        if (priority < priority_of(i) && (steal == -1 || priority_of(steal) < priority_of(i))) steal = i;
        const gpr source = MEM_W(Request::source, request);
        if (kind == OneShot || int32_t(source) != int32_t(MEM_W(Voice::source, voice(i))) ||
            int32_t(MEM_W(Request::scene, request)) != int32_t(MEM_W(Voice::scene, voice(i)))) continue;
        if (kind == ExtraSound || kind == CourseSound || MEM_H(CarSource::sound, source) == int(MEM_HU(Voice::sound, voice(i)))) {
            AT_H(ctx->r5) = i;
            return;
        }
        if (steal == -1) steal = i; // the source changed its sound
    }
    AT_H(ctx->r5) = -1;
    AT_H(ctx->r6) = unused;
    AT_H(ctx->r7) = steal;
}

// sound_stop_all(): stops all sound and music, and has the rumble packs
// looked for again. Called before a screen changes.
extern "C" void sound_stop_all(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    wdc::audio::hooks::call(wdc::audio::hooks::stopped, rdram);
    globals::positional_sounds_on(rdram) = 0;
    globals::music_enabled(rdram) = 0;
    for (int i = 0; i < int(globals::sound_voice_count(rdram)); ++i) frame.call(course_voice_silence_and_free, voice(i));
    for (int channel = 0; channel < channels; ++channel) {
        frame.call(sound_channel_set_volumes, channel, 0, 0);
        frame.call(sound_channel_set_pitch, channel, 0);
    }
    frame.call(rumble_request_pak_search);
}

// sound_enable_positional(): turns positional sound on, with or without music.
extern "C" void sound_enable_positional(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    globals::positional_sounds_on(rdram) = 1;
    frame.call(globals::music_volume(rdram) != 0 ? sound_return_music_channels : sound_take_music_channels);
}

// sound_take_music_channels(): music off, and its channels go to four more voices.
extern "C" void sound_take_music_channels(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    globals::sound_voice_count(rdram) = max_voices;
    for (int i = 0; i < max_voices; ++i) frame.call(course_voice_silence_and_free, voice(i));
    globals::music_enabled(rdram) = 0;
    for (int channel = 0; channel < channels; ++channel) frame.call(sound_channel_set_volumes, channel, 0, 0);
}

// sound_return_music_channels(): gives the lower channels back to the music and, in a
// race, starts its song again.
extern "C" void sound_return_music_channels(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    globals::sound_voice_count(rdram) = voices_beside_music;
    for (int i = voices_beside_music; i < max_voices; ++i) frame.call(course_voice_free, voice(i));
    if (frame.call(frame_callback_is_set, race_callback) == 0) return;
    frame.call(music_load_and_start_song, current_song);
    globals::music_enabled(rdram) = 1;
}

// sound_queue_one_shot(sound): plays it once from the next frame on, 0 to 255.
extern "C" void sound_queue_one_shot(uint8_t* rdram, recomp_context* ctx) {
    globals::pending_sound(rdram) = uint8_t(ctx->r4);
}
