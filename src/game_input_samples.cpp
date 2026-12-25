#include "game_pak_notes.h"
#include "race_timebase.h"

#include <initializer_list>

extern "C" {
void func_80001334(uint8_t*, recomp_context*); // controllers: start reading, if not started
void func_80001384(uint8_t*, recomp_context*); // controllers: read
void func_80002E7C(uint8_t*, recomp_context*); // record: button codes
void func_80002F58(uint8_t*, recomp_context*); // record: actions from its pad
void func_8000322C(uint8_t*, recomp_context*); // record: float stick values from the raw ones
void func_80003280(uint8_t*, recomp_context*); // record, source: take over the pad's state
void func_800032D8(uint8_t*, recomp_context*); // record: removes hidden actions
void func_800036CC(uint8_t*, recomp_context*); // record, port: attach its pad
void func_8002AC60(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void func_8002C0B8(uint8_t*, recomp_context*); // snapshot: stamps it with the time
void func_8002C27C(uint8_t*, recomp_context*); // snapshot: reads the pads into it
void func_8002C2D4(uint8_t*, recomp_context*); // records: remove hidden actions
void func_8002C320(uint8_t*, recomp_context*); // records: float stick values
void func_8002C36C(uint8_t*, recomp_context*); // records: button codes
void func_8002C3B8(uint8_t*, recomp_context*); // records: read the pads now
void func_8002C3F4(uint8_t*, recomp_context*); // records, snapshot: take a sample
void func_8003C8A8(uint8_t*, recomp_context*); // text: keeps it for a crash report
void func_8004D450(uint8_t*, recomp_context*); // rumble: one step
void func_8004D854(uint8_t*, recomp_context*); // controllers' states: looks for newly plugged Rumble Paks
void func_8004D968(uint8_t*, recomp_context*); // controllers' states: notes which ports hold a pak
void func_8006F63C(uint8_t*, recomp_context*); // format, ...: debug print
void func_800719A8(uint8_t*, recomp_context*); // u64, u64: quotient
void func_80071AA8(uint8_t*, recomp_context*); // u64, u64: product
void func_800720B0(uint8_t*, recomp_context*); // OSPfs, file, OSPfsState: osPfsFileState
void func_800734D0(uint8_t*, recomp_context*); // OSPfs: osPfsRepairId
void func_80073F80(uint8_t*, recomp_context*); // thread: osDestroyThread
void func_80074090(uint8_t*, recomp_context*); // thread: osStopThread
void osContGetQuery_recomp(uint8_t*, recomp_context*);
void osContStartQuery_recomp(uint8_t*, recomp_context*);
void osRecvMesg_recomp(uint8_t*, recomp_context*);
void osSendMesg_recomp(uint8_t*, recomp_context*);
void __ull_to_f_recomp(uint8_t*, recomp_context*);
void wdc_get_count(uint8_t*, recomp_context*); // osGetCount
void wdc_motor_init(uint8_t*, recomp_context*); // SI queue, OSPfs, port
void wdc_pfs_allocate_file(uint8_t*, recomp_context*);
void wdc_pfs_find_file(uint8_t*, recomp_context*);
void wdc_pfs_free_blocks(uint8_t*, recomp_context*);
void wdc_pfs_init(uint8_t*, recomp_context*);
void wdc_pfs_num_files(uint8_t*, recomp_context*);
void wdc_pfs_read_write_file(uint8_t*, recomp_context*);
}

// Controller samples. The input worker (created in src/game_worker.cpp) reads
// the pads at a steady rate into a ring of eight snapshots, whatever the frame
// rate is; the race and the menus take them out one by one and step once for
// each. The worker owns the serial bus between samples, so it also serves the
// Controller Pak page and the rumble motors.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
using wdc::guest::load_float;
using wdc::guest::store_float;
using wdc::pak_notes::Request;

// A snapshot: four controller records (src/game_pads.cpp) and its time.
namespace timebase = wdc::timebase;
using timebase::record_bytes;
using timebase::snapshot_count;
constexpr int records = timebase::snapshot_records, record_snapshot = 0x78;
constexpr int seconds = timebase::snapshot_seconds;
constexpr int time_high = timebase::snapshot_time, time_low = time_high + 4;
constexpr gpr game_records = address(timebase::current_snapshot);
constexpr gpr samples_waiting = address(timebase::samples_waiting), oldest_sample = address(timebase::oldest_sample);
constexpr gpr running = address(timebase::worker_running), skipped_ticks = address(timebase::poll_divider);
constexpr gpr sample_callback = address(timebase::sample_callback);

constexpr gpr sample_counts = address(timebase::sample_step), clock_counts = address(timebase::sample_clock);
constexpr gpr stamped_counts = address(timebase::last_stamp), last_count = address(timebase::last_count);
constexpr gpr nanoseconds = address(0x8009AC50);   // float32: 1e9, in a second

// One message in a queue is a lock that nobody holds.
constexpr gpr ring_lock = address(timebase::ring_lock), serial_lock = address(timebase::serial_lock);
constexpr gpr ticks = address(timebase::worker_wakes), worker = address(timebase::worker_thread);
constexpr gpr ignored_message = address(0x800AAAC8);

constexpr gpr serial_queue = address(0x800AAAB0), controller_states = address(0x800AAAD0); // OSContStatus[4]
constexpr uint32_t pak_handles = 0x800AAC98, pak_handle_bytes = 0x68;                      // OSPfs[4]
constexpr gpr pak_requests = address(0x800DF940), pak_request = address(0x8007FE60);       // queue, its last message
enum Command : uint32_t {
    Identify, FindNote, FreePages, CountNotes, NoteState, Allocate, Transfer, TransferToo, Rumble, RepairId
};

constexpr gpr waiting_label = address(0x8009AC60), reading_early_label = address(0x8009AC70),
    waiting_again_label = address(0x8009AC80), reading_label = address(0x8009AC90), extra_label = address(0x8009ACC4),
    status_label = address(0x8009AD20);
constexpr gpr pak_ready_text = address(0x8009ACDC), unknown_request_text = address(0x8009AD00);
// "ERROR! Unlocking an unlocked Lock!", once for each place that unlocks.
constexpr gpr worker_ring_error = address(0x8009ACA0), worker_serial_error = address(0x8009AD34),
    take_error = address(0x8009AD58), stop_ring_error = address(0x8009AD7C), stop_serial_error = address(0x8009ADA0);

gpr snapshot(int32_t index) { return address(timebase::snapshots + uint32_t(index) * timebase::snapshot_bytes); }

void lock(const Frame& frame, gpr which) { frame.call(osRecvMesg_recomp, which, ignored_message, 1); }
void unlock(const Frame& frame, gpr which, gpr error) {
    if (int32_t(frame.call(osSendMesg_recomp, which, 0, 0)) == -1) frame.call(func_8003C8A8, error);
}
void profile(const Frame& frame, int blue, gpr label) { frame.call(func_8002AC60, 1, 0, 0, blue, label); }

void each_record(const Frame& frame, gpr first, recomp_func_t* function) {
    for (int i = 0; i < records; ++i) frame.call(function, ADD32(first, i * record_bytes));
}

uint64_t load_counts(uint8_t* rdram, gpr at) { return uint64_t(uint32_t(MEM_W(0, at))) << 32 | uint32_t(MEM_W(4, at)); }
void store_counts(uint8_t* rdram, gpr at, uint64_t value) {
    MEM_W(0, at) = uint32_t(value >> 32);
    MEM_W(4, at) = uint32_t(value);
}

// Carries out one request of src/game_pak_requests.cpp, and answers it. The
// ROM reads the request's address anew for each of its fields.
void serve_pak_request(uint8_t* rdram, const Frame& frame) {
    const auto request = [&] { return gpr(MEM_W(0, pak_request)); };
    const auto get = [&](int field) { return int32_t(MEM_W(field, request())); };
    const auto at = [&](int field) { return ADD32(request(), field); };
    const auto handle = [&] { return address(pak_handles + uint32_t(get(Request::port)) * pak_handle_bytes); };
    const auto company = [&] { return int32_t(MEM_HU(Request::company, request())); };
    const auto answer = [&](recomp_func_t* function, auto... arguments) {
        const int32_t status = frame.call(function, arguments...);
        MEM_W(Request::status, request()) = status;
    };
    switch (uint32_t(get(Request::command))) {
    case Identify:
        answer(wdc_pfs_init, serial_queue, handle(), get(Request::port));
        frame.call(func_8006F63C, pak_ready_text, get(Request::port) + 1);
        break;
    case NoteState:
        answer(func_800720B0, handle(), get(Request::file), get(Request::note_state));
        break;
    case FindNote:
        answer(wdc_pfs_find_file, handle(), company(), get(Request::game_code), get(Request::name),
               get(Request::extension), at(Request::file));
        break;
    case FreePages:
        answer(wdc_pfs_free_blocks, handle(), at(Request::value));
        break;
    case CountNotes:
        answer(wdc_pfs_num_files, handle(), at(Request::value), at(Request::second));
        break;
    case Allocate:
        answer(wdc_pfs_allocate_file, handle(), company(), get(Request::game_code), get(Request::name),
               get(Request::extension), get(Request::length), at(Request::file));
        break;
    case Transfer:
    case TransferToo:
        answer(wdc_pfs_read_write_file, handle(), get(Request::file), int32_t(MEM_BU(Request::value + 3, request())),
               get(Request::second), get(Request::length), get(Request::buffer));
        break;
    case RepairId:
        answer(func_800734D0, handle());
        break;
    case Rumble:
        answer(wdc_motor_init, serial_queue, handle(), get(Request::port));
        break;
    default:
        frame.call(func_8006F63C, unknown_request_text);
        break;
    }
    frame.call(osSendMesg_recomp, get(Request::answer), 0, 0);
}
}

// USA func_8002C0B8(snapshot): stamps it with the clock and with the seconds
// since the last stamp. The clock runs in equal steps of `sample_counts` when
// that is set. Otherwise it follows the CPU's counter, and a snapshot without
// a time starts it.
extern "C" void func_8002C0B8(uint8_t* rdram, recomp_context* ctx) {
    const gpr sample = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    const uint64_t step = load_counts(rdram, sample_counts);
    if (step != 0) {
        store_counts(rdram, clock_counts, load_counts(rdram, clock_counts) + step);
        MEM_W(0, last_count) = int32_t(frame.call(wdc_get_count));
    } else if (load_counts(rdram, ADD32(sample, time_high)) != 0) {
        const uint32_t now = frame.call(wdc_get_count);
        const uint32_t passed = now - uint32_t(MEM_W(0, last_count));
        store_counts(rdram, clock_counts, load_counts(rdram, clock_counts) + passed);
        MEM_W(0, last_count) = now;
    } else {
        const uint32_t now = frame.call(wdc_get_count);
        store_counts(rdram, clock_counts, now);
        MEM_W(0, last_count) = now;
    }
    // A count is 64/3 nanoseconds.
    const uint64_t passed = load_counts(rdram, clock_counts) - load_counts(rdram, stamped_counts);
    const int32_t high = frame.call(func_80071AA8, int32_t(passed >> 32), int32_t(passed), 0, 64);
    const int32_t whole_high = frame.call(func_800719A8, high, int32_t(ctx->r3), 0, 3);
    const float elapsed = frame.call_float(__ull_to_f_recomp, whole_high, int32_t(ctx->r3));
    store_float(rdram, sample, seconds, elapsed / load_float(rdram, nanoseconds));
    store_counts(rdram, ADD32(sample, time_high), load_counts(rdram, clock_counts));
    store_counts(rdram, stamped_counts, load_counts(rdram, clock_counts));
}

// USA func_8002C250(records): stamps the time, then reads the pads now. For
// screens that run without the worker.
extern "C" void func_8002C250(uint8_t* rdram, recomp_context* ctx) {
    const gpr sample = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(func_8002C0B8, sample);
    frame.call(func_8002C3B8, sample);
}

// USA func_8002C27C(snapshot): reads the pads and fills its four records.
extern "C" void func_8002C27C(uint8_t* rdram, recomp_context* ctx) {
    const gpr sample = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(func_80001384);
    each_record(frame, sample, func_80002F58);
}

// USA func_8002C2D4(records): removes the hidden actions of all four, see
// src/game_pads.cpp.
extern "C" void func_8002C2D4(uint8_t* rdram, recomp_context* ctx) {
    const gpr first = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    each_record(frame, first, func_800032D8);
}

// USA func_8002C320(records): the float stick values of all four.
extern "C" void func_8002C320(uint8_t* rdram, recomp_context* ctx) {
    const gpr first = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    each_record(frame, first, func_8000322C);
}

// USA func_8002C36C(records): follows the button codes on all four.
extern "C" void func_8002C36C(uint8_t* rdram, recomp_context* ctx) {
    const gpr first = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    each_record(frame, first, func_80002E7C);
}

// USA func_8002C3B8(records): reads the pads now and readies the records.
extern "C" void func_8002C3B8(uint8_t* rdram, recomp_context* ctx) {
    const gpr first = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    for (recomp_func_t* step : {func_8002C27C, func_8002C320, func_8002C36C, func_8002C2D4}) frame.call(step, first);
}

// USA func_8002C3F4(records, snapshot): takes over a sample and its time. It
// leaves hidden actions in place; the caller removes them.
extern "C" void func_8002C3F4(uint8_t* rdram, recomp_context* ctx) {
    const gpr to = ctx->r4, from = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    for (int i = 0; i < records; ++i)
        frame.call(func_80003280, ADD32(to, i * record_bytes), ADD32(from, i * record_bytes));
    frame.call(func_8002C320, to);
    frame.call(func_8002C36C, to);
    for (int field : {seconds, time_high, time_low}) MEM_W(field, to) = MEM_W(field, from);
}

// USA func_8002C494(snapshot): attaches each record to its pad and to the
// snapshot.
extern "C" void func_8002C494(uint8_t* rdram, recomp_context* ctx) {
    const gpr sample = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    for (int port = 0; port < records; ++port) {
        const gpr record = ADD32(sample, port * record_bytes);
        frame.call(func_800036CC, record, port);
        MEM_W(record_snapshot, record) = int32_t(sample);
    }
}

// USA func_8002C500(): the input worker's thread, which never returns. Every
// retrace, or every `skipped_ticks` + 1 of them, it adds a sample unless eight are
// waiting, serves the Controller Pak page, looks for paks that were plugged in
// and steps the rumble motors. A sample that finds no room is not stamped, so its
// step of game time is lost. The swap (src/game_swap.cpp) sends `wake_read_early` before
// it waits for its retrace: the pads are then being read when that comes.
extern "C" void func_8002C500(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x78);
    const gpr tick = frame.local(0x74);
    const auto room = [&] { return int32_t(MEM_W(0, samples_waiting)) < snapshot_count; };
    for (;;) {
        profile(frame, 0, waiting_label);
        for (int32_t skip = MEM_W(0, skipped_ticks);;) {
            frame.call(osRecvMesg_recomp, ticks, tick, 1);
            if (MEM_W(0, tick) != timebase::wake_retrace) {
                if (!room()) continue;
                profile(frame, 0xC0, reading_early_label);
                frame.call(func_80001334);
                profile(frame, 0, waiting_again_label);
            } else if (skip-- == 0) {
                break;
            }
        }

        profile(frame, 0xC0, reading_label);
        lock(frame, serial_lock);
        lock(frame, ring_lock);
        if (room()) {
            const gpr sample = snapshot((MEM_W(0, oldest_sample) + MEM_W(0, samples_waiting)) % snapshot_count);
            frame.call(func_8002C0B8, sample);
            frame.call(func_8002C27C, sample);
            if (MEM_W(0, sample_callback) != 0) frame.call(LOOKUP_FUNC(MEM_W(0, sample_callback)), sample);
            MEM_W(0, samples_waiting) = MEM_W(0, samples_waiting) + 1;
        }
        unlock(frame, ring_lock, worker_ring_error);

        profile(frame, 0x80, extra_label);
        while (int32_t(frame.call(osRecvMesg_recomp, pak_requests, pak_request, 0)) != -1) serve_pak_request(rdram, frame);

        profile(frame, 0x60, status_label);
        frame.call(func_8004D968, controller_states);
        frame.call(osContStartQuery_recomp, serial_queue);
        frame.call(osRecvMesg_recomp, serial_queue, 0, 1);
        frame.call(osContGetQuery_recomp, controller_states);
        frame.call(func_8004D854, controller_states);
        frame.call(func_8004D450);
        unlock(frame, serial_lock, worker_serial_error);
    }
}

// USA func_8002CA3C(): moves the oldest waiting sample to the game's records.
// Returns 0 when none is waiting.
extern "C" void func_8002CA3C(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (MEM_W(0, samples_waiting) == 0) {
        ctx->r2 = 0;
        return;
    }
    lock(frame, ring_lock);
    frame.call(func_8002C3F4, game_records, snapshot(MEM_W(0, oldest_sample)));
    MEM_W(0, oldest_sample) = (MEM_W(0, oldest_sample) + 1) % snapshot_count;
    MEM_W(0, samples_waiting) = MEM_W(0, samples_waiting) - 1;
    unlock(frame, ring_lock, take_error);
    ctx->r2 = 1;
}

// USA func_8002CD34(): ends the input worker. It is between two samples while
// this thread holds both locks. The tick is only good for running it up to one.
extern "C" void func_8002CD34(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    MEM_W(0, running) = 0;
    lock(frame, serial_lock);
    frame.call(osSendMesg_recomp, ticks, timebase::wake_retrace, 0);
    lock(frame, ring_lock);
    frame.call(func_80074090, worker);
    frame.call(func_80073F80, worker);
    unlock(frame, ring_lock, stop_ring_error);
    unlock(frame, serial_lock, stop_serial_error);
}
