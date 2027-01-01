// The glow: BLOOM_BRIGHT takes what is bright out of the picture at half its
// size, BLOOM_DOWN halves a level again, and BLOOM_UP adds a level to the next
// larger one. `texel` belongs to the level that is read.
#include "postfx.hlsli"

float3 tap(float2 uv, float x, float y) {
    const float3 c = gInput.SampleLevel(gSampler, uv + float2(x, y) * gConstants.texel, 0).rgb;
#ifdef BLOOM_BRIGHT
    const float3 light = toLinear(saturate(c));
    const float level = max(light.r, max(light.g, light.b));
    const float from = gConstants.threshold * 0.6f;
    return expand(light) * smoothstep(from, max(min(gConstants.threshold * 1.4f, 1.0f), from + 0.001f), level); // the ends must differ
#else
    return c;
#endif
}

float4 PSMain(in float4 pos : SV_Position, in float2 uv : TEXCOORD0) : SV_TARGET {
#ifdef BLOOM_UP
    // A tent of 3x3.
    float3 sum = tap(uv, 0, 0) * 4.0f;
    sum += (tap(uv, -1, 0) + tap(uv, 1, 0) + tap(uv, 0, -1) + tap(uv, 0, 1)) * 2.0f;
    sum += tap(uv, -1, -1) + tap(uv, 1, -1) + tap(uv, -1, 1) + tap(uv, 1, 1);
    return float4(sum / 16.0f, 1.0f);
#else
    // Five overlapping boxes, so that small lights do not flicker as they move.
    const float3 inner = tap(uv, -1, -1) + tap(uv, 1, -1) + tap(uv, -1, 1) + tap(uv, 1, 1);
    const float3 corners = tap(uv, -2, -2) + tap(uv, 2, -2) + tap(uv, -2, 2) + tap(uv, 2, 2);
    const float3 sides = tap(uv, 0, -2) + tap(uv, -2, 0) + tap(uv, 2, 0) + tap(uv, 0, 2);
#ifdef BLOOM_BRIGHT
    const float open = besidePanel(uv);
#else
    const float open = 1.0f;
#endif
    return float4(open * (inner * 0.125f + corners * 0.03125f + sides * 0.0625f + tap(uv, 0, 0) * 0.125f), 1.0f);
#endif
}
