#include "guest_call.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_texts.h"
#include "race_timebase.h"

extern "C" {
void __osInitialize_common_recomp(uint8_t*, recomp_context*);
void graphics_open_task_queue(uint8_t*, recomp_context*); // graphics task events: open their queue
void rdp_open_queue(uint8_t*, recomp_context*); // display processor events: open their queue
void display_blank(uint8_t*, recomp_context*); // blanks the screen
void system_start_events_and_threads(uint8_t*, recomp_context*); // events, their threads and the controllers: start
void frame_callback_set(uint8_t*, recomp_context*); // callback: run each frame
void game_dispatch_scenes(uint8_t*, recomp_context*); // the frame loop; never returns
void game_setup_shared_state(uint8_t*, recomp_context*); // game state: set up
void driver_path_fill_curve_weights(uint8_t*, recomp_context*); // spline weights: tabulate
void math_fill_sine_table(uint8_t*, recomp_context*); // sines: tabulate
void memory_fill(uint8_t*, recomp_context*); // address, byte value, bytes: fill
void sound_stop_all(uint8_t*, recomp_context*); // stop the sound voices
void frame_open_scene_signal_queue(uint8_t*, recomp_context*); // RSP break events: open their queue
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void input_attach_records(uint8_t*, recomp_context*); // initialize one input snapshot
void car_construct(uint8_t*, recomp_context*); // car: set up its matrices and wheels
void track_ready_empty(uint8_t*, recomp_context*); // does nothing
void boot_scene(uint8_t*, recomp_context*); // boot screens
void heap_setup(uint8_t*, recomp_context*); // lays out the memory above the heap
void audio_boot_setup(uint8_t*, recomp_context*); // sound: set up
void osContInit_recomp(uint8_t*, recomp_context*);
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*);
void osCreateThread_recomp(uint8_t*, recomp_context*);
void osRecvMesg_recomp(uint8_t*, recomp_context*);
void osSendMesg_recomp(uint8_t*, recomp_context*);
void osStartThread_recomp(uint8_t*, recomp_context*);
void osUnmapTLBAll_recomp(uint8_t*, recomp_context*);
void osViSetEvent_recomp(uint8_t*, recomp_context*);
void wdc_set_event(uint8_t*, recomp_context*); // osSetEventMesg: event, queue, message
}

// The threads that turn hardware events into messages for the game thread, and
// the start of the game thread itself. Each event thread records in the profiler
// that its unit went idle, then passes the event on. src/game_idle_thread.cpp
// starts the game thread. Fixed USA addresses.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;

// OSEvent numbers.
constexpr int sp_event = 4, si_event = 5, dp_event = 9, reset_event = 14;
// Profiler tracks.
constexpr int cartridge_track = 0, rsp_track = 3, rdp_track = 4;

constexpr gpr volumes[] = {globals::effects_volume, globals::music_volume};                     // s32
constexpr int sound_output_bytes = 0x4000;

struct Thread {
    uint32_t record; // OSThread
    int id;
    uint32_t entry, stack;
    int stack_bytes, priority;
};
constexpr Thread event_threads[] = {
    {globals::rsp_event_thread.address, 10, entry::rsp_event_thread_entry, globals::rsp_event_stack.address, 0x800, 60},
    {globals::rdp_event_thread.address, 11, entry::rdp_event_thread_entry, globals::rdp_event_stack.address, 0x800, 60},
    {globals::reset_event_thread.address, 12, entry::cartridge_event_thread_entry, globals::reset_event_stack.address, 0x800, 60},
    {globals::cartridge_thread.address, 14, entry::reset_button_thread_entry, globals::cartridge_stack.address, 0x800, 120},
    {globals::retrace_thread.address, 13, entry::retrace_thread_entry, globals::retrace_stack.address, 0x800, 127},
};
constexpr Thread boot_thread = {globals::boot_thread.address, 1, entry::boot_then_idle_thread, globals::boot_stack.address, 0x400, 10};

void start(const Frame& frame, const Thread& thread) {
    frame.call(osCreateThread_recomp, address(thread.record), thread.id, address(thread.entry), 0,
               address(thread.stack + thread.stack_bytes), thread.priority);
    frame.call(osStartThread_recomp, address(thread.record));
}
void report_idle(const Frame& frame, int track, uint32_t label) {
    frame.call(profiler_start_span, track, 0, 0, 0, address(label));
}
void wait(const Frame& frame, gpr queue) { frame.call(osRecvMesg_recomp, queue, 0, 1); }
}

// graphics_open_task_queue(): the queue for finished graphics tasks. Its event moves to
// the thread at rsp_event_thread_entry once that runs, which then fills the queue.
extern "C" void graphics_open_task_queue(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, globals::rsp_done, globals::rsp_done_message, 1);
    frame.call(wdc_set_event, sp_event, globals::rsp_done, globals::ignored_message);
}

// graphics_wait_task(): waits until the RSP has finished a graphics task.
extern "C" void graphics_wait_task(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    wait(frame, globals::rsp_done);
}

// rdp_open_queue(): the same queue for the display processor, later filled by
// the thread at rdp_event_thread_entry.
extern "C" void rdp_open_queue(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, globals::rdp_done, globals::rdp_done_message, 1);
    frame.call(wdc_set_event, dp_event, globals::rdp_done, globals::ignored_message);
}

// rdp_wait(): waits until the display processor has finished a picture.
extern "C" void rdp_wait(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    wait(frame, globals::rdp_done);
}

// retrace_thread_entry(), thread 13: each retrace wakes the game thread and the
// input worker. Neither message waits for room, so a busy thread misses some.
extern "C" void retrace_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateMesgQueue_recomp, globals::vi_events, globals::vi_event_messages, 16);
    frame.call(osViSetEvent_recomp, globals::vi_events, globals::ignored_message, 1);
    for (;;) {
        wait(frame, globals::vi_events);
        globals::retrace_count(rdram) = globals::retrace_count(rdram) + 1;
        frame.call(osSendMesg_recomp, globals::retraces, globals::ignored_message, 0);
        if (globals::sample_worker_running(rdram) != 0) frame.call(osSendMesg_recomp, globals::sample_worker_wakes, wdc::timebase::wake_retrace, 0);
        if (globals::cartridge_reads_started(rdram) == globals::cartridge_reads_finished(rdram)) report_idle(frame, cartridge_track, rom_text::idle.address);
    }
}

// rsp_event_thread_entry(), thread 10: passes on that a graphics task finished.
extern "C" void rsp_event_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateMesgQueue_recomp, globals::sp_events, globals::sp_event_messages, 16);
    frame.call(wdc_set_event, sp_event, globals::sp_events, globals::ignored_message);
    for (;;) {
        wait(frame, globals::sp_events);
        report_idle(frame, rsp_track, rom_text::idle_2.address);
        frame.call(osSendMesg_recomp, globals::rsp_done, globals::ignored_message, 1);
    }
}

// rdp_event_thread_entry(), thread 11: passes on that the display processor finished.
extern "C" void rdp_event_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateMesgQueue_recomp, globals::dp_events, globals::dp_event_messages, 16);
    frame.call(wdc_set_event, dp_event, globals::dp_events, globals::ignored_message);
    for (;;) {
        wait(frame, globals::dp_events);
        report_idle(frame, rdp_track, rom_text::idle_3.address);
        frame.call(osSendMesg_recomp, globals::rdp_done, globals::ignored_message, 1);
    }
}

// cartridge_event_thread_entry(), thread 12: counts and passes on finished cartridge reads.
// src/game_cartridge.cpp starts them, with this thread's queue in the request.
extern "C" void cartridge_event_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    frame.call(osCreateMesgQueue_recomp, globals::cartridge_pi_events, globals::cartridge_pi_event_messages, 32);
    for (;;) {
        wait(frame, globals::cartridge_pi_events);
        const int32_t finished = globals::cartridge_reads_finished(rdram) + 1;
        globals::cartridge_reads_finished(rdram) = finished;
        if (finished == globals::cartridge_reads_started(rdram)) report_idle(frame, cartridge_track, rom_text::idle_4.address);
        frame.call(osSendMesg_recomp, globals::cartridge_reads_done, globals::ignored_message, 1);
    }
}

// reset_button_thread_entry(), thread 14: the console's reset button. Silences the sound
// already mixed too, halts the game at its next swap and blanks the screen
// before the console resets.
extern "C" void reset_button_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, globals::reset_events, globals::reset_event_message, 1);
    frame.call(wdc_set_event, reset_event, globals::reset_events, globals::ignored_message);
    for (;;) {
        wait(frame, globals::reset_events);
        for (gpr volume : volumes) MEM_W(0, volume) = 0;
        frame.call(sound_stop_all);
        frame.call(memory_fill, globals::output_ring, 0, sound_output_bytes);
        globals::game_halted(rdram) = 1;
        frame.call(display_blank);
    }
}

// system_start_events_and_threads(): opens the event queues, starts the event threads and
// looks for controllers. Game thread, before anything draws or reads.
extern "C" void system_start_events_and_threads(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    const gpr found = frame.local(0x28);
    frame.call(osCreateMesgQueue_recomp, globals::cartridge_reads_done, globals::cartridge_reads_done_messages, 32);
    frame.call(graphics_open_task_queue);
    frame.call(rdp_open_queue);
    frame.call(osCreateMesgQueue_recomp, globals::retraces, globals::retrace_message, 1);
    frame.call(frame_open_scene_signal_queue);
    for (const Thread& thread : event_threads) start(frame, thread);
    frame.call(osCreateMesgQueue_recomp, found, frame.local(0x24), 1);
    frame.call(wdc_set_event, si_event, found, 1);
    frame.call(osContInit_recomp, found, frame.local(0x23), globals::controller_states); // OSContStatus[4]
    frame.call(osCreateMesgQueue_recomp, globals::controller_queue, globals::controller_queue_message, 1);
    frame.call(wdc_set_event, si_event, globals::controller_queue, 0);
}

// swap_call_once(function): called once, at the next swap, while no picture
// is being drawn. Replaces one that is still waiting.
extern "C" void swap_call_once(uint8_t* rdram, recomp_context* ctx) {
    globals::before_swap_callback(rdram) = ctx->r4;
}

// frame_callback_is_set(function): whether the frame loop calls it.
extern "C" void frame_callback_is_set(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = int32_t(ctx->r4) == globals::frame_callback(rdram);
}

// frame_callback_set(function): makes the frame loop (src/game_dispatcher.cpp)
// call it from the next frame on.
extern "C" void frame_callback_set(uint8_t* rdram, recomp_context* ctx) {
    globals::frame_callback(rdram) = ctx->r4;
}

// retrace_wait(): waits for a retrace, or takes one that already came.
extern "C" void retrace_wait(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    wait(frame, globals::retraces);
}

// game_setup_shared_state(): sets up what every scene shares: memory, the controller
// records, eight cars, tables and sound. No reader of the cleared words is known.
extern "C" void game_setup_shared_state(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t car_bytes = 0x18A0;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(heap_setup);
    globals::unknown_7DF90(rdram) = 0;
    for (int i = 0; i < 41; ++i) MEM_W(i * 4, globals::unknown_ABCE0) = 0;
    frame.call(input_attach_records, globals::current_snapshot);
    frame.call(track_ready_empty);
    for (int i = 0; i < 8; ++i) frame.call(car_construct, address(globals::cars.address + i * car_bytes));
    frame.call(math_fill_sine_table);
    frame.call(driver_path_fill_curve_weights);
    frame.call(audio_boot_setup);
}

// decimal_text_to_number(text): its leading decimal digits as a number, 0 without
// any. No sign. Nothing calls it.
extern "C" void decimal_text_to_number(uint8_t* rdram, recomp_context* ctx) {
    gpr next = ctx->r4;
    uint32_t number = 0;
    for (int digit; (digit = MEM_BU(0, next)) >= '0' && digit <= '9'; next = ADD32(next, 1)) number = number * 10 + digit - '0';
    ctx->r2 = address(number);
}

// game_thread_entry(), thread 3: the game thread.
extern "C" void game_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    constexpr uint32_t menu_loader = entry::menu_open;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(system_start_events_and_threads);
    frame.call(game_setup_shared_state);
    frame.call(boot_scene);
    frame.call(frame_callback_set, address(menu_loader));
    frame.call(game_dispatch_scenes);
}

// USA wdc_boot(), wdc_boot: called by the ROM entry stub. Starts the boot thread,
// boot_then_idle_thread, and gives the processor to it.
extern "C" void wdc_boot(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(__osInitialize_common_recomp);
    frame.call(osUnmapTLBAll_recomp);
    start(frame, boot_thread);
}
