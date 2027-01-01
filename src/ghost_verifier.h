#pragma once
#include <atomic>
#include <cstdint>
#include <filesystem>

// wdc_verify_ghost: whether the times in a ghost or replay file are true. It runs the
// race from the recorded controls, without a picture and as fast as the computer can,
// in a data folder of its own that it deletes. Only the headless build has it.
// Exit codes: 0 the times are true, 1 they are not, 2 the file is refused, 3 it could not run.
namespace wdc {
struct LaunchOptions;
}
namespace wdc::verifier {
// Main thread, first of all: whether the program was started under that name.
bool wanted(int argc, const char* const* argv);
// Reads the file and sets the ROM and data folder. An exit code, or -1 to go on.
int begin(int argc, const char* const* argv, LaunchOptions& launch);
bool running();
void start();                               // main thread, once the saves are set up and before the game starts
// Game thread, in each frame of the dispatcher and after each sample of a race.
void frame(const uint8_t* rdram);
inline std::atomic<uint32_t> steps{0};
inline void race_step() { steps.fetch_add(1, std::memory_order_relaxed); }
}
