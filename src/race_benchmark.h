#pragma once
#include <cstddef>
#include <cstdint>

namespace wdc::render::benchmark {
enum class Phase { Capture, Restore, GraphicsFence };

#if defined(WDC_PLAYER) && (defined(_WIN32) || (defined(__linux__) && !defined(__ANDROID__)))
bool enabled();
bool write_watch();
bool before_draw(const uint8_t* rdram);
void group(unsigned extras);
void admission(bool explicit_update);
void workload_timing(double device_ms, double fence_ms);
void successful_present();

class Measure {
public:
    explicit Measure(Phase phase);
    ~Measure();
    Measure(const Measure&) = delete;
    Measure& operator=(const Measure&) = delete;
    std::size_t copied_bytes = 0;
    std::size_t page_size = 0;

private:
    Phase phase_;
    int64_t start_ = 0;
    uint64_t cpu_ = 0, cycles_ = 0;
};
#else
inline bool enabled() { return false; }
inline bool write_watch() { return false; }
inline bool before_draw(const uint8_t*) { return true; }
inline void group(unsigned) {}
inline void admission(bool) {}
inline void workload_timing(double, double) {}
inline void successful_present() {}
struct Measure {
    explicit Measure(Phase) {}
    std::size_t copied_bytes = 0;
    std::size_t page_size = 0;
};
#endif
}
