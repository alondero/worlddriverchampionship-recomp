// Keyframes, speeds and wishes of the replay director, without the game.
#include "replay_director.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

using namespace wdc::director;
namespace {
void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
std::vector<uint8_t> image_of(int sample) {
    std::vector<uint8_t> image(5 * Keyframes::page + 100, 7);
    image[size_t(sample) % image.size()] = uint8_t(sample);
    image.back() = uint8_t(sample * 3);
    return image;
}

void keeps_and_evicts() {
    Keyframes k(4);
    require(k.empty() && k.nearest(100) == -1, "something out of nothing");
    for (const int sample : {10, 160, 310, 460}) k.add(sample, image_of(sample));
    require(k.size() == 4 && k.nearest(9) == -1 && k.nearest(10) == 10 && k.nearest(309) == 160 && k.nearest(310) == 310 && k.nearest(9999) == 460, "another keyframe is nearest");
    k.add(310, image_of(1));
    k.add(5, image_of(5));
    require(k.size() == 4 && k.nearest(9) == -1, "takes a moment twice, or one before the first");
    k.add(610, image_of(610));
    require(k.size() == 4 && k.nearest(200) == 10 && k.oldest_recent() == 310, "does not drop the oldest but the first");
    std::vector<uint8_t> image, extra;
    for (const int sample : {10, 310, 460, 610}) require(k.restore(sample, image, extra) && image == image_of(sample), "another image comes back");
    require(!k.restore(160, image, extra), "a dropped one comes back");
    k.add(500, image_of(500), std::vector<uint8_t>{1, 2, 3}); // in between, after going back: then 310 goes
    require(k.nearest(600) == 500 && k.restore(500, image, extra) && image == image_of(500) && extra == std::vector<uint8_t>{1, 2, 3}, "what belongs to a moment is lost");
    k.add(700, std::vector<uint8_t>(3));
    require(k.nearest(700) == 610, "takes an image of another size");
    k.clear();
    require(k.empty(), "does not forget");
}

// A machine whose every word depends on all steps before, run for 300 steps with
// a keyframe every 60; then back to 120 and on to 300 again.
struct Machine {
    std::vector<uint8_t> ram = std::vector<uint8_t>(1 << 20);
    void step(int input) {
        uint64_t x;
        std::memcpy(&x, ram.data(), 8);
        for (int i = 0; i < 500; ++i) {
            x = x * 6364136223846793005u + uint64_t(input) + 1442695040888963407u;
            ram[8 + (x >> 40) % (ram.size() - 8)] ^= uint8_t(x >> 32);
        }
        std::memcpy(ram.data(), &x, 8);
    }
    uint64_t sum() const {
        uint64_t h = 14695981039346656037u;
        for (const uint8_t b : ram) h = (h ^ b) * 1099511628211u;
        return h;
    }
};
void rewinds_exactly() {
    Machine m;
    Keyframes k;
    const auto input = [](int step) { return step * step % 17; };
    std::vector<uint64_t> sums;
    for (int step = 0; step < 300; ++step) {
        if (step % 60 == 0) k.add(step, m.ram);
        m.step(input(step));
        sums.push_back(m.sum());
    }
    std::vector<uint8_t> extra;
    require(k.nearest(120) == 120 && k.restore(120, m.ram, extra) && m.sum() == sums[119], "step 120 is another");
    for (int step = 120; step < 300; ++step) {
        m.step(input(step));
        require(m.sum() == sums[size_t(step)], "step " + std::to_string(step) + " differs the second time");
    }
    require(k.bytes() < 5 * m.ram.size(), "keyframes are not packed");
}

void keeps_time() {
    for (const double speed : speeds)
        for (const double rate : {1.0, 0.5, 0.25, 30 / 144.0}) {
            Playhead p;
            unsigned steps = 0;
            double at = 0;
            const int pictures = int(600 / rate);
            for (int i = 1; i <= pictures; ++i) {
                const auto s = p.advance(rate, speed);
                steps += s.samples;
                require(s.shown > 0 && s.shown <= 1, "shows no moment of a sample");
                const double now = double(steps) - 1 + s.shown;
                require(std::fabs(now - i * rate * speed) < 1e-5, "the picture is at another moment");
                require(now > at - 1e-9, "goes back");
                at = now;
            }
            require(steps == unsigned(std::ceil(pictures * rate * speed - 1e-6)), "another number of steps");
        }
    // Four times at 30 pictures a second: four steps for each.
    Playhead p;
    for (int i = 0; i < 10; ++i) require(p.advance(1, 4).samples == 4, "fast motion is uneven");
    p.advance(0.3, 1);
    p.land();
    const auto s = p.advance(1, 1);
    require(s.samples == 1 && s.shown == 1, "does not land on a sample");
}

void reads_lengths() {
    // One player: two tracks; the first holds one value 5 samples, the other 3 different ones, then 2 same.
    const std::vector<uint8_t> stream{0, 0, 0, 12, 4, 0x11, 0xFD, 1, 2, 3, 1, 9, 0, 0};
    require(recording_length(stream, 1) == 5, "another length " + std::to_string(recording_length(stream, 1)));
    require(recording_length(stream, 0) == 0 && recording_length({}, 1) == 0 && recording_length(std::vector<uint8_t>{0xFF, 0xFF, 0xFF, 0xFF, 1}, 3) == 0, "a length out of nothing");
}

void takes_wishes() {
    ask(Wish::PlayOrPause);
    seek(10);
    Asked a = take();
    require(!a.paused && !a.seeks, "takes wishes without a replay");
    Status s;
    s.available = true;
    s.sample = 100;
    s.length = 1000;
    publish(s);
    for (int i = 0; i < 9; ++i) ask(Wish::Faster);
    require(take().speed == 5, "faster than 4x");
    for (int i = 0; i < 5; ++i) ask(Wish::Slower);
    require(take().speed == 0 && !status().paused, "slower is not 0.1x");
    ask(Wish::Slower);
    require(take().paused, "slower than 0.1x is no pause");
    ask(Wish::Faster);
    a = take();
    require(!a.paused && a.speed == 0, "faster does not go on");
    ask(Wish::StepOn);
    ask(Wish::StepOn);
    a = take();
    require(a.paused && a.steps == 2 && take().steps == 0, "single steps are lost");
    ask(Wish::StepBack);
    ask(Wish::StepBack);
    a = take();
    require(a.seeks && a.to == 98 && !take().seeks, "two steps back are not two");
    skip(-5000);
    require(take().to == 0, "goes before the start");
    seek(5000);
    skip(-150);
    require(take().to == 849, "skips from another place");
    ask(Wish::NextCar);
    ask(Wish::NextCar);
    ask(Wish::PreviousCar);
    require(take().cars == 1, "another car");
    set_speed(3);
    require(!take().paused && status().touched > 0, "a speed does not play");
    reset();
    require(!status().available, "does not forget");
}
}

int main() {
    try {
        keeps_and_evicts();
        rewinds_exactly();
        keeps_time();
        reads_lengths();
        takes_wishes();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    std::puts("replay director: ok");
}
