#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_memory.h"

extern "C" {
void sdk_osContAddressCrc(uint8_t*, recomp_context*); // block address: its 5-bit checksum
}

// The commands libultra puts in PIF RAM (OSPifRam: 15 words of commands, then a
// status word) for the serial interface to exchange with the controllers. Each
// port before the one addressed is skipped with a zero byte, and 0xFE ends the
// list. src/controller_pak.cpp replaces the entry points that would send these.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using layout::ContStatus;

constexpr int command_words = 15, pif_status = 0x3C;
constexpr int CONT_CMD_NOP = 0xFF, CONT_CMD_END = 0xFE;
constexpr int CONT_CMD_REQUEST_STATUS = 0, CONT_CMD_READ_PAK = 2, CONT_CMD_WRITE_PAK = 3;
constexpr int unset_byte = 0xFF; // where the controller answers

// Skips the ports before `channel`; where its command goes.
gpr skip_ports(uint8_t* rdram, gpr pif, int32_t channel) {
    for (int32_t i = 0; i < channel; ++i) MEM_B(i, pif) = 0;
    return ADD32(pif, channel > 0 ? channel : 0);
}

// __OSContRamReadFormat, also used for writing: what an accessory command looks
// like. It is built on the stack and copied as whole words, so the last byte
// sent, which nothing sets, is what the stack held; the reply overwrites none
// of it and the list ends right after.
struct RamFormat {
    static constexpr int dummy = 0, txsize = 1, rxsize = 2, cmd = 3; // u8; the sizes count bytes sent and expected
    static constexpr int address = 4;                // u16, block << 5 | its checksum
    static constexpr int data = 6, datacrc = 38;     // u8[32], u8
    static constexpr int bytes = 40;
};
constexpr int data_bytes = 32;

// __OSContRequesFormatShort: what asks one port for its type, and the answer.
struct RequestFormat {
    static constexpr int rxsize = 1;               // u8; its top bits are the answer's errors
    static constexpr int typeh = 3, typel = 4, status = 5; // u8
    static constexpr int bytes = 6;
};

// Puts one accessory command in PIF RAM. Without `from` the data is unset.
void pak_command(uint8_t* rdram, const Frame& frame, gpr pif, int32_t channel, uint16_t number, int code, gpr from) {
    const gpr packet = frame.local(0x1C);
    const bool writes = code == CONT_CMD_WRITE_PAK;
    MEM_B(RamFormat::dummy, packet) = CONT_CMD_NOP;
    MEM_B(RamFormat::txsize, packet) = writes ? 3 + data_bytes : 3;
    MEM_B(RamFormat::rxsize, packet) = writes ? 1 : data_bytes + 1;
    MEM_B(RamFormat::cmd, packet) = code;
    const int32_t check = frame.call(sdk_osContAddressCrc, number);
    MEM_H(RamFormat::address, packet) = check | number << 5;
    MEM_B(RamFormat::datacrc, packet) = unset_byte;
    for (int i = 0; i < data_bytes; ++i) MEM_B(RamFormat::data + i, packet) = writes ? MEM_BU(i, from) : unset_byte;
    const gpr to = skip_ports(rdram, pif, channel);
    for (int offset = 0; offset < RamFormat::bytes; offset += 4)
        wdc::guest::store_unaligned(rdram, to, offset, MEM_W(offset, packet));
    MEM_B(RamFormat::bytes, to) = CONT_CMD_END;
}
}

// sdk_MakeMotorData(channel, block, 32 bytes, out OSPifRam): _MakeMotorData, the
// command that writes a block to the accessory, for a Rumble Pak's motor.
extern "C" void sdk_MakeMotorData(uint8_t* rdram, recomp_context* ctx) {
    const int32_t channel = ctx->r4;
    const uint16_t number = ctx->r5;
    const gpr from = ctx->r6, pif = ctx->r7;
    wdc_require_guest_range(pif, pif_status + 4, 4);
    const Frame frame(rdram, ctx, 0x48);
    for (int i = 0; i < command_words; ++i) MEM_W(i * 4, pif) = 0;
    MEM_W(pif_status, pif) = 1;
    pak_command(rdram, frame, pif, channel, number, CONT_CMD_WRITE_PAK, from);
}

// sdk_osPackRamReadData(channel, block): __osPackRamReadData, the command that reads
// a block of the accessory.
extern "C" void sdk_osPackRamReadData(uint8_t* rdram, recomp_context* ctx) {
    const int32_t channel = ctx->r4;
    const uint16_t number = ctx->r5;
    const Frame frame(rdram, ctx, 0x48);
    MEM_W(pif_status, globals::osPfsPifRam) = 1;
    pak_command(rdram, frame, globals::osPfsPifRam, channel, number, CONT_CMD_READ_PAK, 0);
}

// sdk_osPackRamWriteData(channel, block, 32 bytes): __osPackRamWriteData, the command
// that writes a block to the accessory.
extern "C" void sdk_osPackRamWriteData(uint8_t* rdram, recomp_context* ctx) {
    const int32_t channel = ctx->r4;
    const uint16_t number = ctx->r5;
    const gpr from = ctx->r6;
    const Frame frame(rdram, ctx, 0x48);
    MEM_W(pif_status, globals::osPfsPifRam) = 1;
    pak_command(rdram, frame, globals::osPfsPifRam, channel, number, CONT_CMD_WRITE_PAK, from);
}

// sdk_osPfsRequestOneChannel(channel): __osPfsRequestOneChannel, the command that asks a
// port what is plugged in.
extern "C" void sdk_osPfsRequestOneChannel(uint8_t* rdram, recomp_context* ctx) {
    constexpr int request[] = {1, 3, CONT_CMD_REQUEST_STATUS, unset_byte, unset_byte, unset_byte, CONT_CMD_END};
    globals::osContLastCmd(rdram) = CONT_CMD_REQUEST_STATUS;
    MEM_W(pif_status, globals::osPfsPifRam) = 1;
    gpr to = skip_ports(rdram, globals::osPfsPifRam, int32_t(ctx->r4));
    for (int byte : request) {
        AT_B(to) = byte;
        to = ADD32(to, 1);
    }
}

// sdk_osPfsGetOneChannelData(channel, out OSContStatus): __osPfsGetOneChannelData, the
// port's answer. On an error only `errno` is set.
extern "C" void sdk_osPfsGetOneChannelData(uint8_t* rdram, recomp_context* ctx) {
    const int32_t channel = ctx->r4;
    const gpr out = ctx->r5;
    const gpr answer = ADD32(globals::osPfsPifRam, channel > 0 ? channel : 0);
    wdc_require_guest_range(answer, RequestFormat::bytes);
    wdc_require_guest_range(out, ContStatus::bytes, 2);
    const int typeh = MEM_BU(RequestFormat::typeh, answer), typel = MEM_BU(RequestFormat::typel, answer), state = MEM_BU(RequestFormat::status, answer);
    MEM_B(ContStatus::error, out) = (MEM_BU(RequestFormat::rxsize, answer) & 0xC0) >> 4;
    if (MEM_BU(ContStatus::error, out) != 0) return;
    MEM_H(ContStatus::type, out) = typel << 8 | typeh;
    MEM_B(ContStatus::status, out) = state;
}

// sdk_osContAddressCrc(block): __osContAddressCrc. The checksum of the 11-bit block
// number: x^5 + x^4 + x^2 + 1.
extern "C" void sdk_osContAddressCrc(uint8_t*, recomp_context* ctx) {
    const uint32_t bits = uint32_t(uint16_t(ctx->r4)) << 5;
    uint32_t crc = 0;
    for (int bit = 15; bit >= 0; --bit) {
        const uint32_t polynomial = crc & 0x10 ? 0x15 : 0;
        crc = (crc << 1 | (bits >> bit & 1)) ^ polynomial;
    }
    ctx->r2 = crc & 0x1F;
}

// sdk_osContDataCrc(32 bytes): __osContDataCrc. The checksum an accessory
// returns for a block: x^8 + x^7 + x^2 + 1.
extern "C" void sdk_osContDataCrc(uint8_t* rdram, recomp_context* ctx) {
    const gpr bytes = ctx->r4;
    wdc_require_guest_range(bytes, data_bytes);
    uint8_t crc = 0;
    for (int i = 0; i <= data_bytes; ++i) {
        const uint8_t next = i < data_bytes ? MEM_BU(i, bytes) : 0;
        for (int bit = 7; bit >= 0; --bit) {
            const uint8_t polynomial = crc & 0x80 ? 0x85 : 0;
            crc = uint8_t(crc << 1 | (next >> bit & 1)) ^ polynomial;
        }
    }
    ctx->r2 = crc;
}
