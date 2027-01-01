#undef NDEBUG
#include "game_camera.h"
#include "game_hud.h"
#include "game_split_screen.h"
#include "game_projection.h"
#include "game_visibility.h"
#include "vi_presentation.h"
#include "recomp.h"
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <utility>
#include <vector>

extern "C" void scene_apply_layout(uint8_t*, recomp_context*);
extern "C" void hud_draw_needle(uint8_t*, recomp_context*);
extern "C" void display_describe_modes(uint8_t*, recomp_context*);
extern "C" extern "C" extern "C" extern "C" void draw_memory_triangles(uint8_t*, recomp_context* ctx) {
    ctx->r2 = int32_t(0x80403000);
}
// Framebuffer allocation is outside display-mode initialization's math seam.
extern "C" void heap_free_all(uint8_t*, recomp_context*) {}
extern "C" void heap_reserve_frame_buffers(uint8_t*, recomp_context* ctx) { ctx->r2 = int32_t(0x80500000); }
// Non-layout effects of scene reconfiguration are outside the rectangle seam.
extern "C" {
void scene_make_mirror(uint8_t*, recomp_context*) {}
void scene_set_plain_background(uint8_t*, recomp_context*) {}
void scene_set_visible(uint8_t*, recomp_context*) {}
void scene_set_draw_range(uint8_t*, recomp_context*) {}
void camera_set_lens_factor(uint8_t*, recomp_context*) {}
void chase_camera_set_layout_offset(uint8_t*, recomp_context*) {}
void chase_camera_set_layout_distance_scale(uint8_t*, recomp_context*) {}
void glow_set_display_size(uint8_t*, recomp_context*) {}
}
// The allocator does not affect camera math; capture its real float matrix.
std::array<float, 16> matrix;
extern "C" void scene_memory_copy_matrix(uint8_t* rdram, recomp_context* ctx) {
    for (int i = 0; i < 16; ++i) matrix[i] = std::bit_cast<float>(uint32_t(MEM_W(i * 4, ctx->r4)));
    ctx->r2 = int32_t(0x80402000);
}
int main(int argc, char** argv) {
    assert(argc == 2);
    std::vector<uint8_t> memory(8 * 1024 * 1024);
    auto* rdram = memory.data();
    std::ifstream rom(argv[1], std::ios::binary);
    assert(rom);
    rom.seekg(0x1000);
    std::vector<char> data(0x100000);
    rom.read(data.data(), data.size());
    assert(rom);
    for (size_t i = 0; i < data.size(); ++i) MEM_B(i, int32_t(0x80000400)) = data[i];
    constexpr gpr camera = int32_t(0x80400000), descriptor = camera + 0x100;
    constexpr int32_t scene = int32_t(0x800ABE40);
    auto put = [&](gpr address, int offset, float value) { MEM_W(offset, address) = std::bit_cast<uint32_t>(value); };
    // Identity view, a 60-degree vertical FOV and its tangent for CPU culling.
    put(camera, 0x10, -1); put(camera, 0x24, 1); put(camera, 8, -1);
    put(camera, 0x68, 1.04719755f); put(camera, 0x74, std::tan(1.04719755f));
    MEM_W(0, int32_t(0x8007D75C)) = int32_t(descriptor);
    auto run_camera = [&](float width, float height, float distance = 100.0f) {
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000); ctx.r4 = camera;
        ctx.r5 = std::bit_cast<uint32_t>(width);
        ctx.r6 = std::bit_cast<uint32_t>(height);
        ctx.r7 = std::bit_cast<uint32_t>(distance);
        camera_setup_projection(rdram, &ctx);
        assert(MEM_W(0, int32_t(0x8007ED68)) == int32_t(0x80402000));
        return std::bit_cast<float>(uint32_t(MEM_W(0x7C, camera)));
    };
    auto project = [&](int window_width, int window_height, float viewport_height, float pixel_aspect) {
        wdc::camera::set_output_size(window_width, window_height);
        MEM_W(0, descriptor) = 320; MEM_W(4, descriptor) = int(viewport_height);
        put(descriptor, 0x14, pixel_aspect);
        return run_camera(320, viewport_height);
    };
    const float original_extent = project(960, 720, 240, 1);
    const auto original = matrix;
    const auto original_normalize = MEM_HU(0, int32_t(0x8007ED64));
    assert(original_normalize == 40);
    wdc::visibility::configure(false, false, 4);
    project(960, 720, 240, 1);
    // Distance changes depth projection only; FOV, aspect, near plane and
    // camera-space transforms are still supplied by the original routines.
    assert(matrix[10] != original[10] && matrix[14] != original[14]);
    // BOSS also uses perspective normalization as its screen-coordinate clamp.
    // Extending the far plane must not tighten that clamp on sky vertices.
    assert(MEM_HU(0, int32_t(0x8007ED64)) == original_normalize);
    for (int i = 0; i < 16; ++i) {
        assert(std::isfinite(matrix[i]));
        if (i != 10 && i != 14) assert(matrix[i] == original[i]);
    }
    wdc::visibility::configure(false, false, 1);
    for (const auto [distance, expected] : {std::pair{100.0f, 40}, std::pair{400.0f, 10},
                                          std::pair{1200.0f, 3}}) {
        for (int scale : {1, 2, 3, 4, 8, 16, 1}) {
            wdc::visibility::configure(false, false, scale);
            run_camera(320, 240, distance);
            assert(MEM_HU(0, int32_t(0x8007ED64)) == expected);
        }
    }
    // Initialize the actual USA display descriptors, then use the real mode
    // selector and scene layout. The old fixture replaced those with one fake
    // descriptor and missed cinematic modes' different logical/buffer heights.
    // Live pause-menu NORM -> H-RES selects layout 1 (descriptor 6), also used
    // by intros/replays. E5B8 chooses an alternate descriptor within a layout;
    // it is not the pause menu's resolution choice.
    MEM_W(0, int32_t(0x80000300)) = 1; // NTSC
    recomp_context init{}; init.f_odd = &init.f0.u32h;
    init.r29 = int32_t(0x807FF000);
    display_describe_modes(rdram, &init);
    // Verify the entire table immediately after 800006E0, before scene layout.
    // The stores at 80000748/80000768 are examples for boot-default mode 0.
    constexpr int32_t boot_descriptor = int32_t(0x800AAE38);
    constexpr std::array initialized_displays{
        std::array{320, 240, 320, 240}, std::array{320, 240, 320, 240},
        std::array{256, 384, 256, 384}, std::array{320, 480, 320, 480},
        std::array{640, 240, 640, 240}, std::array{640, 480, 640, 480},
        std::array{320, 240, 320, 480}, std::array{640, 120, 640, 240},
        std::array{640, 240, 640, 480}};
    for (int mode = 0; mode < int(initialized_displays.size()); ++mode)
        for (int field = 0; field < 4; ++field)
            assert(MEM_W(field * 4, boot_descriptor + mode * 0x74) == initialized_displays[mode][field]);
    assert(MEM_W(0, int32_t(0x8007D75C)) == boot_descriptor);
    wdc::camera::set_output_size(960, 720);
    assert(std::abs(run_camera(320, 240) - original_extent) < 1e-5f);
    for (int i = 0; i < 16; ++i) assert(std::abs(matrix[i] - original[i]) < 1e-5f);
    // Inventory the selector separately from the projection cases: initialized
    // descriptors 2/4/5/7 are not selected by these layout/variant/player inputs.
    std::array<bool, 9> selected{};
    // scene_apply_layout copies the race-HUD configuration (0x18 bytes) into
    // scene+0x2C4. Record what a normal race (layout 0, mode 1) copies for
    // each player count: wdc::hud::race_panel must give mode 6 the same one.
    const gpr config = scene + 0x2C4;
    std::array<std::array<int32_t, 6>, 3> normal_config{};
    for (int players = 0; players < 3; ++players) {
        MEM_W(0, int32_t(0x8007D758)) = 0;
        MEM_W(0, int32_t(0x8007E57C)) = 0;
        MEM_W(0, int32_t(0x8007E584)) = players;
        MEM_W(0, int32_t(0x8007E5B8)) = 0;
        recomp_context ctx{}; ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000);
        scene_apply_layout(rdram, &ctx);
        assert(MEM_W(0, int32_t(0x8007D758)) == boot_descriptor + 0x74);
        for (int word = 0; word < 6; ++word) normal_config[players][word] = MEM_W(word * 4, config);
    }
    int redirected = 0;
    for (int layout = 0; layout < 8; ++layout)
        for (int variant = 0; variant < 4; ++variant)
            for (int players = 0; players < 3; ++players) {
                MEM_W(0, int32_t(0x8007D758)) = 0;
                MEM_W(0, int32_t(0x8007E57C)) = layout;
                MEM_W(0, int32_t(0x8007E584)) = players;
                MEM_W(0, int32_t(0x8007E5B8)) = variant;
                recomp_context ctx{}; ctx.f_odd = &ctx.f0.u32h;
                ctx.r29 = int32_t(0x807FF000);
                scene_apply_layout(rdram, &ctx);
                const int offset = MEM_W(0, int32_t(0x8007D758)) - boot_descriptor;
                assert(offset >= 0 && offset % 0x74 == 0 && offset / 0x74 < int(selected.size()));
                selected[offset / 0x74] = true;
                const int mode = offset / 0x74;
                if (mode == 6 || mode == 8) {
                    // Live one-player H-RES (mode 6) copies 0x8007E61C: small
                    // dial (kind 0), offsets for a doubled picture, Y shift 1.
                    if (mode == 6 && players != 2)
                        for (int word = 0; word < 6; ++word)
                            assert(MEM_W(word * 4, config) == MEM_W(word * 4, int32_t(0x8007E61C)));
                    MEM_W(0, int32_t(0x8007D75C)) = MEM_W(0, int32_t(0x8007D758));
                    assert(wdc::hud::native_layout(rdram));
                    const gpr panel = wdc::hud::race_panel(rdram, config);
                    if (mode == 6) {
                        for (int word = 0; word < 6; ++word)
                            assert(MEM_W(word * 4, panel) == normal_config[players][word]);
                        ++redirected;
                    } else {
                        // Mode 8's own entry already has no Y shift: keep it.
                        assert(MEM_W(0x10, config) == 0);
                        assert(panel == config);
                    }
                }
            }
    assert((selected == std::array{false, true, false, true, false, false, true, false, true}));
    assert(redirected > 0);
    // Preserve ROM aspect times output scale. Pixel correction 2 distinguishes
    // this contract from substituting a fixed 4:3 aspect (modes 3/6 use 2).
    for (int window_width : {720, 960, 1280, 2560}) {
        for (float pixel_aspect : {1.0f, 2.0f}) {
            for (const auto size : {std::array{0, 240}, std::array{320, 0},
                                    std::array{-1, 240}, std::array{320, -1},
                                    std::array{4097, 240}, std::array{320, 4097},
                                    std::array{0x3F800000, 300}}) {
                MEM_W(0, int32_t(0x8007D75C)) = int32_t(descriptor);
                const float expected_extent = project(window_width, 720, 240, 1) * pixel_aspect;
                auto expected_matrix = matrix;
                expected_matrix[0] /= pixel_aspect;
                // Let the ROM compute f0 with this pixel correction before the
                // hook sees malformed dimensions. Scale only horizontal terms
                // in the valid 4:3-camera reference; vertical/depth stay fixed.
                put(descriptor, 0x14, pixel_aspect);
                MEM_W(0, descriptor) = size[0]; MEM_W(4, descriptor) = size[1];
                const float extent = run_camera(320, 240);
                if (!std::isfinite(extent) || std::abs(extent - expected_extent) >= 1e-5f) {
                    std::cerr << "fallback size " << size[0] << 'x' << size[1]
                              << ", window " << window_width << ", pixel correction " << pixel_aspect
                              << ": cull extent " << extent << ", expected " << expected_extent << '\n';
                    return 1;
                }
                for (int i = 0; i < 16; ++i) assert(std::abs(matrix[i] - expected_matrix[i]) < 1e-5f);
            }
        }
    }
    // Independent ROM/VI measurements: expected values must not be derived
    // from the same logical-dimension fields the production hook consumes.
    struct Display { int mode, width, height, buffer_width, buffer_height, sampled_height; };
    constexpr std::array displays{
        Display{1, 320, 240, 320, 240, 240}, Display{3, 320, 480, 320, 480, 476},
        Display{6, 320, 240, 320, 480, 240}, Display{8, 640, 240, 640, 480, 240}};
    bool proportions_match = true;
    for (int window_width : {720, 960, 1280, 2560}) {
        wdc::camera::set_output_size(window_width, 720);
        for (int layout : {0, 1, 3}) for (int variant : {0, 1}) for (int players : {0, 2}) {
            if (layout == 3 && players == 2) continue;
            MEM_W(0, int32_t(0x8007D758)) = 0;
            MEM_W(0, int32_t(0x8007E57C)) = layout;
            MEM_W(0, int32_t(0x8007E584)) = players;
            MEM_W(0, int32_t(0x8007E5B8)) = variant;
            recomp_context ctx{}; ctx.f_odd = &ctx.f0.u32h;
            ctx.r29 = int32_t(0x807FF000);
            scene_apply_layout(rdram, &ctx);
            const gpr active = MEM_W(0, int32_t(0x8007D758));
            const int mode = layout == 1 ? (variant ? 8 : 6) : (variant ? 3 : 1);
            assert(active == int32_t(0x800AAE38) + mode * 0x74);
            const auto& expected = displays[layout == 1 ? 2 + variant : variant];
            assert(expected.mode == mode);
            assert(MEM_W(0, active) == expected.width && MEM_W(4, active) == expected.height);
            assert(MEM_W(8, active) == expected.buffer_width && MEM_W(12, active) == expected.buffer_height);
            // Model the frame boundary publishing the selected descriptor.
            MEM_W(0, int32_t(0x8007D75C)) = active;
            const float width = float(MEM_W(8, scene));
            const float height = float(MEM_W(12, scene));
            ctx.r4 = camera;
            ctx.r5 = std::bit_cast<uint32_t>(width);
            ctx.r6 = std::bit_cast<uint32_t>(height);
            ctx.r7 = std::bit_cast<uint32_t>(100.0f);
            camera_setup_projection(rdram, &ctx);
            // Decode the actual ROM-initialized OSViMode, as the runtime does
            // when publishing a VI. Exercise both fields of interlaced modes.
            for (int field : {0, 1}) {
                RT64::VI vi{};
                vi.status.word = uint32_t(MEM_W(0x28, active));
                vi.width = uint32_t(MEM_W(0x2C, active));
                vi.hRegion.word = uint32_t(MEM_W(0x40, active));
                vi.xTransform.word = uint32_t(MEM_W(0x44, active));
                vi.yTransform.word = uint32_t(MEM_W(0x50 + field * 0x14, active));
                vi.vRegion.word = uint32_t(MEM_W(0x54 + field * 0x14, active));
                vi.vCurrentLine = field;
                const auto sampled = vi.fbSize();
                assert(unsigned(sampled.x) == unsigned(expected.width));
                assert(unsigned(sampled.y) == unsigned(expected.sampled_height));
                const float source = float(sampled.x) / float(sampled.y);
                // Same target/source cancellation as Renderer::sync_settings and
                // WorkloadQueue. The real presenter supplies physical output bounds.
                const float target = source * wdc::camera::width_scale();
                const float scale_x = target / source;
                const auto viewport = wdc::test::vi_viewport(vi, window_width, 720, scale_x, 1);
                const float output_aspect = viewport[2] / viewport[3];
                const float viewport_fraction = (width / expected.width) / (height / expected.height);
                const float displayed_ratio = matrix[0] / matrix[5] * (width / height) * output_aspect / source;
                // RT64 estimates mode 3's sampled height as 476, retaining its
                // existing four-row trim of the logical 480-line menu picture.
                const float expected_ratio = float(expected.sampled_height) / expected.height;
                if (!std::isfinite(displayed_ratio) || std::abs(displayed_ratio - expected_ratio) >= 1e-5f) {
                    std::cerr << "mode " << mode << ", window " << window_width
                              << ", field " << field << ": displayed width/height " << displayed_ratio
                              << ", expected " << expected_ratio << ", VI aspect " << source << '\n';
                    proportions_match = false;
                }
                const float aspect = output_aspect * viewport_fraction;
                const float tangent = std::bit_cast<float>(uint32_t(MEM_W(0x74, camera)));
                const float extent = std::bit_cast<float>(uint32_t(MEM_W(0x7C, camera)));
                const float expected_extent = tangent * aspect;
                if (!std::isfinite(extent) || std::abs(extent / expected_extent - 1) >= 1e-5f) {
                    std::cerr << "mode " << mode << ", window " << window_width
                              << ", field " << field << ": cull extent " << extent
                              << ", expected " << expected_extent << '\n';
                    proportions_match = false;
                }
                if ((window_width == 960 || window_width == 1280) && players == 0 && layout != 3 && field == 0) {
                    std::cout << "mode " << mode << ", window " << window_width << ": VI " << unsigned(sampled.x) << 'x' << unsigned(sampled.y)
                              << ", source " << source << ", target " << target
                              << ", presented aspect " << output_aspect << '\n';
                }
            }
            for (int i = 1; i < 16; ++i) assert(std::abs(matrix[i] - original[i]) < 1e-5f);
        }
    }
    if (!proportions_match) return 1;
    MEM_W(0, int32_t(0x8007D75C)) = int32_t(descriptor);
    const float wide_extent = project(1920, 1080, 240, 1);
    // The horizontal FOV grows while vertical projection/depth stay identical.
    assert(std::abs(wide_extent / original_extent - 4.0f / 3.0f) < 1e-5f);
    assert(std::abs(matrix[0] / original[0] - 0.75f) < 1e-5f);
    for (int i = 1; i < 16; ++i) assert(std::abs(matrix[i] - original[i]) < 1e-5f);
    // A point outside the original horizontal clip plane enters the wide view.
    const float x = 1.1f / original[0];
    assert(x * original[0] > 1 && x * matrix[0] < 1);
    const auto wide = matrix;
    project(1920, 1080, 480, 2); // non-square-pixel menus use the same TV aspect
    for (int i = 0; i < 16; ++i) assert(std::abs(matrix[i] - wide[i]) < 1e-5f);
    project(2560, 1080, 240, 1);
    assert(std::abs(matrix[0] / original[0] - 0.5625f) < 1e-5f);
    project(720, 960, 240, 1);
    assert(std::abs(matrix[0] - original[0]) < 1e-5f);
    // Invalid output must reset a previously wide camera, independently of
    // the narrow-window case above. Check the real projection and cull extent.
    for (const auto dimensions : {std::array{0, 0}, std::array{0, 1080},
                                 std::array{1920, 0}, std::array{-1, 1080},
                                 std::array{1920, -1}, std::array{-1, -1}}) {
        project(2560, 1080, 240, 1);
        assert(wdc::camera::width_scale() > 1);
        const float extent = project(dimensions[0], dimensions[1], 240, 1);
        assert(wdc::camera::width_scale() == 1);
        assert(std::abs(extent - original_extent) < 1e-5f);
        for (int i = 0; i < 16; ++i) assert(std::abs(matrix[i] - original[i]) < 1e-5f);
    }
    // Exercise the ROM's scene layout, including half-screen partitions.
    for (int players : {0, 1, 2}) {
        MEM_W(0, descriptor) = 320; MEM_W(4, descriptor) = 240;
        MEM_W(8, descriptor) = 320; MEM_W(12, descriptor) = 240;
        MEM_W(0, int32_t(0x8007D758)) = 0;
        MEM_W(0, int32_t(0x8007E5B8)) = 0;
        MEM_W(0, int32_t(0x8007E57C)) = players == 1 ? 0 : 1;
        MEM_W(0, int32_t(0x8007E578)) = -1; // force reconfiguration
        MEM_W(0, int32_t(0x8007E584)) = players == 0 ? 0 : 2;
        recomp_context ctx{}; ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = int32_t(0x807FF000);
        scene_apply_layout(rdram, &ctx);
        assert(MEM_W(0, scene) == 0 && MEM_W(4, scene) == 0);
        if (players == 0) {
            assert(MEM_W(8, scene) == 320 && MEM_W(12, scene) == 240);
        } else if (players == 1) {
            assert(MEM_W(8, scene) == 320 && MEM_W(12, scene) == 119);
            assert(MEM_W(4, scene + 0x2830) == 120);
        } else {
            assert(MEM_W(8, scene) == 159 && MEM_W(12, scene) == 240);
            assert(MEM_W(0, scene + 0x2830) == 160);
        }
    }
    // Two players in every window: what the setting asks for is what the ROM's layout
    // makes of it, the halves do not touch, and each shows round things round.
    {
        namespace split = wdc::split_screen;
        const auto put_word = [&](uint32_t at, int32_t value) { MEM_W(0, int32_t(at)) = value; };
        struct Window { int width, height; bool wide; };
        for (const Window& window : {Window{960, 720, false}, Window{1280, 720, true}, Window{1280, 800, true}, Window{2520, 1080, true}})
            for (const auto choice : {split::Layout::Auto, split::Layout::Stacked, split::Layout::SideBySide, split::Layout::Console}) {
                wdc::camera::set_output_size(window.width, window.height);
                split::chosen = choice;
                const int layout = split::begin_race(0);
                const bool beside = choice == split::Layout::SideBySide || (choice == split::Layout::Auto && window.wide);
                assert(layout == int(beside));
                put_word(0x8007D758, 0); put_word(0x8007E5B8, 0);
                put_word(0x8007E57C, layout); put_word(0x8007E578, -1); put_word(0x8007E584, 2);
                recomp_context ctx{}; ctx.f_odd = &ctx.f0.u32h;
                ctx.r29 = int32_t(0x807FF000);
                scene_apply_layout(rdram, &ctx);
                const gpr active = MEM_W(0, int32_t(0x8007D758));
                put_word(0x8007D75C, int32_t(active));
                struct Rect { int left, top, width, height; } views[2];
                for (int i : {0, 1}) {
                    const gpr view = scene + i * 0x2830;
                    views[i] = {MEM_W(0, view), MEM_W(4, view), MEM_W(8, view), MEM_W(12, view)};
                    const auto& v = views[i];
                    assert(v.left >= 0 && v.top >= 0 && v.width > 0 && v.height > 0 && v.left + v.width <= 320 && v.top + v.height <= 240);
                    const float extent = run_camera(float(v.width), float(v.height));
                    const float shape = float(v.width) / 320 * float(window.width) / (float(v.height) / 240 * float(window.height));
                    assert(std::abs(matrix[5] / matrix[0] / shape - 1) < 1e-4f);
                    assert(std::abs(extent / (std::tan(1.04719755f) * shape) - 1) < 1e-4f);
                }
                assert(beside ? views[0].left + views[0].width <= views[1].left : views[0].top + views[0].height <= views[1].top);
                // Nothing to follow until the setting or the window changes; then the other layout is requested.
                put_word(0x8007E574, 4);
                put_word(0x8007E584, 2);
                put_word(0x8007E57C, layout);
                split::follow_settings(rdram);
                assert(MEM_W(0, int32_t(0x8007E57C)) == layout);
                split::chosen = beside ? split::Layout::Stacked : split::Layout::SideBySide;
                split::follow_settings(rdram);
                const bool followed = choice != split::Layout::Console;
                assert(globals::next_scene_layout(rdram) == (followed ? int(!beside) : layout));
            }
        split::chosen = split::Layout::Console;
        wdc::camera::set_output_size(960, 720);
        put_word(0x8007D75C, int32_t(descriptor));
    }
    // The gauge uses rectangle artwork but a BOSS screen-space triangle for
    // its needle. Exercise the real builder with the stationary Hawaii needle
    // captured in a live run, plus the ROM's doubled horizontal coordinate mode.
    constexpr gpr points = int32_t(0x80404000), triangle = int32_t(0x80403000);
    const std::array<int, 3> needle_x{986, 1006, 861};
    const std::array<int, 3> needle_y{697, 719, 838};
    for (int shift : {0, 1}) {
        MEM_W(8, descriptor) = 320 << shift;
        MEM_W(0, int32_t(0x8007FE80)) = shift;
        MEM_W(0, int32_t(0x8007FE84)) = 0;
        for (int i = 0; i < 3; ++i) {
            MEM_W(i * 16, points) = needle_x[i];
            MEM_W(i * 16 + 4, points) = needle_y[i];
            MEM_W(i * 16 + 8, points) = 192 + i * 256;
            MEM_W(i * 16 + 12, points) = -128;
        }
        for (int placement : {0, 1, 2}) for (int width : {720, 960, 1280, 2560}) {
            wdc::hud::set_placement(placement);
            wdc::camera::set_output_size(width, 720);
            const float scale = wdc::camera::width_scale();
            MEM_W(0, int32_t(0x8007ED84)) = int32_t(0x80405000);
            MEM_W(0, int32_t(0x8007FE74)) = int32_t(0x80408000);
            MEM_W(0, int32_t(0x8007E570)) = scene;
            MEM_W(0, scene) = 0; MEM_W(8, scene) = 320 << shift;
            recomp_context ctx{}; ctx.f_odd = &ctx.f0.u32h;
            ctx.r29 = int32_t(0x807FF000); ctx.r4 = int32_t(0x80080578);
            ctx.r5 = points; ctx.r6 = points + 16; ctx.r7 = points + 32;
            wdc::hud::race_begin(rdram);
            assert(uint32_t(MEM_W(0, int32_t(0x80407FC0))) == wdc::hud::marker);
            assert(MEM_W(4, int32_t(0x80407FC0)) == (320 << shift));
            hud_draw_needle(rdram, &ctx);
            wdc::hud::race_end(rdram);
            assert(uint32_t(MEM_W(0, int32_t(0x80407F80))) == wdc::hud::marker);
            assert(uint32_t(MEM_W(4, int32_t(0x80407F80))) == wdc::hud::end_marker);
            const auto closed_cursor = MEM_W(0, int32_t(0x8007ED84));
            wdc::hud::race_end(rdram); // Merge-label-only path must not emit a second close.
            assert(MEM_W(0, int32_t(0x8007ED84)) == closed_cursor);
            for (int i = 0; i < 3; ++i) {
                const int x = MEM_H(0x10 + i * 16, triangle);
                const float center = float(640 << shift);
                // After RT64 stretches raw triangles, their x must match the
                // centred, unstretched rectangle path (within half a subpixel).
                const float travel = placement == 0 ? 0 :
                    (placement == 1 ? std::min(scale, 4.0f / 3.0f) : scale) - 1;
                const float rectangle_x = center * scale + (needle_x[i] << shift) - center + center * travel;
                assert(std::abs(x * scale - rectangle_x) <= 0.51f * scale);
                assert(MEM_H(0x12 + i * 16, triangle) == needle_y[i]);
                assert(MEM_H(0x18 + i * 16, triangle) == 192 + i * 256);
                assert(MEM_H(0x1A + i * 16, triangle) == -128);
                assert(MEM_W(i * 16, points) == needle_x[i]);
            }
        }
    }
    // The needle builder shifts Y by 0x8007FE84. In mode 6 the scene copy
    // has 1 there, which the race HUD ignores when wdc::hud::native_layout holds,
    // so the needle keeps its normal-layout Y at 4:3 and 16:9. Mode 3 is a
    // real 480-line menu: the query leaves the flag and the doubled Y stays.
    struct NeedleY { int logical_h, buffer_h, flag, kept_shift; };
    for (const NeedleY& ycase : {NeedleY{240, 480, 1, 0}, NeedleY{480, 480, 1, 1}, NeedleY{240, 480, 0, 0}}) {
        MEM_W(0, int32_t(0x8007D75C)) = int32_t(descriptor);
        MEM_W(0, descriptor) = 320;
        MEM_W(4, descriptor) = ycase.logical_h;
        MEM_W(8, descriptor) = 320;
        MEM_W(12, descriptor) = ycase.buffer_h;
        MEM_W(0, int32_t(0x8007FE80)) = 0;
        MEM_W(0, int32_t(0x8007FE84)) = ycase.flag;
        for (int i = 0; i < 3; ++i) {
            MEM_W(i * 16, points) = needle_x[i];
            MEM_W(i * 16 + 4, points) = needle_y[i];
            MEM_W(i * 16 + 8, points) = 192 + i * 256;
            MEM_W(i * 16 + 12, points) = -128;
        }
        for (int width : {960, 1280}) {
            wdc::hud::set_placement(1);
            wdc::camera::set_output_size(width, 720);
            const float scale = wdc::camera::width_scale();
            MEM_W(0, int32_t(0x8007ED84)) = int32_t(0x80405000);
            MEM_W(0, int32_t(0x8007FE74)) = int32_t(0x80408000);
            MEM_W(0, int32_t(0x8007E570)) = scene;
            MEM_W(0, scene) = 0; MEM_W(8, scene) = 320;
            recomp_context ctx{}; ctx.f_odd = &ctx.f0.u32h;
            ctx.r29 = int32_t(0x807FF000); ctx.r4 = int32_t(0x80080578);
            ctx.r5 = points; ctx.r6 = points + 16; ctx.r7 = points + 32;
            // As the race HUD does before it draws the needle.
            MEM_W(0, int32_t(0x8007FE84)) = wdc::hud::native_layout(rdram) ? 0 : ycase.flag;
            wdc::hud::race_begin(rdram);
            hud_draw_needle(rdram, &ctx);
            wdc::hud::race_end(rdram);
            for (int i = 0; i < 3; ++i) {
                const int x = MEM_H(0x10 + i * 16, triangle);
                const float center = 640.0f;
                const float travel = std::min(scale, 4.0f / 3.0f) - 1.0f;
                const float rectangle_x = center * scale + needle_x[i] - center + center * travel;
                assert(std::abs(x * scale - rectangle_x) <= 0.51f * scale);
                assert(MEM_H(0x12 + i * 16, triangle) == int16_t(needle_y[i] << ycase.kept_shift));
                assert(MEM_H(0x18 + i * 16, triangle) == 192 + i * 256);
                assert(MEM_H(0x1A + i * 16, triangle) == -128);
            }
        }
    }
    std::cout << "PASS: ROM camera, layout and gauge triangle preserve proportions\n";
}
