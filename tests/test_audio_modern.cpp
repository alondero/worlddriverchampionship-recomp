// The port's own mixer: synthetic sound in, samples measured. No device, no ROM.
#include "audio.h"
#include "audio_config.h"
#include "audio_files.h"
#include "audio_mixer_modern.h"
#include "audio_packs.h"
#include "audio_space.h"
#include <SDL.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <numbers>
#include <random>
#include <stdexcept>
#include <thread>

using namespace wdc::audio;
namespace packs = wdc::audio_packs;
namespace fs = std::filesystem;
namespace {
void require(bool condition, const std::string& message) { if (!condition) throw std::runtime_error(message); }
constexpr double tau = 2 * std::numbers::pi;

Sound tone(double hertz, double seconds, double rate = 22000, double amplitude = 8000, int channels = 1) {
    auto clip = std::make_shared<Clip>();
    clip->rate = rate;
    clip->channels = channels;
    for (size_t i = 0; i < size_t(seconds * rate); ++i)
        for (int c = 0; c < channels; ++c) clip->samples.push_back(int16_t(std::lround(std::sin(tau * hertz * double(i) / rate) * amplitude)));
    return clip;
}
std::vector<float> rendered(Mixer& mixer, double seconds) {
    std::vector<float> out;
    for (size_t left = size_t(seconds * mixer_rate); left;) {
        const size_t frames = std::min<size_t>(left, 959); // no round number, as in the game
        out.resize(out.size() + frames * 2);
        mixer.render(out.data() + out.size() - frames * 2, frames);
        left -= frames;
    }
    return out;
}
double rms(const std::vector<float>& sound, size_t from = 0) {
    double sum = 0;
    for (size_t i = from; i < sound.size(); ++i) sum += double(sound[i]) * sound[i];
    return std::sqrt(sum / double(sound.size() - from));
}
// The strength of one frequency in the left side (Goertzel's filter).
double energy(const std::vector<float>& sound, double hertz) {
    const size_t frames = sound.size() / 2;
    const double turn = 2 * std::cos(tau * hertz / mixer_rate);
    double last = 0, second_last = 0;
    for (size_t i = 0; i < frames; ++i) {
        const double next = sound[i * 2] + turn * last - second_last;
        second_last = last;
        last = next;
    }
    return std::sqrt(std::max(last * last + second_last * second_last - turn * last * second_last, 0.0)) / double(frames);
}
double loudest_pitch(const std::vector<float>& sound) {
    double best = 0, at = 0;
    for (double hertz = 50; hertz < 2000; hertz += 0.5)
        if (const double e = energy(sound, hertz); e > best) best = e, at = hertz;
    return at;
}
// The check of docs/reference/audio.md: two opposite steps above 800 s16 units
// and six times what is around them.
size_t clicks(const std::vector<float>& sound) {
    size_t found = 0;
    constexpr size_t around = 16;
    for (size_t side = 0; side < 2; ++side) {
        const auto step = [&](size_t i) { return (double(sound[(i + 1) * 2 + side]) - sound[i * 2 + side]) * 32768; };
        for (size_t i = around; i + around + 2 < sound.size() / 2; ++i) {
            const double a = step(i), b = step(i + 1);
            if (a * b >= 0 || std::min(std::fabs(a), std::fabs(b)) <= 800) continue;
            double sum = 0;
            for (size_t j = i - around; j < i + around + 2; ++j) if (j != i && j != i + 1) sum += step(j) * step(j);
            if (std::min(std::fabs(a), std::fabs(b)) > 6 * std::sqrt(sum / (around * 2))) ++found;
        }
    }
    return found;
}
std::string digits(double value) { return std::to_string(value); }

// Coded by hand here with the reference's formula, in doubles and the other way
// round: the encoder keeps what a decoder must arrive at.
void decoder() {
    std::array<uint8_t, coding_table_bytes> table{};
    constexpr int coefficients[4][2]{{0, 0}, {-1557, 2909}, {-963, 2900}, {-2048, 4000}};
    for (size_t p = 0; p < 4; ++p)
        for (size_t c = 0; c < 2; ++c) {
            table[p * 32 + c * 16] = uint8_t(coefficients[p][c] >> 8);
            table[p * 32 + c * 16 + 1] = uint8_t(coefficients[p][c]);
        }
    std::mt19937 random(164);
    std::vector<uint8_t> coded;
    std::vector<int> golden;
    double older = 0, old = 0;
    for (int frame = 0; frame < 400; ++frame) {
        const int shift = int(random() % 12), predictor = int(random() % 3);
        coded.push_back(uint8_t(shift << 4 | predictor));
        for (int i = 0; i < 16; ++i) {
            const int residual = int(random() % 16) - 8;
            if (i % 2 == 0) coded.push_back(uint8_t((residual & 15) << 4));
            else coded.back() |= uint8_t(residual & 15);
            const double exact = (coefficients[predictor][0] * older + coefficients[predictor][1] * old) / 2048 + residual * std::pow(2.0, shift);
            older = old;
            old = std::clamp(std::floor(exact), -32768.0, 32767.0);
            golden.push_back(int(old));
        }
    }
    const auto samples = decode(coded, table, golden.size());
    require(samples.size() == golden.size(), "the decoder lost samples");
    for (size_t i = 0; i < golden.size(); ++i) require(std::abs(samples[i] - golden[i]) <= 1, "the decoder is off at " + std::to_string(i));
    require(decode(coded, table, 37).size() == 37 && decode({coded.data(), 17}, table, 64).size() == 16, "the decoder reads past its data");
    require(decode(coded, std::span(table).first(10), 64).empty(), "the decoder took a short table");
}
void between_samples() {
    // 9 kHz at 22 kHz leaves an image at 13 kHz, which twice the samples must not have.
    const auto slow = tone(9000, 1);
    const auto image = [&](Sound sound) {
        Mixer mixer;
        mixer.play(1, std::move(sound), {}, {1, 1});
        const auto heard = rendered(mixer, 0.9);
        return energy(heard, 13000) / energy(heard, 9000);
    };
    const double plain = image(slow), better = image(std::make_shared<const Clip>(oversampled(slow->samples, slow->rate, false)));
    std::printf("image of 9 kHz: %.3f, oversampled %.3f\n", plain, better);
    require(better < 0.04 && better < plain * 0.15, "the oversampled sound keeps its image");
    // A loop has no seam.
    const auto loop = tone(440, 1.0 / 4.4, 22000); // a hundred whole waves
    Mixer looping;
    looping.play(1, std::make_shared<const Clip>(oversampled(loop->samples, loop->rate, true)), {.loops = true}, {1, 1});
    const auto turns = rendered(looping, 2);
    for (size_t i = 200; i + 2 < turns.size(); i += 2)
        require(std::fabs(turns[i + 2] - turns[i]) < 0.02f, "a loop clicks at its seam");
}
void every_voice_counts() {
    Mixer all;
    const auto setup = [](Mixer& mixer, int without) {
        for (int i = 0; i < 6; ++i) if (i != without) mixer.play(100 + uint64_t(i), tone(300 + 40 * i, 1, 22000, 3000), {Bus::Music, true}, {0.2f, 0.2f});
        for (int i = 0; i < 16; ++i)
            if (i + 6 != without) mixer.play(uint64_t(i), tone(900 + 70 * i, 1, 22000, 3000), {i < 8 ? Bus::Engine : Bus::Effects, true}, {0.1f, 0.1f});
    };
    setup(all, -1);
    const auto together = rendered(all, 0.5);
    require(all.voices() == 22 && all.dropped() == 0, "a voice was dropped");
    for (int voice = 0; voice < 22; ++voice) {
        Mixer rest;
        setup(rest, voice);
        auto other = rendered(rest, 0.5);
        for (size_t i = 0; i < other.size(); ++i) other[i] = together[i] - other[i];
        require(rms(other, 9600) > 0.003, "voice " + std::to_string(voice) + " is not heard");
    }
    // Beyond its limit a mixer keeps the loops and never grows.
    for (uint64_t i = 0; i < 300; ++i) all.play(1000 + i, tone(500, 1), {}, {0.01f, 0.01f});
    require(all.voices() <= Mixer::most_voices * 2 && all.dropped() > 0, "the mixer has no limit");
    for (uint64_t i = 0; i < 16; ++i) require(all.playing(i), "a quiet sound took the voice of an engine");
    // A volume that is no number counts as silence here too, and takes no voice.
    Mixer full;
    for (uint64_t i = 0; i < Mixer::most_voices; ++i) full.play(i, tone(500, 1), {}, {0.01f, 0.01f});
    for (const float wrong : {std::numeric_limits<float>::quiet_NaN(), -5.0f}) full.play(1000, tone(500, 1), {}, {wrong, 0.0f});
    require(!full.playing(1000) && full.playing(0), "a sound without a volume took a voice");
}
void integrity() {
    Mixer mixer;
    std::mt19937 random(7);
    mixer.configure({Engine::Modern, 100, 100, 100, 100});
    for (uint64_t i = 0; i < 12; ++i) {
        const auto clip = tone(110.0 * double(i + 1), 1, 22000, 14000); // whole waves, so the loops have no seam of their own
        mixer.play(i, std::make_shared<const Clip>(oversampled(clip->samples, clip->rate, true)), {Bus::Engine, true}, {0.4f, 0.4f});
    }
    std::vector<float> sound;
    for (int step = 0; step < 20 * 30; ++step) {
        const double at = step / 30.0;
        Listener listener{.left = {0, 1, 0}};
        for (uint64_t i = 0; i < 12; ++i) { // cars that pass at 80 m/s
            const double along = std::fmod(at * 80 + double(i) * 31, 200) - 100;
            const auto heard = hear(listener, {{float(along), i % 2 ? 3.0f : -3.0f, 0}, {80 / 30.0f, 0, 0}, 0.9f}, 1 / 30.0f);
            mixer.set(i, {heard.left, heard.right, (0.6f + 0.1f * float(i % 5)) * heard.doppler, 0.5f});
        }
        if (step % 7 == 0) mixer.play(50 + random() % 4, tone(200 + random() % 900, 0.3, 22000, 12000), {}, {0.6f, 0.6f});
        if (step % 90 == 0) mixer.set_room(step % 180 ? Room{2.2f, 0.45f} : Room{});
        if (step % 50 == 0) mixer.configure({Engine::Modern, int(random() % 101), 100, int(random() % 101), 100});
        sound.resize(sound.size() + 3200);
        mixer.render(sound.data() + sound.size() - 3200, 1600);
    }
    float peak = 0;
    for (const float sample : sound) {
        require(std::isfinite(sample), "the mix has a sample that is no number");
        peak = std::max(peak, std::fabs(sample));
    }
    const auto found = clicks(sound);
    std::printf("20 s: peak %.3f, rms %.3f, clicks %zu\n", peak, rms(sound), found);
    require(peak <= 1 && peak > 0.3f, "the limiter lets through " + digits(peak));
    require(found == 0, std::to_string(found) + " clicks");
    auto broken = sound; // the detector itself works
    broken[200000] += 0.5f;
    require(clicks(broken) >= 1, "the click detector is deaf");
    // Values that are no numbers, and a speed that no sound has.
    mixer.set(0, {NAN, INFINITY, NAN, NAN});
    for (const float sample : rendered(mixer, 0.2)) require(std::isfinite(sample), "a bad volume reached the mix");
}
void volumes() {
    const auto level = [](Choices choices, Bus bus) {
        Mixer mixer;
        mixer.configure(choices);
        mixer.play(1, tone(440, 1), {bus, true}, {0.8f, 0.8f});
        return rms(rendered(mixer, 0.5), 9600);
    };
    const double full = level({}, Bus::Music);
    require(level({.master = 0}, Bus::Music) == 0, "silence is not silent");
    const double half = 20 * std::log10(level({.master = 50}, Bus::Music) / full);
    require(std::fabs(half + 6.02) < 0.2, "half the volume is " + digits(half) + " dB");
    for (const Bus bus : {Bus::Music, Bus::Engine, Bus::Effects}) {
        Choices choices{.music = bus == Bus::Music ? 0 : 100, .engines = bus == Bus::Engine ? 0 : 100, .effects = bus == Bus::Effects ? 0 : 100};
        for (const Bus heard : {Bus::Music, Bus::Engine, Bus::Effects})
            require((level(choices, heard) == 0) == (heard == bus), "a volume works on the wrong sounds");
    }
    // A change while it plays ends in exact silence too, without a click.
    Mixer mixer;
    mixer.play(1, tone(440, 1), {Bus::Music, true}, {1, 1});
    auto sound = rendered(mixer, 0.5);
    mixer.configure({.master = 0});
    const auto after = rendered(mixer, 0.5);
    require(rms(after, 24000) == 0, "the sound does not fade to silence");
    sound.insert(sound.end(), after.begin(), after.end());
    require(clicks(sound) == 0, "the volume clicks");

    require(normalize({Engine(9), 200, -1, 50, 50}) == Choices{Engine::Original, 100, 0, 50, 50}, "wrong choices are kept");
    configure({Engine::Modern, 10, 20, 30, 40});
    require(chosen() == Choices{Engine::Modern, 10, 20, 30, 40}, "the choices do not arrive");
    require(scaled(-10000, Bus::Engine) == -3000 && scaled(10000, Bus::Music) == 2000 && scaled(10000, Bus::Effects) == 4000, "the ROM's voices scale wrongly");
    configure({});
    require(scaled(-32768, Bus::Engine) == -32768, "full volume changes the ROM's voices");
}
void space() {
    Listener listener{.left = {0, 1, 0}};
    const auto at = [&](Point3 place, Point3 moved = {}) { return hear(listener, {place, moved, 0.5f}, 1 / 30.0f); };
    const auto left = at({0, 20, 0}), right = at({0, -20, 0}), ahead = at({20, 0, 0});
    require(left.left > left.right * 5 && left.right > 0 && right.right > right.left * 5, "the sides are wrong");
    require(std::fabs(ahead.left - ahead.right) < 1e-5f && std::fabs(ahead.left - 0.5f * 0.96f) < 1e-4f, "the distance is wrong");
    require(!at({100.5f, 0, 0}).audible && at({99, 0, 0}).left < 0.02f, "the range is wrong");
    require(std::fabs(at({50, 0, 0}, {-34.3f / 30, 0, 0}).doppler - 1 / 0.9f) < 1e-3f, "the Doppler shift is wrong");
    require(at({50, 0, 0}, {-20, 0, 0}).doppler == 3.0f && at({50, 0, 0}, {2000, 0, 0}).doppler == 0.1875f, "the Doppler shift has no limits");
    listener.cut = true;
    require(at({50, 0, 0}, {-2, 0, 0}).doppler == 1, "a camera cut shifts the pitch");
    listener = {.left = {0, 1, 0}, .in_car = true, .stereo = false};
    require(at({0, 20, 0}).left == at({0, 20, 0}).right, "mono has sides");
    // The reverb rings after its sound, and is silent in the open.
    for (const bool tunnel : {true, false}) {
        Mixer mixer;
        if (tunnel) mixer.set_room({2, 0.5f});
        rendered(mixer, 0.6);
        mixer.play(1, tone(500, 0.3), {}, {0.5f, 0.5f, 1, 1});
        rendered(mixer, 0.35);
        const double after = rms(rendered(mixer, 0.3));
        require(tunnel ? after > 0.0005 && after < 0.2 : after == 0, "the echo is " + digits(after));
        if (tunnel) require(rms(rendered(mixer, 4), 3 * 96000) < 0.0001, "the echo never ends");
    }
}

void little(std::ofstream& out, uint32_t value, int bytes) { for (int i = 0; i < bytes; ++i) out.put(char(value >> i * 8)); }
void write_wav(const fs::path& file, const Clip& clip) {
    fs::create_directories(file.parent_path());
    std::ofstream out(file, std::ios::binary);
    const auto bytes = uint32_t(clip.samples.size() * 2), rate = uint32_t(clip.rate), channels = uint32_t(clip.channels);
    out << "RIFF"; little(out, 36 + bytes, 4); out << "WAVEfmt "; little(out, 16, 4); little(out, 1, 2); little(out, channels, 2);
    little(out, rate, 4); little(out, rate * channels * 2, 4); little(out, channels * 2, 2); little(out, 16, 2); out << "data"; little(out, bytes, 4);
    for (const int16_t sample : clip.samples) little(out, uint16_t(sample), 2);
}
void write_text(const fs::path& file, const std::string& text) {
    fs::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary) << text;
}
template <typename Test> void wait_for(Test test, const char* what) {
    for (int i = 0; i < 1000 && !test(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
    require(test(), std::string("waited in vain for ") + what);
}
void pack_files(const fs::path& scratch, const fs::path& fixtures) {
    std::string problem;
    for (const char* name : {"sine-440.ogg", "sine-440.flac"}) {
        const auto sound = read_file(fixtures / name, problem);
        require(sound && sound->rate == 32000 && std::abs(int(sound->frames()) - 32000) < 2100, std::string(name) + " " + problem);
        Mixer mixer;
        mixer.play(1, sound, {Bus::Music, true}, {1, 1});
        require(std::fabs(loudest_pitch(rendered(mixer, 0.9)) - 440) <= 2, std::string(name) + " has another pitch");
    }
    const auto folder = scratch / "audio-packs", good = folder / "Good";
    write_wav(good / "music/0.wav", *tone(440, 2, 44100, 12000, 2));
    write_text(good / "music/3.ogg", "OggS this is not one, whatever it says");
    write_wav(good / "low.wav", *tone(100, 0.5));
    write_wav(good / "high.wav", *tone(200, 0.5));
    write_text(good / "pack.json", R"({"music":{"5":"music/0.wav"},"engines":{
        "default":{"loops":[{"file":"high.wav","rpm":8000},{"file":"low.wav","rpm":2000}],"shift_up":"high.wav"},
        "gt2":{"loops":[{"file":"low.wav","rpm":2000,"load":"on"},{"file":"high.wav","rpm":2000,"load":"off"}],"turbo":{"file":"high.wav","rpm":6000}},
        "12":{"volume":0.5,"loops":[{"file":"low.wav","rpm":3000}]}}})");
    write_text(folder / "Outside/pack.json", R"({"music":{"0":"../Good/low.wav"}})");
    write_text(folder / "Broken/pack.json", "{");
    write_text(folder / "Wrong/pack.json", R"({"engines":{"default":{"loops":[{"file":"none.wav","rpm":2000}]}}})");
    write_text(folder / "Strange/pack.json", R"({"engines":{"40":{}}})");
    fs::create_directories(folder / "Empty");
    const auto found = packs::scan(folder);
    require(found.size() == 6, "not all packs were found");
    for (const auto& pack : found) require(pack.problem.empty() == (pack.name == "Good"), pack.name + ": " + pack.problem);

    packs::open(scratch);
    require(packs::selected().empty() && !packs::replaces(0), "a pack plays that nobody chose");
    packs::select("Good");
    require(packs::replaces(0) && packs::replaces(5) && packs::replaces(3) && !packs::replaces(1), "the songs of a pack are wrong");
    wait_for([] { return packs::music(0) != nullptr; }, "a song");
    Mixer mixer;
    mixer.play(1, packs::music(0), {Bus::Music, true}, {0.5f, 0.5f});
    const double pitch = loudest_pitch(rendered(mixer, 1));
    std::printf("song 0 of the pack: %.1f Hz\n", pitch);
    require(std::fabs(pitch - 440) <= 2, "the song has another pitch");
    packs::music(3);
    wait_for([] { return !packs::replaces(3); }, "the damaged song to be given up");
    require(!packs::problem().empty(), "a damaged song is not reported");
    wait_for([] { return packs::engines() != nullptr; }, "the engines");
    const auto engines = packs::engines();
    require(packs::engine_for(*engines, 12, true)->volume == 0.5f && packs::engine_for(*engines, 3, true)->turbo &&
        packs::engine_for(*engines, 20, false)->shift_up_sound, "a car has the wrong engine");

    const auto& bands = packs::engine_for(*engines, 20, false)->loops;
    const auto middle = packs::blend(bands, 4000, 1), slow = packs::blend(bands, 1000, 1);
    require(middle.size() == 2 && std::fabs(middle[0].gain - middle[1].gain) < 1e-3f && std::fabs(middle[0].gain - std::sqrt(0.5f)) < 1e-3f &&
        middle[0].speed == 2 && middle[1].speed == 0.5f, "two bands do not cross at their middle");
    require(slow.size() == 1 && slow[0].band == 0 && slow[0].speed == 0.5f, "below the first band is another");
    const auto& loaded = packs::engine_for(*engines, 3, true)->loops;
    require(packs::blend(loaded, 2000, 1).size() == 1 && packs::blend(loaded, 2000, 0.5f).size() == 2 && packs::blend(loaded, NAN, 1).empty(), "the load is not heard");

    packs::open(scratch); // as the next start does
    require(packs::selected() == "Good", "the choice was not kept");
    packs::select("");
    require(!packs::replaces(0) && !packs::engines(), "a pack still plays");
}

// The device: what the SDL stand-in was asked for and given.
SDL_AudioSpec opened{};
std::vector<uint8_t> given;
void device() {
    set_frequency(22000);
    use_modern_mixer(true);
    std::vector<float> block(960, 0.25f);
    std::vector<int16_t> guest(960, 1000);
    for (int i = 0; i < 20; ++i) {
        queue_mixed(block.data(), 480);
        queue_samples(guest.data(), guest.size()); // BOSS's own mix is not heard now
        pump();
    }
    require(opened.freq == 48000 && opened.format == AUDIO_F32SYS && opened.channels == 2, "the device is not 48000 Hz float stereo");
    float first;
    std::memcpy(&first, given.data(), 4);
    require(given.size() == 20 * 960 * 4 && first == 0.25f, "the mix did not arrive as it was");
    require(frames_remaining() == 20 * 480, "the queue counts wrongly");
    use_modern_mixer(false);
    pump();
    require(opened.freq == 22000 && opened.format == AUDIO_S16SYS, "the original mix has another device");
    given.clear();
    configure({.master = 50});
    queue_mixed(block.data(), 480);
    queue_samples(guest.data(), guest.size());
    pump();
    int16_t sample;
    std::memcpy(&sample, given.data(), 2);
    require(given.size() == 960 * 2 && sample == 500, "the original mix ignores the volume");
    configure({});
}
}
SDL_AudioDeviceID SDL_OpenAudioDevice(const char*, int, const SDL_AudioSpec* spec, SDL_AudioSpec* obtained, int) {
    opened = *spec;
    *obtained = *spec;
    return 1;
}
void SDL_CloseAudioDevice(SDL_AudioDeviceID) { given.clear(); }
void SDL_PauseAudioDevice(SDL_AudioDeviceID, int) {}
void SDL_ClearQueuedAudio(SDL_AudioDeviceID) { given.clear(); }
const char* SDL_GetError() { return ""; }
int SDL_QueueAudio(SDL_AudioDeviceID, const void* samples, uint32_t bytes) {
    given.insert(given.end(), static_cast<const uint8_t*>(samples), static_cast<const uint8_t*>(samples) + bytes);
    return 0;
}
uint32_t SDL_GetQueuedAudioSize(SDL_AudioDeviceID) { return uint32_t(given.size()); }
uint64_t SDL_GetTicks64() { return 0; }

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const fs::path scratch = argv[1];
    try {
        fs::remove_all(scratch);
        fs::create_directories(scratch);
        decoder();
        between_samples();
        every_voice_counts();
        integrity();
        volumes();
        space();
        pack_files(scratch, argv[2]);
        device();
        fs::remove_all(scratch);
        std::puts("modern audio tests passed");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
