#include "game_audio_hooks.h"
#include "game_framerate.h"
#include "game_sound_requests.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"
#include <initializer_list>

extern "C" {
void course_voice_place(uint8_t*, recomp_context*); // voice, sample: start
void course_voice_assign_request(uint8_t*, recomp_context*); // voice, request: retarget
void sound_requests_sort(uint8_t*, recomp_context*); // sort requests into the active list
void course_voices_silence(uint8_t*, recomp_context*); // silence every positional voice
void course_voices_retire_unclaimed(uint8_t*, recomp_context*); // retire voices without a request
void course_voice_move_with_request(uint8_t*, recomp_context*); // request, voice index: update
void sound_request_choose_voice(uint8_t*, recomp_context*); // request, s16* playing, s16* free, s16* steal
}

// Recovered positional-sound list. Drawing a race publishes sound requests;
// sound_requests_assign_voices then maps the list onto the voice pool. Volumes and pitches step
// by the picture, so only a picture that counts publishes and maps.
// Game thread; all globals are fixed USA addresses in runtime-owned RDRAM.
namespace {
using namespace wdc::sound;
using layout::Car, layout::Scene;

constexpr uint32_t bank_bytes = max_requests * Request::bytes;
}

// car_sound_release(car): releases the car's two looping sounds (indices of car
// sources) unless a source is in use, and forgets the engine speed that was heard.
extern "C" void car_sound_release(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) return;
    const gpr car = ctx->r4;
    wdc_require_guest_range(ADD32(car, Car::playing_sources), 8, 4);
    for (int slot : {engine_source, event_source}) {
        const int32_t index = MEM_H(slot, car);
        if (index == -1) continue;
        const gpr record = address(globals::sound_car_sources.address + uint32_t(index) * CarSource::bytes);
        wdc_require_guest_range(record, CarSource::bytes, 4);
        if (MEM_W(CarSource::car, record) != 0) continue;
        MEM_H(CarSource::sound, record) = -1;
        MEM_H(slot, car) = -1;
    }
    wdc::guest::store_float(rdram, car, Car::sound_revolutions, -1.0f);
}

// sound_requests_reset(): flips the request banks for a new frame, clears the
// per-car records and publishes the scene's pending one-shot as request zero.
extern "C" void sound_requests_reset(uint8_t* rdram, recomp_context*) {
    if (!wdc::framerate::counts_picture()) return;
    globals::sound_previous_count(rdram) = globals::sound_source_count(rdram);
    globals::sound_source_count(rdram) = 0;
    globals::sound_extra_count(rdram) = 0;
    globals::sound_previous_requests(rdram) = globals::sound_active_requests(rdram);
    globals::sound_active_requests(rdram) = 0;

    const uint32_t bank = globals::sound_write_bank(rdram);
    const gpr list = address(globals::sound_request_banks.address + bank * bank_bytes);
    globals::sound_filling_requests(rdram) = int32_t(list);
    globals::sound_read_bank(rdram) = bank;
    globals::sound_write_bank(rdram) = bank ^ 1;
    globals::scrape_count(rdram) = 0;
    for (int i = 0; i < max_car_sources; ++i)
        MEM_W(CarSource::car, address(globals::sound_car_sources.address + i * CarSource::bytes)) = 0;

    const int16_t pending = globals::pending_sound(rdram);
    if (pending == -1) return;
    const gpr scene = globals::active_scene(rdram);
    wdc_require_guest_range(ADD32(scene, Scene::car), 4, 4);
    wdc_require_guest_range(list, Request::bytes, 4);
    MEM_W(CarSource::car, globals::pending_sound_source) = MEM_W(Scene::car, scene);
    MEM_H(CarSource::sound, globals::pending_sound_source) = pending;
    MEM_H(CarSource::volume, globals::pending_sound_source) = 0x4000;
    MEM_W(CarSource::pitch, globals::pending_sound_source) = 0x20000;
    MEM_W(Request::source, list) = int32_t(globals::pending_sound_source);
    MEM_W(Request::scene, list) = int32_t(scene);
    MEM_H(Request::kind, list) = OneShot;
    globals::pending_sound(rdram) = -1;
    globals::sound_source_count(rdram) = 1;
}

// sound_requests_assign_voices(): gives each active request a voice, preferring the one
// already playing it, then a free voice, then a stealable one.
extern "C" void sound_requests_assign_voices(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x48);
    gpr request = 0;
    if (globals::sound_source_count(rdram) != 0 && globals::positional_sounds_on(rdram) != 0) {
        frame.call(sound_requests_sort);
        request = globals::sound_active_requests(rdram);
    }
    wdc::audio::hooks::call(wdc::audio::hooks::requests_ready, rdram);
    if (request == 0) {
        frame.call(course_voices_silence);
        return;
    }
    const gpr playing = frame.local(0x42), available = frame.local(0x40), steal = frame.local(0x3E);
    const auto claim = [&](gpr index) { MEM_H(Voice::flags, voice(AT_H(index))) |= claimed; };
    for (; request != 0; request = MEM_W(Request::next, request)) {
        wdc_require_guest_range(request, Request::bytes, 4);
        frame.call(sound_request_choose_voice, request, playing, available, steal);
        const int32_t current = AT_H(playing);
        if (current != -1) {
            const int16_t kind = MEM_H(Request::kind, request);
            const gpr source = MEM_W(Request::source, request);
            if (kind == CourseSound) {
                frame.call(course_voice_place, voice(current), ADD32(source, CourseSource::position));
                claim(playing);
            } else if (kind == ExtraSound && int32_t(MEM_H(CarSource::sound, source)) != int32_t(MEM_HU(Voice::sound, voice(current)))) {
                frame.call(course_voice_assign_request, voice(current), request);
            } else {
                frame.call(course_voice_move_with_request, request, current);
            }
            continue;
        }
        const gpr choice = AT_H(available) != -1 ? available : steal;
        if (AT_H(choice) == -1) continue;
        frame.call(course_voice_assign_request, voice(AT_H(choice)), request);
        claim(choice);
    }
    frame.call(course_voices_retire_unclaimed);
}
