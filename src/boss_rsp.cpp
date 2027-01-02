#include "boss_rsp.h"
#include "log.h"
#include "boss_capture.h"
#include "boss_dma.h"
#include "boss_native.h"
#include "guest_globals.h"
#include "guest_memory.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

extern RspExitReason bossMain(uint8_t*, uint32_t);
extern "C" [[noreturn]] void wdc_unimplemented(const char*);

namespace {
namespace capture = wdc::boss_capture;
std::atomic<uint32_t> status{1};
constexpr uint32_t sig0 = 0x80;
constexpr uint32_t set_sig0 = 0x400;

// The game thread queues tasks and publishes their sublists. The graphics
// worker can still read the old car's material lists until it finishes the
// main list. Track queued tasks as well as work already on the worker.
std::mutex task_mutex;
std::condition_variable task_changed;
unsigned pending_tasks = 0;
bool waiting_for_sublist = false;
uint32_t dp_start{}, dp_end{}, dp_current{}, dp_status{};
uint8_t* memory;
wdc::rsp::RdpSink rdp_sink;
void* rdp_context;
wdc::rsp::RdpDrain rdp_drain = nullptr;
// Commands still queued read guest RAM, so this comes before every signal to the game.
void finish_rdp() {
    if (rdp_drain) rdp_drain(rdp_context);
}

// WDC_BOSS_CAPTURE: the live task being recorded. Everything here belongs to
// the graphics worker: run() and the BOSS COP0/DMA callbacks run there. RT64's
// DP interrupt callback runs where the sink processes its ranges, and only
// counts held_dp, which finish_recording reads after the drain. DP-complete is
// held until the task's RDRAM view is saved, because once it is signalled the
// game starts writing the next frame's lists over data BOSS already read.
// Mid-task SP signals still go out: the CPU's ZSort stage must answer them for
// BOSS to finish. A scene whose CPU waited for DP-complete before answering
// would stall while recording; the Hawaii racing tasks recorded so far do not.
struct Recording {
    capture::Capture capture;
    capture::WriteJournal journal;
    std::string path;
    bool outside_rdram = false;
};
std::unique_ptr<Recording> recording;
bool holding_dp = false;
unsigned held_dp = 0;
// Offline replay: recorded status reads and a private status register.
capture::StatusPlayback* playback = nullptr;
std::atomic<uint32_t> replay_status{0};
wdc::rsp::StatusSink replay_status_sink = nullptr;
// The game's OS event sink. The player installs it on the main thread before
// the graphics worker starts; an offline tool installs none, so a replay cannot
// signal the game. The pointer is read on the graphics worker, so it is
// atomic: the install happens-before the worker runs, and the atomic keeps the
// read free of a data race if the install is ever moved later.
std::atomic<wdc::rsp::GameEventSink> game_event_sink{nullptr};

// Call the installed sink, if there is one. A missing sink is not an error:
// it is how an offline tool says "there is no game to signal".
void call_sink(unsigned event) {
    if (const auto sink = game_event_sink.load(); sink) sink(event);
}

void write_status(uint32_t value, bool from_rsp) {
    auto& reg = playback ? replay_status : status;
    uint32_t old = reg.load(), next;
    do {
        next = old;
        if (value & 1) next &= ~1u;
        if (value & 2) next |= 1u;
        if (value & 4) next &= ~2u;
        for (unsigned i = 0; i < 8; ++i) {
            if (value & (0x200u << (i * 2))) next &= ~(0x80u << i);
            if (value & (0x400u << (i * 2))) next |= 0x80u << i;
        }
    } while (!reg.compare_exchange_weak(old, next));
    if (from_rsp && (value & 0x10)) {
        // The ROM's SP handler clears SIG3 with 0x8008, then dispatches
        // OS_EVENT_SP if SIG1/2 are set, otherwise OS_EVENT_SP_BREAK.
        reg.fetch_and(~0x400u);
        if (!playback) {
            finish_rdp();
            call_sink((next & 0x300) ? 4 : 11);
        }
    }
}

// Waits a while for the game to raise SIG0 and returns the status, with or
// without it: the microcode loops. A frame at display rate often needs only a
// few microseconds more, which a sleeping thread would miss; a menu waits for
// most of a retrace, which should not keep a processor busy.
uint32_t wait_for_sig0() {
    using namespace std::chrono_literals;
    finish_rdp();
    // EndMainDL at 0x11AC sets the signed byte at DMEM 0x941 to -1 before
    // entering this loop. The graphics worker reads its own DMEM through the
    // word-swapped helper.
    if (RSP_MEM_B(0x941, 0) == -1) {
        std::lock_guard lock(task_mutex);
        if (const uint32_t value = status.load(); value & sig0) return value;
        if (!waiting_for_sublist) {
            waiting_for_sublist = true;
            task_changed.notify_all();
        }
    }
    const auto spin_end = std::chrono::steady_clock::now() + 50us;
    do {
        if (const uint32_t value = status.load(); value & sig0) return value;
        std::this_thread::yield();
    } while (std::chrono::steady_clock::now() < spin_end);
    std::unique_lock lock(task_mutex);
    task_changed.wait_for(lock, 1ms, [] { return (status.load() & sig0) != 0; });
    return status.load();
}

void write_cpu_status(uint32_t value) {
    std::lock_guard lock(task_mutex);
    if (value & set_sig0) waiting_for_sublist = false;
    write_status(value, false);
    if (value & set_sig0) task_changed.notify_all();
}

void begin_recording(const OSTask* task) {
    auto& start = recording->capture;
    static_assert(sizeof(OSTask) == sizeof(start.task));
    std::memcpy(start.task.data(), task, sizeof(start.task));
    start.sp_status = status.load();
    start.dp = {dp_start, dp_end, dp_current, dp_status};
    start.dmem.assign(dmem, dmem + capture::kDmemBytes);
}

// Copies the runtime-owned, word-swapped 8 MiB RDRAM (host index a ^ 3 for
// physical byte a) on the graphics worker, before the task's completion
// signals are released. Guest threads that are not waiting on this frame
// keep running; a write of theirs that BOSS had already read makes a capture
// that wdc_boss_bench rejects, never one that passes. The file is written
// after the signals, so only the save, not the game, waits on the disk.
void finish_recording(const uint8_t* rdram, unsigned final_event) {
    const auto rec = std::move(recording);
    auto& task = rec->capture;
    task.rdram.assign(rdram, rdram + capture::kRdramBytes);
    rec->journal.restore(task.rdram);
    holding_dp = false;
    for (; held_dp; --held_dp) call_sink(9);
    call_sink(final_event);
    if (rec->outside_rdram) {
        wdc::log(wdc::LogLevel::Warn, "[wdc] BOSS capture discarded: DMA write outside 8 MiB RDRAM\n");
        return;
    }
    std::string error;
    if (!capture::save(task, rec->path, error)) {
        wdc::log(wdc::LogLevel::Error, "[wdc] BOSS capture failed: %s\n", error.c_str());
        return;
    }
    wdc::log(wdc::LogLevel::Info, "[wdc] BOSS capture wrote %s: %zu status runs, %zu RDP ranges, %zu bytes journalled\n",
        rec->path.c_str(), task.status_reads.size(), task.output.size(), rec->journal.size());
}

// The backend of live tasks, from WDC_BOSS_BACKEND. Read once, on the graphics worker.
wdc::rsp::Backend chosen_backend() {
    static const wdc::rsp::Backend backend = [] {
        using wdc::rsp::Backend;
        const char* const wanted = std::getenv("WDC_BOSS_BACKEND");
        const std::string name = wanted ? wanted : "";
        if (!name.empty() && name != "native" && name != "rsp")
            wdc::log(wdc::LogLevel::Warn, "[wdc] WDC_BOSS_BACKEND is native or rsp, not \"%s\"\n", name.c_str());
        const Backend chosen = name == "rsp" ? Backend::Translated : Backend::Native;
        wdc::log(wdc::LogLevel::Info, "[wdc] BOSS backend: %s\n",
            chosen == Backend::Native ? wdc::boss_native::name(wdc::boss_native::best_kernels()) : "translated");
        return chosen;
    }();
    return backend;
}

// Runs the task that is set up in DMEM to its BREAK. A task that the native
// BOSS does not know goes to the translated one, and `backend` tells so.
bool run_microcode(uint8_t* rdram, uint32_t ucode, wdc::rsp::Backend& backend) {
    if (backend == wdc::rsp::Backend::Native) {
        if (wdc::boss_native::supports_loaded_task()) return wdc::boss_native::run(rdram);
        backend = wdc::rsp::Backend::Translated;
        static bool told = false;
        if (!told) wdc::log(wdc::LogLevel::Warn, "[wdc] a BOSS task with other data than the game's runs translated\n");
        told = true;
    }
    return bossMain(rdram, ucode) == RspExitReason::Broke;
}
}

// Asks the running task to yield, as osSpTaskYield does.
extern "C" void wdc_sp_yield(uint8_t*, recomp_context*) { write_cpu_status(set_sig0); }

// Writes a0 to the SP status register: a set or clear bit for each signal.
extern "C" void wdc_sp_set_status(uint8_t*, recomp_context* ctx) { write_cpu_status(ctx->r4); }

void wdc::rsp::set_game_event_sink(GameEventSink sink) { game_event_sink.store(sink); }

void wdc::rsp::task_submitted() {
    std::lock_guard lock(task_mutex);
    ++pending_tasks;
}

void wdc::rsp::wait_for_handoff() {
    std::unique_lock lock(task_mutex);
    task_changed.wait(lock, [] { return pending_tasks == 0 || (pending_tasks == 1 && waiting_for_sublist); });
}

// Holds the menu thread until BOSS no longer reads the sublist about to be rebuilt.
extern "C" void wdc_wait_for_preview_reload() {
    // USA car_preview_load runs on the menu thread before it builds and publishes the
    // new sublist at 8004EBDC. BOSS needs that publication to reach BREAK.
    // With one task parked at the handoff, the caller owns the next SIG0.
    wdc::rsp::wait_for_handoff();
}

// The native BOSS asks before it writes RDRAM: while a task is recorded it
// must call wdc_boss_before_write for each range, and may not write early.
bool wdc_boss_recording() { return recording != nullptr; }
void wdc_boss_before_write(const uint8_t* rdram, uint32_t address, uint32_t bytes) {
    if (recording && !recording->journal.before_write(rdram, address, bytes)) recording->outside_rdram = true;
}

// Generated BOSS writes RDRAM only here (src/boss_dma.h redirects every
// DO_DMA_WRITE), on the graphics worker during run() or an offline replay.
// The runtime helper performs the unchanged transfer: whole 8-byte words of
// word-swapped guest RAM, physical address masked to 24 bits. While
// recording, the same range is journalled first. A range outside the
// journal's 8 MiB still reaches guest memory, but the capture can no longer
// rebuild its input view, so the capture is dropped and the game carries on.
// Remove with the capture probe.
void wdc_boss_dma_write(uint8_t* rdram, uint32_t dmem_addr, uint32_t dram_addr, uint32_t wr_len) {
    if (recording) {
        const auto range = wdc_boss_dma_write_range(dram_addr, wr_len);
        wdc_boss_before_write(rdram, range.address, range.bytes);
    }
    dma_dmem_to_rdram(rdram, dmem_addr, dram_addr, wr_len);
}

uint32_t rsp_read_cop0(uint32_t reg, uint32_t pc) {
    switch (reg) {
    case 4: {
        if (playback) return playback->next(replay_status.load());
        uint32_t value = status.load();
        // BOSS's SIG0 wait loop at IMEM 0x1138. Its other reads of the status
        // look once and go on, so only this one may give up the processor.
        if (pc == 0x1138 && !(value & sig0)) value = wait_for_sig0();
        if (recording) capture::record_status(recording->capture.status_reads, value);
        return value;
    }
    case 5: case 6: case 7: return 0;
    case 8: return dp_start;
    case 9: return dp_end;
    case 10: return dp_current;
    case 11: return dp_status;
    default: wdc_unimplemented("BOSS COP0 read");
    }
}

void rsp_write_cop0(uint32_t reg, uint32_t value) {
    switch (reg) {
    case 4:
        write_status(value, true);
        if (playback && replay_status_sink) replay_status_sink(rdp_context, value);
        return;
    case 7: return;
    case 8: dp_start = dp_current = value & 0xFFFFF8; return;
    case 9: {
        dp_end = value & 0xFFFFF8;
        const bool xbus = dp_status & 1; // commands come from DMEM
        auto* source = xbus ? dmem : memory;
        const uint32_t limit = xbus ? 0x1000 : 0x800000;
        if (dp_current > dp_end || dp_end > limit) wdc_unimplemented("BOSS RDP range");
        if (dp_current != dp_end) {
            if (recording) {
                recording->capture.output.push_back(capture::copy_range(
                    xbus ? capture::Source::Dmem : capture::Source::Rdram, source, dp_current, dp_end));
            }
            rdp_sink(rdp_context, source, dp_current, dp_end);
        }
        dp_current = dp_end;
        return;
    }
    case 11:
        if (value & 1) dp_status &= ~1u;
        if (value & 2) dp_status |= 1u;
        return;
    default: wdc_unimplemented("BOSS COP0 write");
    }
}

void wdc::rsp::signal_dp_complete() {
    if (holding_dp) ++held_dp;
    else call_sink(9);
}

void wdc::rsp::run(uint8_t* rdram, const OSTask* task, RdpSink sink, void* context, RdpDrain drain) {
    constexpr uint32_t code = globals::boss_code.address & 0x1FFFFFFF, code_bytes = globals::boss_code_end.address - globals::boss_code.address;
    if ((task->t.ucode & 0x1FFFFFFF) != code || task->t.ucode_size != code_bytes)
        wdc_unimplemented("unidentified BOSS microcode");
    memory = rdram;
    rdp_sink = sink;
    rdp_context = context;
    rdp_drain = drain;
    std::string path;
    if (capture::take_request(path)) {
        recording = std::make_unique<Recording>();
        recording->path = std::move(path);
        holding_dp = true;
    }
    std::memcpy(dmem + 0xFC0, task, sizeof(*task));
    // Task data is borrowed for this synchronous graphics-worker execution;
    // the runtime owns RDRAM and serializes BOSS tasks. Preserve word swapping.
    // Remove this bridge when upstream offers an equivalent BOSS LLE backend.
    wdc_require_guest_range(uint32_t(task->t.ucode_data) | wdc::guest::ram, 0xF80, 8);
    dma_rdram_to_dmem(rdram, 0, task->t.ucode_data, 0xF80 - 1);
    status.fetch_and(~3u);
    if (recording) begin_recording(task);
    Backend backend = chosen_backend();
    if (!run_microcode(rdram, task->t.ucode, backend)) wdc_unimplemented("BOSS did not finish");
    finish_rdp();
    status.fetch_or(3);
    // BREAK interrupt follows the ROM's SIG1/2 classification too.
    const unsigned final_event = (status.load() & 0x300) ? 4 : 11;
    if (recording) finish_recording(rdram, final_event);
    else call_sink(final_event);
    {
        std::lock_guard lock(task_mutex);
        --pending_tasks;
        waiting_for_sublist = false;
    }
    task_changed.notify_all();
}

wdc::rsp::ReplayResult wdc::rsp::replay(const capture::Capture& recorded, uint8_t* rdram, RdpSink sink, void* context,
    Backend backend, StatusSink status_sink) {
    if (recorded.dmem.size() != capture::kDmemBytes) wdc_unimplemented("BOSS replay without DMEM");
    memory = rdram;
    rdp_sink = sink;
    rdp_context = context;
    rdp_drain = nullptr;
    std::memcpy(dmem, recorded.dmem.data(), capture::kDmemBytes);
    dp_start = recorded.dp[0]; dp_end = recorded.dp[1]; dp_current = recorded.dp[2]; dp_status = recorded.dp[3];
    replay_status = recorded.sp_status;
    capture::StatusPlayback reads(recorded.status_reads);
    playback = &reads;
    replay_status_sink = status_sink;
    OSTask task;
    std::memcpy(&task, recorded.task.data(), sizeof(task));
    const bool finished = run_microcode(rdram, task.t.ucode, backend);
    playback = nullptr;
    replay_status_sink = nullptr;
    return {finished, reads.exhausted(), reads.overruns(), backend == Backend::Native};
}
