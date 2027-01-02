// Where the effects put the sparks of a hit: the recovered contact code with the
// ROM's own car boxes, against points worked out here.
#undef NDEBUG
#include "car_dynamics.h"
#include "game_car.h"
#include "game_vfx.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

extern "C" {
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*) {}
void sdk_sinf(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::sin(ctx->f12.fl); }
void sdk_cosf(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::cos(ctx->f12.fl); }
void sdk_sqrtf(uint8_t*, recomp_context* ctx) { ctx->f0.fl = std::sqrt(ctx->f12.fl); }
void rotation_from_angles(uint8_t*, recomp_context*) { std::abort(); }    // of parts of game_matrix.cpp that
void fault_note_failed_check(uint8_t*, recomp_context*) { std::abort(); } // nothing here calls
void wall_hit_response(uint8_t*, recomp_context*);
void car_contact_resolve_pair(uint8_t*, recomp_context*);
}

namespace {
using namespace wdc::dynamics;
constexpr gpr stack = address(0x80700000), contact = address(0x80500000);
std::vector<uint8_t> ram(0x800000), boot;
uint8_t* const rdram = ram.data();
constexpr float half_length = 2.22f, half_width = 0.996f;

gpr body(int number) { return ADD32(wdc::car::object(number), in_car_record); }
void put(int number, float x, float y, float turn, float vx, float vy) {
    const gpr car = body(number);
    const auto set = [&](int field, float value) { store_float(rdram, car, field, value); };
    for (int i = 0; i < object_bytes; i += 4) MEM_W(i, car) = 0;
    const float place[3] = {x, y, 1}, moves[3] = {vx, vy, 0};
    const float axes[3][3] = {{std::cos(turn), std::sin(turn), 0}, {-std::sin(turn), std::cos(turn), 0}, {0, 0, 1}};
    for (int i = 0; i < 3; ++i) {
        set(position + i * 4, place[i]);
        set(velocity + i * 4, moves[i]);
        set(rotation + 0x30 + i * 4, place[i]);
        for (int row = 0; row < 3; ++row) set(rotation + row * 0x10 + i * 4, axes[row][i]);
    }
    set(rotation + 0x3C, 1);
    set(yaw, turn);
    set(inverse_mass, 1.0f / 1200);
    set(inverse_yaw_inertia, 1.0f / 1800);
    for (int wheel = 0; wheel < wheels; ++wheel) set(contact_point + wheel * 12 + 8, 0.45f);
}
void call(recomp_func_t* function, gpr a, gpr b, gpr c = 0) {
    recomp_context ctx{};
    ctx.f_odd = &ctx.f0.u32h;
    ctx.r29 = stack;
    ctx.r4 = a;
    ctx.r5 = b;
    ctx.r6 = c;
    function(rdram, &ctx);
}
bool at(float x, float y, float z) {
    const auto& c = wdc::vfx::counts;
    std::printf("hit at %.4f %.4f %.4f, expected %.4f %.4f %.4f, %u sparks\n", c.hit_x, c.hit_y, c.hit_z, x, y, z, c.sparks);
    return std::fabs(c.hit_x - x) < 1e-3f && std::fabs(c.hit_y - y) < 1e-3f && std::fabs(c.hit_z - z) < 1e-3f;
}

// The front right corner scrapes along a wall on the right.
void wall() {
    wdc::vfx::game_events().race_loads();
    constexpr float turn = -0.05f;
    put(0, 100, 50, turn, 25, -3);
    for (int i = 0; i < contact_bytes; i += 4) MEM_W(i, contact) = 0;
    const float line[4] = {0, 1, 0, 49.0f};
    for (int i = 0; i < 4; ++i) store_float(rdram, contact, Wall::line + i * 4, line[i]);
    MEM_W(Wall::kind, contact) = 1; // the wall's own line
    call(wall_hit_response, contact, body(0), body(0));
    assert(wdc::vfx::counts.wall_hits == 1 && wdc::vfx::counts.sparks > 0);
    assert(at(100 + std::cos(turn) * half_length + std::sin(turn) * half_width, 50 + std::sin(turn) * half_length - std::cos(turn) * half_width, 1));
    assert(load_float(rdram, body(0), wall_impact) < -2.9f);

    // The wall's end hits the side: there, wherever the corners are.
    wdc::vfx::game_events().race_loads();
    put(0, 100, 50, 0, 20, 0);
    store_float(rdram, contact, Wall::end, 102);
    store_float(rdram, contact, Wall::end + 4, 49.5f);
    const float ahead[4] = {-1, 0, 0, -102};
    for (int i = 0; i < 4; ++i) store_float(rdram, contact, Wall::line + i * 4, ahead[i]);
    MEM_W(Wall::kind, contact) = 3; // past the end
    call(wall_hit_response, contact, body(0), body(0));
    assert(wdc::vfx::counts.wall_hits == 1 && wdc::vfx::counts.sparks > 0 && at(102, 49.5f, 1));
}

// Two cars side by side, one moving over.
void cars() {
    wdc::vfx::game_events().race_loads();
    put(0, 100, 50, 0, 40, 0);
    put(1, 100, 51.9f, 0, 40, -4);
    call(car_contact_resolve_pair, body(0), body(1));
    assert(wdc::vfx::counts.car_hits >= 1 && wdc::vfx::counts.sparks > 0);
    assert(at(100, 50.95f, 1));
    assert(load_float(rdram, body(1), velocity + 4) > -4);

    // Apart, nothing happens; muted, nothing is told.
    wdc::vfx::game_events().race_loads();
    put(1, 100, 53, 0, 40, -4);
    call(car_contact_resolve_pair, body(0), body(1));
    assert(wdc::vfx::counts.car_hits == 0);
    put(1, 100, 51.9f, 0, 40, -4);
    wdc::vfx::muted = true;
    call(car_contact_resolve_pair, body(0), body(1));
    assert(wdc::vfx::counts.car_hits == 0 && load_float(rdram, body(1), velocity + 4) > -4);
    wdc::vfx::muted = false;
}

// The same with and without anyone listening: effects do not touch the race.
void unchanged() {
    const auto crash = [](wdc::vfx::Events* listener) {
        wdc::vfx::events = listener;
        std::copy(boot.begin(), boot.end(), ram.begin());
        put(0, 100, 50, 0.1f, 40, 1);
        put(1, 101, 51.8f, -0.1f, 38, -4);
        call(car_contact_resolve_pair, body(0), body(1));
        return ram;
    };
    assert(crash(nullptr) == crash(&wdc::vfx::game_events()));
}
}

int main(int argc, char** argv) {
    assert(argc == 2);
    std::ifstream file(argv[1], std::ios::binary);
    const std::vector<char> rom(std::istreambuf_iterator<char>(file), {});
    assert(rom.size() > 0x101000);
    for (int i = 0; i < 0xFFC00; ++i) MEM_B(i, address(0x80000400)) = rom[size_t(0x1000 + i)];
    for (int i = 0; i <= 256; ++i) store_float(rdram, globals::quarter_wave, i * 4, std::sin(float(i) / 256 * 1.5707964f));
    boot = ram;
    wdc::vfx::events = &wdc::vfx::game_events();
    wall();
    cars();
    unchanged();
    std::puts("effects of contacts passed");
}
