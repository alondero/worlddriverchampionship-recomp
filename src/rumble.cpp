#include "rumble.h"
#include "ports.h"
#include "recomp.h"
#include "guest_globals.h"
#include <array>
#include <atomic>
#include <chrono>

namespace {
struct Motor {
    std::atomic<uint64_t> until{};
    std::atomic<bool> initialized{};
};
std::array<Motor, wdc::ports::count> motors;
constexpr uint32_t handle_bytes = 0x68; // of an OSPfs, one for each port at pak_handles
constexpr uint64_t LeaseMs = 150;
uint64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
bool valid(int port) { return port >= 0 && port < wdc::ports::count; }
// The port of an OSPfs, or -1.
int port_of(gpr handle) {
    const uint32_t offset = uint32_t(handle) - globals::pak_handles.address;
    return offset % handle_bytes == 0 && offset / handle_bytes < motors.size() ? int(offset / handle_bytes) : -1;
}
}

void wdc::rumble::set_motor(int port, bool on) {
    if (valid(port)) motors[port].until.store(on ? now_ms() + LeaseMs : 0, std::memory_order_relaxed);
}
bool wdc::rumble::active(int port) {
    return valid(port) && now_ms() < motors[port].until.load(std::memory_order_relaxed);
}
void wdc::rumble::stop(int port) { set_motor(port, false); }

// USA virtual-motor boundary, synchronous on any calling guest thread. a1
// (Init) / a0 (Start/Stop) is a 32-bit identity token for the port's OSPfs at
// pak_handles, 0x68 bytes each; channel a2 is zero-based. Queue a0 is unused. These three adapters
// read/write NO guest memory and retain no pointer; only host atomics cross
// threads. File routines may overlap: no SDK lock or guest-field ordering is
// needed because the filesystem remains the sole owner of its entire object.
// The physical ROM initializer clears status and selects bank 80, which is
// incompatible with simultaneous memory-Pak service. Do not transplant those
// writes, runtime status bit 8, or a bank sentinel into the shared filesystem.
// All translated motor field readers (the SDK Start/Stop bodies) are replaced
// by these host-state adapters. See the original-ROM comparison in the fixture.
// The auxiliary probe at rumble_handles returns DEVICE (11), preserving the save UI.
// Invalid tokens return 11 and absent channels return CONTRFAIL (4), with no
// memory access; uninitialized Start/Stop return INVALID (5). File-system
// reinitialization cannot disable the independent virtual motor.
// Replace this address identity with a named accessory API when decompiled.
extern "C" void wdc_motor_init(uint8_t*, recomp_context* ctx) {
    ctx->r2 = 4;
    const int port = int32_t(ctx->r6);
    if (!wdc::ports::has_controller(port)) return;
    ctx->r2 = 11;
    if (port_of(ctx->r5) != port) return;
    motors[port].initialized.store(true, std::memory_order_relaxed);
    wdc::rumble::stop(port);
    ctx->r2 = 0;
}

// Motor on; see wdc_motor_init for the arguments and errors.
extern "C" void wdc_motor_start(uint8_t*, recomp_context* ctx) {
    ctx->r2 = 5;
    const int port = port_of(ctx->r4);
    if (port < 0 || !motors[port].initialized.load(std::memory_order_relaxed)) return;
    wdc::rumble::set_motor(port, true);
    ctx->r2 = 0;
}

// Motor off; see wdc_motor_init for the arguments and errors.
extern "C" void wdc_motor_stop(uint8_t*, recomp_context* ctx) {
    ctx->r2 = 5;
    const int port = port_of(ctx->r4);
    if (port < 0 || !motors[port].initialized.load(std::memory_order_relaxed)) return;
    wdc::rumble::stop(port);
    ctx->r2 = 0;
}

// rumble_detect_paks_and_pulse (src/game_rumble.cpp), input worker thread, for each player. Called
// only while the ROM permits effects (outside pause/replay/menu gates).
// Refresh held motor commands between the ROM's timed start/stop edges. CAS
// prevents a concurrent SDL-thread mute from being undone by this refresh.
// A reset/finished effect cancels the lease.
void wdc::rumble::refresh(int port, bool running) {
    if (!valid(port)) return;
    if (!running) return stop(port);
    auto& until = motors[port].until;
    auto previous = until.load(std::memory_order_relaxed);
    if (previous != 0) until.compare_exchange_strong(previous, now_ms() + LeaseMs,
        std::memory_order_relaxed);
}
