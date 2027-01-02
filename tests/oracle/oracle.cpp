// Automatic differential oracle for recovered guest functions.
//
// The reference is the reviewed USA ROM itself, run by the small R4300
// interpreter below: no recompiler and no recovered source takes part. For
// each function the driver discovers valid inputs by itself. It runs the ROM
// body on lazily invented guest state, remembers which argument or memory cell
// every register value came from, and repairs that cell when it is used as a
// bad pointer. Branches not yet taken in both directions are solved the same
// way. Each clean input then runs through the native body, which must make the
// same calls (target, live arguments, stack depth) and leave the same guest
// memory and results.
//
// Callees either run from ROM on both sides or return a seeded value and
// change some guest state. An input on which the ROM body divides by zero,
// meets NaN, or converts an out-of-range float is discarded: those results are
// outside what the native C++ defines. The report states instruction coverage,
// so a function the search cannot reach shows as such instead of as passed.
#include "game_driving.h"
#include "race_display.h"
#include "recomp.h"

#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cfenv>
#include <chrono>
#include <cmath>
#include <csetjmp>
#include <csignal>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <sys/mman.h>
#include <sys/time.h>
#include <unistd.h>
#include <unordered_map>
#include <vector>

extern "C" {
#define X(address, symbol, size, live, stack, result, native) \
    __attribute__((weak)) void symbol(uint8_t*, recomp_context*) { __builtin_trap(); }
#include "oracle_functions.inc"
#undef X
// A body that ends in the runtime's endless wait has nothing left to compare.
void pause_self(uint8_t*) { __builtin_trap(); }
}

// Recovered drawers ask whether the port fills the window with an H-RES picture.
// The ROM never does, so here they keep its layout; wdc_hres_layout_rom checks
// the port's against it.
namespace wdc::driving { void substitute(uint64_t, Pedals) {} }
namespace wdc::hud { bool native_layout(uint8_t*) { return false; } }
// The ROM's own rate: every picture counts and is its own frame.
namespace wdc::framerate {
bool counts_picture() { return true; }
double picture_samples() { return 1; }
}
namespace wdc::race_display {
bool active(uint8_t*) { return false; }
Picture next_picture(uint8_t*) { return {}; }
void wait(uint8_t*) {}
void remember(const uint8_t*) {}
void begin_drawing(uint8_t*) {}
void finish_drawing(uint8_t*, recomp_context*) {}
bool drawing() { return false; }
render::PictureReadback::Last last_picture() { return render::PictureReadback::Last::kept; }
void light_marked() {}
void release(const char*) {}
}

namespace {
using u8 = uint8_t; using u32 = uint32_t; using u64 = uint64_t; using s32 = int32_t; using s64 = int64_t;
struct Function { u32 address; recomp_func_t* body; const char* name; u32 size, live, stack, result; int native; };
const Function functions[] = {
#define X(address, symbol, size, live, stack, result, native) {address, symbol, #symbol, size, live, stack, result, native},
#include "oracle_functions.inc"
#undef X
};
std::unordered_map<u32, const Function*> by_address;
std::unordered_map<recomp_func_t*, const Function*> by_body;

constexpr u32 vector_copy = 0x80019F60; // touches nothing but its two arguments
// Callees that change nothing their caller did not hand them: never disturbed.
bool pure(u32 target) { return target == vector_copy || target == 0x8001AB00 || target == 0x8001AC10; }
constexpr u32 code_low = 0x80000400, code_high = 0x8007C6B0;
constexpr u32 globals = 0x80000000, globals_size = 0xE4000;
constexpr u32 arena = 0x80200000, chunk = 0x2000, chunks = 64, arena_size = chunk * chunks;
constexpr u32 stack = 0x80300000, stack_size = 0x10000, entry_sp = stack + 0xC000;
constexpr u32 banks = 0x803F0000, banks_size = 0x10000; // fixed buffers at the top of the first 4 MiB
constexpr u32 indirect = 0x80000100; // a callable address that is no ROM function
constexpr u32 return_address = 0x80000080;
// Code cannot be written, so snapshots start at the data that follows it.
constexpr u32 data_low = 0x8007C000;
u32 bss_low, bss_high;

u8* rdram;
u32& word(u32 at) { return *reinterpret_cast<u32*>(rdram + (at - 0x80000000)); }
bool valid(u32 at, u32 size) {
    if (at >= banks + banks_size) return false;
    return (at >= globals && at + size <= globals + globals_size) || (at >= arena && at + size <= arena + arena_size) || (at >= banks && at + size <= banks + banks_size)
        || (at >= stack && at + size <= stack + stack_size);
}
// The CPU mixer reads its samples, and one function writes them, through TLB
// pages that no code in the ROM maps. For that function alone two rings alias pages
// of the arena; for every other one those addresses stay bad.
constexpr u32 ring_writer = 0x80042C00, ring_size = 0x2000;
constexpr u32 rings[][2] = {{0, arena + arena_size - 2 * ring_size}, {0x100000, arena + arena_size - ring_size}};
bool rings_open;
u32 physical(u32 at) {
    if (rings_open) for (const auto& [address, page] : rings) if (at - address < ring_size) return page + (at - address);
    return at;
}
bool is_mixer(u32 function) { return function == 0x80044AE0 || function == 0x80044C7C || function == 0x80044E28; }
std::bitset<0x200> saved_slots; // words down from entry_sp
bool in_stack(u32 at) { return at >= stack && at < stack + stack_size; }

struct Random {
    u64 state;
    u32 next() {
        state += 0x9E3779B97F4A7C15ull;
        u64 z = state;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return u32(z >> 31);
    }
    u32 below(u32 n) { return next() % n; }
    bool chance(u32 percent) { return below(100) < percent; }
    float pick_delta() { constexpr float d[] = {0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 0.01f, -0.01f, 50.0f, -50.0f}; return d[below(9)]; }
};
float plausible_float(Random& r) {
    switch (r.below(8)) {
    case 0: return 0.0f;
    case 1: return 1.0f;
    case 2: return -1.0f;
    case 3: return float(s32(r.below(41)) - 20);
    case 4: case 5: return float(s32(r.next())) / 2147483648.0f;
    case 6: return float(s32(r.next())) / 2147483648.0f * 100.0f;
    default: return float(s32(r.next())) / 2147483648.0f * 5000.0f;
    }
}
u32 plausible_word(Random& r) {
    switch (r.below(8)) {
    case 0: case 1: return 0;
    case 2: return 1;
    case 3: return ~0u;
    case 4: case 5: return r.below(12);
    case 6: return r.below(0x400);
    default: {
        // A pointer by accident is aligned like a real one. Recovered source
        // refuses any other to an object, even where the ROM reads one byte of it.
        const u32 v = r.next();
        return v >> 24 == 0x80 ? v & ~0xFu : v;
    }
    }
}
u32 plausible_bytes(Random& r) {
    u32 v = 0;
    if (r.chance(50)) for (int i = 0; i < 4; ++i) v = v << 8 | (r.chance(40) ? 0 : r.chance(70) ? r.below(8) : r.below(256));
    else for (int i = 0; i < 2; ++i) v = v << 16 | (r.chance(40) ? 0 : r.chance(60) ? r.below(16) : r.next() & 0xFFFF);
    return v;
}

// Where a value came from: 0 none; 1..63 an argument register; 64.. the
// result of a stubbed call; else a guest address with log2(size) in the top
// bits' place (addresses are 0x80xxxxxx, so bits 24..29 are free).
using Origin = u32;
Origin cell(u32 at, u32 size) { return at | (size == 1 ? 1u << 28 : size == 2 ? 2u << 28 : 0); }
struct Value { Origin direct = 0, scaled = 0; int compare = -1; };
struct Compare { u32 a, b; Origin oa, ob; char kind; }; // 'e' equal, 'l' signed less, 'u' unsigned, 'f' float, 'm' mask

struct Input {
    std::map<u32, u32> cells;    // initial guest words that differ from the ROM image
    std::map<u32, u32> registers; // 4..7 and 32 + f register
    std::map<u32, u64> results;  // stubbed call index -> v0 | f0 << 32
};
// `unset` marks argument words the ROM caller never wrote (it passes garbage).
struct Call {
    u32 target, sp; std::vector<u32> arguments; u32 unset = 0;
    // The ROM body's registers. A native body keeps its values elsewhere, but a
    // callee spills these and can later read the slot back uninitialized.
    std::array<u64, 32> registers = {}; std::array<u32, 32> floats = {};
};
struct Discard { const char* reason; };
struct Finished {};

struct Branch { u32 pc; bool taken; Compare compare; bool known; };

u32 most_calls = 48; // a run ends there; --calls raises it for bodies that loop over calls
struct Trial {
    Input input;
    u64 seed = 0;
    bool execute = false, disturb = false;
    u32 call_limit = most_calls;
    std::vector<Call> calls;
    std::vector<std::pair<u32, u64>> seen; // touched words before each call, hash of their values
    std::vector<u32> disturbed;
    u32 nested = 0;
};
Trial trial;
std::vector<u32> image_globals; // ROM image of the globals window
bool native_mode; // the native body is running: nothing new is invented
std::vector<u8> defined; // 1 once a lazily invented word has a value, per word of the windows
std::set<u32> initialised; // initialised data words the function under test accesses
std::vector<u32> touched; // words with a non-default shadow or definition
std::vector<Branch> branches;
std::vector<Compare> compares;
std::set<u32> covered;
std::set<std::pair<u32, bool>> edges;

u32 slot(u32 at) {
    if (at < arena) return (at - globals) >> 2;
    if (at < stack) return (globals_size + (at - arena)) >> 2;
    if (at < banks) return (globals_size + arena_size + (at - stack)) >> 2;
    return (globals_size + arena_size + stack_size + (at - banks)) >> 2;
}
std::vector<Value> shadow;
Value own_origin(u32 at) { return {cell(at & ~3u, 4), 0, -1}; }
u32 stack_noise(u32 at) { Random r{at * 0x9E3779B9ull}; return std::bit_cast<u32>(plausible_float(r)); }

struct Fixup { Origin direct, scaled; u32 address; bool call; };

struct Machine {
    u64 r[32] = {}, hi = 0, lo = 0;
    u32 f[32] = {};
    Value vr[32] = {}, vf[32] = {}, vlo;
    bool cc = false;
    int cc_compare = -1;
    u32 fcr31 = 0;
    u32 pc = 0;
    int depth = 0;
    bool mixing = false;
    u32 past_array = entry_sp; // own locals behind an array that a body may index too far
    u32* budget = nullptr;
    Random* lazy = nullptr;

    float fl(int i) { return std::bit_cast<float>(f[i]); }
    double db(int i) { return std::bit_cast<double>(u64(f[i | 1]) << 32 | f[i & ~1]); }
    void set_db(int i, double v) { const u64 b = std::bit_cast<u64>(v); f[i & ~1] = u32(b); f[i | 1] = u32(b >> 32); }

    // Where the ROM body keeps the registers it saved.
    void save(u32 at, u32 size) {
        if (depth || native_mode) return;
        for (u32 slot = (entry_sp - 4 - at) >> 2, n = size / 4; n--; --slot) if (slot < saved_slots.size()) saved_slots.set(slot);
    }
    void need(u32 at, u32 size, int base, bool write) {
        // Registers this body saved are no samples: native code saves others.
        // A stray pointer to such a register means nothing to any C source.
        if (!native_mode && base != 29)
            for (u32 part = at & ~3u; part < at + size && part < entry_sp; part += 4)
                if (part >= past_array || (part >= entry_sp - 4 * saved_slots.size() && saved_slots[(entry_sp - 4 - part) >> 2]))
                    throw Discard{"own frame"};
        if (mixing && base != 29 && at >= u32(r[29]) && at < entry_sp) throw Discard{"own frame"};
        if (at % size == 0 && valid(at, size) && !(write && at >= code_low && at < code_high)) {
            if (at >= data_low && at < bss_low && depth == 0 && !native_mode) initialised.insert(at & ~3u);
            return;
        }
        throw Fixup{vr[base].direct, vr[base].scaled, at, false};
    }
    // Reads a word, inventing it when nothing has defined it yet.
    u32 read(u32 at, int kind) {
        const u32 aligned = at & ~3u, index = slot(aligned);
        if (!native_mode && !defined[index]) {
            defined[index] = 1;
            touched.push_back(aligned);
            u32 v = 0;
            switch (kind) {
            case 'f': v = std::bit_cast<u32>(plausible_float(*lazy)); break;
            case 'b': v = plausible_bytes(*lazy); break;
            default: v = plausible_word(*lazy); break;
            }
            word(aligned) = v;
            trial.input.cells[aligned] = v;
        }
        return word(aligned);
    }
    Value origin(u32 at) {
        const Value& v = shadow[slot(at & ~3u)];
        return v.direct || v.scaled ? v : own_origin(at);
    }
    void write(u32 at, u32 size, u32 value, Value from) {
        const u32 aligned = at & ~3u, index = slot(aligned);
        if (!defined[index] && size != 4) read(at, 'b');
        if (!defined[index]) defined[index] = 1;
        touched.push_back(aligned);
        const u32 shift = (4 - size - (at & 3)) * 8, mask = size == 4 ? ~0u : ((1u << size * 8) - 1) << shift;
        word(aligned) = (word(aligned) & ~mask) | (value << shift & mask);
        from.compare = -1;
        if (size != 4) from = {0, from.direct ? from.direct : from.scaled, -1};
        // A value of no known origin still must not read as the original cell.
        if (!from.direct && !from.scaled) from.scaled = 63;
        shadow[index] = from;
    }
    void run(u32 target);
    void call(u32 target, Value base);
    void touch(u32 at) { write(at & ~3u, 4, word(at & ~3u), {}); }
};

// Registers outside the calling convention that a body reads on entry: the body
// of a hand-written loop behind its emptiness test, and printf's static helpers.
u32 register_inputs(u32 address) {
    switch (address) {
    case 0x80027A3C: case 0x8002932C: return 1u << 13 | 1u << 14; // t5 and t6: first and last item
    case 0x80079BE0: return 1u << 16;                             // s0: the conversion's state
    case 0x8007BA60: return 0x1Fu << 16;                          // s0..s4: state, digits, exponent, count, letter
    default: return 0;
    }
}

u32 argument_words(const Function* f, u32 live, u32 stack_words, const u64* r, const u32* fp, std::vector<u32>& out) {
    for (int i = 0; i < 4; ++i) if (live & 1u << i) out.push_back(u32(r[4 + i]));
    if (live & 0x10) out.push_back(fp[12]);
    if (live & 0x20) out.push_back(fp[14]);
    if (const u32 extra = register_inputs(f->address)) for (int i = 8; i < 24; ++i) if (extra >> i & 1) out.push_back(u32(r[i]));
    for (u32 i = 4; i < 4 + stack_words; ++i) out.push_back(word(u32(r[29]) + i * 4));
    return u32(out.size());
}
// Deterministic result of a stubbed call.
u64 stub_result(u32 index) {
    auto it = trial.input.results.find(index);
    if (it != trial.input.results.end()) return it->second;
    Random r{trial.seed * 1000003 + index};
    const u64 v = plausible_word(r) | u64(std::bit_cast<u32>(plausible_float(r))) << 32;
    return trial.input.results[index] = v;
}
// osPfsIsPlug reports through its second argument which ports hold something.
// Without that, a caller never looks at a port.
constexpr u32 pak_ports = 0x800748F0;
u32 stub_ports(u32 index) { return Random{trial.seed * 31337 + index}.next() & 0xF; }
// A stubbed callee may change guest state its caller has read.
void disturb_globals(u32 index) {
    if (!trial.disturb || trial.disturbed.empty()) return;
    Random r{trial.seed * 7919 + index * 104729 + 1};
    for (int i = 0; i < 3; ++i) {
        const u32 at = trial.disturbed[r.below(u32(trial.disturbed.size()))], was = word(at), other = r.next();
        if (in_stack(at) || was >> 24 == 0x80 || !r.chance(60)) continue;
        const float f = std::fabs(std::bit_cast<float>(was));
        const bool real = f < 1e5f && f > 1e-5f;
        word(at) = real ? std::bit_cast<u32>(std::bit_cast<float>(was) * 0.5f + float(other % 8)) : was ^ (1u << (other % 4) * 8);
        if (native_mode) continue;
        touched.push_back(at);
        shadow[slot(at)] = {0, 63, -1};
        defined[slot(at)] = 1;
    }
}

// Verbose mode explains a memory difference seen at a call by repeating the
// ROM run and keeping its memory at that call.
int capture_call = -1;
std::vector<u8> rom_image, native_image;
void capture(std::vector<u8>& image) {
    image.assign(rdram + (data_low - 0x80000000), rdram + (globals + globals_size - 0x80000000));
    image.insert(image.end(), rdram + (arena - 0x80000000), rdram + (arena + arena_size - 0x80000000));
}

u64 hash_touched(u32 count) {
    u64 h = 1469598103934665603ull;
    for (u32 i = 0; i < count; ++i)
        if (!in_stack(touched[i])) h = (h ^ word(touched[i])) * 1099511628211ull;
    return h;
}

// Host services and privileged code never run from ROM.
bool runnable(const Function* f) {
    const std::string_view name = f->name;
    return !name.starts_with("wdc_") && !name.starts_with("recomp_") && !name.ends_with("_recomp") && (f->address < 0x8006ED70 || f->address == 0x80070720 || f->address == 0x8006F63C
        || (f->address >= 0x80071934 && f->address < 0x80071DE0));
}

void Machine::call(u32 target, Value base) {
    const auto found = by_address.find(target);
    if (found == by_address.end() && target != indirect) throw Fixup{base.direct, base.scaled, target, true};
    const Function* callee = found == by_address.end() ? nullptr : found->second;
    if (depth == 0) {
        Call record{target, u32(r[29]), {}};
        std::copy_n(r, 32, record.registers.begin()); std::copy_n(f, 32, record.floats.begin());
        if (callee) {
            argument_words(callee, callee->live, callee->stack, r, f, record.arguments);
            const u32 registers = u32(record.arguments.size()) - callee->stack;
            for (u32 i = 0; i < record.arguments.size(); ++i) {
                const u32 high = record.arguments[i] >> 16, at = u32(r[29]) + 16 + (i - registers) * 4;
                const bool garbage = i < registers ? high == 0xDEAD || high == 0xBAD0 || high == 0x7FC0
                    : at < entry_sp && ((!shadow[slot(at)].direct && !shadow[slot(at)].scaled)
                        || high == 0xBAD0 || high == 0xDEAD || record.arguments[i] == return_address); // saved registers
                if (garbage) record.unset |= 1u << i;
            }
        } else for (u32 v : {u32(r[4]), u32(r[5]), u32(r[6]), u32(r[7]), f[12], f[14]}) record.arguments.push_back(v);
        if (!native_mode && int(trial.calls.size()) == capture_call) capture(rom_image);
        trial.calls.push_back(std::move(record));
        if (!native_mode) { const u32 n = u32(touched.size()); trial.seen.push_back({n, hash_touched(n)}); }
        if (trial.calls.size() >= trial.call_limit) throw Finished{};
    }
    const u32 index = depth ? 1000 + trial.nested++ : u32(trial.calls.size()) - 1;
    if (trial.execute && callee && runnable(callee)) {
        if (depth > 24) throw Discard{"depth"};
        Machine inner = *this;
        ++inner.depth;
        inner.r[31] = s32(return_address);
        inner.run(target);
        const u64 sp = r[29], ra = r[31];
        const u32 saved_pc = pc;
        const int saved_depth = depth;
        *this = inner;
        depth = saved_depth; pc = saved_pc; r[29] = sp; r[31] = ra;
        return;
    }
    if (!pure(target)) disturb_globals(index);
    if (target == pak_ports && valid(u32(r[5]), 1)) write(u32(r[5]), 1, stub_ports(index), {});
    const u64 result = stub_result(index);
    for (int i : {1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25}) { r[i] = s32(0xDEAD0000 + i); vr[i] = {}; }
    for (int i = 1; i < 20; ++i) { f[i] = 0x7FC00000 + i; vf[i] = {}; }
    r[2] = s32(result); r[3] = s32(result * 31); vr[2] = {64 + index, 0, -1}; vr[3] = {};
    f[0] = u32(result >> 32); f[1] = 0; vf[0] = {};
}

s32 to_int(double v, int mode, bool native_defined = true) {
    if (!(v > -2147483649.0 && v < 2147483648.0)) throw Discard{"float range"};
    (void)native_defined;
    switch (mode) {
    case 1: return s32(std::trunc(v));
    case 2: return s32(std::ceil(v));
    case 3: return s32(std::floor(v));
    default: return s32(std::nearbyint(v));
    }
}

void Machine::run(u32 target) {
    pc = target;
    u32 next = pc + 4;
    bool pending = false;
    u32 pending_target = 0, pending_slot = 0;
    Value pending_base;
    const bool root = depth == 0;
    while (true) {
        if (pc == return_address) return;
        if (pc < code_low || pc >= code_high || pc & 3) throw Discard{"wild jump"};
        if (--*budget == 0) throw Discard{"budget"};
        const u32 w = word(pc), here = pc;
        if (root) covered.insert(here);
        // Assumptions: inputs that make the ROM body use an unset local. In
        // wall_hit_response a corner this far (99999 m) from the wall it touches
        // leaves the nearest corner's index unset.
        if (root && here == 0x8001B810 && !(std::bit_cast<float>(f[0]) < 99999.0f)) throw Discard{"assumption"};
        pc = next;
        next += 4;
        const int rs = w >> 21 & 31, rt = w >> 16 & 31, rd = w >> 11 & 31, sa = w >> 6 & 31, op = w >> 26;
        const s32 imm = int16_t(w);
        const u32 sum = u32(r[rs]) + imm, at = w >> 31 ? physical(sum) : sum; // opcodes from 32 up access memory
        r[0] = 0;
        const auto set = [&](int i, s64 v, Value from = {}) { if (i) { r[i] = u64(v); vr[i] = from; } };
        const auto merge = [&](const Value& a, const Value& b) {
            Value v;
            v.direct = a.direct ? a.direct : b.direct;
            v.scaled = a.scaled ? a.scaled : b.scaled;
            if (a.direct && b.direct) v.scaled = b.direct;
            return v;
        };
        const auto scaled = [&](const Value& a) { return Value{0, a.scaled ? a.scaled : a.direct, a.compare}; };
        const auto any = [](const Value& v) { return v.direct ? v.direct : v.scaled; };
        const auto compared = [&](u32 a, u32 b, Origin oa, Origin ob, char kind) {
            if (!root) return -1;
            compares.push_back({a, b, oa, ob, kind});
            return int(compares.size()) - 1;
        };
        const auto branch = [&](bool taken, bool likely, int compare) {
            if (root) {
                branches.push_back({here, taken, compare >= 0 ? compares[compare] : Compare{}, compare >= 0});
                edges.insert({here, taken});
            }
            if (taken) next = here + 4 + imm * 4;
            else if (likely) { pc = next; next += 4; }
        };
        const auto delay = [&](u32 to, Value base) {
            r[31] = s32(here + 8);
            vr[31] = {};
            pending = true; pending_target = to; pending_base = base; pending_slot = here + 4;
        };
        switch (op) {
        case 0: {
            const int fn = w & 63;
            const u32 a = u32(r[rs]), b = u32(r[rt]);
            switch (fn) {
            case 0: set(rd, s32(b << sa), sa ? scaled(vr[rt]) : vr[rt]); break;
            case 2: set(rd, s32(b >> sa), scaled(vr[rt])); break;
            case 3: set(rd, s32(s64(r[rt]) >> sa), scaled(vr[rt])); break;
            case 4: set(rd, s32(b << (a & 31)), scaled(vr[rt])); break;
            case 6: set(rd, s32(b >> (a & 31)), scaled(vr[rt])); break;
            case 7: set(rd, s32(s64(r[rt]) >> (a & 31)), scaled(vr[rt])); break;
            case 8: {
                next = a;
                break;
            }
            case 9: {
                delay(a, vr[rs]);
                break;
            }
            case 12: case 13: throw Discard{"break"};
            case 15: break;
            case 16: set(rd, hi, vlo); break;
            case 17: hi = r[rs]; break;
            case 18: set(rd, lo, vlo); break;
            case 19: lo = r[rs]; break;
            case 24: { const s64 p = s64(s32(a)) * s32(b); lo = s32(p); hi = s32(p >> 32); vlo = scaled(merge(vr[rs], vr[rt])); break; }
            case 25: { const u64 p = u64(a) * b; lo = s32(p); hi = s32(p >> 32); vlo = scaled(merge(vr[rs], vr[rt])); break; }
            case 26:
                if (!b || (a == 0x80000000u && b == ~0u)) throw Discard{"division"};
                lo = s32(a) / s32(b); hi = s32(a) % s32(b); vlo = scaled(vr[rs]); break;
            case 27: if (!b) throw Discard{"division"}; lo = s32(a / b); hi = s32(a % b); vlo = scaled(vr[rs]); break;
            case 28: { s64 l, h; DMULT(r[rs], r[rt], &l, &h); lo = l; hi = h; vlo = {}; break; }
            case 29: { u64 l, h; DMULTU(r[rs], r[rt], &l, &h); lo = l; hi = h; vlo = {}; break; }
            case 30: if (!r[rt]) throw Discard{"division"}; { s64 q, m; DDIV(r[rs], r[rt], &q, &m); lo = q; hi = m; vlo = {}; } break;
            case 31: if (!r[rt]) throw Discard{"division"}; { u64 q, m; DDIVU(r[rs], r[rt], &q, &m); lo = q; hi = m; vlo = {}; } break;
            case 32: case 33: set(rd, s32(a + b), merge(vr[rs], vr[rt])); break;
            case 34: case 35: {
                const int c = compared(a, b, any(vr[rs]), any(vr[rt]), 'e');
                Value v = merge(vr[rs], vr[rt]); v.compare = c;
                set(rd, s32(a - b), v); break;
            }
            case 36: set(rd, r[rs] & r[rt], merge(scaled(vr[rs]), scaled(vr[rt]))); break;
            case 37: set(rd, r[rs] | r[rt], !rt ? vr[rs] : !rs ? vr[rt] : merge(vr[rs], vr[rt])); break;
            case 38: { const int c = compared(a, b, any(vr[rs]), any(vr[rt]), 'e'); set(rd, r[rs] ^ r[rt], {0, any(vr[rs]), c}); break; }
            case 39: set(rd, ~(r[rs] | r[rt]), scaled(vr[rs])); break;
            case 42: set(rd, s64(r[rs]) < s64(r[rt]), {0, 0, compared(a, b, any(vr[rs]), any(vr[rt]), 'l')}); break;
            case 43: set(rd, r[rs] < r[rt], {0, 0, compared(a, b, any(vr[rs]), any(vr[rt]), 'u')}); break;
            case 20: set(rd, r[rt] << (a & 63)); break;
            case 22: set(rd, r[rt] >> (a & 63)); break;
            case 23: set(rd, s64(r[rt]) >> (a & 63)); break;
            case 44: case 45: set(rd, r[rs] + r[rt], merge(vr[rs], vr[rt])); break;
            case 46: case 47: set(rd, r[rs] - r[rt]); break;
            case 56: set(rd, r[rt] << sa); break;
            case 58: set(rd, r[rt] >> sa); break;
            case 59: set(rd, s64(r[rt]) >> sa); break;
            case 60: set(rd, r[rt] << (sa + 32), vr[rt]); break;
            case 62: set(rd, r[rt] >> (sa + 32), vr[rt]); break;
            case 63: set(rd, s64(r[rt]) >> (sa + 32), vr[rt]); break;
            default: throw Discard{"instruction"};
            }
            break;
        }
        case 1: {
            const bool less = s64(r[rs]) < 0, likely = rt & 2;
            int c = vr[rs].compare;
            if (c < 0 || compares[c].kind != 'e') c = compared(u32(r[rs]), 0, any(vr[rs]), 0, 'l');
            if (rt & 16) throw Discard{"instruction"};
            if (rt > 3) throw Discard{"instruction"};
            branch((rt & 1) ? !less : less, likely, c);
            break;
        }
        case 2: next = (here & 0xF0000000) | (w & 0x03FFFFFF) << 2; break;
        case 3: delay((here & 0xF0000000) | (w & 0x03FFFFFF) << 2, {}); break;
        case 4: case 5: case 20: case 21: {
            const bool equal = r[rs] == r[rt];
            int c = -1;
            if (!rt && vr[rs].compare >= 0) c = vr[rs].compare;
            else if (!rs && vr[rt].compare >= 0) c = vr[rt].compare;
            else c = compared(u32(r[rs]), u32(r[rt]), any(vr[rs]), any(vr[rt]), 'e');
            branch((op & 1) ? !equal : equal, op >= 20, c);
            break;
        }
        case 6: case 7: case 22: case 23: {
            const bool below = s64(r[rs]) <= 0;
            const int c = compared(u32(r[rs]), 1, any(vr[rs]), 0, 'l');
            branch((op & 1) ? !below : below, op >= 20, c);
            break;
        }
        case 8: case 9: set(rt, s32(at), !rs ? Value{} : Value{vr[rs].direct, vr[rs].scaled, -1}); break;
        case 24: case 25: set(rt, r[rs] + s64(imm), vr[rs]); break;
        case 10: set(rt, s64(r[rs]) < imm, {0, 0, compared(u32(r[rs]), u32(imm), any(vr[rs]), 0, 'l')}); break;
        case 11: set(rt, r[rs] < u64(s64(imm)), {0, 0, compared(u32(r[rs]), u32(imm), any(vr[rs]), 0, 'u')}); break;
        case 12: set(rt, r[rs] & u32(w & 0xFFFF), {0, any(vr[rs]), compared(u32(r[rs]), w & 0xFFFF, any(vr[rs]), 0, 'm')}); break;
        case 13: set(rt, r[rs] | u32(w & 0xFFFF), vr[rs]); break;
        case 14: set(rt, r[rs] ^ u32(w & 0xFFFF), {0, any(vr[rs]), compared(u32(r[rs]), w & 0xFFFF, any(vr[rs]), 0, 'e')}); break;
        case 15: set(rt, s32(w << 16)); break;
        case 32: case 36: { need(at, 1, rs, false); const u32 v = read(at, 'b') >> (3 - (at & 3)) * 8;
            const Value o = origin(at); set(rt, op == 32 ? s64(int8_t(v)) : s64(u8(v)), {0, o.direct == cell(at & ~3u, 4) ? cell(at, 1) : any(o), -1}); break; }
        case 33: case 37: { need(at, 2, rs, false); const u32 v = read(at, 'b') >> (2 - (at & 2)) * 8;
            const Value o = origin(at); set(rt, op == 33 ? s64(int16_t(v)) : s64(uint16_t(v)), {0, o.direct == cell(at & ~3u, 4) ? cell(at, 2) : any(o), -1}); break; }
        case 35: case 39: { need(at, 4, rs, false); const u32 v = read(at, 'w'); set(rt, op == 35 ? s64(s32(v)) : s64(v), origin(at)); break; }
        case 40: need(at, 1, rs, true); write(at, 1, u32(r[rt]), vr[rt]); break;
        case 41: need(at, 2, rs, true); write(at, 2, u32(r[rt]), vr[rt]); break;
        case 43: need(at, 4, rs, true); if (rs == 29 && (u32(r[rt]) == 0xBAD00000 + rt * 4 || rt == 31)) save(at, 4); write(at, 4, u32(r[rt]), vr[rt]); break;
        case 34: need(at & ~3u, 4, rs, false); { read(at, 'b'); set(rt, do_lwl(rdram, r[rt], imm, r[rs]), {}); } break;
        case 38: need(at & ~3u, 4, rs, false); { read(at, 'b'); set(rt, do_lwr(rdram, r[rt], imm, r[rs]), {}); } break;
        case 42: need(at & ~3u, 4, rs, true); read(at, 'b'); do_swl(rdram, imm, r[rs], r[rt]); touch(at); break;
        case 46: need(at & ~3u, 4, rs, true); read(at, 'b'); do_swr(rdram, imm, r[rs], r[rt]); touch(at); break;
        case 26: need(at & ~7u, 8, rs, false); read(at & ~7u, 'b'); read((at & ~7u) + 4, 'b'); set(rt, do_ldl(rdram, r[rt], imm, r[rs]), {}); break;
        case 27: need(at & ~7u, 8, rs, false); read(at & ~7u, 'b'); read((at & ~7u) + 4, 'b'); set(rt, do_ldr(rdram, r[rt], imm, r[rs]), {}); break;
        case 44: need(at & ~7u, 8, rs, true); read(at & ~7u, 'b'); read((at & ~7u) + 4, 'b'); do_sdl(rdram, imm, r[rs], r[rt]); touch(at & ~7u); touch((at & ~7u) + 4); break;
        case 45: need(at & ~7u, 8, rs, true); read(at & ~7u, 'b'); read((at & ~7u) + 4, 'b'); do_sdr(rdram, imm, r[rs], r[rt]); touch(at & ~7u); touch((at & ~7u) + 4); break;
        case 47: break; // cache maintenance has no effect on coherent memory
        case 55: need(at, 8, rs, false); { const u64 h = read(at, 'w'); set(rt, h << 32 | read(at + 4, 'w')); } break;
        case 63: need(at, 8, rs, true); write(at, 4, u32(r[rt] >> 32), {}); write(at + 4, 4, u32(r[rt]), {}); break;
        case 49: need(at, 4, rs, false); f[rt] = read(at, 'f'); vf[rt] = origin(at); break;
        case 57: need(at, 4, rs, true); write(at, 4, f[rt], vf[rt]); break;
        case 53: need(at, 8, rs, false); f[rt | 1] = read(at, 'f'); f[rt & ~1] = read(at + 4, 'f'); vf[rt & ~1] = {}; break;
        case 61: need(at, 8, rs, true); if (rs == 29 && rt >= 20) save(at, 8); write(at, 4, f[rt | 1], {}); write(at + 4, 4, f[rt & ~1], {}); break;
        case 17: {
            const int fs = rd, ft = rt, fd = sa, fn = w & 63;
            if (rs == 0) { set(rt, s32(f[fs]), vf[fs]); break; }
            if (rs == 4) { f[fs] = u32(r[rt]); vf[fs] = vr[rt]; break; }
            if (rs == 1) { set(rt, std::bit_cast<s64>(db(fs))); break; }
            if (rs == 5) { set_db(fs, std::bit_cast<double>(r[rt])); break; }
            if (rs == 2) { set(rt, s32(fcr31)); break; }
            if (rs == 6) { fcr31 = u32(r[rt]); break; }
            if (rs == 8) { branch(cc == bool(rt & 1), rt & 2, cc_compare); break; }
            const auto finite = [](double v) { if (std::isnan(v)) throw Discard{"nan"}; return v; };
            const auto put = [&](float v, Value from) { finite(v); f[fd] = std::bit_cast<u32>(v); vf[fd] = {0, any(from), -1}; };
            if (rs == 16) {
                const float a = fl(fs), b = fl(ft);
                if (fn >= 48) {
                    finite(a); finite(b);
                    cc = ((fn & 4) && a < b) || ((fn & 2) && a == b);
                    cc_compare = compared(f[fs], f[ft], any(vf[fs]), any(vf[ft]), 'f');
                    break;
                }
                const auto either = [&] { return any(vf[fs]) ? vf[fs] : vf[ft]; };
                switch (fn) {
                case 0: put(a + b, either()); break;
                case 1: put(a - b, either()); break;
                case 2: put(a * b, either()); break;
                case 3: if (b == 0) throw Discard{"division"}; put(a / b, either()); break;
                case 4: if (a < 0) throw Discard{"nan"}; put(std::sqrt(a), vf[fs]); break;
                case 5: put(std::fabs(a), vf[fs]); break;
                case 6: f[fd] = f[fs]; vf[fd] = vf[fs]; break;
                case 7: f[fd] = f[fs] ^ 0x80000000u; finite(a); vf[fd] = {0, any(vf[fs]), -1}; break;
                case 12: f[fd] = u32(to_int(a, 0)); vf[fd] = scaled(vf[fs]); break;
                case 13: f[fd] = u32(to_int(a, 1)); vf[fd] = scaled(vf[fs]); break;
                case 14: f[fd] = u32(to_int(a, 2)); vf[fd] = scaled(vf[fs]); break;
                case 15: f[fd] = u32(to_int(a, 3)); vf[fd] = scaled(vf[fs]); break;
                case 33: set_db(fd, a); vf[fd & ~1] = vf[fs]; break;
                case 36: {
                    // The unsigned conversion idiom clears bit 31 by watching the overflow flag.
                    if (fcr31 & 0xF80) {
                        const bool over = !(a > -2147483649.0f && a < 2147483648.0f);
                        fcr31 = (fcr31 & ~0x7Cu) | (over ? 0x40 : 0);
                        f[fd] = over ? 0x7FFFFFFF : u32(to_int(a, fcr31 & 3));
                    } else f[fd] = u32(to_int(a, fcr31 & 3));
                    vf[fd] = scaled(vf[fs]);
                    break;
                }
                case 9: case 37: { if (std::fabs(a) > 9e18f) throw Discard{"float range"};
                    set_db(fd, std::bit_cast<double>(fn == 9 ? s64(a) : s64(std::nearbyint(a)))); break; }
                default: throw Discard{"instruction"};
                }
                break;
            }
            if (rs == 17) {
                const double a = db(fs), b = db(ft);
                const auto put_d = [&](double v) { finite(v); set_db(fd, v); vf[fd & ~1] = {0, any(vf[fs & ~1]), -1}; };
                if (fn >= 48) { finite(a); finite(b); cc = ((fn & 4) && a < b) || ((fn & 2) && a == b);
                    const float x = float(a), y = float(b);
                    cc_compare = compared(std::bit_cast<u32>(x), std::bit_cast<u32>(y), any(vf[fs & ~1]), any(vf[ft & ~1]), 'f'); break; }
                switch (fn) {
                case 0: put_d(a + b); break;
                case 1: put_d(a - b); break;
                case 2: put_d(a * b); break;
                case 3: if (b == 0) throw Discard{"division"}; put_d(a / b); break;
                case 4: if (a < 0) throw Discard{"nan"}; put_d(std::sqrt(a)); break;
                case 5: put_d(std::fabs(a)); break;
                case 6: set_db(fd, a); vf[fd & ~1] = vf[fs & ~1]; break;
                case 7: put_d(-a); break;
                case 12: case 13: case 14: case 15: f[fd] = u32(to_int(a, fn - 12)); vf[fd] = scaled(vf[fs & ~1]); break;
                case 32: put(float(a), vf[fs & ~1]); break;
                case 36:
                    if (fcr31 & 0xF80) {
                        const bool over = !(a > -2147483649.0 && a < 2147483648.0);
                        fcr31 = (fcr31 & ~0x7Cu) | (over ? 0x40 : 0);
                        f[fd] = over ? 0x7FFFFFFF : u32(to_int(a, fcr31 & 3));
                    } else f[fd] = u32(to_int(a, fcr31 & 3));
                    vf[fd] = scaled(vf[fs & ~1]); break;
                case 9: case 37: if (std::fabs(a) > 9e18) throw Discard{"float range"};
                    set_db(fd, std::bit_cast<double>(fn == 9 ? s64(a) : s64(std::nearbyint(a)))); break;
                default: throw Discard{"instruction"};
                }
                break;
            }
            if (rs == 20) {
                const s32 v = s32(f[fs]);
                if (fn == 32) { f[fd] = std::bit_cast<u32>(float(v)); vf[fd] = {0, any(vf[fs]), -1}; }
                else if (fn == 33) { set_db(fd, v); vf[fd & ~1] = {0, any(vf[fs]), -1}; }
                else throw Discard{"instruction"};
                break;
            }
            if (rs == 21) {
                const s64 v = std::bit_cast<s64>(db(fs));
                if (fn == 32) { f[fd] = std::bit_cast<u32>(float(v)); vf[fd] = {}; }
                else if (fn == 33) set_db(fd, double(v));
                else throw Discard{"instruction"};
                break;
            }
            throw Discard{"instruction"};
        }
        default: throw Discard{"instruction"};
        }
        r[0] = 0;
        // Calls take effect after their delay slot has run.
        if (pending && here == pending_slot) {
            pending = false;
            call(pending_target, pending_base);
            pc = here + 4;
            next = pc + 4;
        }
    }
}

constexpr u32 menu_page = 0x80099828, menu_pages = 0x2E;
u32 new_pointer(Random& r);
Input base_input(Random& r, const Function& f) {
    Input in;
    for (int i = 4; i < 8; ++i) in.registers[i] = plausible_word(r);
    for (int i : {44, 46}) in.registers[i] = std::bit_cast<u32>(plausible_float(r));
    for (int i = 8; i < 24; ++i) if (register_inputs(f.address) >> i & 1) in.registers[i] = plausible_word(r);
    // The menus switch on the page number, which chance rarely makes a valid one.
    // It is a global, and the second argument of the functions a page change calls.
    if (f.address >= 0x8004DC00 && f.address < 0x8006A800) {
        if (r.chance(60)) in.cells[menu_page] = r.below(menu_pages);
        if (r.chance(30)) in.registers[4 + r.below(2)] = r.below(menu_pages);
    }
    // The track loops walk 32-byte items from a first to a last pointer, which
    // the search would rarely place a whole number of items apart.
    if (const u32 a = f.address; a == 0x80027A20 || a == 0x80027A3C || a == 0x80029310 || a == 0x8002932C) {
        const u32 job = new_pointer(r), first = new_pointer(r), last = first + 32 * (1 + r.below(4));
        in.registers[4] = job; in.registers[13] = first; in.registers[14] = last;
        in.cells[job + 0x18] = first; in.cells[job + 0x1C] = last;
    }
    // The code patcher scans until a return instruction, which the search would
    // hardly ever place near its marked instructions.
    if (f.address == 0x80037F20) {
        const u32 code = new_pointer(r), length = 24 + r.below(24), base = r.below(4);
        in.registers[4] = code;
        for (u32 i = 0; i < length; ++i) {
            const u32 reg = r.chance(80) ? base : r.below(32), other = r.below(32);
            u32 v = plausible_word(r);
            switch (r.below(6)) {
            case 0: v = 0x38000000 | reg << 21 | other << 16 | r.below(5) << 12 | 0xBFD; break; // marker
            case 1: v = reg << 11 | other << 21 | 0x25; break;                                   // move
            case 2: v = 0xA0000000 | r.next() >> 4; break;                                       // store
            }
            in.cells[code + i * 4] = v;
        }
        for (u32 i = 0; i < 12; ++i) in.cells[code + (length + i) * 4] = 0x03E00008;
    }
    // The voice mixers address a sample window by its megabyte.
    if (is_mixer(f.address)) {
        const u32 state = new_pointer(r);
        in.registers[4] = state; in.registers[5] = arena >> 20; in.registers[6] = new_pointer(r); in.registers[7] = 2 + 2 * r.below(16);
        for (u32 voice : {state, state + 0x68}) { in.cells[voice] = r.below(0x1000); in.cells[voice + 8] = r.below(0x40000); }
    }
    return in;
}

constexpr u32 windows[][2] = {{data_low, globals + globals_size - data_low}, {arena, arena_size}, {stack, stack_size}, {banks, banks_size}};
constexpr int window_count = 4;
int window_of(u32 at) { return at >= banks ? 3 : at >= stack ? 2 : at >= arena ? 1 : 0; }
std::vector<u8> pristine[window_count], after[window_count];
std::vector<u8> defined_image;
u8* host(u32 at) { return rdram + (at - 0x80000000); }
int arena_memory = -1; // the arena is a file, so that a ring can show the same pages
bool open_rings(bool open) {
    if (open == rings_open) return true;
    for (const auto& [address, page] : rings) {
        void* shown = open ? mmap(host(address), ring_size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, arena_memory, page - arena)
            : mmap(host(address), ring_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED, -1, 0);
        if (shown == MAP_FAILED) return false;
    }
    rings_open = open;
    return true;
}

void reset_touched() {
    for (u32 at : touched) {
        if (at < data_low) { defined[slot(at)] = 1; shadow[slot(at)] = {}; continue; }
        const int w = window_of(at);
        std::memcpy(host(at), pristine[w].data() + (at - windows[w][0]), 4);
        defined[slot(at)] = defined_image[slot(at)];
        shadow[slot(at)] = {};
    }
    touched.clear();
}
void reset_all() { for (int w = 0; w < window_count; ++w) std::memcpy(host(windows[w][0]), pristine[w].data(), windows[w][1]); }
void apply(const Input& in, bool track) {
    for (auto [at, v] : in.cells) {
        word(at) = v;
        if (track) { touched.push_back(at); defined[slot(at)] = 1; }
    }
}

u32 new_pointer(Random& r) {
    const u32 used = 8 + r.below(4);
    return arena + chunk * (r.chance(25) ? r.below(used) : r.below(chunks - 4)) + (r.chance(80) ? 0x100 : 0x100 + 16 * r.below(64));
}
bool usable_pointer(u32 v) { return (v >= arena && v < arena + arena_size) || (v >= code_high && v < globals + globals_size) || in_stack(v); }
u32 origin_value(const Input& in, Origin o) {
    if (o < 64) { auto it = in.registers.find(int(o)); return it == in.registers.end() ? 0 : it->second; }
    if (o < 0x10000) { auto it = in.results.find(o - 64); return it == in.results.end() ? 0 : u32(it->second); }
    const u32 at = o & ~0x30000000u, size = o >> 28 & 3;
    auto it = in.cells.find(at & ~3u);
    if (at < data_low) return word(at & ~3u);
    const u32 v = it != in.cells.end() ? it->second : [&] { u32 x; const int w = window_of(at);
        std::memcpy(&x, pristine[w].data() + ((at & ~3u) - windows[w][0]), 4); return x; }();
    if (size == 1) return u8(v >> (3 - (at & 3)) * 8);
    if (size == 2) return uint16_t(v >> (2 - (at & 2)) * 8);
    return v;
}
// No code stores to this range: strings, jump tables and the compiler's float
// literals. A draft loads its literals from here, so changing one is a cheap
// way to steer a branch. Recovered source writes them as C++ constants, so
// for it they keep their ROM values.
constexpr u32 literals_low = 0x80099F24, literals_high = 0x8009FFF4;
bool literals_fixed = false;
bool fixed_origin(Origin o) {
    const u32 at = o & ~0x30000000u;
    return literals_fixed && o >= 0x10000 && at >= literals_low && at < literals_high;
}
bool set_origin(Input& in, Origin o, u32 value) {
    if (!o || o == 63 || fixed_origin(o)) return false;
    if (o < 64) { in.registers[o] = value; return true; }
    if (o < 0x10000) { u64& v = in.results[o - 64]; v = (v & 0xFFFFFFFF00000000ull) | value; return true; }
    const u32 at = o & ~0x30000000u, size = o >> 28 & 3, aligned = at & ~3u;
    if (at >= code_low && at < code_high) return false;
    if (!valid(aligned, 4) || aligned < data_low) return false;
    if (in_stack(aligned) && aligned < entry_sp - 0x2000) return false;
    u32 v = origin_value(in, cell(aligned, 4));
    if (size == 1) { const int s = (3 - (at & 3)) * 8; v = (v & ~(0xFFu << s)) | (value & 0xFF) << s; }
    else if (size == 2) { const int s = (2 - (at & 2)) * 8; v = (v & ~(0xFFFFu << s)) | (value & 0xFFFF) << s; }
    else v = value;
    in.cells[aligned] = v;
    return true;
}

bool repair(Input& in, const Fixup& bad, Random& r) {
    if (bad.call) return set_origin(in, bad.direct ? bad.direct : bad.scaled, indirect);
    const bool direct_ok = bad.direct && usable_pointer(origin_value(in, bad.direct));
    if (bad.direct && (!direct_ok || (!bad.scaled && r.chance(70)))) return set_origin(in, bad.direct, new_pointer(r));
    if (bad.scaled) {
        if (r.chance(6)) return set_origin(in, bad.scaled, new_pointer(r));
        return set_origin(in, bad.scaled, r.below(r.chance(50) ? 2 : 8));
    }
    if (bad.direct) return set_origin(in, bad.direct, new_pointer(r));
    return false;
}

// Changes the operands of a comparison so that it may go the other way.
void solve(Input& in, const Branch& b, Random& r) {
    if (!b.known) return;
    Compare c = b.compare;
    if (fixed_origin(c.oa)) c.oa = 0;
    if (fixed_origin(c.ob)) c.ob = 0;
    if (!c.oa && !c.ob) return;
    const bool first = c.oa && (!c.ob || r.chance(60));
    const Origin o = first ? c.oa : c.ob;
    const u32 have = first ? c.a : c.b, other = first ? c.b : c.a;
    if (c.kind == 'f') {
        const float x = std::bit_cast<float>(have), y = std::bit_cast<float>(other);
        const float v = std::bit_cast<float>(origin_value(in, o));
        const float d = r.pick_delta();
        float want = r.chance(70) ? y + d : -x;
        float next = r.chance(60) && std::isfinite(v) ? v + (want - x) : want;
        if (r.chance(15) && x != 0) next = v * (want / x);
        if (std::isfinite(next)) set_origin(in, o, std::bit_cast<u32>(next));
        return;
    }
    if (c.kind == 'm') {
        const u32 v = origin_value(in, o);
        const u32 bit = c.b & (r.chance(50) ? ~0u : r.next());
        set_origin(in, o, r.chance(40) ? v ^ bit : r.chance(50) ? v | bit : v & ~bit);
        return;
    }
    u32 want = other + u32(s32(r.below(3)) - 1);
    if (r.chance(30)) want = other;
    if ((c.kind == 'u' || c.kind == 'l') && first && other > 1 && other < 0x200 && r.chance(60)) want = r.below(other);
    if (c.kind == 'l' && r.chance(20)) want = u32(-s32(1 + r.below(4)));
    const u32 v = origin_value(in, o);
    set_origin(in, o, r.chance(50) ? want : v + (want - have));
}

std::string discard_reason;
std::chrono::steady_clock::time_point deadline;
std::map<std::string, int> discards;
Machine finished;

// Runs the ROM body until an input is found on which it is well defined.
bool reference(const Function& f, Random& r) {
    for (int attempt = 0; attempt < 120; ++attempt) {
        reset_touched();
        branches.clear(); compares.clear();
        trial.calls.clear(); trial.seen.clear(); trial.nested = 0;
        apply(trial.input, true);
        trial.disturbed.clear();
        for (auto& [at, v] : trial.input.cells) trial.disturbed.push_back(at);
        u32 budget = trial.execute ? 400000 : 60000;
        Random lazy{r.next() * 0x10001ull + 7};
        Machine m;
        m.budget = &budget; m.lazy = &lazy; m.mixing = is_mixer(f.address);
        for (int i = 1; i < 32; ++i) { m.r[i] = s32(0xBAD00000 + i * 4); m.f[i] = std::bit_cast<u32>(1.5f + float(i)); }
        for (auto [i, v] : trial.input.registers) {
            if (i < 32) { m.r[i] = s32(v); m.vr[i] = {Origin(i), 0, -1}; }
            else { m.f[i - 32] = v; m.vf[i - 32] = {Origin(i), 0, -1}; }
        }
        m.r[29] = s32(entry_sp); m.r[31] = s32(return_address);
        native_mode = false;
        saved_slots.reset();
        if (f.address == 0x800720B0) m.past_array = entry_sp - 8; // its table ends there; a bad Pak links further
        std::fesetround(FE_TONEAREST);
        if (std::chrono::steady_clock::now() > deadline) break;
        try {
            m.run(f.address);
            finished = m;
            return true;
        } catch (const Finished&) {
            finished = m;
            return true;
        } catch (const Discard& d) {
            discard_reason = d.reason;
            if (!std::strcmp(d.reason, "budget") && trial.calls.size() >= 2) { trial.call_limit = u32(trial.calls.size()); continue; }
            if (!std::strcmp(d.reason, "budget") && !branches.empty() && attempt < 100) { solve(trial.input, branches[branches.size() - 1 - r.below(std::min<u32>(u32(branches.size()), 4))], r); continue; }
            if ((!std::strcmp(d.reason, "division") || !std::strcmp(d.reason, "nan") || !std::strcmp(d.reason, "float range")) && attempt < 40 && !trial.input.cells.empty()) {
                for (int k = 0; k < 3; ++k) {
                    auto it = trial.input.cells.begin(); std::advance(it, r.below(u32(trial.input.cells.size())));
                    if (it->second >> 24 != 0x80) it->second = r.chance(50) ? std::bit_cast<u32>(plausible_float(r)) : 1 + r.below(9);
                }
                if (r.chance(30)) for (int i : {44, 46}) trial.input.registers[i] = std::bit_cast<u32>(plausible_float(r));
                for (auto& [k, v] : trial.input.results) if (r.chance(20)) v = (1 + r.below(9)) | u64(std::bit_cast<u32>(plausible_float(r))) << 32;
                continue;
            }
            break;
        } catch (const Fixup& bad) {
            discard_reason = "unrepaired address";
            if (!repair(trial.input, bad, r)) break;
        }
    }
    ++discards[discard_reason];
    return false;
}

sigjmp_buf escape;
volatile sig_atomic_t escaping;
const char* fault_kind;
u32 fault_address, refused_range;
void on_signal(int signal, siginfo_t* info, void*) {
    if (!escaping) { std::fprintf(stderr, "driver fault, signal %d\n", signal); std::signal(signal, SIG_DFL); raise(signal); }
    fault_kind = signal == SIGALRM ? "endless loop" : signal == SIGABRT ? "guest range check" : "bad access";
    fault_address = u32(reinterpret_cast<u8*>(info->si_addr) - rdram + 0x80000000);
    siglongjmp(escape, 1);
}

std::vector<Call> native_calls;
std::string failure;
const char* inconclusive; // why a clean input says nothing about the native body
char text[512];
template <typename... A> void fail(const char* format, A... a) { if (failure.empty()) { std::snprintf(text, sizeof text, format, a...); failure = text; } }

struct Mismatch {};
bool native(const Function& f) {
    for (int w = 0; w < window_count; ++w) std::memcpy(after[w].data(), host(windows[w][0]), windows[w][1]);
    reset_all();
    apply(trial.input, false);
    native_calls.clear(); failure.clear(); inconclusive = nullptr; trial.nested = 0;
    native_mode = true;
    static recomp_context ctx;
    std::memset(&ctx, 0, sizeof ctx);
    ctx.f_odd = &ctx.f0.u32h;
    gpr* g = &ctx.r0; fpr* p = &ctx.f0;
    for (int i = 1; i < 32; ++i) { g[i] = s32(0xBAD00000 + i * 4); }
    for (int i = 0; i < 32; ++i) p[i].u64 = 0;
    for (auto [i, v] : trial.input.registers) { if (i < 32) g[i] = s32(v); else p[i - 32].u32l = v; }
    g[29] = s32(entry_sp); g[31] = s32(return_address);
    bool stopped = false;
    const itimerval on{{0, 0}, {1, 0}}, off{};
    if (sigsetjmp(escape, 1) == 0) {
        escaping = 1;
        setitimer(ITIMER_REAL, &on, nullptr);
        try { f.body(rdram, &ctx); } catch (const Finished&) { stopped = true; } catch (const Mismatch&) {}
        // Every call was checked before its callee ran, so a callee that only fails
        // here read storage that nothing had written, such as its own stack.
        catch (const Discard&) { inconclusive = "uninitialized callee"; } catch (const Fixup&) { inconclusive = "uninitialized callee"; }
    } else if (!std::strcmp(fault_kind, "guest range check") && !valid(refused_range, 1)) {
        // The ROM body only handed this pointer on; recovered source checks it.
        inconclusive = "refused pointer";
    } else fail("native %s at %08x after %zu calls", fault_kind, fault_address, native_calls.size());
    escaping = 0;
    setitimer(ITIMER_REAL, &off, nullptr);
    native_mode = false;
    if (!failure.empty() || inconclusive) return false;
    if (native_calls.size() != trial.calls.size()) {
        const auto next = trial.calls.size() > native_calls.size() ? trial.calls[native_calls.size()].target : 0;
        fail("native made %zu calls, ROM %zu (next ROM call %08x)", native_calls.size(), trial.calls.size(), next);
        return false;
    }
    if (stopped) goto memory;
    if ((f.result & 1) && u32(ctx.r2) != u32(finished.r[2])) fail("v0 %08x, ROM %08x", u32(ctx.r2), u32(finished.r[2]));
    if ((f.result & 2) && u32(ctx.r3) != u32(finished.r[3])) fail("v1 %08x, ROM %08x", u32(ctx.r3), u32(finished.r[3]));
    if ((f.result & 4) && ctx.f0.u32l != finished.f[0]) fail("f0 %g (%08x), ROM %g (%08x)", ctx.f0.fl, ctx.f0.u32l, finished.fl(0), finished.f[0]);
    if (u32(ctx.r29) != entry_sp) fail("sp %08x on return", u32(ctx.r29));
memory:
    for (int w = 0; w < window_count; ++w) {
        const u32 skip = w == 2 ? entry_sp + 16 + f.stack * 4 - stack : 0;
        if (std::memcmp(after[w].data() + skip, host(windows[w][0]) + skip, windows[w][1] - skip) == 0) continue;
        for (u32 i = skip; i < windows[w][1]; i += 4) {
            u32 a; std::memcpy(&a, after[w].data() + i, 4);
            const u32 at = windows[w][0] + i;
            if (a == word(at)) continue;
            const Value o = {};
            (void)o;
            fail("[%08x] = %08x, ROM %08x", at, word(at), a);
            break;
        }
    }
    return failure.empty();
}
std::string describe(const Input& in) {
    std::string s;
    for (auto [i, v] : in.registers) { std::snprintf(text, sizeof text, "%s%d=%08x ", i < 32 ? "r" : "f", i < 32 ? i : i - 32, v); s += text; }
    return s;
}
}

extern "C" recomp_func_t* get_function(int32_t address);
namespace { u32 looked_up; }
extern "C" void wdc_oracle_indirect(uint8_t*, recomp_context*) {}
extern "C" recomp_func_t* get_function(int32_t address) { looked_up = u32(address); return wdc_oracle_indirect; }

// Every call a recovered body makes arrives here (src/guest_call.h).
// Inputs that reach a break in the ROM body are discarded beforehand.
extern "C" void do_break(uint32_t) { __builtin_trap(); }

extern "C" void wdc_oracle_range(uint32_t address) { refused_range = address; }
extern "C" void wdc_oracle_call(recomp_func_t* body, uint8_t*, recomp_context* ctx, int count, int floats) {
    u32 target = looked_up;
    if (body != wdc_oracle_indirect) {
        const auto it = by_body.find(body);
        if (it == by_body.end()) { fail("call to an unknown function"); throw Mismatch{}; }
        target = it->second->address;
    }
    Machine m;
    gpr* g = &ctx->r0; fpr* p = &ctx->f0;
    for (int i = 0; i < 32; ++i) { m.r[i] = g[i]; if (i % 2 == 0) { m.f[i] = p[i].u32l; m.f[i + 1] = p[i].u32h; } }
    const u32 k = u32(native_calls.size());
    Call record{target, u32(g[29]), {}};
    const auto known = by_address.find(target);
    if (known != by_address.end()) argument_words(known->second, known->second->live, known->second->stack, m.r, m.f, record.arguments);
    if (k >= trial.calls.size()) { fail("extra call %zu to %08x", size_t(k), target); throw Mismatch{}; }
    const Call& want = trial.calls[k];
    if (want.target != target) { fail("call %u to %08x, ROM calls %08x", k, target, want.target); throw Mismatch{}; }
    if (want.sp != record.sp) { fail("call %u to %08x with sp %08x, ROM %08x", k, target, record.sp, want.sp); throw Mismatch{}; }
    if (known == by_address.end()) {
        // An indirect callee has no known signature: compare what the body passes.
        record.arguments = want.arguments;
        for (int i = 0; i < std::min(count, 4); ++i) record.arguments[i < floats ? 4 + i : i] = i < floats ? m.f[12 + 2 * i] : u32(m.r[4 + i]);
    }
    for (size_t i = 0; i < record.arguments.size(); ++i)
        if (record.arguments[i] != want.arguments[i] && !(want.unset >> i & 1)) {
            fail("call %u to %08x argument %zu is %08x, ROM %08x", k, target, i, record.arguments[i], want.arguments[i]); throw Mismatch{};
        }
    // A vector copy looks at nothing else, so stores the compiler moved across
    // the call are compared at the next one instead.
    if (target != vector_copy && hash_touched(trial.seen[k].first) != trial.seen[k].second) {
        capture_call = int(k); capture(native_image);
        fail("call %u to %08x sees different memory", k, target); throw Mismatch{};
    }
    native_calls.push_back(record);
    if (native_calls.size() >= trial.call_limit) throw Finished{};
    u32 budget = 400000;
    Random none{0};
    m.budget = &budget; m.lazy = &none;
    // The native side replays the callee from ROM without recording it again.
    const Function* callee = known == by_address.end() ? nullptr : known->second;
    if (trial.execute && callee && runnable(callee)) {
        m.depth = 1;
        // Arguments stay native, so one that was not passed still shows.
        for (int i = 1; i < 32; ++i) if (i < 4 || (i > 7 && i != 29)) m.r[i] = want.registers[i];
        for (int i = 0; i < 32; ++i) if (i < 12 || i > 15) m.f[i] = want.floats[i];
        m.r[31] = s32(return_address);
        m.run(target);
        const gpr sp = g[29], ra = g[31];
        for (int i = 0; i < 32; ++i) { if (i < 16 || i == 24 || i == 25) g[i] = m.r[i]; if (i % 2 == 0 && i < 20) { p[i].u32l = m.f[i]; p[i].u32h = m.f[i + 1]; } }
        g[29] = sp; g[31] = ra;
        return;
    }
    if (!pure(target)) disturb_globals(k);
    if (target == pak_ports && valid(u32(g[5]), 1)) rdram[(u32(g[5]) - 0x80000000) ^ 3] = u8(stub_ports(k));
    const u64 result = stub_result(k);
    for (int i : {1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25}) g[i] = s32(0xDEAD0000 + i);
    for (int i = 0; i < 20; i += 2) { p[i].u32l = 0x7FC00000 + i; p[i].u32h = 0x7FC00001 + i; }
    g[2] = s32(result); g[3] = s32(result * 31); p[0].u32l = u32(result >> 32); p[0].u32h = 0;
}

namespace {
// A `required` body gets up to 15 times the time to reach enough clean inputs,
// and fails without them: range checks that refuse everything prove nothing.
constexpr int enough = 20;
int check(const Function& f, int trials, double seconds, bool required, bool verbose) {
    Random r{f.address * 0x5851F42Dull};
    initialised.clear(); covered.clear(); edges.clear(); discards.clear();
    if (!open_rings(f.address == ring_writer)) { std::fprintf(stderr, "cannot map the sample rings: %s\n", std::strerror(errno)); std::exit(2); }
    std::vector<Input> corpus;
    std::map<std::pair<u32, bool>, std::vector<std::pair<Input, Branch>>> open; // one side of a branch still unseen
    int clean = 0, bad = 0;
    std::string first, where;
    const auto after = [start = std::chrono::steady_clock::now()](double wait) {
        return start + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(wait));
    };
    const auto usual = after(seconds);
    deadline = required ? after(seconds * 120) : usual;
    for (int t = 0; t < trials && bad < 3; ++t) {
        const auto now = std::chrono::steady_clock::now();
        if (now > deadline || (now > usual && clean >= enough)) break;
        trial = {};
        trial.seed = r.next();
        const u32 mode = r.below(10);
        trial.execute = mode < 4 || (t < 12 && (t & 1));
        trial.disturb = mode >= 7 && t > 12;
        std::vector<std::pair<u32, bool>> targets;
        for (auto& [edge, list] : open) if (!edges.count({edge.first, !edge.second})) targets.push_back(edge);
        if (!targets.empty() && r.chance(65)) {
            auto& list = open[targets[r.below(u32(targets.size()))]];
            auto& [input, b] = list[r.below(u32(list.size()))];
            trial.input = input;
            solve(trial.input, b, r);
            if (r.chance(20)) solve(trial.input, b, r);
        } else if (!corpus.empty() && r.chance(60)) {
            trial.input = corpus[r.below(u32(corpus.size()))];
            auto& cells = trial.input.cells;
            for (int k = 0; k < 4 && !cells.empty(); ++k) {
                auto it = cells.begin(); std::advance(it, r.below(u32(cells.size())));
                if (it->second >> 24 == 0x80) continue;
                const float x = std::fabs(std::bit_cast<float>(it->second));
                it->second = x > 1e-6f && x < 1e6f ? std::bit_cast<u32>(plausible_float(r)) : r.chance(50) ? plausible_word(r) : plausible_bytes(r);
            }
            for (auto& [i, v] : trial.input.registers) if (v >> 24 != 0x80 && r.chance(30)) v = i > 32 ? std::bit_cast<u32>(plausible_float(r)) : plausible_word(r);
            if (r.chance(50)) trial.input.results.clear();
        } else trial.input = base_input(r, f);
        // Initialised data keeps its ROM value unless a trial changes it.
        if (!initialised.empty() && r.chance(35)) for (int k = 0; k < 6; ++k) {
            auto it = initialised.begin(); std::advance(it, r.below(u32(initialised.size())));
            if (word(*it) >> 24 != 0x80 && !fixed_origin(cell(*it, 4))) trial.input.cells[*it] = r.chance(60) ? plausible_word(r) : std::bit_cast<u32>(plausible_float(r));
        }
        const size_t before = edges.size(), cover = covered.size();
        if (!reference(f, r)) continue;
        const std::vector<Branch> seen = branches;
        for (const Branch& b : seen) {
            auto& list = open[{b.pc, b.taken}];
            if (b.known && list.size() < 6) list.push_back({trial.input, b});
            else if (b.known && r.chance(3)) list[r.below(6)] = {trial.input, b};
        }
        if (edges.size() > before || covered.size() > cover || corpus.size() < 4) corpus.push_back(trial.input);
        ++clean;
        if (native(f)) continue;
        if (inconclusive) { --clean; ++discards[inconclusive]; reset_all(); continue; }
        ++bad;
        if (verbose && bad == 1 && capture_call >= 0) {
            const std::string reason = failure;
            const Input saved = trial.input;
            rom_image.clear();
            if (reference(f, r) && rom_image.size() == native_image.size()) {
                int shown = 0;
                for (size_t i = 0; i < rom_image.size() && shown < 6; i += 4) {
                    u32 a, b; std::memcpy(&a, &native_image[i], 4); std::memcpy(&b, &rom_image[i], 4);
                    const u32 at = i < globals + globals_size - data_low ? data_low + u32(i) : arena + u32(i) - (globals + globals_size - data_low);
                    if (a != b) { std::printf("  at call %d [%08x] = %08x, ROM %08x\n", capture_call, at, a, b); ++shown; }
                }
            }
            failure = reason; trial.input = saved;
        }
        capture_call = -1;
        reset_all(); // drop stray native writes, which no later run would undo
        if (first.empty()) {
            first = failure;
            where = describe(trial.input);
            std::snprintf(text, sizeof text, "trial %d%s%s", t, trial.execute ? " run-callees" : "", trial.disturb ? " disturb" : ""); where += text;
        }
    }
    // Padding and unreachable tails after the last return are not code.
    u32 total = f.size / 4;
    while (total && word(f.address + total * 4 - 4) == 0 && !covered.count(f.address + total * 4 - 4)) --total;
    u32 hit = 0;
    for (u32 i = 0; i < total; ++i) hit += covered.count(f.address + i * 4);
    std::printf("%s %s clean=%d coverage=%u/%u", bad ? "FAIL" : clean >= enough ? "PASS" : "THIN", f.name, clean, hit, total);
    if (bad) std::printf(" : %s", first.c_str());
    if (clean < enough || verbose) for (auto& [reason, n] : discards) std::printf(" [%s %d]", reason.c_str(), n);
    std::printf("\n");
    if (verbose && bad) std::printf("  %s\n", where.c_str());
    if (verbose) {
        for (u32 i = 0; i < total; ++i) if (!covered.count(f.address + i * 4)) {
            u32 k = i; while (k + 1 < total && !covered.count(f.address + (k + 1) * 4)) ++k;
            std::printf("  not reached %08x..%08x\n", f.address + i * 4, f.address + k * 4); i = k;
        }
    }
    std::fflush(stdout);
    return bad != 0 || (required && clean < enough);
}
}

// oracle ROM [--trials N] [--seconds S] [--calls C] [--shard i/n] [--recovered] [address...]
// --recovered leaves out drafts.
int main(int argc, char** argv) {
    double seconds = 4;
    int trials = 400, shard = 0, shards = 1;
    bool recovered = false;
    std::set<u32> only;
    if (argc < 2) return 2;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--trials") trials = std::atoi(argv[++i]);
        else if (a == "--seconds") seconds = std::atof(argv[++i]);
        else if (a == "--calls") most_calls = u32(std::atoi(argv[++i]));
        else if (a == "--recovered") recovered = true;
        else if (a == "--shard") std::sscanf(argv[++i], "%d/%d", &shard, &shards);
        else {
            // A symbol or an address.
            const auto named = std::find_if(std::begin(functions), std::end(functions), [&](const Function& f) { return a == f.name; });
            only.insert(named != std::end(functions) ? named->address : u32(std::strtoul(argv[i], nullptr, 16)));
        }
    }
    std::ifstream file(argv[1], std::ios::binary);
    std::vector<char> rom(0x101000);
    if (!file.read(rom.data(), rom.size())) { std::fprintf(stderr, "cannot read the ROM\n"); return 2; }
    void* region = mmap(nullptr, 1ull << 33, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (region == MAP_FAILED) { std::fprintf(stderr, "cannot reserve guest memory: %s\n", std::strerror(errno)); return 2; }
    rdram = static_cast<u8*>(region) + (1ull << 32);
    const auto open_window = [](u32 address, u32 size) {
        if (mprotect(host(address), size, PROT_READ | PROT_WRITE) == 0) return true;
        std::fprintf(stderr, "cannot open guest memory %08x + %x: %s\n", address, size, std::strerror(errno));
        return false;
    };
    if (!open_window(globals, globals_size)) return 2;
    for (const auto& w : windows) if (!open_window(w[0], w[1])) return 2;
    arena_memory = memfd_create("arena", 0);
    if (arena_memory < 0 || ftruncate(arena_memory, arena_size) != 0 ||
        mmap(host(arena), arena_size, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED, arena_memory, 0) == MAP_FAILED) {
        std::fprintf(stderr, "cannot map the arena: %s\n", std::strerror(errno)); return 2;
    }
    for (const Function& f : functions) { by_address[f.address] = &f; by_body[f.body] = &f; }
    const u32 words = (globals_size + arena_size + stack_size + banks_size) / 4;
    defined.assign(words, 0); shadow.assign(words, {});
    for (u32 at = code_low; at + 4 <= globals + globals_size; at += 4) {
        const u32 o = at - code_low + 0x1000;
        word(at) = u32(u8(rom[o])) << 24 | u32(u8(rom[o + 1])) << 16 | u32(u8(rom[o + 2])) << 8 | u8(rom[o + 3]);
        defined[slot(at)] = 1;
    }
    // The entry point clears this range before anything else runs.
    bss_low = 0x800A2BE0; bss_high = 0x800E3850;
    for (u32 at = bss_low; at < globals + globals_size; at += 4) { word(at) = stack_noise(at); defined[slot(at)] = 0; }
    for (u32 at = arena; at < arena + arena_size; at += 4) word(at) = stack_noise(at);
    for (u32 at = banks; at < banks + banks_size; at += 4) word(at) = stack_noise(at);
    for (u32 at = stack; at < stack + stack_size; at += 4) { word(at) = stack_noise(at); defined[slot(at)] = at < entry_sp; }
    defined_image = defined;
    for (int w = 0; w < window_count; ++w) { pristine[w].assign(host(windows[w][0]), host(windows[w][0]) + windows[w][1]); after[w].resize(windows[w][1]); }
    struct sigaction action{};
    action.sa_sigaction = on_signal; action.sa_flags = SA_SIGINFO | SA_NODEFER;
    for (int s : {SIGSEGV, SIGBUS, SIGABRT, SIGALRM, SIGILL, SIGTRAP, SIGFPE}) sigaction(s, &action, nullptr);
    int failures = 0, n = 0;
    for (const Function& f : functions) {
        if (only.empty() ? !f.native || (recovered && f.native != 2) || n++ % shards != shard : !only.count(f.address)) continue;
        literals_fixed = f.native == 2;
        failures += check(f, trials, seconds, recovered, !only.empty());
    }
    return failures != 0;
}
