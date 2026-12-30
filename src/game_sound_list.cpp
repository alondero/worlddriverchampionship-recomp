#include "game_framerate.h"
#include "guest_call.h"
#include "guest_globals.h"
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
using wdc::guest::address;

constexpr uint32_t bank_bytes = 0x280;
constexpr int car_sound_count = 16, car_sound_bytes = 12;
constexpr int voice_bytes = 0x38;
constexpr uint16_t voice_claimed = 0x4000;

gpr voice(int32_t index) { return address(globals::sound_voices.address + uint32_t(index) * voice_bytes); }
}

// car_sound_release(car): releases the car's two looping sounds (s16 record
// indices at +0xA04/+0xA06) unless a record is in use, and resets +0xA08.
extern "C" void car_sound_release(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) return;
    const gpr car = ctx->r4;
    wdc_require_guest_range(ADD32(car, 0xA04), 8, 4);
    for (int slot : {0xA04, 0xA06}) {
        const int32_t index = MEM_H(slot, car);
        if (index == -1) continue;
        const gpr record = address(globals::sound_car_sources.address + uint32_t(index) * car_sound_bytes);
        wdc_require_guest_range(record, car_sound_bytes, 4);
        if (MEM_W(0, record) != 0) continue;
        MEM_H(4, record) = -1;
        MEM_H(slot, car) = -1;
    }
    wdc::guest::store_float(rdram, car, 0xA08, -1.0f);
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
    for (int i = 0; i < car_sound_count; ++i)
        MEM_W(0, address(globals::sound_car_sources.address + i * car_sound_bytes)) = 0;

    const int16_t pending = globals::pending_sound(rdram);
    if (pending == -1) return;
    const gpr scene = globals::active_scene(rdram);
    wdc_require_guest_range(ADD32(scene, 0x2E0), 4, 4);
    wdc_require_guest_range(list, 20, 4);
    MEM_W(0x0, globals::pending_sound_source) = MEM_W(0x2E0, scene);
    MEM_H(0x4, globals::pending_sound_source) = pending;
    MEM_H(0x6, globals::pending_sound_source) = 0x4000;
    MEM_W(0x8, globals::pending_sound_source) = 0x20000;
    MEM_W(0x0, list) = int32_t(globals::pending_sound_source);
    MEM_W(0x4, list) = int32_t(scene);
    MEM_H(0x8, list) = 5;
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
    if (request == 0) {
        frame.call(course_voices_silence);
        return;
    }
    const gpr playing = frame.local(0x42), available = frame.local(0x40), steal = frame.local(0x3E);
    const auto claim = [&](gpr index) { MEM_H(2, voice(MEM_H(0, index))) |= voice_claimed; };
    for (; request != 0; request = MEM_W(0x10, request)) {
        wdc_require_guest_range(request, 0x14, 4);
        frame.call(sound_request_choose_voice, request, playing, available, steal);
        const int32_t current = MEM_H(0, playing);
        if (current != -1) {
            const int16_t kind = MEM_H(8, request);
            const gpr source = MEM_W(0, request);
            if (kind == 0) {
                frame.call(course_voice_place, voice(current), ADD32(source, 8));
                claim(playing);
            } else if (kind == 6 && int32_t(MEM_H(4, source)) != int32_t(MEM_HU(4, voice(current)))) {
                frame.call(course_voice_assign_request, voice(current), request);
            } else {
                frame.call(course_voice_move_with_request, request, current);
            }
            continue;
        }
        const gpr choice = MEM_H(0, available) != -1 ? available : steal;
        if (MEM_H(0, choice) == -1) continue;
        frame.call(course_voice_assign_request, voice(MEM_H(0, choice)), request);
        claim(choice);
    }
    frame.call(course_voices_retire_unclaimed);
}
