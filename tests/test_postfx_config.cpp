#undef NDEBUG
#include "graphics_config.h"
#include "postfx_config.h"
#include <cassert>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>

using namespace wdc::postfx;

namespace {
constexpr float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
Scene at(float speed, int weather = 0) { return {true, false, speed, weather}; }
Choices with(Preset preset) { Choices c; c.preset = preset; return c; }

void presets() {
    const Choices off = resolve(with(Preset::Off)), balanced = resolve(with(Preset::Balanced)), cinematic = resolve(with(Preset::Cinematic));
    assert(!off.bloom && !off.motion_blur && !off.grading && !off.sharpening && !off.vignette && off.tone_mapping == ToneMapping::Original);
    assert(balanced.bloom > 0 && balanced.tone_mapping == ToneMapping::Aces);
    for (const auto part : {&Choices::bloom, &Choices::motion_blur, &Choices::grading, &Choices::sharpening, &Choices::vignette})
        assert(cinematic.*part > balanced.*part);
    // Only Custom uses the player's own numbers, within their limits.
    Choices own{Preset::Custom, 400, ToneMapping(9), -3, 10, 20, 30};
    assert(resolve(own) == (Choices{Preset::Custom, 100, ToneMapping::Aces, 0, 10, 20, 30}));
    own.preset = Preset::Balanced;
    assert(resolve(own) == balanced);
    own.preset = Preset(77);
    assert(resolve(own) == off);
}

void speed_ramp() {
    for (const float speed : {0.0f, 10.0f, blur_from, -50.0f, nan, inf, -inf}) assert(blur_share(at(speed)) == 0.0f);
    Scene paused = at(80), menu = at(80);
    paused.held = true;
    menu.race = false;
    assert(blur_share(paused) == 0.0f && blur_share(menu) == 0.0f);
    float before = 0;
    for (float speed = blur_from + 0.5f; speed < 120; speed += 0.5f) {
        const float share = blur_share(at(speed));
        assert(share >= before && share <= 1 && share - before < 0.02f && share > 0);
        before = share;
    }
    assert(blur_share(at(blur_full)) == 1.0f);
}

// The compiler may fuse a multiplication and an addition in one copy of pack() and
// not in the other, so the last bits of a number can differ.
bool alike(const Constants& a, const Constants& b) {
    float x[sizeof(Constants) / 4], y[sizeof(Constants) / 4];
    std::memcpy(x, &a, sizeof a);
    std::memcpy(y, &b, sizeof b);
    for (size_t i = 0; i < std::size(x); ++i)
        if (std::memcmp(&x[i], &y[i], 4) != 0 && !(std::abs(x[i] - y[i]) <= 1e-6f * std::abs(y[i]))) return false;
    return true;
}

void packing() {
    Constants c;
    for (const Scene& scene : {at(50), Scene{}}) assert(!pack(with(Preset::Off), scene, 1920, 1080, c) && c.bloom == 0 && c.dither == 0);
    assert(!pack(with(Preset::Cinematic), Scene{false, false, 90, 2}, 1920, 1080, c));
    assert(!pack(with(Preset::Cinematic), at(50), 0, 1080, c) && !pack(with(Preset::Cinematic), at(50), 1920, 0, c));
    assert(!pack({Preset::Custom, 0, ToneMapping::Original, 0, 0, 0, 0}, at(90), 1920, 1080, c)); // nothing to do
    assert(!pack({Preset::Custom, 0, ToneMapping::Original, 100, 0, 0, 0}, at(20), 1920, 1080, c)); // too slow to blur
    assert(pack({Preset::Custom, 0, ToneMapping::Original, 100, 0, 0, 0}, at(90), 1920, 1080, c) && c.blur > 0 && c.white == 1 && c.dither == 0);

    assert(pack(with(Preset::Cinematic), at(90, 2), 1920, 1080, c));
    assert(c.texel[0] == 1.0f / 1920 && c.texel[1] == 1.0f / 1080 && c.tone_mapping == uint32_t(ToneMapping::Agx) && c.white == 4);
    Constants day;
    assert(pack(with(Preset::Cinematic), at(90, 0), 1920, 1080, day));
    assert(c.bloom > day.bloom && c.threshold < day.threshold && c.shadows[2] > day.shadows[2]); // night
    for (const int weather : {-5, 6, 1000000}) {
        Constants odd;
        assert(pack(with(Preset::Cinematic), at(90, weather), 1920, 1080, odd) && alike(odd, day));
    }
    Scene panel = at(90);
    panel.panel = {0.1f, 0, 0.9f, nan};
    assert(pack(with(Preset::Cinematic), panel, 1920, 1080, c) && c.panel[0] == 0.1f && c.panel[2] == 0.9f && c.panel[3] == 0);
    Constants unknown_speed;
    assert(pack(with(Preset::Cinematic), at(nan, 2), 1920, 1080, unknown_speed) && unknown_speed.blur == 0);

    for (const float bad : {nan, inf, -inf, -1e30f, 1e30f}) {
        Constants wild;
        float words[sizeof(Constants) / 4];
        for (float& word : words) word = bad;
        std::memcpy(&wild, words, sizeof wild);
        const Constants safe = guarded(wild);
        std::memcpy(words, &safe, sizeof safe);
        for (size_t i = 0; i < std::size(words); ++i) {
            const bool place = i == offsetof(Constants, focus) / 4 || i == offsetof(Constants, focus) / 4 + 1; // may be beside the picture
            if (i == offsetof(Constants, unused) / 4) continue;
            assert(i == offsetof(Constants, tone_mapping) / 4 ? safe.tone_mapping <= 2 : std::isfinite(words[i]) && words[i] >= (place ? -4 : 0) && words[i] <= 16);
        }
    }

    // A photographer's choices, over nothing and over the effects.
    const Constants nothing;
    Constants photo;
    assert(!add({}, photo) && !std::memcmp(&photo, &nothing, sizeof photo));
    assert(add({-1, 1.2f, 0.3f, 1, {0.2f, 0.6f, 0.1f}}, photo) && photo.exposure == 0.5f && photo.contrast == 1.2f && photo.vignette == 0.3f);
    assert(photo.defocus > 0.01f && photo.focus[0] == 0.2f && photo.focus[1] == 0.6f && photo.focus_size == 0.1f && photo.white == 1);
    assert(pack(with(Preset::Cinematic), at(90), 1920, 1080, c));
    const float vignette = c.vignette;
    assert(add({0, 1, 1, 0, {}}, c) && c.vignette == 1 && vignette < 1 && c.exposure == 1 && c.bloom > 0);
    assert(add({nan, 1, 0, 0, {nan, inf, nan}}, photo) && photo.exposure == 1 && photo.focus[0] == 0.5f && photo.focus_size == 1);
}

void persistence() {
    namespace graphics = wdc::graphics;
    const auto file = std::filesystem::temp_directory_path() /
        ("wdc-postfx-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".json");
    assert(graphics::Settings{}.post.preset == Preset::Off);
    graphics::load(file);
    graphics::Settings s;
    s.post = {Preset::Custom, 5, ToneMapping::Agx, 15, 20, 25, 30};
    assert(graphics::apply(s));
    graphics::load(file);
    assert(graphics::snapshot().post == s.post);
    // Text, as a launcher writes it, and values that are out of range.
    std::ofstream(file, std::ios::trunc) << R"({"version":2,"post_processing":"2","bloom_intensity":900,"tone_mapping":7,"motion_blur_strength":-4})";
    graphics::load(file);
    const Choices read = graphics::snapshot().post;
    assert(read.preset == Preset::Cinematic && read.bloom == 100 && read.tone_mapping == ToneMapping::Aces && read.motion_blur == 0);
    assert(read.grading == Choices{}.grading);
    std::filesystem::remove(file);
}
}

int main() {
    presets();
    speed_ramp();
    packing();
    persistence();
    std::cout << "picture effect settings passed\n";
}
