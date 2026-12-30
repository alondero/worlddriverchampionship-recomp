#include "game_projection.h"
#include "log.h"

#include "game_camera.h"
#include "game_visibility.h"
#include "guest_code.h"
#include "guest_memory.h"
#include "guest_globals.h"
#include "guest_layouts.h"
#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>

extern "C" {
void rotation_view(uint8_t*, recomp_context*);
void sdk_guPerspectiveF(uint8_t*, recomp_context*);
void rotation_scale(uint8_t*, recomp_context*);
void sdk_guMtxCatF(uint8_t*, recomp_context*);
void scene_memory_copy_matrix(uint8_t*, recomp_context*);
}

namespace {
using layout::Camera, layout::Display;

constexpr int frame_bytes = 0x28; // of the original function
constexpr float world_to_boss = 32.0f;
constexpr float original_aspect = 4.0f / 3.0f;
constexpr int32_t max_display_dimension = 4096;

float guest_float(const uint8_t* rdram, gpr address, int offset = 0) {
    return std::bit_cast<float>(uint32_t(MEM_W(offset, address)));
}

gpr float_argument(float value) {
    return std::bit_cast<int32_t>(value);
}

float enhanced_aspect(const uint8_t* rdram, gpr descriptor, float viewport_aspect, float rom_aspect) {
    const int32_t width = MEM_W(Display::width, descriptor);
    const int32_t height = MEM_W(Display::height, descriptor);
    if (width > 0 && width <= max_display_dimension && height > 0 && height <= max_display_dimension)
        return viewport_aspect * (float(height) / float(width)) * original_aspect * wdc::camera::width_scale();

    static std::atomic_flag warned;
    if (!warned.test_and_set())
        wdc::log(wdc::LogLevel::Warn, "[wdc] invalid camera display size: %d x %d; scaling ROM aspect\n", width, height);
    return rom_aspect * wdc::camera::width_scale();
}
}

// See the projection contract in docs/reference/renderer.md for the guest
// fields, helper effects and supported input domain. The translated helpers
// still take the original o32 arguments in the current game-thread context.
void wdc::camera::setup_projection(uint8_t* rdram, recomp_context* ctx, ProjectionPolicy policy) {
    const bool enhanced = policy == ProjectionPolicy::Enhanced;
    const gpr camera = ctx->r4;
    const float viewport_width = std::bit_cast<float>(uint32_t(ctx->r5));
    const float viewport_height = std::bit_cast<float>(uint32_t(ctx->r6));
    const float original_distance = std::bit_cast<float>(uint32_t(ctx->r7));
    const gpr caller_stack = ctx->r29;
    const gpr return_address = ctx->r31;
    wdc_require_guest_range(camera, Camera::bytes, 4);

    // Retain the guest frame depth for existing helpers. The only caller
    // stores are the three outgoing perspective arguments required by o32.
    ctx->r29 = ADD32(caller_stack, -frame_bytes);
    ctx->r4 = globals::view_matrix;
    ctx->r5 = camera;
    rotation_view(rdram, ctx);

    const gpr descriptor = globals::display(rdram);
    wdc_require_guest_range(descriptor, Display::picture_aspect, 4);
    const float viewport_aspect = viewport_width / viewport_height;
    const float rom_aspect = viewport_aspect * guest_float(rdram, descriptor, Display::pixel_aspect);
    const float aspect = enhanced ? enhanced_aspect(rdram, descriptor, viewport_aspect, rom_aspect) : rom_aspect;
    const float horizontal_extent = guest_float(rdram, camera, Camera::tangent) * aspect;
    MEM_W(Camera::horizontal_extent, camera) = float_argument(horizontal_extent);

    const float fov_degrees = guest_float(rdram, camera, Camera::half_angle) * guest_float(rdram, globals::half_angle_to_fov_degrees);
    const float far_distance = enhanced ? original_distance * wdc::visibility::distance_scale() : original_distance;
    const float far_plane = far_distance * world_to_boss;
    wdc::guest::argument(rdram, ctx, 5) = float_argument(world_to_boss);
    wdc::guest::argument(rdram, ctx, 6) = float_argument(far_plane);
    wdc::guest::argument(rdram, ctx, 7) = float_argument(1.0f);
    ctx->r4 = globals::projection_matrix;
    ctx->r5 = globals::perspective_scale;
    ctx->r6 = float_argument(fov_degrees);
    ctx->r7 = float_argument(aspect);
    sdk_guPerspectiveF(rdram, ctx);

    // BOSS uses perspNorm to clamp projected coordinates as well as for
    // reciprocal W. Preserve its original range while extending the matrix.
    if (enhanced && std::isfinite(original_distance) && original_distance >= 0) {
        const float sum = world_to_boss + original_distance * world_to_boss;
        globals::perspective_scale(rdram) = uint16_t(std::clamp(131072.0 / double(sum), 1.0, 65535.0));
    }

    ctx->r4 = globals::view_matrix;
    ctx->r5 = float_argument(world_to_boss);
    rotation_scale(rdram, ctx);
    ctx->r4 = globals::view_matrix;
    ctx->r5 = globals::projection_matrix;
    ctx->r6 = globals::view_projection_matrix;
    sdk_guMtxCatF(rdram, ctx);
    ctx->r4 = globals::view_projection_matrix;
    scene_memory_copy_matrix(rdram, ctx);
    globals::scene_view_matrix(rdram) = ctx->r2;

    ctx->r1 = code::variables_upper_half;
    ctx->r29 = caller_stack;
    ctx->r31 = return_address;
}

// camera_setup_projection(camera): sets up its projection, with the port's wider view.
extern "C" void camera_setup_projection(uint8_t* rdram, recomp_context* ctx) {
    wdc::camera::setup_projection(rdram, ctx, wdc::camera::ProjectionPolicy::Enhanced);
}
