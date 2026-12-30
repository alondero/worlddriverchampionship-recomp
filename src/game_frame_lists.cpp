#include "game_frame_list.h"
#include "guest_memory.h"
#include "scene_commands.h"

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

// Scene arena. Capacities and statistics count 8-byte units.
constexpr gpr scene_arena = address(0x8007ED50), scene_capacity = address(0x8007ED54);
constexpr gpr scene_commands = wdc::scene::commands, scene_data = address(0x8007FE70); // cursors up and down
constexpr gpr most_scene_commands = address(0x8007ED70);                               // s32; no reader known
constexpr uint32_t scene_command_statistics = 0x800B4BB8, scene_data_statistics = 0x800B4BC8; // s32[2]
constexpr gpr statistics_bank = address(0x8007FD30);                                   // the one the profiler shows

// Packet arenas.
constexpr uint32_t packet_arenas = 0x800B3830; // u32[2]
constexpr gpr packet_bank = address(0x8007ED94);
constexpr gpr frame_start = address(0x8007ED88);
constexpr gpr frame_drawing = address(0x8007ED8C); // u32, past the setup of frame_begin_list; no reader known
constexpr gpr task_running = address(0x8007EDB8);

constexpr gpr display = address(0x8007D75C);       // descriptor: s32 width, height; stride in pixels at +10
constexpr int stride = 0x10;
constexpr gpr frame_buffers = address(0x8007D748), next_draw_buffer = address(0x8007D754);
constexpr gpr next_buffer = address(0x8007EDC0);   // s32, 0 or 1
constexpr gpr clear_frames = address(0x8007EDBC);  // s32, frames that still clear the whole picture
constexpr gpr menu_button_seen = address(0x8007ED78);   // u32 that a pad button sets in menus; no reader known

// Defaults for the picture, as bits of the RDP's other modes.
constexpr gpr filter_switch = address(0x8007D7FC); // u32, a cheat's
constexpr gpr frame_filter = address(0x8007D77C), frame_dither = address(0x8007D784); // no reader is known for the first
constexpr gpr frame_unknown = address(0x8007D780); // always 0
constexpr int bilinear = 0x2000, bayer = 0x40;
constexpr gpr gamma_corrected = address(0x80099982); // u8 flag, 0 in the ROM; nothing is known to change it
constexpr int gamma_on = 0x01, gamma_off = 0x02, divot_off = 0x20, dither_filter_on = 0x40;

constexpr gpr picture_setup = address(0x8007EE50); // display list: modes, primitive depth, blend color
constexpr uint32_t end_scene = 0x1A000000, end_frame = 0x02000000;

// Signals of the scene list, see rsp_end_job_with_signal.
constexpr gpr signals = address(0x800B2B40), signal_messages = address(0x800B2B58);
constexpr gpr any_message = address(0x800AAAC8);   // the message is not looked at
constexpr int max_signals = 0x200, sp_break_event = 11;

// The two OSTasks, used in turn, and what does not change in them.
constexpr gpr next_task = address(0x8007ED80);     // u32, 0 or 1
constexpr uint32_t tasks = 0x800B37B0;
constexpr int task_bytes = 0x40;
constexpr int task_type = 0x00, task_flags = 0x04, boot_code = 0x08, boot_bytes = 0x0C, code = 0x10, code_bytes = 0x14,
    data = 0x18, data_bytes = 0x1C, stack = 0x20, stack_bytes = 0x24, output = 0x28, output_end = 0x2C, commands = 0x30,
    command_bytes = 0x34, second_commands = 0x38;
constexpr int graphics_task = 1;
constexpr uint32_t boss_boot = 0x8007C6B0, boss_code = 0x8007C780, boss_code_end = 0x8007D6E0;
constexpr uint32_t boss_data = 0x800A1CD0, boss_data_end = 0x800A2BE0;
constexpr gpr rdp_output = address(0x800B3838);    // start, end

constexpr gpr begin_calculating = address(0x8009AAFC), begin_drawing = address(0x8009AB10),
    waiting_for_rdp = address(0x8007EE88); // profiler labels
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
    constexpr gpr viewport = address(0x8007ED60);
    const Frame frame(rdram, ctx, 0x20);
    profile(frame, 0x82, begin_calculating);
    MEM_W(0, scene_commands) = MEM_W(0, scene_arena);
    frame.call(rsp_reset_signal_count);
    frame.call(scene_memory_empty);
    MEM_W(0, viewport) = 0;
}

// frame_run_scene_list(): ends the scene list and has the RSP run it. Also records
// how much of the arena it used.
extern "C" void frame_run_scene_list(uint8_t* rdram, recomp_context* ctx) {
    constexpr int stale_bytes = 0x2000; // of the data cache: all of it
    const Frame frame(rdram, ctx, 0x18);
    wdc::scene::command(rdram, end_scene, 0);
    if (MEM_W(0, task_running) == 0) frame.call(rsp_start_task_without_picture);

    const int32_t used = int32_t(SUB32(MEM_W(0, scene_commands), MEM_W(0, scene_arena))) >> 3;
    if (int32_t(MEM_W(0, most_scene_commands)) < used) MEM_W(0, most_scene_commands) = used;
    const uint32_t bank = (uint32_t(MEM_W(0, statistics_bank)) ^ 1) * 4;
    MEM_W(0, address(scene_command_statistics + bank)) = used;
    const int32_t below_data = int32_t(SUB32(MEM_W(0, scene_data) & ~7, MEM_W(0, scene_arena))) >> 3;
    MEM_W(0, address(scene_data_statistics + bank)) = int32_t(SUB32(MEM_W(0, scene_capacity), below_data));

    frame.call(osInvalDCache_recomp, int32_t(MEM_W(0, scene_data)), stale_bytes);
    frame.call(wdc_sp_yield);
}

// frame_open_scene_signal_queue(): opens the queue that receives the signals of the scene list.
extern "C" void frame_open_scene_signal_queue(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x18);
    frame.call(osCreateMesgQueue_recomp, signals, signal_messages, max_signals);
    frame.call(wdc_set_event, sp_break_event, signals, any_message);
}

// frame_request_full_clears(): has the next three frames clear the whole picture, one
// for each of the two buffers and one to spare.
extern "C" void frame_request_full_clears(uint8_t* rdram, recomp_context*) {
    MEM_W(0, clear_frames) = 3;
}

// frame_begin_list(): begins the frame list. Picks the buffer to draw into and
// sets the RDP and the VI up for it.
extern "C" void frame_begin_list(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x28);
    const auto mode = [&](int field) { return uint32_t(MEM_W(field, MEM_W(0, display))); };
    const uint32_t picture = uint32_t(MEM_W(0, next_buffer)) * mode(stride) * mode(4) * 2;
    MEM_W(0, next_draw_buffer) = int32_t(uint32_t(MEM_W(0, frame_buffers)) + picture);
    MEM_W(0, next_buffer) = (MEM_W(0, next_buffer) + 1) & 1;
    profile(frame, 0x82, begin_drawing);

    const gpr start = MEM_W(0, address(packet_arenas + uint32_t(MEM_W(0, packet_bank)) * 4));
    MEM_W(0, frame_list::commands) = int32_t(start);
    MEM_W(0, frame_start) = int32_t(start);
    frame.call(draw_memory_empty);
    MEM_W(0, frame_filter) = MEM_W(0, filter_switch) != 0 ? bilinear : 0;
    MEM_W(0, frame_dither) = bayer;
    MEM_W(0, frame_unknown) = 0;

    frame_list::command(rdram, frame_list::run_list, frame_list::physical(picture_setup));
    frame_list::List list = frame_list::begin(rdram, frame, 2);
    constexpr uint32_t rgba16 = 0x100000;
    list(frame_list::color_image | rgba16 | ((mode(stride) - 1) & 0xFFF), frame_list::physical(MEM_W(0, next_draw_buffer)));
    list(frame_list::end_list);

    frame.call(osViSetSpecialFeatures_recomp, dither_filter_on);
    frame.call(osViSetSpecialFeatures_recomp, divot_off);
    frame.call(osViSetSpecialFeatures_recomp, MEM_BU(0, gamma_corrected) != 0 ? gamma_on : gamma_off);
    MEM_W(0, frame_drawing) = MEM_W(0, frame_list::commands);
}

// frame_describe_task(command start, command end): returns an OSTask that runs
// those commands and, after SIG0, the scene list. BOSS finds the address of the
// scene list where libultra has the buffer for a yielded task.
extern "C" void frame_describe_task(uint8_t* rdram, recomp_context* ctx) {
    const gpr start = ctx->r4, end = ctx->r5;
    const uint32_t number = MEM_W(0, next_task);
    wdc_require_guest_index(int32_t(number), 2);
    const gpr task = address(tasks + number * task_bytes);
    MEM_W(0, next_task) = number ^ 1;
    const auto set = [&](int field, gpr value) { MEM_W(field, task) = int32_t(value); };
    set(task_type, graphics_task);
    set(task_flags, 0);
    set(boot_code, boss_boot);
    set(boot_bytes, boss_code - boss_boot);
    set(code, boss_code);
    set(code_bytes, boss_code_end - boss_code);
    set(data, boss_data);
    set(data_bytes, boss_data_end - boss_data);
    set(stack, 0);
    set(stack_bytes, 0);
    set(output, MEM_W(0, rdp_output));
    set(output_end, MEM_W(4, rdp_output));
    set(commands, start);
    set(command_bytes, SUB32(end, start));
    set(second_commands, MEM_W(0, scene_arena));
    ctx->r2 = task;
}

// rsp_start_task_without_picture(): starts a task whose frame list is empty, because no task
// is there to run the scene list. The list takes the arena of the frame before.
extern "C" void rsp_start_task_without_picture(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    const auto arena = [&] { return int32_t(MEM_W(0, address(packet_arenas + (uint32_t(MEM_W(0, packet_bank)) ^ 1) * 4))); };
    MEM_W(0, frame_list::commands) = arena();
    frame_list::command(rdram, end_frame, 0);
    const gpr task = frame.call(frame_describe_task, arena(), int32_t(MEM_W(0, frame_list::commands)));
    frame.call(sdk_osWritebackDCacheAll);
    frame.call(osSpTaskLoad_recomp, task);
    frame.call(wdc_sp_start_task, task);
}

// rsp_leave_idle(): shows the last picture and leaves no task running, by
// giving the current one an empty scene list.
extern "C" void rsp_leave_idle(uint8_t* rdram, recomp_context* ctx) {
    const Frame frame(rdram, ctx, 0x20);
    if (MEM_W(0, task_running) == 0) return;
    profile(frame, 0, waiting_for_rdp);
    MEM_W(0, MEM_W(0, scene_arena)) = end_scene;
    MEM_W(4, MEM_W(0, scene_arena)) = 0;
    frame.call(sdk_osWritebackDCacheAll);
    frame.call(wdc_sp_yield);
    frame.call(graphics_wait_task);
    frame.call(framebuffer_swap);
    MEM_W(0, task_running) = 0;
}

// frame_count_race_frame(): counts a race frame that has been drawn.
extern "C" void frame_count_race_frame(uint8_t* rdram, recomp_context*) {
    if (MEM_W(0, clear_frames) != 0) MEM_W(0, clear_frames) = MEM_W(0, clear_frames) - 1;
    MEM_W(0, menu_button_seen) = 0;
}
