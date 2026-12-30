#include "guest_call.h"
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

// OSMesgQueue addresses. What the event threads listen to:
constexpr gpr vi_events = address(0x800AAA40), sp_events = address(0x800AA930), dp_events = address(0x800AA9B8);
constexpr gpr pi_events = address(0x800AA580), reset_events = address(0x800AAA10);
// and what the game thread waits for:
constexpr gpr retraces = address(wdc::timebase::retraces), tasks_done = address(0x800AA918), rdp_done = address(0x800AA988);
constexpr gpr reads_done = address(0x800A90E8);
constexpr gpr input_worker = address(wdc::timebase::worker_wakes);
constexpr gpr controller_queue = address(0x800AAAB0);
constexpr gpr any_message = address(0x800AAAC8);  // passed where nobody reads the message

constexpr gpr retrace_count = address(0x8007D854);                                        // s32
constexpr gpr reads_started = address(0x8007D72C), reads_finished = address(0x8007D730);  // s32
constexpr gpr input_worker_runs = address(wdc::timebase::worker_running);       // u32 flag
constexpr gpr volumes[] = {address(0x8009297C), address(0x800927A4)};                     // s32
constexpr gpr sound_output = address(0x803F0400);
constexpr int sound_output_bytes = 0x4000;
constexpr gpr halted = address(0x8007D76C); // u32: framebuffer_swap stops the game at the next swap
constexpr gpr before_swap = address(0x8007D844), frame_callback = address(0x8007D848); // functions

struct Thread {
    uint32_t record; // OSThread
    int id;
    uint32_t entry, stack;
    int stack_bytes, priority;
};
constexpr Thread event_threads[] = {
    {0x800A5F40, 10, 0x800017E0, 0x800A60F0, 0x800, 60},
    {0x800A68F0, 11, 0x80001888, 0x800A6AA0, 0x800, 60},
    {0x800A72A0, 12, 0x80001930, 0x800A7450, 0x800, 60},
    {0x800A8600, 14, 0x800019EC, 0x800A87B0, 0x800, 120},
    {0x800A7C50, 13, 0x800016E8, 0x800A7E00, 0x800, 127},
};
constexpr Thread boot_thread = {0x800A33E0, 1, 0x800027CC, 0x800A3590, 0x400, 10};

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
    frame.call(osCreateMesgQueue_recomp, tasks_done, address(0x8007D734), 1);
    frame.call(wdc_set_event, sp_event, tasks_done, any_message);
}

// graphics_wait_task(): waits until the RSP has finished a graphics task.
extern "C" void graphics_wait_task(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    wait(frame, tasks_done);
}

// rdp_open_queue(): the same queue for the display processor, later filled by
// the thread at rdp_event_thread_entry.
extern "C" void rdp_open_queue(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, rdp_done, address(0x8007D738), 1);
    frame.call(wdc_set_event, dp_event, rdp_done, any_message);
}

// rdp_wait(): waits until the display processor has finished a picture.
extern "C" void rdp_wait(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    wait(frame, rdp_done);
}

// retrace_thread_entry(), thread 13: each retrace wakes the game thread and the
// input worker. Neither message waits for room, so a busy thread misses some.
extern "C" void retrace_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateMesgQueue_recomp, vi_events, address(0x800AAA70), 16);
    frame.call(osViSetEvent_recomp, vi_events, any_message, 1);
    for (;;) {
        wait(frame, vi_events);
        MEM_W(0, retrace_count) = MEM_W(0, retrace_count) + 1;
        frame.call(osSendMesg_recomp, retraces, any_message, 0);
        if (MEM_W(0, input_worker_runs) != 0) frame.call(osSendMesg_recomp, input_worker, wdc::timebase::wake_retrace, 0);
        if (MEM_W(0, reads_started) == MEM_W(0, reads_finished)) report_idle(frame, cartridge_track, 0x8009A038);
    }
}

// rsp_event_thread_entry(), thread 10: passes on that a graphics task finished.
extern "C" void rsp_event_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateMesgQueue_recomp, sp_events, address(0x800AA948), 16);
    frame.call(wdc_set_event, sp_event, sp_events, any_message);
    for (;;) {
        wait(frame, sp_events);
        report_idle(frame, rsp_track, 0x8009A040);
        frame.call(osSendMesg_recomp, tasks_done, any_message, 1);
    }
}

// rdp_event_thread_entry(), thread 11: passes on that the display processor finished.
extern "C" void rdp_event_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(osCreateMesgQueue_recomp, dp_events, address(0x800AA9D0), 16);
    frame.call(wdc_set_event, dp_event, dp_events, any_message);
    for (;;) {
        wait(frame, dp_events);
        report_idle(frame, rdp_track, 0x8009A048);
        frame.call(osSendMesg_recomp, rdp_done, any_message, 1);
    }
}

// cartridge_event_thread_entry(), thread 12: counts and passes on finished cartridge reads.
// src/game_cartridge.cpp starts them, with this thread's queue in the request.
extern "C" void cartridge_event_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x30);
    frame.call(osCreateMesgQueue_recomp, pi_events, address(0x800AA598), 32);
    for (;;) {
        wait(frame, pi_events);
        const int32_t finished = MEM_W(0, reads_finished) + 1;
        MEM_W(0, reads_finished) = finished;
        if (finished == MEM_W(0, reads_started)) report_idle(frame, cartridge_track, 0x8009A050);
        frame.call(osSendMesg_recomp, reads_done, any_message, 1);
    }
}

// reset_button_thread_entry(), thread 14: the console's reset button. Silences the sound
// already mixed too, halts the game at its next swap and blanks the screen
// before the console resets.
extern "C" void reset_button_thread_entry(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, reset_events, address(0x8007D73C), 1);
    frame.call(wdc_set_event, reset_event, reset_events, any_message);
    for (;;) {
        wait(frame, reset_events);
        for (gpr volume : volumes) MEM_W(0, volume) = 0;
        frame.call(sound_stop_all);
        frame.call(memory_fill, sound_output, 0, sound_output_bytes);
        MEM_W(0, halted) = 1;
        frame.call(display_blank);
    }
}

// system_start_events_and_threads(): opens the event queues, starts the event threads and
// looks for controllers. Game thread, before anything draws or reads.
extern "C" void system_start_events_and_threads(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x40);
    const gpr found = frame.local(0x28);
    frame.call(osCreateMesgQueue_recomp, reads_done, address(0x800AA500), 32);
    frame.call(graphics_open_task_queue);
    frame.call(rdp_open_queue);
    frame.call(osCreateMesgQueue_recomp, retraces, address(0x8007D740), 1);
    frame.call(frame_open_scene_signal_queue);
    for (const Thread& thread : event_threads) start(frame, thread);
    frame.call(osCreateMesgQueue_recomp, found, frame.local(0x24), 1);
    frame.call(wdc_set_event, si_event, found, 1);
    frame.call(osContInit_recomp, found, frame.local(0x23), address(0x800AAAD0)); // OSContStatus[4]
    frame.call(osCreateMesgQueue_recomp, controller_queue, address(0x8007D744), 1);
    frame.call(wdc_set_event, si_event, controller_queue, 0);
}

// swap_call_once(function): called once, at the next swap, while no picture
// is being drawn. Replaces one that is still waiting.
extern "C" void swap_call_once(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, before_swap) = ctx->r4;
}

// frame_callback_is_set(function): whether the frame loop calls it.
extern "C" void frame_callback_is_set(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = int32_t(ctx->r4) == MEM_W(0, frame_callback);
}

// frame_callback_set(function): makes the frame loop (src/game_dispatcher.cpp)
// call it from the next frame on.
extern "C" void frame_callback_set(uint8_t* rdram, recomp_context* ctx) {
    MEM_W(0, frame_callback) = ctx->r4;
}

// retrace_wait(): waits for a retrace, or takes one that already came.
extern "C" void retrace_wait(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    wait(frame, retraces);
}

// game_setup_shared_state(): sets up what every scene shares: memory, the controller
// records, eight cars, tables and sound. No reader of the cleared words is known.
extern "C" void game_setup_shared_state(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr unused_word = address(0x8007DF90), unused_words = address(0x800ABCE0);
    constexpr uint32_t cars = 0x800BA7F0, car_bytes = 0x18A0;
    const Frame frame(rdram, ctx, 0x20);
    frame.call(heap_setup);
    MEM_W(0, unused_word) = 0;
    for (int i = 0; i < 41; ++i) MEM_W(i * 4, unused_words) = 0;
    frame.call(input_attach_records, address(wdc::timebase::current_snapshot));
    frame.call(track_ready_empty);
    for (int i = 0; i < 8; ++i) frame.call(car_construct, address(cars + i * car_bytes));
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
    constexpr uint32_t menu_loader = 0x8004E8BC;
    const Frame frame(rdram, ctx, 0x18);
    frame.call(system_start_events_and_threads);
    frame.call(game_setup_shared_state);
    frame.call(boot_scene);
    frame.call(frame_callback_set, address(menu_loader));
    frame.call(game_dispatch_scenes);
}

// USA wdc_boot(), 800028E0: called by the ROM entry stub. Starts the boot thread,
// boot_then_idle_thread, and gives the processor to it.
extern "C" void wdc_boot(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    frame.call(__osInitialize_common_recomp);
    frame.call(osUnmapTLBAll_recomp);
    start(frame, boot_thread);
}
