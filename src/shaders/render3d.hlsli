// What the shaders of the native renderer share. src/render3d_gpu.cpp fills the
// buffers; the layouts have to be the same in both. World: metres, z up.
// Depth is reversed: 1 near, 0 endlessly far.
#define CASCADES 3
#define MOST_LIGHTS 24
#define MOST_CARS 12

struct Light {
    float4 place;     // w: 1 / range
    float4 direction; // w: cosine where it ends
    float4 color;     // w: 1 / (cosine of the full part - that)
};
struct Car {
    float4 middle;    // w: half its length
    float4 forward;   // w: half its width
};
cbuffer Frame : register(b0, space0) {
    row_major float4x4 view_projection;
    row_major float4x4 before;       // the last picture's view_projection
    row_major float4x4 cascade[CASCADES];
    float4 cascade_end;              // metres from the eye; w: 1 / size of the atlas in texels
    float4 cascade_texel;            // metres; w: 1 with shadows
    float4 eye;                      // w: seconds
    float4 forward, left, up;        // w: half width and half height at depth 1, nearest depth
    float4 to_sun;                   // w: 1 at night
    float4 sun;                      // w: wetness
    float4 sky;                      // w: rain
    float4 ground;                   // w: levels of the surroundings
    float4 fog;                      // w: per metre
    float4 air;                      // fog base, 1 / fog height, exposure, lights
    float4 size;                     // of the picture, then 1 / size
    float4 choices;                  // 1 with surroundings, 1 with occlusion, 1 with a last picture, cars
    Light lights[MOST_LIGHTS];
    Car cars[MOST_CARS];
};
Texture2D<float> shadow_map : register(t1, space0);
TextureCube<float4> surroundings : register(t2, space0);
Texture2D<float> occlusion : register(t3, space0);
Texture2D<float> scene_depth : register(t4, space0);
Texture2D<float4> last_picture : register(t5, space0);
SamplerState repeating : register(s6, space0);
SamplerState smooth : register(s7, space0);
SamplerComparisonState shading : register(s8, space0);

// Surface, as in src/render3d_types.h.
#define PLAIN 0
#define ASPHALT 1
#define GRASS 2
#define PAINT 3
#define GLASS 4
#define LAMP 5
#define RUBBER 6
#define METAL 7
#define LIT 8
#define FOLIAGE 9

static const float PI = 3.14159265;
float square(float v) { return v * v; }
float luminance(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }
float3 to_linear(float3 c) { return lerp(c / 12.92, pow(max((c + 0.055) / 1.055, 0), 2.4), step(0.04045, c)); }
float3 to_srgb(float3 c) { return lerp(c * 12.92, 1.055 * pow(max(c, 1e-6), 1 / 2.4) - 0.055, step(0.0031308, c)); }
float noise_at(float2 pixel) { return frac(52.9829189 * frac(dot(pixel, float2(0.06711056, 0.00583715)))); }
float depth_of(float device) { return up.w / max(device, 1e-7); }
float3 ray_of(float2 uv) { // its length is 1 along `forward`
    const float2 at = uv * 2 - 1;
    return forward.xyz - left.xyz * (at.x * forward.w) - up.xyz * (at.y * left.w);
}

// Haze over a ray, thinner higher up: what is left of what lies behind it, and what it adds.
float4 haze(float3 from_eye) {
    const float distance = length(from_eye);
    const float3 direction = from_eye / max(distance, 1e-4);
    const float thin = air.y, start = (eye.z - air.x) * thin, climb = direction.z * thin * distance;
    const float integral = exp(-clamp(start, -4, 20)) * (abs(climb) < 1e-3 ? 1 : (1 - exp(-clamp(climb, -20, 40))) / climb);
    const float left_over = exp(-fog.w * distance * integral);
    const float toward = saturate(dot(direction, to_sun.xyz));
    const float3 color = fog.rgb + sun.rgb * (0.05 * toward * toward + 0.16 * pow(toward, 12));
    return float4(color * (1 - left_over), left_over);
}
