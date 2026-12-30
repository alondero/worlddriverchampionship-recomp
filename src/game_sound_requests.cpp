#include "game_sound_requests.h"
#include "guest_memory.h"
#include "guest_globals.h"

#include <cmath>

extern "C" {
void car_sound_request(uint8_t*, recomp_context*); // source, sound, volume, pitch, car, once: fills a car source and requests it
void car_sound_first_free_source(uint8_t*, recomp_context*); // (): the first free car source, or -1
void car_sound_engine_speed(uint8_t*, recomp_context*); // car: engine speed for its sound
}

// What each car sounds like: src/game_car_sound.cpp calls these for every car
// near the camera, once per simulated frame. Game thread.
namespace {
using namespace wdc::sound;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;
using wdc::guest::to_unsigned;

// Car fields.
constexpr int car_model = 0x4;                  // u32; +0x7C is the s32 engine sound
constexpr int speed = 0x3A4;                    // float32 m/s
constexpr int playing_sources = 0xA04;          // s16[2]: the engine's source, then the event's; -1 none
constexpr int sound_revolutions = 0xA08;        // float32, rpm
constexpr int skid_level = 0xA0E;               // s16, 0 to 255
constexpr int echo_sound = 0xA10, echo_volume = 0xA12, echo_pitch = 0xA14; // s16, -1 none; u16; s32
constexpr int region = 0xB7C;                   // u32, the kind of track the car is on; u8 +0xB says which echo it has
constexpr int impact = 0xF10, scrape = 0xF14;   // float32: closing speed at a wall; contact with a car
constexpr int engine_revolutions = 0x1898;      // float32 radians/second
constexpr int car_bytes = 0x18A0;

enum Event : uint16_t { Engine, Skid, Impact, Scrape, GearUp, GearDown, FirstGear };

// Sounds of the effects bank.
constexpr int skid = 0x41, skid_0 = 0x42, skid_1 = 0x43, skid_4 = 0x44, gear_up = 0x50, gear_down = 0x51, first_gear = 0x52;
constexpr int echo_13 = 0x4D, echo_19 = 0x4E, echo_22 = 0x4F;
constexpr int surfaces = 6;
constexpr int rolling[surfaces] = {0x74, 0x75, 0x73, 0x76, 0x77, 0x78}; // by surface

constexpr int full_volume = 0x4000;
constexpr float loudest_contact = 20480.0f;
constexpr int own_pitch = 0x20000;

// A contact's sound and volume grow with its strength: the first row whose
// limit is above it, or else the loudest.
struct ContactRow {
    float limit, slope, base;
    int sound;
};
struct Contact {
    ContactRow rows[3];
    int loudest;
};
constexpr Contact impacts = {{{4.0f, 4096.0f, 4096.0f, 0x48}, {8.0f, 1536.0f, 8192.0f, 0x47}, {12.0f, 682.6667f, 12288.0f, 0x46}}, 0x45};
constexpr Contact scrapes = {{{0.3f, 54613.332f, 4096.0f, 0x4C}, {1.5f, 8192.0f, 8192.0f, 0x4B}, {4.0f, 2048.0f, 12288.0f, 0x4A}}, 0x49};

float magnitude(float value) { return value >= 0.0f ? value : -value; }

// Requests a sound of the scene's car beside its engine and event. The ROM
// checks the number of sources, but not that the request bank has room.
void request_extra(uint8_t* rdram, int sound, float volume, float pitch) {
    const gpr source = address(globals::sound_extra_sources.address + uint32_t(globals::sound_extra_count(rdram)) * source_bytes);
    MEM_H(source_sound, source) = sound;
    MEM_W(source_car, source) = 0;
    MEM_H(source_volume, source) = TRUNC_W_S(volume);
    MEM_W(source_pitch, source) = TRUNC_W_S(pitch);
    const gpr request = ADD32(globals::sound_filling_requests(rdram), globals::sound_source_count(rdram) * request_bytes);
    MEM_W(request_source, request) = int32_t(source);
    MEM_H(request_kind, request) = ExtraSound;
    MEM_W(request_scene, request) = globals::active_scene(rdram);
    globals::sound_source_count(rdram) = globals::sound_source_count(rdram) + 1;
    globals::sound_extra_count(rdram) = globals::sound_extra_count(rdram) + 1;
}
}

// car_sound_first_free_source(): the first free car source, or -1.
extern "C" void car_sound_first_free_source(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = -1;
    for (int i = 0; i < max_car_sources; ++i) {
        if (MEM_H(source_sound, address(globals::sound_car_sources.address + i * source_bytes)) != -1) continue;
        ctx->r2 = i;
        return;
    }
}

// car_sound_request_echo(car): a second engine sound on three kinds of track, likely
// the echo of a tunnel or walls. It grows and fades by at most 0xC00 of volume a
// frame, follows road speed, and plays at 0.69 to 0.94 times the sample's own
// rate with the engine's speed, or 0.75 to 1 seen from outside.
extern "C" void car_sound_request_echo(uint8_t* rdram, recomp_context* ctx) {
    if (globals::sound_extra_count(rdram) >= max_extra_sources) return;
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, car_bytes, 4);
    constexpr int step = 0xC00;
    int sound = -1;
    if (const gpr kind = MEM_W(region, car); kind != 0) {
        switch (MEM_BU(0xB, kind)) {
        case 2: break;
        case 13: sound = echo_13; break;
        case 19: sound = echo_19; break;
        case 22: sound = echo_22; break;
        default: return; // an echo still fading just stops
        }
    }
    const int level = MEM_HU(echo_volume, car);
    if (const float moving = load_float(rdram, car, speed); sound != -1 && 2.0f < moving) {
        float volume = (moving - 2.0f) * 245.0f;
        float pitch = (load_float(rdram, car, sound_revolutions) - 800.0f) * 2.6859f;
        if (drivers_view(rdram, globals::active_scene(rdram))) {
            pitch += 90112.0f;
            volume *= 0.9f;
        } else {
            pitch += 98304.0f;
        }
        const float now = float(level);
        if (std::fabs(now - volume) > float(step)) volume = float(now < volume ? level + step : level - step);
        MEM_H(echo_sound, car) = sound;
        MEM_H(echo_volume, car) = to_unsigned(volume);
        MEM_W(echo_pitch, car) = to_unsigned(pitch);
        request_extra(rdram, sound, volume, pitch);
        return;
    }
    const int fading = MEM_H(echo_sound, car);
    if (fading == -1) return;
    const float pitch = float(uint32_t(MEM_W(echo_pitch, car)));
    if (level > step) {
        MEM_H(echo_volume, car) = level - step;
    } else {
        MEM_H(echo_sound, car) = -1;
        MEM_H(echo_volume, car) = 0;
    }
    request_extra(rdram, fading, float(level), pitch);
}

// car_sound_request_tires(car): the tires rolling, by surface and road speed.
// Surface 3 sounds higher, and 3 and 5 louder.
extern "C" void car_sound_request_tires(uint8_t* rdram, recomp_context* ctx) {
    if (globals::sound_extra_count(rdram) >= max_extra_sources) return;
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, car_bytes, 4);
    const float moving = load_float(rdram, car, speed);
    if (moving < 2.0f) return;
    float volume = (moving - 2.0f) * 163.0f;
    if (volume > 8192.0f) volume = 8192.0f;
    const int ground = globals::surface_sound(rdram);
    if (ground < 0 || ground >= surfaces) return;
    if (ground == 3 || ground == 5) volume *= 1.75f;
    request_extra(rdram, rolling[ground], volume, float(ground == 3 ? own_pitch * 5 / 4 : own_pitch));
}

// car_sound_request_engine_or_event(which, car, event, own): requests the car's engine sound
// (which 0) or an event's (which 1). It keeps the source it has, or takes a
// free one. own: heard from the car's own view. Other events are ignored.
extern "C" void car_sound_request_engine_or_event(uint8_t* rdram, recomp_context* ctx) {
    const int which = int16_t(ctx->r4);
    const gpr car = ctx->r5;
    const uint16_t event = ctx->r6;
    const bool own = int16_t(ctx->r7) != 0;
    if (globals::sound_source_count(rdram) >= max_requests) return;
    wdc_require_guest_index(which, 2);
    wdc_require_guest_range(car, car_bytes, 4);
    const Frame frame(rdram, ctx, 0x38);
    const gpr playing = ADD32(car, playing_sources + which * 2);
    int source = MEM_H(0, playing);
    if (source == -1) {
        const int32_t free = frame.call(car_sound_first_free_source);
        if (free == -1) return;
        source = int16_t(free);
    }

    const auto request = [&](int sound, int volume, int pitch, bool once) {
        frame.call(car_sound_request, source, sound, volume & 0xFFFF, pitch, car, int(once));
        MEM_H(0, playing) = source;
    };
    const auto contact = [&](const Contact& kind, float strength) {
        int sound = kind.loudest;
        float volume = loudest_contact;
        for (const ContactRow& row : kind.rows) {
            if (!(strength < row.limit)) continue;
            sound = row.sound;
            volume = strength * row.slope + row.base;
            break;
        }
        if (volume > loudest_contact) volume = loudest_contact;
        request(sound, TRUNC_W_S(16384.0f + volume), own_pitch, true);
    };
    const auto gear = [&](int sound) { request(sound, own ? 0x2800 : 0x3000, own ? 0x17000 : 0x1A000, true); };

    switch (event) {
    case Engine: {
        frame.call(car_sound_engine_speed, car);
        const float rpm = load_float(rdram, car, sound_revolutions);
        float volume = 8192.0f * rpm / 13000.0f + 8192.0f;
        if (rpm < 5000.0f) volume += (5000.0f - rpm) * 1.9505f;
        if (rpm < 900.0f) volume = (rpm - 790.0f) * volume / 110.0f; // nearly silent at idle
        // Each engine is sampled at 4000 rpm, from inside and then from outside.
        const int inside = MEM_W(0x7C, MEM_W(car_model, car));
        request(int16_t(own ? inside : inside + 1), volume > float(full_volume) ? full_volume : TRUNC_W_S(volume),
            TRUNC_W_S(131072.0f * rpm / 4000.0f), false);
        return;
    }
    case Skid: {
        const int level = MEM_H(skid_level, car), ground = globals::surface_sound(rdram);
        if (ground == -1) return;
        const int sound = ground == 0 ? skid_0 : ground == 1 ? skid_1 : ground == 4 ? skid_4 : skid;
        request(sound, (level * level) >> 2, level * 0x30 + (own ? 0x1D800 : 0x1E800), false);
        return;
    }
    case Impact: return contact(impacts, magnitude(load_float(rdram, car, impact)));
    case Scrape: return contact(scrapes, magnitude(load_float(rdram, car, scrape)));
    case GearUp: return gear(gear_up);
    case GearDown: return gear(gear_down);
    case FirstGear: return gear(first_gear);
    }
}

// car_sound_engine_speed(car): the engine speed its sound plays at, 800 to 13000 rpm.
extern "C" void car_sound_engine_speed(uint8_t* rdram, recomp_context* ctx) {
    const gpr car = ctx->r4;
    wdc_require_guest_range(car, car_bytes, 4);
    float rpm = std::fabs(load_float(rdram, car, engine_revolutions) * 9.549296f);
    if (rpm < 800.0f) rpm = 800.0f;
    if (13000.0f < rpm) rpm = 13000.0f;
    store_float(rdram, car, sound_revolutions, rpm);
}
