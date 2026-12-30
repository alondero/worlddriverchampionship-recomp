#include "game_frame_list.h"
#include "guest_memory.h"
#include "scene_commands.h"
#include "guest_globals.h"
#include "guest_texts.h"

extern "C" {
void graphics_wait_task(uint8_t*, recomp_context*); // waits until the RSP has finished a graphics task
void framebuffer_swap(uint8_t*, recomp_context*); // swap framebuffers
void rsp_reset_signal_count(uint8_t*, recomp_context*); // a new command list has raised no signals
void frame_describe_task(uint8_t*, recomp_context*); // command start, end -> OSTask
void rsp_start_task_without_picture(uint8_t*, recomp_context*); // starts a task without a picture
void profiler_start_span(uint8_t*, recomp_context*); // profiler: track, red, green, blue, label
void scene_memory_empty(uint8_t*, recomp_context*); // empties the scene arena
void draw_memory_empty(uint8_t*, recomp_context*); // empties the frame's packet arena
void sdk_osWritebackDCacheAll(uint8_t*, recomp_context*); // osWritebackDCacheAll
void osCreateMesgQueue_recomp(uint8_t*, recomp_context*);
void osInvalDCache_recomp(uint8_t*, recomp_context*);
void osSpTaskLoad_recomp(uint8_t*, recomp_context*);
void osViSetSpecialFeatures_recomp(uint8_t*, recomp_context*);
void wdc_set_event(uint8_t*, recomp_context*);     // osSetEventMesg: event, queue, message
void wdc_sp_start_task(uint8_t*, recomp_context*); // osSpTaskStartGo: task
void wdc_sp_yield(uint8_t*, recomp_context*);      // raises SIG0
}

// The two command lists of a frame and the BOSS task that runs both. A task
// first runs the frame list, which draws the picture the last frame prepared,
// and then waits for SIG0 before it runs the scene list, whose results the CPU
// needs for the picture it prepares now. So a frame goes:
//
//   frame_begin_scene_list    begins the scene list
//   frame_run_scene_list    ends it and raises SIG0 for the task of the last frame
//   frame_begin_list    begins the frame list, while the RSP works on the scene
//   frame_submit    ends it, waits for that task, swaps and starts the next
//
// Both arenas have commands that grow up from the start and data that grows
// down from the end. There is one scene arena and a pair of packet arenas,
// because the RSP still reads a frame list while the next is written. Game thread.
namespace {
using wdc::guest::address;
using wdc::guest::Frame;
namespace frame_list = wdc::frame_list;

using layout::Command, layout::Display;
using frame_list::Output, frame_list::packet_arena;

// Defaults for the picture, as bits of the RDP's other modes.
constexpr int bilinear = 0x2000, bayer = 0x40;
constexpr int gamma_on = 0x01, gamma_off = 0x02, divot_off = 0x20, dither_filter_on = 0x40;

constexpr uint32_t end_scene = 0x1A000000, end_frame = 0x02000000;

// Signals of the scene list, see rsp_end_job_with_signal.
constexpr int max_signals = 0x200, sp_break_event = 11;

// The two OSTasks, used in turn, and what does not change in them.
constexpr int task_bytes = 0x40;
constexpr int task_type = 0x00, task_flags = 0x04, boot_code = 0x08, boot_bytes = 0x0C, code = 0x10, code_bytes = 0x14,
    data = 0x18, data_bytes = 0x1C, stack = 0x20, stack_bytes = 0x24, output = 0x28, output_end = 0x2C, commands = 0x30,
    command_bytes = 0x34, second_commands = 0x38;
constexpr int graphics_task = 1;

void profile(const Frame& frame, int green, gpr label) { // on the CPU's track
    frame.call(profiler_start_span, 2, 0, green, 0, label);
}
}

// frame_write_back_cache(): writes the data cache back to RAM. Nothing calls it.
extern "C" void frame_write_back_cache(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(sdk_osWritebackDCacheAll);
}

// frame_begin_scene_list(): begins the scene list.
extern "C" void frame_begin_scene_list(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    profile(frame, 0x82, rom_text::begin_calculating);
    globals::scene_commands(rdram) = globals::scene_commands_start(rdram);
    frame.call(rsp_reset_signal_count);
    frame.call(scene_memory_empty);
    globals::viewport(rdram) = 0;
}

// frame_run_scene_list(): ends the scene list and has the RSP run it. Also records
// how much of the arena it used.
extern "C" void frame_run_scene_list(uint8_t* rdram, recomp_context* ctx) {
    constexpr int stale_bytes = 0x2000; // of the data cache: all of it
    const Frame frame(rdram, ctx, 0x18);
    wdc::scene::command(rdram, end_scene, 0);
    if (globals::graphics_task_running(rdram) == 0) frame.call(rsp_start_task_without_picture);

    const int32_t used = int32_t(SUB32(globals::scene_commands(rdram), globals::scene_commands_start(rdram))) >> 3;
    if (int32_t(globals::most_scene_commands(rdram)) < used) globals::most_scene_commands(rdram) = used;
    const uint32_t bank = (uint32_t(globals::profiler_bank(rdram)) ^ 1) * 4;
    AT_W(address(globals::scene_command_statistics.address + bank)) = used;
    const int32_t below_data = int32_t(SUB32(globals::scene_data(rdram) & ~7, globals::scene_commands_start(rdram))) >> 3;
    AT_W(address(globals::scene_data_statistics.address + bank)) = int32_t(SUB32(globals::scene_commands_capacity(rdram), below_data));

    frame.call(osInvalDCache_recomp, int32_t(globals::scene_data(rdram)), stale_bytes);
    frame.call(wdc_sp_yield);
}

// frame_open_scene_signal_queue(): opens the queue that receives the signals of the scene list.
extern "C" void frame_open_scene_signal_queue(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, globals::rsp_signals, globals::rsp_signal_messages, max_signals);
    frame.call(wdc_set_event, sp_break_event, globals::rsp_signals, globals::ignored_message);
}

// frame_request_full_clears(): has the next three frames clear the whole picture, one
// for each of the two buffers and one to spare.
extern "C" void frame_request_full_clears(uint8_t* rdram, recomp_context*) {
    globals::clear_frames(rdram) = 3;
}

// frame_begin_list(): begins the frame list. Picks the buffer to draw into and
// sets the RDP and the VI up for it.
extern "C" void frame_begin_list(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const auto mode = [&](int field) { return uint32_t(MEM_W(field, globals::display(rdram))); };
    const uint32_t picture = uint32_t(globals::next_frame_buffer_index(rdram)) * mode(Display::line_pixels) * mode(Display::height) * 2;
    globals::next_draw_frame_buffer(rdram) = int32_t(uint32_t(globals::frame_buffers(rdram)) + picture);
    globals::next_frame_buffer_index(rdram) = (globals::next_frame_buffer_index(rdram) + 1) & 1;
    profile(frame, 0x82, rom_text::begin_drawing);

    const gpr start = AT_W(packet_arena(globals::packet_bank(rdram)));
    globals::frame_commands(rdram) = int32_t(start);
    globals::frame_commands_start(rdram) = int32_t(start);
    frame.call(draw_memory_empty);
    globals::frame_filter(rdram) = globals::frame_filter_switch(rdram) != 0 ? bilinear : 0;
    globals::frame_dither(rdram) = bayer;
    globals::unknown_7D780(rdram) = 0;

    frame_list::command(rdram, frame_list::run_list, frame_list::physical(globals::picture_setup));
    frame_list::List list = frame_list::begin(rdram, frame, 2);
    constexpr uint32_t rgba16 = 0x100000;
    list(frame_list::color_image | rgba16 | ((mode(Display::line_pixels) - 1) & 0xFFF), frame_list::physical(globals::next_draw_frame_buffer(rdram)));
    list(frame_list::end_list);

    frame.call(osViSetSpecialFeatures_recomp, dither_filter_on);
    frame.call(osViSetSpecialFeatures_recomp, divot_off);
    frame.call(osViSetSpecialFeatures_recomp, globals::gamma_corrected(rdram) != 0 ? gamma_on : gamma_off);
    globals::frame_drawing(rdram) = globals::frame_commands(rdram);
}

// frame_describe_task(command start, command end): returns an OSTask that runs
// those commands and, after SIG0, the scene list. BOSS finds the address of the
// scene list where libultra has the buffer for a yielded task.
extern "C" void frame_describe_task(uint8_t* rdram, recomp_context* ctx) {
    const gpr start = ctx->r4, end = ctx->r5;
    const uint32_t number = globals::next_graphics_task(rdram);
    wdc_require_guest_index(int32_t(number), 2);
    const gpr task = address(globals::graphics_tasks.address + number * task_bytes);
    globals::next_graphics_task(rdram) = number ^ 1;
    const auto set = [&](int field, gpr value) { MEM_W(field, task) = int32_t(value); };
    set(task_type, graphics_task);
    set(task_flags, 0);
    set(boot_code, globals::boss_boot.address);
    set(boot_bytes, globals::boss_code.address - globals::boss_boot.address);
    set(code, globals::boss_code.address);
    set(code_bytes, globals::boss_code_end.address - globals::boss_code.address);
    set(data, globals::boss_data.address);
    set(data_bytes, globals::boss_data_end.address - globals::boss_data.address);
    set(stack, 0);
    set(stack_bytes, 0);
    set(output, MEM_W(Output::start, globals::rdp_output));
    set(output_end, MEM_W(Output::end, globals::rdp_output));
    set(commands, start);
    set(command_bytes, SUB32(end, start));
    set(second_commands, globals::scene_commands_start(rdram));
    ctx->r2 = task;
}

// rsp_start_task_without_picture(): starts a task whose frame list is empty, because no task
// is there to run the scene list. The list takes the arena of the frame before.
extern "C" void rsp_start_task_without_picture(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const auto arena = [&] { return int32_t(AT_W(packet_arena(uint32_t(globals::packet_bank(rdram)) ^ 1))); };
    globals::frame_commands(rdram) = arena();
    frame_list::command(rdram, end_frame, 0);
    const gpr task = frame.call(frame_describe_task, arena(), int32_t(globals::frame_commands(rdram)));
    frame.call(sdk_osWritebackDCacheAll);
    frame.call(osSpTaskLoad_recomp, task);
    frame.call(wdc_sp_start_task, task);
}

// rsp_leave_idle(): shows the last picture and leaves no task running, by
// giving the current one an empty scene list.
extern "C" void rsp_leave_idle(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    if (globals::graphics_task_running(rdram) == 0) return;
    profile(frame, 0, globals::profiler_wait_label);
    MEM_W(Command::first, globals::scene_commands_start(rdram)) = end_scene;
    MEM_W(Command::second, globals::scene_commands_start(rdram)) = 0;
    frame.call(sdk_osWritebackDCacheAll);
    frame.call(wdc_sp_yield);
    frame.call(graphics_wait_task);
    frame.call(framebuffer_swap);
    globals::graphics_task_running(rdram) = 0;
}

// frame_count_race_frame(): counts a race frame that has been drawn.
extern "C" void frame_count_race_frame(uint8_t* rdram, recomp_context*) {
    if (globals::clear_frames(rdram) != 0) globals::clear_frames(rdram) = globals::clear_frames(rdram) - 1;
    globals::menu_button_seen(rdram) = 0;
}
