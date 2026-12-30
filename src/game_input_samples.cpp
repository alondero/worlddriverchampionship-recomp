#include "game_pak_notes.h"
#include "race_timebase.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "guest_texts.h"

#include <initializer_list>

extern "C" {
void pads_start_read(uint8_t*, recomp_context*); // controllers: start reading, if not started
void pads_read(uint8_t*, recomp_context*); // controllers: read
void button_codes_match(uint8_t*, recomp_context*); // record: button codes
void input_map_controller_actions(uint8_t*, recomp_context*); // record: actions from its pad
void input_convert_stick(uint8_t*, recomp_context*); // record: float stick values from the raw ones
void input_copy_sample_record(uint8_t*, recomp_context*); // record, source: take over the pad's state
void input_apply_hidden_actions(uint8_t*, recomp_context*); // record: removes hidden actions
void input_bind_record_to_pad(uint8_t*, recomp_context*); // record, port: attach its pad
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void input_stamp_snapshot(uint8_t*, recomp_context*); // snapshot: stamps it with the time
void input_fill_snapshot(uint8_t*, recomp_context*); // snapshot: reads the pads into it
void input_remove_hidden_actions(uint8_t*, recomp_context*); // records: remove hidden actions
void input_update_stick_values(uint8_t*, recomp_context*); // records: float stick values
void input_follow_button_codes(uint8_t*, recomp_context*); // records: button codes
void input_read_pads_now(uint8_t*, recomp_context*); // records: read the pads now
void input_copy_snapshot(uint8_t*, recomp_context*); // records, snapshot: take a sample
void fault_note_failed_check(uint8_t*, recomp_context*); // text: keeps it for a crash report
void rumble_detect_paks_and_pulse(uint8_t*, recomp_context*); // rumble: one step
void rumble_inspect_inserted_pak(uint8_t*, recomp_context*); // controllers' states: looks for newly plugged Rumble Paks
void rumble_note_pads_with_pak(uint8_t*, recomp_context*); // controllers' states: notes which ports hold a pak
void sdk_rmonPrintf_empty(uint8_t*, recomp_context*); // format, ...: debug print
void sdk_ull_div(uint8_t*, recomp_context*); // u64, u64: quotient
void sdk_ll_mul(uint8_t*, recomp_context*); // u64, u64: product
void sdk_osPfsFileState(uint8_t*, recomp_context*); // OSPfs, file, OSPfsState: osPfsFileState
void sdk_osPfsRepairId(uint8_t*, recomp_context*); // OSPfs: osPfsRepairId
void sdk_osDestroyThread(uint8_t*, recomp_context*); // thread: osDestroyThread
void sdk_osStopThread(uint8_t*, recomp_context*); // thread: osStopThread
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
using layout::PadRecord;
using layout::U64;

// A snapshot: four controller records (src/game_pads.cpp) and its time.
namespace timebase = wdc::timebase;
using timebase::snapshot_count;
constexpr int records = timebase::snapshot_records;
constexpr int seconds = timebase::snapshot_seconds;
constexpr int stamp = timebase::snapshot_time;                   // U64
constexpr int value_low_byte = Request::value + 3;               // u8, of the s32

constexpr uint32_t pak_handle_bytes = 0x68;                      // OSPfs[4]
enum Command : uint32_t {
    Identify, FindNote, FreePages, CountNotes, NoteState, Allocate, Transfer, TransferToo, Rumble, RepairId
};

gpr snapshot(int32_t index) { return address(globals::sample_snapshots.address + uint32_t(index) * timebase::snapshot_bytes); }

void lock(const Frame& frame, gpr which) { frame.call(osRecvMesg_recomp, which, globals::ignored_message, 1); }
void unlock(const Frame& frame, gpr which, gpr error) {
    if (int32_t(frame.call(osSendMesg_recomp, which, 0, 0)) == -1) frame.call(fault_note_failed_check, error);
}
void profile(const Frame& frame, int blue, gpr label) { frame.call(profiler_start_span, 1, 0, 0, blue, label); }

void each_record(const Frame& frame, gpr first, recomp_func_t* function) {
    for (int i = 0; i < records; ++i) frame.call(function, ADD32(first, i * PadRecord::bytes));
}

uint64_t load_counts(uint8_t* rdram, gpr at) { return uint64_t(uint32_t(MEM_W(U64::high, at))) << 32 | uint32_t(MEM_W(U64::low, at)); }
void store_counts(uint8_t* rdram, gpr at, uint64_t value) {
    MEM_W(U64::high, at) = uint32_t(value >> 32);
    MEM_W(U64::low, at) = uint32_t(value);
}

// Carries out one request of src/game_pak_requests.cpp, and answers it. The
// ROM reads the request's address anew for each of its fields.
void serve_pak_request(uint8_t* rdram, const Frame& frame) {
    const auto request = [&] { return gpr(globals::sample_pak_request(rdram)); };
    const auto get = [&](int field) { return int32_t(MEM_W(field, request())); };
    const auto at = [&](int field) { return ADD32(request(), field); };
    const auto handle = [&] { return address(globals::pak_handles.address + uint32_t(get(Request::port)) * pak_handle_bytes); };
    const auto company = [&] { return int32_t(MEM_HU(Request::company, request())); };
    const auto answer = [&](recomp_func_t* function, auto... arguments) {
        const int32_t status = frame.call(function, arguments...);
        MEM_W(Request::status, request()) = status;
    };
    switch (uint32_t(get(Request::command))) {
    case Identify:
        answer(wdc_pfs_init, globals::controller_queue, handle(), get(Request::port));
        frame.call(sdk_rmonPrintf_empty, rom_text::init_pak_done_for_controller_number, get(Request::port) + 1);
        break;
    case NoteState:
        answer(sdk_osPfsFileState, handle(), get(Request::file), get(Request::note_state));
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
        answer(wdc_pfs_read_write_file, handle(), get(Request::file), int32_t(MEM_BU(value_low_byte, request())),
               get(Request::second), get(Request::length), get(Request::buffer));
        break;
    case RepairId:
        answer(sdk_osPfsRepairId, handle());
        break;
    case Rumble:
        answer(wdc_motor_init, globals::controller_queue, handle(), get(Request::port));
        break;
    default:
        frame.call(sdk_rmonPrintf_empty, rom_text::error_tickloop_int_tick_cxx);
        break;
    }
    frame.call(osSendMesg_recomp, get(Request::answer), 0, 0);
}
}

// input_stamp_snapshot(snapshot): stamps it with the clock and with the seconds
// since the last stamp. The clock runs in equal steps of sample_step when
// that is set. Otherwise it follows the CPU's counter, and a snapshot without
// a time starts it.
extern "C" void input_stamp_snapshot(uint8_t* rdram, recomp_context* ctx) {
    const gpr sample = ctx->r4;
    const Frame frame(rdram, ctx, 0x48);
    const uint64_t step = load_counts(rdram, globals::sample_step);
    if (step != 0) {
        store_counts(rdram, globals::sample_clock, load_counts(rdram, globals::sample_clock) + step);
        globals::sample_last_count(rdram) = int32_t(frame.call(wdc_get_count));
    } else if (load_counts(rdram, ADD32(sample, stamp)) != 0) {
        const uint32_t now = frame.call(wdc_get_count);
        const uint32_t passed = now - uint32_t(globals::sample_last_count(rdram));
        store_counts(rdram, globals::sample_clock, load_counts(rdram, globals::sample_clock) + passed);
        globals::sample_last_count(rdram) = now;
    } else {
        const uint32_t now = frame.call(wdc_get_count);
        store_counts(rdram, globals::sample_clock, now);
        globals::sample_last_count(rdram) = now;
    }
    // A count is 64/3 nanoseconds.
    const uint64_t passed = load_counts(rdram, globals::sample_clock) - load_counts(rdram, globals::sample_last_stamp);
    const int32_t high = frame.call(sdk_ll_mul, int32_t(passed >> 32), int32_t(passed), 0, 64);
    const int32_t whole_high = frame.call(sdk_ull_div, high, int32_t(ctx->r3), 0, 3);
    const float elapsed = frame.call_float(__ull_to_f_recomp, whole_high, int32_t(ctx->r3));
    store_float(rdram, sample, seconds, elapsed / globals::nanoseconds_per_second(rdram));
    store_counts(rdram, ADD32(sample, stamp), load_counts(rdram, globals::sample_clock));
    store_counts(rdram, globals::sample_last_stamp, load_counts(rdram, globals::sample_clock));
}

// input_read_pads_without_worker(records): stamps the time, then reads the pads now. For
// screens that run without the worker.
extern "C" void input_read_pads_without_worker(uint8_t* rdram, recomp_context* ctx) {
    const gpr sample = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(input_stamp_snapshot, sample);
    frame.call(input_read_pads_now, sample);
}

// input_fill_snapshot(snapshot): reads the pads and fills its four records.
extern "C" void input_fill_snapshot(uint8_t* rdram, recomp_context* ctx) {
    const gpr sample = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    frame.call(pads_read);
    each_record(frame, sample, input_map_controller_actions);
}

// input_remove_hidden_actions(records): removes the hidden actions of all four, see
// src/game_pads.cpp.
extern "C" void input_remove_hidden_actions(uint8_t* rdram, recomp_context* ctx) {
    const gpr first = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    each_record(frame, first, input_apply_hidden_actions);
}

// input_update_stick_values(records): the float stick values of all four.
extern "C" void input_update_stick_values(uint8_t* rdram, recomp_context* ctx) {
    const gpr first = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    each_record(frame, first, input_convert_stick);
}

// input_follow_button_codes(records): follows the button codes on all four.
extern "C" void input_follow_button_codes(uint8_t* rdram, recomp_context* ctx) {
    const gpr first = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    each_record(frame, first, button_codes_match);
}

// input_read_pads_now(records): reads the pads now and readies the records.
extern "C" void input_read_pads_now(uint8_t* rdram, recomp_context* ctx) {
    const gpr first = ctx->r4;
    const Frame frame(rdram, ctx, 0x18);
    for (recomp_func_t* step : {input_fill_snapshot, input_update_stick_values, input_follow_button_codes, input_remove_hidden_actions}) frame.call(step, first);
}

// input_copy_snapshot(records, snapshot): takes over a sample and its time. It
// leaves hidden actions in place; the caller removes them.
extern "C" void input_copy_snapshot(uint8_t* rdram, recomp_context* ctx) {
    const gpr to = ctx->r4, from = ctx->r5;
    const Frame frame(rdram, ctx, 0x30);
    for (int i = 0; i < records; ++i)
        frame.call(input_copy_sample_record, ADD32(to, i * PadRecord::bytes), ADD32(from, i * PadRecord::bytes));
    frame.call(input_update_stick_values, to);
    frame.call(input_follow_button_codes, to);
    for (int field : {seconds, stamp + U64::high, stamp + U64::low}) MEM_W(field, to) = MEM_W(field, from);
}

// input_attach_records(snapshot): attaches each record to its pad and to the
// snapshot.
extern "C" void input_attach_records(uint8_t* rdram, recomp_context* ctx) {
    const gpr sample = ctx->r4;
    const Frame frame(rdram, ctx, 0x28);
    for (int port = 0; port < records; ++port) {
        const gpr record = ADD32(sample, port * PadRecord::bytes);
        frame.call(input_bind_record_to_pad, record, port);
        MEM_W(PadRecord::snapshot, record) = int32_t(sample);
    }
}

// input_worker_thread_entry(): the input worker's thread, which never returns. Every
// retrace, or every sample_poll_divider + 1 of them, it adds a sample unless eight are
// waiting, serves the Controller Pak page, looks for paks that were plugged in
// and steps the rumble motors. A sample that finds no room is not stamped, so its
// step of game time is lost. The swap (src/game_swap.cpp) sends `wake_read_early` before
// it waits for its retrace: the pads are then being read when that comes.
extern "C" void input_worker_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x78);
    const gpr tick = frame.local(0x74);
    const auto room = [&] { return int32_t(globals::samples_waiting(rdram)) < snapshot_count; };
    for (;;) {
        profile(frame, 0, rom_text::wait_next_tick);
        for (int32_t skip = globals::sample_poll_divider(rdram);;) {
            frame.call(osRecvMesg_recomp, globals::sample_worker_wakes, tick, 1);
            if (AT_W(tick) != timebase::wake_retrace) {
                if (!room()) continue;
                profile(frame, 0xC0, rom_text::read_controller);
                frame.call(pads_start_read);
                profile(frame, 0, rom_text::wait_next_tick_2);
            } else if (skip-- == 0) {
                break;
            }
        }

        profile(frame, 0xC0, rom_text::read_controller_2);
        lock(frame, globals::serial_bus_lock);
        lock(frame, globals::sample_ring_lock);
        if (room()) {
            const gpr sample = snapshot((globals::oldest_sample(rdram) + globals::samples_waiting(rdram)) % snapshot_count);
            frame.call(input_stamp_snapshot, sample);
            frame.call(input_fill_snapshot, sample);
            if (globals::sample_callback(rdram) != 0) frame.call(LOOKUP_FUNC(globals::sample_callback(rdram)), sample);
            globals::samples_waiting(rdram) = globals::samples_waiting(rdram) + 1;
        }
        unlock(frame, globals::sample_ring_lock, rom_text::error_unlocking_an_unlocked_lock);

        profile(frame, 0x80, rom_text::extra_controller_stuff);
        while (int32_t(frame.call(osRecvMesg_recomp, globals::pak_requests, globals::sample_pak_request, 0)) != -1) serve_pak_request(rdram, frame);

        profile(frame, 0x60, rom_text::controller_status);
        frame.call(rumble_note_pads_with_pak, globals::controller_states);
        frame.call(osContStartQuery_recomp, globals::controller_queue);
        frame.call(osRecvMesg_recomp, globals::controller_queue, 0, 1);
        frame.call(osContGetQuery_recomp, globals::controller_states);
        frame.call(rumble_inspect_inserted_pak, globals::controller_states);
        frame.call(rumble_detect_paks_and_pulse);
        unlock(frame, globals::serial_bus_lock, rom_text::error_unlocking_an_unlocked_lock_2);
    }
}

// input_take_oldest_sample(): moves the oldest waiting sample to the game's records.
// Returns 0 when none is waiting.
extern "C" void input_take_oldest_sample(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    if (globals::samples_waiting(rdram) == 0) {
        ctx->r2 = 0;
        return;
    }
    lock(frame, globals::sample_ring_lock);
    frame.call(input_copy_snapshot, globals::current_snapshot, snapshot(globals::oldest_sample(rdram)));
    globals::oldest_sample(rdram) = (globals::oldest_sample(rdram) + 1) % snapshot_count;
    globals::samples_waiting(rdram) = globals::samples_waiting(rdram) - 1;
    unlock(frame, globals::sample_ring_lock, rom_text::error_unlocking_an_unlocked_lock_3);
    ctx->r2 = 1;
}

// input_worker_end(): ends the input worker. It is between two samples while
// this thread holds both locks. The tick is only good for running it up to one.
extern "C" void input_worker_end(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    globals::sample_worker_running(rdram) = 0;
    lock(frame, globals::serial_bus_lock);
    frame.call(osSendMesg_recomp, globals::sample_worker_wakes, timebase::wake_retrace, 0);
    lock(frame, globals::sample_ring_lock);
    frame.call(sdk_osStopThread, globals::sample_worker_thread);
    frame.call(sdk_osDestroyThread, globals::sample_worker_thread);
    unlock(frame, globals::sample_ring_lock, rom_text::error_unlocking_an_unlocked_lock_4);
    unlock(frame, globals::serial_bus_lock, rom_text::error_unlocking_an_unlocked_lock_5);
}
