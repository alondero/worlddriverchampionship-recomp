# Race physics

One car is a rigid body on four sprung wheels, integrated from forces in SI
units. The code is recovered in the sources below and runs on the game thread.
`src/car_dynamics.h` names the fields of the dynamics object at `+0xBA4` in a
car record and states their types and units.

| Source | Contents |
| --- | --- |
| `src/game_car_step.cpp` | One step of a car, wall hits inside it, and results for drawing and sound |
| `src/game_car_forces.cpp` | Springs, dampers, drag, downforce, and the state derivative |
| `src/game_tires.cpp` | Slip, grip, tire forces, and wheel acceleration |
| `src/game_integrator.cpp` | Euler, second-order, and fourth-order methods |
| `src/game_engine.cpp` | Torque curve, clutch, gears, and rev limiter |
| `src/game_steering.cpp` | Lock by speed and countersteering |
| `src/game_ground_contact.cpp` | Track polygon under each wheel, and bottoming out |
| `src/game_wall_contact.cpp` | Wall contact tests and rebounds |
| `src/game_wall_window.cpp` | Which walls are near enough to test |
| `src/game_car_contact.cpp` | Contacts between cars |
| `src/game_race_sample.cpp` | One simulation sample: controls, views, and every car's steps in order |
| `src/game_race_progress.cpp` | Gates, laps, race time, distance driven, and places |
| `src/game_race_exit.cpp` | Leaving the race and what follows it |
| `src/game_car_motion.cpp` | Displacement and speed, wheel poses, lights, and cars that are only placed |
| `src/game_tire_marks.cpp` | Tire marks and smoke; `src/game_skid_marks.cpp` adds a puff |
| `src/game_vector.cpp` | The vector and matrix routines all of these share with the renderer |

`src/game_drivetrain.cpp` turns a player's controls into torque and steering
before the step. The car setup in `src/game_car_setup.cpp` loads a model's
handling. The [computer drivers](#computer-drivers) start at `func_800040E0`.

## A sample

For each input sample, `func_8000A5A0`:

1. reads the pads. In the presentations, such as the credits and the ending, it
   ignores the driving controls;
2. runs the clocks of the cars still racing;
3. lets the computer drivers steer, then turns the players' controls into
   torque. Before the start every car stands in neutral with its brakes on;
4. steps each car, then resolves contacts between cars. A time attack has none;
5. works out speed, marks and smoke, then gates, distance, places and laps;
6. moves the cameras.

A car has its own random numbers, so one car's steps do not change another's.
In the target speed event the player's car is copied, the computer drives the
copy for a moment, and only its decisions are kept: that is the speed shown.

`func_8000A5A0` runs four steps of a quarter sample for a player's car, and one
whole step for a car whose `+0xAC8` is nonzero. Each step (`func_800194F0`):

1. derives the rate of change of 16 floats: position, roll, pitch, yaw, world
   velocity, angular velocity about the car's axes, and four wheel speeds;
2. integrates them. Automatic selection would take the fourth-order method below
   20 ms, but the ROM's initial setting is the second-order one;
3. when the car touches a wall at the end, halves the step until the last free
   moment is known to 5 ms, rebounds there, and integrates the rest. After 11
   hits in one step the car is moved towards the middle of the track;
4. limits roll and pitch to 22.5 degrees, velocity to 150 m/s per axis and
   angular velocity to 30 rad/s, and bounces wheels pressed beyond 0.11 m.

## Laps and places

Gates cross the road in a ring, and one is the start/finish line. A car keeps
the gate ahead, the gate behind, and the next one it has not passed. Only
passing that one counts, so turning round at the line gains nothing. A gate
missed keeps every later gate from counting until the car goes back for it.

Distance driven is laps times the length of the track plus the place on the
driving line. Near the line it is measured from the line itself. Places sort by
that distance, and a car that has finished keeps its place. Finishing hands a
player's car to the computer driver.

## Walls and other cars

A car tests only the walls of track from 10 m behind it to 10 m ahead, at most
50 of them. `func_8001C52C` keeps that window up to date each sample.

After all cars have moved, `func_8001DEA0` tests every pair. Cars are boxes of
4.44 by 1.99 by 2 m, whatever the model. Overlapping boxes get one contact
point, the average corner of the overlap seen from above, and a horizontal
impulse there. The bounce keeps 2% of the closing speed, and 0.1% above 75 m/s.
Touching cars are also pushed apart when they separate at less than 1.1 m/s, or
0.1 m/s when both are moving.

## Tires

Slip ratio and side slip, each times its stiffness, combine into one demand
divided by the available grip (friction times load). The force rises as a cubic
up to a demand of 3 and stays at the available grip beyond. Friction is the
axle's grip times the surface's: 0.7 on surface 0, 0.97 on surface 1, and 1
otherwise. Brakes and engine torque act on the wheels' own rotation, so
wheelspin and locking follow from the same slip.

## Original behavior worth knowing

These are kept on purpose:

- Euler angle rates leave out two cosines of the roll angle. The error is small
  at the roll angles a car reaches.
- The constant 120 N rolling resistance ignores the direction of travel.
- Skid strength means to need both wheels of an axle on the ground, but the
  second test reads the wrong byte.
- Below idle speed the engine gives the torque it has at 6000 rpm, which makes
  pulling away easy.

## Guest memory

Every entry checks the ranges its caller passes, and the pointers and indices it
then reads from guest memory, before it uses them. Only cached RAM
(`0x80000000` to `0x807FFFFF`) at the natural alignment is accepted; anything
else logs the address and stops the game (`src/guest_memory.h`). The ring of
walls near a car holds 50. As in the ROM, a segment that leaves the window moves
the ring by at most one turn, so a segment with more walls than that stops the
game instead of reaching other memory.

## Verification

The tests `wdc_rom_oracle_0` to `_15` run every function in these sources
against the ROM's own instructions (`tests/oracle/oracle.cpp`): the same calls
with the same arguments, then the same memory and results, on inputs the oracle
finds itself. They need the ROM and Linux, and compare single functions. Other
systems have no ROM comparison for these sources.
`src/game_skid_marks.cpp` reads the port's cheats, so `wdc_recovered_rom_tests`
checks it instead. Some code
after the last return of four vector routines has no caller and is not
recovered; `src/game_vector.cpp` lists it.

`scenarios/race-physics.json` drives a practice race through the player. The
recovered and the translated physics gave the same peak displacement, 289.12
world units, to within the 0.01 that two runs of one build differ by. In a
two-lap arcade race the seven computer cars finished in the same places with the
same lap times, to a millisecond.

## Computer drivers

`src/game_drivers.h` names the driver's part of a car record (`+0xACC` to
`+0xB67`). `func_800040E0` runs every driver once per simulation sample.

**Racing lines.** The track data has three, at `+0x68`, 0x18 bytes each, with
the first stretch at `+0x10`. Cars 2 and 6 use line 0, cars 1 and 5 line 1, the
rest line 2. A target speed event uses the record at `+0xB0` for all three. A
line is a ring of stretches: next, previous, point count, speed in mph, a
float at `+0x10` the drivers do not read, then x and y of each point. A driver keeps four points in
a row and drives along the Catmull-Rom curve between the middle two, at steps
of a quarter.

**Speed.** The target is the stretch's speed times the model's factor
(`8007DD18`, 1.0 to 1.45) times the pace, but at least 32 mph. More than 2 m/s
above it the driver brakes, more than 0.2 m/s above it or while sliding it
coasts, and otherwise it uses its throttle factor. The model of the interceptor
and the last GT1 model take slow stretches without the model's factor.

**Plans.** ROM `AA2B0` to `B29B0` holds a plan of 0x24 bytes for each of 8 cars
in each of 6 races of each of 20 events: a pace and the sample it lasts to, the
pace after it, a throttle and the sample it lasts to, a second throttle and its
length, a third throttle, and the throttle for catching up. Championship and
arcade races, two-player races and the demos use them; other modes drive at 1.0.
In a two-player race cars 2 and 3 both get car 1's plan, because the copy
overlaps itself.

**Catching up.** After 900 samples, a driver more than 60 m behind a player in a
better place drops its pace factor and uses the catch-up throttle, unless that
is 0 or less. After the first player has been last of eight for 150 samples,
drivers more than 200 m ahead of the best player use 90% of pace and throttle.

**Traffic.** Behind a slower car a driver moves its offset from the line by 0.1 m
a sample, up to 4.5 m, on the side with room, and back once nobody is beside. It
brakes within 9 m of a player's car in its way, and lifts off within 13 m.

**Recovery.** `State`: 0 on the line, 1 overtaking, 2 backing up, 3 pulling away.
Facing 100 degrees away from the line, or moving less than 2 m in 128 samples,
starts state 2. States 2 and 3 alternate after 120 samples until the car faces
within 60 degrees of the line.

Oddities kept: while a driver recovers, `func_80005EDC` still tests a traffic
answer it has not asked for, which is whatever the stack held; `func_800053B8`
sets a steering that is always replaced; and one torque reduction in
`func_80004B68` cannot be reached.

All durations count samples. The ROM takes 30 a second.

## Geometry helpers

`src/game_geometry.cpp` holds small routines used by cameras, cars, the track
and the menus. World axes have z up; "flat" means x and y only.

A matrix has rows forward, left, up and position, so a position with a facing
is one 4x4 matrix. The matrix that looks at a point keeps the given up vector
exactly as its up row and tilts forward to be square to it. When the target is
straight along up, the x, y or z axis replaces the direction: the first one
whose component of up is below 0.5. The test has no absolute value, so an up
vector pointing along negative x can still pick x and leave a left row of zeros.

The angle of a flat direction runs from 0 to a whole turn, from x towards y.
There is no arctangent: the direction is folded into the first 45 degrees and
the sine table is searched in halves until the sine is right to 0.0025.

A point is inside a triangle when it is to the left of all three edges, so
corners must run anticlockwise seen from above or from the side the normal
points to. A point on an edge is inside.

Two segments cross when their bounding boxes meet and each has its ends on
different sides of the other. Touching counts. The result is 0 for no, 1 for
yes and 2 for two segments that overlap on one line. For 2 no position along
the segment is written.

Blending the values at a triangle's corners goes along two edges to the point's
y and then across. An edge shorter than about 0.00001 in y takes the value at
its start. A point outside the triangle extrapolates.

The random seed is at `8007E700`. `func_8006794C` seeds it from the processor's
counter for a few numbers of its own and then puts the old seed back.

## Geometry helpers

`src/game_geometry.cpp` holds small routines used by cameras, cars, the track
and the menus. World axes have z up; "flat" means x and y only.

A matrix has rows forward, left, up and position, so a position with a facing
is one 4x4 matrix. The matrix that looks at a point keeps the given up vector
exactly as its up row and tilts forward to be square to it. When the target is
straight along up, the x, y or z axis replaces the direction: the first one
whose component of up is below 0.5. The test has no absolute value, so an up
vector pointing along negative x can still pick x and leave a left row of zeros.

The angle of a flat direction runs from 0 to a whole turn, from x towards y.
There is no arctangent: the direction is folded into the first 45 degrees and
the sine table is searched in halves until the sine is right to 0.0025.

A point is inside a triangle when it is to the left of all three edges, so
corners must run anticlockwise seen from above or from the side the normal
points to. A point on an edge is inside.

Two segments cross when their bounding boxes meet and each has its ends on
different sides of the other. Touching counts. The result is 0 for no, 1 for
yes and 2 for two segments that overlap on one line. For 2 no position along
the segment is written.

Blending the values at a triangle's corners goes along two edges to the point's
y and then across. An edge shorter than about 0.00001 in y takes the value at
its start. A point outside the triangle extrapolates.

The random seed is at `8007E700`. `func_8006794C` seeds it from the processor's
counter for a few numbers of its own and then puts the old seed back.

## Vector lengths

`src/guest_math.cpp` has the four ROM routines for lengths and distances, in
space and flat, and the text comparison. The ROM entries are a few instructions
that jump into code shared with the squared versions of `src/game_vector.cpp`,
so the recompiler cannot translate them alone. They return the length in f0.
The comparison returns -1, 0 or 1 by the first byte that differs, unsigned.
