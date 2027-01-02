#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The messages of an online race, docs/reference/netplay.md. Host only: no
// guest memory, no sockets, no clock. Nothing that arrives is trusted: a message
// is either complete and in range, or it is not one.
namespace wdc::netplay {
// Raise it with any change below or of what a race computes.
inline constexpr uint8_t protocol_version = 1;
inline constexpr int max_players = 8;
inline constexpr int ticks_per_second = 30;
inline constexpr size_t max_packet = 1200;      // fits every path without being split
inline constexpr size_t max_name = 20, max_extras = 96;
inline constexpr size_t join_bytes = 128;       // larger than any answer to it

// What one driver does in one simulation step.
struct Input {
    int8_t steering = 0;            // stick units, right positive, as it reaches the game's record
    uint8_t throttle = 0, brake = 0; // 255 is all the way
    uint8_t buttons = 0;
    bool operator==(const Input&) const = default;
};
enum Button : uint8_t { Reverse = 1, ShiftUp = 2, ShiftDown = 4, known_buttons = 7 };

struct Address {
    uint32_t ip = 0;                // IPv4, 127.0.0.1 is 0x7F000001
    uint16_t port = 0;
    bool operator==(const Address&) const = default;
};
std::string to_text(Address address);

enum class Class : uint8_t { Any, Gt2, Gt1 };
struct Settings {
    uint8_t track = 1;              // 1 to 58, as src/game_warp.h counts them
    uint8_t laps = 3;               // 1 to 20
    uint8_t weather = 0;            // as src/game_race_config.h
    uint8_t pace = 100;             // percent, of the computer's cars
    Class car_class = Class::Any;
    bool mirrored = false;
    bool contact = true;            // false: cars drive through each other
    bool computers = true;          // the computer drives the rest of the eight cars
    bool setups = true;             // players may bring the car setups of their garage
    bool operator==(const Settings&) const = default;
};
bool valid(const Settings& settings);
inline constexpr int first_gt1_car = 17, car_count = 35; // the ROM's order
inline bool allowed(Class which, int car) {
    return car >= 0 && car < car_count && (which == Class::Any || (car >= first_gt1_car) == (which == Class::Gt1));
}

// What a player brings. `extras` holds the driving aids and the car's setup, which
// only the game understands (src/game_netplay.cpp); it checks them itself.
struct Driver {
    std::string name;
    uint8_t car = 0, paint = 0;
    bool manual = false;
    std::vector<uint8_t> extras;
    bool operator==(const Driver&) const = default;
};
// A name as others may see it: printable, no more than max_name bytes, never empty.
std::string clean_name(std::string_view name);

enum class Phase : uint8_t { Lobby, Loading, Racing };
enum class Refusal : uint8_t { Full, Racing, Version, Build };
enum class Reason : uint8_t { None, Left, Silent, Removed, OutOfStep, HostClosed, NeverLoaded };

struct Seat {
    bool taken = false, ready = false, in_race = false;
    uint16_t ping = 0;              // ms, to the host and back
    Driver driver;
};
struct Lobby {
    uint32_t sequence = 0;
    Phase phase = Phase::Lobby;
    uint32_t race = 0, seed = 0;    // the race's number, 0 before the first one
    uint8_t roster = 0;             // a bit for each seat that is in that race
    Settings settings;
    std::array<Seat, max_players> seats;
};

enum class Kind : uint8_t { Join = 1, Accept, Refuse, Player, Lobby, Input, Frame, Bye, Punch };
struct Header { Kind kind; uint64_t token; };

struct Join { uint64_t nonce = 0; uint32_t build = 0; std::string name; };
struct Accept { uint64_t nonce = 0, token = 0; uint8_t seat = 0; };
struct Refuse { uint64_t nonce = 0; Refusal reason{}; };
struct Player {
    uint32_t sequence = 0;
    bool ready = false;
    uint32_t loaded = 0;            // the last race that it has loaded
    uint32_t left = 0;              // the last race that it has left again
    Driver driver;
};
// Milliseconds of each side's own clock, for the round trip.
struct Times { uint16_t sent = 0, echo = 0, held = 0; bool answers = false; };
struct Check { uint32_t tick = 0, sum = 0; };   // the state at the start of a tick
// The inputs of one seat from `first` on.
struct Stream { uint8_t seat = 0; uint32_t first = 0; std::vector<Input> inputs; };
struct InputPacket {                // client to host
    uint32_t race = 0, tick = 0;
    Times times;
    std::array<uint32_t, max_players> have{}; // ticks of each seat that it has
    Check check;
    std::vector<Stream> streams;    // none or its own
};
struct Drop { uint8_t seat = 0; Reason reason{}; uint32_t tick = 0; };
struct FramePacket {                // host to client
    uint32_t race = 0, tick = 0;
    Times times;
    uint32_t have = 0;              // of the client's own inputs
    std::vector<Drop> drops;        // seats the computer drives from a tick on
    std::vector<Stream> streams;
};
struct Bye { Reason reason{}; };

using Packet = std::vector<uint8_t>;
// The header of anything that is a message of this protocol, whatever its version.
struct Envelope { uint8_t version; Header header; };
std::optional<Envelope> envelope(std::span<const uint8_t> data);

Packet encode(uint64_t token, const Join&);
Packet encode(uint64_t token, const Accept&);
Packet encode(uint64_t token, const Refuse&);
Packet encode(uint64_t token, const Player&);
Packet encode(uint64_t token, const Lobby&);
Packet encode(uint64_t token, const InputPacket&);
Packet encode(uint64_t token, const FramePacket&);
Packet encode(uint64_t token, const Bye&);
Packet encode_punch();

bool decode(std::span<const uint8_t> data, Join&);
bool decode(std::span<const uint8_t> data, Accept&);
bool decode(std::span<const uint8_t> data, Refuse&);
bool decode(std::span<const uint8_t> data, Player&);
bool decode(std::span<const uint8_t> data, Lobby&);
bool decode(std::span<const uint8_t> data, InputPacket&);
bool decode(std::span<const uint8_t> data, FramePacket&);
bool decode(std::span<const uint8_t> data, Bye&);
}
