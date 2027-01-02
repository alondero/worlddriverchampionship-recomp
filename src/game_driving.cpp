#include "game_driving.h"
#include "guest_layouts.h"
#include "race_timebase.h"
#include "recomp.h"
#ifdef WDC_ENABLE_FRONTEND
#include "ui/frontend.h"
#include "guest_globals.h"
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>

namespace {
std::array<std::atomic<uint64_t>, 4> pedals{};
static_assert(std::atomic<uint64_t>::is_always_lock_free);
constexpr uint32_t analog_throttle = 0x20000000, analog_brake = 0x40000000;
float normalized(float value) { return std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : 0.0f; }
using layout::ContPad, layout::PadRecord;
using wdc::timebase::snapshot_bytes;
using wdc::timebase::record_bytes;
bool record_valid(uint32_t record) {
    if (record < globals::sample_snapshots.address || record >= globals::sample_snapshots.address + wdc::timebase::snapshot_count * snapshot_bytes) return false;
    const auto offset = (record - globals::sample_snapshots.address) % snapshot_bytes;
    return offset < wdc::timebase::snapshot_records * record_bytes && offset % record_bytes == 0;
}
int record_port(uint8_t* rdram, uint32_t record) {
    if (!record_valid(record)) return -1;
    const uint32_t pad = MEM_W(PadRecord::pad, int32_t(record));
    const int port = int(((record - globals::sample_snapshots.address) % snapshot_bytes) / record_bytes);
    return pad == globals::pads.address + port * ContPad::bytes ? port : -1;
}
uint32_t substituted = 0;       // guest address of the record, 0 for none
wdc::driving::Pedals substitutes;
void press(float brake, float& front, float& rear) {
    const float baseline = std::min(20.0f, front);
    front = baseline + brake * (front - baseline);
    rear *= brake;
}
bool playback(uint8_t* rdram) { return globals::replay_activity(rdram) == 2; }
}
void wdc::driving::publish(int port, Pedals value) {
    if (port < 0 || port >= int(pedals.size())) return;
    pedals[port].store(uint64_t(std::bit_cast<uint32_t>(normalized(value.throttle))) |
        (uint64_t(std::bit_cast<uint32_t>(normalized(value.brake))) << 32), std::memory_order_release);
}
wdc::driving::Pedals wdc::driving::read(int port) {
    if (port < 0 || port >= int(pedals.size())) return {};
#ifdef WDC_ENABLE_FRONTEND
    if (wdc::ui::captures_input()) return {};
#endif
    const uint64_t value = pedals[port].load(std::memory_order_acquire);
    return {std::bit_cast<float>(uint32_t(value)), std::bit_cast<float>(uint32_t(value >> 32))};
}

// USA controller worker, end of input_map_controller_actions (src/game_input.cpp): a game-owned
// PadRecord of src/guest_layouts.h, one of four ports in one of eight slots of
// sample_snapshots, filled from the port's ContPad in pads.
// Big-endian guest fields use word-swapped MEM helpers; all addresses/record
// alignment and pad ports are checked. Invalid/disabled/error records and
// replay mode (u32 at replay_activity) retain ROM behavior. Only high action bits are
// added: low menu/button bits stay intact. Bits 29/30 tag synthetic pedals;
// the ROM rebuilds/overwrites this word on polling, replay and demo playback.
// No guest pointer survives this call; host samples are lock-free atomics.
void wdc::driving::add_pedal_actions(uint8_t* rdram, uint64_t address) {
    const uint32_t record = uint32_t(address);
    const int port = record_port(rdram, record);
    if (port < 0 || playback(rdram)) return;
    if (MEM_BU(PadRecord::menu_only, int32_t(record)) || MEM_W(PadRecord::no_controller, int32_t(record))) return;
    const auto value = wdc::driving::read(port);
    uint32_t flags = MEM_W(PadRecord::actions, int32_t(record));
    if (value.throttle > 0 && !(flags & 0x10)) {
        flags |= analog_throttle | 0x10000;
        if (MEM_B(PadRecord::raw_y, int32_t(record)) < -40) flags |= 0x20000;
    }
    if (value.brake > 0 && !(flags & 0x20)) flags |= analog_brake | 0x40000;
    MEM_W(PadRecord::actions, int32_t(record)) = flags;
}

// USA human drivetrain, drivetrain_apply_human_input (src/game_drivetrain.cpp). `address` is
// the same validated ring record; its mask is read-only here. Other records
// (AI), replay, or untagged digital A/B keep the ROM's operands. Throttle is
// normalized to [0,1]. The front and rear brake torques are in ROM units,
// freshly calculated for this update. Preserve the stock front
// rolling-resistance baseline min(20, full torque); rear baseline is zero.
// Guest simulation thread, no guest writes, no retained guest pointers.
float wdc::driving::throttle(uint8_t* rdram, uint64_t address, float digital) {
    const uint32_t record = uint32_t(address);
    if (substituted != 0 && record == substituted) return substitutes.throttle;
    const int port = record_port(rdram, record);
    if (port < 0 || playback(rdram)) return digital;
    const uint32_t flags = MEM_W(PadRecord::actions, int32_t(record));
    return (flags & analog_throttle) && !(flags & 0x10) ? read(port).throttle : digital;
}
void wdc::driving::scale_brakes(uint8_t* rdram, uint64_t address, float& front, float& rear) {
    const uint32_t record = uint32_t(address);
    if (substituted != 0 && record == substituted) return press(substitutes.brake, front, rear);
    const int port = record_port(rdram, record);
    if (port < 0 || playback(rdram)) return;
    const uint32_t flags = MEM_W(PadRecord::actions, int32_t(record));
    if (!(flags & analog_brake) || (flags & 0x20)) return;
    press(read(port).brake, front, rear);
}
void wdc::driving::substitute(uint64_t record, Pedals pedals) {
    substituted = uint32_t(record);
    substitutes = {normalized(pedals.throttle), normalized(pedals.brake)};
}
