#include "race_benchmark.h"

#if defined(WDC_PLAYER) && (defined(_WIN32) || (defined(__linux__) && !defined(__ANDROID__)))
#include "game_scenario.h"
#include "race_globals.h"
#include "savestate.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string_view>
#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#else
#include <filesystem>
#include <sstream>
#include <time.h>
#include <unistd.h>
#endif
#include "json/json.hpp"

namespace wdc::render::benchmark {
namespace {
using Json = nlohmann::json;
constexpr unsigned warmup_seconds = 10, sample_count = 900;
enum class Policy { Disabled, Full, Dirty };
struct ThreadTime {
    uint64_t creation, cpu, cycles;
    std::string name;
};
struct PhaseTotal {
    uint64_t calls = 0, ticks = 0, cpu = 0, cycles = 0, bytes = 0, tracked_calls = 0;
};
struct Window {
    int64_t warmup = 0, begin = 0;
    uint32_t first = 0, first_poll = 0, groups = 0, interpolated_groups = 0, extras = 0;
    PhaseTotal capture, restore, fence;
    std::map<uint32_t, ThreadTime> threads;
};
Window window;
std::atomic<uint32_t> explicit_frames{}, retrace_frames{};
struct WorkloadTiming { int64_t complete; double device_ms, fence_ms; };
// RT64's workload thread publishes a prefix. The dispatcher reads the
// published entries once at exit. Timed work performs no file I/O.
std::array<WorkloadTiming, 8192> workloads;
std::atomic<bool> collect_timing{};
std::atomic<std::size_t> workload_count{};
#ifndef _WIN32
std::array<int64_t, 8192> presents;
std::atomic<std::size_t> present_count{};
#endif

[[noreturn]] void fail(const char* reason) {
    std::fprintf(stderr, "[wdc:benchmark] %s\n", reason);
    std::fflush(nullptr);
    std::_Exit(5);
}

Policy policy() {
    static const Policy selected = [] {
        const auto* value = std::getenv("WDC_RACE_BENCHMARK");
        if (!value) return Policy::Disabled;
        if (std::string_view(value) == "full") return Policy::Full;
        if (std::string_view(value) == "dirty") {
#ifdef _WIN32
            return Policy::Dirty;
#else
            fail("dirty-page tracking requires Windows");
#endif
        }
        fail("expected WDC_RACE_BENCHMARK=full or dirty");
    }();
    return selected;
}

#ifdef _WIN32
int64_t timestamp() {
    LARGE_INTEGER value;
    QueryPerformanceCounter(&value);
    return value.QuadPart;
}

int64_t frequency() {
    LARGE_INTEGER value;
    QueryPerformanceFrequency(&value);
    return value.QuadPart;
}

uint64_t filetime(FILETIME value) {
    return (uint64_t(value.dwHighDateTime) << 32) | value.dwLowDateTime;
}

bool thread_time(HANDLE thread, ThreadTime& result) {
    FILETIME creation, exit, kernel, user;
    if (!GetThreadTimes(thread, &creation, &exit, &kernel, &user) ||
        !QueryThreadCycleTime(thread, &result.cycles)) return false;
    result.creation = filetime(creation);
    result.cpu = (filetime(kernel) + filetime(user)) * 100;
    return true;
}

std::map<uint32_t, ThreadTime> thread_times() {
    std::map<uint32_t, ThreadTime> result;
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) fail("could not enumerate threads");
    THREADENTRY32 entry{};
    entry.dwSize = sizeof(entry);
    if (Thread32First(snapshot, &entry)) do {
        if (entry.th32OwnerProcessID != GetCurrentProcessId()) continue;
        const HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ThreadID);
        if (!thread) continue;
        ThreadTime time{};
        if (thread_time(thread, time)) {
            PWSTR name = nullptr;
            if (SUCCEEDED(GetThreadDescription(thread, &name))) {
                const int size = WideCharToMultiByte(CP_UTF8, 0, name, -1, nullptr, 0, nullptr, nullptr);
                if (size > 1) {
                    time.name.resize(size);
                    WideCharToMultiByte(CP_UTF8, 0, name, -1, time.name.data(), size, nullptr, nullptr);
                    time.name.pop_back();
                }
                LocalFree(name);
            }
            result.emplace(entry.th32ThreadID, std::move(time));
        }
        CloseHandle(thread);
    } while (Thread32Next(snapshot, &entry));
    CloseHandle(snapshot);
    return result;
}

uint32_t process_id() { return GetCurrentProcessId(); }
uint32_t thread_id() { return GetCurrentThreadId(); }
bool current_thread_time(ThreadTime& time) { return thread_time(GetCurrentThread(), time); }
constexpr const char* clock_name = "qpc";
#else
constexpr int64_t frequency() { return 1'000'000'000; }
int64_t timestamp() {
    timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time)) fail("could not read the monotonic clock");
    return time.tv_sec * frequency() + time.tv_nsec;
}
uint32_t process_id() { return getpid(); }
uint32_t thread_id() { return gettid(); }
bool current_thread_time(ThreadTime& time) {
    timespec cpu;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &cpu)) return false;
    time.cpu = cpu.tv_sec * frequency() + cpu.tv_nsec;
    return true;
}
std::map<uint32_t, ThreadTime> thread_times() {
    std::map<uint32_t, ThreadTime> result;
    const auto ticks_hz = sysconf(_SC_CLK_TCK);
    if (ticks_hz <= 0) fail("could not read the process accounting frequency");
    for (const auto& entry : std::filesystem::directory_iterator("/proc/self/task")) {
        std::ifstream stat(entry.path() / "stat");
        std::string row;
        if (!std::getline(stat, row)) continue;
        // proc_pid_stat(5) encloses comm in parentheses. Use the final
        // parenthesis because a thread name can itself contain one.
        const auto open = row.find('('), close = row.rfind(')');
        if (open == std::string::npos || close <= open || close + 2 >= row.size()) continue;
        std::istringstream fields(row.substr(close + 2));
        std::string discarded;
        for (int field = 3; field < 14; ++field) fields >> discarded;
        uint64_t user, kernel, creation;
        fields >> user >> kernel;
        for (int field = 16; field < 22; ++field) fields >> discarded;
        if (!(fields >> creation)) continue;
        const auto id = static_cast<uint32_t>(std::stoul(entry.path().filename().string()));
        result.emplace(id, ThreadTime{creation, (user + kernel) * frequency() / ticks_hz, 0,
                                      row.substr(open + 1, close - open - 1)});
    }
    return result;
}
constexpr const char* clock_name = "monotonic";
#endif

Json describe(const PhaseTotal& total) {
    return {{"calls", total.calls}, {"wall_ms", 1000.0 * total.ticks / frequency()},
            {"cpu_ms", total.cpu / 1.0e6}, {"cpu_cycles", total.cycles},
            {"copied_bytes", total.bytes}, {"tracked_calls", total.tracked_calls}};
}

[[noreturn]] void finish(int64_t end, uint32_t sample) {
    collect_timing.store(false, std::memory_order_relaxed);
    const auto explicit_count = explicit_frames.load(std::memory_order_relaxed);
    const auto retrace_count = retrace_frames.load(std::memory_order_relaxed);
    Json threads = Json::array();
    for (const auto& [id, time] : thread_times()) {
        const auto first = window.threads.find(id);
        if (first == window.threads.end() || first->second.creation != time.creation) continue;
        threads.push_back({{"id", id}, {"name", time.name},
                           {"cpu_ms", (time.cpu - first->second.cpu) / 1.0e6},
                           {"cpu_cycles", time.cycles - first->second.cycles}});
    }
    Json gpu = Json::array();
    const auto count = workload_count.load(std::memory_order_acquire);
    if (count > workloads.size()) fail("RT64 workload timing buffer overflow");
    for (std::size_t i = 0; i < count; ++i) {
        const auto& timing = workloads[i];
        if (timing.complete >= end) break;
        gpu.push_back({timing.complete, timing.device_ms, timing.fence_ms});
    }
    Json report = {{"schema", 2}, {"pid", process_id()}, {"game_thread", thread_id()},
                   {"clock", clock_name}, {"clock_hz", frequency()}, {"begin", window.begin}, {"end", end},
                   {"warmup_seconds", double(window.begin - window.warmup) / frequency()},
                   {"first_sample", window.first}, {"end_sample", sample}, {"samples", sample_count},
                   {"first_poll", window.first_poll}, {"end_poll", scenario::input_polls()},
                   {"groups", window.groups}, {"interpolated_groups", window.interpolated_groups},
                   {"intermediate_draws", window.extras},
                   {"explicit_admissions", explicit_count}, {"retrace_admissions", retrace_count},
                   {"capture", describe(window.capture)}, {"restore", describe(window.restore)},
                   {"graphics_fence", describe(window.fence)}, {"threads", threads},
                   {"workloads", gpu}};
#ifndef _WIN32
    const auto swaps = present_count.load(std::memory_order_acquire);
    if (swaps > presents.size()) fail("RT64 present timing buffer overflow");
    report["api_presents"] = std::lower_bound(presents.begin(), presents.begin() + swaps, end) - presents.begin();
#endif
    std::ofstream out("race-benchmark.json");
    out << report.dump(2) << '\n';
    out.close();
    if (!out) fail("could not write race-benchmark.json");
    std::fflush(nullptr);
    std::_Exit(0);
}
}

bool enabled() { return policy() != Policy::Disabled; }
bool write_watch() { return policy() == Policy::Dirty; }

bool before_draw(const uint8_t* rdram) {
    if (!enabled()) return true;
    // The development slot expects the original queue layout at load.
    if (!state::restore_generation()) return false;
    if (!rdram || !race::eligible(rdram) || race::word(rdram, race::cars) != 8 ||
        race::word(rdram, race::scene) != 3) {
        if (window.warmup) fail("left the eight-car Arcade race");
        return true;
    }
    const auto now = timestamp();
    if (!window.warmup) window.warmup = now;
    const auto sample = race::word(rdram, race::sample);
    if (!window.begin && now - window.warmup >= warmup_seconds * frequency()) {
        window.threads = thread_times();
        explicit_frames.store(0, std::memory_order_relaxed);
        retrace_frames.store(0, std::memory_order_relaxed);
        window.first = sample;
        window.first_poll = scenario::input_polls();
        window.begin = timestamp();
        collect_timing.store(true, std::memory_order_release);
    }
    if (window.begin && sample - window.first >= sample_count) {
        if (sample - window.first != sample_count)
            fail("dispatcher crossed the end sample without a draw boundary");
        finish(now, sample);
    }
    if (window.begin) ++window.groups;
    return true;
}

void group(unsigned extras) {
    if (!window.begin) return;
    ++window.interpolated_groups;
    window.extras += extras;
}

void admission(bool explicit_update) {
    (explicit_update ? explicit_frames : retrace_frames).fetch_add(1, std::memory_order_relaxed);
}

void workload_timing(double device_ms, double fence_ms) {
    if (!collect_timing.load(std::memory_order_acquire)) return;
    const auto index = workload_count.load(std::memory_order_relaxed);
    if (index == workloads.size()) {
        workload_count.store(index + 1, std::memory_order_release);
    } else if (index < workloads.size()) {
        workloads[index] = {timestamp(), device_ms, fence_ms};
        workload_count.store(index + 1, std::memory_order_release);
    }
}

void successful_present() {
#ifndef _WIN32
    if (!collect_timing.load(std::memory_order_acquire)) return;
    const auto index = present_count.load(std::memory_order_relaxed);
    if (index < presents.size()) presents[index] = timestamp();
    if (index <= presents.size()) present_count.store(index + 1, std::memory_order_release);
#endif
}

Measure::Measure(Phase phase) : phase_(phase) {
    if (!window.begin) return;
    ThreadTime time{};
    if (!current_thread_time(time)) fail("could not read current thread time");
    cpu_ = time.cpu;
    cycles_ = time.cycles;
    start_ = timestamp();
}

Measure::~Measure() {
    if (!start_) return;
    const auto end = timestamp();
    ThreadTime time{};
    if (!current_thread_time(time)) fail("could not read current thread time");
    auto& total = phase_ == Phase::Capture ? window.capture :
                  phase_ == Phase::Restore ? window.restore : window.fence;
    ++total.calls;
    total.ticks += end - start_;
    total.cpu += time.cpu - cpu_;
    total.cycles += time.cycles - cycles_;
    total.bytes += copied_bytes;
    total.tracked_calls += page_size != 0;
}
}
#endif
