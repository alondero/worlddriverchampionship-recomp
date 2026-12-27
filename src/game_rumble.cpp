#include "game_framerate.h"
#include "guest_call.h"
#include "race_timebase.h"
#include "rumble.h"

extern "C" {
void func_80001D4C(uint8_t*, recomp_context*); // is this the active dispatcher callback?
void wdc_motor_init(uint8_t*, recomp_context*); // SI queue, OSPfs, port
void wdc_motor_start(uint8_t*, recomp_context*); // OSPfs
void wdc_motor_stop(uint8_t*, recomp_context*);  // OSPfs
}

// USA func_8004D450(), input worker: detects both Rumble Paks when asked to,
// or while the game is outside a drivable race, and pulses their motors. The
// per-player effect state is s16[2] at fixed USA addresses. Other effect code
// (func_8004D9B0) starts an effect by writing the durations below.
namespace {
using wdc::guest::address;

constexpr gpr redetect = address(0x80092DE0);      // u8
constexpr gpr rumble_enabled = address(0x80092DE4); // u8
constexpr gpr idle_detected = address(0x80092DEC); // u32
constexpr gpr effects_blocked = address(0x8007D858); // u32
constexpr gpr race_blocked[] = {address(wdc::timebase::race_held), address(0x8007DF44)}; // u32, not driving
constexpr uint32_t race_callback = 0x8000C560;

constexpr uint32_t si_queue = 0x800AAAB0;
constexpr uint32_t pak_handles = 0x800AAC98, pak_handle_bytes = 0x68;
constexpr int players = 2;

constexpr gpr pak_present = address(0x800DF460); // u8[2]
constexpr gpr pending = address(0x800DF464);     // the rest are s16[2]
constexpr gpr motor_on = address(0x800DF468);
constexpr gpr on_time = address(0x800DF46C), off_time = address(0x800DF470);
constexpr gpr pulse_left = address(0x800DF474);
constexpr gpr effect_left = address(0x800DF478);
}

extern "C" void func_8004D450(uint8_t* rdram, recomp_context* ctx) {
    if (MEM_BU(0, rumble_enabled) == 0) return;
    const wdc::guest::Frame frame(rdram, ctx, 0x40);
    const auto handle = [](int player) { return pak_handles + uint32_t(player) * pak_handle_bytes; };
    const auto detect = [&](int player) {
        MEM_H(player * 2, pending) = 0;
        MEM_B(player, pak_present) = 0;
        if (int32_t(frame.call(wdc_motor_init, si_queue, handle(player), player)) != 0) return;
        MEM_B(player, pak_present) = 1;
        frame.call(wdc_motor_stop, handle(player));
    };
    const auto driving = [&] {
        return int32_t(frame.call(func_80001D4C, race_callback)) != 0 &&
            MEM_W(0, race_blocked[0]) == 0 && MEM_W(0, race_blocked[1]) == 0;
    };

    if (MEM_BU(0, redetect) != 0) {
        for (int player = 0; player < players; ++player) detect(player);
        MEM_B(0, redetect) = 0;
    } else if (driving()) {
        MEM_W(0, idle_detected) = 0;
    } else {
        if (MEM_W(0, idle_detected) == 0)
            for (int player = 0; player < players; ++player)
                if (MEM_W(0, effects_blocked) == 0) detect(player);
        MEM_W(0, idle_detected) = 1;
    }
    if (MEM_W(0, effects_blocked) != 0 || !driving()) return;

    const bool counts = wdc::framerate::counts_worker_round();
    for (int player = 0; player < players; ++player) {
        const int at = player * 2;
        if (counts && MEM_BU(player, pak_present) != 0 && MEM_H(at, pending) != 0) {
            if (MEM_H(at, pulse_left) != 0) {
                MEM_H(at, pulse_left) = MEM_H(at, pulse_left) - 1;
            } else {
                const bool on = MEM_H(at, motor_on) != 0;
                MEM_H(at, pulse_left) = MEM_H(at, on ? off_time : on_time);
                frame.call(on ? wdc_motor_stop : wdc_motor_start, handle(player));
                MEM_H(at, motor_on) = MEM_H(at, motor_on) ^ 1;
            }
            if (MEM_H(at, effect_left) != 0) {
                MEM_H(at, effect_left) = MEM_H(at, effect_left) - 1;
            } else {
                frame.call(wdc_motor_stop, handle(player));
                MEM_H(at, motor_on) = 0;
                MEM_H(at, pulse_left) = 0;
                MEM_H(at, pending) = 0;
            }
        }
        // Between those edges the host motor runs on a lease; renew it here.
        if (player == 0) wdc::rumble::refresh(MEM_H(0, pending) != 0 && MEM_H(0, motor_on) != 0);
    }
}
