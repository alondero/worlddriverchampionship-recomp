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
