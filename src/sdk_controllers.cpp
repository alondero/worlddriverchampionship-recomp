#include "guest_call.h"
#include "guest_globals.h"
#include "guest_layouts.h"

// How the Nintendo 64 library (libultra) asks all controllers at once, for
// osContInit and what follows it; src/sdk_controller_packets.cpp has the
// commands for a single port. The names in the comments are the public ones.
// Whichever thread holds the serial interface. In the port N64ModernRuntime
// takes the place of the callers.
namespace {
using wdc::guest::address;
using layout::ContStatus;

// What goes to the interface's 64 bytes of memory: one command of 8 bytes for
// each port, then an end mark. The last word starts it.
constexpr int start_word = 0x3C, command_bytes = 8;
constexpr uint8_t filler = 0xFF, end_mark = 0xFE, read_buttons = 1;

void send_to_all_ports(uint8_t* rdram, gpr commands, const uint8_t (&command)[command_bytes]) {
    MEM_W(start_word, commands) = 1;
    gpr to = commands;
    for (int port = 0; port < globals::osMaxControllers(rdram); ++port, to = ADD32(to, command_bytes))
        for (int i = 0; i < command_bytes; ++i) MEM_B(i, to) = command[i];
    AT_B(to) = end_mark;
}
// Asks for three bytes: type, status. The answer lands on the last fillers.
void request_status(uint8_t* rdram, gpr commands, uint8_t command) {
    send_to_all_ports(rdram, commands, {filler, 1, 3, command, filler, filler, filler, filler});
}
void clear_commands(uint8_t* rdram, gpr commands) {
    for (int offset = 0; offset < start_word; offset += 4) MEM_W(offset, commands) = 0;
}

// Takes the answers apart, an OSContStatus for each port. A port with an error keeps
// its other fields. Sets a bit in `present` for every port without one.
void read_status(uint8_t* rdram, gpr commands, gpr present, gpr states) {
    constexpr int rxsize = 2, typeh = 4, typel = 5, status = 6; // __OSContRequesFormat, u8
    uint8_t found = 0;
    for (int port = 0; port < globals::osMaxControllers(rdram); ++port) {
        const gpr answer = ADD32(commands, port * command_bytes), state = ADD32(states, port * ContStatus::bytes);
        const uint8_t high_byte = MEM_BU(typeh, answer), low_byte = MEM_BU(typel, answer), flags = MEM_BU(status, answer);
        const int error = (MEM_BU(rxsize, answer) & 0xC0) >> 4; // 4: does not fit, 8: nobody answers
        MEM_B(ContStatus::error, state) = error;
        if (error != 0) continue;
        MEM_H(ContStatus::type, state) = low_byte << 8 | high_byte;
        MEM_B(ContStatus::status, state) = flags;
        found |= 1 << port;
    }
    AT_B(present) = found;
}
}

// sdk_osPackReadData(): commands that read the buttons and sticks of all ports.
// The answer's four bytes land on the last fillers. __osPackReadData.
extern "C" void sdk_osPackReadData(uint8_t* rdram, recomp_context*) {
    clear_commands(rdram, globals::osContPifRam);
    send_to_all_ports(rdram, globals::osContPifRam, {filler, 1, 4, read_buttons, filler, filler, filler, filler});
}

// sdk_osContGetInitData(out u8, out u8[4] for each port): which ports have a
// controller, a bit each, and their types and states. __osContGetInitData.
extern "C" void sdk_osContGetInitData(uint8_t* rdram, recomp_context* ctx) {
    read_status(rdram, globals::osContPifRam, ctx->r4, ctx->r5);
}

// sdk_osPackRequestData(u8 command): asks all ports for their types and states with
// command 0, or resets them with 0xFF. __osPackRequestData.
extern "C" void sdk_osPackRequestData(uint8_t* rdram, recomp_context* ctx) {
    clear_commands(rdram, globals::osContPifRam);
    request_status(rdram, globals::osContPifRam, ctx->r4);
}

// sdk_osPfsRequestData(u8 command): sdk_osPackRequestData for the pak functions. It leaves
// the rest of the interface's memory as it was. Nothing calls it by name.
// __osPfsRequestData.
extern "C" void sdk_osPfsRequestData(uint8_t* rdram, recomp_context* ctx) {
    globals::osContLastCmd(rdram) = ctx->r4;
    request_status(rdram, globals::osPfsPifRam, ctx->r4);
}

// sdk_osPfsGetInitData(out u8, out u8[4] for each port): sdk_osContGetInitData for the pak
// functions. __osPfsGetInitData.
extern "C" void sdk_osPfsGetInitData(uint8_t* rdram, recomp_context* ctx) {
    read_status(rdram, globals::osPfsPifRam, ctx->r4, ctx->r5);
}
