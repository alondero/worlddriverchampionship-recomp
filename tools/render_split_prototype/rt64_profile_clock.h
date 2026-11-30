#pragma once
#include <chrono>
#include <cstdint>
#include <cstdlib>

enum class RT64Operation { DecodeTriangles, TextureHash, TextureCache, Count };
extern "C" uint64_t prototype_rt64_thread_cycles();
extern "C" void prototype_rt64_phase(const char*, double, uint64_t, unsigned);
extern "C" void prototype_rt64_operation(RT64Operation, double, uint64_t);
extern "C" void prototype_rt64_texture_hit();

struct PrototypeRT64Stamp {
    std::chrono::steady_clock::time_point wall = std::chrono::steady_clock::now();
    uint64_t cycles = prototype_rt64_thread_cycles();
    double since(const PrototypeRT64Stamp& start) const {
        return std::chrono::duration<double, std::milli>(wall - start.wall).count();
    }
};

// Per-operation clocks inside a framebuffer pair have one output row.
struct PrototypeRT64Accum {
    const char* name;
    double milliseconds = 0;
    uint64_t cycles = 0;
    unsigned calls = 0;
    ~PrototypeRT64Accum() { prototype_rt64_phase(name, milliseconds, cycles, calls); }
};
struct PrototypeRT64AccumScope {
    PrototypeRT64Accum& total;
    PrototypeRT64Stamp start{};
    ~PrototypeRT64AccumScope() {
        const PrototypeRT64Stamp end;
        total.milliseconds += end.since(start);
        total.cycles += end.cycles - start.cycles;
        ++total.calls;
    }
};
struct PrototypeRT64Stages {
    PrototypeRT64Stamp start{};
    void checkpoint(const char* name) {
        const PrototypeRT64Stamp end;
        prototype_rt64_phase(name, end.since(start), end.cycles - start.cycles, 1);
        start = end;
    }
    ~PrototypeRT64Stages() { checkpoint("stage_queue_and_finish"); }
};
struct PrototypeRT64Timer {
    const char* name;
    PrototypeRT64Stamp start{};
    ~PrototypeRT64Timer() {
        const PrototypeRT64Stamp end;
        prototype_rt64_phase(name, end.since(start), end.cycles - start.cycles, 1);
    }
};
struct PrototypeRT64Operation {
    RT64Operation phase;
    PrototypeRT64Stamp start{};
    ~PrototypeRT64Operation() {
        const PrototypeRT64Stamp end;
        prototype_rt64_operation(phase, end.since(start), end.cycles - start.cycles);
    }
};
