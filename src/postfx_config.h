#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// What the picture effects do, without a GPU: the player's choices, and the
// numbers that the shaders get for one picture. src/postfx.h draws them.
namespace wdc::postfx {
enum class Preset { Off, Balanced, Cinematic, Custom };
enum class ToneMapping { Original, Aces, Agx };

// As graphics.json stores them, percent unless a name says otherwise. All but
// the preset are remembered for Custom and not used by the other presets.
struct Choices {
    Preset preset = Preset::Off;
    int bloom = 35;
    ToneMapping tone_mapping = ToneMapping::Aces;
    int motion_blur = 25;
    int grading = 35;
    int sharpening = 30;
    int vignette = 15;
    bool operator==(const Choices&) const = default;
};
inline Choices normalize(Choices c) {
    if (c.preset < Preset::Off || c.preset > Preset::Custom) c.preset = Preset::Off;
    if (c.tone_mapping < ToneMapping::Original || c.tone_mapping > ToneMapping::Agx) c.tone_mapping = ToneMapping::Aces;
    for (int* share : {&c.bloom, &c.motion_blur, &c.grading, &c.sharpening, &c.vignette}) *share = std::clamp(*share, 0, 100);
    return c;
}
// The strengths that a preset stands for.
inline Choices resolve(Choices c) {
    c = normalize(c);
    switch (c.preset) {
    case Preset::Off: return {Preset::Off, 0, ToneMapping::Original, 0, 0, 0, 0};
    case Preset::Balanced: { Choices all; all.preset = c.preset; return all; }
    case Preset::Cinematic: return {c.preset, 70, ToneMapping::Agx, 60, 70, 35, 40};
    case Preset::Custom: break;
    }
    return c;
}

// What the picture shows, from src/race_telemetry.h.
struct Scene {
    bool race = false;  // a race or its replay, not a menu
    bool held = false;  // paused
    float speed = 0;    // m/s
    int weather = 0;    // the ROM's number, 0 "Day" to 5 "Morning Fog"
    // Where the ROM draws its own race panel: left, top, right, bottom as shares
    // of the picture. Its corners neither glow nor blur. Empty without it.
    std::array<float, 4> panel{};
};

// Where photo mode's car is in the picture: its middle as shares of the picture,
// and the radius around it that stays sharp, a share of the picture's height.
struct Focus { float x = 0.5f, y = 0.5f, radius = 0.25f; };
// What a photographer adds to the picture, src/photo_mode.h.
struct Photo {
    float exposure = 0;     // stops
    float contrast = 1, vignette = 0, blur = 0; // 1 and 0 change nothing; the last two up to 1
    Focus focus;
};

inline constexpr float blur_from = 35.76f, blur_full = 85.0f; // m/s; 80 and 190 mph
// The share of the motion blur at a speed: exactly 0 up to 80 mph and whenever
// nothing moves, 1 from 190 mph on.
inline float blur_share(const Scene& scene) {
    if (!scene.race || scene.held || !std::isfinite(scene.speed) || !(scene.speed > blur_from)) return 0.0f;
    const float part = std::min((scene.speed - blur_from) / (blur_full - blur_from), 1.0f);
    return part * part * (3.0f - 2.0f * part);
}

// The push constants of the shaders, see src/shaders/postfx.hlsli. All finite.
struct Constants {
    float texel[2]{};           // 1 / size of the picture that is read
    float bloom = 0;            // 0 to 8
    float threshold = 1;        // linear brightness that starts to glow
    float blur = 0;             // most length of the streaks, a share of the way to the middle
    float sharpening = 0;       // 0 to 1
    float vignette = 0;         // 0 to 1
    float white = 1;            // the linear value that the picture's white stands for
    uint32_t tone_mapping = 0;  // ToneMapping
    float saturation = 1, contrast = 1;
    float dither = 0;           // half the width of the noise that hides color steps
    float shadows[4]{1, 1, 1, 0};    // color of the dark parts
    float highlights[4]{1, 1, 1, 0}; // and of the bright ones
    float panel[4]{};           // Scene::panel
    float exposure = 1;         // factor on the light
    float defocus = 0;          // most radius of the blur around the focus, a share of the height
    float focus[2]{0.5f, 0.5f}, focus_size = 1; // Focus
    float unused = 0;
};
static_assert(sizeof(Constants) == 120); // at most 128 can be pushed

inline float finite(float value, float least, float most, float fallback) {
    return std::isfinite(value) ? std::clamp(value, least, most) : fallback;
}
// Whatever arrives, the shaders get numbers that they can work with.
inline Constants guarded(Constants c) {
    for (float& size : c.texel) size = finite(size, 0, 1, 0);
    c.bloom = finite(c.bloom, 0, 8, 0);
    c.threshold = finite(c.threshold, 0, 1, 1);
    c.blur = finite(c.blur, 0, 0.5f, 0);
    c.sharpening = finite(c.sharpening, 0, 1, 0);
    c.vignette = finite(c.vignette, 0, 1, 0);
    c.white = finite(c.white, 1, 16, 1);
    if (c.tone_mapping > uint32_t(ToneMapping::Agx)) c.tone_mapping = 0;
    c.saturation = finite(c.saturation, 0, 2, 1);
    c.contrast = finite(c.contrast, 0.5f, 2, 1);
    c.dither = finite(c.dither, 0, 0.01f, 0);
    for (int i = 0; i < 4; ++i) {
        c.shadows[i] = finite(c.shadows[i], 0, 2, 1);
        c.highlights[i] = finite(c.highlights[i], 0, 2, 1);
        c.panel[i] = finite(c.panel[i], 0, 1, 0);
    }
    c.exposure = finite(c.exposure, 0.0625f, 16, 1);
    c.defocus = finite(c.defocus, 0, 0.1f, 0);
    for (float& place : c.focus) place = finite(place, -4, 5, 0.5f);
    c.focus_size = finite(c.focus_size, 0.02f, 4, 1);
    return c;
}

// How the grading and the glow suit a time of day: golden mornings, crisp days,
// nights of cool shadows in which lamps stand out.
struct Mood {
    std::array<float, 3> shadows, highlights;
    float saturation, contrast, glow, threshold;
};
inline const Mood& mood(int weather) {
    static constexpr Mood day{{0.97f, 1.00f, 1.05f}, {1.02f, 1.01f, 0.98f}, 1.14f, 1.07f, 0.55f, 0.74f},
        night{{1.08f, 1.16f, 1.38f}, {1.04f, 1.00f, 1.00f}, 1.20f, 1.02f, 7.0f, 0.24f},
        morning{{1.00f, 0.96f, 1.04f}, {1.10f, 1.02f, 0.88f}, 1.12f, 1.05f, 1.4f, 0.60f};
    return weather == 2 || weather == 3 ? night : weather == 4 || weather == 5 ? morning : day;
}

// Adds a photographer's choices to what `pack` made, also to nothing. False when they change nothing.
inline bool add(const Photo& photo, Constants& out) {
    if (photo.exposure == 0 && photo.contrast == 1 && photo.vignette == 0 && photo.blur == 0) return false;
    out.exposure = std::exp2(photo.exposure);
    out.contrast *= photo.contrast;
    out.vignette = std::min(out.vignette + photo.vignette, 1.0f);
    out.defocus = photo.blur * 0.022f;
    out.focus[0] = photo.focus.x;
    out.focus[1] = photo.focus.y;
    out.focus_size = photo.focus.radius;
    out.dither = 0.5f / 255.0f;
    out = guarded(out);
    return true;
}

// False when this picture is to be left as the game drew it, bit for bit.
inline bool pack(const Choices& choices, const Scene& scene, uint32_t width, uint32_t height, Constants& out) {
    const Choices c = resolve(choices);
    out = {};
    if (c.preset == Preset::Off || !scene.race || width == 0 || height == 0) return false;
    const Mood& air = mood(scene.weather);
    const float grading = float(c.grading) * 0.01f;
    const auto toward = [&](float value) { return 1.0f + (value - 1.0f) * grading; };
    out.texel[0] = 1.0f / float(width);
    out.texel[1] = 1.0f / float(height);
    out.bloom = float(c.bloom) * 0.01f * air.glow;
    out.threshold = air.threshold;
    out.blur = float(c.motion_blur) * 0.01f * 0.16f * blur_share(scene);
    out.sharpening = float(c.sharpening) * 0.01f;
    out.vignette = float(c.vignette) * 0.01f;
    out.tone_mapping = uint32_t(c.tone_mapping);
    out.white = c.tone_mapping == ToneMapping::Original ? 1.0f : 4.0f;
    out.saturation = toward(air.saturation);
    out.contrast = toward(air.contrast);
    for (int i = 0; i < 3; ++i) {
        out.shadows[i] = toward(air.shadows[i]);
        out.highlights[i] = toward(air.highlights[i]);
    }
    std::copy(scene.panel.begin(), scene.panel.end(), out.panel);
    const bool repaints = c.tone_mapping != ToneMapping::Original || c.grading || c.vignette || c.bloom;
    out.dither = repaints ? 0.5f / 255.0f : 0.0f;
    out = guarded(out);
    return repaints || out.blur > 0 || out.sharpening > 0;
}
}
