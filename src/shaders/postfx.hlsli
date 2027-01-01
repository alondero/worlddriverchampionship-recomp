// The numbers that src/postfx_config.h packs, in the same order.
struct Constants {
    float2 texel;
    float bloom, threshold;
    float blur, sharpening, vignette, white;
    uint toneMapping;
    float saturation, contrast, dither;
    float4 shadows, highlights;
    float4 panel;
    float exposure, defocus;
    float2 focus;
    float focusSize;
    float unused;
};
[[vk::push_constant]] ConstantBuffer<Constants> gConstants : register(b0);
Texture2D<float4> gInput : register(t1);
Texture2D<float4> gBloom : register(t2);
SamplerState gSampler : register(s3); // linear, clamped

static const float3 Luma = float3(0.2126f, 0.7152f, 0.0722f);

float3 toLinear(float3 c) {
    return select(c <= 0.04045f, c / 12.92f, pow(max((c + 0.055f) / 1.055f, 0.0f), 2.4f));
}
float3 toDisplay(float3 c) {
    return select(c <= 0.0031308f, c * 12.92f, 1.055f * pow(max(c, 0.0f), 1.0f / 2.4f) - 0.055f);
}
// The console's picture ends at white. Its brightest parts are lamps, the sun
// and their reflections, so the top of the range is stretched to `white`.
float3 expand(float3 c) {
    const float top = max(c.r, max(c.g, c.b));
    return c / max(1.0f - (1.0f - 1.0f / gConstants.white) * saturate(top), 1.0f / gConstants.white);
}

// 0 where the ROM's race panel is, 1 elsewhere: times and place at the top, the
// map and the dial at the bottom. Sizes are shares of the picture's height.
float besidePanel(float2 uv) {
    const float4 p = gConstants.panel;
    if (p.z <= p.x) return 1.0f;
    const float shape = gConstants.texel.y / gConstants.texel.x; // width by height, also of the half size levels
    const float2 low = float2(uv.x - p.x, uv.y - p.y) * float2(shape, 1.0f), high = float2(p.z - uv.x, p.w - uv.y) * float2(shape, 1.0f);
    const float2 corners[4] = {low, float2(high.x, low.y), float2(low.x, high.y), high};
    const float2 sizes[4] = {float2(0.42f, 0.25f), float2(0.38f, 0.16f), float2(0.38f, 0.30f), float2(0.48f, 0.42f)};
    float open = 1.0f;
    for (int i = 0; i < 4; ++i) {
        const float2 past = smoothstep(sizes[i], sizes[i] + 0.04f, corners[i]);
        open *= max(past.x, past.y);
    }
    return open;
}
