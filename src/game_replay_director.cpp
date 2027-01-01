#include "game_replay_director.h"
#include "replay_director.h"
#include "replay_hooks.h"
#include "boss_rsp.h"
#include "game_car.h"
#include "guest_entries.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include "log.h"
#include "race_globals.h"
#include "savestate.h"
#include "ultramodern/ultra64.h"
#include <bit>
#include <chrono>
#include <cstring>
#include <future>
#include <utility>

extern "C" {
void osRecvMesg_recomp(uint8_t*, recomp_context*); // queue, where to, 0: does not wait
void scene_turn_to_car(uint8_t*, recomp_context*); // scene, car: turns its cameras to it
void chase_camera_go_behind_target(uint8_t*, recomp_context*); // chase camera: at once
}

namespace wdc::director {
namespace {
using guest::address;
using layout::Recorder, layout::Scene, layout::Camera;
constexpr int32_t playing_back = 2;
constexpr uint32_t first_demonstration = 10;    // race kinds from here on are no races
constexpr int recorder_stream_start = Recorder::stream; // u32, where the recording begins
constexpr double patience = 0.010;              // seconds of a picture for running ahead
constexpr int settles = 3;                      // frames
constexpr int most_tries = 90;                  // frames until a moment that cannot come back is given up

uint32_t word(const uint8_t* rdram, uint32_t at) { return render::race::word(rdram, at); }
double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// Game thread, all of it: the dispatcher and the race's frame take turns on it.
struct Kept {
    int sample = -1;
    state::Moment moment;
    std::vector<uint8_t> image;
};
struct Director {
    Kept early;                 // perhaps the first keyframe
    int settled = 0;            // frames that the game's threads were as in it
    int first = 0;              // the first keyframe's sample
    Keyframes keyframes;
    std::future<void> packing;  // works on `keyframes`, which nobody else touches meanwhile
    size_t kept = 0, bytes = 0; // of them
    double shown = 1;           // the share of the last sample in the last picture
    Playhead playhead;
    int length = 0;
    int target = -1;            // the sample it is on its way to, or -1
    bool back = false;          // which needs a keyframe first
    int tries = 0;
    int car = -1;               // the one that was chosen, or -1 for the replay's own
    int speed = normal_speed, steps = 0;
    bool paused = false;
    double until = 0;           // of this picture's time
} d;

bool packs() {
    if (!d.packing.valid()) return false;
    if (d.packing.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return true;
    d.packing.get();
    d.kept = d.keyframes.size();
    d.bytes = d.keyframes.bytes();
    log(LogLevel::Debug, "[wdc:replay] %zu moments in %zu KiB\n", d.kept, d.bytes / 1024);
    return false;
}

bool replays(const uint8_t* rdram) {
    return enabled.load(std::memory_order_relaxed) && word(rdram, globals::frame_callback.address) == entry::race_run_frame &&
        word(rdram, globals::replay_activity.address) == uint32_t(playing_back) &&
        word(rdram, globals::next_race_kind.address) < first_demonstration && word(rdram, globals::race_leaving.address) == 0;
}
// Input samples that the recorder has played, s32.
int sample_of(const uint8_t* rdram) { return int(word(rdram, globals::race_recorder.address + Recorder::samples)); }

// Between two frames a graphics task is under way: it draws the last picture, and then
// waits for the scene that the next frame prepares. Nothing of it may still be on its
// way when the RAM is copied or replaced. The events that it raised reach the game's
// threads with any call for a message; `rsp_done` has none before the task's end.
void settle_graphics(uint8_t* rdram, recomp_context* ctx) {
    rsp::wait_for_handoff();
    guest::Frame(rdram, ctx, 0x20).call(osRecvMesg_recomp, globals::rsp_done, 0, 0);
}
// That task knows the lists, buffers and queues of its frame, which take turns. So a
// moment only comes back under a task like the one that it had.
bool same_graphics(const uint8_t* rdram, const std::vector<uint8_t>& image) {
    constexpr uint32_t messages = 0x08;         // s32 of an OSMesgQueue: how many it holds
    for (const uint32_t at : {globals::graphics_task_running.address, globals::next_graphics_task.address, globals::packet_bank.address, globals::next_frame_buffer_index.address,
             globals::scene_commands_start.address, globals::rdp_done.address + messages, globals::rsp_done.address + messages,
             globals::dp_events.address + messages, globals::sp_events.address + messages})
        if (std::memcmp(rdram + (at - guest::ram), image.data() + (at - guest::ram), 4) != 0) return false;
    return true;
}

// Where each thread waits: the words in front of its context.
bool same_threads(const Kept& a, const Kept& b) {
    if (a.moment.count != b.moment.count) return false;
    for (uint32_t i = 0; i < a.moment.count; ++i) {
        const uint32_t at = a.moment.threads[i] - guest::ram;
        if (a.moment.threads[i] != b.moment.threads[i] || std::memcmp(&a.image[at], &b.image[at], offsetof(OSThread, context)) != 0) return false;
    }
    return true;
}

int length_of(const uint8_t* rdram) {
    const uint32_t start = word(rdram, globals::race_recorder.address + recorder_stream_start);
    if (start < guest::ram || start >= guest::ram_end - 2 * layout::recording_bytes || (start & 3)) return 0;
    std::vector<uint8_t> stream(2 * layout::recording_bytes);
    for (size_t i = 0; i < stream.size(); ++i) stream[i] = rdram[(start - guest::ram + i) ^ 3];
    return recording_length(stream, word(rdram, globals::race_recorder.address + Recorder::recorded));
}

void forget() {
    if (!d.packing.valid() && d.keyframes.empty() && d.early.sample < 0 && !takes_pad) return;
    if (d.packing.valid()) d.packing.wait();
    d = {};
    takes_pad = directing = holding = false;
    pad_wishes = 0;
    reset();
}

void tell(const uint8_t* rdram) {
    Status s;
    s.available = true;
    s.sample = d.target >= 0 ? d.target : sample_of(rdram);
    s.length = std::max(d.length, s.sample + 1);
    s.seeking = d.target >= 0;
    s.cars = int(word(rdram, globals::race_car_count.address));
    const uint32_t car = word(rdram, globals::scenes.address + Scene::car), number = (car - globals::cars.address) / uint32_t(layout::Car::bytes);
    s.car = car >= globals::cars.address && number < uint32_t(std::max(s.cars, 0)) ? int(number) : 0;
    s.keyframes = d.kept;
    s.bytes = d.bytes;
    publish(s);
}

// Between two frames: no code of the race is on the game's stack.
void between_frames(uint8_t* rdram, recomp_context* ctx) {
    if (!replays(rdram)) return forget();
    const int sample = sample_of(rdram);
    std::vector<uint8_t> image, extra;
    if (d.target >= 0 && d.back) {
        if (packs()) d.packing.wait();
        const int from = d.keyframes.nearest(d.target);
        state::Moment moment;
        if (from >= 0 && d.keyframes.restore(from, image, extra) && extra.size() == sizeof(moment)) {
            std::memcpy(&moment, extra.data(), sizeof(moment));
            settle_graphics(rdram, ctx);
            if (same_graphics(rdram, image) && state::restore(rdram, ctx, moment, image)) {
                log(LogLevel::Info, "[wdc:replay] back from %d to %d for %d\n", sample, from, d.target);
                d.back = false;
                d.tries = 0;
                d.playhead.land();
                return;
            }
        }
        if (from < 0 || ++d.tries > most_tries) {
            log(LogLevel::Warn, "[wdc:replay] cannot go back to %d\n", d.target);
            d.target = -1;
            d.back = false;
            d.tries = 0;
        }
        return;
    }
    if (sample < 0 || packs()) return;
    const int last = d.keyframes.nearest(sample);
    if (last >= 0 && sample - last < keyframe_interval) return;
    settle_graphics(rdram, ctx);
    Kept now_kept{sample, {}, {}};
    if (!state::capture(rdram, ctx, now_kept.moment, now_kept.image)) return; // the next frame may do
    const bool first = d.keyframes.empty();
    if (first) {
        // A thread that the race has just started is at a place to which it never returns,
        // and a moment comes back only with every thread where it was then.
        if (d.early.sample < 0 || !same_threads(d.early, now_kept)) {
            d.early = std::move(now_kept);
            d.settled = 0;
            return;
        }
        if (++d.settled < settles) return;
        now_kept = std::exchange(d.early, {});
        d.first = now_kept.sample;
    }
    extra.resize(sizeof(state::Moment));
    std::memcpy(extra.data(), &now_kept.moment, sizeof(state::Moment));
    // Finding and packing what changed takes longer than a picture may.
    d.packing = std::async(std::launch::async, [kept = std::move(now_kept), extra = std::move(extra)] { d.keyframes.add(kept.sample, kept.image, extra); });
    if (!first) return;
    d.length = length_of(rdram);
    takes_pad = true;
    log(LogLevel::Info, "[wdc:replay] directed: %d samples\n", d.length);
}

void follow_car(uint8_t* rdram, const guest::Frame& frame, int by) {
    const uint32_t scene = globals::scenes.address, car = word(rdram, scene + Scene::car);
    const int cars = int(word(rdram, globals::race_car_count.address));
    if (cars < 1) return;
    if (by != 0) {
        const int current = int((car - globals::cars.address) / uint32_t(layout::Car::bytes));
        d.car = ((current + by) % cars + cars) % cars;
    }
    if (d.car < 0 || d.car >= cars) return;
    // Again after the ROM or an earlier moment turned them elsewhere.
    const gpr wanted = wdc::car::object(d.car);
    if (int32_t(car) == int32_t(wanted)) return;
    for (const uint32_t view : {scene, scene + uint32_t(Scene::bytes)}) { // and its mirror
        frame.call(scene_turn_to_car, address(view), wanted);
        frame.call(chase_camera_go_behind_target, address(view + Scene::chase_camera));
        const uint32_t camera = word(rdram, view + Scene::active_camera);
        if (camera >= guest::ram && camera <= guest::ram_end - Camera::bytes && (camera & 3) == 0) MEM_W(Camera::cut, address(camera)) = 1;
    }
    log(LogLevel::Info, "[wdc:replay] follows car %d at %08x\n", d.car, uint32_t(wanted));
}
}

void install() { state::between_frames = between_frames; }

bool begin_frame(uint8_t* rdram, const guest::Frame& frame) {
    if (!takes_pad || !replays(rdram)) return directing = false;
    for (const auto [bit, wish] : {std::pair{faster, Wish::Faster}, {slower, Wish::Slower}, {step_on, Wish::StepOn}, {play_or_pause, Wish::PlayOrPause}})
        if (pad_wishes & bit) ask(wish);
    pad_wishes = 0;
    const Asked asked = take();
    d.speed = asked.speed;
    d.paused = asked.paused;
    d.steps += asked.steps;
    const int sample = sample_of(rdram);
    if (asked.seeks) {
        d.target = std::max(asked.to, d.first);
        d.back = d.target < sample;
        d.steps = 0;
        if (d.target == sample) d.target = -1;
    }
    if (d.target >= 0 && !d.back && sample >= d.target) {
        d.target = -1;
        d.playhead.land();
    }
    follow_car(rdram, frame, asked.cars);
    tell(rdram);
    const bool wanted = d.target >= 0 || d.paused || d.speed != normal_speed || d.steps != 0;
    if (wanted && !directing) {
        d.playhead.land();
        d.shown = 1;
    }
    d.until = now() + patience;
    return directing = wanted;
}

Plan plan(double passed) {
    unsigned samples = 0;
    if (d.target >= 0 || d.steps > 0) {         // `hurries` takes those on the way to a target
        samples = unsigned(std::exchange(d.steps, 0));
        d.playhead.land();
        d.shown = 1;
    } else if (!d.paused) {
        const auto step = d.playhead.advance(passed, speeds[size_t(d.speed)]);
        samples = step.samples;
        d.shown = step.shown;
    }
    return {samples, d.shown};
}
bool hurries(const uint8_t* rdram) {
    return d.target >= 0 && !d.back && sample_of(rdram) < d.target && word(rdram, globals::race_held.address) == 0 &&
        word(rdram, globals::results_page.address) == 0 && now() < d.until;
}
void respond(bool step) { holding = !step; }
void responded() { holding = false; }
}
