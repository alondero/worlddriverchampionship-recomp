#include "game_framerate.h"
#include "game_sound_requests.h"
#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

extern "C" {
void car_sound_request_echo(uint8_t*, recomp_context*); // car: tyre sounds
void car_sound_request_tires(uint8_t*, recomp_context*); // car: surface sounds
void car_sound_request_engine_or_event(uint8_t*, recomp_context*); // slot, car, event, own: request a positional sound
void rumble_update_driving(uint8_t*, recomp_context*); // player, event, strength bits, speed bits: rumble
}

// car_sound_update_events(car): turns this frame's collisions, gear change and
// contact forces into one sound event and the local player's rumble. Game
// thread, once per picture that counts: more must not repeat it.
namespace {
using wdc::guest::address;
using wdc::guest::load_float;

using layout::Car, layout::GroundTriangle, layout::Scene, layout::Wheel;
using wdc::sound::CarSource, wdc::sound::event_source;

// The two wheels of an axle slide alike, so one of each axle will do.
constexpr int front_slide = Car::wheels + 1 * Wheel::bytes + Wheel::slide_strength;
constexpr int rear_slide = Car::wheels + 3 * Wheel::bytes + Wheel::slide_strength;

enum Event { Fading = -2, None = -1, Skid = 1, Impact = 2, Scrape = 3, GearUp = 4, GearDown = 5, GearFirst = 6 };

float magnitude(float value) { return 0.0f <= value ? value : -value; }
}

extern "C" void car_sound_update_events(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::framerate::counts_picture()) return;
    const gpr car = ctx->r4;
    const wdc::guest::Frame frame(rdram, ctx, 0x48);
    if (globals::sound_source_count(rdram) >= 32) return;
    wdc_require_guest_range(car, Car::scrape + 4, 4);

    // The viewer's own car, in the primary or first secondary view.
    const gpr scene = globals::active_scene(rdram);
    const bool own = int32_t(MEM_W(Scene::car, scene)) == int32_t(car) && uint32_t(MEM_W(Scene::view_kind, scene)) <= 1;
    const gpr ground = MEM_W(Car::ground, car);
    globals::surface_sound(rdram) = ground != 0 ? int(MEM_BU(GroundTriangle::surface, ground)) : -1;

    int event = None, level = -1;
    const int32_t first = MEM_W(front_slide, car), second = MEM_W(rear_slide, car);
    if (first > 0 || second > 0) {
        level = int16_t(second < first ? first : second);
        // A skid grows by at most 20 a frame.
        const int previous = MEM_H(Car::skid_level, car);
        if (previous < level && level - previous > 20) level = int16_t(previous + 20);
        MEM_H(Car::skid_level, car) = level;
        event = Skid;
    } else if (const int32_t now = MEM_W(Car::gear, car), before = MEM_H(Car::last_gear, car); now != before) {
        event = before == -1 ? GearFirst : now < before ? GearDown : GearUp;
        MEM_H(Car::last_gear, car) = now;
    }

    const float hit = magnitude(load_float(rdram, car, Car::wall_impact));
    float rub = magnitude(load_float(rdram, car, Car::scrape));
    if (hit != 0.0f || (rub != 0.0f && globals::cars_held(rdram) == 0)) {
        const gpr record = address(globals::sound_car_sources.address + uint32_t(MEM_H(event_source, car)) * CarSource::bytes);
        const int playing = MEM_H(CarSource::sound, record);
        // A skid, or a gear change below 32, keeps its own event.
        const auto replace = [&](bool loud, int other) {
            if (event != Skid || loud || MEM_H(Car::last_gear, car) < 32) event = other;
        };
        if (playing >= 0x45 && playing < 0x4D) {
            // A contact sound is still running: halve it until it is silent.
            MEM_H(CarSource::volume, record) = MEM_HU(CarSource::volume, record) >> 1;
            if (MEM_HU(CarSource::volume, record) != 0) event = Fading;
        } else {
            // Two cars in contact report the same force: hear it once.
            const int heard = globals::scrape_count(rdram);
            for (int i = 0; i < heard; ++i)
                if (rub == load_float(rdram, address(globals::scrape_forces.address + i * 4))) rub = 0.0f;
            if (rub < hit) {
                replace(1.0f <= hit, Impact);
            } else if (rub != 0.0f) {
                replace(globals::loud_scrape(rdram) <= rub, Scrape);
                AT_W(address(globals::scrape_forces.address + heard * 4)) = wdc::guest::word(rub);
                globals::scrape_count(rdram) = heard + 1;
            }
        }
    }

    frame.call(car_sound_request_engine_or_event, 0, car, 0, int(own));
    if (event != None) {
        frame.call(car_sound_request_engine_or_event, 1, car, event, int(own));
    } else if (const int slot = MEM_H(event_source, car); slot != -1) {
        // On a split screen the other view may have requested the event in this frame:
        // its record holds the car then. The ROM clears it all the same and plays
        // sound -1, which lies outside RDRAM.
        const gpr record = address(globals::sound_car_sources.address + uint32_t(slot) * CarSource::bytes);
        if (MEM_W(CarSource::car, record) == 0) {
            MEM_H(CarSource::sound, record) = -1;
            MEM_H(event_source, car) = -1;
        }
    }
    if (level == -1 && MEM_H(Car::skid_level, car) != 0) MEM_H(Car::skid_level, car) = 0;

    // Only the car this scene's player drives, until it finishes.
    const int32_t player = int32_t(uint32_t(globals::active_scene(rdram)) - globals::scenes.address) / int32_t(Scene::bytes) >> 1;
    if (int32_t(uint32_t(car) - globals::cars.address) / int32_t(Car::bytes) != int32_t(MEM_W(player * 4, globals::player_cars))) return;
    if (MEM_W(Car::computer_drives, car) != 0) return;
    frame.call(rumble_update_driving, int16_t(player), event, event == Scrape ? rub : float(level), int32_t(MEM_W(Car::speed, car)));
    frame.call(car_sound_request_echo, car);
    frame.call(car_sound_request_tires, car);
}
