#include "render3d.hlsli"
// Smoke, sparks, drops and flames: squares that face the viewer, or streaks.
Texture2D<float4> pictures[] : register(t0, space1);
struct Input {
    [[vk::location(0)]] float4 place : POSITION;   // w: size
    [[vk::location(1)]] float4 stretch : NORMAL;   // w: softness
    [[vk::location(2)]] float4 color : COLOR;
    [[vk::location(3)]] float4 look : TEXCOORD0;   // shine, picture
    uint id : SV_VertexID;
};
struct Varying {
    float4 position : SV_POSITION;
    float2 at : TEXCOORD0;
    float3 world : TEXCOORD1;
    nointerpolation float4 color : COLOR;
    nointerpolation float4 look : TEXCOORD2;
};
Varying VSMain(Input input) {
    Varying o;
    static const float2 corners[6] = {float2(-1, -1), float2(1, -1), float2(1, 1), float2(-1, -1), float2(1, 1), float2(-1, 1)};
    const float2 c = corners[input.id];
    const float3 p = input.place.xyz, view = normalize(p - eye.xyz);
    const float streak = length(input.stretch.xyz);
    float3 right = -left.xyz, above = up.xyz;
    if (streak > 1e-3) {
        above = input.stretch.xyz / streak;
        right = normalize(cross(view, above) + 1e-5);
        o.world = p + right * c.x * input.place.w + above * c.y * (streak * 0.5 + input.place.w);
    } else {
        o.world = p + (right * c.x + above * c.y) * input.place.w;
    }
    o.position = mul(view_projection, float4(o.world, 1));
    o.at = c;
    o.color = input.color;
    o.look = float4(input.look.xy, input.stretch.w, dot(p, float3(3.1, 1.7, 2.3)));
    return o;
}
// Color with alpha multiplied in: light that is added has none.
float4 PSMain(Varying i) : SV_TARGET {
    const float from_middle = dot(i.at, i.at);
    if (from_middle >= 1) discard;
    float cover = square(1 - from_middle);
    float3 color = i.color.rgb;
    const float2 uv = i.position.xy * size.zw;
    const float behind = depth_of(scene_depth.SampleLevel(smooth, uv, 0)), here = dot(i.world - eye.xyz, forward.xyz); // SV_POSITION's w is not the same on Vulkan
    if (behind < here) discard;
    if (i.look.z > 0) {
        cover *= saturate((behind - here) / (i.look.z * 0.5)) * saturate((here - 0.3) / 1.2);
        const float n = pictures[1].SampleLevel(repeating, i.at * 0.23 + i.look.w * 0.37 + eye.w * 0.03, 0).g;
        const float n2 = pictures[1].SampleLevel(repeating, i.at * 0.61 - i.look.w * 0.21, 0).g;
        if (i.look.y < 1.5) cover *= saturate(n * 1.5 + n2 * 0.9 - 0.55); // a drop has no wisps
        const float3 normal = normalize(-left.xyz * i.at.x + up.xyz * i.at.y - forward.xyz * (1.1 - from_middle));
        float3 light = lerp(ground.rgb, sky.rgb, normal.z * 0.5 + 0.5) * 0.9 + sun.rgb * (0.25 * saturate(dot(normal, to_sun.xyz) * 0.6 + 0.4) + 0.3 * pow(saturate(dot(normalize(i.world - eye.xyz), to_sun.xyz)), 8));
        for (int l = 0; l < int(air.w); ++l) {
            const float3 d = lights[l].place.xyz - i.world;
            const float away = length(d), reach = away * lights[l].place.w;
            if (reach < 1) light += lights[l].color.rgb * saturate((dot(-d / max(away, 1e-3), lights[l].direction.xyz) - lights[l].direction.w) * lights[l].color.w) * square(1 - reach) / (away * away + 1) * 0.3;
        }
        color *= lerp(light, 1, i.look.x);
    }
    const float alpha = cover * i.color.a;
    const float4 h = haze(i.world - eye.xyz);
    return float4((color * h.a + h.rgb * (1 - i.look.x)) * alpha, alpha * (1 - i.look.x));
}
