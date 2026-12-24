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
