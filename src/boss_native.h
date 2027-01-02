#pragma once
#include <cstdint>

// BOSS, the game's graphics and audio microcode, as native code. It does what
// the translated microcode in src/aspMain.cpp does, byte for byte: the same
// RDP commands in the same ranges, the same writes to guest RAM and the same
// signals in the same order. src/game_scene_rsp.h has the game's side of the commands.
//
// The device around it is the one of src/boss_rsp.cpp: run() reads and writes
// its registers through rsp_read_cop0() and rsp_write_cop0(), at the points
// where the microcode does, so a BOSS capture replays on either.
namespace wdc::boss_native {
// The kernels that run() uses. All of them give the same bytes.
enum class Kernels { Scalar, Avx2, Neon };
Kernels best_kernels();
// For tests and benchmarks; not while a task runs. False if this processor or
// build does not have them.
bool use_kernels(Kernels kernels);
const char* name(Kernels kernels);

// Whether run() can take the task whose OSTask and data are in the RSP's data
// memory: BOSS's own constants, and a task that starts from its beginning.
bool supports_loaded_task();

// Runs the task that is set up in the RSP's data memory, as bossMain does.
// Graphics worker. `rdram` is word-swapped guest RAM, whose first 16 MiB must
// be mapped: addresses are masked to 24 bits, as the RSP's DMA does. Returns
// false when a command list holds something that no list of the game does; the
// task is then half done.
bool run(uint8_t* rdram);
}
