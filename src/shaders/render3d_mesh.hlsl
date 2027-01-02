#include "render3d.hlsli"
// Draws triangles. With DEPTH_ONLY what shadows and the depth of a picture need;
// with SURROUNDINGS a plainer version for the reflected world around a car.

struct Push {
    float4 row0, row1, row2;     // world = rows * (position, 1)
    float4 base;
    float4 emission;             // w: metallic
    float4 numbers;              // roughness, clear coat, opacity, clear coat's roughness
    uint4 pictures;              // color and normal, metal-rough and glow: 16 bits each, 0xFFFF none; surface and flags; ambient sRGB
};
[[vk::push_constant]] ConstantBuffer<Push> push : register(b0, space2);
Texture2D<float4> pictures[] : register(t0, space1);

#define FLAG_BAKED 0x100
#define FLAG_CUT_OUT 0x200
#define FLAG_CLAMP_X 0x400
#define FLAG_CLAMP_Y 0x800
#define FLAG_TRANSLUCENT 0x1000
#define FLAG_SKY 0x2000
#define FLAG_PAINTED 0x4000
#define NONE 0xFFFF
#define NOISE 1

struct Input {
    [[vk::location(0)]] float3 position : POSITION;
    [[vk::location(1)]] float4 normal : NORMAL;
    [[vk::location(2)]] float2 texture : TEXCOORD0;
    [[vk::location(3)]] float4 color : COLOR;
};
struct Varying {
    float4 position : SV_POSITION;
    float3 world : TEXCOORD0;
    float2 texture : TEXCOORD1;
#ifndef DEPTH_ONLY
    float3 normal : TEXCOORD2;
    float4 color : COLOR;
#endif
};

Varying VSMain(Input input) {
    Varying o;
    const float4 p = float4(input.position, 1);
    o.world = float3(dot(push.row0, p), dot(push.row1, p), dot(push.row2, p));
#ifdef CASTER
    // One of the cascades, chosen by the draw.
    o.position = mul(cascade[push.pictures.w], float4(o.world, 1));
    o.position.z = min(o.position.z, 1); // what is behind the light's plane still casts
#else
    if (push.pictures.z & FLAG_SKY) {
        o.position = mul(view_projection, float4(eye.xyz + input.position, 1));
        o.position.z = 0;
        o.world = eye.xyz + input.position;
    } else {
        o.position = mul(view_projection, float4(o.world, 1));
        o.position.z *= 1 + input.normal.w; // what is painted on another surface wins over it, without a gap between them
    }
#endif
    o.texture = input.texture;
#ifndef DEPTH_ONLY
    const float3 n = input.normal.xyz;
    o.normal = float3(dot(push.row0.xyz, n), dot(push.row1.xyz, n), dot(push.row2.xyz, n));
    o.color = float4(to_linear(input.color.rgb), input.color.a);
#endif
    return o;
}

float4 colored(uint picture, float2 uv) {
    float4 c = pictures[picture].Sample(repeating, uv);
    c.rgb = to_linear(c.rgb);
    return c;
}
float2 place(float2 uv) {
    if (push.pictures.z & FLAG_CLAMP_X) uv.x = clamp(uv.x, 0.004, 0.996);
    if (push.pictures.z & FLAG_CLAMP_Y) uv.y = clamp(uv.y, 0.004, 0.996);
    return uv;
}

#ifdef DEPTH_ONLY
void PSMain(Varying i) {
    const uint picture = push.pictures.x & 0xFFFF;
    if (picture != NONE && (push.pictures.z & (FLAG_CUT_OUT | FLAG_TRANSLUCENT)) != 0 && pictures[picture].Sample(repeating, place(i.texture)).a < 0.5) discard;
}
#else

float shadow_in(int number, float3 world, float3 normal, float2 pixel) {
    const float texel = cascade_texel[number];
    const float3 p = mul(cascade[number], float4(world + normal * (texel * 1.6 + 0.01), 1)).xyz;
    const float2 inside = p.xy * float2(0.5, -0.5) + 0.5;
    // The cascades are three quarters of one picture.
    const float2 corner = float2(number & 1, number >> 1) * 0.5;
    const float2 at = corner + clamp(inside, 0.004, 0.996) * 0.5;
    const float turn = noise_at(pixel) * 2 * PI;
    const float2x2 turned = float2x2(cos(turn), -sin(turn), sin(turn), cos(turn));
    float sum = 0;
#ifdef SURROUNDINGS
    return shadow_map.SampleCmpLevelZero(shading, at, p.z + 0.0004);
#else
    static const float2 places[8] = {float2(-0.33, 0.94), float2(0.34, 0.34), float2(-0.92, 0.07), float2(0.95, -0.09),
        float2(-0.34, -0.37), float2(0.42, -0.86), float2(0.05, -0.04), float2(-0.55, -0.79)};
    [unroll] for (int i = 0; i < 8; ++i)
        sum += shadow_map.SampleCmpLevelZero(shading, at + mul(turned, places[i]) * cascade_end.w * 1.8, p.z + 0.0002);
    return sum / 8;
#endif
}
float sunlight(float3 world, float3 normal, float depth, float2 pixel) {
    if (cascade_texel.w == 0) return 1;
    const int number = depth < cascade_end.x ? 0 : depth < cascade_end.y ? 1 : 2;
    if (depth > cascade_end.z) return 1;
    float lit = shadow_in(number, world, normal, pixel);
#ifndef SURROUNDINGS
    const float end = cascade_end[number], blend = saturate((depth - end * 0.88) / (end * 0.12));
    if (blend > 0) lit = lerp(lit, number == CASCADES - 1 ? 1 : shadow_in(number + 1, world, normal, pixel), blend);
#endif
    return lit;
}

// GGX, its visibility term by Smith, and Schlick's Fresnel.
float ggx(float3 n, float3 h, float roughness) { const float a = square(roughness), d = square(saturate(dot(n, h))) * (a * a - 1) + 1; return a * a / max(PI * d * d, 1e-7); }
float visibility(float nv, float nl, float roughness) {
    const float a = square(roughness);
    return 0.5 / max(nl * sqrt(nv * nv * (1 - a * a) + a * a) + nv * sqrt(nl * nl * (1 - a * a) + a * a), 1e-5);
}
float3 fresnel(float3 f0, float cosine) { return f0 + (1 - f0) * pow(1 - saturate(cosine), 5); }
// What a rough surface sends back of light from all around (Karis).
float2 around(float roughness, float nv) {
    const float4 r = roughness * float4(-1, -0.0275, -0.572, 0.022) + float4(1, 0.0425, 1.04, -0.04);
    const float a = min(r.x * r.x, exp2(-9.28 * nv)) * r.x + r.y;
    return float2(-1.04, 1.04) * a + r.zw;
}

struct Surface {
    float3 albedo, f0, normal, coat_normal, view;
    float roughness, coat, coat_roughness, flake;
};
// The light of one direction that leaves toward the eye.
float3 lit(Surface s, float3 to_light, float through) {
    const float3 h = normalize(to_light + s.view);
    const float nl = saturate(dot(s.normal, to_light)), nv = max(dot(s.normal, s.view), 1e-3), vh = dot(s.view, h);
    const float3 f = fresnel(s.f0, vh);
    float3 out_light = (s.albedo * (1 - f) + PI * ggx(s.normal, h, s.roughness) * visibility(nv, nl, s.roughness) * f) * nl;
    if (through > 0) out_light += s.albedo * through * saturate(dot(-s.normal, to_light)) ;
    if (s.coat > 0) {
        const float cl = saturate(dot(s.coat_normal, to_light)), cv = max(dot(s.coat_normal, s.view), 1e-3);
        const float fc = s.coat * fresnel(0.04, vh).x;
        out_light = out_light * (1 - fc) + PI * ggx(s.coat_normal, h, s.coat_roughness) * visibility(cv, cl, s.coat_roughness) * fc * cl;
    }
    return min(out_light, 60);
}

#ifndef SURROUNDINGS
// Follows a mirrored ray over the picture's depth and reads the last picture.
// The last component is how much of it was found.
float4 screen_reflection(float3 world, float3 direction, float2 pixel, float roughness) {
    if (choices.z == 0) return 0;
    const float3 start = world - eye.xyz;
    const float away = dot(start, forward.xyz);
    float step_length = max(away * 0.04, 0.12), travelled = step_length * (0.3 + noise_at(pixel));
    float last = 0;
    [loop] for (int i = 0; i < 28; ++i) {
        const float3 at = world + direction * travelled;
        const float4 clip = mul(view_projection, float4(at, 1));
        if (clip.w < up.w) return 0;
        const float2 uv = clip.xy / clip.w * float2(0.5, -0.5) + 0.5;
        if (any(uv != saturate(uv))) return 0;
        const float behind = clip.w - depth_of(scene_depth.SampleLevel(smooth, uv, 0));
        if (behind > 0.02 && behind < step_length * 2 + 0.3) {
            float low = last, high = travelled;
            [unroll] for (int k = 0; k < 5; ++k) {
                const float middle = (low + high) * 0.5;
                const float4 c = mul(view_projection, float4(world + direction * middle, 1));
                if (c.w - depth_of(scene_depth.SampleLevel(smooth, c.xy / max(c.w, 1e-4) * float2(0.5, -0.5) + 0.5, 0)) > 0.02) high = middle;
                else low = middle;
            }
            const float4 old = mul(before, float4(world + direction * high, 1));
            const float2 found = old.xy / old.w * float2(0.5, -0.5) + 0.5;
            if (any(found != saturate(found))) return 0;
            const float2 edge = saturate(min(found, 1 - found) * 8);
            return float4(min(last_picture.SampleLevel(smooth, found, 0).rgb, 30), edge.x * edge.y * saturate(1 - travelled / 140));
        }
        last = travelled;
        step_length *= 1.13;
        travelled += step_length;
    }
    return 0;
}
#endif

float4 PSMain(Varying i, bool front : SV_IsFrontFace) : SV_TARGET {
    const uint kind = push.pictures.z & 0xFF, flags = push.pictures.z;
    const float2 uv = place(i.texture);
    const uint color_picture = push.pictures.x & 0xFFFF, normal_picture = push.pictures.x >> 16;
    const uint rough_picture = push.pictures.y & 0xFFFF, glow_picture = push.pictures.y >> 16;
    float4 color = push.base;
    if (color_picture != NONE) color *= colored(color_picture, uv);
    if (flags & FLAG_PAINTED) color.rgb *= i.color.rgb;
    const float3 from_eye = i.world - eye.xyz;
    const float away = length(from_eye), depth = dot(from_eye, forward.xyz);

    if (flags & FLAG_SKY) {
        // As bright as it was painted. What it lights gets more of it.
#ifdef SURROUNDINGS
        const float bright = 2.1 * pow(max(air.z, 1), -0.35);
#else
        const float bright = 2.3 * pow(max(air.z, 1), -0.85);
#endif
        float3 c = color.rgb * i.color.rgb * (to_sun.w != 0 ? saturate(luminance(sky.rgb) * 2) : 1) * bright;
        const float3 direction = normalize(from_eye);
        const float toward = saturate(dot(direction, to_sun.xyz));
        // Its light comes through the haze around it, and through thin cloud.
        const float clear = saturate(luminance(color.rgb) * 2.2);
        if (to_sun.w == 0) c += sun.rgb * (0.08 * pow(toward, 6) + 0.35 * pow(toward, 90) + 14 * smoothstep(0.99985, 0.99994, toward)) * (0.25 + 0.75 * clear);
        const float low = saturate(1 - direction.z * 5);
        const float murk = max(saturate(fog.w * 90) * 0.96, sky.w * 0.93);
        return float4(lerp(c, haze(direction * 3000).rgb, max(murk, low * low * 0.22)), 1);
    }
    // Left out at the end: pictures are read below, and how large they are on the
    // screen comes from the neighboring pixels, which have to go on until then.
    bool gone = false;
#ifndef SURROUNDINGS
    if (flags & FLAG_CUT_OUT) {
        // Sharp at any distance: the edge is one pixel wide, and MSAA covers part of it.
        color.a = saturate((color.a - 0.5) / max(fwidth(color.a), 1e-3) + 0.5);
        gone = color.a < 0.02;
    }
#else
    gone = (flags & FLAG_CUT_OUT) && color.a < 0.5;
#endif
    if (flags & FLAG_TRANSLUCENT) color.a *= i.color.a;
    color.a *= push.numbers.z;

    Surface s;
    s.view = -from_eye / max(away, 1e-4);
    s.normal = normalize(i.normal);
    if (!front) s.normal = -s.normal;
    s.coat_normal = s.normal;
    const float3 flat_normal = s.normal;
    float metallic = push.emission.w, roughness = push.numbers.x, wet = sun.w;
    float3 emission = 0;
    float shade = 1;            // small hollows

    const bool world_detail = kind == ASPHALT || kind == GRASS || kind == PLAIN || kind == FOLIAGE;
#ifndef SURROUNDINGS
    if (rough_picture != NONE) {
        const float4 r = pictures[rough_picture].Sample(repeating, uv);
        roughness *= r.g;
        metallic *= r.b;
        shade = r.r;
    }
    const float3 dx = ddx(i.world), dy = ddy(i.world);
    const float2 tx = ddx(i.texture), ty = ddy(i.texture);
    const float turn = tx.x * ty.y - tx.y * ty.x;
    if (abs(turn) > 1e-12 && (normal_picture != NONE || world_detail)) {
        const float3 along = (dx * ty.y - dy * tx.y) / turn, across = (dy * tx.x - dx * ty.x) / turn;
        float3 slope = 0;
        if (normal_picture != NONE) {
            const float2 n = pictures[normal_picture].Sample(repeating, uv).xy * 2 - 1;
            s.normal = normalize(s.normal * sqrt(saturate(1 - dot(n, n))) + normalize(along) * n.x + normalize(across) * n.y);
        } else if (color_picture != NONE && away < 90) {
            // The painted light and dark of bricks and bark, taken as height.
            float w, h;
            pictures[color_picture].GetDimensions(w, h);
            const float2 texel = 1.5 / float2(w, h);
            const float here = luminance(color.rgb);
            const float a = luminance(colored(color_picture, place(i.texture + float2(texel.x, 0))).rgb) - here;
            const float b = luminance(colored(color_picture, place(i.texture + float2(0, texel.y))).rgb) - here;
            const float strength = (kind == ASPHALT ? 0.01 : 0.035) * saturate(1.4 - away / 64);
            slope = (along / max(dot(along, along), 1e-8) * (a / texel.x) + across / max(dot(across, across), 1e-8) * (b / texel.y)) * strength;
            s.normal = normalize(s.normal - clamp(slope, -0.8, 0.8));
        }
    }
    if (world_detail && away < 140) {
        // Fine grain of the world's own size, whatever the picture's.
        const float3 facing = abs(flat_normal);
        const float2 plane = facing.z > 0.6 ? i.world.xy : facing.x > facing.y ? i.world.yz : i.world.xz;
        const float4 coarse = pictures[NOISE].Sample(repeating, plane * 0.37), fine = pictures[NOISE].Sample(repeating, plane * 2.3);
        const float4 broad = pictures[NOISE].Sample(repeating, plane * 0.031);
        const float near = saturate(1.15 - away / 22), mid = saturate(1.2 - away / 110);
        const float amount = kind == ASPHALT ? 0.55 : kind == GRASS ? 0.9 : 0.35;
        color.rgb *= 1 + ((fine.r - 0.5) * near * 0.8 + (coarse.r - 0.5) * mid * 0.5 + (broad.g - 0.5) * 0.5) * amount;
        if (facing.z > 0.6) {
            const float2 bump = ((fine.ba - 0.5) * near * 0.8 + (coarse.ba - 0.5) * mid * 0.3) * amount;
            s.normal = normalize(s.normal + float3(bump, 0));
        }
        roughness = saturate(roughness + (fine.r - 0.5) * 0.2 * near);
        if (kind == ASPHALT && wet > 0) {
            // Water fills the low places first.
            const float pool = smoothstep(0.62 - wet * 0.34, 0.78 - wet * 0.3, broad.r * 0.7 + coarse.g * 0.3) * saturate(flat_normal.z * 20 - 18.6);
            color.rgb *= lerp(1, 0.5, wet);
            roughness = lerp(lerp(roughness, 0.3, wet * 0.9), 0.03, pool);
            s.normal = normalize(lerp(lerp(s.normal, flat_normal, wet * 0.6), flat_normal, pool));
            if (sky.w > 0 && away < 40) {
                // Drops draw rings on it.
                [unroll] for (int k = 0; k < 2; ++k) {
                    const float2 cell = i.world.xy * (2.6 + k * 1.3) + k * 7.3, at = frac(cell) - 0.5, id = floor(cell);
                    const float random = frac(sin(dot(id, float2(127.1, 311.7))) * 43758.5453), age = frac(eye.w * 1.5 + random);
                    const float2 toward = at - (float2(random, frac(random * 57.3)) - 0.5) * 0.4;
                    const float ring = length(toward), wave = sin((ring - age * 0.45) * 62) * smoothstep(0.07, 0, abs(ring - age * 0.45)) * (1 - age);
                    s.normal = normalize(s.normal + float3(toward / max(ring, 1e-3) * wave * 0.22 * sky.w * saturate(1 - away / 40), 0));
                }
            }
        }
    }
    if (wet > 0 && kind != ASPHALT && kind != LIT) {
        color.rgb *= lerp(1, 0.72, wet);
        roughness = lerp(roughness, max(roughness * 0.45, 0.06), wet * saturate(flat_normal.z + 0.4));
    }
#else
    if (kind == ASPHALT) { color.rgb *= lerp(1, 0.5, wet); roughness = lerp(roughness, 0.3, wet); }
#endif

    if (kind == LAMP) {
        if (glow_picture != NONE) {
            const float3 g = colored(glow_picture, uv).rgb;
            emission = push.emission.rgb * g;
        } else emission = push.emission.rgb;
    } else if (kind == LIT) {
        emission = color.rgb * (flags & FLAG_TRANSLUCENT ? 1.6 : 1.1) / max(air.z, 0.5) * 1.6;
    } else if (glow_picture != NONE) {
        emission = push.emission.rgb * colored(glow_picture, uv).rgb;
    } else {
        emission = push.emission.rgb;
    }

    s.coat = push.numbers.y;
    s.coat_roughness = push.numbers.w;
    s.flake = 0;
    if (kind == PAINT) {
#ifndef SURROUNDINGS
        // Flakes of metal under the clear coat, each turned its own way.
        const float3 flake = pictures[NOISE].Sample(repeating, i.texture * float2(11, 5.3)).bar * 2 - 1;
        s.normal = normalize(s.normal + flake * 0.09 * saturate(1.3 - away / 14));
#endif
    } else if (kind == GLASS) {
        color.rgb *= 0.35;
        s.coat = 1;
        s.coat_roughness = 0.02;
    } else if (kind == LAMP) {
        s.coat = 1;
    }
#ifndef SURROUNDINGS
    // Edges that turn quickly within a pixel would glitter.
    const float3 change = fwidth(s.coat_normal);
    const float curve = min(dot(change, change) * 0.5, 0.18);
    roughness = sqrt(saturate(square(roughness) + curve));
    s.coat_roughness = sqrt(saturate(square(s.coat_roughness) + curve * 0.5));
#endif
    if (gone) discard; // no differences between pixels from here on
    s.roughness = clamp(roughness, 0.04, 1);
    s.albedo = color.rgb * (1 - metallic);
    s.f0 = lerp(0.04, color.rgb, metallic);

    float hidden = 1;
#ifndef SURROUNDINGS
    if (choices.y != 0) hidden = occlusion.SampleLevel(smooth, i.position.xy * size.zw, 0);
#endif
    // Little light gets under a car.
    if (flat_normal.z > 0.3 && world_detail)
        for (int c = 0; c < int(choices.w); ++c) {
            const float3 d = i.world - cars[c].middle.xyz;
            if (dot(d, d) > 36) continue;
            const float2 ahead = normalize(cars[c].forward.xy);
            const float2 at = abs(float2(dot(d.xy, ahead), dot(d.xy, float2(-ahead.y, ahead.x)))) - float2(cars[c].middle.w, cars[c].forward.w) + 0.28;
            const float outside = length(max(at, 0)) + min(max(at.x, at.y), 0);
            hidden *= 1 - 0.88 * smoothstep(0.52, -0.42, outside) * saturate(1.3 + d.z * 1.4) ;
        }

    const float nv = max(dot(s.normal, s.view), 1e-3);
    const float3 coat_mirrored = reflect(-s.view, s.coat_normal), mirrored = reflect(-s.view, s.normal);
    const bool baked = (flags & FLAG_BAKED) != 0;
    // Light from everywhere: what the artists painted for the course, what
    // stands around it for a car.
    float3 ambient;
    const float3 dome = lerp(ground.rgb, sky.rgb, s.normal.z * 0.5 + 0.5);
    if (baked) {
        // Where the artists painted sunshine, the sun of this renderer adds its own.
        const float painted = luminance(i.color.rgb);
        ambient = i.color.rgb * lerp(1, 0.5, to_sun.w != 0 ? 0 : smoothstep(0.25, 0.9, painted)) * (0.35 * sky.rgb + 0.65 * dome) * 1.1;
    }
    else {
        // The painted light of the road where it stands, from above.
        const float3 painted = to_linear(float3(push.pictures.w & 0xFF, push.pictures.w >> 8 & 0xFF, push.pictures.w >> 16 & 0xFF) / 255.0);
        ambient = dome * lerp(luminance(painted), painted, 0.5);
        if (choices.x != 0) ambient = ambient * 0.9 + surroundings.SampleLevel(smooth, s.normal, ground.w).rgb * 0.7;
    }
    float3 result = s.albedo * ambient * hidden * shade + emission;
    if (kind == LIT) result = emission * i.color.a;

    float3 seen = ambient;
#ifndef SURROUNDINGS
    if (kind != LIT) {
        // Reflections of the surroundings.
        const float2 share = around(s.roughness, nv);
        const float open = saturate(square(nv + hidden) - 1 + hidden);
        // A dull wall's reflection is as dark as the place it is in.
        const float place_light = baked ? saturate(luminance(i.color.rgb) * 2.2) : 1;
        float3 behind = choices.x != 0 ? surroundings.SampleLevel(smooth, mirrored, s.roughness * ground.w).rgb : dome;
        if (kind == ASPHALT && wet > 0 && s.roughness < 0.45) {
            const float4 found = screen_reflection(i.world + flat_normal * 0.02, mirrored, i.position.xy, s.roughness);
            behind = lerp(behind, found.rgb, found.a);
        }
        result += behind * (s.f0 * share.x + share.y) * open * lerp(place_light, 1, baked ? saturate(1 - s.roughness * 2) : 1);
        if (s.coat > 0) {
            const float cv = max(dot(s.coat_normal, s.view), 1e-3), f = s.coat * fresnel(0.04, cv).x;
            seen = choices.x != 0 ? surroundings.SampleLevel(smooth, coat_mirrored, s.coat_roughness * ground.w).rgb : dome;
            result = result * (1 - f) + seen * f * open;
            if (kind == GLASS && (flags & FLAG_TRANSLUCENT)) color.a = saturate(color.a + f); // what it mirrors hides what is behind
        }
    }
#endif

    if (kind != LIT) {
        const float facing = dot(kind == FOLIAGE ? flat_normal : s.normal, to_sun.xyz);
        const float through = kind == FOLIAGE ? 0.45 : 0;
        if (facing > 0 || through > 0 || s.coat > 0) {
            const float light = sunlight(i.world, flat_normal * sign(dot(flat_normal, to_sun.xyz)), depth, i.position.xy);
            if (light > 0) result += lit(s, to_sun.xyz, through) * sun.rgb * light;
        }
        for (int l = 0; l < int(air.w); ++l) {
            const float3 d = lights[l].place.xyz - i.world;
            const float away_from = length(d), reach = away_from * lights[l].place.w;
            if (reach >= 1) continue;
            const float3 to_light = d / max(away_from, 1e-3);
            const float cone = saturate((dot(-to_light, lights[l].direction.xyz) - lights[l].direction.w) * lights[l].color.w);
            if (cone <= 0) continue;
            result += lit(s, to_light, through) * lights[l].color.rgb * (cone * square(cone) * square(1 - square(square(reach))) / (away_from * away_from + square(0.06 / lights[l].place.w)));
        }
    }
    const float4 h = haze(from_eye);
    result = result * h.a + h.rgb;
    return float4(min(result, 400), flags & (FLAG_TRANSLUCENT | FLAG_CUT_OUT) ? color.a : push.numbers.z);
}
#endif
