// Differential test for every body in src/native_functions.h that
// tests/oracle/oracle.cpp does not already verify.
//
// The original ROM code runs twice, translated by the pinned recompiler: with
// no port edits (stock) and with the hooks it carried before recovery
// (frozen). The native body must make the same calls with the same arguments,
// stack depth and visible memory, and leave the same RDRAM and preserved
// registers. Callees are recorded, never run: each scribbles over the o32
// caller-saved registers, writes its documented outputs and returns a seeded
// value, so a body that relies on anything else diverges.
#undef NDEBUG
#include "extra_race_draw.h"
#include "game_audio.h"
#include "game_camera.h"
#include "game_cheats.h"
#include "game_driving.h"
#include "game_framerate.h"
#include "game_grid.h"
#include "game_hud.h"
#include "game_laps.h"
#include "game_visibility.h"
#include "game_warp.h"
#include "guest_call.h"
#include "native_functions.h"
#include "rumble.h"

#include <cassert>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#define X(name) extern "C" void stock_##name(uint8_t*, recomp_context*); \
    extern "C" void frozen_##name(uint8_t*, recomp_context*);
#include "recovered_entries.inc"
#undef X
extern "C" void wdc_warp_load(uint8_t*, recomp_context*);
extern "C" int wdc_camera_top_down(uint8_t*, uint64_t, uint32_t*, uint32_t*);
extern "C" uint32_t wdc_camera_blend_weight(void);

namespace {
using wdc::guest::address;
constexpr uint32_t ram_bytes = 0x800000;
constexpr uint32_t objects = 0x80200000, objects_bytes = 0x40000;
constexpr uint32_t stack_top = 0x807A0000, stack_low = stack_top - 0x1000;
constexpr uint32_t car_records = objects + 0x8000, team_records = objects + 0x8800, event_records = objects + 0x9000;
constexpr uint32_t track_records = objects + 0xA000, menu = objects + 0x6000;
constexpr uint32_t commands = 0x80220000, packets = 0x80238000;
// Everything a scenario may set up or a body may write. A write outside these
// windows survives into the full comparison at the end of each function.
constexpr std::pair<uint32_t, uint32_t> windows[] = {
    {0x80000000, 0x100000}, {objects, objects_bytes}, {stack_low, 0x2000},
    {wdc::visibility::track_section_list - 0x80, 0x1100}};

struct Random {
    uint64_t state;
    uint32_t next() {
        state += 0x9E3779B97F4A7C15ull;
        uint64_t z = state;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return uint32_t(z >> 31);
    }
    int32_t range(int32_t low, int32_t high) { return low + int32_t(next() % uint32_t(high - low + 1)); }
    bool chance(int percent) { return range(0, 99) < percent; }
    float real(float low, float high) { return low + (high - low) * float(next() >> 8) / float(1 << 24); }
    template <typename T, std::size_t N> T pick(const T (&values)[N]) { return values[next() % N]; }
};

struct Guest {
    uint8_t* rdram;
    void word(uint32_t at, uint32_t value) { MEM_W(0, address(at)) = value; }
    void half(uint32_t at, uint32_t value) { MEM_H(0, address(at)) = value; }
    void byte(uint32_t at, uint32_t value) { MEM_B(0, address(at)) = value; }
    void real(uint32_t at, float value) { word(at, std::bit_cast<uint32_t>(value)); }
    uint32_t word(uint32_t at) { return MEM_W(0, address(at)); }
    float real(uint32_t at) { return std::bit_cast<float>(word(at)); }
    void noise(Random& random, uint32_t at, uint32_t bytes) {
        for (uint32_t i = 0; i < bytes; i += 4) word(at + i, random.next());
    }
    void reals(Random& random, uint32_t at, int count, float low, float high) {
        for (int i = 0; i < count; ++i) real(at + i * 4, random.real(low, high));
    }
};

struct Call {
    std::string name;
    uint32_t stack;
    std::vector<uint32_t> arguments;
    uint64_t memory;
    bool operator==(const Call&) const = default;
};
struct Stop {};

using Watch = std::vector<std::pair<uint32_t, uint32_t>>;
struct Scenario {
    const char* name;
    recomp_func_t *stock, *frozen, *native;
    // Prepares registers and memory; the same seed prepares every variant.
    std::function<void(Random&, Guest, recomp_context&)> prepare;
    Watch watch{};
    // Guest state a callee may change behind the body's back.
    std::function<void(Random&, Guest)> disturb{};
    enum Result { Nothing, Integer } result = Nothing;
    bool matches_stock = true; // false where the port changes order on purpose
    unsigned seeds = 300; // more for bodies with many branches
};

// State of the variant that is running.
const Scenario* scenario;
uint64_t seed;
std::vector<Call> calls;
std::string_view switch_off_after; // callee at which switched_cheat goes off
wdc::cheats::Cheat switched_cheat;
bool compare_stock;
bool tight_arena;
uint32_t indirect_target;

struct Callee {
    int arguments;
    // Writes documented outputs and returns v0; the default is noise.
    std::function<uint32_t(Random&, Guest, recomp_context&)> effect{};
    bool port_only = false; // host service the original does not call
    int floats = 0; // leading arguments in f12 and f14, not a0 and a1
    unsigned vectors = 0; // mask of the arguments that point to a float32 vector it reads
    int components = 3;
    int glyphs = -1; // index of an argument that points to a glyph string
};
uint32_t arena_block(Random& random) { return objects + 0x30000 + uint32_t(random.range(0, 0xFF)) * 0x80; }
uint32_t display_record(Random& random) { return objects + 0x1000 + uint32_t(random.range(0, 7)) * 0x10; }
void vector_out(Random& random, Guest guest, gpr at) {
    guest.reals(random, uint32_t(at), 3, -500.0f, 500.0f);
}
const std::map<std::string, Callee, std::less<>>& callees() {
    static const auto boolean = [](Random& random, Guest, recomp_context&) { return uint32_t(random.chance(60)); };
    static const auto small = [](Random& random, Guest, recomp_context&) { return uint32_t(random.range(0, 3)); };
    static const auto block = [](Random& random, Guest, recomp_context&) { return arena_block(random); };
    static const auto real = [](Random& random, Guest, recomp_context& ctx) {
        ctx.f0.fl = random.real(-1000.0f, 1000.0f);
        return random.next();
    };
    static const auto unit = [](Random& random, Guest, recomp_context& ctx) {
        ctx.f0.fl = random.real(-1.0f, 1.0f);
        return random.next();
    };
    static const auto vector = [](Random& random, Guest guest, recomp_context& ctx) {
        vector_out(random, guest, ctx.r4);
        return random.next();
    };
    static const auto copy = [](Random& random, Guest guest, recomp_context& ctx) {
        for (int i = 0; i < 12; i += 4) guest.word(uint32_t(ctx.r4) + i, guest.word(uint32_t(ctx.r5) + i));
        return random.next();
    };
    // Flat vectors keep their height; exact zeros select the fallbacks.
    static const auto flat = [](Random& random, Guest guest, recomp_context& ctx) {
        for (int i = 0; i < 8; i += 4) guest.real(uint32_t(ctx.r4) + i, random.chance(40) ? 0.0f : random.real(-9.0f, 9.0f));
        return random.next();
    };
    static const auto car = [](Random& random, Guest, recomp_context&) { return car_records + random.range(0, 36) * 20; };
    static const auto team = [](Random& random, Guest, recomp_context&) { return team_records + random.range(0, 15) * 40; };
    static const auto event = [](Random& random, Guest, recomp_context&) { return event_records + random.range(0, 20) * 112; };
    static const auto track = [](Random& random, Guest, recomp_context&) { return track_records + random.range(0, 58) * 8; };
    // Teams 3 and 10 have their own texts.
    static const auto id = [](Random& random, Guest guest, recomp_context& ctx) {
        return random.chance(60) ? guest.word(uint32_t(ctx.r4)) : uint32_t(random.pick({3, 10, 5})); };
    static const std::map<std::string, Callee, std::less<>> table{
        {"func_800010A0", {1}}, {"func_80001D34", {1}}, {"func_800025D8", {0}},
        {"func_80010A5C", {1}}, {"func_80010ECC", {1}}, {"func_80011BB8", {0}}, {"func_80012F2C", {3, vector, false, 0, 5}},
        {"func_80013544", {3, vector, false, 0, 3}}, {"func_80014498", {2, real, false, 2}},
        {"func_80014D60", {5, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.real(guest.word(uint32_t(ctx.r29) + 0x10), random.real(0.0f, 1.0f));
            return uint32_t(random.range(0, 2)); }, false, 0, 15}},
        {"func_80019F94", {2, vector, false, 0, 2}}, {"func_8001A008", {3, vector, false, 0, 6}},
        {"func_8001A04C", {4, vector, false, 0, 6}}, {"func_8001A0C0", {2, vector, false, 0, 2}}, {"func_8001A174", {3, vector, false, 0, 6}},
        {"func_8001A1C4", {4, vector, false, 0, 3}}, {"func_8001A2AC", {1, vector, false, 0, 1}}, {"func_8001A320", {2, flat, false, 0, 2, 2}},
        {"func_8001A3E8", {3, flat, false, 0, 6, 2}}, {"func_8001A440", {2, flat, false, 0, 1, 2}}, {"func_8001A4C4", {4, flat, false, 0, 3, 2}},
        {"func_8001A520", {1, flat, false, 0, 1, 2}}, {"func_8001A524", {2, flat, false, 0, 2, 2}}, {"func_8001A8E8", {3}},
        {"func_8001E368", {2}}, {"func_800201BC", {1}}, {"func_800205F8", {1}}, {"func_800207AC", {4}},
        {"func_80022D84", {0}}, {"func_80022E34", {3, boolean}}, {"func_80024038", {0}}, {"func_80024094", {0}},
        {"func_8002430C", {3}}, {"func_80024D38", {0}}, {"func_8002AF88", {0}}, {"func_8002C2D4", {1}},
        {"func_8002CA3C", {0, boolean}}, {"func_8002CF30", {1, block}}, {"func_80041F54", {0}},
        {"func_80042C74", {0}}, {"func_80042E9C", {3, block}}, {"func_8004385C", {2}}, {"func_800438D4", {5}},
        {"func_800439B0", {3}}, {"func_8004DA58", {4}}, {"func_8004E19C", {0}}, {"func_8004E758", {0}},
        {"func_8004EEB0", {1}}, {"func_8004EF44", {0}}, {"func_8004EFF4", {0}}, {"func_8004F09C", {0}},
        {"func_8004F150", {0}}, {"func_80052458", {1}},
        {"func_800525E0", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.range(0, 14)); }}},
        {"func_800525EC", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.pick({0x2D, 0x2D, 0x2C, 0})); }}},
        {"func_800525F8", {1}}, {"func_80068EE4", {2}}, {"func_80071580", {4}},
        {"wdc::warp::leave_menu", {0, {}, true}}, {"wdc_warp_race", {0, {}, true}},
        {"func_800006AC", {1, [](Random& random, Guest, recomp_context&) { return display_record(random); }}},
        {"func_8000125C", {1, [](Random& random, Guest guest, recomp_context&) {
            guest.word(0x8007D758, display_record(random)); return random.next(); }}},
        {"func_8000110C", {1}}, {"func_80001CA4", {0}}, {"func_80001CC8", {0}}, {"func_80001D70", {1}},
        {"func_80002060", {4}}, {"func_800020B0", {1}}, {"func_80002168", {2}}, {"func_80002200", {3}},
        {"func_80003658", {2, boolean}}, {"func_80004038", {1}}, {"func_800040CC", {1}}, {"func_80007FE4", {1, boolean}},
        {"func_8000A30C", {0}}, {"func_8000A5A0", {1}}, {"func_8000BA30", {1}}, {"func_8000BF40", {1, {}, false, 1}},
        {"func_8000BFC8", {1, {}, false, 1}}, {"func_8000C050", {1, {}, false, 1}}, {"func_8000C2AC", {1, boolean}},
        {"func_8000C480", {0, boolean}}, {"func_8000E020", {2}}, {"func_8000E148", {5}}, {"func_8000E18C", {2}},
        {"func_8000E1BC", {2}}, {"func_8000F7F0", {0}}, {"func_8000F988", {2}}, {"func_80012024", {2}},
        {"func_80012218", {4}}, {"func_800122F4", {2}},
        {"func_800153F4", {8, [](Random& random, Guest guest, recomp_context& ctx) {
            for (int i = 0; i < 3; ++i) guest.byte(guest.word(uint32_t(ctx.r29) + 0x1C) + i, random.chance(20) ? 0 : random.next());
            return random.next(); }, false, 0, 15}},
        {"func_8001A040", {3, vector, false, 0, 3}}, {"func_8001A79C", {2}}, {"func_8001A97C", {2}},
        {"func_8001F714", {0}}, {"func_80023CFC", {1}}, {"func_800252D0", {0}}, {"func_8002A334", {1}},
        {"func_8002C3B8", {1}}, {"func_8002CD34", {0}}, {"func_8002D314", {1, block}}, {"func_8003062C", {3}},
        {"func_80038164", {0}}, {"func_8003824C", {0}}, {"func_800382FC", {0}}, {"func_80038454", {0, small}},
        {"func_800386C0", {0}}, {"func_800387F8", {0, boolean}}, {"func_8003897C", {1, boolean}}, {"func_80039318", {0}},
        {"func_80039608", {0, small}}, {"func_8003A5F0", {0}}, {"func_8003AB80", {0, boolean}},
        {"func_8003B264", {0, boolean}}, {"func_8003B6A0", {0, small}}, {"func_8003B8DC", {0}},
        {"func_8003B984", {0, [](Random& random, Guest, recomp_context&) { return random.pick({0u, 1u, 1u, 0x100u}); }}},
        {"func_8003C9A4", {0}}, {"func_8004580C", {0}}, {"func_800461C8", {0}}, {"func_8004815C", {0}},
        {"func_80048508", {0}}, {"func_8004912C", {0}}, {"func_8004CCC4", {0}}, {"func_80050810", {5}},
        {"func_8006C910", {4}}, {"func_8006CA1C", {2}}, {"func_8006CA28", {1}}, {"func_8006CA34", {2}}, {"func_8006CA58", {2}},
        {"func_80000678", {0}}, {"func_80001304", {0}}, {"func_80001D4C", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.chance(75)); }}},
        {"func_80003598", {2, real}}, {"func_80016780", {2}}, {"func_80016B90", {3}},
        {"func_80017530", {4, real, false, 1}}, {"func_80019E28", {3}}, {"func_8001A74C", {2, vector}},
        {"func_8001A9BC", {3}}, {"func_800216D0", {0}}, {"func_80023BC0", {1}}, {"func_8002AE50", {0}},
        {"func_8002CFB4", {1, block}}, {"func_8002D198", {1, block}}, {"func_8002D1FC", {2, block}},
        {"func_8002D2B0", {1, block}},
        {"func_800563F0", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.range(0, 34)); }}},
        {"func_800673D0", {2}},
        {"osRecvMesg_recomp", {3}}, {"osViSetMode_recomp", {1}}, {"osViSetSpecialFeatures_recomp", {1}},
        {"osViSwapBuffer_recomp", {1}},
        {"osViGetCurrentFramebuffer_recomp", {0, [](Random& random, Guest guest, recomp_context&) {
            return random.chance(60) ? guest.word(0x8007D750) : random.next(); }}},
        {"wdc_ai_get_length", {0}}, {"wdc_ai_get_status", {0}}, {"wdc_ai_set_buffer", {2}},
        {"wdc_motor_init", {3, small}}, {"wdc_motor_start", {1}}, {"wdc_motor_stop", {1}},
        {"wdc::rumble::refresh", {0, {}, true}},
        {"func_800005F4", {0}}, {"func_8000DB88", {1}}, {"func_8000F8D8", {2}},
        {"func_80013998", {2}},
        {"func_80013B78", {4, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.reals(random, uint32_t(ctx.r4), 12, -1.0f, 1.0f); return random.next(); }}},
        {"func_80019D98", {3, vector}},
        {"func_80019EC4", {3, [](Random& random, Guest guest, recomp_context& ctx) {
            for (uint32_t i = 0; i < uint32_t(ctx.r6); i += 4) guest.word(uint32_t(ctx.r4) + i, guest.word(uint32_t(ctx.r5) + i));
            return random.next(); }}},
        {"func_80019F60", {2, copy}}, {"func_8001A000", {2, copy}}, {"func_8001A090", {2, [](Random& random, Guest, recomp_context& ctx) {
            // Whole units often, so range checks meet their exact bounds.
            ctx.f0.fl = random.chance(50) ? float(random.range(-1, 13) * 24) : random.real(-1000.0f, 1000.0f);
            return random.next(); }}},
        {"func_8001A0C8", {3, vector, false, 0, 6}},
        {"func_8001A22C", {2, [](Random& random, Guest, recomp_context& ctx) {
            ctx.f0.fl = random.chance(10) ? 147456.0f : random.real(0.0f, 400000.0f); return random.next(); }}},
        {"func_8001E768", {2}}, {"func_8001EB48", {2}}, {"func_8001FBB0", {1}},
        {"func_80020F58", {0}}, {"func_800210A8", {0}}, {"func_80021114", {0}}, {"func_800211B8", {2}},
        {"func_800212A8", {4, [](Random& random, Guest guest, recomp_context& ctx) {
            for (gpr out : {ctx.r5, ctx.r6, ctx.r7}) guest.half(uint32_t(out), random.chance(50) ? -1 : random.range(0, 23));
            return random.next(); }}},
        {"func_80022660", {2}}, {"func_80023F2C", {0}}, {"func_800244D0", {0}},
        {"func_800245AC", {4}}, {"func_80024F08", {2}}, {"func_8002AC60", {5}},
        {"func_8002AD30", {1}}, {"func_8002AD88", {2}}, {"func_8002C494", {1}}, {"func_8002D378", {1}},
        {"func_8002D4F4", {1, block}}, {"func_8002D558", {1, block}}, {"func_80031640", {4, boolean}},
        {"func_8003C9DC", {1, block}},
        {"func_8004D79C", {0}}, {"func_8004F978", {1}}, {"func_80050FC4", {4}}, {"func_800563BC", {1}},
        {"func_800563D8", {1}}, {"func_800563F0", {1}}, {"func_80056D24", {1}}, {"func_80056F88", {1}},
        {"func_80056FAC", {1}}, {"func_80056FB8", {1}}, {"func_80056FDC", {1}}, {"func_80057024", {1}},
        {"func_80057100", {1, real}}, {"func_80057270", {2}}, {"func_80057414", {1, small}},
        {"func_800574CC", {1}}, {"func_80057514", {1, [](Random& random, Guest, recomp_context&) { return random.chance(40) ? 0 : random.next(); }}}, {"func_80057544", {1, real}},
        {"func_800664F4", {1, boolean}}, {"func_80066558", {1, boolean}}, {"func_800665DC", {1}},
        {"func_80066D54", {1}}, {"func_800691DC", {2}}, {"func_8006C9C4", {4}},
        {"func_8006C9FC", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            for (int i = 0; i < 3; ++i) guest.byte(uint32_t(ctx.r5) + i, random.next());
            return random.next(); }}},
        {"func_8006CCD4", {5}}, {"func_8006D22C", {5}}, {"func_8006DA18", {6}}, {"func_8006F1E0", {0}},
        {"func_8006F63C", {1}}, {"osCreateMesgQueue_recomp", {3}}, {"osCreateThread_recomp", {6}},
        {"osSendMesg_recomp", {3}}, {"osSpTaskLoad_recomp", {1}}, {"osStartThread_recomp", {1}},
        {"wdc_compare_string", {2, small}}, {"wdc_sp_start_task", {1}},
        {"wdc_savestate_tick", {0, {}, true}}, {"wdc_render_dispatcher_tick", {0, {}, true}},
        {"wdc_wait_for_preview_reload", {0, {}, true}},
        // Race texts.
        {"func_800241C0", {0}}, {"func_8004C560", {0}}, {"func_80050E24", {3}}, {"func_80050F64", {1, small}},
        {"func_80051114", {3}}, {"func_80051164", {3}}, {"func_80057520", {1, boolean}}, {"func_80067220", {2}},
        // Scene cameras. Following a car and changing the view leave their mark.
        {"func_8000A218", {0}}, {"func_80011CF0", {2, {}, false, 0, 2}}, {"func_80011FF4", {2}}, {"func_800120A0", {2}},
        {"func_80012344", {1}}, {"func_800128A4", {1}}, {"func_80012908", {2, {}, false, 0, 2}}, {"func_80012A48", {1}},
        {"func_80012A94", {1}}, {"func_8001431C", {4, {}, false, 0, 14}},
        {"func_80015F5C", {6, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.reals(random, uint32_t(ctx.r4), 16, -500.0f, 500.0f); return random.next(); }}},
        {"func_80019F90", {1, vector, false, 0, 1}}, {"func_8001A140", {2, vector, false, 0, 1}},
        {"func_8001A280", {3, vector, false, 0, 6}},
        {"func_8000F9A4", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            if (uint32_t(ctx.r5) < 9) guest.word(uint32_t(ctx.r4) + 0x74, uint32_t(ctx.r5));
            return random.next(); }}},
        {"func_8000FAE8", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.word(uint32_t(ctx.r4) + 0x2E0, uint32_t(ctx.r5)); return random.next(); }}},
        // Race HUD.
        {"func_8001A620", {1, unit, false, 1}}, {"func_8001A674", {1, unit, false, 1}},
        {"func_8002DAD0", {8}}, {"func_8002DD48", {4}}, {"func_8002DD88", {1}}, {"func_8002DDC8", {5}},
        {"func_8002DFD0", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.range(2, 61)); }, false, 0, 0, 3, 0}},
        {"func_8002E01C", {4, {}, false, 0, 0, 3, 1}}, {"func_8002E0F0", {4, {}, false, 0, 0, 3, 1}}, {"func_8002FCC0", {1, small}},
        // Race loading.
        {"func_800011D0", {1}}, {"func_80003ABC", {4}}, {"func_80003BB0", {1}}, {"func_80003FFC", {1}}, {"func_80004070", {1}},
        {"func_80004FF8", {0}}, {"func_80005114", {1}}, {"func_80007E34", {2}}, {"func_80009560", {2}}, {"func_8000A200", {1}},
        {"func_8000E1A0", {4}}, {"func_8000E1D0", {0}}, {"func_8000F90C", {1}}, {"func_8000FBE0", {2}}, {"func_8000FC00", {0}},
        {"func_80011870", {0}}, {"func_80015108", {1}}, {"func_8001C3EC", {1}}, {"func_8001F578", {0}}, {"func_80021784", {0}},
        {"func_8002ABE4", {0}}, {"func_8002BB00", {1}}, {"func_8002FA98", {0}}, {"func_80030124", {1}}, {"func_800301E4", {2}},
        {"func_800308CC", {1}}, {"func_800309FC", {1}}, {"func_80030A3C", {0}}, {"func_80030AB0", {1}}, {"func_80031A14", {1}},
        {"func_800350CC", {2}}, {"func_8003604C", {2}}, {"func_80036298", {1}}, {"func_800362EC", {2}}, {"func_8003C940", {0}},
        {"func_80046374", {0}}, {"func_80049348", {0}}, {"func_8004CA40", {0}},
        {"wdc_warp_load", {0, {}, true}}, {"wdc_apply_custom_grid", {0, {}, true}},
        // Menus. Records come from career_records().
        {"func_800032B0", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.word(uint32_t(ctx.r4), guest.word(uint32_t(ctx.r4)) & ~uint32_t(ctx.r5)); return random.next(); }}},
        {"func_8000351C", {1, [](Random& random, Guest guest, recomp_context& ctx) {
            guest.word(uint32_t(ctx.r4), random.pick({0x10, 0x10, 1, 4, 5, 0xE, 0x14, 0, 3})); return random.next(); }}},
        {"func_80044504", {4}}, {"func_800461F8", {1}}, {"func_80046900", {0}}, {"func_80046A04", {1}},
        {"func_80050B40", {3}}, {"func_80050BDC", {4}}, {"func_80051010", {2}}, {"func_800563E4", {2}}, {"func_800563FC", {1, small}},
        {"func_80056418", {1, small}}, {"func_800564A4", {1}}, {"func_800564C0", {1}}, {"func_800564DC", {1}}, {"func_800564F8", {1}},
        {"func_80056514", {1}}, {"func_80056530", {1}}, {"func_8005654C", {1}}, {"func_80056568", {1}}, {"func_80056584", {1}},
        {"func_800565A0", {1}}, {"func_80056610", {1, boolean}}, {"func_80056930", {1}}, {"func_80056968", {1, id}},
        {"func_80056BC0", {2, car}}, {"func_80056C8C", {2}}, {"func_80056CA4", {1, small}}, {"func_80056CB0", {2}},
        {"func_80056DE0", {1, small}}, {"func_80057288", {1, boolean}}, {"func_800573F8", {1}}, {"func_80057624", {1, boolean}},
        {"func_8005A888", {1}}, {"func_8005AC94", {1}}, {"func_8005AFB0", {1}}, {"func_8005B134", {1}}, {"func_8005BE5C", {4}},
        {"func_8005BFB8", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.pick({3, 3, 3, 0, 1})); }}},
        {"func_8005C038", {3}}, {"func_8005C0BC", {2}}, {"func_8005C7E4", {1}}, {"func_8005C904", {2}}, {"func_8005CD58", {1, small}},
        {"func_8005ECEC", {1}}, {"func_80060A60", {1, boolean}}, {"func_80060A6C", {1, boolean}}, {"func_80060AB4", {1}},
        {"func_8006166C", {1, boolean}}, {"func_80061A0C", {1}}, {"func_80061B30", {1}}, {"func_80061E6C", {1}}, {"func_80065928", {2}},
        {"func_8006616C", {1}}, {"func_80066440", {1}}, {"func_80066484", {1}}, {"func_80066490", {1}}, {"func_8006649C", {1}},
        {"func_800664AC", {1, boolean}}, {"func_800664B8", {1, small}}, {"func_800664C4", {1, boolean}}, {"func_800664D0", {2}},
        {"func_80066674", {1}}, {"func_800668CC", {2}}, {"func_80066980", {2}}, {"func_80066A04", {1, car}}, {"func_80066A10", {1, boolean}},
        {"func_80066A1C", {2}}, {"func_80066C08", {1, [](Random& random, Guest, recomp_context&) { return uint32_t(random.pick({3, 10, 5})); }}},
        {"func_80066C30", {1, team}}, {"func_80066C7C", {2, team}}, {"func_80066CB8", {1}}, {"func_80066DA0", {2}}, {"func_80066DAC", {2, event}},
        {"func_800673FC", {2, track}}, {"func_80067484", {1}}, {"func_80067498", {1}}, {"func_80067DA8", {1}}, {"func_80068260", {1}},
        {"func_800682B0", {3}}, {"func_800682D4", {3}}, {"func_800682F8", {1}}, {"func_80068398", {1}}, {"func_80068774", {2}},
        {"func_800688F8", {1}}, {"func_800689F0", {1}}, {"func_80068A40", {1}}, {"func_80068A90", {1, boolean}}, {"func_80068A9C", {1, boolean}},
        {"func_80069138", {2}}, {"func_80069144", {1, team}}, {"func_800691A4", {1}}, {"func_800691B0", {1, car}}, {"func_800691D0", {2}},
        {"func_800691E8", {2}}, {"func_8006924C", {1}}, {"func_80069E18", {2}}, {"func_80069E30", {1}}, {"func_80069F18", {2}},
        {"func_8006C518", {2}}, {"func_8006C958", {2}},
        {"func_80074274", {2, [](Random& random, Guest guest, recomp_context& ctx) {
            for (int i = 0; i < 8; i += 4) guest.word(uint32_t(ctx.r4) + i, random.next());
            return random.next(); }}},
        {"indirect", {0}},
    };
    return table;
}

uint64_t memory_hash(uint8_t* rdram) {
    uint64_t hash = 0xCBF29CE484222325ull;
    for (const auto& [start, bytes] : scenario->watch)
        for (uint32_t i = 0; i < bytes; i += 4) hash = (hash ^ uint32_t(MEM_W(i, address(start)))) * 0x100000001B3ull;
    return hash;
}

void record(uint8_t* rdram, recomp_context* ctx, std::string_view name) {
    const auto found = callees().find(name);
    if (found == callees().end()) {
        std::cerr << scenario->name << ": undocumented callee " << name << '\n';
        std::abort();
    }
    const Callee& callee = found->second;
    if (callee.port_only) {
        if (!compare_stock) calls.push_back({std::string(name), ctx ? uint32_t(ctx->r29) : 0, {}, memory_hash(rdram)});
        return;
    }
    Call call{std::string(name), uint32_t(ctx->r29), {}, memory_hash(rdram)};
    const int arguments = callee.arguments;
    const auto argument = [&](int i) { return i < 4 ? uint32_t((&ctx->r4)[i]) : uint32_t(MEM_W(i * 4, ctx->r29)); };
    for (int i = 0; i < arguments; ++i) call.arguments.push_back(argument(i));
    // A debug print reads one argument for each conversion in its format, and
    // an aligned pair for a double.
    if (name == "func_8006F63C" || name == "func_80074274") {
        int slot = arguments;
        bool conversion = false;
        for (uint32_t at = argument(arguments - 1); MEM_BU(0, address(at)) != 0; ++at) {
            const char letter = char(MEM_BU(0, address(at)));
            if (letter == '%') conversion = true;
            else if (conversion && std::string_view("dxfcs").find(letter) != std::string_view::npos) {
                conversion = false;
                if (letter == 'f') {
                    slot = (slot + 1) & ~1;
                    call.arguments.push_back(argument(slot++));
                }
                call.arguments.push_back(argument(slot++));
            }
        }
    }
    // A glyph string ends at a null pointer.
    if (callee.glyphs >= 0)
        for (uint32_t at = argument(callee.glyphs), i = 0; i < 9; ++i, at += 4) {
            call.arguments.push_back(MEM_W(0, address(at)));
            if (call.arguments.back() == 0) break;
        }
    if (callee.floats > 0) call.arguments[0] = ctx->f12.u32l;
    if (callee.floats > 1) call.arguments[1] = ctx->f14.u32l;
    for (int i = 0; i < arguments && i < 4; ++i)
        for (int at = 0; (callee.vectors >> i & 1) && at < callee.components * 4; at += 4)
            call.arguments.push_back(MEM_W(at, address(call.arguments[i])));
    if (name == "indirect") call.arguments.push_back(indirect_target);
    calls.push_back(call);
    if (name == switch_off_after) wdc::cheats::set_enabled(switched_cheat, false);
    if (calls.size() > 2500) throw Stop{};

    Random random{seed * 7919 + calls.size() * 104729};
    Guest guest{rdram};
    if (scenario->disturb) scenario->disturb(random, guest);
    const uint32_t result = callee.effect ? callee.effect(random, guest, *ctx) : random.next();
    const float real = ctx->f0.fl;
    // The callee's own home area, then every register o32 lets it destroy.
    for (int i = 0; i < 16; i += 4) MEM_W(i, ctx->r29) = random.next();
    for (int index : {1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 31})
        (&ctx->r0)[index] = address(random.next());
    for (int index = 0; index < 20; ++index) (&ctx->f0)[index].u32l = random.next();
    ctx->hi = random.next();
    ctx->lo = random.next();
    ctx->f0.fl = real;
    ctx->r2 = address(result);
}

std::vector<uint8_t> images[3]; // stock or frozen, native, initial
std::vector<uint8_t> boot;

void copy_windows(std::vector<uint8_t>& to, const std::vector<uint8_t>& from) {
    for (const auto& [start, bytes] : windows)
        std::memcpy(to.data() + (start & 0x7FFFFF), from.data() + (start & 0x7FFFFF), bytes);
}

struct Policies {
    bool cheats[std::size_t(wdc::cheats::Cheat::Count)]{};
    float throttle = 0, brake = 0;
    bool extra_draw = false, native_60 = false, full = false;
    int width = 4, height = 3, distance = 1, laps = 0;
    bool full_track = false, full_cars = false;
};
Policies policies(Random& random) {
    Policies value;
    for (bool& cheat : value.cheats) cheat = random.chance(40);
    value.throttle = random.chance(50) ? random.real(0.0f, 1.0f) : 0.0f;
    value.brake = random.chance(50) ? random.real(0.0f, 1.0f) : 0.0f;
    value.extra_draw = random.chance(25);
    value.native_60 = random.chance(60);
    random.chance(50); // keeps the seeds of the fields below
    value.width = random.pick({4, 16, 32});
    value.height = value.width == 4 ? 3 : 9;
    value.distance = random.pick({1, 2, 5, 8, 16});
    value.laps = random.pick({0, 1, 2, 3, 4, 5, 7, 20});
    value.full_track = random.chance(40);
    value.full_cars = random.chance(40);
    return value;
}
void apply(const Policies& value) {
    for (std::size_t i = 0; i < std::size(value.cheats); ++i)
        wdc::cheats::set_enabled(wdc::cheats::Cheat(i), value.cheats[i]);
    wdc::driving::publish(0, {value.throttle, value.brake});
    wdc::camera::set_output_size(value.width, value.height);
    wdc::visibility::configure(value.full_cars, value.full_track, value.distance);
    wdc::laps::configure(value.laps);
    // Latch a race worker so per-sample corrections follow the setting; the
    // worker scenario then latches its own.
    static std::vector<uint8_t> latch(ram_bytes);
    uint8_t* rdram = latch.data();
    wdc::framerate::configure(value.native_60);
    (void)wdc::framerate::start_worker(rdram, 0x8000C0D0, 1);
}

recomp_context context(Random& random) {
    recomp_context ctx{};
    for (int i = 1; i < 32; ++i) (&ctx.r0)[i] = address(random.next());
    for (int i = 0; i < 32; ++i) (&ctx.f0)[i].u32l = std::bit_cast<uint32_t>(random.real(-99.0f, 99.0f));
    ctx.f_odd = &ctx.f0.u32h;
    ctx.r29 = address(stack_top);
    return ctx;
}

std::vector<Call> run(recomp_func_t* entry, std::vector<uint8_t>& image, recomp_context& ctx, const Policies& policy) {
    apply(policy);
    calls.clear();
    std::optional<wdc::render::ExtraRaceDraw> draw;
    if (policy.extra_draw) draw.emplace(image.data());
    try { entry(image.data(), &ctx); } catch (const Stop&) {}
    return calls;
}

[[noreturn]] void fail(const char* variant, const std::string& what) {
    std::cerr << scenario->name << " seed " << seed << " differs from " << variant << ": " << what << '\n';
    std::abort();
}
void print(const Call& call) {
    std::cerr << "  " << call.name << std::hex << " sp=" << call.stack << " memory=" << call.memory;
    for (uint32_t argument : call.arguments) std::cerr << ' ' << argument;
    std::cerr << std::dec << '\n';
}

void compare(const char* variant, recomp_func_t* reference, const Policies& policy) {
    Random setup{seed};
    recomp_context want = context(setup);
    for (const auto& [start, bytes] : windows)
        std::memcpy(images[2].data() + (start & 0x7FFFFF), boot.data() + (start & 0x7FFFFF), bytes);
    Guest(images[2].data()).noise(setup, objects, objects_bytes);
    scenario->prepare(setup, Guest{images[2].data()}, want);
    recomp_context got = want;
    copy_windows(images[0], images[2]);
    copy_windows(images[1], images[2]);
    const auto wanted = run(reference, images[0], want, policy);
    want.f_odd = got.f_odd = nullptr;
    got.f_odd = &got.f0.u32h;
    const auto made = run(scenario->native, images[1], got, policy);

    for (std::size_t i = 0; i < std::max(wanted.size(), made.size()); ++i) {
        if (i < wanted.size() && i < made.size() && wanted[i] == made[i]) continue;
        std::cerr << "call " << i << " of " << wanted.size() << " / " << made.size() << '\n';
        if (i < wanted.size()) print(wanted[i]);
        if (i < made.size()) print(made[i]);
        fail(variant, "calls");
    }
    // The body's own frame and argument home area are not guest results.
    std::memset(images[0].data() + (stack_low & 0x7FFFFF), 0, stack_top + 16 - stack_low);
    std::memset(images[1].data() + (stack_low & 0x7FFFFF), 0, stack_top + 16 - stack_low);
    for (const auto& [start, bytes] : windows) {
        if (!std::memcmp(images[0].data() + (start & 0x7FFFFF), images[1].data() + (start & 0x7FFFFF), bytes)) continue;
        for (uint32_t i = 0; i < bytes; i += 4) {
            const uint32_t a = Guest{images[0].data()}.word(start + i), b = Guest{images[1].data()}.word(start + i);
            if (a != b) {
                std::cerr << std::hex << start + i << ": " << a << " / " << b << std::dec << '\n';
                fail(variant, "memory");
            }
        }
    }
    if (calls.size() > 2500) return; // stopped inside an endless loop
    for (int index : {16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30, 31})
        if ((&want.r0)[index] != (&got.r0)[index]) fail(variant, "r" + std::to_string(index));
    for (int index = 20; index < 32; ++index)
        if ((&want.f0)[index].u64 != (&got.f0)[index].u64) fail(variant, "f" + std::to_string(index));
    if (scenario->result == Scenario::Integer && want.r2 != got.r2) fail(variant, "v0");
}

// Frame arena cursors for bodies that may add placement packets. A full arena
// makes every optional packet a no-op, which is how stock behaviour is compared.
void arena(Guest guest) {
    guest.word(0x8007ED84, commands);
    guest.word(0x8007FE74, tight_arena ? commands + 0x40 : packets);
}
const Watch arena_watch{{0x8007ED84, 4}, {0x8007FE74, 4}};

// Pak packers, progression and race setup: never shown a session cheat.
constexpr uint32_t accessor_callers[] = {
    0x800648D0, 0x8006491C, 0x80064B44, 0x80064B88, 0x80064840, 0x80064888, 0x80056A88, 0x800681FC,
};
void accessor(Random& random, Guest guest, recomp_context& ctx) {
    const uint32_t record = objects + 0x1000;
    ctx.r4 = address(record);
    ctx.r31 = address(random.pick(accessor_callers));
    guest.word(record, random.range(-1, 60));
    if (random.chance(50)) guest.word(record, random.range(5, 13));
    guest.word(record + 8, random.range(-1, 36));
    guest.word(record + 0x50, random.range(-1, 21));
    for (uint32_t at : {0x4u, 0x5u, 0x10u, 0x4Cu, 0x10FDu, 0x10FEu, 0x10FFu})
        if (random.chance(70)) guest.byte(record + at, 0);
    if (random.chance(50)) guest.byte(record, 0);
    if (random.chance(50)) guest.byte(record + 1, 0);
    guest.word(record + 0x14, random.range(0, 4));
    guest.word(record + 0x1060, random.range(0, 9));
    ctx.r5 = address(uint32_t(random.range(-2, 12)));
}

void menu_globals(Random& random, Guest guest) {
    guest.word(0x80099AF0, random.range(0, 2));
    guest.word(0x80099828, random.pick({7, 8, 17, 19, 21, 28, 31, 37, 6, 38, 12}));
}
void sound_globals(Random& random, Guest guest) {
    guest.byte(0x8007E834, random.range(0, 31));
    guest.byte(0x8007E838, random.next());
    const int bank = random.range(0, 1);
    guest.byte(0x8007E844, bank);
    guest.half(0x8007E858, random.chance(80));
    guest.half(0x8007E868, random.chance(40) ? -1 : random.range(0, 200));
    guest.word(0x8007E570, objects + 0x400);
    // A short list of requests that point at source records.
    uint32_t request = 0;
    for (int i = random.range(0, 6); i > 0; --i) {
        const uint32_t next = request;
        request = objects + 0x2000 + i * 0x40;
        guest.word(request, objects + 0x3000 + i * 0x40);
        guest.half(request + 8, random.pick({0, 5, 6, 6, 3}));
        guest.word(request + 0x10, next);
        guest.half(objects + 0x3000 + i * 0x40 + 4, random.range(-1, 3));
    }
    guest.word(0x8007E860, request);
    guest.noise(random, 0x800B1BD0, 0x500);
    guest.noise(random, 0x800B2280, 0x38 * 24);
    for (int i = 0; i < 24; ++i) guest.half(0x800B2280 + i * 0x38 + 4, random.range(-1, 3));
}

void swap_globals(Random& random, Guest guest) {
    for (uint32_t at = 0x8007D74C; at <= 0x8007D760; at += 4) guest.word(at, objects + 0x100 * random.range(0, 5));
    guest.word(0x8007D764, random.chance(60) ? guest.word(0x8007D760) : objects + 0x700);
    guest.word(0x8007D768, random.chance(50));
    guest.word(0x8007D76C, random.chance(15));
    guest.word(0x8007D770, random.chance(50) ? random.range(1, 9) : 0);
    guest.word(0x8007D844, random.chance(30) ? 0x80001000 : 0);
    guest.word(0x8007D84C, random.next());
    guest.word(0x8007EDB8, random.chance(85));
    guest.word(0x8007FE10, random.chance(50));
    guest.word(0x800AAA30, random.range(0, 1));
    guest.word(0x800AAA38, 1);
}
void blend_globals(Random& random, Guest guest) {
    const uint32_t mode = objects + 0x100;
    guest.word(0x8007D75C, mode);
    guest.word(0x8007D760, random.chance(85) ? mode : mode + 0x40);
    guest.word(mode, random.pick({320, 640}));
    guest.word(mode + 4, random.pick({240, 480, 237, 1, 3}));
    guest.word(mode + 0x10, random.pick({320, 640, 336, 1024, 7, 2}));
    guest.word(0x8007D750, 0x80300000 + random.range(0, 99) * 64);
    guest.word(0x8007E0AC, random.chance(60) ? random.next() : 0);
    guest.word(0x8007ED84, commands);
}
void audio_globals(Random& random, Guest guest) {
    for (int i = 0; i < 10; ++i) guest.word(0x800D59B0 + i * 4, random.range(0, 31));
    for (int i = 0; i < 32; ++i) {
        guest.byte(0x800D5910 + i, random.chance(50) ? random.next() : 0);
        guest.word(0x800D5930 + i * 4, random.chance(10) ? random.next() : random.range(0, 4));
    }
    guest.byte(0x8009289C, random.range(3, 255));
    guest.word(0x800928C0, random.range(0, 0xFFF) * 4);
}

void mix_globals(Random& random, Guest guest) {
    guest.word(0x800927A0, random.chance(50));
    guest.word(0x800928B4, random.range(0, 1));
    guest.byte(0x8007E850, random.pick({4, 6, 8}));
    for (uint32_t plan = 0; plan < 2; ++plan) {
        guest.word(0x800928B8 + plan * 4, random.chance(10) ? random.range(0x25, 0x27) : random.range(0, 4));
        for (int i = 0; i < 6; ++i) {
            const uint32_t block = 0x800D5B58 + plan * 17760 + i * 444;
            guest.half(block, random.range(1, 128));
            guest.half(block + 2, random.chance(40) ? 0x4000 - random.range(-3, 128) * 4 : random.range(0, 0xF7F) * 4);
            for (int voice = 0; voice < 10; ++voice) {
                guest.word(block + 8 + voice * 0x1C, random.chance(50) ? 0 : random.range(1, 0x30000));
                guest.half(block + 0x128 + voice * 0x10, random.chance(50) ? 0 : random.range(1, 128));
            }
        }
    }
    for (int voice = 0; voice < 10; ++voice) {
        const uint32_t at = 0x800D47B0 + voice * 0x60;
        guest.word(at + 8, random.range(0, 9000));
        guest.word(at + 0x10, random.chance(30) ? 0 : random.chance(5) ? random.next() | 0x80000000 : random.range(1, 0x28000));
        guest.word(at + 0x28, random.chance(60) ? guest.word(at + 8) + random.range(-3, 300) : random.range(0, 9000));
        guest.word(at + 0x2C, random.range(0, 3));
        guest.half(at + 0x54, random.pick({0, 0, 1, 2, 3, -1}));
        // The original revives an exhausted voice, which the port keeps stopped.
        if (compare_stock && guest.word(at + 8) >= guest.word(at + 0x28)) guest.half(at + 0x54, random.pick({0, 2, -1}));
    }
}
void submit_globals(Random& random, Guest guest) {
    // It runs the recovered blend, audio, mixer and swap bodies too.
    mix_globals(random, guest);
    swap_globals(random, guest);
    audio_globals(random, guest);
    blend_globals(random, guest);
    guest.word(0x8007D824, random.chance(30));
    guest.word(0x8007D840, random.chance(50) ? 0x80001000 : 0);
    guest.word(0x8007ED84, commands + random.range(0, 100) * 8);
    guest.word(0x8007ED88, commands);
    guest.word(0x8007ED90, random.range(0, 0x8000));
    guest.word(0x8007ED94, random.range(0, 1));
    guest.word(0x8007FD30, random.range(0, 1));
    guest.word(0x8007FE74, packets + random.range(0, 999));
    guest.word(0x800B3830, packets);
    guest.word(0x800B3834, packets + 0x100);
}
// The port asks how large the models are and what is left of the first pass's
// memory before it queues a thing, see src/game_scene_room.h. Here everything
// has room, as the ROM assumes; wdc_scene_room covers the rest.
constexpr uint32_t empty_model = objects + 0x3F000;
void scene_room(Guest guest) {
    guest.word(0x8007ED40, commands);
    guest.word(0x8007FE70, packets);
    for (uint32_t at = 0; at < 0x40; at += 4) guest.word(empty_model + at, 0);
}
void empty_props(Guest guest, uint32_t table, int count) {
    for (int i = 0; i < count; ++i) guest.word(table + i * 0x10, empty_model);
}
void empty_car_models(Guest guest, uint32_t car) {
    const uint32_t model = guest.word(car);
    guest.word(model + 0xF4, empty_model);
    for (int i = 0; i < 8; ++i) guest.word(model + 0x2C4 + i * 0x10, empty_model);
    for (uint32_t shadow : {0x65Cu, 0x694u}) guest.word(car + shadow, empty_model);
}
void track_globals(Random& random, Guest guest) {
    scene_room(guest);
    const uint32_t scene = objects + 0x300, track = objects + 0x800, path = objects + 0x900;
    guest.word(0x8007DF70, random.chance(95));
    guest.word(0x8007E570, scene);
    guest.word(scene + 0x7C, random.chance(40) ? random.range(1, 3) : 0);
    guest.word(scene + 0x1400, random.range(0, 2));
    guest.word(scene + 0x2E0, objects + 0x4000);
    guest.word(objects + 0x4000 + 0x3C4, random.chance(85) ? path : 0);
    guest.word(objects + 0x4000 + 0x3C8, random.range(0, 5));
    guest.word(0x8007E574, random.range(0, 4));
    guest.word(0x8007E580, random.range(0, 3));
    guest.word(0x8007E594, random.chance(70) ? objects + 0x700 : 0);
    guest.word(0x8007E930, random.range(0, 8));
    guest.word(0x8007ED6C, objects + 0x500);
    guest.word(0x8007ED40, commands);
    guest.word(0x8007ED68, random.next());
    for (int i = 0; i < 100; ++i) guest.word(wdc::visibility::track_section_list + i * 4, objects + 0x10000); // the last frame's
    guest.word(0x800821B0, track);
    guest.word(0x800821B8, random.range(0, 4));
    for (int i = 0; i < 5; ++i) {
        guest.half(objects + 0x724 + i * 4, random.range(0, 3));
        guest.half(objects + 0x726 + i * 4, random.range(0, 5));
        guest.word(objects + 0x880 + i * 4, path);
    }
    guest.word(track + 0x4C, objects + 0x880);
    guest.word(track + 0x34, objects + 0xC00);
    for (int i = 0; i < 6; ++i)
        guest.half(path + i * 24 + 0x3E, random.chance(40) ? 0x8000 | random.range(0, 7) : random.range(0, 11) | random.pick({0, 0x7000}));
    guest.word(path + 0x20, objects + 0xB00);
    for (int i = 0; i < 8; ++i) guest.half(objects + 0xB00 + i * 2, random.chance(15) ? 0xFFFF : random.range(0, 11));
    // A lap of twelve linked sections.
    for (int i = 0; i < 12; ++i) {
        const uint32_t at = objects + 0x10000 + i * 0x40, model = objects + 0x11000 + i * 0x10;
        guest.word(objects + 0xC00 + i * 4, random.chance(95) ? at : 0);
        guest.word(at, objects + 0x10000 + (i + 1) % 12 * 0x40);
        guest.word(at + 4, objects + 0x10000 + (i + 11) % 12 * 0x40);
        guest.word(at + 8, model);
        guest.word(at + 0x18, objects + 0x12000 + i * 0x100);
        for (uint32_t range : {0x1Cu, 0x1Du}) guest.byte(at + range, random.chance(70) ? random.range(0, 9) : random.range(10, 40));
        guest.byte(at + 0x1E, random.range(0, 3));
        guest.byte(at + 0x1F, random.range(0, 2));
        guest.word(at + 0x20, objects + 0x13000 + i * 0x100);
        empty_props(guest, objects + 0x12000 + i * 0x100, 3);
        guest.word(model + 4, random.range(8, 99));
    }
}

void layout_globals(Random& random, Guest guest, bool settled = false) {
    for (int i = 0; i < 8; ++i) {
        const uint32_t display = objects + 0x1000 + i * 0x10;
        guest.word(display, random.pick({320, 640, 512, 319}));
        guest.word(display + 4, random.pick({240, 480, 237}));
        guest.word(display + 8, random.pick({320, 321, 640}));
        guest.word(display + 0xC, random.pick({240, 241, 480}));
    }
    guest.word(0x8007D758, random.chance(85) ? display_record(random) : 0);
    for (auto [now, next, value] : {std::array<uint32_t, 3>{0x8007E578, 0x8007E57C, uint32_t(random.pick({0, 1, 1, 3}))},
             {0x8007E580, 0x8007E584, uint32_t(random.range(1, 2))}, {0x8007E5B4, 0x8007E5B8, uint32_t(random.range(0, 1))}}) {
        guest.word(next, value);
        guest.word(now, random.chance(70) ? value : random.range(0, 3));
    }
    // The port drops the ROM's overscan margins, so the original is compared
    // only while no layout is applied.
    if (settled && compare_stock) {
        guest.word(0x8007D758, display_record(random));
        for (uint32_t at : {0x8007E578u, 0x8007E580u, 0x8007E5B4u}) guest.word(at, guest.word(at + 4));
    }
    guest.word(0x8007EDC0, random.range(0, 2));
    for (int i = 0; i < 4; ++i) guest.word(0x800ABE40 + i * 0x1418 + 0x74, random.range(0, 1));
}
// Everything one car's sound events read.
void car_sound_globals(Random& random, Guest guest, uint32_t car, uint32_t index) {
    sound_globals(random, guest);
    guest.byte(0x8007E834, random.chance(95) ? random.range(0, 31) : 32);
    for (int player = 0; player < 2; ++player) guest.word(0x800ABE30 + player * 4, random.chance(70) ? index : random.range(0, 3));
    guest.word(0x80092CC8, random.chance(30));
    guest.word(car + 0x2F4, random.chance(70) ? objects + 0x100 : 0);
    for (uint32_t at : {0x188u, 0x290u}) guest.word(car + at, random.chance(75) ? random.range(-1, 1) : random.range(1, 0x9000));
    guest.half(car + 0xA0E, random.chance(50) ? int(guest.word(car + 0x188)) - random.range(18, 23) : random.range(0, 200));
    guest.word(car + 0xDE4, random.range(0, 6));
    guest.half(car + 0xA0C, random.chance(20) ? random.range(30, 33) : random.chance(50) ? int(guest.word(car + 0xDE4)) : random.range(-1, 6));
    guest.half(car + 0xA06, random.chance(30) ? -1 : random.range(0, 15));
    const float forces[] = {0.0f, 0.0f, 0.5f, 1.0f, -1.0f, 2.0f, -2.0f, guest.real(0x8009A9D8)};
    guest.real(car + 0xF10, random.pick(forces));
    guest.real(car + 0xF14, random.pick(forces));
    guest.half(0x8007E878, random.range(0, 4));
    for (int i = 0; i < 6; ++i) guest.real(0x800B21C0 + i * 4, random.pick(forces));
    for (int i = -1; i < 16; ++i) {
        guest.half(0x800B20D0 + i * 12 + 4, random.chance(50) ? random.range(0x43, 0x4E) : random.next());
        guest.half(0x800B20D0 + i * 12 + 6, random.range(0, 5));
        guest.word(0x800B20D0 + i * 12, 0); // no view has requested it yet: see check_second_view
    }
    guest.word(car + 0xAC8, random.chance(20));
}
void car_draw_globals(Random& random, Guest guest, uint32_t car, uint32_t index) {
    const uint32_t scene = objects + 0x300, path = objects + 0x900, model = objects + 0x17000;
    car_sound_globals(random, guest, car, index);
    guest.word(0x8007E570, scene);
    guest.word(scene + 0x7C, random.chance(20) ? 1 : 0);
    guest.word(car, model);
    empty_car_models(guest, car);
    guest.word(car + 0x3C4, random.chance(80) ? path : 0);
    guest.word(car + 0x3C8, random.range(0, 5));
    guest.word(car + 0x2F4, random.chance(80) ? objects + 0x15000 : 0);
    guest.word(car + 0x2F8, objects + 0x15100);
    guest.word(objects + 0x15108, objects + 0x16000);
    for (int i = 0; i < 3; ++i) guest.half(objects + 0x15000 + i * 2, random.range(0, 40));
    guest.word(objects + 0x15008, random.next());
    guest.real(car + 0x624, random.chance(80) ? random.real(0.0f, 60.0f) : random.pick({-1.5f, -1.6f, 0.0f, 1.0f, 32.0f, 32.5f, 200.0f, 201.0f, 900.0f}));
    // On the edge of the view now and then: depth 32, a slope of 1.
    const bool edge = random.chance(10);
    if (edge) guest.real(car + 0x624, 32.0f);
    if (edge) guest.real(objects + 0x57C, 1.0f);
    guest.real(car + 0x628, edge ? random.pick({37.0f, -37.0f, 38.0f, -38.0f}) : random.real(-12.0f, 12.0f));
    guest.real(car + 0x630, random.chance(30) ? random.pick({140.0f, 140.5f}) : random.real(0.0f, 280.0f));
    guest.word(car + 0x9FC, random.chance(50));
    for (int i = 0; i < 3; ++i) guest.byte(car + 0x9B8 + i, random.chance(20) ? 0 : random.next());
    guest.word(car + 0x9BC, random.pick({0, 100, 0xE1, 0xE2, 0xFF}));
    guest.word(car + 0xB68, random.chance(4));
    guest.word(scene + 0x2E0, random.chance(20) ? car : objects + 0x4000);
    guest.word(objects + 0x4000 + 0x3C4, path);
    guest.word(scene + 0x74, random.range(0, 3));
    guest.real(scene + 0x60, 200.0f);
    guest.real(scene + 0x98, random.chance(50) ? random.real(1.0f, 60.0f) : random.real(1.0f, 1200.0f));
    guest.word(scene + 0x70, random.chance(50) ? random.pick({0x20, 0x40, 0x80, 0x100, 0x120, 0x1C0}) : random.pick({0, 0, 0, 0x400, 0x400, 0x200}));
}
void car_view_globals(Random& random, Guest guest) {
    track_globals(random, guest);
    const uint32_t track = guest.word(0x800821B0);
    guest.word(track + 0x304, random.next());
    guest.real(objects + 0x57C, random.real(0.5f, 1.5f));
    guest.word(0x8007E920, random.pick({0, 4, 12, 12, 12}));
    for (int i = 0; i < 12; ++i) guest.word(wdc::visibility::track_section_list + i * 4, objects + 0x10000 + i * 0x40);
    guest.word(0x8007D7F4, random.chance(80));
    guest.word(0x8007D808, random.chance(95));
    guest.word(0x8007DF78, random.chance(60));
    guest.word(0x8007E8D0, random.chance(30));
    guest.word(0x8007E8D4, random.next());
    guest.word(0x8007F748, random.chance(85));
    guest.word(0x800923E8, random.chance(50));
}
void race_globals(Random& random, Guest guest) {
    submit_globals(random, guest);
    layout_globals(random, guest, true);
    guest.word(0x8007FE14, random.chance(90));
    guest.word(0x8007D794, random.chance(25));
    guest.word(0x8007DF94, random.range(0, 2));
    guest.word(0x8007DF44, random.chance(60));
    guest.word(0x8007DF48, random.pick({-1, 0, 30, 62, 63, 64, 0xFD, 0xFE, 0xFF, 0xFF}));
    guest.word(0x8007DF4C, random.pick({0, 0, 1, 2, -40, 24}));
    guest.word(0x8007E0A8, random.next());
    guest.noise(random, 0x8007DF50, 12);
    guest.word(0x8007E0AC, random.range(0, 255));
    guest.word(0x8007E530, random.next());
    guest.real(0x800B75F0, random.pick({0.0f, 1.0f / 30, 1.0f / 60, -1.0f / 30}));
    guest.word(0x80099970, random.range(-1, 9));
    guest.word(0x80099974, random.range(-1, 9));
    guest.word(0x80092CB0, random.chance(20));
    guest.word(0x800923E4, random.pick({5, 3, 8}));
    guest.word(0x8007DDF4, random.range(0, 6));
    guest.word(0x80080D90, random.range(0, 6));
    guest.word(0x800821B0, objects + 0x800);
    const float lap = random.real(100.0f, 4000.0f), race_length = lap * float(guest.word(0x8007DDF4));
    guest.real(objects + 0x860, lap);
    for (int i = 0; i < 6; ++i) {
        const uint32_t car = 0x800BA7F0 + i * 0x18A0;
        guest.word(0x8007DDB0 + i * 4, 0x800BA7F0 + random.range(0, 5) * 0x18A0 + random.pick({0, 0, 4}));
        guest.real(car + 0x3A4, random.chance(50) ? 0.0f : random.real(0.0f, 80.0f));
        guest.real(car + 0xA28, random.chance(20) ? race_length : random.real(0.0f, 9000.0f));
        guest.real(car + 0xAC0, random.chance(20) ? 0.0f : random.real(0.0f, 400.0f));
    }
}

// A chase camera that follows a target matrix, clear of the car's own walls.
void chase_globals(Random& random, Guest guest, uint32_t camera, uint32_t target) {
    guest.reals(random, camera, 0x108 / 4, -40.0f, 40.0f);
    guest.reals(random, target, 0x10, -40.0f, 40.0f);
    guest.word(camera + 0x80, target);
    guest.word(camera + 0xF8, random.chance(30));
    guest.word(0x8007DF40, random.chance(80));
    for (uint32_t car : {0x800BA7F0u, 0x800BC090u}) {
        const int first = random.range(0, 49);
        guest.word(car + 0xF18, first);
        guest.word(car + 0xF1C, (first + random.range(0, 3)) % 50);
    }
}
void scene_camera_globals(Random& random, Guest guest, uint32_t scene) {
    const uint32_t track = objects + 0x800, line = objects + 0x900, script = objects + 0x700;
    const uint32_t keys = objects + 0x5000, points = objects + 0x5400;
    guest.word(0x8007D848, random.chance(80) ? 0x8000C560 : 0x8004E950);
    guest.word(0x800923E4, random.pick({3, 4, 4, 5, 0x11, 0x11, 0x11, 0x11}));
    guest.word(0x8007DF44, random.chance(30));
    guest.word(0x8007E0AC, random.pick({0, 0, 1, 0x50, 0xBE, 0xBF, 0xC0, 0xC1, 0xC2}));
    guest.word(0x8007E598, random.pick({0, 1, 13, 14, 14, 15, 15, 15, 7}));
    guest.real(0x8007E590, random.chance(30) ? 0.0f : random.chance(20) ? random.pick({4.25f, 0.75f}) : random.real(0.0f, 5.0f));
    guest.word(0x8007E58C, random.range(0, 4));
    guest.real(0x800B75F0, random.pick({0.0f, 1.0f / 30, 1.0f / 60}));
    guest.reals(random, 0x800B0EA0, 3, -40.0f, 40.0f);
    guest.word(0x800821B0, track);
    guest.word(0x800821B8, random.range(0, 4));
    guest.word(track + 0x5C, script);
    guest.word(track + 0xC8, keys + 0x200);
    guest.word(track + 0xE8, objects + 0x6000);
    guest.word(track + 0xEC, 4);
    for (int i = 0; i < 4; ++i) {
        guest.reals(random, objects + 0x6000 + i * 0x38, 9, -900.0f, 900.0f);
        guest.half(objects + 0x6034 + i * 0x38, random.chance(50) ? random.next() & 0x1F : 0);
        guest.word(script + i * 0x20, script + (i + 1) % 4 * 0x20);
        for (int entry = 0; entry < 5; ++entry) guest.half(script + i * 0x20 + 0x14 + entry * 2, random.range(0, 11));
    }
    guest.word(0x800B0EAC, script + random.range(0, 3) * 0x20);
    for (int i = 0; i < 5; ++i) guest.half(line + 0x14 + i * 2, random.range(0, 11));
    guest.word(line + 8, random.range(1, 7));
    guest.reals(random, line + 0x28, 24 * 9 / 4, 1.0f, 90.0f);
    for (int i = 0; i < 12; ++i) {
        const uint32_t key = keys + i * 0x10, data = points + i * 0x100;
        const uint32_t type = random.pick({1u, 2u, 3u, 4u, 5u, 6u, 0u, 7u, 0x3809u, 0x3849u, 0x3C09u, 0x5007u, 0xB80Au, 0xBC0Au, 0xD008u, 0x380Au, 0x3C0Au, 0x80000001u});
        guest.word(keys + 0x200 + i * 4, key);
        guest.word(key, type | (random.next() & 0x380));
        guest.word(key + 4, data);
        guest.real(key + 8, random.chance(80) ? random.real(0.5f, 2.0f) : 60.0f);
        guest.reals(random, data, 0x40, -300.0f, 300.0f);
        guest.word(data, random.range(2, 6));
        for (int point = 0; point < 15; ++point) guest.real(data + 0x10 + point * 0x10, random.chance(15) ? 0.0f : random.real(0.1f, 2.0f));
    }
    for (int i = 0; i < 2; ++i) {
        const uint32_t car = 0x800BA7F0 + i * 0x18A0;
        guest.word(car, objects + 0x2100);
        guest.reals(random, objects + 0x2100, 4, -3.0f, 3.0f);
        guest.reals(random, car + 0x10, 16, -40.0f, 40.0f);
        guest.reals(random, car + 0x2A0, 8, 0.5f, 4.0f);
        guest.word(car + 0x3C4, random.chance(85) ? line : 0);
        guest.word(car + 0x3C8, random.range(0, 7));
        guest.real(car + 0x3CC, random.real(0.0f, 30.0f));
        guest.word(car + 0xA24, random.range(0, 1));
        guest.real(car + 0xA28, random.chance(20) ? 10.0f : random.real(0.0f, 20.0f));
        guest.real(car + 0x3A4, random.real(0.0f, 30.0f));
    }
    const uint32_t car = 0x800BA7F0 + random.range(0, 1) * 0x18A0, target = scene + (random.chance(50) ? 0x9C : 0xE0);
    chase_globals(random, guest, scene + 0x11C, objects + 0x2000);
    guest.reals(random, scene + 0x9C, 0x20, -40.0f, 40.0f);
    guest.reals(random, scene + 0x224, 0x14, -40.0f, 40.0f);
    guest.word(scene + 0x1410, random.chance(20));
    guest.word(scene + 0x2DC, target);
    guest.word(scene + 0x1400, random.pick({0, 1, 1, 1, 2, 3, 3, 3}));
    guest.word(scene + 0x74, random.pick({-1, 0, 0, 1, 2, 3, 4, 5, 6, 8, 9}));
    guest.word(scene + 0x78, random.chance(40));
    guest.word(scene + 0x88, random.chance(50) ? objects + 0x7000 : 0);
    guest.word(objects + 0x72DC, objects + 0x2200);
    guest.word(scene + 0x2E0, car);
    guest.word(scene + 0x2B0, random.range(-1, 2));
    guest.word(scene + 0x2B4, random.range(0, 5));
    guest.word(scene + 0x2B8, random.chance(80) ? -1 : random.range(0, 2));
    guest.word(scene + 0x2C0, random.chance(30) ? 0 : keys + random.range(0, 11) * 0x10);
    // A camera the scene keeps can have any combination of behaviours.
    if (random.chance(35)) {
        const uint32_t key = keys + random.range(0, 11) * 0x10;
        guest.word(key, random.next() & 0xFFFF);
        guest.word(scene + 0x2C0, key);
        guest.word(scene + 0x74, 7);
        for (int i = 0; i < 2; ++i) guest.word(0x800BA7F0 + i * 0x18A0 + 0x3C4, line);
        guest.word(scene + 0x2B8, 1);
        if (random.chance(50)) guest.word(scene + 0x1400, 0);
    } else if (random.chance(20)) {
        // The last of the views shown when the driving line has no camera.
        for (int i = 0; i < 2; ++i) guest.word(0x800BA7F0 + i * 0x18A0 + 0x3C4, 0);
        guest.word(scene + 0x1400, 2);
        guest.word(scene + 0x2B0, random.range(-1, 0));
        guest.word(scene + 0x2B4, random.range(4, 5));
        guest.word(scene + 0x2B8, -1);
    } else if (random.chance(25)) {
        // A scripted camera that repeats, near the end of its points.
        const uint32_t key = keys + random.range(0, 11) * 0x10;
        guest.word(key, 0x3809 | (random.next() & 0x380));
        for (int i = 0; i < 12; ++i) guest.word(keys + 0x200 + i * 4, key);
        guest.word(scene + 0x2C0, key);
        guest.word(scene + 0x74, 7);
        guest.word(scene + 0x1400, 3);
        for (int i = 0; i < 2; ++i) guest.word(0x800BA7F0 + i * 0x18A0 + 0x3C4, line);
        guest.word(0x8007E0AC, random.range(0, 1));
        guest.word(scene + 0x1404, random.range(1, 5));
        guest.real(scene + 0x1408, random.real(2.0f, 9.0f));
        guest.word(0x8007DF4C, 7);
        return;
    }
    guest.word(0x8007DF4C, random.range(1, 9)); // cleared by a new flight
    guest.word(scene + 0x1404, random.range(0, 7));
    guest.real(scene + 0x1408, random.chance(70) ? random.real(0.0f, 1.0f) : random.real(0.0f, 9.0f));
}
void race_text_globals(Random& random, Guest guest) {
    layout_globals(random, guest);
    const uint32_t picture = display_record(random);
    guest.word(0x8007D75C, picture);
    const bool doubled = !compare_stock && random.chance(60);
    if (compare_stock) guest.word(picture + 0xC, guest.word(picture + 4));
    guest.word(0x8007E570, 0x800ABE40);
    const int mode = random.pick({0xA, 0xA, 0xB, 0xF, 0x10, 4, 4, 1, 3, 3, 5, 8, 0x11});
    guest.word(0x800923E4, mode);
    // In a doubled buffer the port lays out the other scenes itself, which the
    // frozen translation left to the renderer; see wdc_hres_layout_rom.
    if (doubled || guest.word(picture + 0xC) == guest.word(picture + 4) * 2)
        guest.word(picture + 0xC, guest.word(picture + 4) * (mode == 0xA ? 2 : 1));
    guest.byte(0x80092C78, random.chance(85));
    guest.word(0x8007E0AC, random.chance(80));
    guest.word(0x8007D794, random.chance(15));
    guest.word(0x80092CB0, random.range(0, 9));
    guest.word(0x800923E8, random.chance(20));
    guest.word(0x800923E0, random.range(0, 7));
    guest.word(0x80092364, random.range(0, 4));
    guest.word(0x8007E574, random.range(0, 4));
    guest.word(0x8007E58C, random.range(0, 2));
    guest.word(0x800DF414, random.range(0, 2));
    guest.word(0x800DF410, random.range(-2, 3));
    guest.word(0x800DF3E0, random.range(-150, 10));
    guest.word(0x800DF3E8, random.range(0, 1));
    guest.word(0x800DF3EC, random.range(0, 5));
    for (int i = 0; i < 3; ++i) guest.byte(0x800DF40C + i, random.chance(50));
    for (int i = 0; i < 10; ++i) guest.byte(0x800DE9A0 + i, random.range(0, 2));
    guest.word(0x8007E130, random.range(0, 8));
    guest.word(0x80092368, random.range(0, 6));
    guest.word(0x80092C80, random.range(-1, 4));
    guest.word(0x80092C88, random.pick({0, 8999, 9000, 9001, -5}));
    for (int i = 0; i < 34; ++i) guest.byte(0x800DED48 + i * 0x38 + 0x10, random.chance(50));
    for (int i = 0; i < 4; ++i) {
        const uint32_t scene = 0x800ABE40 + i * 0x1418;
        for (int at = 0; at < 0x10; at += 4) guest.word(scene + at, random.range(0, 320));
        guest.word(scene + 8, random.range(1, 320));
        guest.word(scene + 0x2E0, 0x800BA7F0 + i * 0x18A0);
        guest.word(0x800BA7F0 + i * 0x18A0 + 0xA24, random.range(-1, 4));
    }
}
void race_hud_globals(Random& random, Guest guest) {
    layout_globals(random, guest);
    const uint32_t picture = display_record(random), line = objects + 0x900;
    const int player = random.range(0, 1);
    const uint32_t scene = 0x800ABE40 + player * 0x2830;
    guest.word(0x8007D75C, picture);
    guest.word(picture + 8, random.pick({320, 0x180, 0x181, 640}));
    if (random.chance(50)) guest.word(picture + 0xC, guest.word(picture + 4) * 2);
    else guest.word(picture + 0xC, random.pick({240, 0x100, 0x101, 480, 500}));
    guest.word(picture + 4, random.chance(80) ? guest.word(picture + 4) : random.pick({0x17F, 0x180}));
    guest.word(0x8007E570, scene);
    guest.word(0x8007E574, random.pick({1, 2, 2, 3, 4, 4}));
    guest.word(0x8007E530, random.next());
    guest.word(0x8007D794, random.chance(25));
    guest.word(0x800923E4, random.pick({3, 5, 1, 1, 4, 7, 7, 7}));
    guest.byte(0x80099980, random.chance(50) ? 'K' : 'M');
    guest.word(0x80080D8C, random.range(0, 40));
    guest.word(0x8007DDF4, random.pick({1, 3, 5, 9, 10, 12, 21}));
    guest.word(0x8007DDF8, random.chance(70));
    guest.reals(random, 0x800923EC, 2, 0.0f, 300.0f);
    guest.reals(random, 0x80090920, 2, -90.0f, 90.0f);
    guest.reals(random, 0x80090928, 2, -0.3f, 0.3f);
    guest.word(0x8007FE80, random.range(0, 1));
    guest.word(0x8007FE84, random.range(0, 1));
    guest.word(0x80080640, random.range(0, 1));
    for (uint32_t at : {0x8008003Cu, 0x800802ACu, 0x800802B0u}) guest.word(at, random.range(1, 90));
    for (uint32_t font : {0x80080644u, 0x800809B4u})
        for (uint32_t at : {0x48u, 0x118u, 0x168u}) guest.word(font + at, random.range(1, 30));
    // Glyph strings of the fonts end soon.
    for (uint32_t font : {0x80080644u, 0x800809B4u})
        for (uint32_t at = 0x1A0; at < 0x360; at += 0x10) guest.word(font + at + 0xC, 0);
    for (int i = 0; i < 8; ++i) for (uint32_t at : {8u, 0xCu}) guest.word(0x800805F0 + i * 8 + at, random.range(0, 90));
    const int cars = random.range(2, 6), own = random.range(0, 1);
    guest.word(0x80080D90, cars);
    for (int i = 0; i < cars; ++i) {
        const uint32_t car = 0x800BA7F0 + i * 0x18A0;
        guest.reals(random, car + 0x14, 0x10, -300.0f, 300.0f);
        guest.word(car + 0x3C4, random.chance(85) ? line : 0);
        guest.word(car + 0x3C8, random.range(0, 5));
        const float speed = random.chance(80) ? random.real(0.0f, 95.0f) : random.real(-9.0f, 1.0f);
        guest.real(car + 0x3A4, speed);
        guest.real(car + 0xB64, random.chance(15) ? 89.5f : random.chance(10) ? random.real(1.0f, 6.0f) : speed / random.real(1.0f, 1.4f));
        guest.word(car + 0xDE4, random.range(-1, 6));
        guest.word(car + 0x2F0, random.chance(40));
        guest.real(car + 0x1898, random.chance(15) ? 0.0f : random.real(-300.0f, 900.0f));
        guest.word(car + 0xA18, random.range(0, 11));
        guest.word(car + 0xA24, random.range(0, 7));
        guest.reals(random, car + 0xA44, 12, 0.0f, 300.0f);
        guest.reals(random, car + 0xABC, 2, 0.0f, 300.0f);
    }
    const int second_top = random.pick({0, 0, 0x40, 0x41, 120});
    for (int i = 0; i < 4; ++i) {
        const uint32_t view = 0x800ABE40 + i * 0x1418, hud = view + 0x2C4;
        guest.word(view, random.range(0, 320));
        guest.word(view + 4, i == 2 ? second_top : random.range(0, 240));
        guest.word(view + 8, random.range(1, 640));
        guest.word(view + 0xC, random.range(1, 480));
        guest.word(view + 0x2E0, 0x800BA7F0 + (own ^ (i >> 1)) * 0x18A0);
        guest.word(view + 0x7C, random.chance(5));
        guest.word(view + 0x1400, random.pick({0, 0, 0, 2}));
        guest.word(view + 0x1414, random.chance(20) ? 0 : guest.word(0x8007E530) - random.pick({0, 20, 31, 32, 32, 33, 40, 48, 64, 66, 72, 100, 300}));
        guest.word(view + 0x2E8, random.range(0, 2));
        guest.word(view + 0x2EC, random.chance(30));
        guest.word(view + 0x2F0, random.range(0, 2));
        guest.word(hud, random.range(-1, 1));
        guest.word(hud + 4, random.range(0, 500));
        guest.word(hud + 8, random.range(0, 200));
        guest.word(hud + 0xC, random.range(0, 1));
        guest.word(hud + 0x10, random.range(0, 1));
        guest.real(hud + 0x14, random.chance(20) ? -1.0f : random.real(0.0f, 4.2f));
    }
}
void race_load_globals(Random& random, Guest guest) {
    // Cleared by the loader, so not zero before.
    for (uint32_t at : {0x8007D824u, 0x80092CC8u, 0x8007DF50u, 0x8007DF54u, 0x8007DF58u}) guest.word(at, 1);
    layout_globals(random, guest, true);
    const uint32_t track = objects + 0x800;
    for (int i = 0; i < 0xA0; i += 4) guest.word(0x80092360 + i, random.range(0, 34));
    guest.word(0x80092360, random.range(1, 2));
    guest.word(0x80092364, random.range(0, 6));
    guest.word(0x800923D0, random.range(-1, 13));
    guest.word(0x800923D4, random.range(0, 5));
    guest.word(0x800923D8, random.chance(50));
    guest.word(0x800923DC, random.chance(40));
    guest.word(0x800923E4, random.chance(25) ? random.range(0, 9) : random.pick({3, 4, 5, 5, 7, 0xA, 0xB, 0xF, 0x10, 0x11, 0x12, 0x13}));
    guest.word(0x800923E8, random.chance(30));
    guest.reals(random, 0x800923EC, 2, -90.0f, 300.0f);
    guest.byte(0x80099981, random.chance(30) ? 'L' : random.next());
    guest.word(0x8009997C, random.range(0, 2));
    guest.word(0x80099970, random.range(-1, 9));
    guest.word(0x80099974, random.range(-1, 9));
    guest.word(0x800821B0, track);
    guest.word(track + 0x2C, 4);
    guest.word(0x8007D764, random.chance(50) ? display_record(random) : objects + 0x700);
    guest.word(objects + 0x700, random.pick({320, 321}));
    guest.word(objects + 0x704, random.pick({240, 241}));
    guest.word(0x8007DD00, random.next());
    guest.word(0x8007DD04, random.next());
    guest.word(0x8007D6E4, random.chance(20));
    guest.word(0x8007D704, random.next());
    guest.word(0x8007E700, random.next());
    guest.word(0x8007DF40, random.next());
    guest.noise(random, 0x800BC38C, 4);
    for (int i = 0; i < 6; ++i) guest.byte(0x800BA7F0 + i * 0x18A0 + 0x189C, random.next());
}

#define ENTRIES(name) #name, stock_##name, frozen_##name, name

// Career records with their ids, and few earned flags. Cars, teams, events and
// tracks each run one past their last id, which no cheat may unlock.
void career_records(Random& random, Guest guest) {
    const auto flag = [&](uint32_t at) { guest.byte(at, random.chance(75) ? 0 : random.range(1, 2)); };
    for (int i = 0; i <= 36; ++i) {
        guest.word(car_records + i * 20 + 8, i - 1);
        flag(car_records + i * 20);
        flag(car_records + i * 20 + 1);
    }
    for (int i = 0; i <= 15; ++i) {
        guest.word(team_records + i * 40, i);
        flag(team_records + i * 40 + 0x10);
        guest.word(team_records + i * 40 + 0x14, random.range(1, 3));
    }
    for (int i = 0; i <= 20; ++i) {
        guest.word(event_records + i * 112 + 0x50, i);
        flag(event_records + i * 112 + 0x4C);
    }
    for (int i = 0; i <= 58; ++i) {
        guest.word(track_records + i * 8, i);
        flag(track_records + i * 8 + 5);
    }
}
void menu_page_globals(Random& random, Guest guest) {
    career_records(random, guest);
    const uint32_t career = 0x80097D00;
    guest.word(0x80099AF0, random.range(0, 2));
    guest.word(0x80099828, random.range(0, 0x2E));
    guest.word(0x800DF92C, team_records + random.range(0, 15) * 40);
    guest.word(0x800DF930, car_records + random.range(0, 36) * 20);
    guest.word(0x800B74A4, random.chance(50));
    for (int i = 0; i < 0x2E; ++i)
        if (random.chance(40)) guest.word(0x80098E44 + i * 8, random.range(2, 6));
    guest.noise(random, 0x80092360, 0xA0);
    // What Quick Race and championship setup read.
    for (int i = 0; i < 8; ++i) {
        guest.word(career + 0x10DC + i * 4, random.range(0, 7));
        guest.word(career + 0x107C + i * 8, random.range(0, 34));
        guest.byte(career + 0x6E8 + i * 112 + 0x4C, random.chance(10));
        guest.word(career + 0x6E8 + i * 112 + 0x50, 10 + i);
    }
    guest.word(career + 0x1068, random.range(0, 57));
    guest.word(career + 0x106C, random.range(0, 34));
    guest.byte(career + 0x1075, random.chance(60));
    guest.byte(career + 0x10FD, random.chance(20));
    guest.word(0x800923E4, random.pick({3, 5, 8, 2}));
    guest.word(menu + 0x17A0, random.range(0, 6));
    guest.word(menu + 0x17A4, random.range(0, 6));
    guest.word(menu + 0x17A8, random.range(1, 10));
    guest.byte(menu + 0x17AD, random.chance(50));
    guest.word(menu + 0x17B0, random.range(0, 90));
    guest.word(menu + 0x17E4, random.range(3, 4));
    guest.byte(menu + 0x17ED, random.chance(50) ? random.range(1, 255) : 0);
    guest.word(menu + 0x17F4, random.chance(10) ? 0x0C : random.range(0, 0x2E)); // the options page counts its own lines
    guest.word(menu + 0x17F8, random.range(0, 0x2E));
    guest.byte(menu + 0x17FC, random.chance(70));
    for (int i = 0; i < 10; ++i) {
        guest.byte(menu + 0x1790 + i, random.chance(60));
        guest.word(menu + 0x17B4 + i * 4, random.range(-20, 40));
    }
    guest.word(menu + 0x179C, random.range(0, 6));
    guest.byte(menu + 0x17AE, random.chance(60));
    arena(guest);
}
void menu_scenarios(std::vector<Scenario>& list) {
    constexpr unsigned many = 1500; // 47 pages
    const Watch menu_watch{{menu + 0x1790, 0x70}, {0x80099828, 4}, {0x800DF92C, 8}, {0x80098E40, 0x170}, {0x80099AF0, 4}, {0x80092360, 0xA0}};
    // Callees may move the state a body has to read again.
    const auto disturb = [](Random& random, Guest guest) {
        if (random.chance(6)) guest.word(menu + 0x17A0, random.range(0, 6));
        if (random.chance(4)) guest.byte(menu + 0x1790 + random.range(0, 9), random.chance(50));
        if (random.chance(3)) guest.word(menu + 0x17B0, random.range(0, 50));
        if (random.chance(3)) guest.word(0x800DF930, car_records + random.range(0, 36) * 20);
        if (random.chance(3)) guest.word(0x800DF92C, team_records + random.range(0, 15) * 40);
    };
    const auto page = [](Random& random, Guest guest, recomp_context& ctx) {
        menu_page_globals(random, guest);
        ctx.r4 = address(menu);
    };
    for (auto& [name, stock, frozen, native] : std::initializer_list<std::tuple<const char*, recomp_func_t*, recomp_func_t*, recomp_func_t*>>{
             {ENTRIES(func_80057FD4)}, {ENTRIES(func_8005906C)}, {ENTRIES(func_8005AE44)}, {ENTRIES(func_8005B218)}})
        list.push_back({name, stock, frozen, native, page, menu_watch, disturb, Scenario::Nothing, true, many});

    list.push_back({ENTRIES(func_8005821C), [page](Random& random, Guest guest, recomp_context& ctx) {
        page(random, guest, ctx);
        ctx.r5 = address(random.pick({0u, 1u, 0x100u, 0xFFu}));
        guest.word(menu + 0x17A8, random.chance(10) ? 0 : random.range(1, 10));
        guest.byte(menu + 0x1790, 1); // the search ends
    }, menu_watch, {}, Scenario::Nothing, true, many});
    list.push_back({ENTRIES(func_800598F4), [page](Random& random, Guest guest, recomp_context& ctx) {
        page(random, guest, ctx);
        static constexpr uint32_t targets[] = {2, 4, 7, 8, 9, 0x10, 0x11, 0x12, 0x13, 0x14, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E,
            0x1F, 0x21, 0x22, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B};
        const uint32_t to = random.chance(90) ? random.pick(targets) : random.range(-1, 0x2F);
        ctx.r5 = address(to);
        const uint32_t from = 0x80099828;
        // The pages that some arrivals ask about.
        if (random.chance(35))
            guest.word(from, to == 0x1E ? random.pick({9, 15}) : to == 0x24 ? 15 : to == 0x12 ? 0x14 :
                to == 2 || to == 9 ? 0 : to == 0x2B ? random.pick({0x12, 0x2B}) : to);
    }, menu_watch, disturb, Scenario::Nothing, true, many * 2});

    // The championship's own records, in place. Few are offered, so the search
    // runs on; ids past the list belong to no series.
    const auto offered = [](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(objects);
        const bool none = random.chance(40);
        for (int i = 0; i < 9; ++i) {
            const uint32_t event = objects + 0x6E8 + i * 112, team = objects + 0x144 + i * 40;
            guest.word(event + 0x50, random.range(9, 21));
            guest.byte(event + 0x4C, i == 8 || (!none && random.chance(20)));
            guest.word(team, random.range(6, 16));
            guest.byte(team + 0x10, i == 8 || (!none && random.chance(20)));
        }
    };
    list.push_back({ENTRIES(func_800664F4), offered, {}, {}, Scenario::Integer});
    list.push_back({ENTRIES(func_80066558), offered, {}, {}, Scenario::Integer});

    const uint32_t panel = objects + 0x1000;
    list.push_back({ENTRIES(func_8005E708), [panel](Random& random, Guest guest, recomp_context& ctx) {
        menu_page_globals(random, guest);
        ctx.r4 = address(panel);
    }, {{panel + 0x500, 0xC0}}, disturb});
    for (auto& [name, stock, frozen, native] : std::initializer_list<std::tuple<const char*, recomp_func_t*, recomp_func_t*, recomp_func_t*>>{
             {ENTRIES(func_8005EF20)}, {ENTRIES(func_8005F11C)}})
        list.push_back({name, stock, frozen, native, [panel](Random& random, Guest guest, recomp_context& ctx) {
            menu_page_globals(random, guest);
            if (random.chance(30)) for (int i = 0; i <= 58; ++i) guest.byte(track_records + i * 8 + 5, 0);
            ctx.r4 = address(panel);
            ctx.r5 = address(random.pick({0u, 1u, 0x100u, 0x80u}));
            guest.word(panel + 0x588, random.range(-2, 7));
            guest.word(panel + 0x594, random.range(0, 9));
        }, {{panel + 0x580, 0x40}}});
    list.push_back({ENTRIES(func_8006B998), [panel](Random& random, Guest guest, recomp_context& ctx) {
        menu_page_globals(random, guest);
        ctx.r4 = address(panel);
        ctx.r5 = address(guest.word(0x800DF92C));
        ctx.r6 = address(guest.word(0x800DF930));
    }, {{panel + 0x7C0, 0x14}}, [panel](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(panel + 0x7D0, random.range(20, 28));
        if (random.chance(3)) guest.word(0x800DF92C, team_records + random.range(0, 15) * 40);
    }});

    const auto pause_globals = [](Random& random, Guest guest, recomp_context&) {
        guest.word(0x800923E4, random.chance(30) ? 2 : random.range(-1, 0x14));
        guest.word(0x800923E8, random.chance(40));
        guest.word(0x80092CB0, random.chance(20) ? random.range(1, 3) : 0);
        guest.word(0x8007D794, random.chance(85));
        guest.word(0x80092C58, random.chance(60) ? -1 : random.range(0, 2));
        guest.word(0x80080D94, random.range(0, 3));
        guest.word(0x800DE998, random.pick({6, 6, 6, 2, 5}));
        guest.word(0x800DE940, random.pick({0, 1, 1, 1, 2, 3, 4, 5, 5}));
        guest.byte(0x800DE994, random.chance(35));
        guest.byte(0x800DE995, 0);
        guest.word(0x80099C60, random.chance(50));
        guest.word(0x80099970, random.range(0, 9));
        guest.word(0x80099974, random.range(0, 9));
        guest.word(0x80097D00 + 0x1060, random.range(0, 3));
        guest.byte(0x80097D00 + 0x10FF, random.chance(20));
    };
    const Watch pause_watch{{0x800DE940, 4}, {0x800DE994, 8}, {0x8007E130, 4}, {0x80098D60, 4}, {0x800B7400, 4}, {0x800B747C, 4}};
    list.push_back({ENTRIES(func_8004580C), pause_globals, pause_watch, [](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(0x8007D794, random.chance(60));
        if (random.chance(4)) guest.byte(0x800DE994, random.chance(50));
        if (random.chance(3)) guest.word(0x800DE940, random.range(0, 5));
        if (random.chance(3)) guest.word(0x800923E4, random.range(0, 9));
    }, Scenario::Nothing, true, many});
    list.push_back({ENTRIES(func_8004654C), pause_globals, pause_watch});
}

std::vector<Scenario> scenarios() {
    const uint32_t object = objects + 0x1000;
    const Watch object_watch{{object, 0x100}};
    std::vector<Scenario> list;
    for (auto& [name, stock, frozen, native] : std::initializer_list<std::tuple<const char*, recomp_func_t*, recomp_func_t*, recomp_func_t*>>{
             {ENTRIES(func_800565E0)}, {ENTRIES(func_800565EC)}, {ENTRIES(func_80056974)}, {ENTRIES(func_80056B90)},
             {ENTRIES(func_80057000)}, {ENTRIES(func_80057420)}, {ENTRIES(func_8006663C)}, {ENTRIES(func_8006969C)},
             {ENTRIES(func_800696A8)}})
        list.push_back({name, stock, frozen, native, accessor, {}, {}, Scenario::Integer});
    list.push_back({ENTRIES(func_80066648), accessor});
    menu_scenarios(list);

    list.push_back({ENTRIES(func_80001D88), [](Random& random, Guest guest, recomp_context&) {
        guest.word(0x8007D848, 0x80000400 + random.range(0, 0x1000) * 4);
    }, {{0x8007D848, 4}}, [](Random& random, Guest guest) {
        if (random.chance(30)) guest.word(0x8007D848, 0x80000400 + random.range(0, 0x1000) * 4);
    }});

    list.push_back({ENTRIES(func_80002F58), [](Random& random, Guest guest, recomp_context& ctx) {
        // A real ring record so pedal actions apply, or a detached one.
        const uint32_t record = random.chance(80) ? 0x800B97E8 + random.range(0, 7) * 0x200 : objects + 0x100;
        const uint32_t pad = 0x800AAAE0;
        guest.noise(random, record, 0x7C);
        guest.word(record + 0x74, pad);
        guest.byte(record + 0x27, random.chance(30) ? random.next() : 0);
        guest.half(pad, random.next());
        guest.byte(pad + 2, random.next());
        guest.byte(pad + 3, random.next());
        guest.byte(pad + 4, random.chance(20) ? random.pick({8, 4, 1}) : 0);
        guest.word(0x8007DF94, random.chance(20) ? 2 : 0);
        ctx.r4 = address(record);
    }});

    list.push_back({ENTRIES(func_80008ED8), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t trail = objects + 0x100, buffer = objects + 0x200;
        const int capacity = random.range(1, 40);
        guest.word(trail, buffer);
        for (int i = 4; i <= 12; i += 4) guest.word(trail + i, random.range(-2000, 2000) * 65536);
        guest.word(trail + 0x10, objects + 0x4000);
        guest.word(trail + 0x14, random.range(0, capacity - 1));
        guest.word(trail + 0x18, random.range(0, capacity));
        guest.word(buffer, objects + 0x5000);
        guest.word(buffer + 4, capacity);
        guest.word(buffer + 0x10, objects + 0x6000);
        guest.reals(random, objects + 0x300, 3, -2000.0f, 2000.0f);
        guest.reals(random, objects + 0x320, 3, -1.0f, 1.0f);
        guest.word(0x8007DC20, random.chance(30));
        ctx.r4 = address(trail);
        ctx.r5 = address(objects + 0x300);
        ctx.r6 = address(random.range(-4096, 4096));
        ctx.r7 = address(objects + 0x320);
        guest.word(stack_top + 0x10, random.range(0, 4));
        guest.word(stack_top + 0x14, random.next());
    }});

    list.push_back({ENTRIES(func_8000C0D0), [](Random& random, Guest guest, recomp_context& ctx) {
        guest.word(0x800ABE30, random.range(0, 7));
        guest.word(0x800ABE34, random.range(0, 7));
        ctx.r4 = address(objects + 0x100);
    }});

    list.push_back({ENTRIES(func_800108B4), [](Random& random, Guest guest, recomp_context&) {
        guest.word(0x80080D90, random.range(-1, 8));
        guest.word(0x8007E570, random.chance(70) ? 0x800ABE40 : objects);
        guest.word(0x8007D848, random.chance(70) ? 0x8004E950 : 0x8000C560);
        // The player always hides the staged cars on pages 0 and 44.
        guest.word(0x80094810, compare_stock ? 7 : random.pick({0, 44, 7}));
        // The recovered car draw runs too; its scene follows the active one.
        const uint32_t scene = guest.word(0x8007E570);
        car_view_globals(random, guest);
        for (int i = 0; i < 9; ++i) car_draw_globals(random, guest, 0x800BA7F0 + i * 0x18A0, i % 4);
        guest.word(0x8007E570, scene);
        for (uint32_t at = 0x60; at < 0xA0; at += 4) guest.word(scene + at, guest.word(objects + 0x300 + at));
    }, {}, [](Random& random, Guest guest) {
        if (random.chance(2)) guest.word(0x80080D90, random.range(0, 8));
        if (random.chance(2)) guest.word(0x8007E570, random.chance(50) ? 0x800ABE40 : objects);
    }});

    list.push_back({ENTRIES(func_80017164), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t car = objects + 0x8000;
        guest.reals(random, car, 0x380, -8.0f, 8.0f);
        guest.reals(random, car + 0xBA4 + 0x30, 4, -40.0f, 120.0f);
        guest.reals(random, car + 0xBA4 + 0xF8, 4, -0.3f, 0.3f);
        if (random.chance(20)) guest.real(car + 0xBA4 + 0xF8, -0.11f);
        if (random.chance(20)) guest.real(car + 0xBA4 + 0x30, 10.0f);
        ctx.r4 = address(car);
    }, {{objects + 0x8000, 0xE00}}});

    list.push_back({ENTRIES(func_8001F7F8), [](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(objects + 0x4000);
        for (uint32_t slot : {0xA04u, 0xA06u}) guest.half(objects + 0x4000 + slot, random.range(-1, 15));
        for (int i = 0; i < 16; ++i) guest.word(0x800B20D0 + i * 12, random.chance(50) ? random.next() : 0);
    }});
    list.push_back({ENTRIES(func_8001F9CC), [](Random& random, Guest guest, recomp_context&) {
        sound_globals(random, guest);
        guest.noise(random, 0x800B20D0, 16 * 12);
    }});
    list.push_back({ENTRIES(func_800214C8), [](Random& random, Guest guest, recomp_context&) {
        sound_globals(random, guest);
        if (random.chance(20)) guest.byte(0x8007E834, 0);
    }, {{0x800B2280, 0x38 * 24}}});

    list.push_back({ENTRIES(func_800224F0), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        scene_room(guest);
        guest.word(object, empty_model);
        guest.word(object + 0x10, objects + 0x300);
        for (uint32_t count : {0x2Cu, 0x34u}) guest.word(objects + 0x300 + count, 0); // a joint without points or children
        guest.word(object + 0x24, random.chance(50) ? objects + 0x400 : 0);
        guest.word(0x8007ED6C, objects + 0x500);
        guest.word(0x8007E570, objects + 0x700);
    }, {{objects, 0x2000}, {objects + 0x30000, 0x8000}}});

    list.push_back({ENTRIES(func_80024FCC), [](Random& random, Guest guest, recomp_context&) {
        submit_globals(random, guest);
    }, {{0x8007D840, 4}, {0x8007ED84, 0x40}, {0x800B4BB0, 0x20}, {commands, 0x500}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.word(0x8007FD30, random.range(0, 1));
        if (random.chance(10)) guest.word(0x8007ED94, random.range(0, 1));
    }});

    list.push_back({ENTRIES(func_80025378), [](Random& random, Guest, recomp_context& ctx) {
        ctx.r4 = address(random.pick({0x40000u, 0x60000u, 0x20000u, 0x12348u}));
        ctx.r5 = address(random.range(0, 0x80000));
        ctx.r6 = address(random.range(0, 0x80000));
    }, {{0x8007ED50, 8}, {0x8007ED90, 4}, {0x800B3830, 16}}});

    list.push_back({ENTRIES(func_8002CB0C), [](Random& random, Guest guest, recomp_context& ctx) {
        guest.word(0x800923E4, random.range(0x0E, 0x15));
        const bool race = random.chance(60);
        ctx.r4 = race ? address(0x8000C0D0) : 0;
        ctx.r5 = address(race ? 1 : random.range(-1, 3));
    }, {{0x8007FDF0, 0x80}}, {}, Scenario::Nothing, false});

    list.push_back({ENTRIES(func_8002D99C), [](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(objects + 0x100);
        for (int i = 0; i < 3; ++i) {
            const uint32_t vertex = objects + 0x200 + i * 0x20;
            (&ctx.r5)[i] = address(vertex);
            guest.word(vertex, random.range(-2000, 4000));
            guest.word(vertex + 4, random.range(-2000, 2000));
        }
        guest.word(0x8007FE80, random.range(0, 2));
        guest.word(0x8007FE84, random.range(0, 2));
        guest.word(0x8007D75C, objects + 0x400);
        guest.word(objects + 0x408, random.pick({320, 640}));
        arena(guest);
    }, {{objects + 0x30000, 0x8000}}});

    list.push_back({ENTRIES(func_80031674), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t car = objects + 0x4000, model = objects + 0x5000;
        ctx.r4 = address(car);
        guest.word(car, model);
        for (uint32_t at : {0x7Cu, 0x80u, 0x8Cu, 0x94u, 0x84u, 0x88u}) guest.word(model + at, objects + 0x6000 + at * 8);
        guest.word(0x8007DF80, random.chance(30));
        guest.word(0x8007DF7C, random.chance(30));
    }, {{objects + 0x4000, 0x600}}});

    list.push_back({ENTRIES(func_8004F840), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        guest.word(object + 0x20, random.chance(60));
        guest.word(object + 0x2C, compare_stock ? 0 : random.range(-5, 900));
        arena(guest);
    }, {{0x8007ED84, 4}, {0x8007FE74, 4}, {object, 0x40}}});
    list.push_back({ENTRIES(func_800500E0), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        menu_globals(random, guest);
        guest.word(object + 0x60, random.range(-1, 3));
        guest.word(object + 0x74, random.chance(20));
        guest.word(object + 0x78, guest.word(0x80099AF0) ^ uint32_t(random.chance(10)));
        guest.byte(object + 0x30, random.chance(50));
        arena(guest);
    }, arena_watch, [object](Random& random, Guest guest) {
        if (random.chance(15)) menu_globals(random, guest);
        if (random.chance(15)) guest.word(object + 0x78, guest.word(0x80099AF0));
    }});
    list.push_back({ENTRIES(func_8005063C), [object](Random&, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        arena(guest);
    }, arena_watch});
    list.push_back({ENTRIES(func_80051028), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        ctx.r5 = address(random.range(-400, 400));
        ctx.r6 = address(random.range(-300, 300));
        guest.byte(object + 0x10, random.chance(50) ? random.next() : 0);
    }, object_watch, [object](Random& random, Guest guest) { guest.noise(random, object + 8, 8); }});
    list.push_back({ENTRIES(func_8005A9E8), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        guest.word(object + 0x17A8, random.range(-1, 10));
        guest.word(object + 0x17A0, random.range(0, 9));
        guest.word(object + 0x179C, random.range(0, 6));
        guest.byte(object + 0x17AE, random.chance(60));
        guest.word(object + 0x17B0, random.range(0, 200));
        for (int i = 0; i < 10; ++i) {
            guest.byte(object + 0x1790 + i, random.chance(50));
            guest.word(object + 0x17B4 + i * 4, random.range(-20, 40));
        }
        arena(guest);
    }, {{0x8007ED84, 4}, {0x8007FE74, 4}, {object + 0x1790, 0x60}}, [object](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(object + 0x17A0, random.range(0, 9));
        if (random.chance(5)) guest.word(object + 0x17B0, random.range(0, 200));
        if (random.chance(5)) guest.word(object + 0x17A8, random.range(1, 10));
        if (random.chance(5)) guest.word(object + 0x17B4 + random.range(0, 9) * 4, random.range(-20, 40));
    }});

    list.push_back({ENTRIES(func_8005C198), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        guest.word(object + 0x14C, random.range(0, 7));
    }, {{object + 0x100, 0x100}, {0x800BA7F0, 0xC500}}, [object](Random& random, Guest guest) {
        if (random.chance(20)) guest.word(object + 0x14C, random.range(0, 7));
        if (random.chance(20)) guest.word(object + 0x174, random.next());
    }});

    list.push_back({ENTRIES(func_80067F94), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        ctx.r5 = address(random.pick({0, 1, 2, 2, 2, 3, 10, -1}));
        for (int i = 0; i < 8; ++i) {
            guest.word(object + 0x10DC + i * 4, random.range(0, 7));
            guest.word(object + 0x107C + i * 8, random.range(0, 34));
        }
        guest.byte(object + 0x1100, random.chance(50) ? random.next() : 0);
        guest.word(object + 0x20C, 12);
        guest.word(object + 0x20C + 0x14, random.range(1, 3));
        guest.word(0x80092368, random.chance(70) ? 33 : random.range(0, 34));
    }, {{0x80092360, 0xA0}, {0x80099B54, 0xA0}, {object + 0x1000, 0x110}}});

    list.push_back({ENTRIES(func_800013DC), [](Random& random, Guest guest, recomp_context&) {
        swap_globals(random, guest);
    }, {{0x8007D740, 0x40}, {0x8007D844, 0xC}, {0x800927A4, 4}, {0x8009297C, 4}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.word(0x8007D754, random.next());
        if (random.chance(10)) guest.word(0x8007D768, random.chance(50));
        if (guest.word(0x8007D76C) && random.chance(20)) guest.word(0x8007D76C, 0);
    }});

    list.push_back({ENTRIES(func_80016DF8), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t record = random.chance(80) ? 0x800B97E8 + random.range(0, 7) * 0x200 : objects + 0x100;
        const uint32_t car = random.chance(60) ? 0x800BA7F0 : random.chance(50) ? 0x800BC090 : objects + 0x4000;
        const uint32_t drive = car + 0xBA4;
        guest.noise(random, record, 0x7C);
        guest.word(record + 0x74, 0x800AAAE0);
        // Mostly on the throttle; the low bits are digital A and B.
        // Only the port tags analog pedals (bits 29 and 30).
        const uint32_t tags = compare_stock ? 0 : 0x60000000;
        guest.word(record, (random.next() & (tags | 0x13FFFF)) | (random.chance(70) ? 0x10000 : 0) | (random.chance(30) ? 0x40000 : 0));
        guest.reals(random, car, 0x1890 / 4, -40.0f, 60.0f);
        // Race progress, compared against a lead of exactly 25.
        for (uint32_t other : {0x800BA7F0u, 0x800BC090u}) guest.real(other + 0xA28, float(random.range(0, 4)) * 12.5f + (random.chance(50) ? 0.5f : 0.0f));
        guest.word(drive + 0x240, random.range(0, 6));
        guest.byte(drive + 0xCF8, random.next());
        guest.word(0x80092350, random.chance(60));
        guest.word(0x800923E4, random.pick({3, 4, 4, 8}));
        guest.word(0x800923FC, random.chance(60));
        guest.word(0x8007DF94, random.chance(20) ? 2 : 0);
        ctx.r5 = address(record);
        ctx.r6 = address(car);
    }, {{0x800BA7F0, 0x3140}, {0x800B97E8, 0x1000}, {objects, 0x6000}}, [](Random& random, Guest guest) {
        // The gearbox moves the gear between reads.
        for (uint32_t car : {0x800BA7F0u, 0x800BC090u, objects + 0x4000})
            if (random.chance(20)) guest.word(car + 0xBA4 + 0x240, random.range(0, 6));
        if (random.chance(10)) guest.word(0x800B97E8 + random.range(0, 7) * 0x200, random.next() & (compare_stock ? 0x17FFFF : 0x6017FFFF));
    }});

    list.push_back({ENTRIES(func_800230D4), [object](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t scene = objects + 0x300;
        ctx.r4 = address(object);
        guest.byte(object + 0x1E, random.range(0, 6));
        guest.word(object + 0x18, objects + 0x2000);
        scene_room(guest);
        guest.word(object + 0x8, empty_model);
        empty_props(guest, objects + 0x2000, 6);
        guest.word(0x8007E570, scene);
        guest.word(scene + 0x7C, random.chance(40) ? random.range(1, 3) : 0);
        guest.word(0x8007E580, random.range(0, 3));
        guest.word(0x8007E930, random.range(0, 8));
        guest.word(0x8007ED6C, objects + 0x500);
        guest.word(0x8007ED40, commands);
        guest.word(0x800821B0, random.next());
    }, {{0x8007ED40, 4}, {commands, 0x100}, {objects + 0x30000, 0x8000}}, [object](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(objects + 0x37C, random.range(0, 1));
        if (random.chance(5)) guest.byte(object + 0x1E, random.range(0, 6));
        if (random.chance(5)) guest.word(0x8007ED40, commands + 0x80);
    }, Scenario::Integer});

    list.push_back({ENTRIES(func_80024944), [](Random& random, Guest guest, recomp_context&) {
        blend_globals(random, guest);
    }, {{0x8007ED84, 4}, {commands, 0x100}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.word(0x8007E0AC, random.next());
        if (random.chance(10)) guest.word(objects + 0x110, 320);
    }});

    list.push_back({ENTRIES(func_80042FA8), [](Random& random, Guest guest, recomp_context&) {
        audio_globals(random, guest);
    }, {{0x800928C0, 8}, {0x800D5880, 0x1E0}}, [](Random& random, Guest guest) {
        if (random.chance(20)) guest.byte(0x8009289C, random.range(3, 255));
        if (random.chance(20)) guest.word(0x800928C0, random.range(0, 0xFFF) * 4);
    }});

    list.push_back({ENTRIES(func_8004D450), [](Random& random, Guest guest, recomp_context&) {
        guest.byte(0x80092DE4, random.chance(90));
        guest.byte(0x80092DE0, random.chance(20));
        guest.word(0x80092DEC, random.chance(50));
        for (uint32_t gate : {0x8007D858u, 0x8007D794u, 0x8007DF44u}) guest.word(gate, random.chance(10));
        for (int player = 0; player < 2; ++player) {
            guest.byte(0x800DF460 + player, random.chance(80));
            for (uint32_t at = 0x800DF464; at <= 0x800DF478; at += 4)
                guest.half(at + player * 2, random.chance(40) ? 0 : random.range(-2, 9));
        }
    }, {{0x800DF460, 0x20}, {0x80092DE0, 0x10}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.word(random.pick({0x8007D858u, 0x8007D794u, 0x8007DF44u}), random.chance(50));
        if (random.chance(10)) guest.half(0x800DF468 + random.range(0, 1) * 2, random.range(0, 1));
    }});

    list.push_back({ENTRIES(func_80068AA8), [object](Random& random, Guest guest, recomp_context& ctx) {
        ctx.r4 = address(object);
        guest.word(object + 0x1068, random.range(0, 57));
        guest.word(object + 0x106C, random.range(0, 34));
        // Opponent ranks on both sides of the last full grid.
        for (int model = 0; model < 35; ++model) guest.half(0x800962BC + model * 18, random.range(20, 30));
        guest.byte(object + 0x1075, random.chance(60));
        guest.byte(object + 0x10FC, random.chance(50) ? random.next() : 0);
        guest.word(0x800923E4, random.pick({3, 3, 3, 5, 5, 8, 2}));
        for (int i = 0; i < 0xA0; i += 4) guest.word(0x80099B54 + i, random.range(0, 34));
    }, {{0x80092360, 0xA0}, {0x80099B54, 0xA0}, {object + 0x1000, 0x110}}, [object](Random& random, Guest guest) {
        if (random.chance(5)) guest.word(object + 0x106C, random.range(0, 34));
        if (random.chance(5)) guest.word(0x800923E0, compare_stock ? random.range(2, 5) : random.range(1, 6)); // the port maps 1 lap to a profile
    }});

    list.push_back({ENTRIES(func_80012354), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t camera = (random.chance(80) ? 0x800ABE40 : objects) + 0x11C;
        const uint32_t target = objects + 0x2000, car = objects + 0x4000;
        guest.reals(random, camera, 0x108 / 4, -40.0f, 40.0f);
        guest.reals(random, target, 0x10, -40.0f, 40.0f);
        if (random.chance(20)) for (int i = 0; i < 12; i += 4) guest.word(camera + 0x30 + i, random.chance(80) ? 0 : random.pick({0x80000000u, 0x3F800000u}));
        for (uint32_t axis : {0u, 4u}) if (random.chance(40)) guest.word(target + axis, 0);
        guest.word(camera + 0x80, target);
        guest.real(camera + 0x8C, random.chance(90) ? random.real(0.5f, 3.0f) : 0.0f);
        guest.word(camera + 0xF8, random.chance(30));
        guest.word(0x8007D848, random.chance(80) ? 0x8000C560 : 0x8004E950);
        guest.word(0x8007DF40, random.chance(80));
        const int first = random.range(0, 49);
        guest.word(car + 0xF18, first);
        guest.word(car + 0xF1C, (first + random.range(0, 5)) % 50);
        guest.real(car + 0x3A4, random.chance(30) ? random.pick({10.5f, 20.0f}) : random.real(0.0f, 30.0f));
        ctx.r4 = address(camera);
        ctx.r5 = random.chance(30);
        ctx.r6 = random.chance(85) ? address(car) : 0;
    }, {{0x800ABE40 + 0x11C, 0x110}, {objects + 0x11C, 0x110}}});

    list.push_back({ENTRIES(func_8001FC64), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t scene = 0x800ABE40 + random.range(0, 3) * 0x1418, index = random.range(0, 3);
        const uint32_t car = 0x800BA7F0 + index * 0x18A0;
        car_sound_globals(random, guest, car, index);
        guest.word(0x8007E570, scene);
        guest.word(scene + 0x2E0, random.chance(60) ? car : 0);
        guest.word(scene + 0x74, random.range(-1, 2));
        ctx.r4 = address(car);
    }, {{0x800BA7F0, 0x18A0 * 4}, {0x800B20C0, 0x140}, {0x8007E850, 0x30}}, [](Random& random, Guest guest) {
        if (random.chance(10)) guest.half(0x800BA7F0 + random.range(0, 3) * 0x18A0 + 0xA0E, random.range(0, 1));
    }});

    list.push_back({ENTRIES(func_8002343C), [](Random& random, Guest guest, recomp_context&) {
        track_globals(random, guest);
    }, {{0x8007ED40, 4}, {0x8007E910, 0x20}, {commands, 0x100}, {objects + 0x30000, 0x8000},
        {wdc::visibility::track_section_list, 0x80}}});

    list.push_back({ENTRIES(func_800364A0), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t car = random.chance(60) ? 0x800BA7F0 : 0x800BC090;
        guest.noise(random, car, 0x18A0);
        guest.word(0x80092350, random.next());
        guest.reals(random, objects + 0x100, 16, -900.0f, 900.0f);
        ctx.r4 = address(car + 0xBA4);
        ctx.r5 = address(objects + 0x100);
        ctx.r6 = random.chance(60) ? 27 : random.range(0, 35);
    }, {{0x800BA7F0, 0x3140}, {0x80092350, 4}}, [](Random& random, Guest guest) {
        // Settling moves the contact history.
        for (uint32_t car : {0x800BA7F0u, 0x800BC090u}) guest.noise(random, car + 0xBA4 + 0x28C, 0xC0);
    }});

    list.push_back({ENTRIES(func_8004E950), [](Random& random, Guest guest, recomp_context&) {
        submit_globals(random, guest);
        layout_globals(random, guest, true);
        guest.word(0x8007FE14, random.chance(80));
        guest.word(0x80092EB8, random.chance(50));
        guest.byte(0x80092E14, random.chance(40));
        guest.word(0x80094F94, random.range(12, 16));
        guest.byte(0x80092EBC, random.chance(90));
        guest.byte(0x80092EC0, random.chance(50));
        guest.word(0x80092EC4, random.range(-5, 4));
        guest.word(0x80092ECC, random.pick({0, 5, 6, 7, 9, 10, 11, 20, 21, 599, 600, 601}));
        guest.word(0x80099828, random.chance(70) ? 0x2C : random.range(0, 46));
        guest.word(0x80099970, random.range(-1, 9));
        guest.word(0x80099974, random.range(-1, 9));
        guest.word(0x8007D790, random.chance(40));
    }, {{0x80092EB0, 0x20}, {0x80094F94, 4}, {0x800927A4, 4}, {0x8009297C, 4}, {0x800923E4, 4}},
    [](Random& random, Guest guest) {
        if (random.chance(40)) guest.word(0x8007FE14, 1);
        if (random.chance(3)) guest.word(0x80092EB8, random.chance(50));
        if (random.chance(5)) guest.word(0x80092ECC, random.range(0, 25));
    }});

    list.push_back({ENTRIES(func_80043274), [](Random& random, Guest guest, recomp_context& ctx) {
        mix_globals(random, guest);
        ctx.r4 = address(commands);
    }, {{0x800928B4, 0xC}, {commands, 0x2000}}, {}, Scenario::Integer});

    list.push_back({ENTRIES(func_80043A30), [](Random& random, Guest guest, recomp_context& ctx) {
        mix_globals(random, guest);
        ctx.r4 = address(random.range(0, 0xFFF) * 4);
        ctx.r5 = address(random.chance(10) ? random.range(-1, 0) : random.range(1, 400));
    }, {{0x800928B4, 0xC}, {0x800D47B0, 0x3C0}, {0x800D5888, 4}, {0x800D5B58, 17760 * 2}}, [](Random& random, Guest guest) {
        const uint32_t voice = 0x800D47B0 + random.range(0, 9) * 0x60;
        if (random.chance(5)) guest.word(voice + 4, random.next());
        if (random.chance(5)) guest.half(voice + 0x24, random.range(0, 1));
    }});

    list.push_back({ENTRIES(func_8000C560), [](Random& random, Guest guest, recomp_context&) {
        race_globals(random, guest);
    }, {{0x8007E0A8, 0x500}, {0x8007DF40, 0x50}, {0x8009297C, 4}, {0x800927A4, 4}}, [](Random& random, Guest guest) {
        if (random.chance(40)) guest.word(0x8007FE14, 1);
        if (random.chance(30)) guest.word(0x8007EDC0, random.range(0, 1));
        if (random.chance(2)) guest.word(0x8007DF48, 0xFF);
        if (random.chance(2)) guest.word(0x8007D794, random.chance(30));
        if (random.chance(2)) guest.word(0x80080D90, random.range(0, 6));
    }});

    list.push_back({ENTRIES(func_8000FC18), [](Random& random, Guest guest, recomp_context&) {
        layout_globals(random, guest);
    }, {{0x8007E574, 0x48}, {0x800ABEB0, 0x1C}, {0x800AD2C8, 0x1C}, {0x800AE6E0, 0x1C}, {0x800AFAF8, 0x1C}},
    [](Random& random, Guest guest) {
        if (random.chance(3)) guest.word(0x8007E5B4, random.range(0, 1));
        if (random.chance(3)) guest.word(0x8007E580, random.range(1, 2));
        if (random.chance(3)) guest.word(0x800ABEB4, random.range(0, 1));
    }, Scenario::Nothing, false});

    list.push_back({ENTRIES(func_800218F0), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t index = random.range(0, 3), car = 0x800BA7F0 + index * 0x18A0;
        car_view_globals(random, guest);
        car_draw_globals(random, guest, car, index);
        ctx.r4 = address(car);
    }, {{0x8007ED40, 4}, {0x800BA7F0, 0x18A0 * 4}, {commands, 0x100}, {objects + 0x30000, 0x8000}},
    [](Random& random, Guest guest) {
        if (random.chance(2)) guest.word(0x8007ED6C, objects + random.pick({0x500, 0x1500}));
        if (random.chance(2)) guest.word(0x8007E8D0, random.range(0, 1));
        if (random.chance(2)) guest.word(objects + 0x374, random.range(0, 3));
    }});

    list.push_back({ENTRIES(func_8003BC50), [](Random& random, Guest guest, recomp_context&) {
        submit_globals(random, guest);
        // Nothing to mix: the frame submission is compared on its own.
        for (int voice = 0; voice < 10; ++voice) guest.word(0x800D47B0 + voice * 0x60 + 0x10, 0);
        for (int voice = 0; voice < 10; ++voice) guest.half(0x800D47B0 + voice * 0x60 + 0x54, 0);
        guest.word(0x800928B8, 0);
        guest.word(0x800928BC, 0);
        for (int pad = 0; pad < 5; ++pad) guest.word(0x800B7428 + pad * 0x7C, random.chance(40));
        guest.word(0x80000300, random.range(0, 2));
        guest.word(0x80092414, random.range(0, 3));
        for (int port = 0; port < 4; ++port) guest.word(0x800C77A8 + port * 4, random.pick({0, 1, 2, 2}));
        guest.word(0x8007EDC0, random.range(0, 1));
    }, {{0x800C7600, 0x120}, {0x80092410, 8}}, [](Random& random, Guest guest) {
        if (random.chance(40)) guest.word(0x8007EDC0, random.chance(85));
        if (random.chance(5)) guest.word(0x80092414, random.range(0, 3));
        if (random.chance(5)) guest.word(0x800C77A8 + random.range(0, 3) * 4, random.range(0, 2));
    }});

    list.push_back({ENTRIES(func_80046D40), [](Random& random, Guest guest, recomp_context&) {
        arena(guest);
        race_text_globals(random, guest);
    }, {{0x80099C60, 4}, {0x80092C78, 0x40}, {0x800DF3E0, 0x38}, {0x8007ED84, 4}, {0x8007FE74, 4}}, [](Random& random, Guest guest) {
        if (random.chance(3)) guest.word(0x80092CB0, random.range(0, 8));
        if (random.chance(3)) guest.word(0x800923E4, random.pick({1, 4, 3}));
    }});

    list.push_back({ENTRIES(func_8000E1F4), [](Random& random, Guest guest, recomp_context& ctx) {
        const uint32_t scene = random.pick({0x800ABE40u, 0x800ABE40u, 0x800AE670u, 0x800AD258u});
        scene_camera_globals(random, guest, scene);
        ctx.r4 = address(scene);
        ctx.r5 = random.chance(30);
    }, {{0x800ABE40, 0x3C48}, {0x8007DF48, 0x14}, {0x8007E0AC, 4}, {0x8007E58C, 0x10}, {0x800B0EA0, 0x10}}});

    // The port opens and closes a placement bracket around every HUD.
    list.push_back({ENTRIES(func_8002E13C), [](Random& random, Guest guest, recomp_context&) {
        guest.word(0x8007ED84, commands);
        guest.word(0x8007FE74, packets);
        race_hud_globals(random, guest);
    }, {{0x8007FE80, 8}, {0x80080324, 4}, {0x800801EC, 4}, {0x80080254, 4}, {0x80080640, 4}, {0x80080D5C, 0x34},
        {0x800AC104, 0x18}, {0x800AE934, 0x18}, {0x8007ED84, 4}, {0x8007FE74, 4}}, {}, Scenario::Nothing, false});

    // It starts the input worker, whose order the port changes.
    list.push_back({ENTRIES(func_800369E0), [](Random& random, Guest guest, recomp_context&) {
        race_load_globals(random, guest);
    }, {{0x80092360, 0xA0}, {0x8007DF40, 0x170}, {0x8007E530, 0x90}, {0x80080D90, 8}, {0x8007F748, 4}, {0x800AC128, 8},
        {0x800AD240, 4}, {0x800BB360, 0x40}}, [](Random& random, Guest guest) {
        if (random.chance(1)) guest.word(0x800923E4, random.range(0, 0x13));
    }, Scenario::Nothing, false});
    return list;
}
}

namespace wdc::rumble {
void refresh(bool running) {
    if (!compare_stock) calls.push_back({"wdc::rumble::refresh", 0, {uint32_t(running)}, 0});
}
}
// The original draws where the port's boundary now is.
extern "C" void wdc_render_race_draw(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "func_8000A30C"); }
// The parts of src/game_warp.cpp that recovered bodies ask for.
extern "C" void wdc_warp_race(uint8_t* rdram, recomp_context* ctx) {
    record(rdram, ctx, "wdc_warp_race");
    if (!compare_stock && seed % 4 == 0) MEM_W(0, address(0x8007DF44)) = 1;
}
extern "C" void wdc_warp_load(uint8_t* rdram, recomp_context* ctx) {
    record(rdram, ctx, "wdc_warp_load");
    if (!compare_stock && seed % 4 == 0) MEM_W(0, address(0x800923E4)) = 3;
}
extern "C" void wdc_apply_custom_grid(uint8_t* rdram) {
    record(rdram, nullptr, "wdc_apply_custom_grid");
    if (!compare_stock && seed % 5 == 0) MEM_W(0, address(0x80092368)) = 7;
}
bool wdc::warp::boot_pending() { return !compare_stock && Random{seed + calls.size()}.chance(seed % 3 == 0 ? 60 : 0); }
int32_t wdc::warp::race_laps(uint8_t* rdram, int32_t course_laps) { return wdc::laps::quick_race(rdram, course_laps); }
void wdc::warp::leave_menu(uint8_t* rdram) {
    record(rdram, nullptr, "wdc::warp::leave_menu");
    if (!compare_stock && seed % 4 == 0) MEM_B(0, address(0x80092EBC)) = 0;
}

extern "C" {
void recovered_call(uint8_t* rdram, recomp_context* ctx, const char* name) { record(rdram, ctx, name); }
void wdc_render_dispatcher_tick(uint8_t* rdram) { record(rdram, nullptr, "wdc_render_dispatcher_tick"); }
void wdc_wait_for_preview_reload() {
    if (!compare_stock) calls.push_back({"wdc_wait_for_preview_reload", 0, {}, 0});
}
void switch_error(const char*, uint32_t, uint32_t) { std::abort(); }
void do_break(uint32_t) { std::abort(); }
recomp_func_t* get_function(int32_t vram) {
    indirect_target = uint32_t(vram);
    return [](uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "indirect"); };
}

// The register interface each retired hook used, over today's policy queries.
// The queries have their own tests; these pin where and to what they applied.
// The accessors answered only these return addresses with a session cheat.
#define FROZEN_VIEW(name, view, ...) \
    void frozen_cheat_##name(uint8_t* rdram, recomp_context* ctx) { \
        for (uint32_t caller : {__VA_ARGS__}) \
            if (uint32_t(ctx->r31) == caller) ctx->r2 = wdc::cheats::view(rdram, ctx->r4, ctx->r2); \
    }
FROZEN_VIEW(car_available, car_available, 0x80058148, 0x8005A728, 0x8005AED4, 0x8006B9D4)
FROZEN_VIEW(car_seen, car_available, 0x80058030, 0x800580BC, 0x80059E60, 0x80059FB8, 0x8005A034, 0x8005A0C8, 0x8005A128)
FROZEN_VIEW(team_available, team_available, 0x800596CC, 0x80059728, 0x80066584)
FROZEN_VIEW(team_class, team_class, 0x80058464, 0x8005AE80, 0x8005E788)
FROZEN_VIEW(track_available, track_available, 0x80059374, 0x80059404, 0x8005EFBC, 0x8005EFFC, 0x8005F078, 0x8005F0D4, 0x8005F1DC, 0x8005F23C)
FROZEN_VIEW(event_available, event_available, 0x8005B298, 0x80066520)
void frozen_cheat_restart_count(uint8_t*, recomp_context* ctx) {
    for (uint32_t caller : {0x80045AD4, 0x80045AE8, 0x80046788})
        if (uint32_t(ctx->r31) == caller) ctx->r2 = wdc::cheats::restart_count(ctx->r2);
}
void frozen_cheat_restart_spend(uint8_t* rdram, recomp_context* ctx) {
    if (uint32_t(ctx->r31) == 0x80045AFC && wdc::cheats::enabled(wdc::cheats::Cheat::InfiniteRestarts)) ctx->r5 = MEM_W(0x1060, ctx->r4);
}
void frozen_cheat_ending(uint8_t*, recomp_context* ctx) {
    if (uint32_t(ctx->r31) == 0x800592D4) ctx->r2 = wdc::cheats::ending(ctx->r2);
}
void frozen_warp_race(uint8_t* rdram, recomp_context* ctx) { wdc_warp_race(rdram, ctx); }
void frozen_render_race_draw(uint8_t* rdram, recomp_context* ctx) { wdc_render_race_draw(rdram, ctx); }
int frozen_warp_boot_pending(void) { return wdc::warp::boot_pending(); }
void frozen_remove_overscan(uint8_t*, recomp_context* ctx) { ctx->r20 = ctx->r21 = 0; }
void frozen_car_distance(uint8_t*, recomp_context* ctx) { ctx->f8.fl *= wdc::visibility::distance_scale(); }
void frozen_car_detail(uint8_t*, recomp_context* ctx) { ctx->f6.fl = wdc::visibility::car_detail_size(ctx->f6.fl); }
uint64_t frozen_cheat_small(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::SmallCars) ? 1 : value; }
uint64_t frozen_cheat_visible(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::InvisibleCars) ? 0 : value; }
void frozen_warp_menu(uint8_t* rdram, recomp_context*) { wdc::warp::leave_menu(rdram); }
uint64_t frozen_cheat_evilrob(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::EvilRob) ? 0 : value; }
int frozen_camera_top_down(uint8_t* rdram, uint64_t camera, uint32_t* distance, uint32_t* height) { return wdc_camera_top_down(rdram, camera, distance, height); }
uint32_t frozen_camera_blend_weight(void) { return wdc_camera_blend_weight(); }
void frozen_track_visibility(uint8_t* rdram, recomp_context* ctx) {
    int ahead = int32_t(ctx->r7), behind = int32_t(ctx->r8);
    wdc::visibility::extend_sections(rdram, uint32_t(ctx->r17), ahead, behind);
    ctx->r7 = ahead;
    ctx->r8 = behind;
}
void frozen_audio_oneshot_pitch(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t offset = uint32_t(ctx->r17) - 0x800D47B0;
    if (offset > 9 * 0x60 || offset % 0x60 || (MEM_W(0x2C, ctx->r17) & 1) != 0) return;
    if (uint32_t(MEM_W(8, ctx->r17)) >= uint32_t(MEM_W(0x28, ctx->r17)) && wdc::audio::keeps_stopped(rdram, int(offset / 0x60))) ctx->r24 = 0;
}
void frozen_track_detail(uint8_t*, recomp_context* ctx) { ctx->r2 = address(wdc::visibility::track_detail(int32_t(ctx->r2))); }
void frozen_analog_throttle(uint8_t* rdram, recomp_context* ctx) {
    ctx->r7 = wdc::guest::word(wdc::driving::throttle(rdram, ctx->r8, std::bit_cast<float>(uint32_t(ctx->r7))));
}
void frozen_analog_brake(uint8_t* rdram, recomp_context* ctx) { wdc::driving::scale_brakes(rdram, ctx->r8, ctx->f2.fl, ctx->f0.fl); }
void frozen_rumble_tick(uint8_t* rdram, recomp_context* ctx) {
    if (ctx->r17 == 0) wdc::rumble::refresh(MEM_H(0, address(0x800DF464)) != 0 && MEM_H(0, address(0x800DF468)) != 0);
}
void frozen_warp_laps(uint8_t* rdram, recomp_context* ctx) { ctx->r2 = address(wdc::warp::race_laps(rdram, int32_t(ctx->r2))); }
void frozen_quick_race_profile(uint8_t*, recomp_context* ctx) { ctx->r2 = address(wdc::laps::profile_column(int32_t(ctx->r2))); }
uint64_t frozen_cheat_retro(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::RetroGraphics) ? 0 : value; }
uint64_t frozen_cheat_blur(uint64_t value) { return address(wdc::cheats::blur(uint32_t(value))); }
uint64_t frozen_cheat_race_select(uint64_t value) { return wdc::cheats::race_select(value); }
uint64_t frozen_cheat_mirror(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::MirrorChampionship) ? 1 : value; }
uint64_t frozen_cheat_pink(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::PinkCars) ? 1 : value; }
uint64_t frozen_cheat_black(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::BlackCars) ? 1 : value; }
uint64_t frozen_cheat_red_skids(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::RedSkidmarks) ? 1 : value; }
uint64_t frozen_cheat_clear_scene(uint64_t value) { return wdc::cheats::enabled(wdc::cheats::Cheat::ClearScene) ? 1 : value; }
void frozen_driving_input_flags(uint8_t* rdram, recomp_context* ctx) { wdc::driving::add_pedal_actions(rdram, ctx->r4); }
void frozen_framerate_start(uint8_t* rdram, recomp_context* ctx) { ctx->r5 = address(wdc::framerate::start_worker(rdram, uint32_t(ctx->r4), int32_t(ctx->r5))); }
void frozen_framerate_wheels(uint8_t*, recomp_context* ctx) { ctx->f28.fl *= wdc::framerate::animation_scale(); }
void frozen_framerate_action_lifetime(uint8_t*, recomp_context* ctx) { ctx->r8 = wdc::framerate::action_lifetime(3); }
void frozen_menu_car_visibility(uint8_t* rdram, recomp_context* ctx) { if (wdc::visibility::hide_menu_cars(rdram)) ctx->r15 = 0; }
void frozen_scenery_distance(uint8_t*, recomp_context* ctx) { ctx->f4.fl = wdc::visibility::scenery_cutoff(ctx->f4.fl); }
bool frozen_reserve_frame_arena(uint8_t* rdram, recomp_context* ctx) {
    uint32_t bytes = uint32_t(ctx->r4);
    const uint32_t base = wdc::visibility::reserve_command_arena(bytes);
    if (!base) return false;
    MEM_W(0x18, ctx->r29) = bytes;
    ctx->r2 = address(base);
    return true;
}
void frozen_align_hud_triangle(uint8_t* rdram, recomp_context* ctx) { wdc::camera::align_hud_triangle(rdram, ctx->r2); }
// The results drawer now doubles these positions itself; wdc_results_rom checks them.
void frozen_results_text_y(uint8_t*, recomp_context*) {}
uint64_t frozen_cheat_cinematic(uint8_t* rdram, recomp_context* ctx, uint64_t mode) {
    return address(wdc::cheats::camera_mode(rdram, gpr(MEM_W(0x130, ctx->r29)), int32_t(mode)));
}
void frozen_warp_load(uint8_t* rdram, recomp_context* ctx) { wdc_warp_load(rdram, ctx); }
void frozen_apply_custom_grid(uint8_t* rdram) { wdc_apply_custom_grid(rdram); }
void frozen_framerate_hud_age(uint8_t*, recomp_context* ctx) { ctx->r3 = wdc::framerate::stock_age(uint32_t(ctx->r3)); }
void frozen_hud_normal_layout(uint8_t* rdram, recomp_context* ctx) {
    if (!wdc::hud::native_layout(rdram)) return;
    MEM_W(0x1F0, ctx->r29) = 0;
    MEM_W(0, address(0x8007FE84)) = 0;
}
void frozen_hud_normal_shift(uint8_t* rdram, recomp_context* ctx) {
    if (wdc::hud::native_layout(rdram)) MEM_W(0, address(0x8007FE84)) = 0;
    ctx->r5 = wdc::hud::race_panel(rdram, ctx->r5);
}
void frozen_hud_begin(uint8_t* rdram, recomp_context*) { wdc::hud::race_begin(rdram); }
void frozen_hud_end(uint8_t* rdram, recomp_context*) { wdc::hud::race_end(rdram); }
void frozen_race_intro_begin(uint8_t* rdram, recomp_context*) { wdc::hud::race_intro_begin(rdram); }
void frozen_race_intro_end(uint8_t* rdram, recomp_context*) { wdc::hud::race_intro_end(rdram); }
void frozen_race_intro_normal_text(uint8_t* rdram, recomp_context* ctx) { if (wdc::hud::native_layout(rdram)) ctx->r11 = 0; }
void frozen_results_normal_text(uint8_t* rdram, recomp_context* ctx) {
    if (wdc::hud::native_layout(rdram)) ctx->r25 = 0;
}
void frozen_results_end(uint8_t*, recomp_context*) {}
void frozen_menu_fill_begin(uint8_t* rdram, recomp_context*) { wdc::hud::menu_fill_begin(rdram); }
void frozen_menu_fill_end(uint8_t* rdram, recomp_context*) { wdc::hud::menu_fill_end(rdram); }
void frozen_menu_ticker_begin(uint8_t* rdram, recomp_context* ctx) { wdc::hud::menu_ticker_begin(rdram, ctx->r4); }
void frozen_menu_ticker_scroll(uint8_t* rdram, recomp_context*) { wdc::hud::menu_ticker_scroll(rdram); }
void frozen_menu_ticker_end(uint8_t* rdram, recomp_context*) { wdc::hud::menu_ticker_end(rdram); }
void frozen_menu_buttons_begin(uint8_t* rdram, recomp_context*) { wdc::hud::menu_buttons_begin(rdram); }
void frozen_menu_buttons_end(uint8_t* rdram, recomp_context*) { wdc::hud::menu_buttons_end(rdram); }
}

// The options screen can change a cheat while a guest function runs. One body
// must act on a single reading: switching the cheat off at a call inside it
// gives the same calls and memory as leaving it on.
void check_single_reading(const Scenario& entry, wdc::cheats::Cheat cheat, std::string_view callee) {
    scenario = &entry;
    compare_stock = tight_arena = false;
    Policies policy;
    policy.cheats[std::size_t(cheat)] = true;
    switched_cheat = cheat;
    int switched = 0;
    for (seed = 1; seed <= entry.seeds; ++seed) {
        Random setup{seed};
        recomp_context ctx = context(setup);
        copy_windows(images[2], boot);
        Guest(images[2].data()).noise(setup, objects, objects_bytes);
        entry.prepare(setup, Guest{images[2].data()}, ctx);
        std::vector<Call> made[2];
        for (int i = 0; i < 2; ++i) {
            copy_windows(images[i], images[2]);
            recomp_context own = ctx;
            own.f_odd = &own.f0.u32h;
            switch_off_after = i == 0 ? "" : callee;
            made[i] = run(entry.native, images[i], own, policy);
        }
        switch_off_after = "";
        if (!wdc::cheats::enabled(cheat)) ++switched;
        if (made[0] != made[1] || images[0] != images[1]) fail("a run with the setting left alone", "a setting changed inside it");
    }
    if (switched == 0) fail("its purpose", "the setting never changed");
    std::cout << entry.name << ": setting changed inside " << switched << " runs\n";
}

// A split screen draws a car twice in a frame. The second view finds no new event,
// and must leave the source that the first has just requested. The next frame frees it.
void check_second_view(const Scenario& entry) {
    constexpr uint32_t car = 0x800BA7F0, scene = 0x800ABE40, sound = 0x800B20D0 + 3 * 12;
    scenario = &entry;
    seed = 0;
    for (const bool requested : {true, false}) {
        Random random{1};
        copy_windows(images[0], boot);
        Guest guest{images[0].data()};
        recomp_context ctx = context(random);
        ctx.f_odd = &ctx.f0.u32h;
        entry.prepare(random, guest, ctx);
        ctx.r4 = address(car);
        guest.word(0x8007E570, scene);
        guest.byte(0x8007E834, 1);
        for (uint32_t none : {0x188u, 0x290u, 0x2F4u, 0xF10u, 0xF14u}) guest.word(car + none, 0);
        guest.word(car + 0xDE4, 1);
        guest.half(car + 0xA0C, 1);
        guest.half(car + 0xA06, 3);
        guest.word(sound, requested ? car : 0);
        guest.half(sound + 4, 0x52);
        run(entry.native, images[0], ctx, Policies{});
        const int sounding = int16_t(guest.word(sound + 4) >> 16), source = int16_t(guest.word(car + 0xA04));
        const bool kept = sounding == 0x52 && source == 3, freed = sounding == -1 && source == -1;
        if (!(requested ? kept : freed)) fail("a split screen", "the source of an event");
    }
}

// The sections of one course as the ROM holds them, see
// tests/extract_track_sections.py, linked in a ring as the loader does.
struct Section {
    std::array<uint32_t, 9> words; // as packed, with file offsets for pointers
    uint32_t points;               // of its model
    int ahead() const { return int(words[7] >> 24); }
    int behind() const { return int(words[7] >> 16 & 0xFF); }
    void set_range(int ahead, int behind) { words[7] = uint32_t(ahead) << 24 | uint32_t(behind) << 16 | (words[7] & 0xFFFF); }
};
struct Course { std::vector<Section> sections; };
std::vector<Course> read_courses(const char* path) {
    std::ifstream file(path, std::ios::binary);
    const auto word = [&] {
        uint8_t bytes[4];
        file.read(reinterpret_cast<char*>(bytes), 4);
        assert(file);
        return uint32_t(bytes[0]) << 24 | uint32_t(bytes[1]) << 16 | uint32_t(bytes[2]) << 8 | bytes[3];
    };
    std::vector<Course> courses(word());
    for (Course& course : courses) {
        course.sections.resize(word());
        for (Section& section : course.sections) {
            for (uint32_t& value : section.words) value = word();
            section.points = word();
        }
    }
    return courses;
}

// Runs the section walk, and the draw of what it lists, from every section of
// every course: as in the ROM, then with one draw distance after another.
void check_courses(const Scenario& walk, const std::vector<Course>& courses) {
    constexpr uint32_t sections = objects + 0x10000, section_bytes = 0x30, table = objects + 0x1D000;
    constexpr uint32_t model = 0x24; // behind the section: address and point count
    constexpr uint32_t unread = objects + 0x1F000; // props, sounds and points: only their addresses matter
    constexpr uint32_t scene = objects + 0x300, path = objects + 0x900;
    constexpr int distances[] = {2, 5, 8, wdc::visibility::unlimited_draw_distance};
    const Course* course = nullptr;
    std::size_t first = 0;
    enum View { Any, Front, Secondary } view = Any;
    int cut_ahead = -1, cut_behind = -1; // links from the first section on that become null
    Scenario entry = walk;
    // Hashed at every call; compare() checks all of memory at the end.
    entry.watch = {{0x8007ED40, 4}, {0x8007E910, 0x20}, {commands, 0x100}, {wdc::visibility::track_section_list, 0x80}};
    entry.prepare = [&](Random& random, Guest guest, recomp_context&) {
        track_globals(random, guest);
        guest.word(0x8007DF70, 1);
        guest.word(objects + 0x4000 + 0x3C4, path);
        guest.word(objects + 0x834, table);
        if (view != Any) {
            guest.word(0x8007E574, 1); // not a four-way screen
            guest.word(scene + 0x7C, view == Secondary);
        }
        const std::size_t count = course->sections.size();
        const auto at = [&](std::size_t i) { return sections + uint32_t(i % count) * section_bytes; };
        for (int i = 0; i < 6; ++i) guest.half(path + i * 24 + 0x3E, uint32_t(first));
        for (std::size_t i = 0; i < count; ++i) {
            guest.word(table + uint32_t(i) * 4, at(i));
            for (uint32_t field = 0; field < 9; ++field) guest.word(at(i) + field * 4, course->sections[i].words[field]);
            guest.word(at(i), at(i + 1));
            guest.word(at(i) + 4, at(i + count - 1));
            guest.word(at(i) + 8, at(i) + model);
            guest.word(at(i) + 0x18, unread);
            guest.word(at(i) + 0x20, unread);
            guest.word(at(i) + model, unread);
            guest.word(at(i) + model + 4, course->sections[i].points);
        }
        empty_props(guest, unread, 0xFF);
        if (cut_ahead >= 0) guest.word(at(first + cut_ahead), 0);
        if (cut_behind >= 0) guest.word(at(first + count - cut_behind) + 4, 0);
    };
    scenario = &entry;
    tight_arena = false;
    const auto run = [&](const Policies& policy) {
        compare_stock = policy.distance == 1;
        compare(compare_stock ? "the original code" : "the frozen translation", compare_stock ? entry.stock : entry.frozen, policy);
        return int(Guest{images[1].data()}.word(0x8007E920));
    };
    seed = 0;
    int longest = 0;
    for (const Course& each : courses) {
        course = &each;
        const int count = int(each.sections.size());
        assert(count > 0 && count <= wdc::visibility::max_track_sections);
        for (first = 0; first < each.sections.size(); ++first) {
            ++seed;
            Policies policy;
            const int stock = run(policy);
            // The ROM's own list has 64 entries.
            assert(stock >= 1 && stock <= 64 && stock <= count);
            longest = std::max(longest, stock);
            policy.distance = distances[seed % std::size(distances)];
            const int listed = run(policy);
            assert(listed >= stock && listed <= count);
            if (policy.distance == wdc::visibility::unlimited_draw_distance) assert(listed == count);
        }
    }
    std::cout << courses.size() << " courses, " << seed << " sections: at most " << longest << " listed by the ROM\n";

    // A null link that ends a walk leaves an empty entry, at any distance.
    course = &courses.front();
    first = 0;
    const int ahead = course->sections[0].ahead(), behind = course->sections[0].behind();
    int empty = 0;
    for (int side = 0; side < 2; ++side) {
        cut_ahead = side == 0 ? ahead - 1 : -1;
        cut_behind = side == 1 ? behind - 1 : -1;
        for (int distance : {1, 2, 5, 8, wdc::visibility::unlimited_draw_distance})
            for (int i = 0; i < 20; ++i) {
                ++seed;
                Policies policy;
                policy.distance = distance;
                const int listed = run(policy);
                if (listed == 1 + ahead + behind) ++empty;
            }
    }
    assert(empty > 0);
    std::cout << "Null last links: " << empty << " lists with an empty entry\n";

    // Rings that no shipped course has, in a front and a secondary view. `most`
    // is what the front view lists. A secondary view takes an eighth of each
    // count, but at least 2, even where the course says 0.
    cut_ahead = cut_behind = -1;
    const auto altered = [&](const char* what, std::size_t count, int front, int back, int distance, int most) {
        Course ring;
        for (std::size_t i = 0; i < count; ++i) {
            ring.sections.push_back(courses.front().sections[i % courses.front().sections.size()]);
            ring.sections.back().set_range(front, back);
        }
        course = &ring;
        const auto fewer = [](int authored) { return std::max(authored >> 3, 2); };
        // A walk that already repeats a section is never extended.
        const int around = fewer(front) + fewer(back);
        const int secondary = 1 + around > int(count) ? 1 + around
            : distance == wdc::visibility::unlimited_draw_distance ? most : 1 + around * distance;
        for (View each : {Front, Secondary}) {
            view = each;
            const int expected = each == Front ? most : secondary;
            for (int i = 0; i < 6; ++i) {
                ++seed;
                Policies policy;
                policy.distance = distance;
                const int listed = run(policy);
                if (listed != expected) fail(what, std::to_string(listed) + " listed, not " + std::to_string(expected));
            }
        }
        view = Any;
    };
    constexpr int unlimited = wdc::visibility::unlimited_draw_distance, capacity = wdc::visibility::max_track_sections;
    for (int distance : {1, 8, unlimited}) altered("a repeated section", 4, 9, 12, distance, 22);
    for (int distance : {1, 8}) {
        altered("no section ahead", 40, 0, 3, distance, 1 + 3 * distance);
        altered("no section behind", 40, 3, 0, distance, 1 + 3 * distance);
    }
    altered("no sections around", 40, 0, 0, unlimited, 40);
        altered("the largest authored counts", 600, 255, 255, 1, 511);
    altered("a full list", capacity, 8, 8, unlimited, capacity);
    altered("a ring longer than the list", capacity + 76, 8, 8, unlimited, capacity);
    std::cout << "Altered rings: repeated sections, zero counts and full lists match\n";
}

int main(int argc, char** argv) {
    assert(argc >= 2);
    std::ifstream file(argv[1], std::ios::binary);
    const std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), {});
    assert(rom.size() == 0x1000000);
    // The boot image: ROM 0x1000 onward at 80000400, word-swapped like RDRAM.
    boot.assign(ram_bytes, 0);
    for (uint32_t i = 0; i < 0x100000 - 0x400; ++i) boot[(0x400 + i) ^ 3] = rom[0x1000 + i];
    for (auto& image : images) image = boot;

    auto list = scenarios();
    std::size_t registered = 0;
#define X(name) \
    ++registered; \
    if (std::ranges::none_of(list, [](const Scenario& entry) { return entry.native == name; })) { \
        std::cerr << #name " has no scenario\n"; \
        return 1; \
    }
#include "recovered_entries.inc"
#undef X
    assert(registered == list.size());

    if (argc > 3 && std::string_view(argv[2]) == "--courses") {
        const auto walk = std::ranges::find_if(list, [](const Scenario& entry) { return entry.native == func_8002343C; });
        check_courses(*walk, read_courses(argv[3]));
        return 0;
    }
    const std::string_view only = argc > 2 ? argv[2] : "";
    for (const Scenario& entry : list) {
        if (!only.empty() && only != entry.name) continue;
        scenario = &entry;
        std::size_t recorded = 0;
        for (seed = 1; seed <= entry.seeds; ++seed) {
            Random random{seed * 31337};
            compare_stock = false;
            tight_arena = random.chance(15);
            Policies policy = policies(random);
            // These count samples, pictures or worker rounds. The translation has no
            // native 60 fps corrections for that; wdc_framerate_rom checks the counting.
            for (std::string_view counting : {"func_8000C560", "func_8000E1F4", "func_8002E13C", "func_80046D40", "func_8004D450"})
                if (entry.name == counting) policy.native_60 = false;
            compare("the frozen translation", entry.frozen, policy);
            recorded += calls.size();
            compare_stock = tight_arena = true;
            if (entry.matches_stock) compare("the original code", entry.stock, Policies{});
        }
        assert(images[0] == images[1]);
        if (entry.native == func_80024944) check_single_reading(entry, wdc::cheats::Cheat::SuperBlur, "func_80001D4C");
        if (entry.native == func_8001FC64) check_second_view(entry);
        std::cout << entry.name << ": " << recorded << " calls\n";
    }
}
