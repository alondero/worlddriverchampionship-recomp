# Dependency patch inventory

This directory is the only place for local diffs against pinned public
submodules. The first two entries are toolchain compatibility patches carried
forward from both sibling ports because they are required to compile the
pinned RT64 tree with MinGW on Windows. The build applies the shared RT64 and RSP changes on both desktop platforms,
including when the player selects original presentation.

## Rules

1. Start from the exact submodule commit recorded by Git.
2. Reproduce the problem with the smallest host, ROM, or renderer case.
3. Decide whether it is WDC policy, a temporary platform fix, or an upstream
   defect.
4. Add the smallest numbered patch and a focused test where possible.
5. Append it to its dependency's series in [`series.txt`](series.txt), with a
   platform only when it must not apply everywhere, and add it to this
   inventory.
6. Verify a clean submodule can apply the full series and that a second run is
   idempotent: `python -B scripts/patch_series.py --platform windows` (or
   `linux`) twice.

[`series.txt`](series.txt) is the only list of patches, their order and their
platforms. `scripts/patch_series.py` rejects a patch file it does not list, a
listed file that is missing, a duplicate, and a second series for the same
directory. `build.ps1` applies the `windows` series and `build.sh` the series of
its host, so the build scripts name no patch files. The tool owns
the paths a series writes: it restores them to the submodule's pinned index
state, removes the files the series creates, and applies the patches in order.
Local edits to paths a series does not touch are preserved, and a patch that no
longer fits the pinned tree fails the build. Git's reverse-applicability probe
cannot be used on its own here, because patch 0016 rewrites the clipping call
that patch 0014 added; the reverse check for 0014 fails even when its changes
are present.

Each submodule receives exactly one series, so a second run for the same
submodule can never restore away the changes of the first run. Windows-only
patches sit inside the series of their own submodule.

The sibling projects demonstrate useful patch categories—scheduler/VI/audio,
RDRAM, frontend integration, interpolation, and Android compatibility—but
their hunks may contain game-specific assumptions. Do not import them before
the WDC runtime demonstrates the same need.

## Patch inventory

| Patch | Dependency | Host | Purpose |
| --- | --- | --- | --- |
| `0004-plume-d3d12-mingw-com-abi-struct-return.patch` | RT64/Plume | Windows | Adapt D3D12 COM struct-return calls for MinGW's ABI. |
| `0005-rt64-mingw-gcc-compat.patch` | RT64 | Windows | Compile RT64's texture hasher with MinGW GCC. |
| `0006-runtime-lle-interrupt-ownership.patch` | N64ModernRuntime | All | Allow the BOSS renderer to own SP/DP completion and intermediate interrupts. |
| `0007-rsprecomp-boss-support.patch` | N64Recomp | All | COP0 callbacks with instruction addresses on reads, CFC2/CTC2, exhaustive indirect dispatch option, fail-loud unsupported instructions. |
| `0008-runtime-controller-pak-kind.patch` | N64ModernRuntime | All | Expose the ControllerPak enum for status reporting; WDC owns block storage and retains its ROM filesystem. |
| `0009-runtime-host-config-storage.patch` | N64ModernRuntime | Desktop | Let the overlay use configuration schemas without overwriting host-owned graphics.json. |
| `0010-frontend-enum-wrap.patch` | RecompFrontend | Desktop | Wrap resolution/other choices to fit the overlay's option column. |
| `0011-frontend-runtime-compat.patch` | RecompFrontend | Desktop | Use the shipped event header, match the pinned runtime renderer callback, and link the FreeType DLL with MinGW. |
| `0012-frontend-host-services.patch` | RecompFrontend | Desktop | Allow main-thread SDL services and an explicit executable-relative asset directory. |
| `0013-runtime-rsp-unsigned-packed-loads.patch` | N64ModernRuntime | All | Zero-extend packed vector load bytes before shifting; fixes BOSS shade coefficients for values above 127. |
| `0014-rt64-rdp-screen-clipping.patch` | RT64 | All | Clip reconstructed off-screen vertices in RDP screen space before GPU submission. |
| `0015-rt64-raw-triangle-scissor.patch` | RT64 | All | Scale raw-triangle scissors in the same framebuffer space as their vertices. |
| `0016-rt64-rdp-edge-trapezoids.patch` | RT64 | All | Rebuild raw RDP triangles from their H/M/L edges instead of three extrapolated corners. |
| `0020-rt64-opaque-subpixel-coverage.patch` | RT64 | All | Bound opaque-surface coverage expansion to conceal subpixel background slivers when upscaling. |
| `0017-frontend-host-input.patch` | RecompFrontend | Desktop | Expose single-event/batch handling for the host SDL loop; handle failed or duplicate opens and disconnects, use the controller profile for binding cancellation and bound deadzone. |
| `0018-runtime-rsp-dma-rounding.patch` | N64ModernRuntime | All | Round inclusive RSP DMA lengths to eight-byte words; prevents stale stereo frames at BOSS audio block boundaries. |
| `0019-runtime-developer-thread-snapshots.patch` | N64ModernRuntime | All | Validate the live thread roster and remove/repair native context pointers for developer RAM checkpoints. |
| `0021-runtime-protected-function-replacements.patch` | N64ModernRuntime | Desktop | Reject ordinary and forced replacements for host functions explicitly protected by the port. |
| `0023-rt64-explicit-presentation.patch` | RT64 | All | Submit a requested screen update even when VI and framebuffer change detection finds no changes. |
| `0027-rt64-interior-triangle-batch.patch` | RT64 | All | Submit wholly interior raw triangle batches directly from their decoded attributes. |
| `0030-rt64-palette-membership.patch` | RT64 | All | Collect palette membership in batches and hash consecutive used palette entries together. |
| `0033-rt64-rdp-singular-w-coverage.patch` | RT64 | All | Preserve RDP screen-space coverage when reciprocal W is singular or negative inside the visible triangle. |
| `0034-rt64-workload-timing-observer.patch` | RT64 | All | Expose workload device timestamps, host fence waits, and successful presents to optional observers. |
| `0035-rt64-blank-texture-fallback.patch` | RT64 | All | Sample a blank texture for tiles without a texture instead of a descriptor that may never have been written. |
| `0037-rt64-llvmpipe-lod-textures.patch` | RT64 | All | Keep a branch around the first texture so llvmpipe does not crash when LOD selects different tiles. |
| `0038-rt64-replaced-framebuffer-memory.patch` | RT64 | All | Load textures from RDRAM where the CPU has replaced an old framebuffer. |
| `0039-rt64-texture-packs-anisotropy.patch` | RT64 | All | Texture packs for repainted palettes, anisotropic filtering of textures without mipmaps, and shaders that rebuild with their includes. |
| `0040-rt64-picture-hooks.patch` | RT64 | All | Let the port draw the game's finished picture to its own framebuffer before it reaches the swap chain. |
| `0043-rt64-farthest-primitive-depth.patch` | RT64 | All | Draw every pixel of triangles at the farthest primitive depth. |
| `0044-runtime-rsp-word-access.patch` | N64ModernRuntime | All | Access aligned DMEM by words in translated RSP code. |
| `0045-rt64-rdp-cpu-cost.patch` | RT64 | All | Lower the CPU cost of raw RDP commands. |
| `0046-rt64-fill-hook.patch` | RT64 | All | Let the port draw a filled rectangle of a color image itself, at its place among the game's commands. |
| `0047-frontend-narrow-windows.patch` | RecompFrontend | All | Fit the settings into windows narrower than 16:9 and give eleven tabs room. |
| `0041-plume-texture-readback.patch` | RT64/Plume | All | Copy a texture into a buffer, on Vulkan and Direct3D 12. |
| `0036-plume-vulkan-scissor-offset.patch` | RT64/Plume | All | Clamp scissor rectangles to the non-negative offsets Vulkan requires. |
| `0031-runtime-receive-message-destination.patch` | N64ModernRuntime | All | Receive a live queue message into caller-owned storage. |
| `0032-rt64-additive-framebuffer-blend.patch` | RT64 | All | Preserve the destination color in forced one-cycle additive blends. |
| `0022-runtime-swap-presentation.patch` | N64ModernRuntime | All | Queue framebuffer swaps independently of VI retrace and invalidate queued retraces when swap presentation takes over. |
| `0024-runtime-render-queue-memory.patch` | N64ModernRuntime | All | Keep message operations on the live scheduler queues, whatever RAM image calls them. |
| `0025-runtime-task-memory.patch` | N64ModernRuntime | All | Carry the submitting guest memory image with each graphics task. |
| `0026-runtime-graphics-fence.patch` | N64ModernRuntime | All | Let a game thread wait for the graphics actions it has queued. |
| `0028-runtime-aligned-rsp-dma.patch` | N64ModernRuntime | All | Bulk-copy whole words between aligned word-swapped RSP DMEM and guest RAM. |
| `0029-runtime-rsp-vector-access.patch` | N64ModernRuntime | All | Precompute vector element shuffle masks and transfer aligned whole RSP vectors with a word reversal. |

## Application matrix

| Build path | Applied patches |
| --- | --- |
| Linux | 0006, 0007, 0008, 0009, 0010, 0011, 0012, 0013, 0018, 0019, 0021, 0031, 0022, 0024, 0025, 0026, 0028, 0029, 0042, 0044, 0014, 0015, 0016, 0020, 0023, 0027, 0030, 0032, 0033, 0034, 0035, 0037, 0038, 0039, 0040, 0043, 0045, 0046, 0036, 0041, 0017, 0047 |
| Windows | 0005, 0004, 0006, 0007, 0008, 0009, 0010, 0011, 0012, 0013, 0018, 0019, 0021, 0031, 0022, 0024, 0025, 0026, 0028, 0029, 0042, 0044, 0014, 0015, 0016, 0020, 0023, 0027, 0030, 0032, 0033, 0034, 0035, 0037, 0038, 0039, 0040, 0043, 0045, 0046, 0036, 0041, 0017, 0047 |
| Android | none yet |

Both desktop builds compile patch 0023. Its force-present argument defaults
to false and is set only on explicit screen actions. The original VI change
detection still handles ordinary retrace. See the
[swap and frozen-pixel controls](https://github.com/alondero/worlddriverchampionship-recomp/pull/61#issuecomment-7048598898).

The following optimizations run at every frame rate. The implementation links identify the affected paths. The
[original Deck trials and differential checks](https://github.com/alondero/worlddriverchampionship-recomp/pull/61#issuecomment-7048978802)
record the vector and palette controls. The [clipping and DMA trials](https://github.com/alondero/worlddriverchampionship-recomp/pull/61#issuecomment-7048557820) compare both changes with their immediate predecessors.

- [0027, interior triangle batches](0027-rt64-interior-triangle-batch.patch)
- [0028, aligned DMA](0028-runtime-aligned-rsp-dma.patch)
- [0029, vector loads and swizzles](0029-runtime-rsp-vector-access.patch)
- [0030, palette membership and hashing](0030-rt64-palette-membership.patch)

The ROM-free palette test compares production patch 0030 directly with the
pinned header. Patch 0023's enqueue result depends on RT64's live framebuffer
change detection and present queue. Patch 0027's fast path consumes decoded
attributes inside RT64's stateful RDP command processor. Host-only predicate
tests would miss the actual queued swap or submitted vertices. Desktop CI
applies both patches. Their GPU coverage is manual and outside CI. See the
[manual run evidence](https://github.com/alondero/worlddriverchampionship-recomp/pull/61#issuecomment-7052676512)
for ordered swaps, triangle headers and framebuffer pixels with patches 0023 and 0027.

The BOSS options default off; existing runtime renderers retain their original
interrupt behavior. Patches are checked against the pinned dependency commits.

Patch 0021 adds opt-in protection for native host functions. Both the pin
and [upstream mod loader](https://github.com/N64Recomp/N64ModernRuntime/blob/main/librecomp/src/mods.cpp)
use zero ROM size to reject rebuilding a base function with hooks. Their
replacement path can still redirect that function and attach hooks to a live
replacement. The port protects its projection and depth-sort entries before
overlay loading. `wdc_projection_runtime` and `wdc_depth_sort_runtime`
exercise the pinned loader with synthetic code mods and verify that an
ordinary ROM entry retains the normal lifecycle.

Patch 0013 has a synthetic DMEM reproducer in
`tests/test_rsp_packed_loads.cpp`. The pinned runtime and upstream
[N64ModernRuntime helper](https://github.com/N64Recomp/N64ModernRuntime/blob/main/librecomp/include/librecomp/rsp_vu_impl.hpp)
both use signed `RSP_MEM_B` for packed loads. For example, LUV reads `0x80`
as `-128` and shifts it to `0xC000`; the correct result is `0x4000`.
The original [ares implementation](https://github.com/ares-emulator/ares/blob/master/ares/n64/rsp/interpreter-vpu.cpp)
reads unsigned DMEM bytes. LFV and LHV share the faulty seven-bit conversion;
LPV's eight-bit conversion keeps the same final bits while using an unsigned
operand. The patch changes these five reads to `RSP_MEM_BU`, preserving the
existing addressing, element selection, and DMEM wrapping.

Patch 0018 has a synthetic two-block audio reproducer in
`tests/test_rsp_dma.cpp`. It corrects both RSP DMA helpers' inclusive length
conversion to transfer whole eight-byte words, matching ares. The pinned and
current upstream runtime instead copy the exact byte count, leaving a stale
stereo frame at BOSS synthesis boundaries. See the
[audio evidence](../docs/reference/audio.md) for the measured transfer pattern,
upstream comparison and captured-task replay. No generated code changes are
needed: generated BOSS code includes these helpers. Its RDRAM writes reach
`dma_dmem_to_rdram` through `wdc_boss_dma_write` (`src/boss_dma.h`), which
journals the same rounded range for `WDC_BOSS_CAPTURE`; `wdc_rsp_dma` checks
that range against this patch's helper.

Patch 0014 has a ROM-free perspective/coverage reproducer in
`tests/test_rdp_triangle_clip.cpp`. A triangle with a negative W vertex beyond
the scissor loses its visible trapezoid when the GPU clips it in homogeneous
space. The pinned upstream
[raw RDP decoder](https://github.com/rt64/rt64/blob/main/src/gbi/rt64_gbi_rdp.cpp)
submit reconstructed vertices directly; the
[vertex shader](https://github.com/rt64/rt64/blob/main/src/shaders/RasterVS.hlsl)
multiplies their screen coordinates by W. The helper clips off-screen triangles
near the RDP scissor first, interpolating reciprocal W and UV/color divided
by W. It uses bounded stack arrays, preserves fully visible positive-W triangles exactly,
and, after patch 0033, preserves screen-space coverage even when a perspective
singularity is inside visible coverage. A local probe restored Hawaii's textured sunset; limiting clipping
to negative-W vertices did not restore the complete scene. The regression also
checks positive-W off-screen coverage and guards against numeric overflow.
Conservative rounded bounds include a one-native-pixel margin for RasterVS's
half-pixel offset and raster-scissor rounding at the port's supported
1x-or-higher scales, including widened horizontal output. The GPU scissor
retains final sample clipping; a standard
four-sample MSAA regression verifies edge coverage at 1x, 2x and 3x.
Final player
acceptance is recorded in [first playable](../docs/first-playable.md).

Patch 0015 corrects the pinned RT64 raw-triangle scissor transform. These
vertices already occupy the full scaled framebuffer; applying the projected
camera's inverse aspect scale to their scissor clips both wide edges. The
[renderer reference](../docs/reference/renderer.md) records the pinned source,
a minimal numeric reproducer, and the live GPU acceptance evidence.

Patch 0016 has a ROM-free coverage reproducer in
`tests/test_rdp_triangle_edges.cpp`. The pinned upstream
[raw RDP decoder](https://github.com/rt64/rt64/blob/main/src/gbi/rt64_gbi_rdp.cpp)
builds each triangle from three corners extrapolated along H, ignoring the M
and L slopes, so neighbours rebuild a shared edge as two different lines. The
patch adds `rt64_rdp_triangle_edges.h` to emit the area the RDP edge
walker fills. The decoder and all geometry tests use one guarded-trapezoid
path; the earlier unbroken-H fan is removed because its topology fix did not
cover inverted/cut cases. Original widths determine each span's valid Y
interval before the guard covers D3D subpixel rounding. Each active edge keeps
its slope-based offset. The minor lines share at most 1/8 pixel of padding,
which keeps a steep edge from stretching an adjoining upright edge.
Tests include rounded inverted corners, shared YM endpoints, near-horizontal
seams, bounded added coverage, empty spans and collinear commands. Each output
triangle is clipped by patch 0014, so 0016 applies after it. The mechanism, measurements and limits are in the
[renderer reference](../docs/reference/renderer.md#raw-triangle-edge-reconstruction).

Patch 0033 extends patch 0014's ROM-free reproducer. Once a raw RDP triangle
has been clipped in screen space, its coverage no longer depends on the sign
of reciprocal W. Negative or singular reciprocal W can nevertheless make the
GPU retain the wrong side of the homogeneous projection, producing large flat
terrain-coloured polygons. Exact projective attributes are impossible where
the reciprocal-W plane crosses zero inside the visible polygon, so the patch
uses a positive constant W only for that case: screen positions and coverage
are retained while texture and shade interpolation becomes affine. Separate
affine attribute channels are clipped in screen space, so an exact or near-zero
reciprocal-W crossing never needs division during emission. Positive-W and
off-screen negative-W cases keep the earlier perspective planes. The regression
uses an in-viewport mixed-sign triangle whose GPU coverage was previously empty
and verifies that the emitted vertices use positive W without changing
screen-space triangulation, including scissor intersections exactly on and near
the reciprocal-W zero crossing.

Patch 0020 applies after 0016. It adds a bounded 1/8-framebuffer-pixel
coverage expansion for opaque antialiased raw triangles, with a maximum
corner displacement of 1/4 pixel. Alpha-tested, coverage-masked and blended
layers retain 0016's geometry. This is an upscaling mitigation for subpixel
background slivers, not a change to visibility or texture loading. The same
edge test covers a separated-neighbour seam, material-mode exclusions and
acute-corner displacement bounds. See the
[renderer reference](../docs/reference/renderer.md#opaque-subpixel-coverage)
for visual evidence and limits.

Patch 0035 fixes a segmentation fault in the Vulkan driver. It is not the
race-load crash on llvmpipe, which patch 0037 fixes. A draw can sample a
tile that has no texture: its descriptor was never set, its copy is gone, or
its hash left the texture cache. RT64 used texture index 0 for all of them, but
index 0 is an ordinary cache entry. A full sync that evicts it and also grows
the descriptor set leaves that descriptor unwritten, and sampling it is
undefined in Vulkan; llvmpipe reads through a null pointer. The patch gives these tiles a transparent black
texel with an index of its own.
`tests/test_rt64_missing_texture.cpp` reproduces three such draws from raw RDP
commands without a ROM. Each one crashed llvmpipe before the patch.
The `wdc_rt64_missing_texture_*` tests run it on Linux and are skipped without a
Vulkan window. Upstream `d9817c6` still falls back to index 0 in
[`TextureMap::use`](https://github.com/rt64/rt64/blob/d9817c6/src/render/rt64_texture_cache.cpp)
and skips undefined tiles in
[`createGPUTiles`](https://github.com/rt64/rt64/blob/d9817c6/src/render/rt64_framebuffer_renderer.cpp).

Patch 0036 clamps scissor rectangles in Plume's Vulkan backend. RT64 can produce
a negative left edge, which Direct3D 12 accepts and Vulkan forbids
(VUID-vkCmdSetScissor-x-00595). No pixel lies there, so the drawn area is the
same. Upstream Plume `c0a9bf9` still passes the offset through in
[`setScissors`](https://github.com/renderbag/plume/blob/c0a9bf9/plume_vulkan.cpp).
The invalid scissor did not cause either crash.

Patch 0037 avoids an llvmpipe bug that crashed the Linux player shortly after a
race loaded. RT64 passes valid descriptors. Its specialized shader samples two
textures per pixel, each in a loop over the distinct texture indices, because
LOD can select a different tile per pixel quad. Mesa loads the descriptor set
pointer inside the first texture's loop and reuses it for the second. Helper
invocations with another first texture never load it, but since Mesa 25.2
`first_active_invocation` in
`src/gallium/auxiliary/gallivm/lp_bld_nir_soa.c` can pick one of them to supply
the pointer, and it is null. Mesa 26.3.2 has the same code. Building Mesa 25.2.8
with live invocations preferred there also stops the crash, without this patch.
The patch tests the tile count, which is never zero for a textured draw, before
the first texture. That keeps the two loads apart and changes no pixel.
`wdc_rt64_missing_texture_lod` reproduces the crash without a ROM. Upstream RT64
`d9817c6` has the same shader code in
[`RasterPS`](https://github.com/rt64/rt64/blob/d9817c6/src/shaders/RasterPS.hlsl).

Patch 0038 keeps old framebuffers from hiding textures. RT64 remembers every
framebuffer by its address and takes texture loads inside one from its picture. It
forgets a framebuffer only once the CPU has changed a quarter of its bytes. WDC's
640x480 start-up picture at `0x80179880..0x8020F87F` becomes heap memory in a race.
When a race uses only the end of that range, RT64 kept the old picture, and the
pause panel, whose images can be there, was not drawn. Practice with a longer
draw distance did this, and so did larger packet arenas outside the heap. The
patch marks the 4 KiB pages of a framebuffer that the CPU changes until they are
drawn to again. Texture loads that touch one ignore that framebuffer, but only
after eight full syncs in which nothing drew to it. A CPU write to a framebuffer in
use is an edit that RT64 adds to its picture, and textures still come from there.
The cost is a picture that is drawn once, edited by the CPU and sampled for longer:
its edited pages then come from RDRAM, at the original resolution.
`wdc_rt64_missing_texture_reused` reproduces the fault without a ROM and checks both
kinds of framebuffer; `wdc_rt64_missing_texture_grown` checks the page hashes of one
that grows. Upstream `d9817c6` still picks a framebuffer by address alone and
forgets it at a quarter of its bytes, in `findMostRecentContaining` and `uploadRAM` of
[`FramebufferManager`](https://github.com/rt64/rt64/blob/d9817c6/src/hle/rt64_framebuffer_manager.cpp).
That was read, not run.

The overlay patches are shared host UI behavior, copied from the Lamborghini
peer's storage and enum-layout patches at the same dependency pins. The WDC
frontend integration test verifies that opening, editing and discarding
settings cannot write or replace the existing graphics file. Applying changes
queues them for the SDL host; the existing graphics tests cover its persistence.

The pinned frontend's unused bundled renderer expects a newer PresentationMode
argument than the pinned runtime offers. Patch 0011 restores the legacy
callback signature and default renderer presentation, and replaces the stale
external `patches/ui_funcs.h` include with the frontend's shipped event header.
WDC continues using its own BOSS/RT64 renderer.
The MinGW build uses FreeType's shipped DLL import library; the upstream MSVC
static library requires MSVC runtime symbols and cannot link with MinGW.

Patch 0012 keeps upstream defaults for other hosts. WDC injects an SDL-free
system interface and input handler; window size and modifier state are snapshots,
while cursor, clipboard, mouse capture, background hints and error dialogs are
queued to the main thread. Assets resolve beside the executable even when the
launcher runs from the checkout root. Configuration storage is unchanged.

Patch 0017 lets WDC feed native hotplug, binding and menu events without a
second SDL queue consumer. WDC retains fullscreen, quit and file-drop policy.
The host serializes input handling with the binding editor and sends only a
snapshot to guest callbacks. A failed controller open stops before GUID access;
disconnect removes state and closes the owned SDL handle. Binding cancellation
uses the controller profile instead of keyboard profile zero. A 100% deadzone
produces a neutral stick instead of dividing by zero. `wdc_input` exercises these paths with SDL's
virtual controller API; it does not require a ROM or physical controller.

Patch 0039 makes RT64's texture replacement usable for this game and adds
anisotropic filtering.

- The game repaints palettes all the time (`src/game_car_lamps.cpp`,
  `src/game_car_paint.cpp`), and RT64's hash covers the palette. A texture with a
  palette now has a second hash of its texels alone. A pack is searched for the
  exact hash first. A replacement found by the second one is tinted with the
  live palette's mean color over its own, which only PNG files have.
- A pack without an `rt64.json` may name its pictures after either hash. PNG
  replacements get mipmaps. A file that cannot be decoded leaves the original
  texture; RT64 read through a null pointer.
- RT64's anisotropic samplers need mipmaps, which the console's textures do not
  have. `UserConfiguration::anisotropy` takes up to 16 samples along the longer
  side of a pixel's footprint, one for each texel and fewer for a round one, and lets the game's own levels
  of detail stay sharp by as much. Rects, framebuffer copies and textures that
  are decoded for every sample are left as they were.
- The CMake rules knew only a shader's own file. After a change to a header that
  C++ and HLSL share, a build kept shaders with the old structure layout, and
  they crashed the driver. Every shader now depends on all shared headers.

`wdc_rt64_texture_replacement_*` and `wdc_palette_hash` cover it without a ROM,
`scenarios/texture-pack-load.json` in a race.

Patch 0040 is for the picture effects in `src/postfx.h`. The existing draw hook
only gets the swap chain's framebuffer, whose texture a shader cannot read while
it is drawn to. With the new hooks the video interface draws to a framebuffer of
the port, and the port then fills the swap chain from it. Without effects the
first hook returns null and RT64 works as before.

Patch 0043 keeps pieces of the track from disappearing. BOSS draws all of it with the
primitive depth 0x7FFF, which is exactly 1.0 in RT64. The pixel shader clips depth
itself, and interpolating 1.0 over a triangle with perspective gives slightly more in
parts of it, depending on the GPU. Those parts were left out and showed the sky. A
primitive depth is never out of range, so the patch does not clip it. The pinned
upstream shader has the same test. `wdc_rt64_missing_texture_farthest` draws such
triangles without a ROM and fails without the patch on llvmpipe; no other GPU was
measured.

Patch 0041 lets photo mode export pictures and `wdc_postfx_gpu_*` read their
results back. Plume's Vulkan `copyTextureRegion` took every copy that is not from
a buffer for one between two textures. The one for Direct3D 12 read the sample
positions of the destination texture, which a copy into a buffer does not have.

Patch 0042 makes ultramodern's game speed, a constant 1, a value to set before its
threads start. Scenarios use it through `WDC_TEST_SPEED` to finish sooner.

Patch 0045 lowers what raw RDP commands cost the CPU. Nothing that RT64 draws or
names changes.

- Texture loads copy whole words into TMEM. RDRAM and TMEM order the bytes of a
  word differently, and RT64 exchanged them one at a time.
- `TMEMHashCache` keeps the hash of a texture with the TMEM bytes that it covers.
  Most textures are loaded again with the same bytes in every picture, and
  comparing them is faster than hashing. Any difference leads to the hasher
  itself, so the names in texture packs stay valid.
- The two fields of a command are read inline, and the corners of an opaque
  triangle share the lengths of its sides.

`wdc_tmem_load` compares the loads with a byte model and the cache with the hasher
after random changes of TMEM.

Patch 0046 is for the modern renderer, `src/render3d.h`. The 3D view of a race is one
part of the game's picture: the race display comes after it, and split screen has two.
The game's list therefore keeps a filled rectangle where the view belongs, and the fill
color says which view. `SetRenderFillHook` gives the port each fill with its color as the
list had it, and the image's framebuffer without depth. A hook that returns true has drawn
the rectangle. RT64 sets its own framebuffer and pipeline again. Without a hook, or with
one that returns false, a fill is what it was.

Patch 0044 lets translated RSP code read and write aligned words, halfwords and
vector parts of DMEM at once instead of byte by byte. Unaligned and wrapping
accesses, and processors without SSE4.1 for the vector parts, keep the old loops.
`wdc_rsp_packed_loads` checks every element against a byte model.
