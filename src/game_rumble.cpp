#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "race_timebase.h"
#include "rumble.h"

extern "C" {
void frame_callback_is_set(uint8_t*, recomp_context*); // is this the active dispatcher callback?
void wdc_motor_init(uint8_t*, recomp_context*); // SI queue, OSPfs, port
void wdc_motor_start(uint8_t*, recomp_context*); // OSPfs
void wdc_motor_stop(uint8_t*, recomp_context*);  // OSPfs
}

// rumble_detect_paks_and_pulse(), input worker: detects both Rumble Paks when asked to,
// or while the game is outside a drivable race, and pulses their motors. The
// per-player effect state is s16[2] at fixed USA addresses. Other effect code
// (rumble_effect_start) starts an effect by writing the durations below.
namespace {
using wdc::guest::address;

constexpr gpr race_blocked[] = {globals::race_held, globals::race_leaving}; // u32, not driving
constexpr uint32_t race_callback = entry::race_run_frame;

constexpr uint32_t pak_handle_bytes = 0x68;
constexpr int players = 2;

}

extern "C" void rumble_detect_paks_and_pulse(uint8_t* rdram, recomp_context* ctx) {
    if (globals::rumble_enabled(rdram) == 0) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x40);
    const auto handle = [](int player) { return globals::pak_handles.address + uint32_t(player) * pak_handle_bytes; };
    const auto detect = [&](int player) {
        MEM_H(player * 2, globals::rumble_pending) = 0;
        MEM_B(player, globals::rumble_pak_present) = 0;
        if (int32_t(frame.call(wdc_motor_init, globals::controller_queue.address, handle(player), player)) != 0) return;
        MEM_B(player, globals::rumble_pak_present) = 1;
        frame.call(wdc_motor_stop, handle(player));
    };
    const auto driving = [&] {
        return int32_t(frame.call(frame_callback_is_set, race_callback)) != 0 &&
            MEM_W(0, race_blocked[0]) == 0 && MEM_W(0, race_blocked[1]) == 0;
    };

    if (globals::rumble_redetect(rdram) != 0) {
        for (int player = 0; player < players; ++player) detect(player);
        globals::rumble_redetect(rdram) = 0;
    } else if (driving()) {
        globals::rumble_idle_detected(rdram) = 0;
    } else {
        if (globals::rumble_idle_detected(rdram) == 0)
            for (int player = 0; player < players; ++player)
                if (globals::rumble_holds(rdram) == 0) detect(player);
        globals::rumble_idle_detected(rdram) = 1;
    }
    if (globals::rumble_holds(rdram) != 0 || !driving()) return;

    for (int player = 0; player < players; ++player) {
        const int at = player * 2;
        if (MEM_BU(player, globals::rumble_pak_present) != 0 && MEM_H(at, globals::rumble_pending) != 0) {
            if (MEM_H(at, globals::rumble_pulse_left) != 0) {
                MEM_H(at, globals::rumble_pulse_left) = MEM_H(at, globals::rumble_pulse_left) - 1;
            } else {
                const bool on = MEM_H(at, globals::rumble_motor_on) != 0;
                MEM_H(at, globals::rumble_pulse_left) = MEM_H(at, on ? globals::rumble_off_time : globals::rumble_on_time);
                frame.call(on ? wdc_motor_stop : wdc_motor_start, handle(player));
                MEM_H(at, globals::rumble_motor_on) = MEM_H(at, globals::rumble_motor_on) ^ 1;
            }
            if (MEM_H(at, globals::rumble_effect_left) != 0) {
                MEM_H(at, globals::rumble_effect_left) = MEM_H(at, globals::rumble_effect_left) - 1;
            } else {
                frame.call(wdc_motor_stop, handle(player));
                MEM_H(at, globals::rumble_motor_on) = 0;
                MEM_H(at, globals::rumble_pulse_left) = 0;
                MEM_H(at, globals::rumble_pending) = 0;
            }
        }
        // Between those edges the host motor runs on a lease; renew it here.
        if (player == 0) wdc::rumble::refresh(MEM_H(0, globals::rumble_pending) != 0 && MEM_H(0, globals::rumble_motor_on) != 0);
    }
}
