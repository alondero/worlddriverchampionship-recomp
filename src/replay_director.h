#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

// The replay director: speeds from a tenth to four times, pause, single steps,
// any moment of the replay, and the car that the cameras follow. A replay runs
// the race again from the recorded controls, so a later moment is reached by
// running there. For an earlier one the game's whole RAM is kept every five
// seconds: the nearest one before it comes back, and the race runs on from there.
// The first half knows nothing of the game (tests/test_replay_director.cpp);
// src/game_replay_director.cpp joins it to a race. "Sample" is a step of the race, 1/30 second.
namespace wdc::director {
inline constexpr int samples_each_second = 30;
inline constexpr int keyframe_interval = 5 * samples_each_second;
inline constexpr size_t keyframe_capacity = 180;    // a quarter of an hour
inline constexpr std::array<double, 6> speeds{0.1, 0.25, 0.5, 1, 2, 4};
inline constexpr int normal_speed = 3;

// Images of one memory, oldest first. The first is kept whole and for good; of the
// others only the pages that differ from it, packed. Full, it drops the oldest but the first.
class Keyframes {
public:
    static constexpr size_t page = 4096;
    explicit Keyframes(size_t capacity = keyframe_capacity) : capacity_(capacity) {}
    void clear();
    // `image` always has the same size. A sample that is there already changes nothing.
    // `extra` comes back with it: what belongs to the moment but is not in the image.
    void add(int sample, std::span<const uint8_t> image, std::span<const uint8_t> extra = {});
    bool empty() const { return frames_.empty(); }
    size_t size() const { return frames_.size(); }
    int oldest_recent() const { return frames_.size() > 1 ? frames_[1]->sample : -1; }
    // The latest at or before a sample, or -1.
    int nearest(int sample) const;
    // The image of a keyframe that `nearest` named.
    bool restore(int sample, std::vector<uint8_t>& image, std::vector<uint8_t>& extra) const;
    size_t bytes() const;
private:
    struct Frame {
        int sample;
        std::vector<uint32_t> pages;    // numbers, in the order they are packed
        std::vector<uint8_t> packed;
        std::vector<uint8_t> extra;
        size_t unpacked = 0;
    };
    size_t capacity_;
    std::vector<uint8_t> first_;
    std::vector<std::unique_ptr<Frame>> frames_;
};

// Where the picture is in the replay, for any speed. A picture shows a moment
// between two samples, so slow motion moves with every picture, and fast motion
// takes several samples for one.
class Playhead {
public:
    struct Step { unsigned samples; double shown; }; // to run, and the share of the last one that is shown
    // `passed` samples of real time at this speed.
    Step advance(double passed, double speed) {
        const auto run = [&] { return std::ceil(at_ - 1e-9); }; // samples that this place needs
        const double before = run();
        at_ += passed * speed;
        const double after = run();
        const double share = at_ - (after - 1);
        Step step{unsigned(std::max(after - before, 0.0)), std::clamp(share, 1e-6, 1.0)};
        if (after >= 1e6) at_ -= after - 1;
        return step;
    }
    // Exactly at a sample: after a jump or a single step.
    void land() { at_ = 0; }
private:
    double at_ = 0;                     // samples run since it landed, whole ones where a sample is shown in full
};

// How many samples a recording of these players (a bit for each) lasts: the stream that
// src/game_input_recording.cpp describes, with its length in front.
int recording_length(std::span<const uint8_t> stream, unsigned players);

// ---- Between the threads ----
enum class Wish { PlayOrPause, Faster, Slower, StepOn, StepBack, NextCar, PreviousCar };
// Any thread.
void ask(Wish wish);
void set_speed(int index);              // of `speeds`; goes on when it was paused
void seek(int sample);                  // and stays paused or playing
void skip(int samples);                 // from where it is, or from where it is going

// Whether replays have all this. Off, a replay is the ROM's.
inline std::atomic<bool> enabled{false};

struct Status {
    bool available = false;             // a replay runs that can be directed
    int sample = 0, length = 0;
    int speed = normal_speed;
    bool paused = false, seeking = false;
    int car = 0, cars = 1;
    size_t keyframes = 0, bytes = 0;
    double touched = 0;                 // steady clock, of the last wish
};
Status status();                        // any thread

// Game thread: what was asked, taken by src/game_replay_director.cpp.
struct Asked {
    int speed = normal_speed;
    bool paused = false;
    int steps = 0, cars = 0;
    bool seeks = false;
    int to = 0;
};
Asked take();
void publish(const Status& status);     // speed, pause and time stay as they were asked
void reset();                           // a new replay begins: full speed, playing
}
