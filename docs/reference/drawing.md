# Drawing reference

## Cameras

A scene holds three cameras: the one fixed to the car at `+9C`, the chase camera
at `+11C` and the trackside camera at `+224`. `+2DC` points to the one in use.
Each starts with a float32 matrix of forward, right, up and position, in world
units with z up. Angles are radians.

| Field | Meaning |
| --- | --- |
| `+40` | previous position |
| `+4C` | s32, 1 after a jump, when old and new positions are unrelated |
| `+50` | s32, sideways travel in 1/64 units |
| `+60`, `+64`, `+68` | lens factor, half the angle of view, their product |
| `+6C` to `+78` | sine, cosine, tangent, cotangent of `+68` |
| `+80`, `+84`, `+88` | matrix looked at, distance to it, height above it |
| `+8C` | the view layout's factor on distance and height |
| `+90`, `+94` | chase distance, before and after the factor |
| `+98`, `+9C` | chase height, before and after the factor |
| `+A0`, `+AC` | two offsets along the camera's own axes, added together |
| `+F8` | s32, 1 to go straight behind the target once |
| `+FC`, `+100`, `+104` | own turn, turn for looking back, their sum |

The chase camera has every field, the trackside camera those up to `+88`.
The default half angle at `8007D834` is 26 degrees. The zoom multiplies it by
`0.03 + 0.97 / (0.25 + distance / 8)`, with the distance one unit less than it is and at
least 9. `func_80012908` does not normalize the right axis, so the picture is a
little narrower when the view is not level.

A trackside key is s32 flags, a path and a float32. In the cartridge the path is
an offset and the float the seconds the path takes; `func_80012BEC` turns them
into a pointer and a speed. A path is a s32 count and then points of a position
and the length to the next one. With flag `0x40` its second half is what the
camera looks at. With `0x200` its last point holds a roll angle, and the count
drops by one after the lengths are measured.

## Lamp palettes

A car's palette 2 (front, `+0x440`) and palette 3 (rear, `+0x460`) are repainted by
`src/game_car_lamps.cpp` when the light at the car moved by more than 192 (squared
RGB distance) or the version at `+0xB6C` differs from the painted one at `+0x5E0`.
The model holds each palette twice: `+0x8C` and `+0x94` as seen in daylight, which
are multiplied by the light at the car, and `+0x90` and `+0x98` lit, which are not.

- Front entries 2 to 15 are lit in the weathers with lamps (flag 4).
- Rear entries: 2 and 3 trim, 4 and 5 reversing lamps, 6 to 9 brake lamps, 10 to
  12 tail lamps, 13 to 15 side lamps. Braking also lights the tail lamps, in their
  own brighter colours.
- Entry 2 of palette 4 (`+0x480`) is mixed with a red glow at weight 0, so the glow
  never shows.
- The repaint runs from the function that the frame sets to run before its picture
  is swapped in, when no graphics task reads the palettes.

## Vectors and matrices

A vector is float32[3]. A matrix is float32[4][4] of rows, with the translation in
the last row, and multiplies on the right of a row vector: `a * b` applies `a` first.
`src/game_vector.cpp` holds the routines written by hand and `src/game_matrix.cpp`
those the compiler made.

- `func_80012D20` fills the table of `func_8001A620`: 257 sines of a quarter turn at
  `800B0EB0`. Entries 0 and 256 are exactly 0 and 1.
- `func_80012F2C` and `func_800130AC` turn clockwise for a positive angle.
- `func_80013644` and `func_80013A50` allow the output to be an input. The latter
  keeps the output's last row and column. `func_800138A4` and `func_80013EB8` need two
  different matrices.
- `func_80013CC4` builds a matrix that scales, moves by a pivot, turns about x, y and
  z, and moves by an offset. `func_80013E04` first multiplies every input by one
  factor, the angles included.
- `func_80013EB8` refuses a matrix whose determinant is below 1e-15 of the sum of its
  terms' sizes.

## Drawing a scene

A scene is a 0x1418-byte record; four of them stand at `800ABE40`, for each
player a front view and then its mirror. `func_8000A30C` draws a frame in two
passes. `func_80010A5C` runs for every scene first, then `func_80010ECC` does.

The first pass makes the scene active (`8007E570`), builds its camera matrices
and viewport, and queues nodes in this order: sky, track sections, tire marks,
freestanding objects (not in a mirror), cars, and smoke (front view of one player
only). Queuing a node also gives its geometry to the BOSS microcode. A node is
the next node, a s32 type and then what its draw takes.

| Type | Draws | | Type | Draws |
| --- | --- | --- | --- | --- |
| `0x102` | sky | | `0x305` | freestanding object |
| `0x300` | car part | | `0x306` | smoke |
| `0x301` | track section | | `0x307` | the cars put aside |
| `0x304` | depth sorted mesh | | | |

Bit `0x100` of a type asks for the depth buckets and `0x200` for the fog colour.
The second pass sets each up before the first node that needs it, so a scene
without such nodes has neither.

- A scene is skipped when `+64` is 0. A mirror is also skipped while the scene
  before it looks back (`+78`).
- `+84` mirrors the picture: the viewport's width is negative and
  `8007EF58` is -1, which flips the test for faces turned away.
- `8007EF4C` holds the face flags that hide a face: `0x20` in the front view of
  one player, `0x8000` in every other view, `0x80` outside the target speed mode. The
  low four bits belong to the course and bits 8 to 14 to the object's distance.
- The background is filled when `+8C` is 1, or when the camera's forward axis has
  z below -0.5. Its colour is `+90`, mixed with the fog colour at `+13FC` by `+13FF`.
- Weather flags are at `+14` of the record at `8007FD54`: 1 fog, 2 a sun that
  glows, 4 car lights that glow. The glows are 0x7C-byte records in the scene, the sun's at
  `+2F4` and four for each of eight cars from `+370`: two head lights, then two
  brake lights. A car's glow is `100 / depth` large, and 6.25 nearer than 16.
- `8007F750` (a detail level), `8007F998` (a sky column) and `800B49FC` (the viewport's
  inverse) are written for each scene and no known code reads them.

## Fog

In a weather with fog (flag 1 of its record) `func_8000DBA0` in
`src/game_scene_fog.cpp` builds a table of 256 u8 at scene `+0x12F8`: the fog up to each
256th of the way to the end of the view, 0 to 255. It follows one line, straight
ahead of the camera, through a map in the track data:

| Offset | Content |
| --- | --- |
| `0x30C` | float32[4][3], the map's corners in the world |
| `0x33C` | float32[4][3], column and row at each corner |
| `0x36C` | u32 address of u8 `[height][width]`; 255 is clear air |
| `0x370`, `0x374` | s32 width and height |
| `0x378` | u8[3] fog colour |

- Each step keeps `(0xF01 + map value) / 4096` of the light.
- When the line leaves the map, the ROM writes the last amount over the first 256
  bytes of the map instead of over the rest of the table. The table keeps older
  entries there.
- `+0x13F8` is the table's s32 length, 1 without fog, and `+0x13FF` the last amount,
  which also colours the background.

## Scene state

`src/game_scene_state.cpp` holds the small setters of the four scenes at `800ABE40`
(`0x1418` bytes): each player's view and its mirror.

- A picture is mirrored (`+0x84`) when the scene is a mirror (`+0x7C`) or the course
  is mirrored (`+0x80`), but not when both are.
- `+0x2DC` is the camera it draws with: `+0x11C` the chase camera (view 3), `+0x224`
  the trackside one (view 7), `+0x9C` the car's own (every other view).
- A camera's `+0x4C` marks a cut. The scene's `+0x140C` is 2 as long as it is set and
  counts down after. Changing the view cuts, except between the bonnet with
  the mirror (0) and without it (1).
- What a scene draws is a list: first node at `+0x68`, address of the last link at
  `+0x6C`.
- `func_8000FC00` clears `8007D758`, which has the view layout applied again.

## Smoke

`src/game_smoke_draw.cpp` draws what `src/game_tire_marks.cpp` simulates.

- The first pass transforms the puffs of a car when it has any and its origin is
  within 128 metres. Points are s16 in 1/128 metre. The second pass builds one
  screen-aligned square per puff that is 2 metres away or more, as a `0x50`-byte
  BOSS packet, and a `0x10`-byte packet that puts the normal dither back.
- Smoke is sorted 40 buckets (13 metres) behind its place, so a car hides its own.
- In a BOSS packet link the low bits say what the packet holds: 0 display lists
  only, 2 a triangle, 4 two triangles.
- The table at `8007DF18` leads to three u32[64] tables of display lists by age:
  modes at `800AB5E0`, textures at `800AB6E0`, colours at `800AB7E0`. The first
  32 entries are white smoke, the others brown dirt with noise dither. The
  texture is 32 by 32, 4-bit intensity, unpacked from ROM `0x99A100`.
- A puff fades in over 4 samples and out until the 32nd.
- `func_80009560` stores the first origin without scaling it to 16.16. It does not
  matter: the first sample corrects it before there are puffs.

## Tire mark strips

`src/game_tire_mark_strips.cpp` owns the marks at `800821C0`, `0xDF48` bytes:

| Offset | Content |
| --- | --- |
| `0x0` | u32 RGBA `[8][16]`: a colour per surface and strength |
| `0x200` | 48 strips of `0x498` bytes |
| `0xDE80` | u32[48], a ring of the strips that no wheel holds |
| `0xDF40`, `0xDF44` | s32 first entry and length of that ring |

- The colours come from the track record at `80090950` (`0x44` bytes each), u32
  `[8]` at `+0x24`, with alpha `0x20` to `0x9F` by strength.
- A wheel takes the strip that was given back first, which removes the oldest
  marks from the road. `+0x490` is 0 while a wheel holds a strip and 1 when it is
  given back; `func_80023ABC` counts it on, and the strip fades and then goes.
- A strip holds at most 24 pieces and 56 vertices. Vertices are s16 in 1/32 metre
  around an origin (s32 16.16 at `+0x4`) that is set 32 metres ahead of the first
  piece, so a strip reaches 63 metres each way.
- A piece is `0x20` bytes: s16 sort bias, u8 material at `+0x4`, then s16[4] each of
  vertices (`+0x8`), texture points (`+0x10`) and colours (`+0x18`). A wheel's
  newest piece is lengthened up to 2.5 metres before another one is added. The
  bias of -44 thirds of a metre draws marks before the cars that stand on them,
  and grows with the length.

## Cameras

A scene holds three cameras: the one fixed to the car at `+9C`, the chase camera
at `+11C` and the trackside camera at `+224`. `+2DC` points to the one in use.
Each starts with a float32 matrix of forward, right, up and position, in world
units with z up. Angles are radians.

| Field | Meaning |
| --- | --- |
| `+40` | previous position |
| `+4C` | s32, 1 after a jump, when old and new positions are unrelated |
| `+50` | s32, sideways travel in 1/64 units |
| `+60`, `+64`, `+68` | lens factor, half the angle of view, their product |
| `+6C` to `+78` | sine, cosine, tangent, cotangent of `+68` |
| `+80`, `+84`, `+88` | matrix looked at, distance to it, height above it |
| `+8C` | the view layout's factor on distance and height |
| `+90`, `+94` | chase distance, before and after the factor |
| `+98`, `+9C` | chase height, before and after the factor |
| `+A0`, `+AC` | two offsets along the camera's own axes, added together |
| `+F8` | s32, 1 to go straight behind the target once |
| `+FC`, `+100`, `+104` | own turn, turn for looking back, their sum |

The chase camera has every field, the trackside camera those up to `+88`.
The default half angle at `8007D834` is 26 degrees. The zoom multiplies it by
`0.03 + 0.97 / (0.25 + distance / 8)`, with the distance one unit less than it is and at
least 9. `func_80012908` does not normalize the right axis, so the picture is a
little narrower when the view is not level.

A trackside key is s32 flags, a path and a float32. In the cartridge the path is
an offset and the float the seconds the path takes; `func_80012BEC` turns them
into a pointer and a speed. A path is a s32 count and then points of a position
and the length to the next one. With flag `0x40` its second half is what the
camera looks at. With `0x200` its last point holds a roll angle, and the count
drops by one after the lengths are measured.

## Lamp palettes

A car's palette 2 (front, `+0x440`) and palette 3 (rear, `+0x460`) are repainted by
`src/game_car_lamps.cpp` when the light at the car moved by more than 192 (squared
RGB distance) or the version at `+0xB6C` differs from the painted one at `+0x5E0`.
The model holds each palette twice: `+0x8C` and `+0x94` as seen in daylight, which
are multiplied by the light at the car, and `+0x90` and `+0x98` lit, which are not.

- Front entries 2 to 15 are lit in the weathers with lamps (flag 4).
- Rear entries: 2 and 3 trim, 4 and 5 reversing lamps, 6 to 9 brake lamps, 10 to
  12 tail lamps, 13 to 15 side lamps. Braking also lights the tail lamps, in their
  own brighter colours.
- Entry 2 of palette 4 (`+0x480`) is mixed with a red glow at weight 0, so the glow
  never shows.
- The repaint runs from the function that the frame sets to run before its picture
  is swapped in, when no graphics task reads the palettes.

## Vectors and matrices

A vector is float32[3]. A matrix is float32[4][4] of rows, with the translation in
the last row, and multiplies on the right of a row vector: `a * b` applies `a` first.
`src/game_vector.cpp` holds the routines written by hand and `src/game_matrix.cpp`
those the compiler made.

- `func_80012D20` fills the table of `func_8001A620`: 257 sines of a quarter turn at
  `800B0EB0`. Entries 0 and 256 are exactly 0 and 1.
- `func_80012F2C` and `func_800130AC` turn clockwise for a positive angle.
- `func_80013644` and `func_80013A50` allow the output to be an input. The latter
  keeps the output's last row and column. `func_800138A4` and `func_80013EB8` need two
  different matrices.
- `func_80013CC4` builds a matrix that scales, moves by a pivot, turns about x, y and
  z, and moves by an offset. `func_80013E04` first multiplies every input by one
  factor, the angles included.
- `func_80013EB8` refuses a matrix whose determinant is below 1e-15 of the sum of its
  terms' sizes.

## Drawing a scene

A scene is a 0x1418-byte record; four of them stand at `800ABE40`, for each
player a front view and then its mirror. `func_8000A30C` draws a frame in two
passes. `func_80010A5C` runs for every scene first, then `func_80010ECC` does.

The first pass makes the scene active (`8007E570`), builds its camera matrices
and viewport, and queues nodes in this order: sky, track sections, tire marks,
freestanding objects (not in a mirror), cars, and smoke (front view of one player
only). Queuing a node also gives its geometry to the BOSS microcode. A node is
the next node, a s32 type and then what its draw takes.

| Type | Draws | | Type | Draws |
| --- | --- | --- | --- | --- |
| `0x102` | sky | | `0x305` | freestanding object |
| `0x300` | car part | | `0x306` | smoke |
| `0x301` | track section | | `0x307` | the cars put aside |
| `0x304` | depth sorted mesh | | | |

Bit `0x100` of a type asks for the depth buckets and `0x200` for the fog colour.
The second pass sets each up before the first node that needs it, so a scene
without such nodes has neither.

- A scene is skipped when `+64` is 0. A mirror is also skipped while the scene
  before it looks back (`+78`).
- `+84` mirrors the picture: the viewport's width is negative and
  `8007EF58` is -1, which flips the test for faces turned away.
- `8007EF4C` holds the face flags that hide a face: `0x20` in the front view of
  one player, `0x8000` in every other view, `0x80` outside the target speed mode. The
  low four bits belong to the course and bits 8 to 14 to the object's distance.
- The background is filled when `+8C` is 1, or when the camera's forward axis has
  z below -0.5. Its colour is `+90`, mixed with the fog colour at `+13FC` by `+13FF`.
- Weather flags are at `+14` of the record at `8007FD54`: 1 fog, 2 a sun that
  glows, 4 car lights that glow. The glows are 0x7C-byte records in the scene, the sun's at
  `+2F4` and four for each of eight cars from `+370`: two head lights, then two
  brake lights. A car's glow is `100 / depth` large, and 6.25 nearer than 16.
- `8007F750` (a detail level), `8007F998` (a sky column) and `800B49FC` (the viewport's
  inverse) are written for each scene and no known code reads them.

## Fog

In a weather with fog (flag 1 of its record) `func_8000DBA0` in
`src/game_scene_fog.cpp` builds a table of 256 u8 at scene `+0x12F8`: the fog up to each
256th of the way to the end of the view, 0 to 255. It follows one line, straight
ahead of the camera, through a map in the track data:

| Offset | Content |
| --- | --- |
| `0x30C` | float32[4][3], the map's corners in the world |
| `0x33C` | float32[4][3], column and row at each corner |
| `0x36C` | u32 address of u8 `[height][width]`; 255 is clear air |
| `0x370`, `0x374` | s32 width and height |
| `0x378` | u8[3] fog colour |

- Each step keeps `(0xF01 + map value) / 4096` of the light.
- When the line leaves the map, the ROM writes the last amount over the first 256
  bytes of the map instead of over the rest of the table. The table keeps older
  entries there.
- `+0x13F8` is the table's s32 length, 1 without fog, and `+0x13FF` the last amount,
  which also colours the background.

## Scene state

`src/game_scene_state.cpp` holds the small setters of the four scenes at `800ABE40`
(`0x1418` bytes): each player's view and its mirror.

- A picture is mirrored (`+0x84`) when the scene is a mirror (`+0x7C`) or the course
  is mirrored (`+0x80`), but not when both are.
- `+0x2DC` is the camera it draws with: `+0x11C` the chase camera (view 3), `+0x224`
  the trackside one (view 7), `+0x9C` the car's own (every other view).
- A camera's `+0x4C` marks a cut. The scene's `+0x140C` is 2 as long as it is set and
  counts down after. Changing the view cuts, except between the bonnet with
  the mirror (0) and without it (1).
- What a scene draws is a list: first node at `+0x68`, address of the last link at
  `+0x6C`.
- `func_8000FC00` clears `8007D758`, which has the view layout applied again.

## Smoke

`src/game_smoke_draw.cpp` draws what `src/game_tire_marks.cpp` simulates.

- The first pass transforms the puffs of a car when it has any and its origin is
  within 128 metres. Points are s16 in 1/128 metre. The second pass builds one
  screen-aligned square per puff that is 2 metres away or more, as a `0x50`-byte
  BOSS packet, and a `0x10`-byte packet that puts the normal dither back.
- Smoke is sorted 40 buckets (13 metres) behind its place, so a car hides its own.
- In a BOSS packet link the low bits say what the packet holds: 0 display lists
  only, 2 a triangle, 4 two triangles.
- The table at `8007DF18` leads to three u32[64] tables of display lists by age:
  modes at `800AB5E0`, textures at `800AB6E0`, colours at `800AB7E0`. The first
  32 entries are white smoke, the others brown dirt with noise dither. The
  texture is 32 by 32, 4-bit intensity, unpacked from ROM `0x99A100`.
- A puff fades in over 4 samples and out until the 32nd.
- `func_80009560` stores the first origin without scaling it to 16.16. It does not
  matter: the first sample corrects it before there are puffs.

## Tire mark strips

`src/game_tire_mark_strips.cpp` owns the marks at `800821C0`, `0xDF48` bytes:

| Offset | Content |
| --- | --- |
| `0x0` | u32 RGBA `[8][16]`: a colour per surface and strength |
| `0x200` | 48 strips of `0x498` bytes |
| `0xDE80` | u32[48], a ring of the strips that no wheel holds |
| `0xDF40`, `0xDF44` | s32 first entry and length of that ring |

- The colours come from the track record at `80090950` (`0x44` bytes each), u32
  `[8]` at `+0x24`, with alpha `0x20` to `0x9F` by strength.
- A wheel takes the strip that was given back first, which removes the oldest
  marks from the road. `+0x490` is 0 while a wheel holds a strip and 1 when it is
  given back; `func_80023ABC` counts it on, and the strip fades and then goes.
- A strip holds at most 24 pieces and 56 vertices. Vertices are s16 in 1/32 metre
  around an origin (s32 16.16 at `+0x4`) that is set 32 metres ahead of the first
  piece, so a strip reaches 63 metres each way.
- A piece is `0x20` bytes: s16 sort bias, u8 material at `+0x4`, then s16[4] each of
  vertices (`+0x8`), texture points (`+0x10`) and colours (`+0x18`). A wheel's
  newest piece is lengthened up to 2.5 metres before another one is added. The
  bias of -44 thirds of a metre draws marks before the cars that stand on them,
  and grows with the length.

## Memory for a frame's drawing

Each of the two passes of a frame has a block of memory from which small functions
take what the drawing needs. Nothing is given back; a pass starts by emptying its
block.

| Pass | Commands, going up | Data, going down | Emptied by |
| --- | --- | --- | --- |
| First: the RSP transforms points | `8007ED40` | `8007FE70` | `func_8002D730` |
| Second: display lists and packets | `8007ED84` | `8007FE74` | `func_8002D768` |

The second pass has two blocks, used in turn. Data starts at a multiple of 16
bytes. When data and commands meet, the function prints a text of its own for
debugging and returns the memory all the same.

| Function | Takes | Bytes |
| --- | --- | --- |
| `func_8002CEC8` | A matrix; `8007FE78` counts them | `0x40` |
| `func_8002D0DC` | A viewport | `0x10` |
| `func_8002D198` | A display list | 8 for each command |
| `func_8002D4F4` | A node of a scene's draw list, type at `+4` | `0x30` |
| `func_8002D558`, `func_8002D5B4` | BOSS triangles and quads | `0x40`, `0x50` each |
| `func_8002D618` | A packet without a polygon | `0x10` |
| `func_8002D670` | Transformed points | `0x10` each |
| `func_8002D6CC` | Texture coordinates | 4 each |

`func_8002D7B0` and `func_8002D7D0` use the cache instruction that claims a line
without reading it. The build takes cache instructions out, so they do nothing.

## The two command lists of a frame

`src/game_frame_lists.cpp` owns the command lists for the BOSS microcode and the task
that runs them. One task first runs a frame list, which draws the picture the CPU
prepared during the last frame. It then waits for SIG0 and runs a scene list, whose
results (projected points) the CPU needs for the picture it prepares now.

| | Scene list | Frame list |
| --- | --- | --- |
| Arena | `8007ED50`, one | `800B3830`, a pair; `8007ED94` tells which |
| Commands, grow up | cursor `8007ED40` | cursor `8007ED84` |
| Data, grows down | cursor `8007FE70` | cursor `8007FE74` |

- There are two frame arenas because the RSP reads one while the CPU writes the other.
- The OSTasks are two records of `0x40` bytes at `800B37B0`, used in turn (`8007ED80`).
  `+0x38`, where libultra keeps the buffer for a yielded task, holds the start of the
  scene list. The microcode's boot code is at `8007C6B0`, its text at `8007C780` and
  its data at `800A1CD0`.
- The scene list raises signals as its jobs finish. They arrive at the queue
  `800B2B40`, which has room for `0x200`.
- `8007EDB8` is not 0 while a task runs. `func_8002523C` starts one with an empty frame
  list when none does, and `func_800252D0` ends the running one with an empty scene
  list.
- `8007EDBC` counts the frames that still clear the whole picture; `func_800241C0` sets
  it to 3.

## Rectangles and the scissor

`src/game_frame_rectangles.cpp` draws straight into the picture, from the frame list.
Coordinates are pixels of the picture and colors 0 to 255.

- `func_800241D4` fills with an opaque color in the RDP's fill mode, which includes
  the right and bottom edges. `func_8002430C` fills the whole picture with it.
- `func_80024364` blends a color over a rectangle with render mode `0x00504344`.
- `func_800245AC` sets the scissor. It takes a negative width or height as 0.
  `8007EDC4` keeps the address of the latest scissor's display list; no reader of it
  is known.
- `func_80024734` draws lines one pixel wide along the inside of a view's edges.
  Render mode `0x55004240` with a fog alpha of 255 all but keeps the color that is
  there and sets full coverage, so that the VI does not smooth the view into its
  neighbour. An edge on the border of the picture gets no line.
- `func_800244D0` multiplies white by the coverage of each pixel (`0x0F054044`). The
  cheat that clears the scene calls it.

## HUD sprites

A sprite sheet of the race HUD is one texture with three display lists. The
records are in the ROM's data from `80080030`, one every `0x68` bytes.

| Offset | Type | Meaning |
| --- | --- | --- |
| `+00`, `+04` | u32 | Start and end of the packed texels in the cartridge |
| `+08` | s32 | Bits of a texel: 0 for 4, 1 for 8, otherwise 16 |
| `+0C`, `+10` | s32 | Width and height in texels |
| `+14`, `+18`, `+1C` | u32 | Lists: set-up, load the texture, set the colors |
| `+20` | u32 | Texels in memory; also written into the list at `+18` |

Rows fill whole 8-byte words and are stored from the bottom up. `func_8002DAD0`
draws a part with one texture rectangle. It runs the sheet's three lists only when
something else was drawn since or the last sheet had other ones: `8007FE88` to
`8007FE94` hold the end of the command list after the last part and its lists.
Positions are picture pixels, shifted left by `8007FE80` and `8007FE84`.

A text is a list of glyph addresses ended by 0, in which a 1 is a space of two
pixels. A glyph is s32 left, bottom, width and height in the sheet. Neighbors
overlap by two pixels, the width of their outlines.

A time (`func_8002DDC8`) has seven digits at fixed places, found from the last to
the first by dividing by 10, or by 6 for the tens of seconds. Times over 60000 s
show 1000 minutes.

`func_8002FA98` loads the sheets. Qualifying (mode 1 at `800923E4`) has other
texts than a race, and the units at `80099980` (`M` or `K`) select the dial's.
The map's texels are a buffer at `80090120`.

## Packets and depth buckets

`src/game_polygons.h` describes models, projected points and packets;
`src/game_polygon_packets.cpp` links packets. A polygon becomes a packet that the
BOSS microcode draws, and packets are linked into buckets by depth.

- Bucket heads are at the address in `8007ED98`, the last packet of each bucket at
  that in `8007ED9C`, and their number is at `8007EDA0`. The first bucket is the
  farthest and is drawn first.
- A packet is a link, three display lists that set its material up (0 for none), and
  16 bytes for each vertex: s16 x and y in quarter pixels, RGBA, s16 s and t, and the
  reciprocal of the depth.
- A link is `0x10000000` plus the packet's physical address, and tells in its low bits what to
  draw there: 0 only runs the lists, 2 is one triangle, 4 a strip of two.
- Packets are taken from the frame arena downward, at the cursor `8007FE74`.
- `func_80026EF8` fills a packet and then calls a function that makes another, so
  each call wastes one.

## Polygons of the sky, the track and its objects

`src/game_polygon_draw.cpp` makes packets of everything that is not a car, after the
RSP has projected the points.

- `func_8002703C` takes a model of up to four corners a polygon (`0x20` bytes: s16
  bias, u16 hide flags, u8 material, then s16 `[4]` each of points, texture points and
  colors). It leaves out polygons that face away, lie beyond one edge of the view or
  have a hide flag that is set in `8007EF4C`. The corners' depths select the bucket,
  and the bias moves a polygon nearer.
- A polygon that reaches out of the guard band goes to `func_80026208`, see below.
- The vertices take the fog's alpha in place of their own unless `8007EF48` is 0.
  That holds for one call.
- `8007EF58` is -1 in a mirrored view, which turns the test for the facing around.
- The sky (`func_80025410`) goes into the farthest bucket in the order of its model. It
  is not tested for facing and not clipped. Its primitive color is that of the fog.
- The materials of the track are three tables of display lists at `+0xF4` of the track
  data, those of the sky at `+0x11C`. A tire mark moves the third table on to select
  its shade.

`func_800380A4` patches cache instructions into `func_8002703C` and `func_80026208` at
boot; `func_80025410` has them in the cartridge. They claim the lines of a new packet
without reading them from RAM. The source leaves them out, because they do not change
what memory holds.

## Clipping

`src/game_polygon_clip.cpp` cuts polygons on the CPU. The RSP only projects points, so
one that is too close or too far to the side needs this before the RDP can draw it.

The guard band is a rectangle around the view. Half its width is 7/4 of the
viewport's horizontal scale and half its height 3/2 of the vertical one; a view that
is mirrored or has a scale of at most 400 quarter pixels gets 256 by 128 pixels. Five
planes at `8007EF04`, `0xC` bytes each, cut in this order:

| Plane | Flag | Function |
| --- | --- | --- |
| near, 1 metre | `0x04` | `func_80026C1C` |
| top | `0x02` | `func_800269FC` |
| left | `0x10` | `func_8002682C` |
| right | `0x01` | `func_8002682C` |
| bottom | `0x20` | `func_800269FC` |

- A plane is a u8 flag, the s16 screen coordinate of its edge at `+0x2`, a point of it
  as s16 view coordinate and depth at `+0x4`, and the function at `+0x8`.
- `func_80026208` copies the corners to `800B3B50` (`0x18` bytes: the projected point
  with its flags at `+0xD`, texture point, color), and makes one or two triangles of
  them at `800B3850` (`0x10` bytes, three vertex pointers). `8007EF00` counts these.
  Each plane replaces a triangle by the part inside, which may add another.
- Positions and texture points are cut in view space. At the four side planes the
  colors are mixed by the distance on screen instead.
- Triangles that face away or are nearly flat are dropped after clipping. The result
  is 0 when no corner was outside, and the caller draws the polygon itself.

## Cache instructions in the polygon functions

`800380A4` runs once at startup, before the game thread exists. It calls
`80037F20` on `80025410`, `8002703C` and `80026208`, the functions that write
polygons into the frame's memory.

- A placeholder is `xori rX, rY, n << 12 | 0xBFD` with n, the number of cache
  lines, in bits 12 to 15 of the first one. Placeholder i of a group becomes
  `cache 0x0D, i * 16(base)`, create dirty exclusive: the line is claimed without
  being read from RAM, because all of it is about to be written.
- The register copy within the next six instructions becomes a no-op, and the
  stores among the next twelve use the first register instead of the copy.
- The search in a function ends at its first `jr ra`.
- `80037F20` itself is not recovered. `scripts/rom_transforms.py` does its work
  on the ROM image before translation, for the functions in `cache_transform` of
  `rom-symbols.toml`.

## Reflections on cars

`src/game_reflection_draw.cpp` draws a car's body once more with a picture of the
surroundings. The job record at `800B49D0` holds what it needs, see
`src/game_car_parts.h`; only reflections use these fields:

| Offset | Content |
| --- | --- |
| `+0x24` | s16 `[2]` for each normal, made by the RSP |
| `+0x2C` | s32 `[2]` minus the center of the viewport, quarter pixels |
| `+0x34` | s32 `[2]` 16.16 reciprocal of the viewport's scale |

- `func_80027930` centers both coordinates on 0 and then replaces t by its arc sine in
  four straight pieces, so that it follows the elevation: 22.5 degrees are 230.
- A corner's normal comes from the field that holds the color in other models.
  With x and y from the center of the view, s is `(x * reciprocal >> 6) + 4 * normal s`,
  and t is `(y * reciprocal >> 7) + 0x733 + 2 * normal t`.
- A polygon of which no t is above `0x8C0` is left out.
- The packets have no vertex colors: the memory keeps what it held.
- `func_80027A20` loads the first and last polygon and runs on into `func_80027A3C`,
  whose arguments are therefore in t5 and t6.

## Car models

`func_80030EA8` unpacks a car's file into the memory of its car object, loads the
textures and the chosen paint, and measures the model. In a menu each call does
one stage, counted at `800C6CF4`, and `80080F00` holds the car until the last one;
only one car can load that way.

| File offset | Meaning |
| --- | --- |
| `+14`, `+20`, `+2C`, `+38` | float32[3] places of the lamps |
| `+7C` to `+98` | Eight palettes of 16 colors; the first color is transparent |
| `+9C`, `+C4` | Material sets, see [relocating loaded files](track.md#relocating-loaded-files) |
| `+F4` | 41 parts of 16 bytes, the model first; 0 is the body, 29 to 32 share one model |

Points are s16 in 1/256 metre. The last five points of every model are extra: the
first four are corners on the ground, which the loader sets for the body.

Measuring gives the car object:

| Offset | Meaning |
| --- | --- |
| `+2A4`, `+2B0` | float32[3] low and high corner of the box, metres; the lowest point is at 0 |
| `+2BC`, `+2C8` | A smaller box: 0.5 of the back, 0.33 of the front, 0.7 of the rest |
| `+2D4` | Middle of the lamps, 0.3 m lower |
| `+6A4` | Outline for the shadow: 24 columns of a low and a high point |
| `+8F0` | Points of the flat shadow: the box from above without its corners |
| `+920` | Points of the cast shadow |

`func_8003062C` places the shadow (`+5E4`, a matrix) on the ground, or on the plane
through the four wheel contacts when cars are simulated. A cast shadow moves the
low and high point of every column along the light down to the ground and keeps the
one farther out. The s32 at `+9F8` has bit 0 when the place and bit 1 when the
shape is done for this frame. Both shadows are models of their own, at `+634` and
`+66C`, with a reference to each at `+65C` and `+694`.

## Drawing a car

`func_80028314` makes a car's packets in the second pass, once the RSP has
projected its points. They go on two chains in the car record, the car itself
(`+B90`, end at `+B94`) and its brake lights (`+B98`, end at `+B9C`). An empty chain
is the word `10000000`. The packets themselves are those of every polygon, with
one fog alpha for the whole car.

- The 3 by 3 by 2 regions around the body's box (`+2BC` to `+2D0`) each have a list
  of u16 parts in drawing order: `8007EF60`, 0x60 bytes a list, and `8007F628`,
  0x10 bytes, for a car seen at detail 1 to 3. `1000` ends a list. `1001` draws the
  reflections of the parts since the last `1001`. Bit `8000` is a part without
  reflection. Bit `4000` is one drawn without edge blending when a reflection follows.
- Parts 1D to 20 are rims and 21 to 24 tires, which have points of their own. Part
  1A to 1C is the whole body at detail 1 to 3. `8007F7AC` gives a part's kind and
  `8007F754` a kind's group, the draw flags that hide it, palette and mode.
- A mode is a byte each for two cycles, combiner and blender. The last two pick
  rows at `8007F7D8` and `8007F838`, or at `8007F808` and `8007F878` for a car whose opacity
  (`+B70`) is under FC, such as the ghost.
- A rim's picture follows the wheel speed at `+3A0` by the table at `8007FA30`.
- The reflected picture moves with the camera's heading, `8007F998`. The detail
  is at least `8007F750`, which is 1 in a mirror.
- A body's last five points are not used by its faces: four of its outline,
  then its middle, which gives the depth.

### Order among cars

A car has one bucket, `+A00`, from its middle. Eight cars at most are put aside
(`800B4A10`) and sorted by `func_800298B8` when all are made. Two cars overlap when
their buckets are fewer than 19 apart and the lines from their leftmost to
their rightmost corner share a column. The nearer one is then drawn in the bucket
of a car behind it. Cars that hide one another in a circle keep their own
bucket. Brake lights go 6 buckets, 2 metres, farther than their car.

## Glows

The sun (scene `+2F4`) and four lights of each car (`+370`) glow, 0x7C bytes
each. The frame has no depth to read back, so visibility is measured in the
picture:

1. `func_8002A0CC` projects the light and links a square of 4 by 4 pixels into the
   depth order. Its pixels have their lowest bit clear.
2. `func_8002A3A8` looks at the picture shown now, where the light was two frames
   ago (`+10`, `+14`). It counts pixels of the square, without its corners, that still
   have the bit clear. Up to 5 are ignored; 12 give full strength.
3. Below an alpha of 8, or after a cut of the camera, nothing is drawn.

Size (`+38` to `+44`) and strength (`+48` to `+54`) change linearly between a near
and a far depth. `+34` is set for the sun, which has a direction and no place.
Sprites are 16 bytes: s16 size and s16 place in 1/256, s32 texture, colour, edge
colour. Place 100 is at the light and 0 in the middle of the view, which makes the
sun's row of lens reflections (`8007FAB4`). The view's left and top count twice in
that middle, which only a view at 0, 0 does not show.

`func_8002BB00` sets the weather from the six records at `8007FD5C`: day, night and
morning, each without and with fog. Its flags at `+14` are 1 fog, 2 sun, 4 lights.
