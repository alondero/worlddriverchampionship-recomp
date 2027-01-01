#undef NDEBUG
#include <cassert>
#include <chrono>
#include <thread>
#include <vector>
#include "ports.h"
#include "rumble.h"
#include "ui/rumble_output.h"
#include "recomp.h"

extern "C" {
void wdc_motor_init(uint8_t*, recomp_context*);
void wdc_motor_start(uint8_t*, recomp_context*);
void wdc_motor_stop(uint8_t*, recomp_context*);
}
int main() {
    wdc::input::RumbleOutput output;
    std::vector<uint16_t> writes;
    auto send = [&](uint16_t strength) {
        writes.push_back(strength);
        return strength == 0 ? -1 : 0; // A transient stop failure, not an unsupported pad.
    };
    output.apply(0, send); output.apply(0, send);
    assert(writes.empty()); // Idle must not send anything, even if the driver would deduplicate.
    output.apply(123, send); output.apply(123, send);
    assert((writes == std::vector<uint16_t>{123, 123})); // Refresh the short device lease.
    output.apply(0, send); output.apply(0, send);
    assert((writes == std::vector<uint16_t>{123, 123, 0})); // Exactly one stop, including failure.
    output.apply(456, send);
    assert(writes.back() == 456); // A failed stop cannot disable the next effect.
    wdc::input::RumbleOutput unsupported;
    int failures = 0;
    auto fail = [&](uint16_t) { ++failures; return -1; };
    unsupported.apply(123, fail); unsupported.apply(123, fail);
    assert(failures == 1);
    unsupported.apply(0, fail); unsupported.apply(0, fail);
    assert(failures == 2); // Still attempt one stop after a failed active command.
    std::vector<uint8_t> memory(8 * 1024 * 1024, 0xA5);
    auto* rdram = memory.data();
    const auto original = memory;
    recomp_context ctx{};
    ctx.r4 = static_cast<int32_t>(0x800AAC98);
    wdc_motor_start(rdram, &ctx);
    assert(ctx.r2 == 5 && !wdc::rumble::active(0));
    for (uint32_t pointer : {0u, 0x800AAAF8u, 0x807FFFFFu}) {
        ctx.r5 = static_cast<int32_t>(pointer);
        wdc_motor_init(rdram, &ctx);
        assert(ctx.r2 == 11);
    }
    ctx.r5 = static_cast<int32_t>(0x800AAC98);
    for (int channel : {-1, 1, 4}) {
        ctx.r6 = channel;
        wdc_motor_init(rdram, &ctx);
        assert(ctx.r2 == 4);
    }
    ctx.r6 = 0;
    ctx.r4 = static_cast<int32_t>(0x800AAAB0);
    wdc_motor_init(rdram, &ctx);
    assert(ctx.r2 == 0 && !wdc::rumble::active(0));
    const gpr pfs = static_cast<int32_t>(0x800AAC98);
    assert(memory == original); // Virtual motor initialization has no guest-memory side effects.
    wdc_motor_init(nullptr, &ctx); // There must not even be a hidden guest-memory read.
    assert(ctx.r2 == 0);
    ctx.r4 = pfs;
    wdc_motor_start(rdram, &ctx);
    assert(ctx.r2 == 0 && wdc::rumble::active(0));
    wdc_motor_init(nullptr, &ctx);
    assert(ctx.r2 == 0 && !wdc::rumble::active(0)); // Successful detection resets the current pulse.
    wdc_motor_start(rdram, &ctx);
    assert(ctx.r2 == 0 && wdc::rumble::active(0));
    ctx.r4 = static_cast<int32_t>(0x800AAAF8);
    wdc_motor_stop(rdram, &ctx);
    assert(ctx.r2 == 5 && wdc::rumble::active(0));
    assert(memory == original); // All filesystem/adjacent objects and guest RAM remain unchanged.
    ctx.r4 = static_cast<int32_t>(0x800AAC98);
    wdc_motor_stop(rdram, &ctx);
    assert(ctx.r2 == 0 && !wdc::rumble::active(0));
    wdc::rumble::set_motor(-1, true);
    wdc::rumble::set_motor(1, true);
    assert(!wdc::rumble::active(0) && wdc::rumble::active(1) && !wdc::rumble::active(2));
    wdc::rumble::stop(0);
    assert(wdc::rumble::active(1));
    wdc::rumble::stop(1);
    // The second player's motor, once the port has a controller.
    wdc::ports::connected = 3;
    ctx.r5 = static_cast<int32_t>(0x800AAC98 + 0x68);
    ctx.r6 = 1;
    ctx.r4 = static_cast<int32_t>(0x800AAC98 + 0x68);
    wdc_motor_start(rdram, &ctx);
    assert(ctx.r2 == 5);
    wdc_motor_init(rdram, &ctx);
    assert(ctx.r2 == 0);
    wdc_motor_start(rdram, &ctx);
    assert(ctx.r2 == 0 && wdc::rumble::active(1) && !wdc::rumble::active(0));
    wdc::rumble::refresh(0, false);
    assert(wdc::rumble::active(1)); // One player's finished effect does not stop the other's.
    wdc_motor_stop(rdram, &ctx);
    assert(ctx.r2 == 0 && !wdc::rumble::active(1));
    ctx.r6 = 0;
    wdc_motor_init(rdram, &ctx);
    assert(ctx.r2 == 11); // A port does not take another one's object.
    wdc::ports::connected = 1;
    ctx.r4 = static_cast<int32_t>(0x800AAC98);
    wdc::rumble::set_motor(0, true);
    std::this_thread::sleep_for(std::chrono::milliseconds(180));
    assert(!wdc::rumble::active(0));
    wdc::rumble::refresh(0, true);
    assert(wdc::rumble::active(0)); // A held motor survives a late refresh.
    wdc::rumble::stop(0);
    wdc::rumble::refresh(0, true);
    assert(!wdc::rumble::active(0)); // Refresh cannot undo an SDL-thread mute.
    wdc_motor_start(rdram, &ctx);
    wdc::rumble::refresh(0, false);
    assert(!wdc::rumble::active(0)); // Guest effect reset cancels a held motor.
}
