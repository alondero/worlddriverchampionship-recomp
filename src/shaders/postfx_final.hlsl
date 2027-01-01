// Puts the finished picture together: streaks of speed, sharpening, glow, tone
// mapping, grading, vignette. In photo mode also exposure and a blur around the car.
#include "postfx.hlsli"

static const int Streaks = 12;
static const int Spots = 48;

float3 picture(float2 uv) { return gInput.SampleLevel(gSampler, uv, 0).rgb; }

// Contrast adaptive sharpening after AMD's FidelityFX CAS: edges that are
// strong already get less of it, and nothing leaves the range around the pixel.
float3 sharpened(float2 uv, float3 centre, float amount) {
    const float2 t = gConstants.texel;
    const float3 n = picture(uv - float2(0, t.y)), s = picture(uv + float2(0, t.y));
    const float3 w = picture(uv - float2(t.x, 0)), e = picture(uv + float2(t.x, 0));
    const float3 least = min(centre, min(min(n, s), min(w, e))), most = max(centre, max(max(n, s), max(w, e)));
    const float3 room = sqrt(saturate(min(least, 1.0f - most) / max(most, 1e-4f)));
    const float3 weight = -room * lerp(0.0f, 0.2f, amount);
    return clamp((centre + (n + s + w + e) * weight) / (1.0f + 4.0f * weight), least, most);
}

// ACES filmic curve, Krzysztof Narkowicz's fit.
float3 aces(float3 x) { return x * (2.51f * x + 0.03f) / (x * (2.43f * x + 0.59f) + 0.14f); }

// AgX, Benjamin Wrensch's fit of Troy Sobotka's curve. The result is encoded.
float3 agx(float3 c) {
    c = float3(dot(c, float3(0.842479062253094f, 0.0784335999999992f, 0.0792237451477643f)),
               dot(c, float3(0.0423282422610123f, 0.878468636469772f, 0.0791661274605434f)),
               dot(c, float3(0.0423756549057051f, 0.0784336f, 0.879142973793104f)));
    const float3 x = saturate((log2(max(c, 1e-10f)) + 12.47393f) / (4.026069f + 12.47393f));
    const float3 x2 = x * x, x4 = x2 * x2;
    c = 15.5f * x4 * x2 - 40.14f * x4 * x + 31.96f * x4 - 6.868f * x2 * x + 0.4298f * x2 + 0.1191f * x - 0.00232f;
    return float3(dot(c, float3(1.19687900512017f, -0.0980208811401368f, -0.0990297440797205f)),
                  dot(c, float3(-0.0528968517574562f, 1.15190312990417f, -0.0989611768448433f)),
                  dot(c, float3(-0.0529716355144438f, -0.0980434501171241f, 1.15107367264116f)));
}

// Both curves are scaled so that the picture's white stays white, as the texts
// of the game and the panel over it are. Returns the encoded color.
float3 mapped(float3 light) {
    const float3 white = gConstants.white.xxx;
    if (gConstants.toneMapping == 1) {
        const float exposure = 0.62f;
        return toDisplay(saturate(aces(light * exposure) / aces(white * exposure)));
    }
    if (gConstants.toneMapping == 2) {
        const float exposure = 0.55f;
        return saturate(agx(light * exposure) / agx(white * exposure));
    }
    return toDisplay(saturate(light));
}

float noise(float2 at) { return frac(52.9829189f * frac(dot(at, float2(0.06711056f, 0.00583715f)))) - 0.5f; }

float4 PSMain(in float4 pos : SV_Position, in float2 uv : TEXCOORD0) : SV_TARGET {
    const float2 away = uv - float2(0.5f, 0.5f);
    const float edge = length(away) * 1.41421356f; // 0 in the middle, 1 in the corners
    float3 c = picture(uv);
    const float streak = gConstants.blur * smoothstep(0.35f, 1.0f, edge) * besidePanel(uv);
    if (gConstants.sharpening > 0.0f) c = sharpened(uv, c, gConstants.sharpening);
    if (streak > 0.0f) {
        // From a little off each step, so that the steps do not show.
        const float start = noise(pos.xy) + 0.5f;
        float3 sum = c;
        for (int i = 0; i < Streaks; ++i)
            sum += picture(uv - away * streak * ((float(i) + start) / float(Streaks)));
        c = sum / float(Streaks + 1);
    }
    if (gConstants.defocus > 0.0f) {
        // There is no depth here, so what is far from the car in the picture stands
        // for what is out of focus. Spots on a spiral of even density, in linear
        // light, so that lamps become discs.
        const float2 shape = float2(gConstants.texel.x / gConstants.texel.y, 1.0f); // of a length in heights
        const float off = length((uv - gConstants.focus) / shape) / gConstants.focusSize;
        const float radius = gConstants.defocus * smoothstep(1.0f, 2.6f, off);
        if (radius > gConstants.texel.y * 0.5f) {
            float3 sum = toLinear(max(c, 0.0f));
            const float turn = (noise(pos.xy) + 0.5f) * 6.2831853f;
            for (int i = 0; i < Spots; ++i) {
                const float angle = float(i) * 2.3999632f + turn;
                const float2 spot = float2(cos(angle), sin(angle)) * sqrt((float(i) + 0.5f) / float(Spots)) * radius * shape;
                sum += toLinear(max(picture(uv + spot), 0.0f));
            }
            c = toDisplay(sum / float(Spots + 1));
        }
    }
    float3 light = toLinear(max(c, 0.0f));
    if (gConstants.toneMapping != 0) light = expand(light);
    if (gConstants.bloom > 0.0f) light += gBloom.SampleLevel(gSampler, uv, 0).rgb * gConstants.bloom;
    light *= 1.0f - gConstants.vignette * 0.75f * smoothstep(0.45f, 1.1f, edge);
    light *= gConstants.exposure;
    c = mapped(light);

    const float level = dot(c, Luma);
    c = lerp(level.xxx, c, gConstants.saturation);
    c *= lerp(gConstants.shadows.rgb, gConstants.highlights.rgb, smoothstep(0.0f, 1.0f, level));
    c = saturate(c);
    // An S through black, the middle and white.
    c = lerp(c, c * c * (3.0f - 2.0f * c), gConstants.contrast - 1.0f);
    // Black stays black.
    c += noise(pos.xy) * 2.0f * gConstants.dither * step(1e-4f, level);
    return float4(saturate(c), 1.0f);
}
