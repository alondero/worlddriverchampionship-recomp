#include "race_hub.h"
#include "miniz.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>

namespace wdc::hub {
namespace {
std::atomic<uint64_t> open_now{0};
constexpr uint64_t known = uint64_t{1} << 63;

// Big-endian words of a file, 0 outside it.
struct Bytes {
    std::span<const uint8_t> bytes;
    uint32_t word(size_t at) const {
        if (at > bytes.size() || bytes.size() - at < 4) return 0;
        return uint32_t(bytes[at]) << 24 | uint32_t(bytes[at + 1]) << 16 | uint32_t(bytes[at + 2]) << 8 | bytes[at + 3];
    }
    uint32_t half(size_t at) const { return word(at) >> 16; }
    float real(size_t at) const { return std::bit_cast<float>(word(at)); }
};
// A packed file: its size, the size of what it holds, then blocks of zlib data at even
// places, each after its length. See cartridge_unpack_file in src/game_cartridge.cpp.
std::vector<uint8_t> unpack(const Bytes& rom, size_t at) {
    constexpr uint32_t most = 1 << 20;
    const uint32_t packed = rom.word(at), size = rom.word(at + 4);
    if (packed < 8 || packed > most || size == 0 || size > most || at > rom.bytes.size() || rom.bytes.size() - at < packed) return {};
    std::vector<uint8_t> out(size);
    size_t filled = 0, place = at + 8;
    const size_t end = at + packed;
    while (filled < size) {
        place = (place + 1) & ~size_t{1};
        const uint32_t length = rom.word(place);
        place += 4;
        if (length == 0 || place >= end || end - place < length) return {};
        mz_ulong room = mz_ulong(size - filled);
        if (mz_uncompress(out.data() + filled, &room, rom.bytes.data() + place, length) != MZ_OK || room == 0) return {};
        filled += room;
        place += length;
    }
    return out;
}
}

namespace {
// The list of races begins with Hawaii, the ROM's track 1. The others are in order.
int swapped(int venue) { return venue == 0 ? 1 : venue == 1 ? 0 : venue; }
}
int layouts(int venue) { return venue < 0 || venue >= venues ? 0 : venue == venues - 1 ? 2 : 3; }
std::optional<int> number(Course c) {
    if (c.layout < 0 || c.layout >= layouts(c.venue)) return std::nullopt;
    return swapped(c.venue) * 6 + (c.reversed ? layouts(c.venue) : 0) + c.layout + 1;
}
std::optional<Course> course(int number) {
    if (number < 1 || number > courses) return std::nullopt;
    const int venue = (number - 1) / 6, place = (number - 1) % 6, ways = layouts(venue);
    return Course{swapped(venue), place % ways, place >= ways};
}

Problem check(const Choice& c, uint64_t open) {
    if (!number(c.course)) return Problem::Course;
    if (c.car < 0 || c.car >= cars) return Problem::Car;
    if (!(open >> c.car & 1)) return Problem::Locked;
    if (std::find(modes.begin(), modes.end(), c.mode) == modes.end()) return Problem::Mode;
    const int least = c.mode == warp::Mode::Arcade ? 2 : 1, most = c.mode == warp::Mode::Arcade ? 5 : c.mode == warp::Mode::TimeAttack ? 20 : 0;
    if (c.laps != 0 && (c.laps < least || c.laps > most)) return Problem::Laps;
    return Problem::None;
}
std::optional<warp::Request> request(const Choice& c, uint64_t open) {
    if (check(c, open) != Problem::None) return std::nullopt;
    return warp::Request{*number(c.course), c.car, c.mode, c.laps, c.gearbox};
}

void publish_open_cars(uint64_t open) { open_now.store(open | known, std::memory_order_relaxed); }
std::optional<uint64_t> open_cars() {
    const uint64_t open = open_now.load(std::memory_order_relaxed);
    return open & known ? std::optional(open & ~known) : std::nullopt;
}

// Where the ROM keeps its courses: career_tracks says which track and layout a
// course is, track_records where the track's shared data is packed. In that data
// lies the group of road pieces, with the numbers of those each layout uses, and
// behind it in the cartridge one packed file for each piece. The offsets are
// those of src/game_track.h, before the game turns them into pointers.
Line line(std::span<const uint8_t> bytes, int number) {
    constexpr size_t tracks = 0x97134, track_bytes = 0x50, track = 0x0, layout = 0x10;
    constexpr size_t records = 0x91550, record_bytes = 0x44, record_rom = 0x14;
    constexpr size_t road = 0x4C, lists = 0x8, files = 0x18, file_bytes = 12, file_object = 8;
    constexpr size_t segments = 0x08, piece_length = 0x0C, nodes = 0x28, node_bytes = 0x18;
    constexpr uint32_t most_pieces = 512, most_segments = 256;
    const Bytes rom{bytes};
    Line result;
    if (number < 1 || number > courses) return result;
    const size_t info = tracks + size_t(number - 1) * track_bytes;
    const uint32_t which = rom.word(info + track), way = rom.word(info + layout);
    if (which >= uint32_t(venues) || way > 2) return result;
    const size_t packed = rom.word(records + which * record_bytes + record_rom);
    const auto held = unpack(rom, packed);
    const Bytes shared{held};
    const size_t behind = packed + ((rom.word(packed) + 1) & ~1u);
    const size_t list = shared.word(shared.word(road + lists) + size_t{way} * 4);
    const uint32_t count = shared.word(list);
    const size_t numbers = shared.word(list + 4), table = shared.word(road + files);
    if (held.empty() || count == 0 || count > most_pieces) return result;
    for (uint32_t i = 0; i < count; ++i) {
        const size_t file = table + size_t{shared.half(numbers + i * 2)} * file_bytes;
        const auto piece_held = unpack(rom, behind + shared.word(file));
        const Bytes piece{piece_held};
        const size_t object = shared.word(file + file_object);
        const uint32_t nodes_here = piece.word(object + segments);
        if (piece_held.empty() || nodes_here > most_segments) return {};
        result.length += piece.real(object + piece_length);
        for (uint32_t n = 0; n < nodes_here; ++n) {
            const Point point{piece.real(object + nodes + n * node_bytes), piece.real(object + nodes + n * node_bytes + 4)};
            if (!std::isfinite(point.x) || !std::isfinite(point.y)) return {};
            if (result.points.empty() || std::hypot(point.x - result.points.back().x, point.y - result.points.back().y) > 3.0f) result.points.push_back(point);
        }
    }
    return result.points.size() >= 3 && std::isfinite(result.length) ? result : Line{};
}
}
