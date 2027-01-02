#include "boss_native.h"
#include "boss_kernels.h"
#include <algorithm>
#include <cstring>

// The device, src/boss_rsp.cpp.
extern uint32_t rsp_read_cop0(uint32_t reg, uint32_t pc);
extern void rsp_write_cop0(uint32_t reg, uint32_t value);
extern bool wdc_boss_recording();
extern void wdc_boss_before_write(const uint8_t* rdram, uint32_t address, uint32_t bytes);

namespace {
using namespace wdc::boss_fixed;
using namespace wdc::boss_kernels;

// Places in the RSP's data memory. A scene's commands name these too, see
// src/game_scene_rsp.h; what the microcode keeps beyond 0x900 is its own.
constexpr uint32_t decoder_history = 0x000, decoder_state_address = 0x008; // the last two samples; audio
constexpr uint32_t viewport = 0x000, perspective = 0x012, mix_target = 0x010;
constexpr uint32_t coded = 0x430, predictors = 0x630; // audio
constexpr uint32_t other_mode = 0x8F0, other_mode_mask = 0x8F8, half_command = 0x900, mix_volumes = 0x904;
constexpr uint32_t ramp = 0x920, constants = 0x930, scene_state = 0x940, frame_done = 0x941, color_step = 0x944,
    lights = 0x948, light_constants = 0x960;
constexpr uint32_t mix_buffer = 0xC20, triangle_command = 0xC1E, link_mask = 0xEE0, last_lists = 0xEF4, resume = 0xF00;
constexpr uint32_t task_flags = 0xFC4, task_output = 0xFE8, task_output_end = 0xFEC, task_frame_list = 0xFF0,
    task_scene_list = 0xFF8;

// Registers of the device, as COP0 numbers, and what BOSS writes to them.
constexpr uint32_t sp_status = 4, dp_start = 8, dp_end = 9, dp_status = 11;
constexpr uint32_t sig0 = 0x80, sig3 = 0x400;
constexpr uint32_t clear_sig0 = 0x200, set_task_done = 0x4000, begin_task = 0x42800, raise_signal = 0x12810;
// Where the microcode reads the status. The device waits only at the third.
constexpr uint32_t at_frame_command = 0x10F8, at_packet = 0x185C, at_wait = 0x1138, at_signal = 0x1FD4;

Matrix load_matrix(uint32_t from) {
    Matrix matrix;
    for (uint32_t i = 0; i < 16; ++i) matrix.at[i / 4][i % 4] = join(half(from + i * 2), uint32_t(half(from + 32 + i * 2)));
    return matrix;
}

const Table* kernels = vectors() ? vectors() : &scalar;

// One task. Graphics worker.
class Processor {
public:
    explicit Processor(uint8_t* rdram) : ram(rdram), direct(!wdc_boss_recording()) {}
    bool run();

private:
    // The largest chunk: a list's commands up to flush_at, then two triangles.
    static constexpr uint32_t flush_at = 0x158, largest_chunk = flush_at + 2 * triangle_bytes;
    static constexpr uint32_t commands_at_once = 32;
    enum SceneState : int { waiting = 0, ready = 1, done = -1 };

    uint8_t* const ram;
    const bool direct; // commands can be written where the RDP reads them
    uint32_t cursor = 0, pending = 0;
    uint8_t* chunk = scratch;
    uint32_t frame_list = 0, scene_list = 0;
    uint32_t carry = 0; // VCO's lower half between commands
    EdgeFactors factors;
    bool finished = false, failed = false;
    alignas(8) uint8_t scratch[largest_chunk];

    bool stopped() const { return finished || failed; }
    void fail() { failed = true; }
    const uint8_t* at(uint32_t address) const { return ram + (address & 0xFFFFF8); }
    // Another processor wrote the packets, in another order, so each is a
    // cache miss. Its 0x50 bytes can lie in two lines. The builtins here and in
    // boss_kernels.cpp are those of GCC and Clang; BUILDING.md supports no other compiler.
    void prefetch_packet(uint32_t link) const {
        __builtin_prefetch(at(link));
        __builtin_prefetch(at(link) + 0x40);
    }

    static SceneState scene() { return SceneState(int8_t(byte(scene_state))); }
    static void set_scene(SceneState state) { byte(scene_state) = uint8_t(state); }
    static bool take_sig0(uint32_t status) {
        if (!(status & sig0)) return false;
        rsp_write_cop0(sp_status, clear_sig0);
        set_scene(ready);
        return true;
    }

    void begin_chunk();
    void flush();
    void put(uint32_t first, uint32_t second);
    void take_factors() {
        factors = {0x4000 + int32_t(carry >> 2 & 1), 0x4000 + int32_t(carry >> 3 & 1)};
        carry = 0;
    }
    void triangle(const uint8_t* packet, int a, int b, int c);
    void run_rdp_list(uint32_t address, bool flush_after);
    void draw_buckets(uint32_t first, uint32_t second);

    void run_frame_list();
    void run_scene_list();
    void command(uint32_t first, uint32_t second);
    void end_frame_list();
    void end_scene_list();
    void signal();

    void copy(uint32_t first, uint32_t second);
    void read_ram(uint32_t to, uint32_t from, uint32_t bytes);
    void write_ram(uint32_t to, uint32_t from, uint32_t bytes);
    void transpose(uint32_t matrix);
    void multiply_matrices(uint32_t first, uint32_t second);
    void transform(uint32_t first, uint32_t second);
    void turn_lights(uint32_t first, uint32_t second);
    void reflect(uint32_t first, uint32_t second);
    void mix(uint32_t first, uint32_t second);
    void decode(uint32_t first, uint32_t second);
};

// The RDP's commands. They collect in a chunk, which goes to the ring in guest
// RAM that the RDP reads. The chunks are those of the microcode, because they
// decide where the ring wraps and when the RDP gets to work.

void Processor::begin_chunk() {
    pending = 0;
    const bool fits = int32_t(word(task_output_end) - cursor) >= int32_t(largest_chunk);
    chunk = direct && fits && (cursor & 7) == 0 ? ram + (cursor & 0xFFFFF8) : scratch;
}
void Processor::flush() {
    if (int32_t(word(task_output_end) - cursor - pending) < 0) {
        cursor = word(task_output);
        rsp_write_cop0(dp_start, cursor);
    }
    if (pending != 0 && chunk == scratch) {
        if (!direct) wdc_boss_before_write(ram, cursor & 0xFFFFF8, pending);
        std::memcpy(ram + (cursor & 0xFFFFF8), scratch, pending);
    }
    cursor += pending;
    rsp_write_cop0(dp_end, cursor);
    begin_chunk();
}
inline void Processor::put(uint32_t first, uint32_t second) {
    store32(chunk + pending, first);
    store32(chunk + pending + 4, second);
    pending += 8;
}

// Runs an RDP command list. Most commands pass through; the others keep the
// RDP's other modes and the kind of triangle, which the packets then use.
void Processor::run_rdp_list(uint32_t address, bool flush_after) {
    for (;; address += 8) {
        const uint8_t* const from = at(address);
        uint32_t first = load32(from), second = load32(from + 4);
        if (pending >= flush_at) flush();
        const auto set_mode_bits = [&](uint32_t where) {
            const uint32_t bits = uint32_t(INT32_MIN >> (first & 31)) >> (first >> 8 & 31);
            set_word(where, (word(where) & ~bits) | second);
            put(word(other_mode), word(other_mode + 4));
        };
        switch (const uint32_t kind = first >> 24) {
        case 0xDF:
            if (flush_after) flush();
            return;
        case 0xDE: set_half(triangle_command, int32_t(second)); break;
        case 0xDD:
            set_word(other_mode_mask, first | 0xFF000000);
            set_word(other_mode_mask + 4, second);
            break;
        case 0xE1: set_word(half_command, second); break;
        case 0xF1: put(word(half_command), second); break;
        case 0xE2: set_mode_bits(other_mode + 4); break;
        case 0xE3: set_mode_bits(other_mode); break;
        case 0xEF:
            for (uint32_t i : {0u, 4u}) {
                uint32_t& bits = i == 0 ? first : second;
                const uint32_t mask = word(other_mode_mask + i);
                bits = (bits & mask) | (word(other_mode + i) & ~mask);
                set_word(other_mode + i, bits);
            }
            [[fallthrough]];
        default:
            if (kind < 0xDD) return fail();
            put(first, second);
        }
    }
}

void Processor::triangle(const uint8_t* packet, int a, int b, int c) {
    Corner corners[3];
    const int from[3] = {a, b, c};
    for (int i = 0; i < 3; ++i) std::memcpy(&corners[i], packet + 0x10 + from[i] * 0x10, sizeof(Corner));
    kernels->triangle(chunk + pending, uint32_t(half(triangle_command)) & 0xFFFF, corners, factors);
    pending += triangle_bytes;
}

// Draws the packets of two buckets, each a chain of links: see
// src/game_polygons.h. After each packet the game's scene list may cut in: the
// CPU waits for its results, so it goes before the rest of the picture.
void Processor::draw_buckets(uint32_t link, uint32_t other) {
    const uint32_t address_bits = word(link_mask);
    take_factors();
    while (!stopped()) {
        if ((link & address_bits) == 0) {
            if (other == 0) return;
            link = other;
            other = 0;
            continue;
        }
        const uint8_t* const packet = at(link & address_bits);
        const uint32_t kind = link & 7;
        take_sig0(rsp_read_cop0(sp_status, at_packet));
        link = load32(packet);
        prefetch_packet(link);
        if (kind == 0 || kind == 2 || kind == 4) {
            for (uint32_t i = 0; i < 3; ++i) {
                const uint32_t list = load32(packet + 4 + i * 4);
                if (list == 0 || list == word(last_lists + i * 4)) continue;
                set_word(last_lists + i * 4, list);
                run_rdp_list(list, false);
                if (failed) return;
            }
        }
        if (kind == 4) triangle(packet, 1, 2, 3);
        if (kind == 2 || kind == 4) triangle(packet, 0, 1, 2);
        if (pending == 0) continue;
        flush();
        if (scene() == ready) {
            run_scene_list();
            take_factors();
        }
    }
}

// The two command lists of a task, see docs/reference/drawing.md.

bool Processor::run() {
    frame_list = word(task_frame_list);
    scene_list = word(task_scene_list);
    cursor = word(task_output);
    rsp_write_cop0(sp_status, begin_task);
    rsp_write_cop0(dp_status, 1); // the RDP reads its commands from RAM
    rsp_write_cop0(dp_start, cursor);
    rsp_write_cop0(dp_end, cursor);
    begin_chunk();
    run_frame_list();
    return finished && !failed;
}
void Processor::run_frame_list() {
    for (uint32_t left = commands_at_once; !stopped();) {
        const uint32_t status = rsp_read_cop0(sp_status, at_frame_command);
        if (left == 0) { // the microcode fetches the next commands and looks again
            left = commands_at_once;
            continue;
        }
        if (take_sig0(status)) continue;
        const uint8_t* const from = at(frame_list);
        frame_list += 8;
        --left;
        constexpr uint32_t ahead = 15 * 8; // behind the next command, which frame_list is at
        const uint8_t* const later = at(frame_list + ahead);
        if (later[3] == 0x10) {
            prefetch_packet(load32(later));
            prefetch_packet(load32(later + 4));
        }
        command(load32(from), load32(from + 4));
    }
}
// Runs the scene list up to its end, or the rest of it.
void Processor::run_scene_list() {
    while (!stopped()) {
        const uint8_t* const from = at(scene_list);
        const uint32_t first = load32(from), second = load32(from + 4);
        scene_list += 8;
        command(first, second);
        if (first >> 24 == 0x1A) return;
    }
}
void Processor::command(uint32_t first, uint32_t second) {
    switch (first >> 24) {
    case 0x00: return;
    case 0x02: return end_frame_list();
    case 0x04: return copy(first, second);
    case 0x06: return set_word(first, second);
    case 0x08: return transpose(second);
    case 0x0A: return multiply_matrices(first, second);
    case 0x0C: return transform(first, second);
    case 0x0E: return run_rdp_list(second, true);
    case 0x10: return draw_buckets(first, second);
    case 0x12: return signal();
    case 0x14: case 0x16: return reflect(first, second);
    case 0x18: return turn_lights(first, second);
    case 0x1A: return end_scene_list();
    case 0x1C: return mix(first, second);
    case 0x1E: // silence in the mix buffer
        for (uint32_t i = 0; i < 0x200; i += 4) set_word(mix_buffer + i, 0);
        return;
    case 0x22: // a voice's predictors and the decoder's state
        read_ram(predictors, first, 0x80);
        read_ram(decoder_history, second, 8);
        return set_word(decoder_state_address, second);
    case 0x24: return decode(first, second);
    case 0x26: // the decoder's state, after the samples that were used
        set_word(decoder_history, word(first));
        return write_ram(second, decoder_history, 8);
    default: return fail();
    }
}
void Processor::end_frame_list() {
    if (scene() == done) {
        rsp_write_cop0(sp_status, set_task_done);
        finished = true;
        return;
    }
    byte(frame_done) = 0xFF; // the device's wait looks at this
    if (scene() == waiting) {
        while (!take_sig0(rsp_read_cop0(sp_status, at_wait))) {}
    }
    run_scene_list();
}
void Processor::end_scene_list() {
    if (byte(frame_done) != 0) {
        rsp_write_cop0(sp_status, set_task_done);
        finished = true;
        return;
    }
    set_scene(done);
}
void Processor::signal() {
    rsp_write_cop0(sp_status, raise_signal);
    while (rsp_read_cop0(sp_status, at_signal) & sig3) {} // the CPU takes one at a time
    rsp_read_cop0(sp_status, at_signal); // in the loop's delay slot
}

// Copies between guest RAM and the data memory, in whole 8-byte words of RAM.

void Processor::read_ram(uint32_t to, uint32_t from, uint32_t bytes) {
    const uint8_t* const source = at(from);
    if ((to & 3) == 0 && to + bytes <= 0x1000) std::memcpy(dmem + to, source, bytes);
    else for (uint32_t i = 0; i < bytes; ++i) byte(to + i) = source[i ^ 3];
}
void Processor::write_ram(uint32_t to, uint32_t from, uint32_t bytes) {
    if (!direct) wdc_boss_before_write(ram, to & 0xFFFFF8, bytes);
    uint8_t* const target = ram + (to & 0xFFFFF8);
    if ((from & 3) == 0 && from + bytes <= 0x1000) std::memcpy(target, dmem + from, bytes);
    else for (uint32_t i = 0; i < bytes; ++i) target[i ^ 3] = byte(from + i);
}
void Processor::copy(uint32_t first, uint32_t second) {
    const uint32_t last = first >> 12 & 0x7FF, place = first & 0xFFF;
    if (last == 0) return;
    if (first & 0x00800000) write_ram(second, place, (last | 7) + 1);
    else read_ram(place, second, (last | 7) + 1);
}

// The matrix's upper 3 by 3, in place.
void Processor::transpose(uint32_t matrix) {
    if (matrix & 15) return fail();
    for (uint32_t part : {matrix, matrix + 32}) {
        constexpr uint32_t pairs[3][2] = {{1, 4}, {2, 8}, {6, 9}};
        for (const auto& [a, b] : pairs) {
            const int32_t kept = half(part + a * 2);
            set_half(part + a * 2, half(part + b * 2));
            set_half(part + b * 2, kept);
        }
    }
}
void Processor::multiply_matrices(uint32_t first, uint32_t second) {
    const uint32_t right_at = second >> 16, out = second & 0xFFFF;
    if ((first | right_at | out) & 15) return fail();
    // Two rows at a time, because the output may be one of the inputs.
    for (uint32_t rows = 0; rows < 2; ++rows) {
        const Matrix right = load_matrix(right_at);
        int32_t left[2][4], made[2][4];
        for (uint32_t i = 0; i < 8; ++i) {
            const uint32_t at = first + rows * 16 + i * 2;
            left[i / 4][i % 4] = join(half(at), uint32_t(half(at + 32)));
        }
        kernels->rows(left, right, made);
        for (uint32_t i = 0; i < 8; ++i) {
            set_half(out + rows * 16 + i * 2, made[i / 4][i % 4] >> 16);
            set_half(out + rows * 16 + 32 + i * 2, made[i / 4][i % 4]);
        }
    }
}

void Processor::transform(uint32_t first, uint32_t second) {
    const uint32_t from = second >> 12 & 0xFFF, to = second & 0xFFF, count = (second >> 24) + 1;
    if ((first & 15) || (from & 1) || (to & 3)) return fail();
    Projection with{load_matrix(first & 0xFFF), {}, {}, uint16_t(half(perspective)), half(viewport + 14), uint16_t(half(viewport + 6))};
    const auto doubled = uint16_t(clamp16(half(perspective) * 2));
    for (uint32_t i = 0; i < 2; ++i) {
        with.scale[i] = half(viewport + i * 2) * int32_t(doubled);
        with.center[i] = half(viewport + 8 + i * 2);
    }
    kernels->points(with, from, to, count);
    // The microcode has the next pair in hand when it stops, and its test
    // against the view leaves a carry where a number's sign is not w's.
    carry = 0;
    for (uint32_t i = 0; i < 2; ++i) {
        const Clip next = clip_at(with.matrix, from + ((count + 1) / 2 * 2 + i) * 6);
        for (uint32_t j = 0; j < 4; ++j) carry |= uint32_t((next.at[j] ^ next.at[3]) < 0) << (i * 4 + j);
    }
}

// Turns the lights' directions into the model's space: s8[3] at +10 of each
// light of 0x18 bytes become s8[3], twice, at +18. The matrix is the model's,
// transposed. A light's address has the number of lights after it above.
void Processor::turn_lights(uint32_t first, uint32_t second) {
    if (first & 15) return fail();
    set_word(lights, second);
    const Matrix matrix = load_matrix(first & 0xFFF);
    for (int32_t light = int32_t(second); light >= 0; light -= 0xFE8) {
        int32_t turned[4];
        for (int column = 0; column < 4; ++column) {
            int64_t sum = 0;
            for (uint32_t row = 0; row < 3; ++row)
                sum += int64_t(matrix.at[row][column]) * (int8_t(byte(uint32_t(light) + 0x10 + row)) * 256);
            turned[column] = int32_t(sum >> 16);
        }
        int32_t square = multiply(turned[0], turned[0]);
        for (int i = 1; i < 3; ++i) square = add(square, multiply(turned[i], turned[i]));
        const int32_t scale = int32_t(int64_t(inverse_square_root(square)) * 0x200 >> 16);
        for (uint32_t i = 0; i < 4; ++i) {
            const int32_t unit = clamp16(int32_t(int64_t(multiply(turned[i], scale)) * 0x7FFF >> 16));
            byte(uint32_t(light) + 0x18 + i) = byte(uint32_t(light) + 0x1C + i) = uint8_t(unit >> 8);
        }
    }
    carry = 0;
}

// Makes a color and a texture coordinate from each normal and the lights. The
// coordinates are the normal's shares of the last two lights' directions.
void Processor::reflect(uint32_t first, uint32_t second) {
    const auto times = [](int32_t a, int32_t b) { return clamp16(int32_t((int64_t(a) * b * 2 + 0x8000) >> 16)); };
    int32_t light = int32_t(word(lights));
    if (light < 0xFE8 || (second & 1)) return fail(); // no list has a single light
    uint32_t normals = first, base_colors = first >> 12, coordinates = second;
    int32_t colors = int32_t(second >> 12); // and the normals left above
    for (;;) {
        Normals normal;
        for (uint32_t i = 0; i < 24; ++i) normal.at[i % 3][i / 3] = int16_t(int8_t(byte(normals + i % 12)) * 256);
        normals += 12;
        int16_t shares[2][8] = {}, lit[16]; // the last two lights' shares
        for (uint32_t i = 0; i < 16; ++i) lit[i] = int16_t(byte(uint32_t(light) + (i & 7)) << 7);
        for (int32_t left = light; left > 0; left -= 0xFE8) {
            std::memcpy(shares[0], shares[1], sizeof(shares[0]));
            kernels->light(normal, uint32_t(left), shares[1], lit);
        }
        // The carry of the last addition stays, a halfword for each coordinate.
        carry = 0;
        for (uint32_t n = 0; n < 4; ++n)
            for (uint32_t i = 0; i < 2; ++i) carry |= uint32_t(shares[i][n] < 0) << ((n * 2 + 2 + i) & 7);
        for (uint32_t pair = 0; pair < 2; ++pair) {
            for (uint32_t i = 0; i < 8; ++i) {
                const uint8_t base = byte(base_colors + pair * 8 + i);
                const int32_t color = times(lit[pair * 8 + i], base << 7);
                byte(uint32_t(colors) + i) = (i & 3) == 3 ? base : uint8_t(color >> 7);
            }
            for (uint32_t i = 0; i < 4; ++i) set_half(coordinates + pair * 8 + i * 2, uint16_t(shares[i & 1][pair * 2 + i / 2] + 0x8000) >> 6);
            colors -= 0x1FF8;
            if (colors < 0) return;
        }
        coordinates += 16;
        base_colors += byte(color_step);
    }
}

// Audio. The port's own mixer usually replaces these, see docs/reference/audio.md.

// Adds `count` samples of the decoded voice to the stereo mix, at a pitch of
// 8.16 from a position of 8.16, with linear interpolation. Four at a time.
void Processor::mix(uint32_t first, uint32_t second) {
    const int32_t rate = int32_t(first & 0xFFFFFF), start = int32_t(second & 0xFFFFFF);
    const int32_t whole_rate = rate >> 16;
    const uint32_t target = word(mix_target);
    if (target & 1) return fail();
    Mix made{target, int32_t(second >> 24), {half(mix_volumes) & 0xFFFF, half(mix_volumes + 2) & 0xFFFF}, {}, {}, 0};
    for (int i = 0; i < 8; ++i) {
        const int64_t sum = int64_t(i / 2 + 1) * rate;
        const int64_t with_carry = wrap(sum + int64_t(carry >> i & 1) * whole_rate); // one more, left by another command
        made.step[i] = join(high(sum), low(with_carry));
        const int32_t back = subtract(made.step[i], rate);
        // The sum's lower half does not carry into the upper one, which leaves its own carry behind.
        const uint32_t upper_sum = uint32_t(uint16_t(back >> 16)) + uint32_t(start >> 16);
        made.position[i] = join(int32_t(upper_sum), uint32_t(back) + uint32_t(start));
        made.carry |= (upper_sum >> 16) << i;
    }
    kernels->mix(made);
    carry = 0;
}

// Decodes a voice: 9 bytes make 16 samples, from a pair of predictors over the
// last two samples and the samples of the same half.
void Processor::decode(uint32_t first, uint32_t second) {
    uint32_t bytes = first & 0xFFF, from = coded + (first >> 12 & 15), to = decoded;
    read_ram(coded, second, ((bytes + 15) | 7) + 1);
    if (bytes == 0 || bytes % 9 != 0) return fail();
    int32_t before = half(decoder_history), last = half(decoder_history + 2);
    for (; bytes != 0; bytes -= 9, from += 9) {
        uint8_t frame[9];
        for (uint32_t i = 0; i < 9; ++i) frame[i] = byte(from + i);
        const uint32_t book = predictors + (frame[0] & 15) * 32;
        int16_t factors[2][8];
        for (uint32_t i = 0; i < 16; ++i) factors[i / 8][i % 8] = int16_t(half(book + i * 2));
        for (uint32_t part = 0; part < 2; ++part) {
            int8_t codes[8];
            int16_t made[8];
            for (uint32_t i = 0; i < 8; ++i) codes[i] = int8_t(int8_t(uint8_t(frame[1 + part * 4 + i / 2] << (i & 1) * 4)) >> 4);
            kernels->decode(codes, frame[0] >> 4, factors, before, last, made);
            for (uint32_t i = 0; i < 8; i += 2) set_word(to + i * 2, join(made[i], uint16_t(made[i + 1])));
            to += 16;
            before = made[6];
            last = made[7];
        }
    }
    // The next voice part goes on from here.
    set_half(decoder_history, before);
    set_half(decoder_history + 2, last);
    carry = 0;
}
}

namespace wdc::boss_native {
Kernels best_kernels() { return vectors() ? vectors()->kind : Kernels::Scalar; }
bool use_kernels(Kernels wanted) {
    const Table* const table = wanted == Kernels::Scalar ? &scalar : vectors();
    if (!table || table->kind != wanted) return false;
    kernels = table;
    return true;
}
const char* name(Kernels kernels) {
    switch (kernels) {
    case Kernels::Avx2: return "AVX2";
    case Kernels::Neon: return "NEON";
    default: return "scalar";
    }
}
bool supports_loaded_task() {
    struct Pair { uint32_t at; int32_t upper; uint32_t lower; };
    constexpr Pair expected[] = {{ramp, 1, 1}, {ramp + 4, 2, 2}, {ramp + 8, 3, 3}, {ramp + 12, 4, 4},
        {constants, 1, 0x7FFF}, {constants + 4, 0x40, 0x200}, {constants + 8, -0x8000, 8}, {constants + 12, 0x4000, 0xFFF8},
        {light_constants, -0x8000, 0x400}, {scene_state, 0, 0}, {link_mask, 0xFF, 0xFFFC}};
    for (const auto& [at, upper, lower] : expected)
        if (word(at) != uint32_t(join(upper, lower))) return false;
    return (word(task_flags) & 8) == 0 && uint16_t(half(resume)) == at_frame_command;
}
bool run(uint8_t* rdram) { return Processor(rdram).run(); }
}
