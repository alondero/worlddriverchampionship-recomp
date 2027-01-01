# Distance and detail

The verified USA ROM makes visibility decisions before BOSS projects triangles.
RT64 receives low-level RDP batches, so its high-level display-list LOD settings
cannot restore omitted cars or track sections. `src/game_visibility.cpp`
owns the policy. The recovered car, track and scenery draws and arena
allocation ask it directly.
`src/game_projection.cpp` uses the same distance setting when it builds
the projection matrix.

## Title and main-menu previews

The menu maintains three preview cars even on pages without a car preview.
Their authored positions hide them outside the original 4:3 view. Widening
the camera exposes a black shadow wedge on the title/main menu; ultrawide
also exposes the staged car bodies. A raw-RDP capture identified repeated
black triangles with positive W, including a tip at (10.75, 241.5) in the
320x480 menu buffer. Disabling car submission removed the wedge without
changing the road. This is menu visibility policy, not an RT64 clipping fault.

`scene_draw_cars` in `src/game_scene_objects.cpp` skips its car loop for title
page 44 and main page 0. It retains the list finalizer, simulation car count,
and every other page's original path. Both the active render callback
(`8007D848 == 8004E950`) and primary scene (`8007E570 == 800ABE40`) must match:
racing reuses that scene storage. The current page at `menu_screen_page` is the word
returned by `screen_page` for menu object `menu_screen`. The memory
contract is documented beside `wdc::visibility::hide_menu_cars`.

The ROM-backed visibility test runs the real car-list loop and near rejection,
checks that hidden previews never reach car submission, retains finalization,
and checks other pages, transitions, other scenes and stale menu state during
racing. Packet allocation/linking are explicit test boundaries.
The rebuilt Windows/D3D12 player was visually checked at 1280x720: the title
and main menu no longer show the wedge, and Quick Race car selection still
renders its car preview and shadow.

## Car detail and pop-in

`car_queue_draw`, recovered in `src/game_car_draw.cpp`, is called for each car by
`scene_draw_cars`.
It rejects camera depth (`car+0x624`, float32 world units) greater than
`scene+0x60` at `0x800219F0`, depths below -1.5 at `0x80021A08`, and cars
outside the horizontal camera extent at `0x80021A34`/`0x80021A4C`.
Beyond 32 units, cars with track-section metadata must also belong to the
current submitted section list (`0x80021A8C` through `0x80021B28`).

The detail selector divides `2.5 * scene+0x98` by camera depth above one unit
and stores the projected-size value at `car+0x9B0`. It advances through the
8-byte rows at `car_detail_levels`, storing the selected row at `car+0x9B4`.
The float32 thresholds are 64, 42, 30, 27, 20, 16, 14, 6, 2, followed by a
zero sentinel. Row flags reduce detail and the last row's `0x200` flag rejects
the car entirely. Thus a car can disappear even inside the far plane.

**Full car detail** changes only the comparison operand at `0x80021BE8`,
keeping row zero. The real projected size remains available to fading and
packet generation. It preserves cockpit, near/side and section rejection.
**Draw distance** multiplies the far comparison operand at `0x800219F0` and
the corresponding far distance in `camera_setup_projection`. Values 2x through 8x use
that multiplier directly. **Unlimited** is a bounded practical mode rather
than a mathematically infinite projection plane: it uses a 64x finite range
because perspective projection and depth ordering require finite numbers.
The projection converts the extended distance to BOSS units by multiplying
by 32. The near plane and simulation continue to use their original values.
The same function recomputes BOSS normalization from the original distance
after building the extended perspective matrix. BOSS also uses this value
to clamp projected coordinates. Allowing the extended far plane to reduce
it clamped off-screen sky vertices (Hawaii's value fell from 10 to 2 at 4x), producing
large flat sky polygons. The projection matrix still uses the extended range.
The ROM-backed camera test checks both the depth matrix change and unchanged
normalization across distance settings, including restoration to 1x.

## Track detail and section visibility

`track_section_draw` buckets camera depth at 48-unit intervals into indices 0..6,
then remaps for mode/secondary views. The index selects the packet detail mask
(`0x100 << index`) and the near/distant track material root.
`src/game_track_section.cpp` is the recovered source. **Full track detail**
forces index zero after remapping.

`course_object_draw` submits freestanding course objects. It compares the squared
camera-to-object distance against a fixed 384-unit radius squared at
`0x80022520`. Draw distance scales this cutoff by the square of the setting's
distance multiplier, matching the units of the comparison. An object's own
detail bands work like a section's, and **Full track detail** forces band zero
there too.

Tire marks (`tire_mark_draw`) and smoke (`smoke_queue_car`) are drawn within 128
units. Draw distance scales that limit in `wdc::visibility::effect_too_far`. The
squared distance, a sum of three s16 squares, is compared unsigned when scaled
and signed, as in the ROM, at the original distance.

### Faces too small to draw

The face test of the ROM is also a size limit. Screen coordinates are whole
quarter pixels of the N64 picture, and a triangle is drawn only when twice its
signed area is below -0x10 in those units (`polygon_sort_into_buckets` and the clipper
`polygon_clip_and_add`), or -8 for cars (`car_faces_to_packets`) and reflections
(`reflection_add_job`). This is separate from every distance limit. A model of small
faces, such as a street lamp, therefore appears one triangle at a time as it
comes closer. On Lisbon the panels of the lamp heads, about 0.5 by 0.7 metres,
passed the limit at 100 to 120 metres, some with one triangle of a pair before
the other.

`polygon::shows` in `src/game_polygons.h` owns the test. It also draws a small
face that is turned to the viewer when the player asked for more:

| Faces | Drawn when small with |
| --- | --- |
| Track, scenery and sky | Any longer draw distance, or Full track detail |
| Cars and reflections | Any longer draw distance, or Full car detail |

Whole quarter pixels are too coarse to tell which way such a face is turned, so
`faces_viewer` takes the sign from the vertices' camera-space positions. A face
with a vertex at or behind the camera, or at the depth clamp of 0x7FFF (1024
metres), keeps the ROM's test. A face with no area at all in
quarter pixels has nothing to draw. At the original settings the ROM's test
is the only one for all but the surface of the track's sections.

The port always draws the small faces of that surface, without its props
(`Tiny::DrawSurface`). On a thin distant strip of road the ROM's test leaves out a
whole row of faces. On the N64 that is a fraction of a pixel; at a higher resolution
the sky shows through. Which way such a face is turned is taken from its rounded
corners, as its neighbours use the same ones. See
[joins of the track](drawing.md#joins-of-the-track).

After BOSS projects the geometry, `polygon_sort_into_buckets` rejects track and object
polygons whose sort keys exceed the view's depth-bucket count. The ROM sets
that count to three times the truncated scene far distance, rounded down to
an even number. At Rome A's Colosseum approach it stayed at 1,152 even with
Unlimited enabled, so the trees beyond the arch appeared only after moving
closer despite their sections already being visible.

The owning setup is USA `scene_setup_depth_buckets`, section ROM `0x1000`, VRAM
`0x80010DA0`, file offset `0x119A0`, size `0x100` through the delay slot of
its single return. Its measured direct caller is `scene_prepare_depth_buckets` at
`0x80010EAC`; its direct callees are the descending allocator `scene_memory_allocate`
and table initializer `scene_empty_depth_buckets`. A bounded scan of measured CPU text
finds no direct branch or jump from outside into an interior instruction, and
a byte-aligned ROM scan finds no raw pointer to the entry. Computed or
data-constructed references are not excluded by that scan. The wrapper reloads the
scene argument in its delay slot and does not consume a result. The input is
the aligned scene pointer in `a0`; `scene+0x60` is a float32 world distance in
game-owned, word-swapped RDRAM read synchronously on the render thread. The
native entry rejects an out-of-range or misaligned scene before reading it.

`src/game_depth_sort.cpp` now supplies the entry as maintained source while
preserving the original o32 frame shape, allocator behavior, BOSS head-table
format, published globals and render-thread ownership. It computes the stock
and effective bucket counts once. In race views, enhanced draw distance
multiplies the stock count and caps it at 4,096, covering the key range from
signed 16-bit BOSS depths with room for polygon bias, at 16 KiB per table.
The head table stays in the ascending BOSS command stream, including the
ROM's 8-byte alignment pad written as two empty entries. Original-sized tail
tables still use the descending allocator, including its low-space diagnostic.
Only enlarged CPU-side tail tables use `0x807C0000..0x807C3FFF`, so applying
a longer distance mid-race leaves the stock primary arena available for BOSS
commands. Original distance and menu views keep the ROM count and allocation.

The entry is registered at its original ROM/VRAM identity with zero ROM size
and protected in the same way as the recovered projection entry. Runtime
entry/return hooks and ordinary, forced or offline replacements are rejected;
that is explicit unsupported mod behavior, not an accidental lifecycle gap.
Synthetic mods against an ordinary ROM control function still verify accepted
replacement, entry/replacement/return hook order, duplicate and offline
conflict reporting, and unload restoration. Every case confirms that direct
and indirect depth-sort calls keep the enhanced result.

The extended range can also reach beyond BOSS's fog table. The projection
routine at RSP IMEM `1390` and `1394` reads a byte at DMEM `07B0 + index`.
The signed 256-entry table ends at `082F`. At Rome A, index 231 read graphics
scratch at `0897`. The resulting vertex alpha changed as the camera moved,
and the RDP blended the affected trees toward the course's gray fog color.
The BOSS compilation seam clamps those two lookup indices to -128..127.
In-range entries retain their original fog and farther geometry uses the
last entry in the table. This range also matches the independently decoded
[GLideN64 fog lookup](https://github.com/gonetz/GLideN64/blob/master/src/uCodes/ZSortBOSS.cpp#L330-L332).

`track_list_visible_sections` starts at the camera/car section, reads forward/backward counts
from section bytes `+0x1C/+0x1D`, and follows u32 links at `+0/+4`.
It is recovered in `src/game_track_list.cpp`. Some modes reduce these counts.
**Draw distance** then scales the
resulting counts by 1x through 8x, retaining the ROM's order and subsequent
bounding-box culling. **Unlimited** follows valid links until the unique
reachable ring is exhausted or a bounded 1024-entry safety cap is reached,
including when an authored forward/backward count is zero. This addresses
section-boundary pop-in separately from polygon LOD.

The original guest list starts at `0x800B2880`; matrix scratch starts at
`scratch_matrix`, so the stock storage has only 64 pointer slots. The recovered
producer, and its only consumer, the car draw, use port-reserved memory at
`track_section_list` instead. It fits in the 8 MiB of RDRAM, and the 1024-entry list ends at `0x807F3880`.

`wdc::visibility::extend_sections` validates the original linked walk, then
alternates forward/backward extensions within that capacity, stopping before
invalid links or repeated sections. It only changes the two counts; the
recovered body still writes and culls the list. Malformed original walks are left unchanged.
Guest memory is word-swapped, game-owned, and read only on the calling guest
render thread; no pointers survive a call. See the source for the full bridge
contract and removal path.

The loader (`load_objects` in `src/game_track.h`) joins a course's sections in a
ring in the order of the course's list. The ROM's 37 courses have 49 to 187
different sections each, author at least 2 in either direction, and list at most
25 at the original distance, so 64 slots were enough and Unlimited stays
far below 1024. No shipped course has a null link, a repeated section or a zero
count. For data that does:

| Case | Behavior |
| --- | --- |
| Repeated section (counts longer than the ring) | Listed again, as in the ROM; an extension never adds one |
| Zero authored count | In a front view that side stays empty, except that Unlimited follows its links |
| Four-way screen | One less from a count of 2, two less from 9, as in the ROM, before the distance applies |
| Secondary view | An eighth of each count but at least 2, even from 0, as in the ROM, before the distance applies |
| More sections than the list holds | The list stops at 1024, taking from both sides in turn |
| Null link at the end of a walk | An empty entry that later passes skip, as in the ROM |
| Any other null, misaligned or outside link | The ROM would read through it; the port logs `invalid native guest range` and stops |

The race frame arena is a single first-8-MiB allocation shared by an ascending
BOSS command cursor (`scene_commands`) and a descending matrix/packet cursor
(`scene_data`). A collision corrupts the command stream; BOSS then interprets
ordinary guest pointers as opcodes and can leave its jump table through an
unhandled target. The normal race allocation is `0x40000` bytes and the
larger alternate race allocation is `0x60000`. With enhanced draw distance
active at scene setup, `frame_arena_allocate` in `src/game_arena.cpp` doubles either size and places
the primary arena at `large_command_arena` in the Expansion Pak area. This range is
addressable by BOSS DMA and part of the 8 MiB of RDRAM. Stock
distance and menu arenas use the original
allocator. A distance change applies the new arena size at the next scene load.

Track 10 practice provided the regression evidence. Before expansion, 8x
finished a neutral-input route with only about 9 KiB of sampled arena headroom;
Unlimited collided shortly after passing 108 filled section slots and BOSS
stopped with an unhandled jump target. The larger arena fits the Track 10
render workload. Putting it inside the ROM's heap caused New Zealand A Arcade
to run out of heap space. The unchecked allocator placed car-effect data in a
framebuffer, and the second rendered frame overwrote an effect pointer before
the next simulation update. The Expansion Pak reservation leaves the original
heap available to race assets. The `new-zealand-arcade-unlimited` scenario
covers this race load and checks that graphics and simulation advance.
Representative short Unlimited measurements on tracks 1, 10, 20, 30, 40, 50
and 58 passed with 69 to 152 listed sections, 25 to 91 filled slots and
290,928 to 420,848 bytes of sampled headroom. That gap is sampled at dispatcher
boundaries, so it is evidence of headroom rather than a proof about every
instruction within a frame.

### When an arena is full

The ROM compares the two cursors only after it has taken memory, prints a
complaint and goes on, so what it draws may already lie over the commands. The
port asks first and leaves out what has no room. The rest of the frame is as in the
ROM. At the original distance a Les Gets practice kept over 180,000 bytes free in
each, so nothing is left out there. A race for two
with full detail in both views kept over 670,000 and 360,000 bytes of its larger arenas
free in `scenarios/split-screen-2p.json`; other courses were not measured.

| Arena | Asked before | Left free for the rest of the frame |
| --- | --- | --- |
| Primary, `fits` in `src/game_scene_room.h` | Each car, track section, course object, tire mark, smoke and sky, with all it can take | `0x200` bytes for the frame and for each view, and the views' stock tables of bucket ends |
| Secondary, `packet_fits` in `src/game_polygons.h` | Each polygon packet, clipped or not, each reflection of a car, and each puff of smoke | `0xC000` bytes for the race panel and menus, and the bucket heads of the views still to come |

- A car without room in the primary arena gets detail -1, like one out of view. A
  course object is still heard.
- A car's packets also leave `car_closing_bytes` free. A car that runs out loses
  faces and reflections but its chains still end. Without that much at the start it
  is not drawn. A part without a face leaves its display list to the next part, so
  the parts after the last one that fits take one list together.
- The checks print the ROM's texts, except for a car's faces and reflections and the
  sky, whose code has none.
- The secondary arenas are one of `0x3C000` bytes for each buffered frame. When small
  faces are drawn at scene setup, `frame_arena_allocate` doubles both and places them at
  `0x80600000..0x806EFFFF`. Changing the setting during a race keeps the arenas
  until the next scene load; what does not fit is left out. The largest section
  model has 647 polygons, at most 51,760 bytes of unclipped packets.
- The most that was seen after the scenes is 34,032 bytes, for the picture behind the
  pause menu.

What is drawn after the scenes (glows, race panel, images and menus) still takes
secondary memory without asking, from the part left free for it.

## Evidence and limits

`wdc_visibility_rom` runs extracted, unmodified translated car and track
functions, and the recovered car loop and draw, section and scenery draws and arena allocation, against ROM constants and synthetic RDRAM. It retains the actual
decision branches, track depth arithmetic and list writer. Car pose updates,
matrix setup for list selection, and packet allocation are explicit test
boundaries; this fixture does not execute BOSS or validate final pixels.
It also runs the recovered `polygon_sort_into_buckets` and the ROM's, with the cache
instructions expanded as at boot, on 240 random models around the far end of the
sort tables of 1x, 2x, 8x and Unlimited, and compares all 8 MiB of RDRAM. The
clipper is a stub there, compared by its arguments. Where the ROM would run into
the command list, nothing may be written. `wdc_polygon_room` runs both functions
with real clipping in frames of every size up to what a model needs.
`wdc_scene_room`, also without a ROM, runs each draw of the table above on the real
allocators with more and less room: it is queued as in a roomy frame or not at all,
and nothing below the cursors is written.
`wdc_visibility_guard` checks that broken section links are refused.

`wdc_recovered_rom` compares the car, track, section and scenery code with the
original at stock settings, and with the earlier hooks at random distances, detail
settings and cheats. `wdc_course_sections_rom` runs the section walk and draw from
each section of the ROM's 37 courses, against the original and at one of 2x, 5x,
8x and Unlimited. It then alters a course: repeated sections, zero and largest
counts, null last links and rings that fill the list. `tests/extract_track_sections.py` reads the sections from the
ROM. Whether one is in view is seeded there, not computed.

`wdc_polygon_room` and `wdc_scene_room` check which small faces are drawn at each
setting, from both sides, and the ranges of tire marks and smoke.
`wdc_recovered_rom` leaves out full detail for course objects and small faces for the
race loader, because the frozen translation has neither; `wdc_scene_room`
and `wdc_visibility_rom` check those.

With packet arenas of the ROM's size, eight cars, Unlimited and full detail, the first
600 steps of an Arcade race ran out of packets on New Zealand, Sydney, Zurich and
Black Forest layouts. With the doubled arenas none of 29 measured layouts did, and
the least left over was 196,760 bytes. The `lisbon-full-detail`
scenario checks that a race with these settings has the larger arenas.

The original car routine selected rows 0/3/6/7 at depths 2/10/40/100 with a
100-unit size input, disappeared beyond 125 through its last detail row,
and rejected depth 201 with a 200-unit far plane. The full-detail assertion
failed against the original translation. The port retains row zero,
respects 1x/4x/8x/Unlimited far limits, retains near/side/section rejection
(including membership beyond the original 64th slot) and restores stock
behavior when disabled. Track checks cover mode remapping, 17 -> 33 -> 129
section expansion at 4x/8x in a 256-section ring, full-ring Unlimited
submission, zero-authored-count Unlimited expansion, short-ring deduplication
and invalid extension links. The fixture also executes the scenery range
check, recovered sort-table setup and the polygon insertion branch that rejected
geometry at the original sort limit.

`wdc_depth_sort_rom` independently recompiles the USA setup with stock policy
and with the retired hook policy frozen into the translation. It compares the
production native entry against that frozen reference for ordered allocator,
diagnostic and table-initialization calls, argument and result bits, the final
register context, and all 8 MiB of RDRAM. Cases cover both head-alignment
phases, 1x/2x/8x/Unlimited, non-race views, restoration to stock, the cap,
stock counts above the cap and the allocator's low-space diagnostic. The
extractor also fails if the reviewed entry prologue, single return, direct
caller/callee edges, bounded interior-edge scan or raw-pointer scan changes.
`wdc_depth_sort_runtime` covers exact overlay lookup and the pinned mod
lifecycle described above. `wdc_camera_rom` checks projection changes;
configuration/frontend tests cover persistence and independent
Apply/Discard behavior.

A Windows/MinGW D3D12 smoke check exercised the Enhancements tab in a Hawaii
arcade race, applied both detail options and 4x distance, confirmed the saved
settings, and drove for 15 seconds. The player continued rendering without a
crash or logged runtime error. This was not a full-lap or performance test.
The checked-in `track10-draw-unlimited` scenario now covers the former BOSS
crash route automatically through `tools/run_game_scenario.py`.

Reproduce with the accepted local ROM:

```text
python -B scripts/gen_syms_toml.py
./build.ps1
cmake --build build --target wdc_visibility_rom_tests wdc_camera_rom_tests wdc_graphics_config_tests wdc_frontend_settings_tests
ctest --test-dir build --output-on-failure
```

These options do not promise removal of every scenery transition: the list
remains bounded at 1024 entries, and authored geometry and bounding-box culling
still apply. The mirror keeps its authored shorter section list and has no props. Unlimited can submit most or all of a
course every frame, so CPU, BOSS and GPU cost can be substantial and the very
large finite far plane can expose depth artifacts.
All options default to stock behavior. Visual/performance acceptance across
all tracks, split-screen and full laps remains separate from the ROM tests.

## Sibling comparison

[AeroGauge's car hooks](https://github.com/alondero/aerogauge-recomp/blob/d4408065e88ab089f2c3e934370353e638f06e22/src/aero_car_lod.c)
separate detail selection from visibility and retain near/angular rejection.
Its ROM-backed tests supplied the model for testing translated WDC decisions.
[Lamborghini's visibility policy](https://github.com/alondero/automobililamborghini-recomp/blob/ff7ba22ec7344acdc6b8eeb0d0f96532e58b0019/src/lambo_no_lod_policy.cpp)
retains authored section ordering and bounds synthesized lists, including
track-specific exclusions. WDC instead extends its own linked section walk;
no sibling addresses, assets or exclusion rules are reused. This comparison
was source review, not sibling gameplay validation.
