#include "render3d.hlsli"
// Passes over a whole picture. Each has its own define.
struct Push { float4 a, b; };
[[vk::push_constant]] ConstantBuffer<Push> push : register(b0, space2);
#if defined(RESOLVE) && defined(MANY)
Texture2DMS<float4> source : register(t0, space1);
#elif defined(CUBE)
TextureCube<float4> source : register(t0, space1);
#else
Texture2D<float4> source : register(t0, space1);
#endif
Texture2D<float4> second : register(t1, space1);

struct Varying { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };

#ifdef VERTEX
Varying VSMain(uint id : SV_VertexID) {
    Varying o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.position = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}
#endif

#ifdef OCCLUSION
// Ground truth ambient occlusion in two slices, from depth alone.
float3 position_at(float2 uv) { return ray_of(uv) * depth_of(scene_depth.SampleLevel(smooth, uv, 0)); }
float PSMain(Varying i) : SV_TARGET {
    const float device = scene_depth.SampleLevel(smooth, i.uv, 0);
    if (device <= 0) return 1;
    const float3 p = ray_of(i.uv) * depth_of(device), v = -normalize(p);
    const float2 px = float2(size.z, 0), py = float2(0, size.w);
    const float3 l = p - position_at(i.uv - px), r = position_at(i.uv + px) - p, t = p - position_at(i.uv - py), b = position_at(i.uv + py) - p;
    float3 n = normalize(cross(dot(l, l) < dot(r, r) ? l : r, dot(t, t) < dot(b, b) ? t : b));
    if (dot(n, v) < 0) n = -n;
    const float depth = dot(p, forward.xyz), radius = 1.6;
    const float2 reach = min(radius / (depth * float2(forward.w, left.w)) * 0.5, 0.18);
    if (reach.x < size.z * 1.5) return 1;
    const float noise = noise_at(i.position.xy), jitter = frac(noise * 7.31 + 0.37);
    float total = 0;
    [unroll] for (int slice = 0; slice < 2; ++slice) {
        const float angle = (slice + noise) * PI / 2;
        const float2 direction = float2(cos(angle), sin(angle));
        const float3 in_world = -left.xyz * direction.x - up.xyz * direction.y;
        const float3 axis = normalize(cross(in_world, v)), projected = n - axis * dot(n, axis);
        const float3 tangent = normalize(cross(v, axis));
        const float weight = length(projected), cosine = clamp(dot(projected, v) / max(weight, 1e-4), -1, 1);
        const float bend = sign(dot(projected, tangent)) * acos(cosine);
        float2 horizon = -1;
        [unroll] for (int side = 0; side < 2; ++side)
            [unroll] for (int s = 1; s <= 4; ++s) {
                const float2 at = i.uv + direction * reach * (side == 0 ? 1 : -1) * square((s - jitter * 0.8) / 4);
                const float3 d = position_at(at) - p;
                const float away = length(d), fade = saturate(1 - square(away / radius));
                horizon[side] = max(horizon[side], lerp(-1, dot(d, v) / max(away, 1e-4), fade));
            }
        const float side_sign = dot(in_world - v * dot(in_world, v), tangent) > 0 ? 1 : -1;
        horizon = clamp(horizon, -1, 1); // rounding can lead just beyond
        float h1 = acos(horizon.x) * side_sign, h2 = -acos(horizon.y) * side_sign;
        if (side_sign < 0) { const float h = h1; h1 = h2; h2 = h; }
        h1 = bend + min(h1 - bend, PI / 2);
        h2 = bend + max(h2 - bend, -PI / 2);
        total += weight * 0.25 * (-cos(2 * h1 - bend) + cosine + 2 * h1 * sin(bend) - cos(2 * h2 - bend) + cosine + 2 * h2 * sin(bend));
    }
    return saturate(pow(saturate(total / 2), 1.25));
}
#endif

#ifdef OCCLUSION_BLUR
float PSMain(Varying i) : SV_TARGET {
    const float here = depth_of(scene_depth.SampleLevel(smooth, i.uv, 0));
    float sum = 0, weights = 0;
    [unroll] for (int y = -2; y <= 2; ++y)
        [unroll] for (int x = -2; x <= 2; ++x) {
            const float2 at = i.uv + float2(x, y) * push.a.xy;
            const float w = exp(-abs(depth_of(scene_depth.SampleLevel(smooth, at, 0)) - here) * 14 / max(here * 0.08, 0.4)) + 1e-4;
            sum += source.SampleLevel(smooth, at, 0).r * w;
            weights += w;
        }
    return sum / weights;
}
#endif

#ifdef RESOLVE
// Averages the samples of a pixel as they will look, so that one sample in the
// sun does not decide alone.
float4 PSMain(Varying i) : SV_TARGET {
#ifdef MANY
    uint w, h, count;
    source.GetDimensions(w, h, count);
    float4 sum = 0;
    float weights = 0;
    for (uint s = 0; s < count; ++s) {
        const float4 c = source.Load(int2(i.position.xy), s);
        const float weight = 1 / (1 + max(luminance(c.rgb), 0) * air.z);
        sum += c * weight;
        weights += weight;
    }
    return sum / weights;
#else
    return source.Load(int3(i.position.xy, 0));
#endif
}
#endif

#ifdef BLOOM_DOWN
float4 PSMain(Varying i) : SV_TARGET {
    const float2 t = push.a.xy;
    float3 sum = 0;
    float weights = 0;
    static const float2 places[5] = {float2(0, 0), float2(-1, -1), float2(1, -1), float2(-1, 1), float2(1, 1)};
    [unroll] for (int k = 0; k < 5; ++k) {
        float3 c = min(source.SampleLevel(smooth, i.uv + places[k] * t, 0).rgb, 200);
        float w = k == 0 ? 4 : 1;
        if (push.a.z > 0) w /= 1 + luminance(c) * push.a.z; // fireflies
        sum += c * w;
        weights += w;
    }
    return float4(sum / weights, 1);
}
#endif
#ifdef BLOOM_UP
float4 PSMain(Varying i) : SV_TARGET {
    const float2 t = push.a.xy;
    float3 sum = source.SampleLevel(smooth, i.uv, 0).rgb * 4;
    sum += (source.SampleLevel(smooth, i.uv + float2(-t.x, 0), 0).rgb + source.SampleLevel(smooth, i.uv + float2(t.x, 0), 0).rgb +
        source.SampleLevel(smooth, i.uv + float2(0, -t.y), 0).rgb + source.SampleLevel(smooth, i.uv + float2(0, t.y), 0).rgb) * 2;
    sum += source.SampleLevel(smooth, i.uv + t, 0).rgb + source.SampleLevel(smooth, i.uv - t, 0).rgb +
        source.SampleLevel(smooth, i.uv + float2(t.x, -t.y), 0).rgb + source.SampleLevel(smooth, i.uv + float2(-t.x, t.y), 0).rgb;
    return float4(sum / 16, push.a.z);
}
#endif

#ifdef CUBE
// One face of the next smaller level, softer: a stand-in for a rougher mirror.
float4 PSMain(Varying i) : SV_TARGET {
    const float2 at = i.uv * 2 - 1;
    const float3 ahead = push.a.xyz, above = push.b.xyz, right = cross(above, ahead);
    const float3 n = normalize(ahead + right * at.x - above * at.y);
    const float3 side = normalize(cross(abs(n.z) < 0.9 ? float3(0, 0, 1) : float3(1, 0, 0), n)), top = cross(n, side);
    float3 sum = 0;
    float weights = 0;
    [unroll] for (int k = 0; k < 13; ++k) {
        const float distance = k == 0 ? 0 : k < 5 ? 0.5 : 1, angle = k * 2.39996, w = 1 - distance * 0.55;
        const float3 c = source.SampleLevel(smooth, n + (side * cos(angle) + top * sin(angle)) * distance * push.b.w, push.a.w).rgb;
        sum += min(c, 50) * w;
        weights += w;
    }
    return float4(sum / weights, 1);
}
#endif

#ifdef FINAL
// push.a: exposure, bloom, saturation, 1 for alpha; push.b: vignette, sharpening, dither, tone mapping
float3 aces(float3 c) { // Hill's fit of the reference transform
    c = mul(float3x3(0.59719, 0.35458, 0.04823, 0.07600, 0.90834, 0.01566, 0.02840, 0.13383, 0.83777), c);
    c = (c * (c + 0.0245786) - 0.000090537) / (c * (0.983729 * c + 0.4329510) + 0.238081);
    return saturate(mul(float3x3(1.60475, -0.53108, -0.07367, -0.10208, 1.10813, -0.00605, -0.00327, -0.07276, 1.07602), c));
}
float3 agx(float3 c) {
    c = mul(float3x3(0.842479, 0.0784336, 0.0792237, 0.0423283, 0.878469, 0.0791661, 0.0423757, 0.0784336, 0.879143), c);
    c = saturate((log2(max(c, 1e-10)) + 12.47393) / 16.5);
    const float3 x2 = c * c, x4 = x2 * x2;
    c = 15.5 * x4 * x2 - 40.14 * x4 * c + 31.96 * x4 - 6.868 * x2 * c + 0.4298 * x2 + 0.1191 * c - 0.00232;
    c = pow(max(c, 0), 1.18) ; // a little more contrast
    c = lerp(luminance(c), c, 1.22);
    c = mul(float3x3(1.19688, -0.0980209, -0.0990297, -0.0528969, 1.1519, -0.0989612, -0.0529716, -0.0980435, 1.15107), c);
    return pow(max(c, 0), 2.2);
}
float4 PSMain(Varying i) : SV_TARGET {
    float4 c = source.SampleLevel(smooth, i.uv, 0);
    if (push.b.y > 0) {
        const float3 soft = (source.SampleLevel(smooth, i.uv + float2(size.z, 0), 0).rgb + source.SampleLevel(smooth, i.uv - float2(size.z, 0), 0).rgb +
            source.SampleLevel(smooth, i.uv + float2(0, size.w), 0).rgb + source.SampleLevel(smooth, i.uv - float2(0, size.w), 0).rgb) * 0.25;
        c.rgb = max(c.rgb + clamp(c.rgb - soft, -c.rgb * 0.5, c.rgb * 0.5) * push.b.y, 0);
    }
    const float2 from_middle = (i.uv - 0.5) * float2(1, 0.8);
    c.rgb = lerp(c.rgb, second.SampleLevel(smooth, i.uv, 0).rgb, push.a.y);
    c.rgb *= push.a.x * (1 - push.b.x * smoothstep(0.1, 0.75, dot(from_middle, from_middle) * 2.2));
    c.rgb = push.b.w == 2 ? agx(c.rgb) : push.b.w == 1 ? aces(c.rgb * 1.15) : saturate(c.rgb);
    c.rgb = max(lerp(luminance(c.rgb), c.rgb, push.a.z), 0);
    c.rgb = to_srgb(c.rgb) + (noise_at(i.position.xy) - 0.5) * push.b.z;
    return float4(c.rgb, push.a.w > 0 ? 1 : c.a);
}
#endif
