# Renderer reference

RT64 owns general display-list interpretation, texture handling, interpolation,
aspect/presentation semantics, and extended GBI behaviour. The port owns WDC
display-list classification, game-specific projection/HUD policy, and host
configuration defaults.

Before changing RT64, capture the smallest command stream or matrix case that
demonstrates a general semantic mismatch. If the command stream is correct and
the desired result is WDC policy, keep the fix in `src/` or a generated hook.
The headless renderer is a measurement instrument, not the player renderer.

## Picture effects

`src/postfx.h` draws them on the presentation thread, between RT64's video interface and the
settings and race panels. RT64 patch 0040 gives it the game's finished picture. `src/postfx_config.h`
turns the player's choices and the newest `telemetry::Snapshot` into the shaders' constants; in
menus, and with the effects off, it says that there is nothing to do and RT64 draws to the swap chain as always.

The console clamps its colors at white, and RT64's high color precision does not change that: it only has finer
steps. So there is no light above white to recover. With a tone curve the shaders stretch the top of the range to four
times white, which the curve then compresses again. White itself stays white.

Shaders are in `src/shaders/postfx_*.hlsl`. `cmake/PostFx.cmake` compiles them in every build, to SPIR-V and on
Windows also to DXIL.

## The modern renderer

With `renderer` at 1, `src/render3d.h` draws the 3D part of each race view in place of BOSS and RT64. The game runs
as always and still culls its scene for the sounds, cameras and computer drivers that read the result. Only the
drawing functions differ.

| Part | File | Thread |
| --- | --- | --- |
| Hooks: what the game draws, and the rectangle that stands for the view | `src/render3d.cpp`, called from `src/game_scene_draw.cpp` and the functions that it calls | Game |
| Guest memory to models, poses, lights and weather | `src/render3d_extract.cpp` | Game |
| Materials to pictures, mip levels, enlarging | `src/render3d_texture.cpp` | Game |
| Texture packs, found by RT64's hash of texture memory | `src/render3d_packs.cpp`, `src/render3d_dds.cpp` | Game, and helpers while a course loads |
| Matrices, shadow cascades, culling, meshes | `src/render3d_scene.cpp` | Any |
| Passes on the graphics card | `src/render3d_gpu.cpp`, `src/shaders/render3d*` | RT64's workload thread |

A view goes from one thread to the other whole and never changes afterwards: `Extractor` makes a `View` with
shared models and pictures, and the display list gets a filled rectangle with the view's number as its
color. RT64 patch 0046 gives the fill to the port, which draws the view there. The race display's commands follow it in
the same list. Nothing is written to guest memory but that rectangle, so the race cannot depend on the renderer;
`scenarios/render3d-sweep.json` checks that its steps are the same.

The track's own mesh is baked once for a loaded course, at the nearest level of detail, with quads in place of the joins
that the console needed. Vertex colors hold the light that the artists painted. By day the shader keeps
half of it as ambient light and lets the sun do the rest; at night it keeps all, because the lamps are in it. A
material's meaning, such as asphalt, grass, foliage or lamp, is not in the ROM. `Extractor` guesses it from the picture's
colors, the flags of its display list and the surface number of the road under it.

Each view is drawn in this order: shadows of the sun in three cascades, one side of the surroundings cube a picture,
depth, soft shade at half size, then everything in light without an upper limit with MSAA, the sky, translucent
things, sprites, glow and the tone curve. Depth is reversed, from 1 at the near plane towards 0 far away, in 32-bit floats.
RGBA8 pictures are decoded from sRGB in the shader, because Plume has no such format.

A new course has hundreds of materials. They are decoded on all of the computer's cores while the game thread waits, so
guest memory stands still. A picture of a pack takes the place of the texels before the color combiner, at its own
size. What a surface is made of is still guessed from the game's own picture.

Three habits of the console's lists decide whether markings show:

- A road's material is in the RDP's detail mode: tile 0 is only a grain, and the picture is tile 1. The grain is added to
  the enlarged picture with its mean taken out.
- A tile can have its clamp bit set and still repeat or mirror, because it clamps only at the end of the tile's size.
- The console has no depth buffer. What lies flat on another face gets a depth that is a few thousandths nearer
  (`layers_of`), in the order of the polygons' `bias`. The lamps of a car get more, because its body is rounded.

The game queues every scene, such as both players' views and the mirror, before it draws the first. Each recorded view
waits under its scene's number until the game draws that scene. `scenarios/render3d-views.json` covers both cases.

Without a build of RecompFrontend, `src/render3d_none.cpp` stands in for it.

### Models of mods

`src/render3d_mods.cpp` makes what the renderer draws out of a file of `src/asset_mesh_loader.h`. Only pictures change: the contact boxes,
wheels' places and everything else of a race stay those of the game.

- A car's file loads on a thread of its own. Until then, and when it cannot be used, the game's car is there.
  The body stands at the car's pose and each wheel at the game's pose for it. A caliper takes that pose without the rolling.
- Props load with the course. `Extractor` leaves the original out of the course's mesh and puts the model at its place, as bright as
  the original's own colors. Things that move take the place and turn of their first joint.
- A change on the Mods page shows at once.

### Sparks, spray, flames and tire marks

`src/game_vfx.h` is told what happens in a race step, on the game thread, and never writes guest memory. `src/vfx_particles.h` keeps
what came of it, with random numbers of its own.

| Effect | From | Where |
| --- | --- | --- |
| Sparks | Each bounce in `wall_hit_response` and `car_contact_resolve_pair`, more for a higher closing speed | The point that the contact code works out; its height is the car's centre |
| Exhaust flames | Gear, engine speed and torque after a step: down a gear above 60 percent of the speed at which first gear ends, up above 85, off the accelerator above 80, and at the 12,000 rpm limiter | The lowest rear edge of the car's own model. The ROM has no exhausts, so this is a guess for each model |
| Glowing brakes | Brake torque times wheel speed heats a disc's face, moving air cools it. It glows from 430 degrees on. A locked wheel heats nothing | The discs |
| Spray | Wheels on the ground above 6 m/s on a wet road | Behind the contact points |
| Tire marks | `tire_mark_update_wheel`, with the ROM's width, strength and choice of cars | A ring of 49,152 pieces, in place of the game's 48 strips. When it is full, its oldest 512 go |
| Rain | The clock and the viewer's own speed | 3,600 drops around each view, none under what the course has above it |

When a replay goes back, the marks of the steps that come again are taken out. The Classic renderer shows none of these.
The wet road's part in the physics is in `src/race_rules.h`, `tire_force` and `car_drag`.

## Additive car reflections

The USA Quick Race preview uses `SetOtherModes` `08AC40/055A4345` for the
reflection pass. Captures from BOSS and ares v148 both set the blend to
`pixel × fog alpha + framebuffer × one`. With fog alpha `0x3E`, the RDP
uses a source factor of `7/32` and leaves the destination at full weight.
Pinned RT64 used `1 − alpha` for the destination, darkening the painted
panels where the pass draws. Patch 0032 uses a destination factor of one in
both the specialized pipeline and the fallback ubershader and quantizes the
source factor to the upper five bits of the selected alpha. The regular
alpha blend and coverage writes retain their existing behavior.

The fixed-function blend saturates RGB overflow on the host render target.
The original RDP wraps overflowing channels. The Quick Race paint uses a
maximum base level of 191 under the captured reflection mode, leaving room
for the full `7/32` contribution. `wdc_rdp_blender` checks classification of
the captured mode, ordinary translucency, and the two-cycle fallback.

## Raw triangle scissor clipping

Raw RDP coverage is defined in screen space. A reconstructed triangle can have
a negative perspective W outside the scissor even when all visible samples
have positive reciprocal W. GPU homogeneous clipping then changes coverage.
Patch 0014 clips reconstructed off-screen triangles near the RDP scissor before
GPU submission, preserving the perspective attribute planes. Restricting this
to negative-W vertices did not restore Hawaii's complete sky in live testing.
Fully visible positive-W triangles retain their
original vertices. Conservative rounded bounds include a one-native-pixel
margin for the vertex shader's half-pixel offset and GPU scissor rounding at
the port's 1x-or-higher vertical scales and equal-or-larger horizontal scales. The actual GPU scissor still
clips samples. When singular or negative reciprocal W remains inside the
conservative bounds, patch 0033 keeps the screen-space coverage with a positive
constant W and affine texture/shade interpolation. The affine attributes are
clipped as separate screen-space planes, so exact or near-zero reciprocal-W
crossings do not divide by zero during emission. Exact projective attributes
are impossible where the reciprocal-W plane crosses zero inside visible
coverage without emulating the RDP texture divider. Positive-W triangles and
negative W outside visible coverage keep the reconstructed perspective planes.
See the ROM-free coverage regression and
[patch provenance](../../patches/README.md).

## Raw triangle edge reconstruction

An RDP triangle command has no vertices. The edge walker fills spans between
the major edge H (YH..YL) and the minor edges M (YH..YM) and L (YM..YL); XH
and XM are given at scanline floor(YH), XL at YM. RT64's raw decoder
(`decodeTriangles`, pin `f0728a2520d5aa735886240de3fee75cc805f6d6`) builds
three corners: H at YH, H at YL, and (XL, YM), ignoring the M and L slopes.
BOSS encodes an edge shared by two triangles with the same slope in both,
so their RDP edges coincide. Its H slopes, however, can disagree with the
same triangle's minor edges by about 0.3%, so H extrapolated to YL misses
L's end. Each neighbour then rebuilds the shared edge differently. The RDP's
eight coverage samples per pixel hide such gaps; GPU sample centres expose
them as dotted seams that worsen with resolution.

Patch 0016 submits the walked area instead: H against M from YH to YM and H
against L from YM to YL. Each span is cut using its original widths, so rows
where the minor edge has crossed H stay empty. A small outer-edge coverage
guard is applied after these cuts, as described below. Shade, texture, W and
depth still come from the original coefficient planes, offset from floor(YH)
and from H on the vertex's row. Each triangle passes through patch 0014's
screen clip.

Gaps that are already in BOSS's commands are closed before it, in the
[joins of the track](drawing.md#joins-of-the-track). Whole pieces of road that were
missing had another cause, [patch 0043](../../patches/README.md).

`WDC_RDP_CAPTURE` and `tools/rdp/analyze_seams.py` measure complete BOSS
tasks, pairing neighbours under both geometries. On captured Hawaii frames
at a 4.8x scale, the three-point shapes left on the order of a thousand
uncovered sample centres along tens of shared edges; the edge areas left
tens, where BOSS's own neighbouring edges differ by up to 0.25 pixels. The
ROM-free regression `tests/test_rdp_triangle_edges.cpp` includes a pair
reduced from such a capture.

The original trapezoid split inserted a vertex part-way along H. GPU vertex
snapping could move it off a neighbour's unsplit M/L edge, opening intermittent
pinholes even with identical edge coefficients. The ROM-free regression now
reproduces this with the half-output-pixel offset and D3D's
[8-bit subpixel coordinate rounding](https://microsoft.github.io/DirectX-Specs/d3d/archive/D3D11_3_FunctionalSpec.htm#3.4.1%20Coordinate%20Snapping).
Keeping H unbroken passed the earlier fixture at 1x, 2x, 4.8x and 8x with single,
two- and four-sample positions, including mirrored and translated geometry.
The pinned upstream three-corner decoder has no YM split on H; this particular
crack was introduced by our trapezoid reconstruction, not upstream.

Keeping H unbroken was insufficient when rounded slopes inverted a corner:
those commands still selected the split fallback. Even a connected polygon
can have different endpoints after an intersection cut or scissor clipping.
The earlier snapping fixture biased its slopes to avoid inverted corners and
therefore missed this racing failure. It now retains the rounded slopes.

The production decoder uses one triangulation path: two independently cut,
guarded trapezoids. The earlier unbroken-H fan is removed, rather than kept
as a zero-guard path used only by tests. Its topology fix did not address all
intersection-cut and inverted-corner cases. The guard now covers rounding at
both the H split and other differing endpoints; H is not claimed to remain
unbroken.

After calculating each span's original valid Y interval, H moves outward by
`g(dxhdy)` native X pixels, where `g(slope) = (1 + abs(slope)) / 256`.
For M and L, let `gM = g(dxmdy)` and `gL = g(dxldy)`, using zero for an
edge whose Y interval is empty. Both spans share
`shared = min(1/8, max(gM, gL))`. M moves by `max(gM, shared)` and L by
`max(gL, shared)`, both outward. A shared guard of at most 1/8 pixel
preserves the original join when both edges fit within that limit.

Each edge keeps the slope term for X and Y rounding on D3D's 8-bit subpixel
grid at 1x or higher. The cap limits how much padding one minor edge
contributes to the other. On the BOSS intro sign, a nearly horizontal edge
gave its upright neighbour up to 1.33 pixels of padding that varied as the
camera moved. The billboard regression checks the upright edge. A second
regression checks both orientations of a near-horizontal H/M seam at 1x,
2x, 4.8x and 8x, with and without GPU snapping and the opaque coverage radius.
Y endpoints, scissor and original attribute planes are unchanged, including
intersection cuts. Empty spans and collinear commands remain empty. Each
guarded trapezoid is triangulated once; the two spans occupy separate Y intervals.
The correction intentionally adds a thin boundary band and is not exact RDP
coverage emulation.

Every geometry fixture calls the production function, including the measured
Hawaii pair, exact-coefficient coverage, original minor-edge jogs, inverted
spans and attribute-plane checks. Exact-coefficient tests require preservation
of original MSAA samples and bound newly covered samples, rather than demand
unguarded coverage. Additional regressions check identical YM endpoints for
continuous M/L edges with unequal slopes, preservation of source jogs, and
exclusion of unused slopes from the shared guard.

An earlier local replay of the same 1,163-command Hawaii capture measured roughly
4.3 ms per frame before and 4.4 ms after the initial guard in command processing;
these are local replay measurements, not whole-game frame-rate guarantees.
An alternative that subdivided every edge into quarter-pixel rows was
rejected after replay cost rose to about 19.6 ms per frame. It is not shipped.

Known limits: gaps present in BOSS's own edges larger than the guard remain.
The change does not weld geometry, reproduce N64 coverage blending or prove
coverage on GPUs with fewer than eight subpixel precision bits. Reference
console/emulator comparison and visual acceptance at the exact location of
the reported screenshot remain unverified.

## Window aspect and border-free racing

### Projection entry contract

The accepted USA ROM maps `camera_setup_projection` to `.text` section ROM `0x1000`,
VRAM `0x80011D54`, and file offset `0x12954`. Its 62 instructions end at
`0x80011E48`, the delay slot of its only return. A scan of the measured CPU
text `0x1000..0x7D2AF` finds one direct call at `0x80010AEC` in
`scene_queue_geometry` and no external direct branch or jump to an interior
instruction. The preceding function returns before this entry. An aligned
word scan of the entire ROM found no raw pointers to the entry or its body.
These scans leave computed and unaligned references unexcluded.

The observed caller passes the scene's `+0x2DC` camera pointer in `a0`, the
signed pixel dimensions at scene `+8/+0xC` converted to float32 in `a1/a2`,
and the float32 world distance at scene `+0x60` in `a3`. The inputs in
`a1..a3` are IEEE-754 bit patterns in the low words of the GPRs. Camera
`+0x00..+0x28` supplies float32 orientation vectors, `+0x68` the vertical
half-angle in radians and `+0x74` its tangent. The float32 constant at
`half_angle_to_fov_degrees` (114.591552734375) converts the half-angle to full degrees.
The u32 at `display` publishes the active descriptor for the frame.
The descriptor's `+0/+4` are signed logical pixels and `+0x14` is the ROM's
float32 pixel-aspect correction.

The game render thread consumes these values synchronously from
runtime-owned 8 MiB word-swapped RDRAM. The guest fields use N64 big-endian
byte order and natural alignment. The game owns the camera, descriptors,
scratch matrices and per-frame matrix arena. Both paths use the caller's
valid o32 stack and retain guest addresses only during the call. The host
publishes aspect and distance atomically. The game samples each once at
aspect selection and far-plane construction respectively.
Enhanced aspect falls back to ROM aspect times output scale for logical
dimensions outside 1..4096. Invalid host window dimensions reset the width
scale to 1, and host distance settings clamp to 1..8, with 16 selecting bounded Unlimited.

| ROM call order | Inputs and effects |
| --- | --- |
| `rotation_view` | Builds the 16-float view matrix at `view_matrix` from the camera orientation. |
| `sdk_guPerspectiveF` | Takes the FOV in degrees, aspect, and three o32 stack arguments. It writes the 16-float perspective matrix at `projection_matrix` and the u16 perspective normalization at `perspective_scale`. |
| `rotation_scale` | Scales the view matrix's spatial 3×3 terms by 32 in place. |
| `sdk_guMtxCatF` | Multiplies view by projection in the original order into the 16-float matrix at `view_projection_matrix`. |
| `scene_memory_copy_matrix` | Decrements the u32 matrix cursor at `scene_data` by 64, checks the limit at `scene_commands`, increments the u32 counter at `scene_matrix_count`, and packs a 64-byte split 16.16 `Mtx` into the arena. The ROM diagnostic at or below the limit spills arguments and returns, then allocation continues. |

The builder writes float32 camera `+0x7C` as tangent times aspect and
publishes the allocator's address from `v0` as a u32 at `scene_view_matrix`.
Perspective uses a near plane of 32, a far plane of original world distance
times the host setting times 32, and a projection scale of 1. In the enhanced
path, BOSS normalization is recomputed after perspective from the original
distance, including at 1x. BOSS also uses it to clamp projected coordinates.
Negative or non-finite distance skips that correction. The differential
domain uses finite view inputs, positive viewport dimensions, valid camera
and stack ranges, and an arena cursor with a writable 64-byte slot. It
exercises invalid descriptor dimensions with a readable pixel-aspect field,
finite negative and zero distances, and clamping at a large finite distance.
The recovered body rejects out-of-range or misaligned descriptor addresses
before reading their fields. The translated ROM dereferences the original
pixel-aspect field before the legacy aspect hook checks the address.

The test compares the final GPR, FPR, HI/LO and status state, including stack
and return link, under the pinned translator's calling semantics. The known
caller reloads its own scene pointer after return. The comparison excludes
the original builder's saved return link at incoming `sp-4` and its four
incoming-argument spills at `sp+0/+4/+8/+0xC`. The five callees do not consume
or publish these words. Their own spills, perspective's outgoing arguments,
all fixed outputs and the packet stay in the byte comparison.

The player calls the recovered body in `src/game_projection.cpp` through the
original recomp ABI symbol `camera_setup_projection`. The symbol input keeps the ROM
extent for independent reference generation. `src/register_overlays.cpp`
inserts a zero-ROM-size native entry at the original section and offset so
direct calls and guest address lookup use the same function. The pinned
runtime explicitly rejects hooks on a zero-size entry. Patch 0021 lets the
port protect this function from ordinary and forced mod replacements,
including when a mod also requests hooks. The player leaves
`GameEntry.mod_game_id` unset.

### Window aspect policy

The original USA camera builder computes viewport width/height times the
active display descriptor's pixel-aspect correction (`+0x14`). The native
`camera_setup_projection` maps the viewport's fraction of the full logical picture to
the output aspect, preserving vertical FOV, depth, viewport partitions and
CPU/RSP projection agreement. It computes
`viewport_aspect / logical_picture_aspect * output_aspect` and supplies
that factor to camera `+0x7C` and `guPerspectiveF`.
The ROM's pixel correction alone is insufficient: cinematic modes assume a
letterboxed VI, while the pinned RT64 presenter fills the output with the sampled
picture. Keeping that assumption squeezed cars to half their intended width,
including at Original 4:3.

The entry reads the active descriptor at `display` and its signed 32-bit
logical width/height at `+0/+4`, in pixels, through word-swapped RDRAM helpers.
These are ROM-owned values initialized by `display_describe_modes`, which populates the entire
nine-descriptor table (modes 0..8) before any scene layout. For example,
instructions `0x80000748` and `0x80000768` store 320 and 240 in the boot-default
mode 0 at `display_descriptors`.
The layout builder `scene_apply_layout` selects a descriptor and reads its sizes at
`0x8000FE48`/`0x8000FE54`; it does not initialize them. Both frame paths,
`race_run_frame` and `menu_run_frame`, call layout, publish the selected descriptor
through `display_select_descriptor`, then build the scene camera. Display initialization must
precede those frame paths. The ROM regression checks all nine descriptors'
logical and buffer dimensions immediately after initialization, before layout,
and executes the boot-default camera successfully. A 96-case sweep of layouts
0..7, variants 0..3 and player values 0..2 selects only modes 1, 3, 6 and 8.
Descriptors 2, 4, 5 and 7 are initialized but not selected by that builder in this
domain; this is not a global unreachability claim about other entrypoints.

The game thread reads eight aligned bytes before task submission, retaining no
pointer. Invalid guest ranges still fail before access. Dimensions outside
1..4096 instead use the ROM-computed aspect **times the output width scale**,
preserving the pre-PR widening behavior. Omitting the scale would leave the ROM's
original horizontal field of view while the renderer expands the output width,
making cars too wide.
Tests cover seven zero, negative, oversized and non-size pairs at four output
widths with pixel corrections 1 and 2 (56 fallback cases). The reference camera
uses correction 1 at the same output size; the expected cull extent is multiplied
by the tested pixel correction and the horizontal matrix term divided by it.
Vertical and depth terms must stay unchanged. This checks the ROM's pixel
correction as well as output scaling and rejects a plain 4:3 fallback.
One warning per process avoids frame-by-frame log flooding; later malformed
states are intentionally silent.

The HUD packet adapter retains its existing fail-fast policy before guest-memory writes: an
invalid buffer width breaks the packet's coordinate/centre invariant, so it
stops before modifying the packet.
Buffer dimensions at `+8/+12` are deliberately excluded: modes 6 and 8 use
320x240/640x240 logical pictures with 320x480/640x480 buffers. The in-race pause
menu's NORM / H-RES toggle switches the layout request/current words at
`next_scene_layout`/`scene_layout` from 0 to 1: normal mode 1 becomes mode 6. The
independent descriptor-variant word `next_high_resolution_scenes` remains 0 in that live check.
Mode 3, used by menus, has a 320x480 logical picture and pixel correction 2.
Modes 6 and 8 now use the same physical output proportions as normal racing;
inset cinematic viewports and split-screen partitions retain their relative bounds.
The CPU visibility code at `0x80021A18` consumes the same camera extent; the
matrix at `view_projection_matrix` also drives point clipping and screen projection.

SDL's main thread publishes the window width/height ratio atomically. The renderer
uses the same width factor `S` with RT64 Manual aspect, setting its render target
to `source * S`, where `source = decodeVI().fbSize().x / fbSize().y`.
This target describes framebuffer scaling, not the final physical picture.
RT64's workload divides target by source, yielding horizontal/vertical resolution
scales `(M * S, M)` for resolution multiplier `M`. WDC disables
`presentation.removeBlackBorders`, so the pinned `VIRenderer::getViewportAndScissor`
uses a fixed **320x240** TV canvas, not `fbSize()`, and VI view/crop rectangles
are the unit rectangle. The final physical aspect is therefore `(4/3) * S` in
every mode. This is the camera builder's output aspect even when the VI source is
not 4:3. The presenter still samples `fbSize() * resolutionScale` from the texture.

The ROM-backed test compiles the pinned RT64 VI decoder and extracts the real
presenter coordinate transforms, replacing only GPU value/size interfaces.
For field 0, the ROM-initialized registers produce these decoded values (all
have `VI_H_START = 0x006C02EC`; both fields are tested):

| Mode | VI width | VI X/Y scale | VI V start | RT64 `fbSize()` | Source aspect |
| --- | --- | --- | --- | --- | --- |
| 1 | 320 | `0x200` / `0x400` | `0x002501FF` | 320x240 | 1.333333 |
| 3 | 320 | `0x200` / `0x02000800` | `0x002301FD` | 320x476 | 0.672269 |
| 6 | 320 | `0x08000200` / `0x02000800` | `0x009A0188` | 320x240 | 1.333333 |
| 8 | 640 | `0x400` / `0x02000800` | `0x009A0188` | 640x240 | 2.666667 |

At 16:9 the render targets are approximately 1.777778, 0.896358, 1.777778 and
3.555556; the production presenter returns a physical 16:9 viewport for all four.
These are repeatable decoder/presenter measurements from ROM-initialized VI
state, not a new live capture. Mode 3 retains RT64's existing four-row sampling
estimate (476 of 480 logical lines); the test separately checks its 476/480
displayed width/height ratio rather than claiming exact square proportions.
Expected logical and sampled dimensions are independently specified in the test,
so reading buffer dimensions in place of logical dimensions fails it.

RT64's rectangle path preserves normal HUD/menu proportions, while raw world
triangles have already been widened by the ROM. Narrow windows retain 4:3.
Non-positive output dimensions reset the published scale to the original TV
aspect, including when the previous output was wide.

The scene-layout builder `scene_apply_layout` assigns 8- or 16-pixel TV overscan
insets to its scene rectangles. Its recovered body, `src/game_scene_layout.cpp`,
leaves them out, so projection, viewport and scissor expand together. Internal
split-screen gaps and the letterboxed layout remain, and allocation sizes, guest
VI state and timing are unchanged. It runs on the game thread, before
display-list submission.

Patch 0015 fixes a general raw-RDP mismatch in the pinned RT64 renderer:
`Projection::Type::Triangle` scales screen-space vertices by the framebuffer
scale but was dividing its scissor width by the aspect factor. Minimal case:
320x240 framebuffer, full-width scissor, horizontal scale 4/3 and vertical
scale 1. A raw vertex at x=0 maps to x=0, yet its scissor starts at x=53.33
and ends at x=373.33 inside the 426.67-wide target. Using the same scale for
both restores [0,426.67]. Rectangle compensation remains separate.
This comparison is against RT64 pin `f0728a2520d5aa735886240de3fee75cc805f6d6`,
`src/render/rt64_framebuffer_renderer.cpp`; no current-upstream claim is made.

`wdc_camera_rom` executes the translated camera/perspective/matrix closure with
ROM constants, checking horizontal visibility, preserved vertical/depth terms,
16:9 and ultrawide, non-square-pixel modes, narrow-window fallback and invalid
output resetting a previously wide projection/cull extent. Only the
display-list allocator is replaced in the projection closure. A layout fixture
also runs the real scene-rectangle arithmetic with unrelated heap/orientation
effects stubbed, checking border removal and both split directions. CTest
limits the translated camera/layout execution to 30 seconds. The test also runs
the ROM's real display initializer, descriptor lookup and mode selector, covering
normal/Hi-Rez racing, menus and cinematics at 4:3, 16:9, ultrawide and narrow
output. Projected width/height after VI sampling and the CPU cull extent must
match the actual presenter viewport and scene fraction in each mode, including
both split directions. The two VI fields give 80 presentation cases. The nine
initialized descriptors, selector sweep and 56 malformed-size/output/pixel-correction combinations
check initialization, mode selection and fallback.
Only framebuffer allocation is replaced in display initialization; descriptor
construction and copies run translated code. This is deterministic projection
coverage, not visual acceptance of every scene or display transition.
Windows/D3D12 Hawaii practice was checked live through the pause menu's NORM /
H-RES toggle. Both descriptors now produce the same physical 3D proportions;
the unchanged view direction and narrow H-RES FOV can still change car size.
H-RES sprites and the gauge needle are covered in the section below. Replays,
other tracks and split-screen have not been visually accepted for this change.
Live captures verify GPU edge coverage;
the scissor correction has no standalone GPU regression seam yet.

## H-RES sprite and needle proportions

Modes 6 and 8 draw a 240-line picture into a buffer twice that tall
(`320x480` and `640x480`). The race scissor stays `0..240` and RT64 samples
those 240 lines. The VI's start lines (`0x9A..0x188`) put that picture in a
half-height band on a console, so each line is half as tall as in normal
racing. The game therefore doubles sprite heights in H-RES. It keeps
positions in the 240-line picture: sprites grow about anchors the game picks,
not about line 0. This port fills the window with the picture, so the doubled
sprites look twice as tall. Mode 3 is a real 480-line menu, where logical
height equals the buffer, and nothing below applies to it.

Live Hawaii practice captures (`WDC_RDP_CAPTURE`, Windows/D3D12, 1296x759
window) show the ROM's own layouts, NORM then H-RES, in picture lines:

| Element | NORM | H-RES | Anchor |
| --- | --- | --- | --- |
| Speed digits | 189..209 | 180..220 | gauge centre, about 198 |
| Track map | 168..232 | 104..232 | map bottom, 232 |
| Map marker | 199..203 | 166..174 | map bottom, 232 |
| Timing text | 10..21 | 10..21, narrower font | not doubled |
| Pause panel | 90..156 | 60..192 | picture centre, 120 |
| Pause text | 95..105 | 70..90 | picture centre, 120 |

The race HUD builder `hud_draw_race` has a separate H-RES layout, with a
different gauge, and no single anchor maps it back. Three inputs select it:

- The stack flag at `sp+0x1F0` (stored at `0x8002E1A4`: buffer height > 256)
  moves layout edges. At `0x8002EDF4` the same flag, with a logical height
  below 384, sets `hud_narrow_font_used`, which later picks the narrow timing font.
- The scene's 0x18-byte HUD configuration at `scene+0x2C4`, held in `a1`, sets
  the gauge kind and its offsets. `scene_apply_layout` copies it from a ROM table
  chosen by layout `scene_layout`, variant `high_resolution_scenes` and player count
  `scene_players`. A normal one-player race copies `hud_full_low` (big dial). The
  live one-player H-RES race (mode 6, variant 0) copies `hud_letterbox_low`: the small
  dial, placed for the doubled picture. Mode 8 (variant 1) copies `hud_letterbox_high`,
  which already has the big dial and no Y shift.
- The Y shift at `overlay_y_shift`, copied from that configuration at `0x8002E52C`,
  makes `sprite_draw_part` and the needle builder double Y. The builder computes
  each position in picture lines and shifts it right by that amount before the
  blitter shifts it back.

The recovered builder (`src/game_race_hud.cpp`) asks `wdc::hud::native_layout`.
While it holds, the builder treats the buffer as normal height and clears the
Y shift, both one left by an earlier drawer such as `countdown_draw` and the
configuration's own. In mode 6 `wdc::hud::race_panel` also gives it the entry a
normal race with the same player count copies (`hud_full_low`, or `hud_rows_low` for
two players). Neither the scene nor the ROM table is written. The query holds
only when the active descriptor's buffer is twice its logical
height. A bad descriptor pointer keeps the ROM's layout. Mode 8's wider X
still uses the scene's X shift and the wide flag at `sp+0x1F4`. Mode 8 and
two-player H-RES have not been seen live.

The renderer does not correct rectangles for H-RES. The drawers that can run in modes
6 and 8 ask `wdc::hud::native_layout` and emit the final rectangle themselves:

| Drawer | Layout where the port fills the window |
| --- | --- |
| Race HUD, `hud_draw_race` | normal, as above |
| Countdown, `countdown_draw` | normal: no Y shift |
| Pause panel, `pause_panel_draw` | the ROM's H-RES columns; rows around the centre line |
| Credits and versus places, `race_draw_text` | rows around the centre line |
| Race information and results, `race_draw_text` | normal; the scrolling lists double their positions, see [results](#results-text-layout) |

"Around the centre line" is what a console's half-height picture shows. The ROM doubles
a position and a height while the text-resolution flag `high_resolution` is set, so
`centre + (2 * y - centre) / 2` gives `y` plus a quarter of the picture's height, at the
image's own height. `wdc::hud::CentredLines` (`src/game_picture_lines.h`) adds that
quarter and holds the flag at 0 while the drawer runs. It then puts the flag back,
because the pause menu also reads it as the resolution that is on. For the pause panel
the result is the normal picture's rows; its columns are the ROM's, 2 pixels further
right.

Menus run in mode 3, a real 480-line buffer, and keep the ROM's doubling. A new drawer
that can run in a race must handle `native_layout` itself.

The picture size comes from the ROM-owned descriptor pointer at `display` (`+4`
logical height, `+12` buffer height, word-swapped signed 32-bit pixels), read on the
game thread. An unusable pointer keeps the ROM's layout.

`wdc_camera_rom` runs `scene_apply_layout` for every layout, variant and player
count. In each mode-6 case, `wdc::hud::race_panel` must return bytes
equal to what layout 0 copies for the same player count; mode 8 keeps its
own entry. It also runs the real needle builder with the shift that query leaves.
Mode 6 keeps the normal Y, mode 3 keeps its doubled Y, and a clear flag is unchanged.
`wdc_hud_triangle` checks both layout queries in modes 6, 8, 3 and 1, with one
and two players, and with a bad descriptor pointer.

`wdc_hres_layout_rom` runs the pause panel, credits, places and countdown with the
recovered blitters. Its reference is the ROM's own H-RES layout, which the same source
gives for a buffer of 481 lines and which `wdc_rom_oracle` and `wdc_recovered_rom`
compare with the ROM. Squeezed to half height about line 120, those rectangles must
equal the port's in every word. The countdown, with and without the gearbox choice,
must equal the normal picture's. `wdc_hud_stream` checks that the graphics worker
passes such rectangles unchanged, also when a chunk splits one. Neither calls RT64. The
race HUD's packets have no test; `wdc_recovered_rom` compares the calls that make them.

Live check, made while the renderer still corrected the pause panel and countdown
(Windows/D3D12, 1296x759 window, Hawaii practice, NORM then H-RES switched from
the pause menu): the H-RES race frame
draws the same 41 HUD rectangles as NORM, at the same screen positions and
with the same steps. Only the digit glyphs (clock and speed values) and the
map marker's position differ. The big dial, needle, map and timing font match
the NORM screenshot, and the H-RES pause menu is centred.

## Results text layout

Results are different from the centred pause panel: `race_draw_text` lays out
its title and scrolling rows from row zero, with clipping at logical rows 35
through height minus 35. When the active buffer is twice the logical picture
height, `src/game_race_text.cpp` clears the text-resolution flag at `high_resolution`,
so all results text uses native coordinates. This includes the small team/car font:
`text_set_small_game` sets sprite byte `+0x1C` through `image_set_hires_row_height`, making
`image_draw_in_tiles` double only its Y origin and keep step `0x02000200`.
Normal
pictures, true 480-line menus and invalid descriptors retain the ROM's flag.
It does not change sprite data, HUD pinning or the shared blitter.

Clearing the height flag also halves the scrolling travel. The updater's
settled scroll value is +10, so without compensation the first-place row
settles at y 20 and remains almost entirely above the y 35 clip. The ROM's
H-RES layout avoids that by doubling positions: the winner settles at y 40.
The list drawer of states 3..5 therefore doubles the Y position of the title and every
row while `wdc::hud::native_layout` holds. Text height and texture step stay native, and
the shared text placement `text_draw` has no part in it. Static results screens,
normal pictures, true 480-line menus and invalid descriptors are unchanged.

`wdc_results_rom` executes the recovered results drawer, text blit and raw
packet allocator with prebuilt text objects and stubbed texture loading.
The title and all four fields in eight rows must keep normal-resolution
heights and texture steps over doubled H-RES positions at five uncropped
scroll offsets. At the settled scroll value the first-place row must occupy
y 40..58, fully below the clip. True 480-line menu packets must keep their
original double-coordinate behaviour. This verifies packet geometry, not live
GPU output or a completed race.

## Race-information overlay

USA `race_draw_text` is a shared race-overlay drawer. Its scene-0xA branch is
the championship race-information overlay: the cup/track block at the left and
the best-time block at the right. Hardware reference footage keeps each
block's heading near its entries; in widescreen output the two outer blocks
belong to the same edge-pinning policy as the race instruments rather than
remaining in the centered 4:3 layout.

The branch starts after the ROM's scene test at `0x80046F6C` and exits at
`0x800470CC`. The recovered drawer (`src/game_race_text.cpp`) brackets exactly that range, so results, pause, HUD and
other overlay scenes drawn by the same function are not pinned. Full-width or
center-crossing cinematic backing does not choose an arbitrary edge; only
rectangles wholly in one half of the ROM viewport are pinned. The drawer also
selects native text coordinates in the port's filled 240-line
presentation. This is the same H-RES problem as results: the small driver/time
font otherwise doubles only its origin and separates from the larger heading.
It stores that choice in the text-resolution flag `high_resolution`.

`wdc_hud_intro` covers the marker state machine and the left/right/center
rectangle classification with synthetic RDRAM. `wdc_hud_intro_rom` executes
the recovered scene-0xA branch and verifies the bracket plus doubled-buffer
text geometry. Live
runtime evidence requires the local USA ROM.

## Race HUD placement

The USA HUD builder `hud_draw_race` draws the gauge sprites and needle,
map and markers, and timing/rank/lap sprites. The recovered builder calls
`wdc::hud::race_begin` and `race_end` around its instrument/timing portion.
The earlier wrong-way message and the subsequent pause/menu draws retain
centered alignment. The ending call ignores an unpaired bracket.

`src/game_hud.cpp` reserves a 64-byte raw-list packet from the ROM's descending
frame arena (`packet_cursor`) and links it through the ascending BOSS cursor
(`frame_commands`). The packet carries an `E0574443` marker, viewport horizontal
bounds, and the ROM's `DF` terminator. The full block accommodates BOSS's
64-byte DMA reads. Both cursors are u32 guest pointers; allocation bounds,
alignment and cursor collision are checked before any writes. The game owns
the arena and its lifetime. These game-thread writes use N64Recomp's
word-swapped memory helpers and occur before task submission.

BOSS dispatches raw opcode E0 through `0x17DC` unchanged (the USA DMEM
dispatch entry at ROM `0xA34AE`). The renderer consumes the marker on its
graphics worker before RT64 sees it, without modifying guest commands.
Command framing survives DMA chunk boundaries and treats triangle/texrect
continuations as payload. Each HUD texrect is anchored to its nearest active
viewport edge, rebasing the original coordinate by that edge's pixel position.
This keeps the observed map, gauge and timing groups together. Viewport edges
become proportional RT64 origins, so internal split edges remain internal.
The renderer saves/restores rectangle alignment and scissor state, expands
horizontal clipping while retaining vertical limits, and closes any outstanding
bracket at the task boundary.

Placement uses the peer ports' Original / Clamp16x9 / Full policy, defaulting
to Clamp16x9. RT64's extended aspect target is scaled by the current framebuffer
aspect because WDC also uses non-square pixels. The needle correction below
adds `(anchor - width/2) * (effective_width_scale - 1)` before undoing raw
triangle stretch. Original has zero travel; Clamp16x9 caps the width scale at
4/3; Full follows the camera scale. This extends PR #9's proportional needle
fix rather than replacing it. Remove these bridges when a guest HUD
implementation can emit its own explicit alignment.

Verification includes ROM-backed needle/arena checks for all three settings,
4:3, narrow and wide outputs and doubled horizontal coordinates; a DMA framing
fixture; persistence and staged menu tests. Windows/D3D12 Hawaii practice was
checked live at 4:3, widescreen and a 1680x720 ultrawide window, switching all
three options and accelerating to 47 mph. The map, timing and dial moved
together, the needle retained its hub, and the pause panel stayed centered.
Captures remain local ignored evidence.

### Two views

The marker's payload holds the view's edges and, in bits 28 and 29, `Side`: where
everything in the bracket is pinned. Beside another view `hud_draw_race` pins the
first view's times to its left edge, everything else to the right, and the shared
map to the line between them, because a decision for each rectangle would tear what
crosses the middle of so narrow a view. The dial is the small one of a stacked
view, moved into the corner. The shared map is clipped to the whole picture, and
the clip stays for the rest of that view's panel. RT64 reads it as the original 4:3
picture, which cut off player 2's outer texts on wide screens, so the worker widens a
full-width clip inside a bracket to the output. Both layouts were looked at in the
running game at 4:3 and 16:9 on Linux; `wdc_camera_rom` checks the views' places and
proportions, also at 16:10 and 21:9.

### Why not four views

The game has four scenes, but two are the players' mirrors. Beyond the scenes, it
has room for two people only: rumble strengths (`s16[2]`), the gearbox choices and
cameras of the countdown, the results pages, the two recorders and the HUD
configurations. Four people would need new storage for each, and views in quarters
that no layout of the ROM describes, so the port does not offer it.

## Menu frame edge fill

Menu screens frame a widened 3D scene with header and footer bands. The
USA band builder `title_band_draw(object)` blits the band art once at
`0x80050104` through the tiled sprite blitter `image_draw_in_tiles` (x 8, y from
object `+0x58`, ten 152x12 strips at 2x horizontal magnification). It then
draws title overlays. `separator_bar_draw(object)` blits a separator bar once at
`0x8005065C` through `image_draw`. Every screen with this frame calls
each builder for its top and bottom pair. The art spans x 8..312 of the
320x480 menu buffer, and RT64 keeps these texrects at 4:3 proportions.

Both builders are recovered in `src/game_menu_art.cpp`. They bracket each of
those two calls with HUD-style marker packets (payload `0xFFFFFFFE` to begin, `0xFFFFFFFF` to end) through the
same frame-arena adapter. The begin marker reserves room for its end packet
and skips the bracket when the arena is full; the effect is cosmetic.
Inside a bracket, the renderer submits each complete texrect, then draws
fills for edges within the 16-pixel TV overscan margin. Each fill spans
from the art edge to the output edge with `G_EX_ASPECT_STRETCH`, where
framebuffer x 0..width covers the output. It uses the art's tile, t and
dtdy, with s fixed at the outer pixel centre and dsdx 0, so it repeats the
outer texel column. It overlaps the art by one pixel to hide rounding and
rect misalignment, and runs under a full-width copy of the scissor.
`wdc::hud::edge_fills` owns the geometry. RT64 shrinks regular rects about
the frame centre by the camera width scale, so fills vanish at 4:3 and in
narrow windows. Copy and fill cycle modes are skipped.

Banners, icons, panels and centered menu titles keep their original placement.
The ticker's fixed backing uses a right-only edge fill. Its scrolling sprites
draw once at centered scale, from the ROM's title clip to the output's right
edge. `wdc::hud::menu_ticker_begin` increases the ROM's repetition count to cover the wider
span. Vertical button backgrounds use a left-only edge fill, keeping their
original sample positions and rounded caps. Labels draw after the fill bracket
at their original alignment.
Other scrolling text and banners follow the game's scissor. A texrect split
across BOSS DMA chunks keeps its first word across `send_rdp` calls, and its
fills follow the continuation word.

`wdc_menu_rom` executes the recovered builders with the translated ticker
pass. It checks that only art blits receive fills, that a full
arena skips the bracket, and that the ticker draws a single pass with enough
repeats to reach the right edge. The host stream test checks fill geometry at
16:9, 2:1, the overscan margin, 4:3, narrow and degenerate rects.
Windows/D3D12 was checked live on the
main and Quick Race menus at 16:9 and about 2.3:1, with Original 4:3
unchanged. Hawaii practice HUD and pause panel were also unchanged. The
seam where a fill meets the art showed no gap. Other menu screens built
from the same builders have not been inspected individually.

## Opaque subpixel coverage

Patch 0020 mitigates thin background slivers visible between distant surfaces
when raw RDP geometry is enlarged. In a Hawaii bridge scene, pixel tracing
found only the earlier background triangles at several bright road-edge
pixels. The opaque road palette was present. Changing draw distance, texture
filtering, mip selection and the small GPU-rounding guard did not close the
slivers. A software RDP replay of the captured command stream made them much
less apparent at native resolution; this was a frame replay, not a full-game
reference-emulator comparison.

The RDP encodes Y at quarter-pixel precision. The patch expands each valid
opaque span by half that step, 1/8 framebuffer pixel. Corner displacement is
limited to 1/4 pixel, avoiding the long spikes an unbounded miter produces on
nearly horizontal triangles. The original inverted-span rejection, GPU
rounding guard, attribute planes and screen clipping remain in use. This is
a coverage enhancement: it slightly enlarges opaque silhouettes and does not
recover higher-precision source vertices or emulate exact RDP coverage.

The mode gate requires AA and coverage-selected alpha, and excludes alpha
comparison, coverage-times-alpha and forced blending. In particular,
alpha-tested car surfaces and blended reflections do not receive the new
expansion. No claim is made that this resolves every reported distant-car
transparency artifact. Larger gaps and missing submitted geometry are also
outside this mitigation.

`tests/test_rdp_triangle_edges.cpp` exercises the production mode gate and
geometry helper with a ROM-free separated-neighbour seam. It fails with
expansion disabled, passes with it enabled, and bounds acute-corner movement.
Existing edge-walker tests retain zero expansion. Windows/D3D12 visual checks
covered the Hawaii bridge approach and starting-grid opponents at 4x MSAA.
The marked bridge slivers closed with bounded expansion; Vulkan has not been
runtime-tested.

## Gauge triangle alignment

The two gauge layouts in `hud_draw_race` call `hud_draw_needle` to build
the tachometer needle as a BOSS screen-space triangle. The dial artwork uses
RDP rectangles. RT64 compensates rectangles for horizontal expansion, but
raw triangles receive the full expansion. Without compensation the needle
stretches and its pivot moves away from the dial in wide windows.

`hud_draw_needle` (`src/game_hud_needle.cpp`) corrects the completed triangle's three
signed 16-bit x coordinates at packet offsets `0x10`, `0x20`, and `0x30`.
They are quarter-framebuffer-pixel coordinates. It maps each x to
`center + (x - center + edge_travel) / width_scale`, where center is twice the active
descriptor's framebuffer width (`+8`) and edge travel is in quarter pixels.
Original placement uses zero travel. This matches the rectangle path,
including doubled horizontal-resolution modes and viewport-relative
coordinates. Y is not changed; in H-RES the builder stays on its normal
layout, as described above. Texture coordinates and shared source vertices
stay unchanged. The guest-memory contract and bounds are in
`game_camera.cpp`.

The ROM-backed camera test executes the actual needle builder with a captured
Hawaii needle fixture, checks final alignment after renderer expansion at
4:3, 16:9 and ultrawide, and checks both horizontal coordinate shifts. It also
checks that mode 6 keeps the fixture's Y with the shift `wdc::hud::native_layout` allows,
that mode 3 keeps the doubled Y, and that a clear vertical flag leaves Y
unchanged.

## Scene points on the RSP

The game sorts polygons on the CPU, but BOSS transforms their points.
`src/game_scene_rsp.h` builds the commands: `04` copies between RAM and the RSP's
data memory (bit 23 of the first word: to RAM), `0A` multiplies two matrices,
`0C` transforms points, `14` turns normals into colors and texture coordinates,
and `12` signals the CPU.

- RSP memory: viewport at `0x000`, model matrix `0x830`, view and projection
  `0x870`, their product `0x8B0`. Points go in at `0x440` (s16[3]) and come out
  at `0x030` (16 bytes each), 104 at a time; normals (s8[3]) go in at `0x030` and
  come out at `0x430` (4 bytes each), 128 at a time.
- A draw holds the address of the field with its model, the transformed points
  and the reflections. A model has points at `+0x00` and `+0x04` (address,
  count) and normals at `+0x20` and `+0x24`.
- `rsp_end_job_with_signal` ends each job with a signal and counts it in `rsp_signals_expected`;
  `rsp_wait_job` waits for the next one. The queue at `rsp_signals` holds 512.
- An articulated model is a tree of joints of `0x38` bytes: position, angles and
  pivot (float32[3] each), scale, children (address, count) and point groups
  (address, count). A group is u16 first point, u16 count and a float32 size for
  its whole transform. The walk keeps its place at `joint_stack`, 64 levels deep.
- Model points are 1/32 world unit.

`view_volume_test_box` tests a box of corners against the view: it is unseen when all
corners are beyond one side of the view or behind the camera. It has no test for
the far plane.

Tire marks are 48 strips of `0x498` bytes from `800823C0`. An ended strip ages by
one each frame, fades through 32 shades and is gone after 2048 frames, or beyond
128 world units. They are drawn only with one player and not in the mirror.
