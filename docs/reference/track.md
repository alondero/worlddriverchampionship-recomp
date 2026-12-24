# Track reference

## Driving line

The driving line runs round the course and gives every car its place: which
segment it is at and how many metres along it. The road drawn, the walls a car
can hit, the distance driven and the trackside cameras all start from that
place. `src/game_driving_line.cpp` owns the search and the curves.

The line is a ring of pieces loaded with the track. The table of pieces by
number is at +0x4C of the track data.

| Offset | Type | Meaning |
| --- | --- | --- |
| +0x00, +0x04 | u32 | next and previous piece |
| +0x08 | s32 | segments |
| +0x0C | float32 | length |
| +0x10 | float32 | distance from the start of the ring |
| +0x1C, +0x20 | s32, u32 | number and list of u16 track sections |
| +0x24 | u32 | wall lists |
| +0x28 | 0x18 bytes each | a node for each segment and one for the end |

A node is a float32[3] position, then at +0x0C the length of its segment and at
+0x10 its distance from the start of the piece. Pieces arrive with file offsets
for pointers and without lengths; `func_8001659C` fixes both.

A segment owns the ground between the two lines that halve the angles with its
neighbours, seen from above. Where a point is between those lines, times the
segment's length, is how far along it is. Below 0 or beyond the length, the
point belongs to another segment and the search goes that way. If that turns it
round, it starts again from its first segment in the other direction, once. The
nearest segment seen wins, after at most 256 segments or one lap. The search
starts from the piece and segment that the track triangle under the car names in
its first vertex, so it is usually one or two steps long.

A place on a curve is 0x4C bytes: a matrix that faces along the curve, then the
piece or path (+0x40), the segment (+0x44) and the part of it, 0 to 1 (+0x48).
The curve through each segment is a cubic whose slope at a node is halfway
between the segments that meet there. Moving a place by a distance uses segment
lengths, not the length of the curve.

## Ground probes

`src/game_ground_probe.cpp` finds the track triangle under a moving point. A probe
is `0x84` bytes, one in each car at `+0x2F4`:

| Offset | Content |
| --- | --- |
| `0x00`, `0x04` | u32 triangle and its section, 0 without ground |
| `0x08`, `0x0C` | s32 triangle and section where a spread search goes on |
| `0x10` | s32: nonzero searches the whole track in one call, 0 at most 512 triangles per call |
| `0x14` | float32[3][3] corners |
| `0x38`, `0x50` | float32[3][2] unit edges, and the directions to their left (inward) |
| `0x68` | float32 height of the point over the ground, plus 1.5 |
| `0x6C`, `0x78` | float32[3] normal and ground point |

- A section has its triangles at `+0x0`, their s32 count at `+0x4`, its vertices
  (`0x14` bytes, position first) at `+0x8` and its links at `+0x10`.
- A triangle is 10 bytes: u16[3] vertices, anticlockwise from above, then s8[3]
  distances to the triangles across its edges, 0 for none. If the third is -128,
  the s16 at `+0x6` numbers a link instead: s16[3][2] section and triangle, section
  -1 for none.
- The probe crosses up to 6 edges on the way to the new point. If that fails it
  searches. It takes the highest ground that is at most 1.5 metres above the point.
- The ROM also tries to remember ground overhead for when there is none below. Its
  starting distance has the wrong sign (1e8 instead of -1e8), so this never
  happens.

## Driving line

The driving line runs round the course and gives every car its place: which
segment it is at and how many metres along it. The road drawn, the walls a car
can hit, the distance driven and the trackside cameras all start from that
place. `src/game_driving_line.cpp` owns the search and the curves.

The line is a ring of pieces loaded with the track. The table of pieces by
number is at +0x4C of the track data.

| Offset | Type | Meaning |
| --- | --- | --- |
| +0x00, +0x04 | u32 | next and previous piece |
| +0x08 | s32 | segments |
| +0x0C | float32 | length |
| +0x10 | float32 | distance from the start of the ring |
| +0x1C, +0x20 | s32, u32 | number and list of u16 track sections |
| +0x24 | u32 | wall lists |
| +0x28 | 0x18 bytes each | a node for each segment and one for the end |

A node is a float32[3] position, then at +0x0C the length of its segment and at
+0x10 its distance from the start of the piece. Pieces arrive with file offsets
for pointers and without lengths; `func_8001659C` fixes both.

A segment owns the ground between the two lines that halve the angles with its
neighbours, seen from above. Where a point is between those lines, times the
segment's length, is how far along it is. Below 0 or beyond the length, the
point belongs to another segment and the search goes that way. If that turns it
round, it starts again from its first segment in the other direction, once. The
nearest segment seen wins, after at most 256 segments or one lap. The search
starts from the piece and segment that the track triangle under the car names in
its first vertex, so it is usually one or two steps long.

A place on a curve is 0x4C bytes: a matrix that faces along the curve, then the
piece or path (+0x40), the segment (+0x44) and the part of it, 0 to 1 (+0x48).
The curve through each segment is a cubic whose slope at a node is halfway
between the segments that meet there. Moving a place by a distance uses segment
lengths, not the length of the curve.

## Ground probes

`src/game_ground_probe.cpp` finds the track triangle under a moving point. A probe
is `0x84` bytes, one in each car at `+0x2F4`:

| Offset | Content |
| --- | --- |
| `0x00`, `0x04` | u32 triangle and its section, 0 without ground |
| `0x08`, `0x0C` | s32 triangle and section where a spread search goes on |
| `0x10` | s32: nonzero searches the whole track in one call, 0 at most 512 triangles per call |
| `0x14` | float32[3][3] corners |
| `0x38`, `0x50` | float32[3][2] unit edges, and the directions to their left (inward) |
| `0x68` | float32 height of the point over the ground, plus 1.5 |
| `0x6C`, `0x78` | float32[3] normal and ground point |

- A section has its triangles at `+0x0`, their s32 count at `+0x4`, its vertices
  (`0x14` bytes, position first) at `+0x8` and its links at `+0x10`.
- A triangle is 10 bytes: u16[3] vertices, anticlockwise from above, then s8[3]
  distances to the triangles across its edges, 0 for none. If the third is -128,
  the s16 at `+0x6` numbers a link instead: s16[3][2] section and triangle, section
  -1 for none.
- The probe crosses up to 6 edges on the way to the new point. If that fails it
  searches. It takes the highest ground that is at most 1.5 metres above the point.
- The ROM also tries to remember ground overhead for when there is none below. Its
  starting distance has the wrong sign (1e8 instead of -1e8), so this never
  happens.

## Track data

`src/game_track.h` names the layout. The state is at `800821B0`: pointer to the
data, bytes reserved, loaded course, chosen course, then the tire marks and, from
`+0xDF58`, the light, the map and the reversed flag. The track records at
`80090950` (0x44 bytes) hold the name, the cartridge range at `+0x14` and the sky.

**Files.** Each of the 13 tracks is one packed file with the shared data,
followed at the next even address by small files for the course objects. Offsets
in memory count from the start of the data (0 means none), those in the
cartridge from the end of the packed file. `func_80035EF0` turns both into
addresses. Course files go behind the shared data, whose first word is its size.

**Groups.** Ground meshes (`+0x20`), drawn sections (`+0x34`), road pieces
(`+0x4C`), four racing lines (`+0x68`, 0x18 bytes each) and trackside camera keys
(`+0xC8`) share a header: entries by number, entry count, a list of numbers per
course, course count. A file is three words: the packed file, a table with a part
for each course, and where the object starts once unpacked. Only the objects of
the chosen course are loaded; the entries of the others are 0. Road pieces,
sections and racing line stretches form rings in the order of the course's list.
A track has one to four courses. Only track 5 has the fourth racing line, which
target speed events use.

**Course masks.** Gates (`+0x28`) and camera flights (`+0x34`) have a u16 with a
bit for each course they are not on. The low four bits of a face's flags work the
same way, through `8007EF4C`.

**Places.** A ground vertex names the road piece and segment it is beside. Piece
0xFFFF means that courses differ: the segment is then a number in the mesh's
own table, which is read for the course.

**Walls.** A ground edge without a neighbour in the course is a wall.
`func_80033A18` counts them for each road segment, reserves the lists and fills
them, all as s16 behind the course files: mesh, vertex pairs, a negative number,
the next mesh, and a last negative number. A segment's `+0x14` is the start of its
list, counted from its piece's `+0x24`. More than 0x2800 entries stop the game
with "Physics edge list is too big"; the ROM's courses stay below 8,600.

**Reversing.** `func_80036298` turns the loaded course around in memory: road,
racing lines, gates, camera paths and every place on the road. A racing line
stretch has a speed for each direction, at `+0x0C` and `+0x10`, and the first two
racing lines change places. The reverse grid is at `+0x234`. Choosing another
course of a reversed track reverses that course too, but not the grid again.

**Map.** `func_800351D4` draws the race display's map at `+0xDF70`: 64 by 64
pixels of 3 bits intensity and 1 bit alpha, odd rows with their words swapped. A
pixel is `(position + middle) * scale + 64`, halved, with `middle` at `+0xE770` and
`scale` at `+0xE778`. For two players the course fills 48 pixels instead of 64.

**Fog.** Two triangles (`+0x30C`, `+0x33C`) lay a picture (`+0x36C`, with its width
and height) over the world that says how much each place dims. Loading moves the
corners out to three times their distance.

## Relocating loaded files

Files for cars and tracks hold offsets where the program needs addresses. After
unpacking, one function for each type adds the load address. An offset of 0 means
that the part is missing, except where an object always has it.

| Function | Type |
| --- | --- |
| `func_8002FD1C` | Display list: the second word of commands `04` and `FD`, up to `B8` or `DF` |
| `func_8002FE70` | Model |
| `func_80031B00` | Material set |
| `func_80031ED0` | Track section with its model, props and sounds |
| `func_80031E0C` | File entry; the base is a cartridge address |

A model is five arrays, each an address and an s32 count: points at `+00`,
polygons at `+08`, texture coordinates at `+10`, colors at `+18` and normals at
`+20` (without a count).

A material set is `0x28` bytes. A polygon's material number selects a display list
of three kinds: set-up, texture and colors.

| Offset | Meaning |
| --- | --- |
| `+00`, `+04`, `+08` | Tables from a material to its list of each kind |
| `+0C` | s32 number of materials |
| `+10`, `+18`, `+20` | Tables of all lists of each kind, each followed by its count |

Several materials can share a list, so the lists themselves are relocated through
the last three tables, once each.

## Freestanding course objects

`src/game_course_objects.cpp` relocates and moves the objects at `+0x2FC` of the track
data, `0x28` bytes each:

| Offset | Content |
| --- | --- |
| `+0x00` | u32 model |
| `+0x10` | u32 root joint, or 0 |
| `+0x14`, `+0x18` | u32 tracks and their s32 number |
| `+0x24` | u32 sound source, or 0 |

- A joint has float32 `[3]` position, angles (`+0xC`) and pivot (`+0x18`) and a float32 scale
  (`+0x24`). `+0x28` points to the joints that hang from it and `+0x2C` counts them.
  `+0x30` and `+0x34` are a table of 8 byte groups and its size; what they hold is not
  known.
- A track is `0x20` bytes. It starts like every animation: number of keys, the current
  key at `+0x4`, float32 fraction of the way to the next at `+0x8`, time at `+0xC`, flags at
  `+0x10` and key times at `+0x14`. `+0x18` is the joint it moves and `+0x1C` its keys,
  `0x28` bytes each with the first four fields of a joint.
- All fields between two keys are mixed evenly, the angles as well. A joint is not
  written while its animation stands still.
- Offsets in the file become pointers when the course loads. The passes over keys and
  groups call `func_80025A04` and `func_800259F4`, which are empty.

## What moves on a course

A clock (0x18 bytes) finds its place among key times: s32 count, s32 key,
float32 fraction to the next key, float32 time, s32 flags, address of the times.
Flags say what happens outside the keys: 1 repeats before the first, 2 after the
last, 4 and 8 turn every second repeat around, 10 stops it. Otherwise it stays at
the end. Key -1 means it was just rewound.

- A changing texture (0x30 bytes, course data `+16C`, count at `+170`) starts with
  a clock. Its texture and palette, sizes at `+1A` and `+1E`, are read from the
  cartridge into `+20` and `+24` at each key that differs; the ROM addresses for the
  keys are at `+28` and `+2C`.
- Running colours (0x10 bytes, course data `+380`, count at `+37C`): u8 direction, u8
  first colour, u16 count, float32 period and time, address of the colours. The
  one that falls off an end goes to the other.
