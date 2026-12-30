#include "guest_call.h"

// How the Nintendo 64 library (libultra) asks all controllers at once, for
// osContInit and what follows it; src/sdk_controller_packets.cpp has the
// commands for a single port. The names in the comments are the public ones.
// Whichever thread holds the serial interface. In the port N64ModernRuntime
// takes the place of the callers.
namespace {
using wdc::guest::address;

// What goes to the interface's 64 bytes of memory: one command of 8 bytes for
// each port, then an end mark. The last word starts it.
constexpr gpr pad_commands = address(0x800DFDC0);  // __osContPifRam
constexpr gpr pak_commands = address(0x800E24E0);  // __osPfsPifRam
constexpr gpr last_command = address(0x800DFE00);  // u8, __osContLastCmd
constexpr gpr port_count = address(0x800DFE01);    // u8, __osMaxControllers
constexpr int start_word = 0x3C, command_bytes = 8;
constexpr uint8_t filler = 0xFF, end_mark = 0xFE, read_buttons = 1;

void send_to_all_ports(uint8_t* rdram, gpr commands, const uint8_t (&command)[command_bytes]) {
    MEM_W(start_word, commands) = 1;
    gpr to = commands;
    for (int port = 0; port < MEM_BU(0, port_count); ++port, to = ADD32(to, command_bytes))
        for (int i = 0; i < command_bytes; ++i) MEM_B(i, to) = command[i];
    MEM_B(0, to) = end_mark;
}
// Asks for three bytes: type, status. The answer lands on the last fillers.
void request_status(uint8_t* rdram, gpr commands, uint8_t command) {
    send_to_all_ports(rdram, commands, {filler, 1, 3, command, filler, filler, filler, filler});
}
void clear_commands(uint8_t* rdram, gpr commands) {
    for (int offset = 0; offset < start_word; offset += 4) MEM_W(offset, commands) = 0;
}

// Takes the answers apart, OSContStatus for each port: u16 type, u8 status, u8
// error. A port with an error keeps its other fields. Sets a bit in `present`
// for every port without one.
void read_status(uint8_t* rdram, gpr commands, gpr present, gpr states) {
    constexpr int received = 2, type_low = 4, type_high = 5, status = 6;
    uint8_t found = 0;
    for (int port = 0; port < MEM_BU(0, port_count); ++port) {
        const gpr answer = ADD32(commands, port * command_bytes), state = ADD32(states, port * 4);
        const uint8_t low = MEM_BU(type_low, answer), high = MEM_BU(type_high, answer), flags = MEM_BU(status, answer);
        const int error = (MEM_BU(received, answer) & 0xC0) >> 4; // 4: does not fit, 8: nobody answers
        MEM_B(3, state) = error;
        if (error != 0) continue;
        MEM_H(0, state) = high << 8 | low;
        MEM_B(2, state) = flags;
        found |= 1 << port;
    }
    MEM_B(0, present) = found;
}
}

// sdk_osPackReadData(): commands that read the buttons and sticks of all ports.
// The answer's four bytes land on the last fillers. __osPackReadData.
extern "C" void sdk_osPackReadData(uint8_t* rdram, recomp_context*) {
    clear_commands(rdram, pad_commands);
    send_to_all_ports(rdram, pad_commands, {filler, 1, 4, read_buttons, filler, filler, filler, filler});
}

// sdk_osContGetInitData(out u8, out u8[4] for each port): which ports have a
// controller, a bit each, and their types and states. __osContGetInitData.
extern "C" void sdk_osContGetInitData(uint8_t* rdram, recomp_context* ctx) {
    read_status(rdram, pad_commands, ctx->r4, ctx->r5);
}

// sdk_osPackRequestData(u8 command): asks all ports for their types and states with
// command 0, or resets them with 0xFF. __osPackRequestData.
extern "C" void sdk_osPackRequestData(uint8_t* rdram, recomp_context* ctx) {
    clear_commands(rdram, pad_commands);
    request_status(rdram, pad_commands, ctx->r4);
}

// sdk_osPfsRequestData(u8 command): sdk_osPackRequestData for the pak functions. It leaves
// the rest of the interface's memory as it was. Nothing calls it by name.
// __osPfsRequestData.
extern "C" void sdk_osPfsRequestData(uint8_t* rdram, recomp_context* ctx) {
    MEM_B(0, last_command) = ctx->r4;
    request_status(rdram, pak_commands, ctx->r4);
}

// sdk_osPfsGetInitData(out u8, out u8[4] for each port): sdk_osContGetInitData for the pak
// functions. __osPfsGetInitData.
extern "C" void sdk_osPfsGetInitData(uint8_t* rdram, recomp_context* ctx) {
    read_status(rdram, pak_commands, ctx->r4, ctx->r5);
}
