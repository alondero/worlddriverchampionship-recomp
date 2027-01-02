// The native BOSS (src/boss_native.cpp) against the translated microcode, byte
// for byte. Both run the same task through the device in src/boss_rsp.cpp; the
// RDP ranges, the signals, guest RAM at each of them, the RSP's data memory
// and the number of status reads must be equal.
//
// The tasks are made up here from random commands of each kind, with values
// that saturate, clamp, degenerate and mirror. Given a directory, real tasks
// recorded with WDC_BOSS_CAPTURE are replayed too.
//
//   wdc_boss_native_diff_tests [captures] [tasks of each kind] [seed]

#include "boss_capture.h"
#include "boss_native.h"
#include "boss_rsp.h"
#include "librecomp/rsp.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <vector>

extern void rsp_write_cop0(uint32_t reg, uint32_t value);

namespace capture = wdc::boss_capture;
using wdc::boss_native::Kernels;
using wdc::rsp::Backend;

extern "C" [[noreturn]] void wdc_unimplemented(const char* name) {
    std::fprintf(stderr, "unexpected unsupported operation: %s\n", name);
    std::exit(1);
}

namespace {
constexpr uint32_t host_ram = 0x1000000; // what 24-bit addresses can reach
constexpr uint32_t used_ram = 0x80000;   // what the made-up tasks use

struct Random {
    uint64_t state;
    uint32_t next() {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return uint32_t(state * 0x2545F4914F6CDD1Dull >> 32);
    }
    uint32_t below(uint32_t limit) { return next() % limit; }
    bool one_in(uint32_t count) { return below(count) == 0; }
    int32_t between(int32_t least, int32_t most) { return least + int32_t(below(uint32_t(most - least + 1))); }
    template <typename T> T of(std::initializer_list<T> values) { return values.begin()[below(uint32_t(values.size()))]; }
    // 16 bits that are often small, often at an end of the range.
    int32_t half() {
        switch (below(6)) {
        case 0: return int16_t(next());
        case 1: return of({0, 1, -1, 2, 0x7FFF, 0x7FFE, -0x8000, -0x7FFF, 0x4000, -0x4000});
        case 2: return between(-4, 4);
        case 3: return between(-300, 300);
        default: return int16_t(next()) >> below(12);
        }
    }
    uint32_t word() {
        switch (below(5)) {
        case 0: return next();
        case 1: return of<uint32_t>({0, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0x8000, 0xFFFF8000, 0x10000, 0xFFFF0000, 0xFFFF});
        default: return uint32_t(int32_t(next()) >> below(31));
        }
    }
};

// A task and its memory, as it is before the task.
struct Case {
    capture::Capture capture;
    uint32_t sig0_after = 0;
    void put(uint32_t at, uint32_t value) { std::memcpy(capture.rdram.data() + at, &value, 4); }
    void put_half(uint32_t at, int32_t value) {
        const auto stored = int16_t(value);
        std::memcpy(capture.rdram.data() + (at ^ 2), &stored, 2);
    }
};

// The last RDP command of a made-up picture.
constexpr uint32_t last_command = 0xFC5757FC;

// What a task did, in order.
struct Outcome {
    uint32_t ranges = 0, sig0_after = 0; // ranges until the CPU publishes the scene list; 0: a capture's reads tell
    std::vector<uint8_t>* ram = nullptr;
    uint32_t ram_bytes = 0;
    bool hash_ram = false;
    std::vector<uint32_t> events; // ranges and status writes, each with the state of RAM
    std::vector<uint8_t> commands;
    uint32_t checksum() const {
        if (!hash_ram) return 0;
        uint64_t sum = 0;
        for (uint32_t i = 0; i < ram_bytes; i += 8) {
            uint64_t part;
            std::memcpy(&part, ram->data() + i, 8);
            sum = (sum ^ part) * 0x9E3779B97F4A7C15ull;
            sum ^= sum >> 29;
        }
        return uint32_t(sum >> 32);
    }
};
void take_range(void* context, uint8_t* memory, uint32_t start, uint32_t end) {
    auto& outcome = *static_cast<Outcome*>(context);
    outcome.events.insert(outcome.events.end(), {1, start, end, uint32_t(memory == dmem)});
    outcome.commands.insert(outcome.commands.end(), memory + start, memory + end);
    uint32_t first;
    std::memcpy(&first, memory + start, 4);
    if (outcome.sig0_after != 0 && (++outcome.ranges == outcome.sig0_after || (first == last_command && outcome.ranges < outcome.sig0_after)))
        rsp_write_cop0(4, 0x400);
}
void take_status(void* context, uint32_t value) {
    auto& outcome = *static_cast<Outcome*>(context);
    outcome.events.insert(outcome.events.end(), {2, value, outcome.checksum()});
}

// The data memory that a later command can read. The rest is where the
// microcode builds its commands, which the native BOSS does elsewhere.
constexpr struct { uint32_t from, to; } compared_memory[] = {{0x000, 0x900}, {0x904, 0x908}, {0x940, 0x942}, {0x948, 0x94C}, {0xC1C, 0xC20}};

struct Pair {
    std::vector<uint8_t> translated = std::vector<uint8_t>(host_ram), native = std::vector<uint8_t>(host_ram);
};

size_t first_difference(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, size_t size) {
    for (size_t i = 0; i < size; ++i)
        if (a[i ^ 3] != b[i ^ 3]) return i;
    return size;
}

// Runs the case both ways. Returns what differs, or nothing.
std::string differs(const Case& task, Pair& memory, uint32_t ram_bytes, bool hash_ram) {
    Outcome outcomes[2];
    std::vector<uint8_t> data[2];
    wdc::rsp::ReplayResult results[2];
    for (int i = 0; i < 2; ++i) {
        auto& ram = i == 0 ? memory.translated : memory.native;
        std::memcpy(ram.data(), task.capture.rdram.data(), ram_bytes);
        outcomes[i].ram = &ram;
        outcomes[i].ram_bytes = ram_bytes;
        outcomes[i].hash_ram = hash_ram;
        outcomes[i].sig0_after = task.sig0_after;
        results[i] = wdc::rsp::replay(task.capture, ram.data(), take_range, &outcomes[i], i == 0 ? Backend::Translated : Backend::Native, take_status);
        data[i].assign(dmem, dmem + 0x1000);
    }
    char text[160];
    if (!results[0].finished) return "the translated BOSS did not finish";
    if (!results[1].finished) return "the native BOSS did not finish";
    if (!results[1].native) return "the native BOSS did not take the task";
    if (outcomes[0].commands != outcomes[1].commands) {
        const auto& [a, b] = std::pair{outcomes[0].commands, outcomes[1].commands};
        size_t at = 0;
        while (at < a.size() && at < b.size() && a[at ^ 3] == b[at ^ 3]) ++at;
        std::snprintf(text, sizeof(text), "RDP commands differ from byte %zx of %zx and %zx", at, a.size(), b.size());
        return text;
    }
    for (const auto& [from, to] : compared_memory)
        for (uint32_t i = from; i < to; ++i)
            if (data[0][i ^ 3] != data[1][i ^ 3]) {
                std::snprintf(text, sizeof(text), "data memory differs at %03x: %02x and %02x", i, data[0][i ^ 3], data[1][i ^ 3]);
                return text;
            }
    if (const size_t at = first_difference(memory.translated, memory.native, ram_bytes); at != ram_bytes) {
        std::snprintf(text, sizeof(text), "guest RAM differs at %06zx", at);
        return text;
    }
    if (outcomes[0].events != outcomes[1].events) return "ranges, signals or guest RAM at a signal differ";
    if (results[0].reads_consumed != results[1].reads_consumed || results[0].extra_reads != results[1].extra_reads)
        return "the status was not read at the same points";
    return {};
}

// BOSS's data block: constants, and the addresses of its commands, which are
// also in aspMain.us.toml.
std::vector<uint8_t> boss_data() {
    std::vector<uint8_t> data(0x1000);
    const auto halves = [&](uint32_t at, std::initializer_list<uint16_t> values) {
        for (uint16_t value : values) {
            std::memcpy(data.data() + (at ^ 2), &value, 2);
            at += 2;
        }
    };
    halves(0x920, {1, 1, 2, 2, 3, 3, 4, 4, 1, 0x7FFF, 0x40, 0x200, 0x8000, 8, 0x4000, 0xFFF8, 0, 0, 0x10, 0x1000});
    halves(0x960, {0x8000, 0x400, 0x200, 0x7FFF, 0x571D, 0x3A0C, 0x400, 0x400});
    halves(0xBB0, {0x11E8, 0x11AC, 0x11EC, 0x1210, 0x1218, 0x1258, 0x12FC, 0x1610, 0x17F4, 0x1FBC, 0x1444, 0x1444, 0x1570, 0x1188, 0x1BF0, 0x1CD4,
                      0, 0x1CF0, 0x1D20, 0x1BCC});
    for (uint32_t kind = 0xE0; kind <= 0xFF; ++kind) halves(0xA1E + kind * 2, {0x17DC});
    halves(0xA1E + 0xDD * 2, {0x1790, 0x17EC, 0x1664, 0x17DC, 0x16F8, 0x1758, 0x1720});
    halves(0xA1E + 0xEF * 2, {0x17A4});
    halves(0xA1E + 0xF1 * 2, {0x1704});
    halves(0xC1E, {0x0E00});
    halves(0xEE0, {0xFF, 0xFFFC, 0x1810, 0x180C, 0x18F8, 0x180C, 0x18E4, 0x180C, 0x180C, 0x180C});
    halves(0xF00, {0x10F8});
    return data;
}

// Makes the lists of a task. RAM is divided into places that do not overlap:
// the RSP writes only to the ring and to `results`.
constexpr uint32_t frame_list = 0x1000, scene_list = 0x8000, rdp_lists = 0x10000, packets = 0x18000, sources = 0x30000,
    results = 0x40000, ring = 0x60000;

class Builder {
public:
    Builder(Random& random, Case& task) : random(random), task(task) {}

    void scene(uint32_t first, uint32_t second) { add(scene_at, first, second); }
    void frame(uint32_t first, uint32_t second) { add(frame_at, first, second); }
    uint32_t source(uint32_t bytes) { return take(source_at, bytes, sources, results); }
    uint32_t result(uint32_t bytes) { return take(result_at, bytes, results, ring); }
    // What fills the data memory of the next commands.
    void load(uint32_t to, uint32_t from, uint32_t bytes) { scene(0x04000000 | ((bytes - 1) & 0x7FF) << 12 | to, from); }
    void store(uint32_t to, uint32_t from, uint32_t bytes) { scene(0x04800000 | ((bytes - 1) & 0x7FF) << 12 | from, to); }

    uint32_t matrix() {
        const uint32_t at = source(0x40);
        const uint32_t kind = random.below(4);
        for (uint32_t i = 0; i < 16; ++i) {
            uint32_t value = random.word();
            if (kind == 1) value = uint32_t(random.between(-0x10000, 0x10000)); // a rotation's range
            if (kind == 2 && i >= 12) value = uint32_t(random.between(-2000, 2000)) << 12;
            if (kind == 3) value = uint32_t(int32_t(random.next()) >> random.between(4, 20));
            task.put_half(at + i * 2, int32_t(value) >> 16);
            task.put_half(at + 32 + i * 2, int32_t(value));
        }
        return at;
    }

    void view() {
        const uint32_t at = source(16);
        const bool mirrored = random.one_in(3), wild = random.one_in(4);
        const int32_t width = random.between(1, 640), height = random.between(1, 480);
        const int32_t values[8] = {mirrored ? -width * 2 : width * 2, height * -2, 0x1FF, random.of({0x55, 0, 0x7FFF, -1, 300}), width * 2, height * 2, 0x1FF,
            random.of({0, -128, 127, 1000, -0x8000})};
        for (uint32_t i = 0; i < 8; ++i) task.put_half(at + i * 2, wild ? random.half() : values[i]);
        load(0, at, 16);
        scene(0x06000010, random.one_in(3) ? random.next() : uint32_t(random.between(1, 2000)));
        const uint32_t fog = source(0x100);
        for (uint32_t i = 0; i < 0x100; i += 4) task.put(fog + i, random.next());
        load(0x730, fog, 0x100);
    }
    void transform() {
        static constexpr uint32_t places[] = {0x830, 0x870, 0x8B0};
        if (random.one_in(2)) load(places[random.below(3)], matrix(), 0x40);
        if (random.one_in(2)) scene(0x0A000000 | places[random.below(3)], places[random.below(3)] << 16 | places[random.below(3)]);
        if (random.one_in(8)) scene(0x08000000, places[random.below(3)]);
        const uint32_t count = random.one_in(3) ? uint32_t(random.between(1, 0x68)) : uint32_t(random.between(1, 12));
        const uint32_t from = source(count * 6 + 8), bytes = (count * 6 + 7) & ~7u;
        for (uint32_t i = 0; i < bytes; i += 2) task.put_half(from + i, random.half());
        load(0x440, from, bytes);
        scene(0x0C000000 | places[random.below(3)], (count - 1) << 24 | 0x440 << 12 | 0x30);
        const uint32_t skipped = count > 4 ? random.below(4) : 0;
        store(result((count - skipped) * 16), 0x30 + skipped * 16, (count - skipped) * 16);
        if (random.one_in(2)) scene(0x12000000, 0);
    }
    void reflections() {
        const uint32_t count = uint32_t(random.between(1, 3)); // lights after the first
        const uint32_t at = source(0x80);
        for (uint32_t i = 0; i < 0x80; i += 4) task.put(at + i, random.next());
        load(0x630, at, 0x80);
        if (random.one_in(2)) load(0x830, matrix(), 0x40);
        scene(0x18000830, count << 12 | 0x630);
        for (uint32_t batches = random.below(3) + 1; batches != 0; --batches) {
            const uint32_t normals = uint32_t(random.between(1, 0x80)), from = source(normals * 3 + 8);
            for (uint32_t i = 0; i < normals * 3; i += 4) task.put(from + i, random.one_in(4) ? random.of<uint32_t>({0x80808080, 0x7F7F7F7F, 0}) : random.next());
            load(0x30, from, (normals * 3 + 7) & ~7u);
            scene(0x14020030, (normals - 1) << 24 | 0x230 << 12 | 0x430);
            store(result(normals * 4), 0x430, (normals * 4 + 7) & ~7u);
        }
    }
    void audio(bool in_scene) {
        const auto add = [&](uint32_t first, uint32_t second) { in_scene ? scene(first, second) : frame(first, second); };
        add(0x06000010, 0xC20);
        add(0x1E000000, 0);
        for (uint32_t voices = random.below(4) + 1; voices != 0; --voices) {
            const uint32_t book = source(0x80), state = result(8), frames = uint32_t(random.between(1, 30)), data = source(frames * 9 + 32);
            for (uint32_t i = 0; i < 0x80; i += 2) task.put_half(book + i, random.one_in(4) ? random.half() : random.between(-4000, 4000));
            for (uint32_t i = 0; i < 8; i += 2) task.put_half(state + i, random.half());
            for (uint32_t i = 0; i < frames * 9 + 32; i += 4) task.put(data + i, random.one_in(3) ? random.next() & 0x33FFFFFF : random.next());
            add(0x22000000 | book, state);
            add(0x06000904, random.next() & (random.one_in(2) ? 0x3FFF3FFF : 0xFFFFFFFF));
            if (random.one_in(4)) add(0x06000000, 0);
            add(0x24000000 | random.below(8) << 12 | frames * 9, data);
            add(0x26000000 | (0x30 + random.below(frames * 16) * 2 & ~3u), state);
            const uint32_t samples = random.below(32) * 4, rate = random.one_in(4) ? random.below(0x80000) : random.below(0x20000);
            add(0x06000010, 0xC20 + (128 - samples) / 4 * 16 / 4 * random.below(2));
            add(0x1C000000 | rate, samples << 24 | random.below(0x20 << 16));
        }
        const uint32_t to = result(0x200);
        add(0x04800000 | 0x1FF << 12 | 0xC20, to);
    }

    // An RDP list of commands that the game uses, and others that pass through.
    uint32_t rdp_list() {
        const uint32_t start = rdp_at;
        for (uint32_t count = random.one_in(8) ? random.below(90) : random.below(8); count != 0; --count) {
            const uint32_t kind = random.of<uint32_t>({0xE1, 0xF1, 0xE2, 0xE3, 0xDD, 0xEF, 0xDE, 0xE7, 0xFC, 0xFD, 0xE0, 0xE4, 0xFF});
            add(rdp_at, kind << 24 | (random.next() & 0xFFFFFF), random.one_in(3) ? random.word() : random.next());
        }
        add(rdp_at, 0xDF000000, 0);
        return start;
    }
    // A bucket of linked packets. Returns the link that starts it.
    uint32_t bucket() {
        if (random.one_in(5)) return random.one_in(2) ? 0 : 0x10000000;
        const uint32_t count = random.below(6) + 1;
        uint32_t next = random.one_in(2) ? 0x10000000 : 0;
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t at = take(packet_at, 0x50, packets, sources);
            const uint32_t kind = random.one_in(8) ? random.below(8) : random.of<uint32_t>({0, 2, 2, 4, 4});
            task.put(at, next);
            for (uint32_t list = 0; list < 3; ++list) task.put(at + 4 + list * 4, random.one_in(3) ? 0 : lists[random.below(lists.size())]);
            const uint32_t shape = random.below(6);
            const int32_t x = random.between(-200, 1400), y = random.between(-200, 1100), size = random.of({2, 8, 60, 900});
            for (uint32_t corner = 0; corner < 4; ++corner) {
                const uint32_t vertex = at + 0x10 + corner * 0x10;
                const bool wild = shape == 0;
                task.put_half(vertex, wild ? random.half() : x + random.between(-size, size));
                // Corners that are a quarter pixel apart order by the carry that a command left.
                task.put_half(vertex + 2, wild ? random.half() : shape == 1 ? y + random.between(-1, 1) : y + random.between(-size, size));
                task.put(vertex + 4, random.next());
                task.put(vertex + 8, shape < 3 ? random.next() : uint32_t(random.between(-2000, 2000)) << 16 | (uint32_t(random.between(-2000, 2000)) & 0xFFFF));
                task.put(vertex + 12, shape < 2 ? random.word() : random.next() >> random.between(1, 18));
            }
            next = 0x10000000 | at | kind;
        }
        return next;
    }
    void picture(uint32_t commands) {
        lists.clear();
        for (int i = 0; i < 12; ++i) lists.push_back(rdp_list());
        for (; commands != 0; --commands) {
            switch (random.below(8)) {
            case 0: frame(0x0E000000, lists[random.below(lists.size())]); break;
            case 1: frame(0, 0); break;
            case 2: if (random.one_in(4)) { audio(false); break; } [[fallthrough]];
            default: frame(bucket(), bucket()); break;
            }
        }
    }
    void finish(bool cut_in) {
        const uint32_t last = rdp_at;
        add(rdp_at, last_command, 0);
        add(rdp_at, 0xDF000000, 0);
        frame(0x0E000000, last);
        frame(0x02000000, 0);
        scene(0x1A000000, 0);
        auto& c = task.capture;
        c.task = {};
        c.task[10] = ring;
        c.task[11] = ring + random.of<uint32_t>({0x400, 0x408, 0x800, 0x3000, 0x8000});
        c.task[12] = frame_list;
        c.task[14] = scene_list;
        std::memcpy(c.dmem.data() + 0xFC0, c.task.data(), 0x40);
        // The CPU raises SIG0 at some point of the picture, or after it.
        task.sig0_after = cut_in ? random.below(60) + 1 : 100000;
    }

private:
    void add(uint32_t& at, uint32_t first, uint32_t second) {
        task.put(at, first);
        task.put(at + 4, second);
        at += 8;
    }
    static uint32_t take(uint32_t& at, uint32_t bytes, uint32_t start, uint32_t end) {
        bytes = (bytes + 15) & ~15u;
        if (at + bytes > end) at = start;
        const uint32_t taken = at;
        at += bytes;
        return taken;
    }
    Random& random;
    Case& task;
    uint32_t frame_at = frame_list, scene_at = scene_list, rdp_at = rdp_lists, packet_at = packets, source_at = sources, result_at = results;
    std::vector<uint32_t> lists;
};

struct Kind {
    const char* name;
    void (*make)(Builder&, Random&);
};
constexpr Kind kinds[] = {
    {"points", [](Builder& task, Random& random) {
         task.view();
         for (uint32_t i = random.below(8) + 1; i != 0; --i) task.transform();
         task.finish(false);
     }},
    {"reflections", [](Builder& task, Random& random) {
         for (uint32_t i = random.below(4) + 1; i != 0; --i) task.reflections();
         task.finish(false);
     }},
    {"audio", [](Builder& task, Random& random) {
         for (uint32_t i = random.below(3) + 1; i != 0; --i) task.audio(true);
         task.finish(false);
     }},
    {"packets", [](Builder& task, Random& random) {
         task.picture(random.below(40) + 1);
         task.finish(false);
     }},
    // A scene list that cuts into the picture leaves the microcode's carry flags behind.
    {"whole frames", [](Builder& task, Random& random) {
         task.picture(random.below(60) + 20);
         task.view();
         for (uint32_t i = random.below(6) + 1; i != 0; --i) {
             switch (random.below(6)) {
             case 0: task.reflections(); break;
             case 1: task.audio(true); break;
             default: task.transform(); break;
             }
         }
         task.finish(true);
     }},
};

int replay_captures(const std::filesystem::path& directory, Pair& memory) {
    std::error_code error;
    int count = 0;
    for (const auto& entry : std::filesystem::directory_iterator(directory, error)) {
        if (entry.path().extension() != ".boss") continue;
        Case task;
        std::string why;
        if (!capture::load(entry.path().string(), task.capture, why)) {
            std::fprintf(stderr, "%s\n", why.c_str());
            std::exit(1);
        }
        if (const auto difference = differs(task, memory, capture::kRdramBytes, true); !difference.empty()) {
            std::fprintf(stderr, "%s: %s\n", entry.path().filename().string().c_str(), difference.c_str());
            std::exit(1);
        }
        ++count;
    }
    return count;
}
}

int main(int argc, char** argv) {
    const std::filesystem::path captures = argc > 1 ? argv[1] : "artifacts/boss";
    const uint32_t count = argc > 2 ? uint32_t(std::strtoul(argv[2], nullptr, 10)) : 1500;
    const uint64_t seed = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1;
    recomp::rsp::constants_init();
    Pair memory;
    Case task;
    task.capture.dmem = boss_data();
    task.capture.rdram.assign(capture::kRdramBytes, 0);
    const std::vector<uint8_t> data = task.capture.dmem;
    for (const Kernels kernels : {Kernels::Scalar, Kernels::Avx2, Kernels::Neon}) {
        if (!wdc::boss_native::use_kernels(kernels)) continue;
        for (const Kind& kind : kinds) {
            for (uint32_t i = 0; i < count; ++i) {
                Random random{(seed << 32 | (i + 1)) * 0x9E3779B97F4A7C15ull};
                task.capture.dmem = data;
                Builder builder(random, task);
                kind.make(builder, random);
                if (const auto difference = differs(task, memory, used_ram, i % 16 == 0); !difference.empty()) {
                    std::fprintf(stderr, "%s, %s, task %u of seed %llu: %s\n", wdc::boss_native::name(kernels), kind.name, i,
                        static_cast<unsigned long long>(seed), difference.c_str());
                    return 1;
                }
            }
        }
        std::printf("%s kernels: %u made-up tasks of each kind and %d captures are the same\n", wdc::boss_native::name(kernels), count,
            replay_captures(captures, memory));
    }
    return 0;
}
