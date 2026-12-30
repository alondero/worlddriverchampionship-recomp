#include "game_framerate.h"
#include "guest_call.h"
#include "guest_memory.h"

extern "C" {
void car_sound_request_echo(uint8_t*, recomp_context*); // car: tyre sounds
void car_sound_request_tires(uint8_t*, recomp_context*); // car: surface sounds
void car_sound_request_engine_or_event(uint8_t*, recomp_context*); // slot, car, event, own: request a positional sound
void rumble_update_driving(uint8_t*, recomp_context*); // player, event, strength bits, speed bits: rumble
}

// car_sound_update_events(car): turns this frame's collisions, gear change and
// contact forces into one sound event and the local player's rumble. Game
// thread, once per picture that counts: more must not repeat it. A car is 0x18A0 bytes of race state from 800BA7F0.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;
using wdc::guest::store_float;

constexpr gpr sources = address(0x8007E834);         // u8, positional sources in use
constexpr gpr surface_id = address(0x8007E854);      // s16, -1 without one
constexpr gpr scrape_count = address(0x8007E878);    // s16
constexpr gpr active_scene = address(0x8007E570);
constexpr gpr hold_scrape = address(0x80092CC8);
constexpr uint32_t scene_base = 0x800ABE40, scene_bytes = 0x1418;
constexpr uint32_t car_base = 0x800BA7F0, car_bytes = 0x18A0;
constexpr uint32_t player_cars = 0x800ABE30;         // s32 per player
constexpr uint32_t records = 0x800B20D0;             // 12 bytes per positional source
constexpr uint32_t scrapes = 0x800B21C0;             // float32, forces already heard this frame
constexpr gpr loud_scrape = address(0x8009A9D8);

// Car fields.
constexpr int skid_a = 0x188, skid_b = 0x290, scene_car = 0x2E0, surface = 0x2F4, speed = 0x3A4,
    source = 0xA06, last_gear = 0xA0C, last_level = 0xA0E, finished = 0xAC8, gear = 0xDE4,
    impact = 0xF10, scrape = 0xF14;

enum Event { Fading = -2, None = -1, Skid = 1, Impact = 2, Scrape = 3, GearUp = 4, GearDown = 5, GearFirst = 6 };

float magnitude(float value) { return 0.0f <= value ? value : -value; }
}

extern "C" void car_sound_update_events(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) return;
    const gpr car = ctx->r4;
    const wdc::guest::Frame frame(rdram, ctx, 0x48);
    if (MEM_BU(0, sources) >= 32) return;
    wdc_require_guest_range(car, 0xF18, 4);

    // The viewer's own car, in the primary or first secondary view.
    const gpr scene = MEM_W(0, active_scene);
    const bool own = int32_t(MEM_W(scene_car, scene)) == int32_t(car) && uint32_t(MEM_W(0x74, scene)) <= 1;
    const gpr ground = MEM_W(surface, car);
    MEM_H(0, surface_id) = ground != 0 ? int(MEM_BU(9, ground)) : -1;

    int event = None, level = -1;
    const int32_t first = MEM_W(skid_a, car), second = MEM_W(skid_b, car);
    if (first > 0 || second > 0) {
        level = int16_t(second < first ? first : second);
        // A skid grows by at most 20 a frame.
        const int previous = MEM_H(last_level, car);
        if (previous < level && level - previous > 20) level = int16_t(previous + 20);
        MEM_H(last_level, car) = level;
        event = Skid;
    } else if (const int32_t now = MEM_W(gear, car), before = MEM_H(last_gear, car); now != before) {
        event = before == -1 ? GearFirst : now < before ? GearDown : GearUp;
        MEM_H(last_gear, car) = now;
    }

    const float hit = magnitude(load_float(rdram, car, impact));
    float rub = magnitude(load_float(rdram, car, scrape));
    if (hit != 0.0f || (rub != 0.0f && MEM_W(0, hold_scrape) == 0)) {
        const gpr record = address(records + uint32_t(MEM_H(source, car)) * 12);
        const int playing = MEM_H(4, record);
        // A skid, or a gear change below 32, keeps its own event.
        const auto replace = [&](bool loud, int other) {
            if (event != Skid || loud || MEM_H(last_gear, car) < 32) event = other;
        };
        if (playing >= 0x45 && playing < 0x4D) {
            // A contact sound is still running: halve it until it is silent.
            MEM_H(6, record) = MEM_HU(6, record) >> 1;
            if (MEM_HU(6, record) != 0) event = Fading;
        } else {
            // Two cars in contact report the same force: hear it once.
            const int heard = MEM_H(0, scrape_count);
            for (int i = 0; i < heard; ++i)
                if (rub == load_float(rdram, address(scrapes + i * 4))) rub = 0.0f;
            if (rub < hit) {
                replace(1.0f <= hit, Impact);
            } else if (rub != 0.0f) {
                replace(load_float(rdram, loud_scrape) <= rub, Scrape);
                store_float(rdram, address(scrapes + heard * 4), 0, rub);
                MEM_H(0, scrape_count) = heard + 1;
            }
        }
    }

    frame.call(car_sound_request_engine_or_event, 0, car, 0, int(own));
    if (event != None) {
        frame.call(car_sound_request_engine_or_event, 1, car, event, int(own));
    } else if (const int slot = MEM_H(source, car); slot != -1) {
        // On a split screen the other view may have requested the event in this frame:
        // its record holds the car then. The ROM clears it all the same and plays
        // sound -1, which lies outside RDRAM.
        const gpr record = address(records + uint32_t(slot) * 12);
        if (MEM_W(0, record) == 0) {
            MEM_H(4, record) = -1;
            MEM_H(source, car) = -1;
        }
    }
    if (level == -1 && MEM_H(last_level, car) != 0) MEM_H(last_level, car) = 0;

    // Only the car this scene's player drives, until it finishes.
    const int32_t player = int32_t(uint32_t(MEM_W(0, active_scene)) - scene_base) / int32_t(scene_bytes) >> 1;
    if (int32_t(uint32_t(car) - car_base) / int32_t(car_bytes) != int32_t(MEM_W(player * 4, address(player_cars)))) return;
    if (MEM_W(finished, car) != 0) return;
    frame.call(rumble_update_driving, int16_t(player), event, event == Scrape ? rub : float(level), int32_t(MEM_W(speed, car)));
    frame.call(car_sound_request_echo, car);
    frame.call(car_sound_request_tires, car);
}
