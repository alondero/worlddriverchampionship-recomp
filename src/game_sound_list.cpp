#include "game_framerate.h"
#include "guest_call.h"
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

constexpr gpr request_count = address(0x8007E834);      // u8
constexpr gpr extra_sources = address(0x8007E838);   // u8
constexpr gpr write_bank = address(0x8007E844);         // u8, 0 or 1
constexpr gpr read_bank = address(0x8007E848);          // u8
constexpr gpr previous_count = address(0x8007E84C);     // u8
constexpr gpr positional_enabled = address(0x8007E858); // s16
constexpr gpr request_list = address(0x8007E85C);       // current bank
constexpr gpr active_head = address(0x8007E860);        // linked by request+0x10
constexpr gpr previous_head = address(0x8007E864);
constexpr gpr pending_sound = address(0x8007E868);      // s16, -1 for none
constexpr gpr pending_source = address(0x8007E86C);     // 12-byte source record
constexpr gpr list_state = address(0x8007E878);         // u16
constexpr gpr active_scene = address(0x8007E570);

constexpr uint32_t request_banks = 0x800B1BD0;          // 2 banks of 32 requests, 20 bytes
constexpr uint32_t bank_bytes = 0x280;
constexpr uint32_t car_sounds = 0x800B20D0;             // 16 records: u32 in use, s16 sound
constexpr int car_sound_count = 16, car_sound_bytes = 12;
constexpr uint32_t voices = 0x800B2280;
constexpr int voice_bytes = 0x38;
constexpr uint16_t voice_claimed = 0x4000;

gpr voice(int32_t index) { return address(voices + uint32_t(index) * voice_bytes); }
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
        const gpr record = address(car_sounds + uint32_t(index) * car_sound_bytes);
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
    MEM_B(0, previous_count) = MEM_BU(0, request_count);
    MEM_B(0, request_count) = 0;
    MEM_B(0, extra_sources) = 0;
    MEM_W(0, previous_head) = MEM_W(0, active_head);
    MEM_W(0, active_head) = 0;

    const uint32_t bank = MEM_BU(0, write_bank);
    const gpr list = address(request_banks + bank * bank_bytes);
    MEM_W(0, request_list) = int32_t(list);
    MEM_B(0, read_bank) = bank;
    MEM_B(0, write_bank) = bank ^ 1;
    MEM_H(0, list_state) = 0;
    for (int i = 0; i < car_sound_count; ++i)
        MEM_W(0, address(car_sounds + i * car_sound_bytes)) = 0;

    const int16_t pending = MEM_H(0, pending_sound);
    if (pending == -1) return;
    const gpr scene = MEM_W(0, active_scene);
    wdc_require_guest_range(ADD32(scene, 0x2E0), 4, 4);
    wdc_require_guest_range(list, 20, 4);
    MEM_W(0x0, pending_source) = MEM_W(0x2E0, scene);
    MEM_H(0x4, pending_source) = pending;
    MEM_H(0x6, pending_source) = 0x4000;
    MEM_W(0x8, pending_source) = 0x20000;
    MEM_W(0x0, list) = int32_t(pending_source);
    MEM_W(0x4, list) = int32_t(scene);
    MEM_H(0x8, list) = 5;
    MEM_H(0, pending_sound) = -1;
    MEM_B(0, request_count) = 1;
}

// sound_requests_assign_voices(): gives each active request a voice, preferring the one
// already playing it, then a free voice, then a stealable one.
extern "C" void sound_requests_assign_voices(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x48);
    gpr request = 0;
    if (MEM_BU(0, request_count) != 0 && MEM_H(0, positional_enabled) != 0) {
        frame.call(sound_requests_sort);
        request = MEM_W(0, active_head);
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
