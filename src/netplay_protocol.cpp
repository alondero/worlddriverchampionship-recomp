#include "netplay_protocol.h"
#include "game_race_config.h"
#include <algorithm>
#include <cstdio>
#include <span>

namespace wdc::netplay {
namespace {
constexpr uint32_t magic = 0x57444E50; // "WDNP"
constexpr size_t header_bytes = 14;
// No message holds more: a race never runs further ahead of anybody, src/netplay_rollback.h.
constexpr size_t max_stream = 64;

// Big-endian, no padding.
class Writer {
public:
    Writer(Kind kind, uint64_t token) { u32(magic); u8(protocol_version); u8(uint8_t(kind)); u64(token); }
    void u8(uint8_t value) { out.push_back(value); }
    void flag(bool value) { u8(value); }
    void u16(uint16_t value) { u8(uint8_t(value >> 8)); u8(uint8_t(value)); }
    void u32(uint32_t value) { u16(uint16_t(value >> 16)); u16(uint16_t(value)); }
    void u64(uint64_t value) { u32(uint32_t(value >> 32)); u32(uint32_t(value)); }
    template <typename Bytes> void bytes(const Bytes& value, size_t most) {
        const size_t size = std::min(value.size(), most);
        u8(uint8_t(size));
        for (size_t i = 0; i < size; ++i) u8(uint8_t(value[i]));
    }
    Packet out;
};
class Reader {
public:
    Reader(std::span<const uint8_t> data, Kind kind) : in(data) {
        const auto found = envelope(data);
        if (!found || found->version != protocol_version || found->header.kind != kind) failed = true;
        else in = in.subspan(header_bytes);
    }
    uint8_t u8() {
        if (in.empty()) { failed = true; return 0; }
        const uint8_t value = in.front();
        in = in.subspan(1);
        return value;
    }
    bool flag() { return bounded(1) != 0; }
    uint16_t u16() { const uint16_t high = u8(); return uint16_t(high << 8 | u8()); }
    uint32_t u32() { const uint32_t high = u16(); return high << 16 | u16(); }
    uint64_t u64() { const uint64_t high = u32(); return high << 32 | u32(); }
    uint8_t bounded(uint8_t most) {
        const uint8_t value = u8();
        if (value > most) failed = true;
        return failed ? 0 : value;
    }
    template <typename Bytes> void bytes(Bytes& value, size_t most) {
        const size_t size = u8();
        if (size > most || size > in.size()) { failed = true; return; }
        value.assign(in.begin(), in.begin() + std::ptrdiff_t(size));
        in = in.subspan(size);
    }
    void skip_rest() { in = {}; }
    bool done() const { return !failed && in.empty(); }
    bool failed = false;
private:
    std::span<const uint8_t> in;
};

void write(Writer& out, const Driver& driver) {
    out.bytes(driver.name, max_name);
    out.u8(driver.car);
    out.u8(driver.paint);
    out.flag(driver.manual);
    out.bytes(driver.extras, max_extras);
}
void read(Reader& in, Driver& driver) {
    in.bytes(driver.name, max_name);
    driver.name = clean_name(driver.name);
    driver.car = in.bounded(car_count - 1);
    driver.paint = in.bounded(5);
    driver.manual = in.flag();
    in.bytes(driver.extras, max_extras);
}
void write(Writer& out, const Times& times) { out.u16(times.sent); out.u16(times.echo); out.u16(times.held); out.flag(times.answers); }
void read(Reader& in, Times& times) { times.sent = in.u16(); times.echo = in.u16(); times.held = in.u16(); times.answers = in.flag(); }
void write(Writer& out, const Check& check) { out.u32(check.tick); out.u32(check.sum); }
void read(Reader& in, Check& check) { check.tick = in.u32(); check.sum = in.u32(); }

// A run of equal inputs takes five bytes, whatever its length.
void write(Writer& out, const std::vector<Stream>& streams) {
    const size_t most = std::min(streams.size(), size_t(max_players)); // no more than read() takes
    out.u8(uint8_t(most));
    for (const auto& stream : std::span(streams).first(most)) {
        const size_t count = std::min(stream.inputs.size(), max_stream);
        out.u8(stream.seat);
        out.u32(stream.first);
        out.u8(uint8_t(count));
        for (size_t i = 0; i < count;) {
            size_t same = 1;
            while (i + same < count && stream.inputs[i + same] == stream.inputs[i]) ++same;
            const auto& input = stream.inputs[i];
            out.u8(uint8_t(same));
            out.u8(uint8_t(input.steering));
            out.u8(input.throttle);
            out.u8(input.brake);
            out.u8(input.buttons);
            i += same;
        }
    }
}
void read(Reader& in, std::vector<Stream>& streams) {
    streams.clear();
    const size_t count = in.bounded(max_players);
    for (size_t i = 0; i < count && !in.failed; ++i) {
        Stream stream;
        stream.seat = in.bounded(max_players - 1);
        stream.first = in.u32();
        const size_t ticks = in.bounded(max_stream);
        while (stream.inputs.size() < ticks && !in.failed) {
            const size_t same = in.u8();
            Input input;
            input.steering = int8_t(in.u8());
            input.throttle = in.u8();
            input.brake = in.u8();
            input.buttons = in.bounded(known_buttons);
            if (same == 0 || same > ticks - stream.inputs.size()) in.failed = true;
            else stream.inputs.insert(stream.inputs.end(), same, input);
        }
        streams.push_back(std::move(stream));
    }
}
}

std::string to_text(Address a) {
    char text[32];
    std::snprintf(text, sizeof text, "%u.%u.%u.%u:%u", a.ip >> 24, a.ip >> 16 & 255, a.ip >> 8 & 255, a.ip & 255, unsigned(a.port));
    return text;
}
bool valid(const Settings& s) {
    return s.track >= 1 && s.track <= 58 && s.laps >= 1 && s.laps <= 20 && s.weather <= race_config::rain_by_night && s.pace >= 70 && s.pace <= 130 &&
        s.car_class <= Class::Gt1;
}
std::string clean_name(std::string_view name) {
    std::string clean;
    for (size_t i = 0; i < name.size();) {
        // Whole UTF-8 characters, without the control ones and what a page would take for markup.
        const auto lead = uint8_t(name[i]);
        const size_t size = lead < 0x80 ? 1 : lead >= 0xC2 && lead < 0xE0 ? 2 : lead >= 0xE0 && lead < 0xF0 ? 3 : 0;
        bool good = size != 0 && i + size <= name.size() && lead >= 0x20 && lead != 0x7F && lead != '<' && lead != '>' && lead != '&';
        for (size_t at = 1; good && at < size; ++at) good = (uint8_t(name[i + at]) & 0xC0) == 0x80;
        if (good && size == 2 && lead == 0xC2 && uint8_t(name[i + 1]) < 0xA0) good = false;  // C1 controls
        if (good && size == 3 && lead == 0xE2 && uint8_t(name[i + 1]) == 0x80) good = false; // marks that turn text around
        if (good && clean.size() + size > max_name) break;
        if (good && !(lead == ' ' && (clean.empty() || clean.back() == ' '))) clean.append(name, i, size);
        i += good ? size : 1;
    }
    while (!clean.empty() && clean.back() == ' ') clean.pop_back();
    return clean.empty() ? "Driver" : clean;
}

std::optional<Envelope> envelope(std::span<const uint8_t> data) {
    if (data.size() < header_bytes || data.size() > max_packet) return std::nullopt;
    const auto word = [&](size_t at) { return uint32_t(data[at]) << 24 | uint32_t(data[at + 1]) << 16 | uint32_t(data[at + 2]) << 8 | data[at + 3]; };
    if (word(0) != magic || data[5] < uint8_t(Kind::Join) || data[5] > uint8_t(Kind::Punch)) return std::nullopt;
    return Envelope{data[4], {Kind(data[5]), uint64_t(word(6)) << 32 | word(10)}};
}

Packet encode(uint64_t token, const Join& join) {
    Writer out(Kind::Join, token);
    out.u64(join.nonce);
    out.u32(join.build);
    out.bytes(join.name, max_name);
    out.out.resize(join_bytes);
    return out.out;
}
bool decode(std::span<const uint8_t> data, Join& join) {
    if (data.size() != join_bytes) return false;
    Reader in(data, Kind::Join);
    join.nonce = in.u64();
    join.build = in.u32();
    in.bytes(join.name, max_name);
    join.name = clean_name(join.name);
    in.skip_rest();
    return in.done();
}
Packet encode(uint64_t token, const Accept& accept) {
    Writer out(Kind::Accept, token);
    out.u64(accept.nonce);
    out.u64(accept.token);
    out.u8(accept.seat);
    return out.out;
}
bool decode(std::span<const uint8_t> data, Accept& accept) {
    Reader in(data, Kind::Accept);
    accept.nonce = in.u64();
    accept.token = in.u64();
    accept.seat = in.bounded(max_players - 1);
    return in.done() && accept.seat != 0;
}
Packet encode(uint64_t token, const Refuse& refuse) {
    Writer out(Kind::Refuse, token);
    out.u64(refuse.nonce);
    out.u8(uint8_t(refuse.reason));
    return out.out;
}
bool decode(std::span<const uint8_t> data, Refuse& refuse) {
    // A host of another version says so in its own words, of which this much stays the same.
    const auto found = envelope(data);
    if (found && found->header.kind == Kind::Refuse && found->version != protocol_version && data.size() >= header_bytes + 8) {
        refuse.nonce = 0;
        for (size_t i = 0; i < 8; ++i) refuse.nonce = refuse.nonce << 8 | data[header_bytes + i];
        refuse.reason = Refusal::Version;
        return true;
    }
    Reader in(data, Kind::Refuse);
    refuse.nonce = in.u64();
    refuse.reason = Refusal(in.bounded(uint8_t(Refusal::Build)));
    return in.done();
}
Packet encode(uint64_t token, const Player& player) {
    Writer out(Kind::Player, token);
    out.u32(player.sequence);
    out.flag(player.ready);
    out.u32(player.loaded);
    out.u32(player.left);
    write(out, player.driver);
    return out.out;
}
bool decode(std::span<const uint8_t> data, Player& player) {
    Reader in(data, Kind::Player);
    player.sequence = in.u32();
    player.ready = in.flag();
    player.loaded = in.u32();
    player.left = in.u32();
    read(in, player.driver);
    return in.done();
}
Packet encode(uint64_t token, const Lobby& lobby) {
    Writer out(Kind::Lobby, token);
    out.u32(lobby.sequence);
    out.u8(uint8_t(lobby.phase));
    out.u32(lobby.race);
    out.u32(lobby.seed);
    out.u8(lobby.roster);
    const auto& s = lobby.settings;
    for (const uint8_t value : {s.track, s.laps, s.weather, s.pace, uint8_t(s.car_class)}) out.u8(value);
    for (const bool value : {s.mirrored, s.contact, s.computers, s.setups}) out.flag(value);
    for (const auto& seat : lobby.seats) {
        out.flag(seat.taken);
        if (!seat.taken) continue;
        out.flag(seat.ready);
        out.flag(seat.in_race);
        out.u16(seat.ping);
        write(out, seat.driver);
    }
    return out.out;
}
bool decode(std::span<const uint8_t> data, Lobby& lobby) {
    Reader in(data, Kind::Lobby);
    lobby.sequence = in.u32();
    lobby.phase = Phase(in.bounded(uint8_t(Phase::Racing)));
    lobby.race = in.u32();
    lobby.seed = in.u32();
    lobby.roster = in.u8();
    auto& s = lobby.settings;
    for (uint8_t* value : {&s.track, &s.laps, &s.weather, &s.pace}) *value = in.u8();
    s.car_class = Class(in.bounded(uint8_t(Class::Gt1)));
    for (bool* value : {&s.mirrored, &s.contact, &s.computers, &s.setups}) *value = in.flag();
    for (auto& seat : lobby.seats) {
        seat = {};
        seat.taken = in.flag();
        if (!seat.taken) continue;
        seat.ready = in.flag();
        seat.in_race = in.flag();
        seat.ping = in.u16();
        read(in, seat.driver);
    }
    return in.done() && valid(s);
}
Packet encode(uint64_t token, const InputPacket& packet) {
    Writer out(Kind::Input, token);
    out.u32(packet.race);
    out.u32(packet.tick);
    write(out, packet.times);
    for (const uint32_t have : packet.have) out.u32(have);
    write(out, packet.check);
    write(out, packet.streams);
    return out.out;
}
bool decode(std::span<const uint8_t> data, InputPacket& packet) {
    Reader in(data, Kind::Input);
    packet.race = in.u32();
    packet.tick = in.u32();
    read(in, packet.times);
    for (uint32_t& have : packet.have) have = in.u32();
    read(in, packet.check);
    read(in, packet.streams);
    return in.done() && packet.streams.size() <= 1;
}
Packet encode(uint64_t token, const FramePacket& packet) {
    Writer out(Kind::Frame, token);
    out.u32(packet.race);
    out.u32(packet.tick);
    write(out, packet.times);
    out.u32(packet.have);
    const size_t drops = std::min(packet.drops.size(), size_t(max_players));
    out.u8(uint8_t(drops));
    for (const auto& drop : std::span(packet.drops).first(drops)) { out.u8(drop.seat); out.u8(uint8_t(drop.reason)); out.u32(drop.tick); }
    write(out, packet.streams);
    return out.out;
}
bool decode(std::span<const uint8_t> data, FramePacket& packet) {
    Reader in(data, Kind::Frame);
    packet.race = in.u32();
    packet.tick = in.u32();
    read(in, packet.times);
    packet.have = in.u32();
    packet.drops.clear();
    const size_t drops = in.bounded(max_players);
    for (size_t i = 0; i < drops && !in.failed; ++i) {
        Drop drop;
        drop.seat = in.bounded(max_players - 1);
        drop.reason = Reason(in.bounded(uint8_t(Reason::NeverLoaded)));
        drop.tick = in.u32();
        packet.drops.push_back(drop);
    }
    read(in, packet.streams);
    return in.done();
}
Packet encode(uint64_t token, const Bye& bye) {
    Writer out(Kind::Bye, token);
    out.u8(uint8_t(bye.reason));
    return out.out;
}
bool decode(std::span<const uint8_t> data, Bye& bye) {
    Reader in(data, Kind::Bye);
    bye.reason = Reason(in.bounded(uint8_t(Reason::NeverLoaded)));
    return in.done();
}
Packet encode_punch() { return Writer(Kind::Punch, 0).out; }
}
